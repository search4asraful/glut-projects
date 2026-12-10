#ifndef MAZE_TYPES_HPP
#define MAZE_TYPES_HPP

#include <vector>
#include <string>

// Grid cell values as specified
enum CellType {
    CELL_FLOOR = 0,
    CELL_WALL  = 1,
    CELL_START = 2,
    CELL_EXIT  = 3,
    CELL_KEY   = 4,
    CELL_TORCH = 5
};

enum GameState {
    STATE_MENU,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_VICTORY,
    STATE_GAME_OVER
};

struct LevelConfig {
    int levelNumber;
    int rows;
    int cols;
    float timeLimitSeconds;
    const char* name;
};

static const LevelConfig LEVEL_CONFIGS[3] = {
    { 1, 11, 11, 180.0f, "Crypt of Shadows" },
    { 2, 15, 15, 240.0f, "Sunken Catacombs" },
    { 3, 21, 21, 300.0f, "Abyssal Labyrinth" }
};

// World & physics constants
static const float CELL_SIZE       = 1.0f;
static const float WALL_HEIGHT     = 1.35f;
static const float PLAYER_RADIUS   = 0.25f;
static const float PLAYER_EYE_Y    = 0.58f;
static const float PLAYER_SPEED    = 2.6f;
static const float SPRINT_SPEED    = 4.1f;
static const float TURN_SPEED_KEYS = 130.0f; // degrees/sec for arrow key turning
static const float MOUSE_SENS      = 0.14f;
static const int   TOTAL_KEYS      = 3;

struct Breadcrumb {
    float x;
    float z;
    bool manual; // true = player-placed marker [F], false = auto-trail
};

struct KeyItem {
    int row;
    int col;
    float x;
    float z;
    bool collected;
};

struct TorchItem {
    int row;
    int col;
    float x;
    float z;
    int wallDirRow; // Direction toward adjacent wall for sconce mounting
    int wallDirCol;
};

struct GameContext {
    GameState state;
    int currentLevel;       // 0, 1, 2 (for Levels 1, 2, 3)
    int menuSelectedLevel;  // 0, 1, 2

    int rows;
    int cols;
    std::vector<std::vector<int>> grid;
    std::vector<std::vector<bool>> explored;

    // Player state
    float playerX;
    float playerZ;
    float yaw;          // degrees, 0 = -Z
    float pitch;        // degrees
    float bobTimer;
    float bobOffset;
    bool isMoving;
    bool isSprinting;
    float stamina;      // 0.0 to 1.0

    // Spatial awareness & breadcrumbs
    std::vector<Breadcrumb> breadcrumbs;
    float lastAutoCrumbX;
    float lastAutoCrumbZ;
    float sonarCooldown;
    float sonarActiveTimer;

    // Keys & Exit
    std::vector<KeyItem> keys;
    int keysCollected;
    std::vector<TorchItem> torches;

    int exitRow;
    int exitCol;
    bool exitHorizontal; // true if wall runs along X (north/south perimeter), false if along Z
    bool exitUnlocked;
    float doorOpenProgress; // 0.0 = closed, 1.0 = fully slid open

    // Timers & feedback
    float timeRemaining;
    float totalTimeElapsed;
    float levelTimeElapsed;
    float animTime;
    float bestTimes[3];

    float screenFlashAlpha;
    float screenFlashR;
    float screenFlashG;
    float screenFlashB;

    std::string promptText;
    float promptTimer;

    // Input & UI state
    bool keyStates[256];
    bool specialKeyStates[256];
    bool shiftHeld;
    bool showMinimap;
    bool showFullMap;
    int windowWidth;
    int windowHeight;
    bool ignoreNextWarp;

    // Procedural texture IDs
    unsigned int texWall;
    unsigned int texFloor;
    unsigned int texCeiling;
    unsigned int texDoor;
};

#endif // MAZE_TYPES_HPP
