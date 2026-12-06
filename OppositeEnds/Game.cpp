#include "Game.h"
#include "ComponentIncludes.h"

#include <Windows.h>
#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

using AudioEffect = AudioManager::Effect;
using AudioMusic = AudioManager::Music;

// Shared victory-button geometry: sprite positions and mouse hit tests use
// bottom-up logical screen coordinates, unlike DrawScreenText.
namespace {
    constexpr float kVictoryNextX = 360.0f;
    constexpr float kVictoryNextY = 190.0f;
    constexpr float kVictoryNextWidth = 342.0f;
    constexpr float kVictoryNextHeight = 72.0f;
    constexpr float kVictoryRetryX = 215.0f;
    constexpr float kVictorySelectX = 505.0f;
    constexpr float kVictorySecondaryY = 105.0f;
    constexpr float kVictorySecondaryWidth = 260.0f;
    constexpr float kVictorySecondaryHeight = 62.0f;
    constexpr float kTutorialButtonX = 360.0f;
    constexpr float kTutorialButtonY = 135.0f;
    constexpr float kTutorialButtonWidth = 342.0f;
    constexpr float kTutorialButtonHeight = 72.0f;
    constexpr int kTutorialCount = 6;
    constexpr int kCampaignLevelCount = 15;
    constexpr const char* kScoreFile = "OppositeEnds_scores.txt";
    constexpr int kLevelSelectColumns = 5;
    constexpr float kLevelSelectWidth = 90.0f;
    constexpr float kLevelSelectHeight = 60.0f;
    constexpr float kLevelSelectBackY = 90.0f;

    // Settings menu geometry shared by rendering and mouse hit testing.
    constexpr float kSettingsButtonX = 360.0f;
    constexpr float kSettingsButtonWidth = 342.0f;
    constexpr float kSettingsButtonHeight = 76.0f;
    constexpr float kSettingsRebindY = 315.0f;
    constexpr float kSettingsDeleteSaveY = 225.0f;
    constexpr float kSettingsFogY = 570.0f;
    constexpr float kSettingsMusicY = 480.0f;
    constexpr float kSettingsEffectsY = 400.0f;
    constexpr float kSettingsBackY = 115.0f;
    constexpr float kSettingsBackWidth = 260.0f;
    constexpr float kSettingsBackHeight = 70.0f;

    // Rebinding menu back-button geometry.
    constexpr float kRebindingBackY = 125.0f;
    constexpr float kRebindingBackWidth = 260.0f;
    constexpr float kRebindingBackHeight = 72.0f;

    // Use the same positions for rendering and mouse hit testing.
    Vector2 LevelSelectPosition(int level) {
        const int index = level - 1;
        return Vector2(130.0f + (index % kLevelSelectColumns) * 115.0f,
            462.0f - (index / kLevelSelectColumns) * 120.0f);
    }
    constexpr float kDeathDurationSeconds = 0.65f;
    constexpr float kDeathShakePixels = 7.0f;
    constexpr int kDeathParticleCount = 24;

    // Pause buttons use bottom-up logical coordinates, shared with hit tests.
    constexpr float kPauseX = 360.0f;
    constexpr float kPauseWidth = 342.0f;
    constexpr float kPauseHeight = 66.0f;
    constexpr float kPauseResumeY = 505.0f;
    constexpr float kPauseRestartY = 415.0f;
    constexpr float kPauseSettingsY = 325.0f;
    constexpr float kPauseLevelsY = 235.0f;
    constexpr float kPauseMenuY = 145.0f;
    constexpr float kKeysX = 640.0f;
    constexpr float kKeysY = 555.0f;
    constexpr float kKeysWidth = 140.0f;
    constexpr float kKeysHeight = 42.0f;

    // Glyph metrics extracted from Media/fonts/AverageSans_24.spritefont.
    // Measure visible glyph bounds instead of assuming a fixed character width.
    struct GlyphMetrics { int width, xOffset, xAdvance; };
    static constexpr GlyphMetrics glyphs[] = {
            {1, 21, -13}, {4, 7, -3}, {8, 5, -4}, {16, 5, -4}, {14, 6, -3},
            {24, 6, -5}, {20, 6, -4}, {4, 5, -5}, {9, 7, -5}, {8, 6, -3},
            {13, 6, -4}, {16, 5, -4}, {5, 5, -3}, {10, 6, -5}, {4, 6, -5},
            {9, 5, -5}, {15, 7, -3}, {9, 5, -2}, {14, 6, -3}, {14, 6, -3},
            {16, 5, -5}, {14, 6, -4}, {15, 7, -4}, {14, 6, -5}, {14, 7, -3},
            {15, 6, -3}, {4, 6, -5}, {6, 5, -4}, {15, 6, -4}, {16, 5, -4},
            {15, 6, -4}, {10, 6, -4}, {23, 7, -4}, {20, 5, -5}, {15, 7, -4},
            {18, 6, -4}, {19, 7, -4}, {14, 7, -4}, {13, 7, -4}, {19, 6, -3},
            {18, 7, -3}, {4, 7, -3}, {8, 3, -2}, {16, 7, -5}, {13, 7, -5},
            {24, 7, -3}, {19, 7, -3}, {22, 6, -4}, {14, 7, -4}, {22, 6, -4},
            {16, 7, -5}, {14, 6, -4}, {16, 5, -5}, {17, 7, -3}, {19, 5, -5},
            {28, 5, -5}, {21, 5, -5}, {18, 5, -5}, {18, 6, -5}, {8, 7, -4},
            {9, 5, -5}, {8, 6, -3}, {15, 6, -4}, {15, 5, -5}, {7, 4, -2},
            {12, 6, -3}, {14, 7, -4}, {12, 6, -5}, {14, 6, -3}, {13, 6, -4},
            {11, 5, -6}, {15, 5, -5}, {13, 7, -3}, {4, 7, -3}, {9, 2, -3},
            {13, 7, -5}, {3, 7, -3}, {22, 7, -3}, {13, 7, -3}, {14, 6, -4},
            {14, 7, -4}, {14, 6, -3}, {8, 7, -5}, {11, 6, -5}, {10, 6, -5},
            {13, 7, -3}, {14, 5, -5}, {21, 5, -5}, {15, 5, -6}, {15, 4, -5},
            {13, 5, -4}, {9, 7, -5}, {3, 8, -2}, {10, 5, -4}, {16, 5, -4},
    };
    float CenteredTextX(const char* text, float center) {
        float pen = 0.0f;
        float left = 0.0f, right = 0.0f;
        bool visible = false;
        for (const char* p = text; *p; ++p) {
            const unsigned char c = static_cast<unsigned char>(*p);
            const auto& g = glyphs[(c >= 32 && c <= 126 ? c : '?') - 32];
            pen += static_cast<float>(g.xOffset);
            if (pen < 0.0f) pen = 0.0f;
            if (c != ' ') {
                if (!visible || pen < left) left = pen;
                if (!visible || pen + g.width > right) right = pen + g.width;
                visible = true;
            }
            pen += static_cast<float>(g.width + g.xAdvance);
        }
        return center - (left + right) * 0.5f;
    }


    struct LevelTutorial {
        const char* title;
        const char* lines[4];
    };
    // Matched to Levels/level01.txt through level06.txt.
    constexpr LevelTutorial kTutorials[kTutorialCount] = {
        { "OPPOSITE MOVEMENT", {
            "Use WASD to move red.",
            "Blue moves in the opposite direction.",
            "Both astronauts must reach their own goals.",
            nullptr } },
        { "ICE AND WALLS", {
            "Walls block movement.",
            "Step onto ice to slide in that direction.",
            "You stop at an obstacle or leave the ice.",
            "One astronaut can move while the other is blocked." } },
        { "EMPTY SPACE", {
            "Stay on the solid floor tiles.",
            "Moving into a gap or off the board is fatal.",
            "Watch both astronauts before every move.",
            nullptr } },
        { "PUSHABLE CRATES", {
            "Walk into a crate to push it forward.",
            "The space beyond it must be free and solid.",
            "Crates slide when pushed onto ice.",
            "You cannot pull crates." } },
        { "PRESSURE PLATES AND DOORS", {
            "Red doors are closed barriers you cannot cross.",
            "Stand on a yellow plate or push a crate onto it.",
            "A pressed plate turns green and opens the doors.",
            "Keep a plate pressed to hold the doors open." } },
        { "TELEPORTATION PORTALS", {
            "Step onto a portal to prepare to teleport.",
            "Your next move sends you to its matching exit.",
            "If the exit is blocked, movement is normal.",
            "Crates can teleport when pushed into a portal." } }
    };

