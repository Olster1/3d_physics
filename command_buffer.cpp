void debug_addStringToCommandBuffer(DebugGameCommandBuffer *buffer, char *str_) {
    int indexAt = buffer->lineAt++;

    //NOTE: Push the string onto the arena so it lives there
    char *str = nullTerminateArena(str_, easyString_getStringLength_utf8(str_), &globalPerCommandBufferArena);

    if(indexAt >= arrayCount(buffer->lines)) {
        //NOTE: Wrap index
        indexAt = 0;
        buffer->lineAt = 1;
    }

    if(buffer->lineCount < arrayCount(buffer->lines)) {
        buffer->lineCount++;
    }

    assert(indexAt >= 0 && indexAt < arrayCount(buffer->lines));
    buffer->lines[indexAt] = str;
}

TileSet *getTileSetForRoomType(MapTileSets *tileSets, RoomTerrainType terrainType) {
    TileSet *result = &tileSets->grass;
    switch(terrainType) {
        case ROOM_LIGHT_GRASS: {

        } break;
        case ROOM_LIGHT_CAVE: {
            result = &tileSets->cave;
        } break;
        default: {
        };
    }
    return result;
}

RoomLevelData loadSaveLevel_json(char *fileName) {
    FileContents contents = platformReadEntireFile(&globalPerFrameArena, fileName, true);
    assert(contents.valid);
    assert(contents.valid);
    assert(contents.fileSize > 0);
    assert(contents.memory);

    RoomLevelData roomLevelData = { .attributes = { .lightType = ROOM_LIGHT_BRIGHT}, .roomStr = 0 };

    bool parsing = true;
    EasyTokenizer tokenizer = lexBeginParsing(contents.memory, EASY_LEX_OPTION_EAT_WHITE_SPACE);
    while(parsing) {
        EasyToken t = lexGetNextToken(&tokenizer);

        if(t.type == TOKEN_NULL_TERMINATOR) {
            parsing = false;
        } else if(t.type == TOKEN_OPEN_BRACKET) {
            t = lexGetNextToken(&tokenizer);
            assert(t.type == TOKEN_STRING);
             if(easyString_stringsMatch_null_and_count("room", t.at, t.size)) {
                t = lexGetNextToken(&tokenizer);
                assert(t.type == TOKEN_COLON);
                t = lexGetNextToken(&tokenizer);
                assert(t.type == TOKEN_STRING);
                if(t.type == TOKEN_STRING) {
                    assert(t.size == EXPECTED_ROOM_SIZE);
                    roomLevelData.roomStr = nullTerminateArena(t.at, t.size, &globalLongTermArena);
                }
            }
            if(easyString_stringsMatch_null_and_count("brightness", t.at, t.size)) {
                t = lexGetNextToken(&tokenizer);
                assert(t.type == TOKEN_COLON);
                t = lexGetNextToken(&tokenizer);
                assert(t.type == TOKEN_INTEGER);
                if(t.type == TOKEN_INTEGER) {
                    roomLevelData.attributes.lightType = (RoomLightType)t.intVal;
                }
            }
            if(easyString_stringsMatch_null_and_count("terrainType", t.at, t.size)) {
               t = lexGetNextToken(&tokenizer);
                assert(t.type == TOKEN_COLON);
                t = lexGetNextToken(&tokenizer);
                assert(t.type == TOKEN_INTEGER);
                if(t.type == TOKEN_INTEGER) {
                    roomLevelData.attributes.terrainType = (RoomTerrainType)t.intVal;

                }
            }
            if(easyString_stringsMatch_null_and_count("roomType", t.at, t.size)) {
               t = lexGetNextToken(&tokenizer);
                assert(t.type == TOKEN_COLON);
                t = lexGetNextToken(&tokenizer);
                assert(t.type == TOKEN_INTEGER);
                if(t.type == TOKEN_INTEGER) {
                    roomLevelData.attributes.roomType = (RoomType)t.intVal;
                }
            }
        }
    }
    return roomLevelData;
}

void loadSaveLevelAndCreateRoom(GameState *gameState, Entities *entities, RoomManager *roomManager, char *fileName) {
    clearWorld(gameState, &gameState->roomManager, &gameState->entities, false);

    RoomLevelData roomLevelData = loadSaveLevel_json(fileName);

    if(roomLevelData.roomStr) {
        gameState->editorState.editorRoomData = roomLevelData.attributes;

        addRoom(gameState, make_float2(0, 0), &roomLevelData);
        addStartingPlayers(gameState);
    }
}

