enum GameMode {
    GAME_MODE_NONE,
    GAME_MODE_START_MENU,
    GAME_MODE_GAME_OVER,
    GAME_MODE_PLAY_MODE,

    GAME_MODE_COUNT,
};

struct PlayerSlowDownTrail {
    TransformX T;
    Texture *t;
};

enum RoomBuildDirection {
    ROOM_DIR_RIGHT,
    ROOM_DIR_UP,
};

enum GamePlayFlags {
    GAME_PLAY_AUTO_CREATE_ROOMS = 1 << 0,
    GAME_PLAY_CAMERA_AUTO_SCROLL = 1 << 1,
    GAME_PLAY_GRUNTS_ATTACK = 1 << 2,
    GAME_PLAY_CAMERA_FOLLOW_PLAYER = 1 << 3, //NOTE: Only if auto scroll is off
    GAME_PLAY_OVERWORLD_MODE = 1 << 4,
};

typedef enum {
	DEBUG_COMMAND_BUFFER_CLOSED,
	DEBUG_COMMAND_BUFFER_OPEN_SEMI,
	DEBUG_COMMAND_BUFFER_OPEN_FULL,
} DebugCommandBufferState;

enum DebugQuestionState {
	DEBUG_QUESTION_NONE,
	DEBUG_QUESTION_OVERWRITE_FILE,
};

#define MAX_DEBUG_COMMAND_BUFFER_LINE_COUNT 1024
struct DebugGameCommandBuffer {
    //NOTE: Ring buffer
    char *lines[MAX_DEBUG_COMMAND_BUFFER_LINE_COUNT];
    int lineAt;
    int lineCount;

    DebugQuestionState questionState;
    char *fileNameToSave; //NOTE: On Arena

    DebugCommandBufferState debug_InputBufferOpenState;
	StringBuffer debug_stringBuffer;

	void clear() {
	   //NOTE: Reset the arena
	   refreshCommandBufferArena();

        lineAt = 0;
        lineCount = 0;
        questionState = DEBUG_QUESTION_NONE;
        fileNameToSave = 0;
	}
};

enum EditorStateMode {
    EDITOR_STATE_CREATE,
    EDITOR_STATE_DELETE,
    EDITOR_STATE_PLAY,
};

enum EditorFlags {
    EDITOR_STATE_FLAG_ROOM_LIGHTING = 1 << 0,
};

struct LevelMetaData {
    char *name;
    RoomType roomType;
};

struct EditorState {
    u32 flags;
    int editorSelectionType;
    RoomAttributes editorRoomData;
    EditorStateMode editorStateMode;
    bool gameEditorIsOpen;
    int selectedLevelFileNameIndex;
    List<LevelMetaData> allLevelMetadata;
    char *levelToDelete; //NOTE: On the heap
    char levelNameToSave[512];
};

struct GameState {
    bool initialized;

    StartMenuState startMenuState;

    float aspectRatioWindow_y_over_x;
    Renderer renderer;

    RoomBuildDirection roomDirection;
    DebugGameCommandBuffer debug_commandBuffer;

    int gamepadCount;
    GamePad gamepads[4];

    PlayingSound *backgroundMainAudio;

    GameMode prevMode;
    GameMode currentMode;
    float gameModeTimers[GAME_MODE_COUNT];
    float valueForPrevTimers[GAME_MODE_COUNT];

    bool isBossActive;
    bool createdBoss;
    int bossRoomsCount;
    int bossEntityId;

    PhysicsWorld physicsWorld;

    TextureAtlas textureAtlas;

    bool quit;

    float2 scrollWheelDelta;
    EasyUi_State uiState;

    float darknessTimer; //NOTE: For entering dark rooms its on a fade timer
    bool isRoomDark; //NOTE: Wether it's light or dark

    bool enterPressed;

    EditorState editorState;

    StringBuffer stringBuffer;
    SettingsToSave settingsToSave;

    float2 mouseP_screenSpace;
    float2 mouseP_01;
    MyKeyState mouseBtn[MOUSE_BUTTON_TYPE_COUNT];
    float2 relMouseP;

    PlatformAudioSpec audioSpec;
    SoundAssets soundAssets;

    bool mainMenuOpen;

    Map<int2, Room *> overworldRooms;

    float dt;
    Font mainFont;
    Font editorFont;
    float fov;
    float clockSpeed;
    float slowTimer;
    float startGameTimer;

    ImageFiles imageFiles;
    EntityAnimations entityAnimations;
    AnimationState animationState;

    Entities entities;
    u32 playerIds[4];
    float startHealthTimer;

    int playerTrailCount;
    int playerTrailIndex;
    PlayerSlowDownTrail playerTrails[6];

    char *exePath;

    u32 gameplayFlags;

    int entitiesToRemove;
    int entitiesToRemoveForFrame[MAX_ENTITY_COUNT];

    MapTileSets tileSets;

    RoomManager roomManager;

    KeyStates keys;

    float2 lastRoomPos;

    Camera camera;

    //NOTE: Level data from disk is loaded into this map
    RoomLevels roomLevels;

    //NOTE: For co-op players
    int playerNumber;
};