	// Return a readable name for a virtual-key code
    std::string KeyDisplayName(unsigned short key) {
        switch (key) {
        case VK_UP:
            return "UP ARROW";
        case VK_DOWN:
            return "DOWN ARROW";
        case VK_LEFT:
            return "LEFT ARROW";
        case VK_RIGHT:
            return "RIGHT ARROW";
        case VK_ESCAPE:
            return "ESCAPE";
        case VK_RETURN:
            return "ENTER";
        case VK_SPACE:
            return "SPACE";
        case VK_TAB:
            return "TAB";
        }
        if (key >= 'A' && key <= 'Z')
            return std::string(1, static_cast<char>(key));

        char keyName[64]{};
        const UINT scanCode = MapVirtualKeyA(key, MAPVK_VK_TO_VSC);

        if (scanCode != 0 &&
            GetKeyNameTextA(static_cast<LONG>(scanCode) << 16,
                keyName, sizeof(keyName))) {
            return keyName;
        }

        return "UNKNOWN KEY";
    }
}

std::vector<int> g_numStarsPerLevel(kCampaignLevelCount, 0);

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
    LoadKeyBindings();
    m_progress.Load(kScoreFile);
    LoadLevelCompletion();
    RefreshLevelUnlocks();
    m_levelLoaded = LoadLevel(1);
    m_bGameStarted = false;
    m_bGameWon = false;
    m_audio.Initialize();
    m_audio.SetMusic(AudioMusic::Menu);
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
    float x, float y, float width, float height, float textX, bool enabled) {
    const bool hover = enabled && MouseOverRect(x, y, width, height);
    const eSprite sprite = hover ? eSprite::MenuButtonHover : eSprite::MenuButton;

    LSpriteDesc2D button{};
    button.m_nSpriteIndex = static_cast<UINT>(sprite);
    button.m_vPos = Vector2(x, y);
    button.m_fXScale = width / m_pRenderer->GetWidth(sprite);
    button.m_fYScale = height / m_pRenderer->GetHeight(sprite);
    button.m_f4Tint = enabled ? XMFLOAT4(1, 1, 1, 1) :
        XMFLOAT4(0.58f, 0.58f, 0.58f, 1.0f);
    m_pRenderer->Draw(&button);

    // The sprite position uses bottom-up Y, whereas DrawScreenText is top-down.
    // Offset the text by approximately half of the 24px spritefont height.
    const float textTop = SCREEN_HEIGHT - y - 13.0f;
    m_pRenderer->DrawScreenText(label, Vector2(textX, textTop),
        enabled ? Colors::White : Colors::Gray);
}

// Calculate the contiguous campaign unlock frontier from saved completions.
// BestMoves is valid even when a completed level has no star rating.
void CGame::RefreshLevelUnlocks() {
    m_highestUnlockedLevel = 1;
    if (!ENFORCE_LEVEL_UNLOCKS) return;

    const int count = kCampaignLevelCount;
    const std::string prefixes[] = { "", "../", "../../", "../../../" };
    for (int level = 1; level < count; ++level) {
        std::ostringstream name;
        name << "Levels/level" << std::setfill('0') << std::setw(2) << level << ".txt";
        std::uint64_t fingerprint = 0;
        for (const auto& prefix : prefixes) {
            fingerprint = LevelProgress::FingerprintFile(prefix + name.str());
            if (fingerprint != 0) break;
        }
        if (fingerprint == 0 || m_progress.BestMoves(level, fingerprint) < 0)
            break;
        m_highestUnlockedLevel = level + 1;
    }
}

bool CGame::IsLevelUnlocked(int level) const {
    return level >= 1 && level <= kCampaignLevelCount &&
        (!ENFORCE_LEVEL_UNLOCKS || level <= m_highestUnlockedLevel);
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
            m_moveAnimationDuration = std::chrono::milliseconds(0);
            m_pausePage = PausePage::None;
            m_showControls = false;
            m_levelNumber = number;
            m_showLevelTutorial = number >= 1 && number <= kTutorialCount &&
                !m_tutorialSeen[number - 1];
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

            m_minimumMoves = m_levelPar;

            return true;
        }
        // A found but invalid file is an error, not a missing next level.
        if (error.find("Cannot open ") != 0) break;
    }
    m_levelError = error;
    return false;
}

// Derive displayed stars from the same records that control unlocks.
void CGame::LoadLevelCompletion() {
    g_numStarsPerLevel.assign(kCampaignLevelCount, 0);
    const std::string prefixes[] = { "", "../", "../../", "../../../" };
    for (int level = 1; level <= kCampaignLevelCount; ++level) {
        std::ostringstream name;
        name << "Levels/level" << std::setfill('0') << std::setw(2) << level << ".txt";
        for (const auto& prefix : prefixes) {
            const std::string path = prefix + name.str();
            const auto fingerprint = LevelProgress::FingerprintFile(path);
            if (fingerprint == 0) continue;
            const int best = m_progress.BestMoves(level, fingerprint);
            if (best >= 0) {
                ObstacleSystem board;
                if (board.LoadFromFile(path)) {
                    const auto par = PuzzleSolver::Solve(board, 20000);
                    if (par.status == PuzzleSolver::Status::Solved)
                        g_numStarsPerLevel[level - 1] = LevelProgress::StarsFor(
                            best, static_cast<int>(par.moves.size()));
                }
            }
            break;
        }
    }
}

