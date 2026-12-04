#include "Game.h"
#include "ComponentIncludes.h"

#include <Windows.h>
#include <iomanip>
#include <sstream>
#include <string>

std::vector<int> g_numStarsPerLevel = { 0, 0, 0, 0, 0, 0, 0 }; // size must be the same as # levels

void CGame::ClearRoutePreview() {
    m_routeSteps.clear();
    m_routeStatus.clear();
}

void CGame::Initialize() {
    m_pRenderer = new LSpriteRenderer(eSpriteMode::Batched2D);
    m_pRenderer->Initialize(eSprite::Size);
    const XMVECTORF32 background = { 0.05f, 0.06f, 0.10f, 1.0f };
    m_pRenderer->SetBgColor(background);
    LoadImages();
    LoadLevelCompletion();
    LoadKeyBindings();
    m_progress.Load("OppositeEnds_scores.txt");
    m_levelLoaded = LoadLevel(1);
    m_bGameStarted = false;
    m_bGameWon = false;
}

bool CGame::MouseOverRect(float x, float y,
    float width, float height) {
    POINT mouse{};
    if (!GetCursorPos(&mouse)) return false;

    HWND window = GetActiveWindow();
    if (!window) return false;
    if (!ScreenToClient(window, &mouse)) return false;

    RECT client{};
    if (!GetClientRect(window, &client)) return false;
    const float clientWidth = float(client.right - client.left);
    const float clientHeight = float(client.bottom - client.top);
    if (clientWidth <= 0 || clientHeight <= 0) return false;

    // Convert window pixels to the logical 720x720 menu coordinates.
    const float mx = float(mouse.x) * SCREEN_WIDTH / clientWidth;
    const float my = SCREEN_HEIGHT - float(mouse.y) * SCREEN_HEIGHT / clientHeight;
    return mx >= x - width * 0.5f && mx <= x + width * 0.5f &&
        my >= y - height * 0.5f && my <= y + height * 0.5f;
}

void CGame::DrawMenuButton(const char* label,
    float x, float y, float width, float height, float textX) {
    const bool hover = MouseOverRect(x, y, width, height);
    const eSprite sprite = hover ? eSprite::MenuButtonHover : eSprite::MenuButton;

    LSpriteDesc2D button{};
    button.m_nSpriteIndex = static_cast<UINT>(sprite);
    button.m_vPos = Vector2(x, y);
    button.m_fXScale = width / m_pRenderer->GetWidth(sprite);
    button.m_fYScale = height / m_pRenderer->GetHeight(sprite);
    button.m_f4Tint = XMFLOAT4(1, 1, 1, 1);
    m_pRenderer->Draw(&button);

    // The sprite position uses bottom-up Y, whereas DrawScreenText is top-down.
    // Offset the text by approximately half of the 24px spritefont height.
    const float textTop = SCREEN_HEIGHT - y - 13.0f;
    m_pRenderer->DrawScreenText(label, Vector2(textX, textTop), Colors::White);
}

bool CGame::LoadLevel(int number) {
    std::ostringstream name;
    name << "Levels/level" << std::setfill('0') << std::setw(2) << number << ".txt";

    // VS debugger working directories vary by solution/project configuration.
    // Try the solution root and up to three parent folders.
    const std::string prefixes[] = { "", "../", "../../", "../../../" };
    std::string error;
    for (const std::string& prefix : prefixes) {
        if (m_obstacles.LoadFromFile(prefix + name.str(), &error)) {
            m_levelNumber = number;
            m_levelLoaded = true;
            m_levelError.clear();
            m_allLevelsComplete = false;
            m_bGameWon = false;
            m_bGameLost = false;
            m_bGameStarted = true;
            m_primarySprite = eSprite::PrimaryCharaDown;
            m_oppositeSprite = eSprite::OppositeCharaDown;
            m_facingHistory.clear();
            m_hintText.clear();
            m_previewDirection = '\0';
            ClearRoutePreview();
            m_levelFingerprint = LevelProgress::FingerprintFile(prefix + name.str());
            // Compute the shortest move count once per newly loaded board.
            // If search is capped, the win remains valid but is unrated.
            const auto parSearch = PuzzleSolver::Solve(m_obstacles, 20000);
            m_levelPar = parSearch.status == PuzzleSolver::Status::Solved
                ? static_cast<int>(parSearch.moves.size()) : -1;
            m_winStars = 0;
            m_scoreSaveFailed = false;
            m_exploration.Reset(m_obstacles);

            const PuzzleSolver::Result solution = PuzzleSolver::Solve(m_obstacles);

            if (solution.status == PuzzleSolver::Status::Solved) {
                m_minimumMoves = static_cast<int>(solution.moves.size());
            }
            else {
                m_minimumMoves = -1;
            }

            return true;
        }
        // A found but invalid file is an error, not a missing next level.
        if (error.find("Cannot open ") != 0) break;
    }
    m_levelError = error;
    return false;
}

void CGame::SaveLevelCompletion(int level) {
    std::ofstream saveFile("SaveData\\saveData.txt");
    saveFile << "starsPerLevel= { ";
    for (int i = 0; i < 7; ++i) {
        if (i != 6) {
            saveFile << g_numStarsPerLevel.at(i) << " ";
        }
        else {
            saveFile << g_numStarsPerLevel.at(i) << " }\n";
        }
    }
}

bool CGame::LoadLevelCompletion() {
    std::ifstream saveFile("SaveData\\saveData.txt");
    if (!saveFile.is_open()) { return false; }

    for (int i = 0; i < 7; ++i) {
        std::string temp;
        saveFile >> temp;

        if (temp == "starsPerLevel=" || temp == "{" || temp == "}") {
            --i;
        }
        else if (temp == "0" || temp == "1" || temp == "2" || temp == "3") {
            g_numStarsPerLevel.at(i) = std::stoi(temp);
        }
    }

    return true;
}

