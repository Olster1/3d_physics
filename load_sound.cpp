
void initSound(GameState *gameState) {
    initAudioSpec(&gameState->audioSpec, AUDIO_SAMPLE_RATE);
    initAudio(&gameState->audioSpec, AUDIO_SAMPLE_RATE);
    int musicCount = 0;
// #if USE_ASSET_BASE_PATH
//     #define GET_FULL_PATH(addend, path) easy_createString_printf(&globalPerFrameArena, "%s%s", gameState->basePath, path)
// #else
    #define GET_FULL_PATH(addend, path) easy_createString_printf(&globalPerFrameArena, "%s%s%s", "./", addend, path)
// #endif
//     loadOggVorbisFile(&gameState->soundAssets.backgroundMusic[musicCount++], GET_FULL_PATH("assets/sounds/", "drone.ogg"), &gameState->audioSpec);
//     // loadOggVorbisFile(&gameState->soundAssets.backgroundMusic[musicCount++], GET_FULL_PATH("assets/sounds/", "music2.ogg"), &gameState->audioSpec);
//     // loadOggVorbisFile(&gameState->soundAssets.backgroundMusic[musicCount++], GET_FULL_PATH("assets/sounds/", "music3.ogg"), &gameState->audioSpec);
//     // loadOggVorbisFile(&gameState->soundAssets.backgroundMusic[musicCount++], GET_FULL_PATH("/assets/sounds/", "music4.ogg"), &gameState->audioSpec);
//     gameState->soundAssets.backgroundSoundCount = musicCount;

// #if PLAY_START_SOUNDS
//     gameState->backgroundMainAudio = playSound(&gameState->soundAssets.backgroundMusic[0]);
//     gameState->backgroundMainAudio->volume = 0.5f;
// #endif

//     loadOggVorbisFile(&gameState->soundAssets.heartPickup, GET_FULL_PATH("assets/sounds/", "heart.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.keyPickup, GET_FULL_PATH("assets/sounds/", "key_pickup.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.doorOpen, GET_FULL_PATH("assets/sounds/", "door_open.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.dialog1, GET_FULL_PATH("assets/sounds/", "introSound.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.dialogClock, GET_FULL_PATH("assets/sounds/", "dialog_clock.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.footsteps[0], GET_FULL_PATH("assets/sounds/", "footstep_1.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.footsteps[1], GET_FULL_PATH("assets/sounds/", "footstep_2.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.footsteps[2], GET_FULL_PATH("assets/sounds/", "footstep_3.ogg"), &gameState->audioSpec);

//     loadOggVorbisFile(&gameState->soundAssets.vaseBreak[0], GET_FULL_PATH("assets/sounds/", "vase_break1.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.vaseBreak[1], GET_FULL_PATH("assets/sounds/", "vase_break2.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.vaseBreak[2], GET_FULL_PATH("assets/sounds/", "vase_break3.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.vaseBreak[3], GET_FULL_PATH("assets/sounds/", "vase_break4.ogg"), &gameState->audioSpec);

//     loadOggVorbisFile(&gameState->soundAssets.explosion[0], GET_FULL_PATH("assets/sounds/", "explosion1.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.explosion[1], GET_FULL_PATH("assets/sounds/", "explosion2.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.explosion[2], GET_FULL_PATH("assets/sounds/", "explosion3.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.explosion[3], GET_FULL_PATH("assets/sounds/", "explosion4.ogg"), &gameState->audioSpec);

//     loadOggVorbisFile(&gameState->soundAssets.hurtPlayer[0], GET_FULL_PATH("assets/sounds/", "hurt.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.hurtPlayer[1], GET_FULL_PATH("assets/sounds/", "hurt1.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.hurtPlayer[2], GET_FULL_PATH("assets/sounds/", "hurt2.ogg"), &gameState->audioSpec);

//     loadOggVorbisFile(&gameState->soundAssets.hurtEnemy[0], GET_FULL_PATH("assets/sounds/", "hurtEnemy1.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.hurtEnemy[1], GET_FULL_PATH("assets/sounds/", "hurtEnemy2.ogg"), &gameState->audioSpec);

//     // loadOggVorbisFile(&gameState->soundAssets.gunshot[0], GET_FULL_PATH("assets/sounds/", "gun_shot.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.gunshot[0], GET_FULL_PATH("assets/sounds/", "gun_shot1.ogg"), &gameState->audioSpec);


//     loadOggVorbisFile(&gameState->soundAssets.clockPickup, GET_FULL_PATH("assets/sounds/", "clock_pickup.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.chestOpen, GET_FULL_PATH("assets/sounds/", "chest_open.ogg"), &gameState->audioSpec);

//     loadOggVorbisFile(&gameState->soundAssets.chestOpen, GET_FULL_PATH("assets/sounds/", "chest_open.ogg"), &gameState->audioSpec);
//     loadOggVorbisFile(&gameState->soundAssets.reload, GET_FULL_PATH("assets/sounds/", "reload.ogg"), &gameState->audioSpec);

//     loadOggVorbisFile(&gameState->soundAssets.bossMusic, GET_FULL_PATH("assets/sounds/", "boss1.ogg"), &gameState->audioSpec);

    #undef GET_FULL_PATH

    // int indexCount = gameState->soundAssets.backgroundSoundCount;
    // int *indexes = pushArray(&globalPerFrameArena, gameState->soundAssets.backgroundSoundCount, int);

    // for(int i = 0; i < indexCount; ++i) {
    //     indexes[i] = i;
    // }

    // PlayingSound *lastSound = 0;
    // PlayingSound *firstSound = 0;
    // while(indexCount > 0) {
    //     int index = random_between_int(0, indexCount);
    //     int soundIndex = indexes[index];

    //     PlayingSound *sound = 0;
    //     if(!firstSound) {
    //         sound = playSound(&gameState->soundAssets.backgroundMusic[soundIndex]);
    //         firstSound = sound;
    //     } else {
    //         sound = getPlaySound(&gameState->soundAssets.backgroundMusic[soundIndex]);
    //     }

    //     PlayingSound *ambienceSound = getPlaySound(&gameState->soundAssets.ambience);
    //     ambienceSound->volume = 2;

    //     sound->nextSound = ambienceSound;

    //     if(lastSound) {
    //         lastSound->nextSound = sound;
    //     }

    //     lastSound = ambienceSound;

    //     //NOTE: Replace the index
    //     indexes[index] = indexes[--indexCount];
    // }

    // lastSound->nextSound = firstSound;

    assert(musicCount < MAX_BACKGROUND_SOUNDS);
}