bool CGame::ResetSaveData() {
    if (!m_progress.DeleteSave(kScoreFile)) {
        m_saveDataStatus = "Could not delete save data.";
        return false;
    }
    // delete both save data and key bindings
    std::remove("SaveData\\saveData.txt");
	std::remove("SaveData\\keyBindings.txt");
    g_numStarsPerLevel.assign(kCampaignLevelCount, 0);
    RefreshLevelUnlocks();
    m_saveDataStatus = "Save data deleted.";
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
    // Ignore actions until the fatal move and its visual effect finish.
    if (IsDeathAnimating()) return;

    // A lesson is modal: dismissing it cannot also move an astronaut.
    // Initialize preloads level 1, so only intercept after Play/Level Select.
    if (m_bGameStarted && m_showLevelTutorial) {
        const bool click = m_pKeyboard->TriggerDown(VK_LBUTTON);
        if (m_pKeyboard->TriggerDown(VK_RETURN) ||
            (click && MouseOverRect(kTutorialButtonX, kTutorialButtonY,
                kTutorialButtonWidth, kTutorialButtonHeight))) {
            m_audio.Play(AudioEffect::Click);
            if (m_levelNumber >= 1 && m_levelNumber <= kTutorialCount)
                m_tutorialSeen[m_levelNumber - 1] = true;
            m_showLevelTutorial = false;
        }
        else if (m_pKeyboard->TriggerDown(VK_ESCAPE)) {
            m_audio.Play(AudioEffect::Click);
            m_showLevelTutorial = false;
            m_bGameStarted = false;
            m_menuPage = MenuPage::LevelSelect;
        }
        return;
    }

    if (m_bGameWon) {
        const bool click = m_pKeyboard->TriggerDown(VK_LBUTTON);
        const bool retry = m_pKeyboard->TriggerDown(m_keyBindings.reset) ||
            (click && MouseOverRect(kVictoryRetryX, kVictorySecondaryY,
                kVictorySecondaryWidth, kVictorySecondaryHeight));
        const bool select = m_pKeyboard->TriggerDown(m_keyBindings.openMenu) ||
            (click && MouseOverRect(kVictorySelectX, kVictorySecondaryY,
                kVictorySecondaryWidth, kVictorySecondaryHeight));
        const bool next = m_pKeyboard->TriggerDown(VK_RETURN) ||
            (click && MouseOverRect(kVictoryNextX, kVictoryNextY,
                kVictoryNextWidth, kVictoryNextHeight));
        const bool finalLevel = m_levelNumber >=
            static_cast<int>(g_numStarsPerLevel.size());

        if (retry) {
            m_audio.Play(AudioEffect::Reset);
            m_obstacles.Reset();
            m_exploration.Reset(m_obstacles);
            m_bGameWon = false;
            m_bGameStarted = true;
            m_allLevelsComplete = false;
            m_levelError.clear();
            m_facingHistory.clear();
            m_hintText.clear();
            m_previewDirection = '\0';
            ClearRoutePreview();
            m_primarySprite = eSprite::PrimaryCharaDown;
            m_oppositeSprite = eSprite::OppositeCharaDown;
        }
        else if (select ||
            (next && (finalLevel || m_allLevelsComplete))) {
            m_audio.Play(AudioEffect::Click);
            m_bGameWon = false;
            m_bGameLost = false;
            m_bGameStarted = false;
            m_allLevelsComplete = false;
            m_levelError.clear();
            m_menuPage = select ? MenuPage::LevelSelect : MenuPage::Main;
        }
        else if (next && IsLevelUnlocked(m_levelNumber + 1)) {
            m_audio.Play(AudioEffect::Click);
            if (!LoadLevel(m_levelNumber + 1))
                m_allLevelsComplete = m_levelError.find("Cannot open ") == 0;
        }
        return;
    }

    if (m_bGameLost) {
        const bool click = m_pKeyboard->TriggerDown(VK_LBUTTON);
        const bool retry = m_pKeyboard->TriggerDown(m_keyBindings.reset) ||
            m_pKeyboard->TriggerDown(VK_RETURN) ||
            (click && MouseOverRect(kVictoryNextX, kVictoryNextY,
                kVictoryNextWidth, kVictoryNextHeight));
        const bool menu = click && MouseOverRect(kVictoryRetryX, kVictorySecondaryY,
                kVictorySecondaryWidth, kVictorySecondaryHeight);
        const bool select = m_pKeyboard->TriggerDown(m_keyBindings.openMenu) ||
            (click && MouseOverRect(kVictorySelectX, kVictorySecondaryY,
                kVictorySecondaryWidth, kVictorySecondaryHeight));

        if (retry) {
            m_audio.Play(AudioEffect::Reset);
            m_obstacles.Reset();
            m_exploration.Reset(m_obstacles);
            m_bGameLost = false;
            m_bGameStarted = true;
            m_allLevelsComplete = false;
            m_levelError.clear();
            m_previewDirection = '\0';
            ClearRoutePreview();
            m_hintText.clear();
            m_facingHistory.clear();
            m_primarySprite = eSprite::PrimaryCharaDown;
            m_oppositeSprite = eSprite::OppositeCharaDown;
        }
        else if (menu) {
            m_audio.Play(AudioEffect::Click);
            m_bGameWon = false;
            m_bGameLost = false;
            m_bGameStarted = false;
            m_allLevelsComplete = false;
            m_levelError.clear();
            m_menuPage = MenuPage::Main;
        }
        else if (select) {
            m_audio.Play(AudioEffect::Click);
            m_bGameWon = false;
            m_bGameLost = false;
            m_bGameStarted = false;
            m_allLevelsComplete = false;
            m_levelError.clear();
            m_menuPage = MenuPage::LevelSelect;
        }
        return;
    }


    if (!m_bGameStarted) {
        const bool click = m_pKeyboard->TriggerDown(VK_LBUTTON);
        if (m_menuPage == MenuPage::Main) {
            if ((click && MouseOverRect(360, 405, 342, 76)) ||
                m_pKeyboard->TriggerDown(VK_RETURN)) {
                m_audio.Play(AudioEffect::Click);
                LoadLevel(1);
            }
            else if (click && MouseOverRect(360, 305, 342, 76)) {
                m_audio.Play(AudioEffect::Click);
                m_menuPage = MenuPage::LevelSelect;
            }
            else if (click && MouseOverRect(360, 205, 342, 76)) {
                m_audio.Play(AudioEffect::Click);
                PostMessage(GetActiveWindow(), WM_CLOSE, 0, 0);
            }
            else if (click && MouseOverRect(68, 650, 66, 66)) {
                m_audio.Play(AudioEffect::Click);
                m_menuPage = MenuPage::Settings;
            }
            else if (click && MouseOverRect(652, 650, 66, 66)) {
                m_audio.Play(AudioEffect::Click);
                m_menuPage = MenuPage::HowToPlay;
            }
        }
        else if (m_menuPage == MenuPage::HowToPlay) {
            if (click && MouseOverRect(360, 115, 260, 72)) {
                m_audio.Play(AudioEffect::Click);
                m_menuPage = MenuPage::Main;
            }
        }
        else if (m_menuPage == MenuPage::Settings) {
            if (click && MouseOverRect(
                kSettingsButtonX,
                kSettingsRebindY,
                kSettingsButtonWidth,
                kSettingsButtonHeight)) {
                m_audio.Play(AudioEffect::Click);
                m_menuPage = MenuPage::Rebinding;
            }
            else if (click && MouseOverRect(
                kSettingsButtonX,
                kSettingsDeleteSaveY,
                kSettingsButtonWidth,
                kSettingsButtonHeight)) {
                m_audio.Play(AudioEffect::Click);

                ResetSaveData();
            }
            else if (click && MouseOverRect(
                kSettingsButtonX,
                kSettingsFogY,
                kSettingsButtonWidth,
                70.0f)) {
                m_audio.Play(AudioEffect::Click);
                m_visibilityEnabled = !m_visibilityEnabled;
            }
            else if (click && MouseOverRect(
                kSettingsButtonX,
                kSettingsMusicY,
                kSettingsButtonWidth,
                70.0f)) {
                m_audio.SetMusicEnabled(!m_audio.MusicEnabled());
                if (m_audio.EffectsEnabled()) {
                    m_audio.Play(AudioEffect::Click);
                }
            }
            else if (click && MouseOverRect(
                kSettingsButtonX,
                kSettingsEffectsY,
                kSettingsButtonWidth,
                70.0f)) {
                const bool enabled = !m_audio.EffectsEnabled();
                m_audio.SetEffectsEnabled(enabled);
                if (enabled) {
                    m_audio.Play(AudioEffect::Click);
                }
            }
            else if (click && MouseOverRect(
                kSettingsButtonX,
                kSettingsBackY,
                kSettingsBackWidth,
                kSettingsBackHeight)) {
                m_audio.Play(AudioEffect::Click);
                m_menuPage = MenuPage::Main;
            }
        }
        else if (m_menuPage == MenuPage::Rebinding) {
            if (click && MouseOverRect(
                kSettingsButtonX,
                kRebindingBackY,
                kRebindingBackWidth,
                kRebindingBackHeight)) {
                m_audio.Play(AudioEffect::Click);
                m_menuPage = MenuPage::Settings;
                m_rebindingReady = false;
                m_activeRebinding = nullptr;
            }
            else {
                if (click && MouseOverRect(150, 600, 150, 72)) {
                    m_audio.Play(AudioEffect::Click);
                    m_activeRebinding = &m_keyBindings.moveUp;
                }
                else if (click && MouseOverRect(360, 600, 150, 72)) {
                    m_audio.Play(AudioEffect::Click);
                    m_activeRebinding = &m_keyBindings.moveDown;
                }
                else if (click && MouseOverRect(560, 600, 150, 72)) {
                    m_audio.Play(AudioEffect::Click);
                    m_activeRebinding = &m_keyBindings.moveLeft;
                }
                else if (click && MouseOverRect(150, 500, 150, 72)) {
                    m_audio.Play(AudioEffect::Click);
                    m_activeRebinding = &m_keyBindings.moveRight;
                }
                else if (click && MouseOverRect(360, 500, 150, 72)) {
                    m_audio.Play(AudioEffect::Click);
                    m_activeRebinding = &m_keyBindings.reset;
                }
                else if (click && MouseOverRect(560, 500, 150, 72)) {
                    m_activeRebinding = &m_keyBindings.hint;
                    m_audio.Play(AudioEffect::Click);
                }
                else if (click && MouseOverRect(150, 400, 150, 72)) {
                    m_audio.Play(AudioEffect::Click);
                    m_activeRebinding = &m_keyBindings.openMenu;
                }
                else if (click && MouseOverRect(360, 400, 150, 72)) {
                    m_audio.Play(AudioEffect::Click);
                    m_activeRebinding = &m_keyBindings.undo;
                }
                else if (click && MouseOverRect(560, 400, 150, 72)) {
                    m_audio.Play(AudioEffect::Click);
                    m_activeRebinding = &m_keyBindings.routePreview;
                }
                else if (click && MouseOverRect(150, 305, 150, 72)) {
                    m_audio.Play(AudioEffect::Click);
                    m_activeRebinding = &m_keyBindings.toggleVisibility;
                }
                else if (click && MouseOverRect(460, 305, 300, 72)) {
					DefaultKeyBindings();
                }

                if (m_activeRebinding != nullptr) {
                    ProcessRebinding(*m_activeRebinding);
                }
            }
        }
        else if (m_menuPage == MenuPage::LevelSelect && click) {
            for (int level = 1; level <= kCampaignLevelCount; ++level) {
                const Vector2 pos = LevelSelectPosition(level);
                if (MouseOverRect(pos.x, pos.y, kLevelSelectWidth, kLevelSelectHeight)) {
                    if (IsLevelUnlocked(level)) {
                        m_audio.Play(AudioEffect::Click);
                        LoadLevel(level);
                    }
                    break;
                }
            }
            if (!m_bGameStarted && MouseOverRect(360, kLevelSelectBackY, 260, 62)) {
                m_audio.Play(AudioEffect::Click);
                m_menuPage = MenuPage::Main;
            }
        }
        return;
    }

    // Pause is modal: no move, reset, hint, or route input leaks through.
    if (m_pausePage != PausePage::None) {
        HandlePauseInput();
        return;
    }
    if (!IsGameWon() && !isGameLost() && m_pKeyboard->TriggerDown(VK_ESCAPE)) {
        m_audio.Play(AudioEffect::Click);
        m_pausePage = PausePage::Main;
        return;
    }

    // The board is already at its destination; wait for the sprites to catch up.
    // Also protect the terminal board state on the frame the animation ends.
    if (IsMoveAnimating() || IsGameWon() || isGameLost()) return;

    if (m_pKeyboard->TriggerDown(VK_TAB) ||
        (m_pKeyboard->TriggerDown(VK_LBUTTON) &&
            MouseOverRect(kKeysX, kKeysY, kKeysWidth, kKeysHeight))) {
        m_audio.Play(AudioEffect::Click);
        m_showControls = !m_showControls;
        return;
    }

    if (m_pKeyboard->TriggerDown(m_keyBindings.reset)) {
        m_audio.Play(AudioEffect::Reset);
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
            m_audio.Play(AudioEffect::Undo);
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
        m_audio.Play(AudioEffect::Click);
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
        m_audio.Play(AudioEffect::Click);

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

    if (m_bGameStarted && m_pKeyboard->TriggerDown(m_keyBindings.toggleVisibility)) {
        m_visibilityEnabled = !m_visibilityEnabled;
    }
}

// Shared settings controls: returns true only when the user requests Back.
bool CGame::HandleSettingsInput(bool click) {
    if (m_pKeyboard->TriggerDown(VK_ESCAPE) ||
        (click && MouseOverRect(360, 115, 260, 70))) {
        m_audio.Play(AudioEffect::Click);
        return true;
    }
    if (click && MouseOverRect(kSettingsButtonX, kSettingsFogY, kSettingsButtonWidth, 70)) {
        m_visibilityEnabled = !m_visibilityEnabled;
        m_audio.Play(AudioEffect::Click);
    }
    else if (click && MouseOverRect(kSettingsButtonX, kSettingsMusicY, kSettingsButtonWidth, 70)) {
        m_audio.SetMusicEnabled(!m_audio.MusicEnabled());
        m_audio.Play(AudioEffect::Click);
    }
    else if (click && MouseOverRect(kSettingsButtonX, kSettingsEffectsY, kSettingsButtonWidth, 70)) {
        m_audio.SetEffectsEnabled(!m_audio.EffectsEnabled());
        m_audio.Play(AudioEffect::Click);
    }
    else if (click && MouseOverRect(kSettingsButtonX, kSettingsDeleteSaveY,
        kSettingsButtonWidth, kSettingsButtonHeight)) {
        m_audio.Play(AudioEffect::Click);
        if (ResetSaveData()) {
            // Do not resume a higher level after erasing campaign progress.
            m_pausePage = PausePage::None;
            m_bGameStarted = false;
            m_bGameWon = false;
            m_bGameLost = false;
            m_allLevelsComplete = false;
            m_menuPage = MenuPage::Settings;
        }
    }
    return false;
}

void CGame::HandlePauseInput() {
    const bool click = m_pKeyboard->TriggerDown(VK_LBUTTON);
    if (m_pausePage == PausePage::Settings) {
        if (HandleSettingsInput(click)) m_pausePage = PausePage::Main;
        return;
    }
    const auto hit = [this, click](float y) {
        return click && MouseOverRect(kPauseX, y, kPauseWidth, kPauseHeight);
    };
    if (m_pKeyboard->TriggerDown(VK_ESCAPE) || hit(kPauseResumeY)) {
        m_audio.Play(AudioEffect::Click);
        m_pausePage = PausePage::None;
    }
    else if (hit(kPauseRestartY)) {
        m_audio.Play(AudioEffect::Reset);
        m_obstacles.Reset();
        m_exploration.Reset(m_obstacles);
        m_facingHistory.clear();
        m_hintText.clear();
        m_previewDirection = '\0';
        ClearRoutePreview();
        m_primarySprite = eSprite::PrimaryCharaDown;
        m_oppositeSprite = eSprite::OppositeCharaDown;
        m_moveAnimationDuration = std::chrono::milliseconds(0);
        m_pausePage = PausePage::None;
    }
    else if (hit(kPauseSettingsY)) {
        m_audio.Play(AudioEffect::Click);
        m_pausePage = PausePage::Settings;
    }
    else if (hit(kPauseLevelsY) || hit(kPauseMenuY)) {
        m_audio.Play(AudioEffect::Click);
        m_menuPage = hit(kPauseLevelsY) ? MenuPage::LevelSelect : MenuPage::Main;
        m_pausePage = PausePage::None;
        m_bGameStarted = false;
        m_bGameWon = false;
        m_bGameLost = false;
        m_allLevelsComplete = false;
        m_showLevelTutorial = false;
        m_moveAnimationDuration = std::chrono::milliseconds(0);
        m_levelError.clear();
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

    // Observe the board before and after a real move; never play audio from
    // the puzzle solver, hint preview or rendering code.
    const bool doorWasOpen = m_obstacles.IsDoorOpen();
    std::vector<GridPosition> cratesBefore;
    for (int row = 0; row < m_obstacles.Height(); ++row)
        for (int col = 0; col < m_obstacles.Width(); ++col)
            if (m_obstacles.IsCrate({row, col})) cratesBefore.push_back({row, col});
    auto same = [](const GridPosition& a, const GridPosition& b) {
        return a.row == b.row && a.col == b.col;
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
        BeginMoveAnimation(red, blue);

        // Terminal sounds are handled once by GameWon/GameLost.
        if (m_obstacles.IsWon() || m_obstacles.IsLost()) return;
        const auto redAfter = m_obstacles.PrimaryPosition();
        const auto blueAfter = m_obstacles.OppositePosition();
        const bool redMoved = !same(red, redAfter);
        const bool blueMoved = !same(blue, blueAfter);
        const bool portal = (redMoved && m_obstacles.IsPortal(red) &&
                m_obstacles.IsPortalDestination(redAfter)) ||
            (blueMoved && m_obstacles.IsPortal(blue) &&
                m_obstacles.IsPortalDestination(blueAfter));
        bool crateMoved = false;
        for (const auto& pos : cratesBefore)
            if (!m_obstacles.IsCrate(pos)) { crateMoved = true; break; }
        const bool ice = (redMoved && m_obstacles.IsIceTile(redNext)) ||
            (blueMoved && m_obstacles.IsIceTile(blueNext));
        m_audio.Play(portal ? AudioEffect::Portal : crateMoved ? AudioEffect::Crate :
            ice ? AudioEffect::Ice : AudioEffect::Move);
        if (m_obstacles.HasDoor() && doorWasOpen != m_obstacles.IsDoorOpen())
            m_audio.Play(AudioEffect::Door);
        if ((redMoved && same(redAfter, m_obstacles.PrimaryGoal())) ||
            (blueMoved && same(blueAfter, m_obstacles.OppositeGoal())))
            m_audio.Play(AudioEffect::Goal);
    }
    else {
        m_audio.Play(AudioEffect::Blocked);
    }
}

bool CGame::IsMoveAnimating() const {
    return m_moveAnimationDuration.count() > 0 &&
        std::chrono::steady_clock::now() - m_moveAnimationStart <
        m_moveAnimationDuration;
}

void CGame::BeginMoveAnimation(GridPosition primaryFrom, GridPosition oppositeFrom) {
    const auto primaryTo = m_obstacles.PrimaryPosition();
    const auto oppositeTo = m_obstacles.OppositePosition();
    // Portals are instantaneous: do not visually travel across unrelated tiles.
    const auto startFor = [this](GridPosition from, GridPosition to) {
        if (m_obstacles.IsPortal(from) && m_obstacles.IsPortalDestination(to))
            return to;
        return from;
    };
    m_primaryAnimationFrom = startFor(primaryFrom, primaryTo);
    m_oppositeAnimationFrom = startFor(oppositeFrom, oppositeTo);
    const auto distance = [](GridPosition a, GridPosition b) {
        return std::abs(a.row - b.row) + std::abs(a.col - b.col);
    };
    const int redDistance = distance(m_primaryAnimationFrom, primaryTo);
    const int blueDistance = distance(m_oppositeAnimationFrom, oppositeTo);
    const int tiles = redDistance > blueDistance ? redDistance : blueDistance;
    const int duration = tiles == 0 ? 0 : 120 + 35 * (tiles - 1);
    m_moveAnimationDuration = std::chrono::milliseconds(duration > 250 ? 250 : duration);
    m_moveAnimationStart = std::chrono::steady_clock::now();
}

Vector2 CGame::AnimatedCharacterPosition(const GridPosition& from,
    const GridPosition& to) const {
    const Vector2 destination = CellCenter(to.row, to.col);
    if (!IsMoveAnimating()) return destination;
    const Vector2 origin = CellCenter(from.row, from.col);
    const float elapsed = std::chrono::duration<float, std::milli>(
        std::chrono::steady_clock::now() - m_moveAnimationStart).count();
    float t = elapsed / static_cast<float>(m_moveAnimationDuration.count());
    if (t >= 1.0f) return destination;
    if (t < 0.0f) t = 0.0f;
    // Smoothstep eases in and out without overshooting the destination.
    t = t * t * (3.0f - 2.0f * t);
    return Vector2(origin.x + (destination.x - origin.x) * t,
        origin.y + (destination.y - origin.y) * t);
}

Vector2 CGame::CellCenter(int row, int col) const {
    const float left = (SCREEN_WIDTH - m_obstacles.Width() * TILE_SIZE) / 2.0f;
    const float top = (SCREEN_HEIGHT - m_obstacles.Height() * TILE_SIZE) / 2.0f;
    return Vector2(left + (col + 0.5f) * TILE_SIZE + m_deathShakeX,
        SCREEN_HEIGHT - (top + (row + 0.5f) * TILE_SIZE) + m_deathShakeY);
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
        m_pRenderer->DrawScreenText("Move red: WASD", Vector2(80, 195), Colors::White);
        m_pRenderer->DrawScreenText("Blue moves in the opposite direction", Vector2(80, 245), Colors::White);
        m_pRenderer->DrawScreenText("Guide both astronauts to their goals", Vector2(80, 295), Colors::White);
        m_pRenderer->DrawScreenText("Push crates onto pressure plates", Vector2(80, 345), Colors::White);
        m_pRenderer->DrawScreenText("Z: Undo  R: Reset  H: Hint", Vector2(80, 395), Colors::White);
        m_pRenderer->DrawScreenText("P: Route  Esc: Pause  Tab: Keys", Vector2(80, 445), Colors::White);
        DrawMenuButton("BACK", 360, 115, 260, 72, 328);
    }
    else if (m_menuPage == MenuPage::Settings) {
        DrawSettingsScreen();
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
        DrawMenuButton("VISIBILITY", 150, 305, 150, 72, 80);
        DrawMenuButton("RESTORE DEFAULTS", 460, 305, 300, 72, 320);
        DrawMenuButton("BACK", 360, 125, 260, 72, 328);

        if (m_activeRebinding != nullptr) {
            const std::string message = "Press a key to rebind " + std::string(GetRebindingName());

            m_pRenderer->DrawScreenText(message.c_str(), Vector2(180, 475), Colors::White);
            m_pRenderer->DrawScreenText("Pess BACK to cancel rebinding", Vector2(180, 520), Colors::White);
        }
        else if (!m_rebindingStatus.empty()) {
            m_pRenderer->DrawScreenText(m_rebindingStatus.c_str(), Vector2(180, 475), Colors::Cyan);
        }

        if (m_isDefaultBindings) {
            m_rebindingStatus.clear();
            m_pRenderer->DrawScreenText("Default key bindings restored", Vector2(180, 475), Colors::Cyan);
		}

    }
    else if (m_menuPage == MenuPage::LevelSelect) {
        m_pRenderer->DrawScreenText("SELECT LEVEL", Vector2(CenteredTextX("SELECT LEVEL", 360.0f), 70), Colors::Cyan);
        if (ENFORCE_LEVEL_UNLOCKS) {
            const char* message = "Complete a level to unlock the next.";
            m_pRenderer->DrawScreenText(message,
                Vector2(CenteredTextX(message, 360.0f), 135), Colors::White);
        }

        for (int level = 1; level <= kCampaignLevelCount; ++level) {
            const Vector2 pos = LevelSelectPosition(level);
            const std::string name = std::to_string(level);
            const bool unlocked = IsLevelUnlocked(level);
            DrawMenuButton(name.c_str(), pos.x, pos.y, kLevelSelectWidth,
                kLevelSelectHeight, CenteredTextX(name.c_str(), pos.x), unlocked);
            if (unlocked)
                DrawStars(level, pos.x, pos.y, kLevelSelectWidth, kLevelSelectHeight);
        }
        DrawMenuButton("BACK", 360, kLevelSelectBackY, 260, 62, CenteredTextX("BACK", 360.0f));
    }
}

// All UI drawing happens inside RenderFrame's BeginFrame/EndFrame pair.
void CGame::DrawSettingsScreen() {
    const auto text = [this](const char* label, float y, bool accent) {
        m_pRenderer->DrawScreenText(label,
            Vector2(CenteredTextX(label, 360), y),
            accent ? Colors::Cyan : Colors::White);
        };

    const auto button = [this](const char* label, float y, float width,
        float height = 70.0f) {
            DrawMenuButton(label, 360, y, width, height,
                CenteredTextX(label, 360));
        };

    text("SETTINGS", 60, true);

    button("REBIND CONTROLS",
        kSettingsRebindY,
        kSettingsButtonWidth,
        kSettingsButtonHeight);

    button("DELETE SAVE DATA",
        kSettingsDeleteSaveY,
        kSettingsButtonWidth,
        kSettingsButtonHeight);

    if (!m_saveDataStatus.empty()) {
        m_pRenderer->DrawScreenText(
            m_saveDataStatus.c_str(),
            Vector2(260, 525),
            Colors::White);
    }

    button(m_visibilityEnabled ? "FOG: ON" : "FOG: OFF",
        kSettingsFogY,
        kSettingsButtonWidth);

    button(m_audio.MusicEnabled() ? "MUSIC: ON" : "MUSIC: OFF",
        kSettingsMusicY,
        kSettingsButtonWidth);

    button(m_audio.EffectsEnabled() ? "SFX: ON" : "SFX: OFF",
        kSettingsEffectsY,
        kSettingsButtonWidth);

    button("BACK",
        kSettingsBackY,
        kSettingsBackWidth);
}

void CGame::DrawPauseScreen() {
    if (m_pausePage == PausePage::Settings) {
        DrawSettingsScreen();
        return;
    }
    const std::string level = "LEVEL " + std::to_string(m_levelNumber);
    m_pRenderer->DrawScreenText(level.c_str(),
        Vector2(CenteredTextX(level.c_str(), 360), 65), Colors::White);
    m_pRenderer->DrawScreenText("PAUSED",
        Vector2(CenteredTextX("PAUSED", 360), 120), Colors::Cyan);
    const auto button = [this](const char* label, float y) {
        DrawMenuButton(label, kPauseX, y, kPauseWidth, kPauseHeight,
            CenteredTextX(label, kPauseX));
    };
    button("RESUME", kPauseResumeY);
    button("RESTART LEVEL", kPauseRestartY);
    button("SETTINGS", kPauseSettingsY);
    button("LEVEL SELECT", kPauseLevelsY);
    button("MAIN MENU", kPauseMenuY);
}

void CGame::DrawShortcutsPanel() {
    const char* toggle = m_showControls ? "KEYS -" : "KEYS +";
    // Center the visible glyphs vertically as well as horizontally.
    const eSprite toggleSprite = MouseOverRect(kKeysX, kKeysY, kKeysWidth, kKeysHeight)
        ? eSprite::MenuButtonHover : eSprite::MenuButton;
    LSpriteDesc2D toggleButton{};
    toggleButton.m_nSpriteIndex = static_cast<UINT>(toggleSprite);
    toggleButton.m_vPos = Vector2(kKeysX, kKeysY);
    toggleButton.m_fXScale = kKeysWidth / m_pRenderer->GetWidth(toggleSprite);
    toggleButton.m_fYScale = kKeysHeight / m_pRenderer->GetHeight(toggleSprite);
    toggleButton.m_f4Tint = XMFLOAT4(1, 1, 1, 1);
    m_pRenderer->Draw(&toggleButton);
    m_pRenderer->DrawScreenText(toggle,
        Vector2(CenteredTextX(toggle, kKeysX), SCREEN_HEIGHT - kKeysY - 21.0f),
        Colors::White);
    if (!m_showControls) return;

    // All shipped levels are at most 10 columns wide, leaving room at right.
    // Reuse the existing menu texture instead of adding an asset dependency.
    LSpriteDesc2D panel{};
    panel.m_nSpriteIndex = static_cast<UINT>(eSprite::MenuButton);
    panel.m_vPos = Vector2(kKeysX, 370.0f);
    panel.m_fXScale = kKeysWidth / m_pRenderer->GetWidth(eSprite::MenuButton);
    panel.m_fYScale = 280.0f / m_pRenderer->GetHeight(eSprite::MenuButton);
    panel.m_f4Tint = XMFLOAT4(0.82f, 0.82f, 0.82f, 1.0f);
    m_pRenderer->Draw(&panel);
    const char* rows[] = { "WASD", "Z  Undo", "R  Reset",
        "H  Hint", "P  Route", "Esc Pause" };
    const float ys[] = { 229, 269, 309, 349, 389, 429 };
    for (int i = 0; i < 6; ++i) {
        m_pRenderer->DrawScreenText(rows[i],
            Vector2(CenteredTextX(rows[i], kKeysX), ys[i]),
            i == 0 ? Colors::Cyan : Colors::White);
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

void CGame::DrawCharacter(eSprite sprite, const Vector2& position) {
    LSpriteDesc2D character;
    character.m_nSpriteIndex = static_cast<UINT>(sprite);
    character.m_vPos = position;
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

// Draw before all gameplay sprites and text, inside the active sprite batch.
void CGame::DrawStarfield(bool showGradient) {
    // Preserve the original gameplay gradient and the dark menu backgrounds.
    if (showGradient) {
        LSpriteDesc2D background{};
        background.m_nSpriteIndex = static_cast<UINT>(eSprite::Background);
        background.m_vPos = Vector2(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f);
        background.m_f4Tint = XMFLOAT4(1, 1, 1, 1);
        m_pRenderer->Draw(&background);
    }

    // Fixed seeds keep the same stars between screens. Time-based movement
    // does not depend on FPS, puzzle moves, or the pause state.
    static const auto start = std::chrono::steady_clock::now();
    const double elapsed = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - start).count();
    constexpr int starCount = 112;
    const auto random01 = [](std::uint32_t seed) {
        seed ^= seed >> 16;
        seed *= 0x7feb352du;
        seed ^= seed >> 15;
        seed *= 0x846ca68bu;
        seed ^= seed >> 16;
        return static_cast<float>(seed & 0xffffu) / 65536.0f;
    };
    const float width = static_cast<float>(m_pRenderer->GetWidth(eSprite::Tile));
    const float height = static_cast<float>(m_pRenderer->GetHeight(eSprite::Tile));
    if (width <= 0.0f || height <= 0.0f) return;
    for (int i = 0; i < starCount; ++i) {
        const auto seed = static_cast<std::uint32_t>(i + 1) * 17u;
        const int layer = i % 3;
        // Three depth layers: distant stars move slowly and stay dim.
        const float size = 1.2f + 0.7f * layer + 0.6f * random01(seed + 3u);
        const double speed = 2.5 + 3.0 * layer;
        const float x = static_cast<float>(std::fmod(
            random01(seed + 1u) * SCREEN_WIDTH + elapsed * speed,
            static_cast<double>(SCREEN_WIDTH)));
        const float y = static_cast<float>(std::fmod(
            random01(seed + 2u) * SCREEN_HEIGHT + elapsed * speed * 0.24,
            static_cast<double>(SCREEN_HEIGHT)));
        const float twinkle = 0.78f + 0.22f * static_cast<float>(std::sin(
            elapsed * (0.65 + random01(seed + 4u)) + 6.2831853 * random01(seed + 5u)));
        const float alpha = (0.22f + 0.13f * layer) * twinkle;
        const bool warm = i % 11 == 0;
        LSpriteDesc2D star{};
        star.m_nSpriteIndex = static_cast<UINT>(eSprite::Tile);
        star.m_vPos = Vector2(x, y);
        star.m_fXScale = size / width;
        star.m_fYScale = size / height;
        star.m_f4Tint = warm ? XMFLOAT4(1.0f, 0.88f, 0.7f, alpha) :
            XMFLOAT4(0.88f, 0.95f, 1.0f, alpha);
        m_pRenderer->Draw(&star);
    }
}

void CGame::DrawGameGrid() {
    const XMFLOAT4 gray(0.35f, 0.35f, 0.35f, 1.0f);
    const XMFLOAT4 lightGray(0.65f, 0.65f, 0.65f, 1.0f);
    const XMFLOAT4 white(1, 1, 1, 1);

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
    else {
        DrawGoals(m_obstacles.PrimaryGoal(), m_obstacles.OppositeGoal());
    }
    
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

// Called only from RenderFrame, between BeginFrame and EndFrame.
void CGame::DrawVictoryScreen() {
    const bool finalLevel = m_levelNumber >=
        static_cast<int>(g_numStarsPerLevel.size());
    const std::string level = "LEVEL " + std::to_string(m_levelNumber);
    m_pRenderer->DrawScreenText(level.c_str(), Vector2(306, 66), Colors::White);
    m_pRenderer->DrawScreenText("MISSION COMPLETE", Vector2(220, 124), Colors::Cyan);

    // Always draw three slots; only this run's earned stars are bright.
    for (int i = 0; i < 3; ++i) {
        LSpriteDesc2D star{};
        star.m_nSpriteIndex = static_cast<UINT>(eSprite::Star);
        star.m_vPos = Vector2(272.0f + 88.0f * i, 475.0f);
        star.m_fXScale = 64.0f / m_pRenderer->GetWidth(eSprite::Star);
        star.m_fYScale = 64.0f / m_pRenderer->GetHeight(eSprite::Star);
        star.m_f4Tint = i < m_winStars ? XMFLOAT4(1, 1, 1, 1) :
            XMFLOAT4(0.22f, 0.22f, 0.22f, 1.0f);
        m_pRenderer->Draw(&star);
    }
    const std::string rating = m_winStars > 0 ?
        std::to_string(m_winStars) + " / 3 STARS" : "UNRATED - NO PAR";
    m_pRenderer->DrawScreenText(rating.c_str(),
        Vector2(m_winStars > 0 ? 285.0f : 233.0f, 295), Colors::White);

    const int best = m_progress.BestMoves(m_levelNumber, m_levelFingerprint);
    const std::string moves = std::to_string(m_obstacles.MoveCount());
    const std::string par = m_levelPar >= 0 ? std::to_string(m_levelPar) : "--";
    const std::string bestText = best >= 0 ? std::to_string(best) : "--";
    m_pRenderer->DrawScreenText("MOVES", Vector2(126, 350), Colors::Cyan);
    m_pRenderer->DrawScreenText("PAR", Vector2(335, 350), Colors::Cyan);
    m_pRenderer->DrawScreenText("BEST", Vector2(531, 350), Colors::Cyan);
    m_pRenderer->DrawScreenText(moves.c_str(),
        Vector2(170.0f - 8.0f * moves.size(), 388), Colors::White);
    m_pRenderer->DrawScreenText(par.c_str(),
        Vector2(360.0f - 8.0f * par.size(), 388), Colors::White);
    m_pRenderer->DrawScreenText(bestText.c_str(),
        Vector2(565.0f - 8.0f * bestText.size(), 388), Colors::White);

    if (m_scoreSaveFailed)
        m_pRenderer->DrawScreenText("Best score not saved", Vector2(230, 435), Colors::White);
    else if (m_winNewBest)
        m_pRenderer->DrawScreenText("NEW PERSONAL BEST", Vector2(220, 435), Colors::Cyan);
    else if (finalLevel || m_allLevelsComplete)
        m_pRenderer->DrawScreenText("FINAL LEVEL COMPLETE", Vector2(200, 435), Colors::Cyan);
    if (!m_levelError.empty() && !m_allLevelsComplete)
        m_pRenderer->DrawScreenText("NEXT LEVEL FILE INVALID", Vector2(190, 466), Colors::White);

    const bool returnToMenu = finalLevel || m_allLevelsComplete;
    DrawMenuButton(returnToMenu ? "MAIN MENU" : "NEXT LEVEL",
        kVictoryNextX, kVictoryNextY, kVictoryNextWidth,
        kVictoryNextHeight, returnToMenu ? 282.0f : 280.0f);
    DrawMenuButton("RETRY", kVictoryRetryX, kVictorySecondaryY,
        kVictorySecondaryWidth, kVictorySecondaryHeight, 172);
    DrawMenuButton("LEVEL SELECT", kVictorySelectX, kVictorySecondaryY,
        kVictorySecondaryWidth, kVictorySecondaryHeight, 418);
}

// Called only from RenderFrame, between BeginFrame and EndFrame.
void CGame::DrawFailureScreen() {
    const std::string level = "LEVEL " + std::to_string(m_levelNumber);
    m_pRenderer->DrawScreenText(level.c_str(), Vector2(306, 66), Colors::White);
    m_pRenderer->DrawScreenText("MISSION FAILED", Vector2(244, 124), Colors::White);

    // Show three dim stars so the layout mirrors the victory screen.
    for (int i = 0; i < 3; ++i) {
        LSpriteDesc2D star{};
        star.m_nSpriteIndex = static_cast<UINT>(eSprite::Star);
        star.m_vPos = Vector2(272.0f + 88.0f * i, 475.0f);
        star.m_fXScale = 64.0f / m_pRenderer->GetWidth(eSprite::Star);
        star.m_fYScale = 64.0f / m_pRenderer->GetHeight(eSprite::Star);
        star.m_f4Tint = XMFLOAT4(0.22f, 0.22f, 0.22f, 1.0f);
        m_pRenderer->Draw(&star);
    }
    const char* rating = m_levelPar >= 0 ? "0 / 3 STARS" : "UNRATED - NO PAR";
    m_pRenderer->DrawScreenText(rating,
        Vector2(m_levelPar >= 0 ? 302.0f : 233.0f, 295), Colors::White);

    const int best = m_progress.BestMoves(m_levelNumber, m_levelFingerprint);
    const std::string moves = std::to_string(m_obstacles.MoveCount());
    const std::string par = m_levelPar >= 0 ? std::to_string(m_levelPar) : "--";
    const std::string bestText = best >= 0 ? std::to_string(best) : "--";
    m_pRenderer->DrawScreenText("MOVES", Vector2(126, 350), Colors::Cyan);
    m_pRenderer->DrawScreenText("PAR", Vector2(335, 350), Colors::Cyan);
    m_pRenderer->DrawScreenText("BEST", Vector2(531, 350), Colors::Cyan);
    m_pRenderer->DrawScreenText(moves.c_str(),
        Vector2(170.0f - 8.0f * moves.size(), 388), Colors::White);
    m_pRenderer->DrawScreenText(par.c_str(),
        Vector2(360.0f - 8.0f * par.size(), 388), Colors::White);
    m_pRenderer->DrawScreenText(bestText.c_str(),
        Vector2(565.0f - 8.0f * bestText.size(), 388), Colors::White);

    m_pRenderer->DrawScreenText("TRY A DIFFERENT ROUTE", Vector2(195, 435), Colors::Cyan);

    DrawMenuButton("RETRY",
        kVictoryNextX, kVictoryNextY, kVictoryNextWidth,
        kVictoryNextHeight, 304.0f);
    DrawMenuButton("MAIN MENU", kVictoryRetryX, kVictorySecondaryY,
        kVictorySecondaryWidth, kVictorySecondaryHeight, 135.0f);
    DrawMenuButton("LEVEL SELECT", kVictorySelectX, kVictorySecondaryY,
        kVictorySecondaryWidth, kVictorySecondaryHeight, 418.0f);
}

// Render only between BeginFrame and EndFrame, just like the results screens.
void CGame::DrawLevelTutorial() {
    if (m_levelNumber < 1 || m_levelNumber > kTutorialCount) return;
    const auto& lesson = kTutorials[m_levelNumber - 1];
    const auto centerText = [this](const char* text, float y,
        bool accent = false, float center = 360.0f) {
        m_pRenderer->DrawScreenText(text, Vector2(CenteredTextX(text, center), y),
            accent ? Colors::Cyan : Colors::White);
    };
    const auto icon = [this](eSprite sprite, float x, float y, float size,
        const XMFLOAT4& tint = XMFLOAT4(1, 1, 1, 1)) {
        LSpriteDesc2D desc{};
        desc.m_nSpriteIndex = static_cast<UINT>(sprite);
        desc.m_vPos = Vector2(x, SCREEN_HEIGHT - y);
        desc.m_fXScale = size / m_pRenderer->GetWidth(sprite);
        desc.m_fYScale = size / m_pRenderer->GetHeight(sprite);
        desc.m_f4Tint = tint;
        m_pRenderer->Draw(&desc);
    };
    const std::string header = "LEVEL " + std::to_string(m_levelNumber) +
        " - TUTORIAL";
    centerText(header.c_str(), 62);
    centerText(lesson.title, 120, true);

    // Small visual examples use the real in-game sprites and door colors.
    // These are illustrative only; they never modify the puzzle board.
    switch (m_levelNumber) {
    case 1:
        icon(eSprite::PrimaryCharaRight, 220, 238, 74);
        icon(eSprite::PrimaryGoal, 310, 238, 56);
        icon(eSprite::OppositeGoal, 410, 238, 56);
        icon(eSprite::OppositeCharaLeft, 500, 238, 74);
        centerText("RED >", 292, false, 220);
        centerText("< BLUE", 292, false, 500);
        break;
    case 2:
        icon(eSprite::PrimaryCharaRight, 220, 238, 64);
        icon(eSprite::Ice, 310, 238, 70);
        icon(eSprite::Ice, 380, 238, 70);
        icon(eSprite::Wall, 450, 238, 70);
        centerText("SLIDE", 292, false, 345);
        centerText("STOP", 292, false, 450);
        break;
    case 3:
        icon(eSprite::Tile, 255, 238, 72, XMFLOAT4(0.65f, 0.65f, 0.65f, 1));
        icon(eSprite::PrimaryCharaRight, 255, 238, 62);
        icon(eSprite::Tile, 465, 238, 72, XMFLOAT4(0.65f, 0.65f, 0.65f, 1));
        centerText("GAP - DO NOT CROSS", 292);
        break;
    case 4:
        icon(eSprite::PrimaryCharaRight, 230, 238, 70);
        icon(eSprite::Crate, 330, 238, 66);
        icon(eSprite::Ice, 440, 238, 70);
        centerText("PUSH CRATE ONTO ICE", 292);
        break;
    case 5:
        icon(eSprite::Tile, 105, 238, 65, XMFLOAT4(0.97f, 0.70f, 0.13f, 1));
        icon(eSprite::Tile, 275, 238, 65, XMFLOAT4(0.15f, 0.85f, 0.24f, 1));
        icon(eSprite::Crate, 275, 238, 55);
        icon(eSprite::Tile, 445, 238, 65, XMFLOAT4(0.86f, 0.15f, 0.18f, 1.0f));
        icon(eSprite::Tile, 615, 238, 65, XMFLOAT4(0.16f, 0.75f, 0.34f, 1.0f));
        centerText("PLATE", 292, false, 105);
        centerText("PRESSED", 292, false, 275);
        centerText("CLOSED", 278, false, 445);
        centerText("DOOR", 308, false, 445);
        centerText("OPEN", 278, false, 615);
        centerText("DOOR", 308, false, 615);
        break;
    case 6:
        icon(eSprite::Portal, 255, 238, 74);
        icon(eSprite::PortalDestination, 465, 238, 74);
        centerText("ENTRANCE", 292, false, 255);
        centerText("EXIT", 292, false, 465);
        break;
    }

    int lineCount = 0;
    for (const char* line : lesson.lines)
        if (line) ++lineCount;
    const float firstLineY = 345.0f + (4 - lineCount) * 19.5f;
    int lineIndex = 0;
    for (const char* line : lesson.lines)
        if (line) centerText(line, firstLineY + 39.0f * lineIndex++);

    DrawMenuButton("CONTINUE", kTutorialButtonX, kTutorialButtonY,
        kTutorialButtonWidth, kTutorialButtonHeight, CenteredTextX("CONTINUE", kTutorialButtonX));
}

float CGame::DeathAnimationProgress() const {
    const float elapsed = std::chrono::duration<float>(
        std::chrono::steady_clock::now() - m_deathAnimationStart).count();
    const float t = elapsed / kDeathDurationSeconds;
    return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
}

bool CGame::IsDeathAnimating() const {
    return m_bGameLost && DeathAnimationProgress() < 1.0f;
}

bool CGame::HasAstronautDied(const GridPosition& position) const {
    return position.row < 0 || position.col < 0 ||
        position.row >= m_obstacles.Height() ||
        position.col >= m_obstacles.Width() || m_obstacles.IsEmpty(position);
}

// Reuse the existing tile sprite for tiny colored debris; no new assets.
// Analytic motion makes the burst independent of the frame rate.
void CGame::DrawDeathParticles(float progress) {
    const float time = progress * kDeathDurationSeconds;
    const float fade = 1.0f - progress;
    const auto burst = [this, time, fade](const GridPosition& pos, bool red) {
        if (!HasAstronautDied(pos)) return;
        Vector2 origin = CellCenter(pos.row, pos.col);
        // If the fatal tile is off the screen, keep the burst at its edge.
        if (origin.x < 12.0f) origin.x = 12.0f;
        if (origin.y < 12.0f) origin.y = 12.0f;
        if (origin.x > SCREEN_WIDTH - 12.0f) origin.x = SCREEN_WIDTH - 12.0f;
        if (origin.y > SCREEN_HEIGHT - 12.0f) origin.y = SCREEN_HEIGHT - 12.0f;
        for (int i = 0; i < kDeathParticleCount; ++i) {
            const float angle = 6.2831853f * i / kDeathParticleCount +
                0.12f * (i % 3) + (red ? 0.0f : 0.18f);
            const float speed = 55.0f + 17.0f * ((i * 7) % 9);
            const float distance = 5.0f + speed * time;
            const float size = (3.0f + (i % 4)) * (0.35f + 0.65f * fade);
            const bool spark = i % 5 == 0;
            LSpriteDesc2D particle{};
            particle.m_nSpriteIndex = static_cast<UINT>(eSprite::Tile);
            particle.m_vPos = Vector2(origin.x + std::cos(angle) * distance,
                origin.y + std::sin(angle) * distance);
            particle.m_fXScale = size / m_pRenderer->GetWidth(eSprite::Tile);
            particle.m_fYScale = size / m_pRenderer->GetHeight(eSprite::Tile);
            particle.m_f4Tint = spark ? XMFLOAT4(1.0f, 0.95f, 0.8f, fade) :
                (red ? XMFLOAT4(1.0f, 0.18f, 0.13f, fade) :
                    XMFLOAT4(0.23f, 0.60f, 1.0f, fade));
            m_pRenderer->Draw(&particle);
        }
    };
    burst(m_obstacles.PrimaryPosition(), true);
    burst(m_obstacles.OppositePosition(), false);
}

void CGame::RenderFrame() {
    m_pRenderer->BeginFrame();
    const float deathProgress = m_bGameLost ? DeathAnimationProgress() : 1.0f;
    const bool deathAnimating = m_bGameLost && deathProgress < 1.0f;
    const bool showGradient = m_levelLoaded && m_bGameStarted && !m_bGameWon &&
        (!m_bGameLost || deathAnimating) && !m_showLevelTutorial &&
        m_pausePage == PausePage::None;
    DrawStarfield(showGradient);
    if (!m_levelLoaded) {
        m_pRenderer->DrawScreenText("ERROR: Level file not found or invalid", Vector2(35, 360), Colors::White);
        m_pRenderer->DrawScreenText("Check Levels/level01.txt", Vector2(35, 325), Colors::White);
    }
    else if (m_bGameWon) {
        DrawVictoryScreen();
    }
    else if (m_bGameLost && !deathAnimating) {
        DrawFailureScreen();
    }
    else if (!m_bGameStarted) {
        DrawStartScreen();
    }
    else if (m_showLevelTutorial) {
        DrawLevelTutorial();
    }
    else if (m_pausePage != PausePage::None) {
        DrawPauseScreen();
    }
    else {
        if (deathAnimating) {
            const float decay = 1.0f - deathProgress;
            m_deathShakeX = kDeathShakePixels * decay * decay *
                std::cos(deathProgress * 36.0f);
            m_deathShakeY = kDeathShakePixels * 0.65f * decay * decay *
                std::sin(deathProgress * 45.0f);
        }
        DrawGameGrid();
        if (!deathAnimating || !HasAstronautDied(m_obstacles.PrimaryPosition()))
            DrawCharacter(m_primarySprite, AnimatedCharacterPosition(
                m_primaryAnimationFrom, m_obstacles.PrimaryPosition()));
        if (!deathAnimating || !HasAstronautDied(m_obstacles.OppositePosition()))
            DrawCharacter(m_oppositeSprite, AnimatedCharacterPosition(
                m_oppositeAnimationFrom, m_obstacles.OppositePosition()));
        DrawVisibilityOverlay();
        if (deathAnimating)
            DrawDeathParticles(deathProgress);
        else {
            DrawRouteOverlay();
            DrawHintGhosts();
        }
        // Shake the board and actors, not the HUD or menu buttons.
        m_deathShakeX = 0.0f;
        m_deathShakeY = 0.0f;
        // The current boards are at most 11 rows tall (y = 140..580).
        // Keep the HUD outside the board, and align labels and values precisely.
        const auto centerHud = [this](const std::string& text, float y,
            bool accent = false, float center = 360.0f) {
            m_pRenderer->DrawScreenText(text.c_str(),
                Vector2(CenteredTextX(text.c_str(), center), y),
                accent ? Colors::Cyan : Colors::White);
        };
        const int best = m_progress.BestMoves(m_levelNumber, m_levelFingerprint);
        const std::string values[] = {
            std::to_string(m_levelNumber),
            std::to_string(m_obstacles.MoveCount()),
            m_levelPar >= 0 ? std::to_string(m_levelPar) : "--",
            best >= 0 ? std::to_string(best) : "--"
        };
        const char* labels[] = { "LEVEL", "MOVES", "PAR", "BEST" };
        for (int i = 0; i < 4; ++i) {
            const float x = 90.0f + 180.0f * i;
            centerHud(labels[i], 12.0f, true, x);
            centerHud(values[i], 47.0f, false, x);
        }

        const int total = m_exploration.TotalCount();
        const int exploredPercent = total > 0
            ? (100 * m_exploration.ExploredCount()) / total : 0;
        const std::string visionHud = m_visibilityEnabled
            ? "Fog on  |  Scouted: " + std::to_string(exploredPercent) + "%"
            : "Fog off";
        centerHud(visionHud, 88.0f);

        // Hint and route messages get their own rows instead of covering tiles.
        std::string hint = m_hintText;
        if (m_previewDirection != '\0') {
            const auto ghost = MovePreview::Simulate(m_obstacles, m_previewDirection);
            if (ghost.wouldLose)
                hint = "Warning: the ghost move would lose";
        }
        if (!m_routeStatus.empty())
            centerHud(m_routeStatus, 589.0f, true);
        if (!hint.empty())
            centerHud(hint, 625.0f);
        if (!deathAnimating)
            DrawShortcutsPanel();
    }
    m_pRenderer->EndFrame();
}

void CGame::ProcessFrame() {
    KeyboardHandler();
    if (m_bGameStarted && m_pausePage == PausePage::None && !m_showLevelTutorial && !IsMoveAnimating() && !m_bGameWon && IsGameWon()) {
        GameWon();
    }
    else if (m_bGameStarted && m_pausePage == PausePage::None && !m_showLevelTutorial && !IsMoveAnimating() && !m_bGameLost && isGameLost()) {
        GameLost();
    }
    m_audio.SetMusic((!m_bGameStarted || m_showLevelTutorial) ? AudioMusic::Menu :
        (m_bGameWon || m_bGameLost) ? AudioMusic::None : AudioMusic::Gameplay);
    RenderFrame();
}

bool CGame::IsGameWon() const { return m_obstacles.IsWon(); }


// if level is won achieve one star
void CGame::GameWon() {
    m_audio.Play(AudioEffect::Win);
    ClearRoutePreview();
    m_bGameWon = true;
    m_bGameLost = false;
    m_winStars = LevelProgress::StarsFor(m_obstacles.MoveCount(), m_levelPar);
    m_winNewBest = m_progress.RecordCompletion(
        m_levelNumber, m_levelFingerprint, m_obstacles.MoveCount());
    m_scoreSaveFailed = m_levelFingerprint == 0 ||
        !m_progress.Save(kScoreFile);
    RefreshLevelUnlocks();

	// Update the global star count if the player earned more stars than before.
    if (m_winStars > g_numStarsPerLevel.at(m_levelNumber - 1)) {
        g_numStarsPerLevel.at(m_levelNumber - 1) = m_winStars;
	}
}

bool CGame::isGameLost() const { return m_obstacles.IsLost(); }

void CGame::GameLost() {
    m_audio.Play(AudioEffect::Death);
    ClearRoutePreview();
    m_deathAnimationStart = std::chrono::steady_clock::now();
    m_bGameLost = true;
    m_bGameWon = false;
}

void CGame::Release() {
    m_audio.Shutdown();
    delete m_pRenderer;
    m_pRenderer = nullptr;
}

void CGame::ProcessRebinding(unsigned short& keyBinding) {
	m_isDefaultBindings = false;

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
				std::string action = GetRebindingName();

                keyBinding = newBinding;
                m_rebindingStatus = action + " rebound to: " + KeyDisplayName(newBinding);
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

    const auto readBinding = [](const std::string& value) {
        if (value.empty()) return static_cast<unsigned short>(0);
        bool numeric = true;
        for (const char character : value) {
            if (character < '0' || character > '9') {
                numeric = false;
                break;
            }
        }
        return numeric ? static_cast<unsigned short>(std::stoi(value)) :
            static_cast<unsigned short>(value[0]);
    };

    while (true) {
        std::string name;
        std::string value;
        keyBindings >> name >> value;
        if (!keyBindings) break;

        if (name == "moveUp=") m_keyBindings.moveUp = readBinding(value);
        else if (name == "moveLeft=") m_keyBindings.moveLeft = readBinding(value);
        else if (name == "moveDown=") m_keyBindings.moveDown = readBinding(value);
        else if (name == "moveRight=") m_keyBindings.moveRight = readBinding(value);
        else if (name == "reset=") m_keyBindings.reset = readBinding(value);
        else if (name == "hint=") m_keyBindings.hint = readBinding(value);
        else if (name == "openMenu=") m_keyBindings.openMenu = readBinding(value);
        else if (name == "undo=") m_keyBindings.undo = readBinding(value);
        else if (name == "routePreview=") m_keyBindings.routePreview = readBinding(value);
        else if (name == "toggleVisibility=") m_keyBindings.toggleVisibility = readBinding(value);
        else if (name == "confirm=") m_keyBindings.confirm = readBinding(value);
        else if (name == "back=") m_keyBindings.back = readBinding(value);
        else if (name == "toggleControls=") m_keyBindings.toggleControls = readBinding(value);
        else if (name == "levelSelect=") m_keyBindings.levelSelect = readBinding(value);
    }

    return true;
}

void CGame::SaveKeyBindings() {
    std::ofstream keyBindings("SaveData\\keyBindings.txt");

    keyBindings << "moveUp= " << m_keyBindings.moveUp << "\n";
    keyBindings << "moveLeft= " << m_keyBindings.moveLeft << "\n";
    keyBindings << "moveDown= " << m_keyBindings.moveDown << "\n";
    keyBindings << "moveRight= " << m_keyBindings.moveRight << "\n";
    keyBindings << "reset= " << m_keyBindings.reset << "\n";
    keyBindings << "hint= " << m_keyBindings.hint << "\n";
    keyBindings << "openMenu= " << m_keyBindings.openMenu << "\n";
    keyBindings << "undo= " << m_keyBindings.undo << "\n";
    keyBindings << "routePreview= " << m_keyBindings.routePreview << "\n";
    keyBindings << "toggleVisibility= " << m_keyBindings.toggleVisibility << "\n";
    keyBindings << "confirm= " << m_keyBindings.confirm << "\n";
    keyBindings << "back= " << m_keyBindings.back << "\n";
    keyBindings << "toggleControls= " << m_keyBindings.toggleControls << "\n";
    keyBindings << "levelSelect= " << m_keyBindings.levelSelect << "\n";
}

void CGame::DefaultKeyBindings() {
	m_isDefaultBindings = true;

    m_keyBindings.moveUp = 'W';
    m_keyBindings.moveLeft = 'A';
    m_keyBindings.moveDown = 'S';
    m_keyBindings.moveRight = 'D';
    m_keyBindings.reset = 'R';
    m_keyBindings.hint = 'H';
    m_keyBindings.openMenu = VK_ESCAPE;
    m_keyBindings.undo = 'Z';
    m_keyBindings.routePreview = 'X';
    m_keyBindings.toggleVisibility = 'V';
    m_keyBindings.confirm = VK_RETURN;
    m_keyBindings.back = VK_BACK;
    m_keyBindings.toggleControls = 'C';
    m_keyBindings.levelSelect = 'L';
    SaveKeyBindings();
}