void CGame::LoadImages() {
    m_pRenderer->BeginResourceUpload();
    m_pRenderer->Load(eSprite::PlayButton, "play");
    m_pRenderer->Load(eSprite::Tile, "tile");
    m_pRenderer->Load(eSprite::Wall, "wall");
    m_pRenderer->Load(eSprite::Ice, "ice");
    m_pRenderer->Load(eSprite::Crate, "crate");
    m_pRenderer->Load(eSprite::Background, "background");
    m_pRenderer->Load(eSprite::PrimaryCharaDown, "astronaut_a_down");
    m_pRenderer->Load(eSprite::PrimaryCharaLeft, "astronaut_a_left");
    m_pRenderer->Load(eSprite::PrimaryCharaRight, "astronaut_a_right");
    m_pRenderer->Load(eSprite::PrimaryCharaUp, "astronaut_a_up");
    m_pRenderer->Load(eSprite::OppositeCharaDown, "astronaut_b_down");
    m_pRenderer->Load(eSprite::OppositeCharaLeft, "astronaut_b_left");
    m_pRenderer->Load(eSprite::OppositeCharaRight, "astronaut_b_right");
    m_pRenderer->Load(eSprite::OppositeCharaUp, "astronaut_b_up");
    m_pRenderer->Load(eSprite::PrimaryGoal, "primary_goal");
    m_pRenderer->Load(eSprite::OppositeGoal, "opposite_goal");
    m_pRenderer->Load(eSprite::SharedGoal, "shared_goal");
	m_pRenderer->Load(eSprite::Portal, "portal");
	m_pRenderer->Load(eSprite::PortalDestination, "portal_destination");
    m_pRenderer->Load(eSprite::MenuTitle, "menu_title");
    m_pRenderer->Load(eSprite::MenuButton, "menu_button");
    m_pRenderer->Load(eSprite::MenuButtonHover, "menu_button_hover");
    m_pRenderer->Load(eSprite::MenuSettings, "menu_settings");
    m_pRenderer->Load(eSprite::MenuInfo, "menu_info");
    m_pRenderer->Load(eSprite::Star, "star");
    m_pRenderer->EndResourceUpload();
}


