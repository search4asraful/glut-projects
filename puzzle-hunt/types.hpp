#ifndef PUZZLE_HUNT_TYPES_HPP
#define PUZZLE_HUNT_TYPES_HPP

#include <string>
#include <vector>
#include <cstdint>

enum GameState {
    STATE_MENU,
    STATE_PLAYING,
    STATE_PARCHMENT,
    STATE_PAUSED,
    STATE_ROOM_CLEAR,
    STATE_VICTORY,
    STATE_GAME_OVER
};

enum RoomCategory {
    ROOM_REGULAR = 0,
    ROOM_MYSTERY = 1
};

enum ArtifactKind {
    ART_ASTROLABE = 0,
    ART_CHALICE   = 1,
    ART_CHRONO    = 2,
    ART_VIAL      = 3,
    ART_COMPASS   = 4,
    ART_CRYSTAL   = 5
};

enum PropKind {
    PROP_DESK = 0,
    PROP_BOOKSHELF,
    PROP_TELESCOPE,
    PROP_ALCHEMY_TABLE,
    PROP_CLOCK,
    PROP_CHEST,
    PROP_PEDESTAL,
    PROP_GLOBE
};

struct RoomProp {
    PropKind kind;
    float x;
    float z;
    float rotY;
    float halfW;
    float halfD;
    float topY;
};

struct HuntObject {
    int id;
    ArtifactKind kind;
    std::string displayName;
    std::string inspectText;
    float x;
    float y;
    float z;
    bool isTarget;      // true = real treasure, false = close replica decoy
    bool triggered;     // true = already claimed/triggered trap
    int variantTint;    // 0 = true luster, 1/2 = subtle replica difference
    std::string locationHint;
};

struct FloorTrap {
    int id;
    float x;
    float z;
    float radius;
    bool sprung;
    float animTimer;
};

struct GameContext {
    GameState state;
    uint32_t runSeed;
    int chapterIndex;       // 0, 1, 2 (3-room story hunt)
    int totalChapters;

    RoomCategory roomCategory;
    std::string roomTitle;
    std::string storyIntro;

    // Room bounds (centered around 0,0)
    float roomHalfW;
    float roomHalfD;
    float roomHeight;

    // Player state
    float playerX;
    float playerZ;
    float yaw;
    float pitch;
    float bobTimer;
    float bobOffset;
    int health;             // 0..100
    int maxHealth;
    int score;

    // Parchment clue
    std::string clueLine1;
    std::string clueLine2;
    std::string clueLine3;

    // World objects
    std::vector<RoomProp> props;
    std::vector<HuntObject> objects;
    std::vector<FloorTrap> traps;
    int lookedAtObjectIdx;  // -1 if none

    // Feedback & UI
    std::string statusBanner;
    float statusTimer;
    float flashAlpha;
    float flashR, flashG, flashB;
    float animTime;
    bool hasSaveFile;
    int savedChapterPreview;

    // Input
    bool keyStates[256];
    bool specialKeyStates[256];
    int windowWidth;
    int windowHeight;
    bool ignoreNextWarp;

    // Procedural Textures
    unsigned int texWall;
    unsigned int texFloor;
    unsigned int texCeiling;
    unsigned int texWood;
    unsigned int texRug;
    unsigned int texMarble;
    unsigned int texMetal;
};

static const char* SAVE_FILE_PATH = "puzzle_hunt_save.dat";
static const float PLAYER_RADIUS  = 0.30f;
static const float PLAYER_EYE_Y   = 1.25f;
static const float PLAYER_SPEED   = 3.2f;
static const float MOUSE_SENS     = 0.14f;

#endif // PUZZLE_HUNT_TYPES_HPP