void saveOverworld(GameState *gameState, Entities *entities, char *fileName) {
    game_file_handle json = platformBeginFileWrite((char *)fileName);
    assert(!json.HasErrors);
    size_t offset = 0;

    //NOTE: Fill the char array with the corresponding id
    for(int i = 0; i < entities->entityCount; i++) {
        Entity *e = &entities->entities[i];

        //NOTE: Don't save the player to a level becuase that's put in at 'runtime'
        if(!entityHasFlags(e, ENTITY_FLAG_BRAIN_PLAYER)) {
            float2 posToSave = e->T.pos.xy;

            if(entityHasFlags(e, ENTITY_FLAG_INTERACTBLE_LOCK_DOOR)){
                posToSave.y -= 0.5f;
            }
            int2 localP = getTileLocalPosToRoomFromWorldPos(posToSave);
            int arrayIndex = (localP.y * ROOM_WIDTH) +  localP.x;

            assert(e->entityTypeId != 0);
            if(e->entityTypeId != 0) {
                char *strToWrite = easy_createString_printf(&globalPerFrameArena, "{\"entity\": \"%d\", pos: \"%d %d\"}\n", e->entityTypeId, localP.x, localP.y);
                offset = platformWriteFile(&json, strToWrite, easyString_getSizeInBytes_utf8(strToWrite), offset);
            }
        }
    }

    // strToWrite = easy_createString_printf(&globalPerFrameArena, "{\"roomPos\": %d %d}\n", roomPos.x, roomPos.y);
    // offset = platformWriteFile(&json, strToWrite, easyString_getSizeInBytes_utf8(strToWrite), offset);

    platformEndFile(json);
}


void saveLevel_version1_json(GameState *gameState, Entities *entities, char *fileName) {
    game_file_handle json = platformBeginFileWrite((char *)fileName);
    assert(!json.HasErrors);
    size_t offset = 0;

    int entIndex = 0;
    char strRoom[EXPECTED_ROOM_SIZE + 1] = {};

    for(int i = 0; i < arrayCount(strRoom); i++) {
        strRoom[i] = '-';
    }

    //NOTE: Null terminate
    strRoom[EXPECTED_ROOM_SIZE] = '\0';

    //NOTE: Fill the char array with the corresponding id
    for(int i = 0; i < entities->entityCount; i++) {
        Entity *e = &entities->entities[i];

        //NOTE: Don't save the player to a level becuase that's put in at 'runtime'
        if(!entityHasFlags(e, ENTITY_FLAG_BRAIN_PLAYER)) {
            float2 posToSave = e->T.pos.xy;

            if(entityHasFlags(e, ENTITY_FLAG_INTERACTBLE_LOCK_DOOR)){
                posToSave.y -= 0.5f;
            }
            // int2 entityRoomPos = getRoomWorldPos(posToSave);
            // int2 roomPos = {};
            //NOTE: If it's the same room
            // if(entityRoomPos.x == roomPos.x && entityRoomPos.y == roomPos.y)
            {
                int2 localP = getTileLocalPosToRoomFromWorldPos(posToSave);
                int arrayIndex = (localP.y * ROOM_WIDTH) +  localP.x;

                assert(e->entityTypeId != 0);
                if(e->entityTypeId != 0) {
                    strRoom[arrayIndex] = e->entityTypeId;
                }
            }
        }
    }

    assert(easyString_getSizeInBytes_utf8(strRoom) == EXPECTED_ROOM_SIZE);

    char *strToWrite = easy_createString_printf(&globalPerFrameArena, "{\"room\": \"%s\"}\n", strRoom);
    offset = platformWriteFile(&json, strToWrite, easyString_getSizeInBytes_utf8(strToWrite), offset);

    strToWrite = easy_createString_printf(&globalPerFrameArena, "{\"brightness\": %d}\n", (int)gameState->editorState.editorRoomData.lightType);
    offset = platformWriteFile(&json, strToWrite, easyString_getSizeInBytes_utf8(strToWrite), offset);

    strToWrite = easy_createString_printf(&globalPerFrameArena, "{\"terrainType\": %d}\n", (int)gameState->editorState.editorRoomData.terrainType);
    offset = platformWriteFile(&json, strToWrite, easyString_getSizeInBytes_utf8(strToWrite), offset);

    strToWrite = easy_createString_printf(&globalPerFrameArena, "{\"roomType\": %d}\n", (int)gameState->editorState.editorRoomData.roomType);
    offset = platformWriteFile(&json, strToWrite, easyString_getSizeInBytes_utf8(strToWrite), offset);

    // strToWrite = easy_createString_printf(&globalPerFrameArena, "{\"roomPos\": %d %d}\n", roomPos.x, roomPos.y);
    // offset = platformWriteFile(&json, strToWrite, easyString_getSizeInBytes_utf8(strToWrite), offset);

    platformEndFile(json);
}