void CGame::KeyboardHandler() {
    m_pKeyboard->GetState();
    if (!m_levelLoaded) return;

    // Visual-only accessibility toggle; does not affect stars or move count.
    if (m_bGameStarted && m_pKeyboard->TriggerDown(m_keyBindings.toggleVisibility))
        m_visibilityEnabled = !m_visibilityEnabled;

    if (m_bGameWon) {
        if (m_pKeyboard->TriggerDown(m_keyBindings.reset)) {
            m_obstacles.Reset();
            m_exploration.Reset(m_obstacles);
            m_bGameWon = false;
            m_bGameStarted = true;
            m_allLevelsComplete = false;
            m_facingHistory.clear();
            m_hintText.clear();
            m_previewDirection = '\0';
            ClearRoutePreview();
            m_primarySprite = eSprite::PrimaryCharaDown;
            m_oppositeSprite = eSprite::OppositeCharaDown;
        }
        if (m_pKeyboard->TriggerDown(m_keyBindings.openMenu)) {
            m_bGameWon = false;
            m_bGameLost = false;
            m_bGameStarted = false;
            m_allLevelsComplete = false;
            m_menuPage = MenuPage::Main;
        }
        else if (m_pKeyboard->TriggerDown(VK_RETURN)) {
            if (!LoadLevel(m_levelNumber + 1))
                m_allLevelsComplete = m_levelError.find("Cannot open ") == 0;
        }
        return;
    }

    if (m_bGameLost) {
        if (m_pKeyboard->TriggerDown(m_keyBindings.reset)) {
            m_obstacles.Reset();
            m_exploration.Reset(m_obstacles);
            m_bGameLost = false;
            m_bGameStarted = true;
            m_previewDirection = '\0';
            ClearRoutePreview();
            m_hintText.clear();
            m_facingHistory.clear();
            m_primarySprite = eSprite::PrimaryCharaDown;
            m_oppositeSprite = eSprite::OppositeCharaDown;
        }
        if (m_pKeyboard->TriggerDown(m_keyBindings.openMenu)) {
            m_bGameWon = false;
            m_bGameLost = false;
            m_bGameStarted = false;
            m_allLevelsComplete = false;
            m_menuPage = MenuPage::Main;
        }
        return;
    }


    if (!m_bGameStarted) {
        const bool click = m_pKeyboard->TriggerDown(VK_LBUTTON);
        if (m_menuPage == MenuPage::Main) {
            if ((click && MouseOverRect(360, 405, 342, 76)) ||
                m_pKeyboard->TriggerDown(VK_RETURN)) {
                LoadLevel(1);
            }
            else if (click && MouseOverRect(360, 305, 342, 76)) {
                m_menuPage = MenuPage::LevelSelect;
            }
            else if (click && MouseOverRect(360, 205, 342, 76)) {
                PostMessage(GetActiveWindow(), WM_CLOSE, 0, 0);
            }
            else if (click && MouseOverRect(68, 650, 66, 66)) {
                m_menuPage = MenuPage::Settings;
            }
            else if (click && MouseOverRect(652, 650, 66, 66)) {
                m_menuPage = MenuPage::HowToPlay;
            }
        }
        else if (m_menuPage == MenuPage::HowToPlay) {
            if (click && MouseOverRect(360, 115, 260, 72))
                m_menuPage = MenuPage::Main;
        }
        else if (m_menuPage == MenuPage::Settings) {
            if (click && MouseOverRect(360, 402, 342, 76)) {
                m_menuPage = MenuPage::Rebinding;
            }
            if (click && MouseOverRect(360, 325, 342, 76))
                m_showControls = !m_showControls;
            // option to delete save data
            if (click && MouseOverRect(360, 250, 342, 76)) {
                int status = std::remove("CompletedLevels\\saveData.txt");

                if (status == 0) {
                    m_saveDataStatus = "Save data deleted.";
                }
                else {
                    m_saveDataStatus = "No save data found.";
                }

                g_numStarsPerLevel = { 0, 0, 0, 0, 0, 0, 0 };
            }
            else if (click && MouseOverRect(360, 150, 260, 72))
                m_menuPage = MenuPage::Main;
        }
        else if (m_menuPage == MenuPage::Rebinding) {
            if (click && MouseOverRect(360, 150, 260, 72)) {
                m_menuPage = MenuPage::Settings;
                m_rebindingReady = false;
                m_activeRebinding = nullptr;
            }
            else {

                if (click && MouseOverRect(150, 600, 150, 72))
                    m_activeRebinding = &m_keyBindings.moveUp;
                if (click && MouseOverRect(360, 600, 150, 72))
                    m_activeRebinding = &m_keyBindings.moveDown;
                if (click && MouseOverRect(560, 600, 150, 72))
                    m_activeRebinding = &m_keyBindings.moveLeft;
                if (click && MouseOverRect(150, 500, 150, 72))
                    m_activeRebinding = &m_keyBindings.moveRight;
                if (click && MouseOverRect(360, 500, 150, 72))
                    m_activeRebinding = &m_keyBindings.reset;
                if (click && MouseOverRect(560, 500, 150, 72))
                    m_activeRebinding = &m_keyBindings.hint;
                if (click && MouseOverRect(150, 400, 150, 72))
                    m_activeRebinding = &m_keyBindings.openMenu;
                if (click && MouseOverRect(360, 400, 150, 72))
                    m_activeRebinding = &m_keyBindings.undo;
                if (click && MouseOverRect(560, 400, 150, 72))
                    m_activeRebinding = &m_keyBindings.routePreview;
                if (click && MouseOverRect(360, 305, 150, 72))
                    m_activeRebinding = &m_keyBindings.toggleVisibility;

                if (m_activeRebinding != nullptr)
                    ProcessRebinding(*m_activeRebinding);
            }
        }
        else if (m_menuPage == MenuPage::LevelSelect && click) {
            for (int level = 1; level <= 7; ++level) {
                
                float x, y;

                if (level <= 5) {
                    x = 120.0f + (level - 1) * 115.0f;
                    y = 420.0f;
                }
                // make another row for levels 6 and 7
                else {
                    x = 300.0f + (level - 6) * 115.0f;
                    y = 300.0f;
                }

                if (MouseOverRect(x, y, 90, 70)) {
                    LoadLevel(level);
                    break;
                }
            }
            if (!m_bGameStarted && MouseOverRect(360, 180, 260, 72))
                m_menuPage = MenuPage::Main;
        }
        return;
    }

    if (m_pKeyboard->TriggerDown(m_keyBindings.reset)) {
        m_obstacles.Reset();
        m_exploration.Reset(m_obstacles);
        m_facingHistory.clear();
        m_hintText.clear();
        m_previewDirection = '\0';
        ClearRoutePreview();
        m_primarySprite = eSprite::PrimaryCharaDown;
        m_oppositeSprite = eSprite::OppositeCharaDown;
        return;
    }
    if (m_pKeyboard->TriggerDown(m_keyBindings.undo)) {
        if (m_obstacles.Undo() && !m_facingHistory.empty()) {
            m_hintText.clear();
            m_previewDirection = '\0';
            ClearRoutePreview();
            m_exploration.Refresh(m_obstacles);
            const auto previousFacing = m_facingHistory.back();
            m_facingHistory.pop_back();
            m_primarySprite = previousFacing.first;
            m_oppositeSprite = previousFacing.second;
        }
        return;
    }

    // H asks the exact puzzle solver for one next move. It never moves
    // either player or modifies the undo history or move count.
    if (m_pKeyboard->TriggerDown(m_keyBindings.hint)) {
        m_previewDirection = '\0';
        const auto hint = PuzzleSolver::Solve(m_obstacles);
        if (hint.status == PuzzleSolver::Status::Solved) {
            m_hintText = hint.moves.empty() ? "Already solved" :
                "Hint: " + std::string(1, hint.moves[0]) +
                "  (" + std::to_string(hint.moves.size()) + " moves remaining)";
            if (!hint.moves.empty()) m_previewDirection = hint.moves[0];
        }
        else if (hint.status == PuzzleSolver::Status::StateLimit) {
            m_hintText = "Hint: search limit reached";
        }
        else {
            m_hintText = "Hint: no solution from here";
        }
        return;
    }

    // P previews up to four solver moves without modifying the actual board.
    // Press P again to hide the trail. A real move, Undo or Reset invalidates it.
    if (m_pKeyboard->TriggerDown(m_keyBindings.routePreview)) {
        if (!m_routeSteps.empty()) {
            ClearRoutePreview();
        }
        else {
            const auto route = PuzzleSolver::Solve(m_obstacles);
            if (route.status == PuzzleSolver::Status::Solved && !route.moves.empty()) {
                const auto prediction = RoutePreview::Predict(m_obstacles, route.moves);
                m_routeSteps = prediction.steps;
                const std::string shown = route.moves.substr(0, m_routeSteps.size());
                m_routeStatus = "ROUTE: " + shown + " (" +
                    std::to_string(route.moves.size()) + " moves to goal)";
            }
            else if (route.status == PuzzleSolver::Status::StateLimit) {
                m_routeStatus = "ROUTE: solver state limit reached";
            }
            else {
                m_routeStatus = route.moves.empty() &&
                    route.status == PuzzleSolver::Status::Solved
                    ? "ROUTE: already solved" : "ROUTE: no solution from here";
            }
        }
        return;
    }

    // back to menu
    if (m_pKeyboard->TriggerDown(m_keyBindings.openMenu)) {
        m_bGameStarted = false;
        m_bGameLost = false;
        m_bGameWon = false;
        m_allLevelsComplete = false;
    }

    if (m_pKeyboard->TriggerDown(m_keyBindings.moveUp)) {
        TryMove(-1, 0);
        m_primarySprite = eSprite::PrimaryCharaUp;
        m_oppositeSprite = eSprite::OppositeCharaDown;
    }
    else if (m_pKeyboard->TriggerDown(m_keyBindings.moveLeft)) {
        TryMove(0, -1);
        m_primarySprite = eSprite::PrimaryCharaLeft;
        m_oppositeSprite = eSprite::OppositeCharaRight;
    }
    else if (m_pKeyboard->TriggerDown(m_keyBindings.moveDown)) {
        TryMove(1, 0);
        m_primarySprite = eSprite::PrimaryCharaDown;
        m_oppositeSprite = eSprite::OppositeCharaUp;
    }
    else if (m_pKeyboard->TriggerDown(m_keyBindings.moveRight)) {
        TryMove(0, 1);
        m_primarySprite = eSprite::PrimaryCharaRight;
        m_oppositeSprite = eSprite::OppositeCharaLeft;
    }
}

