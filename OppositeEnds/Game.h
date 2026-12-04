
#pragma once

#include "Component.h"
#include "SpriteRenderer.h"
#include "GameDefines.h"
#include "ObstacleSystem.h"
#include "PuzzleSolver.h"
#include "LevelProgress.h"
#include "ExplorationMap.h"
#include "MovePreview.h"
#include "RoutePreview.h"
#include "AudioManager.h"

#include <chrono>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include <fstream>

// global var for completion history
extern std::vector<int> g_numStarsPerLevel;

class CGame : public LComponent {
private:

    // =========================
    // Renderer
    // =========================
    LSpriteRenderer* m_pRenderer = nullptr;
    AudioManager m_audio;

    // =========================
    // Game State
    // =========================
    bool m_bGameStarted = false;
    bool m_bGameWon = false;
    bool m_bGameLost = false;
    bool m_levelLoaded = false;
    bool m_allLevelsComplete = false;

    int m_levelNumber = 1;

    // Set true for sequential campaign progression; false for level testing.
    static constexpr bool ENFORCE_LEVEL_UNLOCKS = true;
    int m_highestUnlockedLevel = 1;
    void RefreshLevelUnlocks();
    bool IsLevelUnlocked(int level) const;

    std::string m_levelError;
    std::string m_hintText;

    // Saved best moves are keyed by level number and file fingerprint, so
    // redesigned levels cannot inherit scores from the previous layout.
    LevelProgress m_progress;
    std::uint64_t m_levelFingerprint = 0;
    int m_levelPar = -1;
    int m_winStars = 0;
    bool m_winNewBest = false;
    bool m_scoreSaveFailed = false;

    std::chrono::steady_clock::time_point
        m_edgeFlashUntil{};

    // =========================
    // Screen and Tile Settings
    // =========================
    static constexpr int SCREEN_WIDTH = 720;
    static constexpr int SCREEN_HEIGHT = 720;

    static constexpr float TILE_SIZE = 40.0f;
    static constexpr float CHARACTER_SIZE = 40.0f;
    static constexpr float GOAL_SIZE = 40.0f;

    // =========================
    // Menu System
    // =========================
    enum class MenuPage {
        Main,
        Settings,
        Rebinding,
        HowToPlay,
        LevelSelect
    };

    MenuPage m_menuPage = MenuPage::Main;

    enum class PausePage { None, Main, Settings };
    PausePage m_pausePage = PausePage::None;
    bool m_showControls = false; // The shortcuts panel starts collapsed.
    bool m_visibilityEnabled = true; // Changed from the settings page.
    void HandlePauseInput();
    bool HandleSettingsInput(bool click);
    void DrawPauseScreen();
    void DrawSettingsScreen();
    void DrawShortcutsPanel();
    ExplorationMap m_exploration;
    char m_previewDirection = '\0'; // Solver's first move, never played automatically.
    std::vector<RoutePreview::Step> m_routeSteps; // Four-step read-only ghost trail.
    std::string m_routeStatus;
    void ClearRoutePreview();

    void DrawStartScreen();
    void DrawVictoryScreen();
    void DrawFailureScreen();
    void DrawLevelTutorial();
    bool m_showLevelTutorial = false;
    bool m_tutorialSeen[6]{}; // Acknowledge each lesson once per game session.

    bool MouseOverRect(
        float x,
        float y,
        float width,
        float height
    );

    void DrawMenuButton(
        const char* label,
        float x,
        float y,
        float width,
        float height,
        float textX,
        bool enabled = true
    );

    // =========================
    // Level and Player Data
    // =========================
    using GridPosition = ObstacleSystem::Position;

    ObstacleSystem m_obstacles;

    // Rendering-only death effect; board state and score stay unchanged.
    std::chrono::steady_clock::time_point m_deathAnimationStart{};
    float m_deathShakeX = 0.0f;
    float m_deathShakeY = 0.0f;
    float DeathAnimationProgress() const;
    bool IsDeathAnimating() const;
    bool HasAstronautDied(const GridPosition& position) const;
    void DrawDeathParticles(float progress);

    // Rendering-only movement; the puzzle board still updates atomically.
    GridPosition m_primaryAnimationFrom{0, 0};
    GridPosition m_oppositeAnimationFrom{0, 0};
    std::chrono::steady_clock::time_point m_moveAnimationStart{};
    std::chrono::milliseconds m_moveAnimationDuration{0};
    bool IsMoveAnimating() const;
    void BeginMoveAnimation(GridPosition primaryFrom, GridPosition oppositeFrom);
    Vector2 AnimatedCharacterPosition(const GridPosition& from,
        const GridPosition& to) const;

    std::vector<std::pair<eSprite, eSprite>>
        m_facingHistory;

    eSprite m_primarySprite =
        eSprite::PrimaryCharaDown;

    eSprite m_oppositeSprite =
        eSprite::OppositeCharaDown;

    int m_minimumMoves = -1;

    std::string m_saveDataStatus;

    // =========================
    // Level Management
    // =========================
    bool LoadLevel(int number);

    void LoadLevelCompletion();
    bool ResetSaveData();

    Vector2 CellCenter(int row, int col) const;

    // =========================
    // Rendering
    // =========================
    void LoadImages();

    void RenderFrame();

    void DrawStarfield(bool showGradient);
    void DrawGameGrid();
    void DrawVisibilityOverlay();
    void DrawHintGhosts();
    void DrawRouteOverlay();

    void DrawTile(
        int row,
        int col,
        const XMFLOAT4& color,
        eSprite sprite = eSprite::Tile
    );

    void DrawCharacter(
        eSprite sprite,
        const Vector2& position
    );

    void DrawCrate(int row, int col);

    void DrawGoals(
        const GridPosition& primaryGoal,
        const GridPosition& oppositeGoal
    );

    void DrawSharedGoal(
        const GridPosition& position
    );

    void DrawStars(
        int level,
        float x,
        float y,
        float width,
        float height
    );

    // =========================
    // Input and Movement
    // =========================
    void KeyboardHandler();
    void TryMove(int rowDelta, int colDelta);

    // =========================
    // Key Bindings and Rebinding
    // =========================
    struct KeyBindings {
        unsigned short moveUp = 'W';
        unsigned short moveDown = 'S';
        unsigned short moveLeft = 'A';
        unsigned short moveRight = 'D';
        unsigned short reset = 'R';
        unsigned short hint = 'H';
        unsigned short openMenu = 'M';
        unsigned short undo = 'Z';
        unsigned short routePreview = 'P';
        unsigned short toggleVisibility = 'V';

        unsigned short confirm = VK_RETURN;
        unsigned short back = VK_ESCAPE;
        unsigned short toggleControls = VK_TAB;
        unsigned short levelSelect = 'L';
    };

    KeyBindings m_keyBindings;
    bool m_rebindingReady = false;
    unsigned short* m_activeRebinding = nullptr;
    bool m_isDefaultBindings = false;
    std::string m_rebindingStatus;

    const char* GetRebindingName() const;

    void ProcessRebinding(unsigned short& k);
    void CancelRebinding();
    bool IsKeyAlreadyBound(unsigned short k) const;

    bool LoadKeyBindings();
    void SaveKeyBindings();

    void DefaultKeyBindings();

    // =========================
    // Win and Lose Conditions
    // =========================
    bool IsGameWon() const;
    bool isGameLost() const;

    void GameWon();
    void GameLost();

public:

    CGame() = default;
    ~CGame() = default;

    void Initialize();
    void ProcessFrame();
    void Release();
};
