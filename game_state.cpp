void initFont(GameState *gameState) {
    // gameState->mainFont = initFontAtlas();
    gameState->mainFont = initFontAtlas(PixelifySans_Regular_ttf);
    gameState->editorFont = initFontAtlas(global_Roboto_Regular_ttf);
}

void addGameLevelToCategory(RoomLevelCategory *cat, RoomLevelData data) {
        assert(cat->count < arrayCount(cat->levels));
        cat->levels[cat->count++] = data;
}

int sortCompareRoomType(const void* a, const void* b)
{
    // Cast the void pointers directly to your struct type pointers
    LevelMetaData* elemA = (LevelMetaData*)a;
    LevelMetaData* elemB = (LevelMetaData*)b;

    // Resolve the string names using your roomTypeNames array
    char* roomA = global_roomTypeNames[(int)elemA->roomType];
    char* roomB = global_roomTypeNames[(int)elemB->roomType];

    return strcmp(roomA, roomB);
}

void loadAllLevelFiles(GameState *gameState) {
    //NOTE: This is a memory leak in the game editor but is only ever called once in the actual game
    gameState->editorState.allLevelMetadata = List<LevelMetaData>::init(&globalLongTermArena);

    char *dirPath = easy_createString_printf(&globalPerFrameArena, "%s../levels", gameState->exePath);
    DirectoryFiles files = platform_getAllFilesFromDirectory(dirPath);

    //NOTE: Load all the levels
    for(int i = 0; i < files.fileCount; i++) {
        char *fileName = files.files[i];

        if(fileName[0] != '.') { //NOTE: Don't load hidden files

            char *fullFileName = easy_createString_printf(&globalPerFrameArena, "%s../levels/%s", gameState->exePath, fileName);
            RoomLevelData roomLevelData = loadSaveLevel_json(fullFileName);
            LevelMetaData levelMetaData = {};
            levelMetaData.name = easy_createString_printf(&globalLongTermArena, "%s", fileName);
            levelMetaData.roomType = roomLevelData.attributes.roomType;
            gameState->editorState.allLevelMetadata.push(levelMetaData);

            switch(roomLevelData.attributes.roomType) {
                case ROOM_TYPE_SAFETY: {
                    addGameLevelToCategory(&gameState->roomLevels.safetyLevels, roomLevelData);
                } break;
                case ROOM_TYPE_COVER: {
                    addGameLevelToCategory(&gameState->roomLevels.coverLevels, roomLevelData);
                } break;
                case ROOM_TYPE_SKIRMISH: {
                    addGameLevelToCategory(&gameState->roomLevels.skirmishLevels, roomLevelData);
                } break;
                case ROOM_TYPE_HAZARD: {
                    addGameLevelToCategory(&gameState->roomLevels.hazardLevels, roomLevelData);
                } break;
                case ROOM_TYPE_AMBUSH: {
                    addGameLevelToCategory(&gameState->roomLevels.ambushLevels, roomLevelData);
                } break;
                case ROOM_TYPE_ELITE: {
                    addGameLevelToCategory(&gameState->roomLevels.eliteLevels, roomLevelData);
                } break;
                case ROOM_TYPE_BOSS_EASY: {
                    addGameLevelToCategory(&gameState->roomLevels.easyBossLevels, roomLevelData);
                } break;
                case ROOM_TYPE_BOSS_HARD: {
                    addGameLevelToCategory(&gameState->roomLevels.hardBossLevels, roomLevelData);
                } break;
                case ROOM_TYPE_OVERWORLD: {
                    // Room *room = pushStruct(&globalLongTermArena, Room);
                    // Room::init(&gameState->roomManager, room, &gameState->entities,  &gameState->entityAnimations, &gameState->animationState, roomData.roomStr, worldP, gameState->roomManager.roomCount, roomData.attributes, &gameState->imageFiles);
                    // gameState->overworldRooms.insert(roomLevelData.worldPos, room);
                } break;
                default: {

                };
            }
        }
    }

    qsort(
        gameState->editorState.allLevelMetadata.data,  // Pointer to array start
        gameState->editorState.allLevelMetadata.count, // Total elements
        sizeof(LevelMetaData),               // Size of a single element
        sortCompareRoomType                                // Your callback function
    );

    platform_freeDirectoryFiles(files);
}