void CGame::TryMove(int dr, int dc) {
    const auto now = std::chrono::steady_clock::now();

    // Don't allow movement while the screen is flashing.
    if (now < m_edgeFlashUntil)
        return;

    const GridPosition red = m_obstacles.PrimaryPosition();
    const GridPosition blue = m_obstacles.OppositePosition();

    // Calculate where each character is trying to go.
    const GridPosition redNext{
        red.row + dr,
        red.col + dc
    };

    const GridPosition blueNext{
        blue.row - dr,
        blue.col - dc
    };

    // Check whether a position is outside the board
    // or is one of the outer boundary walls.
    auto hitsEdge = [this](const GridPosition& pos) {
        const int height = m_obstacles.Height();
        const int width = m_obstacles.Width();

        if (pos.row < 0 || pos.row >= height ||
            pos.col < 0 || pos.col >= width) {
            return true;
        }

        const bool onBorder =
            pos.row == 0 ||
            pos.row == height - 1 ||
            pos.col == 0 ||
            pos.col == width - 1;

        return onBorder && m_obstacles.IsWall(pos);
        };

    // use the existing movement system.
    if (m_obstacles.TryMove(dr, dc)) {
        m_facingHistory.emplace_back(
            m_primarySprite,
            m_oppositeSprite
        );
        m_hintText.clear();
        m_previewDirection = '\0';
        ClearRoutePreview();
        m_exploration.Refresh(m_obstacles);
    }
}

Vector2 CGame::CellCenter(int row, int col) const {
    const float left = (SCREEN_WIDTH - m_obstacles.Width() * TILE_SIZE) / 2.0f;
    const float top = (SCREEN_HEIGHT - m_obstacles.Height() * TILE_SIZE) / 2.0f;
    return Vector2(left + (col + 0.5f) * TILE_SIZE,
        SCREEN_HEIGHT - (top + (row + 0.5f) * TILE_SIZE));
}


void CGame::DrawStartScreen() {
    auto drawSprite = [this](eSprite sprite, float x, float y,
        float width, float height) {
            LSpriteDesc2D desc{};
            desc.m_nSpriteIndex = static_cast<UINT>(sprite);
            desc.m_vPos = Vector2(x, y);
            desc.m_fXScale = width / m_pRenderer->GetWidth(sprite);
            desc.m_fYScale = height / m_pRenderer->GetHeight(sprite);
            desc.m_f4Tint = XMFLOAT4(1, 1, 1, 1);
            m_pRenderer->Draw(&desc);
        };

    if (m_menuPage == MenuPage::Main) {
        // A single title sprite avoids the tiny default font and allows
        // the two title colors to remain correctly spaced.
        drawSprite(eSprite::MenuTitle, 360, 580, 570, 109);
        m_pRenderer->DrawScreenText(
            "TWO ASTRONAUTS. OPPOSITE MOVES.",
            Vector2(86, 208), Colors::White);

        // The buttons are positioned using the sprite renderer's bottom-up Y.
        DrawMenuButton("PLAY", 360, 405, 342, 76, 327);
        DrawMenuButton("LEVEL SELECT", 360, 305, 342, 76, 273);
        DrawMenuButton("QUIT", 360, 205, 342, 76, 327);

        drawSprite(eSprite::MenuSettings, 68, 650, 66, 66);
        drawSprite(eSprite::MenuInfo, 652, 650, 66, 66);
        m_pRenderer->DrawScreenText(
            "SELECT A LEVEL OR PRESS ENTER TO PLAY",
            Vector2(55, 620), Colors::White);
    }
    else if (m_menuPage == MenuPage::HowToPlay) {
        m_pRenderer->DrawScreenText("HOW TO PLAY", Vector2(260, 110), Colors::Cyan);
        m_pRenderer->DrawScreenText("Move red: WASD or arrow keys", Vector2(80, 195), Colors::White);
        m_pRenderer->DrawScreenText("Blue moves in the opposite direction", Vector2(80, 245), Colors::White);
        m_pRenderer->DrawScreenText("Guide both astronauts to their goals", Vector2(80, 295), Colors::White);
        m_pRenderer->DrawScreenText("Push crates onto pressure plates", Vector2(80, 345), Colors::White);
        m_pRenderer->DrawScreenText("Z: Undo  R: Reset  H: Hint  M: Menu ", Vector2(80, 591), Colors::White);
        m_pRenderer->DrawScreenText("V: Fog  P: Route", Vector2(80, 395), Colors::White);
        DrawMenuButton("BACK", 360, 115, 260, 72, 328);
    }
    else if (m_menuPage == MenuPage::Settings) {
        m_pRenderer->DrawScreenText("SETTINGS", Vector2(290, 110), Colors::Cyan);
        m_pRenderer->DrawScreenText("GAMEPLAY OPTIONS", Vector2(242, 230), Colors::White);

        DrawMenuButton("REBIND CONTROLS", 360, 402, 342, 76, 270);

        DrawMenuButton(m_showControls ? "CONTROLS: ON" : "CONTROLS: OFF",
            360, 325, 342, 76, 270);

        DrawMenuButton("DELETE SAVE DATA", 360, 250, 342, 76, 270);
        if (!m_saveDataStatus.empty()) {
            m_pRenderer->DrawScreenText(m_saveDataStatus.c_str(), Vector2(260, 525), Colors::White);
        }

        DrawMenuButton("BACK", 360, 125, 260, 72, 328);
    }
    else if (m_menuPage == MenuPage::Rebinding) {

        DrawMenuButton("UP", 150, 600, 150, 72, 120);
        DrawMenuButton("DOWN", 360, 600, 150, 72, 320);
        DrawMenuButton("LEFT", 560, 600, 150, 72, 520);
        DrawMenuButton("RIGHT", 150, 500, 150, 72, 120);
        DrawMenuButton("RESET", 360, 500, 150, 72, 320);
        DrawMenuButton("HINT", 560, 500, 150, 72, 520);
        DrawMenuButton("MENU", 150, 400, 150, 72, 120);
        DrawMenuButton("UNDO", 360, 400, 150, 72, 320);
        DrawMenuButton("ROUTE", 560, 400, 150, 72, 520);
        DrawMenuButton("VISIBILITY", 360, 305, 150, 72, 290);
        DrawMenuButton("BACK", 360, 125, 260, 72, 328);

        if (m_activeRebinding != nullptr) {
            const std::string message = "Press a key to rebind " + std::string(GetRebindingName());

            m_pRenderer->DrawScreenText(message.c_str(), Vector2(180, 475), Colors::White);
            m_pRenderer->DrawScreenText("Pess BACK to cancel rebinding", Vector2(180, 520), Colors::White);
        }

    }
    else if (m_menuPage == MenuPage::LevelSelect) {
        m_pRenderer->DrawScreenText("SELECT LEVEL", Vector2(255, 110), Colors::Cyan);

        for (int level = 1; level <= 5; ++level) {
            const float x = 120.0f + (level - 1) * 115.0f;
            const float y = 420.0f;
            const std::string name = std::to_string(level);
            DrawMenuButton(name.c_str(), x, y, 90, 70, x - 8);
            DrawStars(level, x, y, 90, 70);
        }

        // make another row for levels 6 and 7
        for (int level = 6; level <= 7; ++level) {
            const float x = 300.0f + (level - 6) * 115.0f;
            const float y = 300.0f;
            const std::string name = std::to_string(level);
            DrawMenuButton(name.c_str(), x, y, 90, 70, x - 8);
            DrawStars(level, x, y, 90, 70);
        }
        DrawMenuButton("BACK", 360, 180, 260, 72, 328);
    }
}