void debug_drawUpdateInputBuffer(Renderer *renderer, GameState *gameState) {
    float2 plane = make_float2(gameState->settingsToSave.windowX, gameState->settingsToSave.windowY);
    DebugGameCommandBuffer *buffer = &gameState->debug_commandBuffer;

    float openBufferHeight = (buffer->debug_InputBufferOpenState == DEBUG_COMMAND_BUFFER_OPEN_FULL) ? 0.9f*plane.y : 0.2f*plane.y;

    //NOTE: Add the string
    if(gameState->keys.textInput_utf8) {
        stringBuffer_insertString(&buffer->debug_stringBuffer, (char *)gameState->keys.textInput_utf8);
    }

    if(isKeyPressedOrDown(gameState->keys.keys[KEY_CURSOR_RIGHT])) {
        stringBuffer_cursorRight(&buffer->debug_stringBuffer, 1);
    }
    if(isKeyPressedOrDown(gameState->keys.keys[KEY_CURSOR_LEFT])) {
        stringBuffer_cursorLeft(&buffer->debug_stringBuffer, 1);
    }

    if(gameState->keys.keys[KEY_BACKSPACE] == MY_KEY_STATE_DOWN) {
        stringBuffer_removeCharacter(&buffer->debug_stringBuffer);
    }

    if(gameState->keys.keys[KEY_ENTER] == MY_KEY_STATE_PRESSED) {
        //Parse command
        EasyTokenizer tokenizer = lexBeginParsing(buffer->debug_stringBuffer.string, EASY_LEX_OPTION_EAT_WHITE_SPACE);

        bool parsing = true;
        while(parsing) {
            EasyToken t = lexGetNextToken(&tokenizer);

            if(t.type == TOKEN_NULL_TERMINATOR) {
                parsing = false;
            } else if(t.type == TOKEN_WORD) {
                if(buffer->questionState != DEBUG_QUESTION_NONE) {
                    if(easyString_stringsMatch_null_and_count("yes", t.at, t.size) || easyString_stringsMatch_null_and_count("y", t.at, t.size)) {
                        if(buffer->questionState == DEBUG_QUESTION_OVERWRITE_FILE) {
                            saveLevel_version1_json(gameState, &gameState->entities, buffer->fileNameToSave);
                            debug_addStringToCommandBuffer(buffer, "Level saved");
                        }
                    } else if(easyString_stringsMatch_null_and_count("no", t.at, t.size) || easyString_stringsMatch_null_and_count("n", t.at, t.size)) {
                        buffer->questionState = DEBUG_QUESTION_NONE;
                    }
                    // buffer->fileNameToSave = 0;
                    buffer->questionState = DEBUG_QUESTION_NONE;
                } else {

                    if(easyString_stringsMatch_null_and_count("clear", t.at, t.size)) {
                        buffer->clear();
                    } else if(easyString_stringsMatch_null_and_count("new", t.at, t.size)) {
                        clearWorld(gameState, &gameState->roomManager, &gameState->entities);
                        buffer->fileNameToSave = 0;
                        debug_addStringToCommandBuffer(buffer, "Created Empty World");
                    } else if(easyString_stringsMatch_null_and_count("load", t.at, t.size)) {
                        t = lexSeeNextToken(&tokenizer);
                        if(t.type == TOKEN_STRING) {
                            t = lexGetNextToken(&tokenizer);
                            char *fileName = nullTerminateArena(t.at, t.size, &globalPerFrameArena);
                            char *levelPath = easy_createString_printf(&globalPerCommandBufferArena, "%s../levels/%s", gameState->exePath, fileName);
                            if(platformDoesFileExist(levelPath)) {
                                loadSaveLevelAndCreateRoom(gameState, &gameState->entities, &gameState->roomManager, levelPath);
                                buffer->fileNameToSave = levelPath;
                                debug_addStringToCommandBuffer(buffer, "Level loaded");
                            } else {
                                debug_addStringToCommandBuffer(buffer, "Couldn't find file to load");
                            }
                        } else {
                            //NOTE: Print "Expected a String"
                            debug_addStringToCommandBuffer(buffer, "Expected a String");
                        }

                     } else if(easyString_stringsMatch_null_and_count("save", t.at, t.size)) {
                        t = lexSeeNextToken(&tokenizer);
                        if(t.type == TOKEN_STRING) {
                            t = lexGetNextToken(&tokenizer);
                            char *fileName = nullTerminateArena(t.at, t.size, &globalPerFrameArena);

                            char *levelPath = easy_createString_printf(&globalPerFrameArena, "%s../levels/%s", gameState->exePath, fileName);
                            if(platformDoesFileExist(levelPath)) {
                                debug_addStringToCommandBuffer(buffer, "File already exists. Do you want to overwrite it?");

                                buffer->questionState = DEBUG_QUESTION_OVERWRITE_FILE;
                                buffer->fileNameToSave = nullTerminateArena(levelPath, easyString_getSizeInBytes_utf8(levelPath), &globalPerCommandBufferArena);

                            } else {
                                saveLevel_version1_json(gameState, &gameState->entities, levelPath);
                                buffer->fileNameToSave = nullTerminateArena(levelPath, easyString_getSizeInBytes_utf8(levelPath), &globalPerCommandBufferArena);
                                debug_addStringToCommandBuffer(buffer, "Level saved");
                            }
                        } else {
                            if(!buffer->fileNameToSave) {
                                //NOTE: Print "Expected a String"
                                debug_addStringToCommandBuffer(buffer, "Expected a String");
                            } else {
                                char *s = easy_createString_printf(&globalPerFrameArena, "Saving over %s. Do you want to overwrite it?", buffer->fileNameToSave);
                                debug_addStringToCommandBuffer(buffer, s);
                                buffer->questionState = DEBUG_QUESTION_OVERWRITE_FILE;
                            }
                        }

                    } else {
                        debug_addStringToCommandBuffer(buffer, "Command not found");
                    }
                }
            } else {
            }
        }
        clearStringBuffer(&buffer->debug_stringBuffer);
    }


    pushRenderShader(&gameState->renderer, &gameState->renderer.shaders->pixelArtShader);
    pushRenderFrameBuffer(&gameState->renderer, 0);
    // float16 orthoMatrix1 = make_ortho_matrix_origin_center(plane.x, plane.y, MATH_3D_NEAR_CLIP_PlANE, MATH_3D_FAR_CLIP_PlANE);
    float16 orthoMatrix1 = make_ortho_matrix_bottom_left_corner(plane.x, plane.y, MATH_3D_NEAR_CLIP_PlANE, MATH_3D_FAR_CLIP_PlANE);
    pushRenderView(renderer, orthoMatrix1);
    static float t = 0;
    t += gameState->dt;
    // pushRenderTexture(&gameState->renderer, make_transformX(make_float3(0, 0, 0), make_float3(plane.x, plane.y, 0), make_float4(0, 0, 0, 0)), global_white_image, MY_COLOR_SLATE);
    pushRenderRect(&renderer->renderCommands, make_float3(0.5f*plane.x, plane.y - 0.5f*openBufferHeight, 1), make_float2(plane.x, openBufferHeight), MY_COLOR_SLATE);
    // pushRenderRect(renderer, make_float3(0.5f*plane.x, 0.5f*plane.y, 1), make_float2(300, 300), MY_COLOR_SLATE);

    float scale = 0.5;
	{
	    //NOTE: Render the input
		renderText(renderer, &gameState->editorFont, buffer->debug_stringBuffer.string, make_float2(0, plane.y - openBufferHeight + scale*gameState->editorFont.fontHeight), scale, MY_COLOR_WHITE);
	}

	{
	   float atY = plane.y - openBufferHeight + (scale*gameState->editorFont.fontHeight*(gameState->debug_commandBuffer.lineCount + 1));

       //TODO: Handle Ring buffer loop around
	   for(int i = gameState->debug_commandBuffer.lineAt; i < gameState->debug_commandBuffer.lineCount; i++) {
    		renderText(renderer, &gameState->editorFont, gameState->debug_commandBuffer.lines[i], make_float2(0, atY), scale, MY_COLOR_WHITE);
    		atY -= scale*gameState->editorFont.fontHeight;
	   }
	   for(int i = 0; i < gameState->debug_commandBuffer.lineAt; i++) {
    		renderText(renderer, &gameState->editorFont, gameState->debug_commandBuffer.lines[i], make_float2(0, atY), scale, MY_COLOR_WHITE);
    		atY -= scale*gameState->editorFont.fontHeight;
	   }
	}
}