void initGameState(GameState *gameState, BackendRenderer *backendRenderer) {
    gameState->exePath = platform_getExeBasePath();
    gameState->initialized = true;
    gameState->fov = 60;
    gameState->camera.T.pos.z = -10;
    gameState->gameplayFlags |= (GAME_PLAY_CAMERA_AUTO_SCROLL | GAME_PLAY_AUTO_CREATE_ROOMS | GAME_PLAY_GRUNTS_ATTACK);

    //NOTE: Start in the Overworld
    // gameState->gameplayFlags |= (GAME_PLAY_OVERWORLD_MODE);

    gameState->overworldRooms = Map<int2, Room *>::init(&globalLongTermArena, 1024);

    gameState->renderer.renderCommands.init(&globalLongTermArena);
    gameState->renderer.shaders = &backendRenderer->shaders;
    gameState->startHealthTimer = FADE_IN_HEALTH_TIMER_MAX;

    gameState->textureAtlas = readTextureAtlas("./assets/texture_atlas.json", "./assets/texture_atlas.png");
    initFont(gameState);
    initSound(gameState);
    loadImages(&gameState->imageFiles, &gameState->textureAtlas);
    initEntityAnimations(&gameState->entityAnimations, &gameState->textureAtlas);

    globalSoundState->channelVolumes[SOUND_CHANNEL_BG] = 1;//gameState->settingsToSave.volumeBg;
    globalSoundState->channelVolumes[SOUND_CHANNEL_FG] = 1;//gameState->settingsToSave.volumeFg;

    gameState->tileSets.grass = loadTileSet( "./assets/tilemap.png", 64);
    gameState->tileSets.cave = loadTileSet( "./assets/tilemap_dirt.png", 64);

    LoadSettingsFileResult loadResult = loadSettingsFile(&gameState->settingsToSave);
    gameState->settingsToSave = loadResult.settingsToSave;
    platform_setWindowSize(gameState->settingsToSave.windowX, gameState->settingsToSave.windowY);
    platform_setWindowPos(gameState->settingsToSave.windowPosX, gameState->settingsToSave.windowPosY);

    gameState->gameModeTimers[GAME_MODE_PLAY_MODE] = 1.0f;
    gameState->currentMode = GAME_MODE_PLAY_MODE;

    // gameState->gameModeTimers[GAME_MODE_START_MENU] = 1.0f;
    // gameState->currentMode = GAME_MODE_START_MENU;
    // playSound(&gameState->soundAssets.dialog1);

    // test_room_lengths();
    // gameState->slowTimer = MAX_SPEED_TIMER;
    // gameState->clockSpeed = 0;
    gameState->playerNumber = 1;

    gameState->editorState.selectedLevelFileNameIndex = -1;

    loadAllLevelFiles(gameState);

    if(gameState->currentMode == GAME_MODE_PLAY_MODE) {
        startGame(gameState);
    }

    gameState->renderer.lightDarkeness = 1.0f;
    gameState->startMenuState.init(&gameState->imageFiles);
    stringBuffer_init(&gameState->debug_commandBuffer.debug_stringBuffer);

    gameState->physicsWorld.init();

    // float9 a = { .E = { 0, 4, 4, -1, 5, 3, 3, -4, -7 }};
    // float9 inverseA = float9_inverse(a);

    // A^-1*Ax = A^-1*Y

    // print_float3(float9_transform(inverseA, make_float3(-8, 4, 18)));
    // print_float3(solveUsingCramersRule_mat9(a, make_float3(12, 4, 3)));

    // float9 d = { .E = { 1, 0, 0, 0, 2, 0, 0, 0, 3 }};
    // float9 inverse_a = float9_inverse(a);
    // float9 c = float9_multiply(float9_transpose(float9_multiply(d, inverse_a)), float9_transpose(inverse_a));
    // printf("%f %f %f %f %f %f %f %f %f \n\n", c.E[0], c.E[1], c.E[2], c.E[3], c.E[4], c.E[5], c.E[6], c.E[7], c.E[8]);

    // c = float9_multiply(inverse_a, float9_multiply(d, inverse_a));
    // printf("%f %f %f %f %f %f %f %f %f \n\n", c.E[0], c.E[1], c.E[2], c.E[3], c.E[4], c.E[5], c.E[6], c.E[7], c.E[8]);

    // c = float9_multiply(float9_inverse(a), float9_inverse(b));
    // printf("%f %f %f %f %f %f %f %f %f \n", c.E[0], c.E[1], c.E[2], c.E[3], c.E[4], c.E[5], c.E[6], c.E[7], c.E[8]);

    // c = float9_inverse(float9_multiply(b, a));
    // printf("%f %f %f %f %f %f %f %f %f \n", c.E[0], c.E[1], c.E[2], c.E[3], c.E[4], c.E[5], c.E[6], c.E[7], c.E[8]);

    // printf("%f\n", determinant_float9(float9_multiply(f, f1)));

    // float16 f2 = { .E = { 1, 3, 1, 0, 1, 3, 1, 0, -1, 3, 4, 2 }};
    // printf("%f\n", determinant_float16(f2));
    // float16 f5 = float16_scale(eulerAnglesToTransform(90, 90, 90), make_float3(3, 3, 3));
    // float16 f4 =  float16_multiply(f5, float16_inverse(f5));

    // exit(0);
}

GameState *allocateGameState(BackendRenderer *backendRenderer) {
    GameState * result = pushStruct(&globalLongTermArena, GameState);
    initGameState(result, backendRenderer);
    return result;

}