void CGame::DrawStars(int level, 
    float x,
    float y,
    float width,
    float height) {
    
    if (level < 1 ||
        level > static_cast<int>(g_numStarsPerLevel.size())) {
        return;
    }

    const int starCount = g_numStarsPerLevel[level - 1];
    const float starSize = 22.0f;
    const float starSpacing = 24.0f;
    const float starsY = y - height * 0.5f - 18.0f;
    const float startX =
        x - (starCount - 1) * starSpacing * 0.5f;

    for (int star = 0; star < starCount; ++star) {
        LSpriteDesc2D desc{};
        desc.m_nSpriteIndex =
            static_cast<UINT>(eSprite::Star);
        desc.m_vPos = Vector2(
            startX + star * starSpacing,
            starsY
        );
        desc.m_fXScale =
            starSize / m_pRenderer->GetWidth(eSprite::Star);
        desc.m_fYScale =
            starSize / m_pRenderer->GetHeight(eSprite::Star);
        desc.m_f4Tint = XMFLOAT4(1, 1, 1, 1);

        m_pRenderer->Draw(&desc);
    }
}

void CGame::DrawTile(int row, int col, const XMFLOAT4& color, eSprite sprite) {
    LSpriteDesc2D tile;
    tile.m_nSpriteIndex = static_cast<UINT>(sprite);
    tile.m_vPos = CellCenter(row, col);
    tile.m_fXScale = TILE_SIZE / m_pRenderer->GetWidth(sprite);
    tile.m_fYScale = TILE_SIZE / m_pRenderer->GetHeight(sprite);
    tile.m_f4Tint = color;
    m_pRenderer->Draw(&tile);
}

void CGame::DrawCrate(int row, int col) {
    LSpriteDesc2D crate;
    crate.m_nSpriteIndex = static_cast<UINT>(eSprite::Crate);
    crate.m_vPos = CellCenter(row, col);
    crate.m_fXScale = TILE_SIZE * 0.90f / m_pRenderer->GetWidth(eSprite::Crate);
    crate.m_fYScale = TILE_SIZE * 0.90f / m_pRenderer->GetHeight(eSprite::Crate);
    crate.m_f4Tint = XMFLOAT4(1, 1, 1, 1);
    m_pRenderer->Draw(&crate);
}

void CGame::DrawCharacter(eSprite sprite, const GridPosition& position) {
    LSpriteDesc2D character;
    character.m_nSpriteIndex = static_cast<UINT>(sprite);
    character.m_vPos = CellCenter(position.row, position.col);
    character.m_fXScale = CHARACTER_SIZE / m_pRenderer->GetWidth(sprite);
    character.m_fYScale = CHARACTER_SIZE / m_pRenderer->GetHeight(sprite);
    m_pRenderer->Draw(&character);
}

void CGame::DrawGoals(const GridPosition& primaryPosition, const GridPosition& oppositePosition) {
    LSpriteDesc2D goal;
    goal.m_nSpriteIndex = static_cast<UINT>(eSprite::PrimaryGoal);
    goal.m_vPos = CellCenter(primaryPosition.row, primaryPosition.col);
    goal.m_fXScale = GOAL_SIZE / m_pRenderer->GetWidth(eSprite::PrimaryGoal);
    goal.m_fYScale = GOAL_SIZE / m_pRenderer->GetHeight(eSprite::PrimaryGoal);
    m_pRenderer->Draw(&goal);

    goal.m_nSpriteIndex = static_cast<UINT>(eSprite::OppositeGoal);
    goal.m_vPos = CellCenter(oppositePosition.row, oppositePosition.col);
    goal.m_fXScale = GOAL_SIZE / m_pRenderer->GetWidth(eSprite::OppositeGoal);
    goal.m_fYScale = GOAL_SIZE / m_pRenderer->GetHeight(eSprite::OppositeGoal);
    m_pRenderer->Draw(&goal);
}

void CGame::DrawSharedGoal(const GridPosition& position) {
    LSpriteDesc2D goal;
    goal.m_nSpriteIndex = static_cast<UINT>(eSprite::SharedGoal);
    goal.m_vPos = CellCenter(position.row, position.col);
    goal.m_fXScale = GOAL_SIZE / m_pRenderer->GetWidth(eSprite::SharedGoal);
    goal.m_fYScale = GOAL_SIZE / m_pRenderer->GetHeight(eSprite::SharedGoal);
    m_pRenderer->Draw(&goal);
}

void CGame::DrawGameGrid() {
    const XMFLOAT4 gray(0.35f, 0.35f, 0.35f, 1.0f);
    const XMFLOAT4 lightGray(0.65f, 0.65f, 0.65f, 1.0f);
    const XMFLOAT4 white(1, 1, 1, 1);

    LSpriteDesc2D background;
    background.m_nSpriteIndex = static_cast<UINT>(eSprite::Background);
    background.m_vPos = Vector2(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f);
    m_pRenderer->Draw(&background);

    for (int row = 0; row < m_obstacles.Height(); ++row) {
        for (int col = 0; col < m_obstacles.Width(); ++col) {
            const GridPosition pos{ row, col };
            if (m_obstacles.IsWall(pos)) {
                DrawTile(row, col, white, eSprite::Wall);
            }
            else if (m_obstacles.IsDoor(pos)) {
                DrawTile(row, col, m_obstacles.IsDoorOpen()
                    ? XMFLOAT4(0.16f, 0.75f, 0.34f, 1.0f)
                    : XMFLOAT4(0.86f, 0.15f, 0.18f, 1.0f));
            }
            else if (m_obstacles.IsPlate(pos)) {
                DrawTile(row, col, m_obstacles.IsPlateOccupied(pos)
                    ? XMFLOAT4(0.15f, 0.85f, 0.24f, 1.0f)
                    : XMFLOAT4(0.97f, 0.70f, 0.13f, 1.0f));
            }
            else if (m_obstacles.IsIceTile(pos)) {
                DrawTile(row, col, XMFLOAT4(1, 1, 1, 1), eSprite::Ice);
            }
            else if (m_obstacles.IsPortal(pos)) {
                DrawTile(row, col, XMFLOAT4(1, 1, 1, 1), eSprite::Portal);
            }
            else if (m_obstacles.IsPortalDestination(pos)) {
                DrawTile(row, col, XMFLOAT4(1, 1, 1, 1), eSprite::PortalDestination);
			}
            // make sure to draw the tiles under goals and start positions
            else if (m_obstacles.IsTile(pos) || m_obstacles.IsPrimaryGoal(pos) || m_obstacles.IsOppositeGoal(pos) || m_obstacles.IsSharedGoal(pos) 
                        || m_obstacles.IsPrimaryStart(pos) || m_obstacles.IsOppositeStart(pos) || m_obstacles.IsCrateStart(pos)) {
                DrawTile(row, col, (row + col) % 2 == 0 ? gray : lightGray);
            }
        }
    }
    if (m_obstacles.GetisSharedGoal()) {
        DrawSharedGoal(m_obstacles.SharedGoal());
    }
    DrawGoals(m_obstacles.PrimaryGoal(), m_obstacles.OppositeGoal());
    for (int row = 0; row < m_obstacles.Height(); ++row)
        for (int col = 0; col < m_obstacles.Width(); ++col)
            if (m_obstacles.IsCrate({ row, col })) DrawCrate(row, col);
}

void CGame::DrawVisibilityOverlay() {
    if (!m_visibilityEnabled) return;
    // Draw over the actors as well as goals and crates: unscouted secrets stay
    // hidden until either astronaut approaches. The UI is drawn afterwards.
    for (int row = 0; row < m_obstacles.Height(); ++row) {
        for (int col = 0; col < m_obstacles.Width(); ++col) {
            if (m_exploration.IsVisible(row, col)) continue;
            if (m_exploration.IsExplored(row, col)) {
                DrawTile(row, col, XMFLOAT4(0.14f, 0.19f, 0.30f, 0.87f));
            }
            else {
                DrawTile(row, col, XMFLOAT4(0.025f, 0.035f, 0.075f, 1.0f));
            }
        }
    }
}

void CGame::DrawHintGhosts() {
    if (m_previewDirection == '\0') return;
    const MovePreview::Result hint = MovePreview::Simulate(m_obstacles, m_previewDirection);
    if (!hint.accepted) return;

    // Indicate where crates are leaving as well as where they will land.
    for (const auto& source : hint.movedCrateSources)
        DrawTile(source.row, source.col, XMFLOAT4(0.92f, 0.38f, 0.44f, 0.70f));
    for (const auto& crate : hint.movedCrates) {
        DrawTile(crate.row, crate.col, XMFLOAT4(0.96f, 0.76f, 0.19f, 0.76f));
    }

    const auto ghost = [this](eSprite sprite, const GridPosition& location,
        const XMFLOAT4& tint) {
        if (location.row < 0 || location.col < 0 ||
            location.row >= m_obstacles.Height() ||
            location.col >= m_obstacles.Width()) return;
        LSpriteDesc2D desc{};
        desc.m_nSpriteIndex = static_cast<UINT>(sprite);
        desc.m_vPos = CellCenter(location.row, location.col);
        desc.m_fXScale = CHARACTER_SIZE / m_pRenderer->GetWidth(sprite);
        desc.m_fYScale = CHARACTER_SIZE / m_pRenderer->GetHeight(sprite);
        desc.m_f4Tint = tint;
        m_pRenderer->Draw(&desc);
    };

    eSprite redSprite = eSprite::PrimaryCharaDown;
    eSprite blueSprite = eSprite::OppositeCharaUp;
    switch (m_previewDirection) {
    case 'W': redSprite = eSprite::PrimaryCharaUp;
        blueSprite = eSprite::OppositeCharaDown; break;
    case 'A': redSprite = eSprite::PrimaryCharaLeft;
        blueSprite = eSprite::OppositeCharaRight; break;
    case 'S': redSprite = eSprite::PrimaryCharaDown;
        blueSprite = eSprite::OppositeCharaUp; break;
    case 'D': redSprite = eSprite::PrimaryCharaRight;
        blueSprite = eSprite::OppositeCharaLeft; break;
    default: return;
    }
    const GridPosition red = m_obstacles.PrimaryPosition();
    const GridPosition blue = m_obstacles.OppositePosition();
    if (red.row != hint.primary.row || red.col != hint.primary.col)
        ghost(redSprite, hint.primary, XMFLOAT4(1.0f, 0.62f, 0.62f, 0.78f));
    if (blue.row != hint.opposite.row || blue.col != hint.opposite.col)
        ghost(blueSprite, hint.opposite, XMFLOAT4(0.55f, 0.84f, 1.0f, 0.78f));
}

void CGame::DrawRouteOverlay() {
    // A numbered sequence of translucent astronaut positions. Predicted route
    // positions are computed from a COPY, never from the live board.
    for (std::size_t i = 0; i < m_routeSteps.size(); ++i) {
        const auto& step = m_routeSteps[i];
        const float opacity = 0.70f - 0.12f * static_cast<float>(i);
        const auto drawStep = [this, i, opacity](const GridPosition& pos,
            eSprite sprite, const XMFLOAT4& tint) {
            if (pos.row < 0 || pos.col < 0 ||
                pos.row >= m_obstacles.Height() || pos.col >= m_obstacles.Width())
                return;
            LSpriteDesc2D desc{};
            desc.m_nSpriteIndex = static_cast<UINT>(sprite);
            desc.m_vPos = CellCenter(pos.row, pos.col);
            desc.m_fXScale = CHARACTER_SIZE * 0.63f / m_pRenderer->GetWidth(sprite);
            desc.m_fYScale = CHARACTER_SIZE * 0.63f / m_pRenderer->GetHeight(sprite);
            desc.m_f4Tint = XMFLOAT4(tint.x, tint.y, tint.z, opacity);
            m_pRenderer->Draw(&desc);
            const Vector2 center = CellCenter(pos.row, pos.col);
            const std::string number = std::to_string(i + 1);
            m_pRenderer->DrawScreenText(number.c_str(),
                Vector2(center.x - 7.0f, SCREEN_HEIGHT - center.y - 14.0f), Colors::White);
        };
        for (const auto& source : step.crateSources)
            DrawTile(source.row, source.col, XMFLOAT4(0.85f, 0.36f, 0.36f, 0.38f));
        for (const auto& dest : step.crateDestinations)
            DrawTile(dest.row, dest.col, XMFLOAT4(0.95f, 0.78f, 0.22f, 0.42f));
        drawStep(step.primary, eSprite::PrimaryCharaDown,
            XMFLOAT4(1.0f, 0.35f, 0.35f, opacity));
        drawStep(step.opposite, eSprite::OppositeCharaUp,
            XMFLOAT4(0.40f, 0.78f, 1.0f, opacity));
    }
}

void CGame::RenderFrame() {
    m_pRenderer->BeginFrame();
    if (!m_levelLoaded) {
        m_pRenderer->DrawScreenText("ERROR: Level file not found or invalid", Vector2(35, 360), Colors::White);
        m_pRenderer->DrawScreenText("Check Levels/level01.txt", Vector2(35, 325), Colors::White);
    }
    else if (!m_bGameStarted && !m_bGameWon) {
        DrawStartScreen();
    }
    else {
        DrawGameGrid();
        DrawCharacter(m_primarySprite, m_obstacles.PrimaryPosition());
        DrawCharacter(m_oppositeSprite, m_obstacles.OppositePosition());
        DrawVisibilityOverlay();
        DrawRouteOverlay();
        DrawHintGhosts();
        std::string hud = "Level " + std::to_string(m_levelNumber) +
            "  Moves: " + std::to_string(m_obstacles.MoveCount());

        m_pRenderer->DrawScreenText(hud.c_str(), Vector2(38, 666), Colors::White);
        const int best = m_progress.BestMoves(m_levelNumber, m_levelFingerprint);
        const std::string stats = "Par: " +
            (m_levelPar >= 0 ? std::to_string(m_levelPar) : "?") +
            "  Best: " + (best >= 0 ? std::to_string(best) : "--");
        m_pRenderer->DrawScreenText(stats.c_str(), Vector2(38, 628), Colors::White);
        if (m_showControls) {
            m_pRenderer->DrawScreenText("Z: Undo  R: Reset  H: Hint  M: Menu ", Vector2(38, 75), Colors::White);
            m_pRenderer->DrawScreenText("V: Fog  P: Route", Vector2(38, 591), Colors::White);
        }
        const int total = m_exploration.TotalCount();
        const int exploredPercent = total > 0
            ? (100 * m_exploration.ExploredCount()) / total : 0;
        const std::string visionHud = m_visibilityEnabled
            ? "FLASHLIGHT ON  Scouted: " +
                std::to_string(m_exploration.ExploredCount()) + "/" +
                std::to_string(total) + " (" +
                std::to_string(exploredPercent) + "%)"
            : "FLASHLIGHT OFF  (V to enable)";
        m_pRenderer->DrawScreenText(visionHud.c_str(), Vector2(38, 25), Colors::Cyan);
        if (m_previewDirection != '\0') {
            const auto ghost = MovePreview::Simulate(m_obstacles, m_previewDirection);
            const char* message = ghost.wouldLose
                ? "GHOST WARNING: this move would lose"
                : "GHOST: translucent astronauts show the next hint move";
            m_pRenderer->DrawScreenText(message, Vector2(38, 515), Colors::White);
        }
        if (!m_hintText.empty())
            m_pRenderer->DrawScreenText(m_hintText.c_str(), Vector2(38, 554), Colors::White);
        if (!m_routeStatus.empty())
            m_pRenderer->DrawScreenText(m_routeStatus.c_str(), Vector2(38, 443), Colors::Cyan);
        if (m_bGameWon) {
            const char* message = m_allLevelsComplete ? "ALL LEVELS COMPLETE!" :
                (!m_levelError.empty() ? "NEXT LEVEL FILE INVALID" :
                    "LEVEL COMPLETE! ENTER: NEXT");
            m_pRenderer->DrawScreenText(message, Vector2(130, 355), Colors::White);
            const std::string rating = m_winStars > 0
                ? "Stars: " + std::to_string(m_winStars) + "/3"
                : "Stars: unavailable (no par)";
            m_pRenderer->DrawScreenText(rating.c_str(), Vector2(130, 315), Colors::White);
            if (m_scoreSaveFailed)
                m_pRenderer->DrawScreenText("Best score not saved", Vector2(130, 275), Colors::White);
        }
        if (isGameLost()) {
            m_pRenderer->DrawScreenText("GAME LOST! R: RESET M: MENU", Vector2(130, 355), Colors::White);
        }
    }
    m_pRenderer->EndFrame();
}

void CGame::ProcessFrame() {
    KeyboardHandler();
    if (m_bGameStarted && !m_bGameWon && IsGameWon()) {
        GameWon();
    }
    else if (m_bGameStarted && !m_bGameLost && isGameLost()) {
        GameLost();
    }
    RenderFrame();
}

bool CGame::IsGameWon() const { return m_obstacles.IsWon(); }


// if level is won achieve one star
void CGame::GameWon() {
    ClearRoutePreview();
    m_bGameWon = true;
    m_bGameLost = false;
    m_winStars = LevelProgress::StarsFor(m_obstacles.MoveCount(), m_levelPar);
    m_progress.RecordCompletion(
        m_levelNumber, m_levelFingerprint, m_obstacles.MoveCount());

	// Update the global star count if the player earned more stars than before.
    if (m_winStars > g_numStarsPerLevel.at(m_levelNumber - 1)) {
        g_numStarsPerLevel.at(m_levelNumber - 1) = m_winStars;
        SaveLevelCompletion(m_levelNumber);
	}
}

bool CGame::isGameLost() const { return m_obstacles.IsLost(); }

void CGame::GameLost() {
    ClearRoutePreview();
    m_bGameLost = true;
    m_bGameWon = false;
}

void CGame::Release() {
    delete m_pRenderer;
    m_pRenderer = nullptr;
}

void CGame::ProcessRebinding(unsigned short& keyBinding) {
    static bool previousState[256] = {};
    bool anyKeyDown = false;

    for (int key = 0; key < 256; ++key) {
        const bool isDown =
            (GetAsyncKeyState(key) & 0x8000) != 0;

        if (isDown) {
            anyKeyDown = true;
        }
    }

    for (int key = 8; key < 256; ++key) {
        const bool isDown =
            (GetAsyncKeyState(key) & 0x8000) != 0;

        const bool wasDown = previousState[key];

        if (isDown && !wasDown && key != VK_ESCAPE) {
            const unsigned short newBinding =
                static_cast<unsigned short>(key);

            if (!IsKeyAlreadyBound(newBinding) ||
                newBinding == keyBinding) {
                keyBinding = newBinding;
                CancelRebinding();
            }

            break;
        }
    }

    for (int key = 0; key < 256; ++key) {
        previousState[key] =
            (GetAsyncKeyState(key) & 0x8000) != 0;
    }

	SaveKeyBindings();
}

void CGame::CancelRebinding() {
    m_activeRebinding = nullptr;
    m_rebindingReady = false;
}

bool CGame::IsKeyAlreadyBound(unsigned short key) const {
    return key == m_keyBindings.moveUp ||
        key == m_keyBindings.moveDown ||
        key == m_keyBindings.moveLeft ||
        key == m_keyBindings.moveRight ||
        key == m_keyBindings.reset ||
        key == m_keyBindings.hint ||
        key == m_keyBindings.openMenu ||
        key == m_keyBindings.undo ||
        key == m_keyBindings.routePreview ||
        key == m_keyBindings.toggleVisibility;
}

const char* CGame::GetRebindingName() const {
    if (m_activeRebinding == &m_keyBindings.moveUp) {
        return "Move Up";
    }

    if (m_activeRebinding == &m_keyBindings.moveDown) {
        return "Move Down";
    }

    if (m_activeRebinding == &m_keyBindings.moveLeft) {
        return "Move Left";
    }

    if (m_activeRebinding == &m_keyBindings.moveRight) {
        return "Move Right";
    }

    if (m_activeRebinding == &m_keyBindings.reset) {
        return "Reset";
    }

    if (m_activeRebinding == &m_keyBindings.hint) {
        return "Hint";
    }

    if (m_activeRebinding == &m_keyBindings.openMenu) {
        return "Open Menu";
    }

    if (m_activeRebinding == &m_keyBindings.undo) {
        return "Undo";
    }

    if (m_activeRebinding == &m_keyBindings.routePreview) {
        return "Route Preview";
    }

    if (m_activeRebinding == &m_keyBindings.toggleVisibility) {
        return "Toggle Visibility";
    }

    return "Unknown Action";
}

bool CGame::LoadKeyBindings() {
    std::ifstream keyBindings("SaveData\\keyBindings.txt");
    if (!keyBindings.is_open()) { return false; }

    while (true) {
        std::string temp;
        keyBindings >> temp;

        if (temp == "moveUp=") {
			keyBindings >> temp;
			m_keyBindings.moveUp = static_cast<unsigned short>(temp[0]);
        }
        if (temp == "moveLeft=") {
            keyBindings >> temp;
            m_keyBindings.moveLeft = static_cast<unsigned short>(temp[0]);
		}
        if (temp == "moveDown=") {
            keyBindings >> temp;
            m_keyBindings.moveDown = static_cast<unsigned short>(temp[0]);
        }
        if (temp == "moveRight=") {
            keyBindings >> temp;
            m_keyBindings.moveRight = static_cast<unsigned short>(temp[0]);
        }
        if (temp == "reset=") {
            keyBindings >> temp;
            m_keyBindings.reset = static_cast<unsigned short>(temp[0]);
        }
        if (temp == "hint=") {
            keyBindings >> temp;
            m_keyBindings.hint = static_cast<unsigned short>(temp[0]);
        }
        if (temp == "openMenu=") {
            keyBindings >> temp;
            m_keyBindings.openMenu = static_cast<unsigned short>(temp[0]);
        }
        if (temp == "undo=") {
            keyBindings >> temp;
            m_keyBindings.undo = static_cast<unsigned short>(temp[0]);
        }
        if (temp == "routePreview=") {
            keyBindings >> temp;
            m_keyBindings.routePreview = static_cast<unsigned short>(temp[0]);
        }
        if (temp == "toggleVisibility=") {
            keyBindings >> temp;
            m_keyBindings.toggleVisibility = static_cast<unsigned short>(temp[0]);
        }
        if (keyBindings.eof()) {
            break;
        }

    }
}

void CGame::SaveKeyBindings() {
    std::ofstream keyBindings("SaveData\\keyBindings.txt");

	keyBindings << "moveUp= " << static_cast<char>(m_keyBindings.moveUp) << "\n";
	keyBindings << "moveLeft= " << static_cast<char>(m_keyBindings.moveLeft) << "\n";
    keyBindings << "moveDown= " << static_cast<char>(m_keyBindings.moveDown) << "\n";
	keyBindings << "moveRight= " << static_cast<char>(m_keyBindings.moveRight) << "\n";
	keyBindings << "reset= " << static_cast<char>(m_keyBindings.reset) << "\n";
	keyBindings << "hint= " << static_cast<char>(m_keyBindings.hint) << "\n";
	keyBindings << "openMenu= " << static_cast<char>(m_keyBindings.openMenu) << "\n";
	keyBindings << "undo= " << static_cast<char>(m_keyBindings.undo) << "\n";
	keyBindings << "routePreview= " << static_cast<char>(m_keyBindings.routePreview) << "\n";
	keyBindings << "toggleVisibility= " << static_cast<char>(m_keyBindings.toggleVisibility) << "\n";
}