void updateRenderGameEditor(GameState *gameState, float aspectRatio) {
    if(gameState->editorState.gameEditorIsOpen) {
        float2 planeSize = make_float2(gameState->fov, gameState->fov*aspectRatio);

        float2 worldP = getWorldPFromMouse(gameState, planeSize, true);
        worldP.x = round(worldP.x);
        worldP.y = round(worldP.y);

        Tile *tile =  getTileFromWorldPos(&gameState->roomManager, worldP);

        if(gameState->editorState.gameEditorIsOpen) {
            //NOTE: Draw the grid outline
            pushRenderShader(&gameState->renderer, &gameState->renderer.shaders->lineShader);
            for(int y = 0; y < ROOM_HEIGHT; ++y) {
                pushRenderLine(&gameState->renderer, make_float2(-0.5f, y - 0.5f), make_float2(ROOM_WIDTH - 0.5f, y - 0.5f));
            }
            for(int x = 0; x < ROOM_WIDTH; ++x) {
                pushRenderLine(&gameState->renderer, make_float2(x - 0.5f, -0.5f), make_float2(x - 0.5f, ROOM_HEIGHT - 0.5f));
            }
        }

        char *names[] = { "Grunt", "Barrell", "Explosive", "Chest Time", "Chest Key", "Spinner", "Ammo", "Locked Door", "Vase" };
        char symbols[] = { '#', '@', '!', '&', '*', '+', '$', '^', '%'};
        bool commandDown = gameState->keys.keys[KEY_COMMAND] == MY_KEY_STATE_DOWN;
        if(easyUi_isHoverAllowed(&gameState->uiState) && tile && gameState->mouseBtn[MOUSE_BUTTON_LEFT_CLICK] == MY_KEY_STATE_DOWN) {
            if(tile->allEntityIds.count == 0 && (gameState->editorState.editorStateMode == EDITOR_STATE_CREATE && !commandDown)) {
                        float3 entP = {.x = worldP.x, .y = worldP.y, .z = 0};
                        RoomManager *manager = &gameState->roomManager;
                        Entities *entities =  &gameState->entities;
                        EntityAnimations *entityAnimations =  &gameState->entityAnimations;
                        AnimationState *animationState = &gameState->animationState;

                        char at = symbols[gameState->editorState.editorSelectionType];
                        if(at == '#') {
                            addGruntEntity(manager, entities, entityAnimations, animationState, entP);
                        } else if(at == '@') {
                            addBarrellEntity(manager, entities, entityAnimations, animationState, entP);
                        } else if(at == '&') {
                            addChestEntity(manager, entities, entityAnimations, animationState, entP, ENTITY_FLAG_CHEST_CLOCK);
                        } else if(at == '*') {
                            addChestEntity(manager, entities, entityAnimations, animationState, entP, ENTITY_FLAG_CHEST_KEY);
                        } else if(at == '%') {
                            addBreakableVaseEntity(manager, entities, entityAnimations, animationState, entP);
                        } else if(at == '!') {
                            addExplosiveBarrellEntity(manager, entities, entityAnimations, animationState, entP);
                        } else if(at == '^') {
                            addLockedDoorEntity(manager, entities, entityAnimations, animationState, entP);
                        } else if(at == '$') {
                            addAmmoEntity(manager, entities, entityAnimations, animationState, entP);
                        } else if(at == '|') {
                            addWallEntity(manager, entities, entityAnimations, animationState, entP);
                        } else if(at == '+') {
                            addSpinnerEntity(manager, entities, entityAnimations, animationState, entP);
                        }
                } else if(tile->allEntityIds.count > 0 && (gameState->editorState.editorStateMode == EDITOR_STATE_DELETE || commandDown)) {
                    //NOTE: Remove the entity
                    for(int i = 0; i < tile->allEntityIds.count; ++i) {
                        int id = tile->allEntityIds[i];
                        EntityQuery query = findEntityById(&gameState->entities, id);
                        deleteEntity(gameState, query.e, query.arrayIndex);
                    }
                }
        }

            gameState->uiState.layerIndex++;
         {
            char *names[] = { "Grunt", "Barrell", "Explosive", "Chest Time", "Chest Key", "Spinner", "Ammo", "Locked Door", "Vase", };

            // float scaleFactor = 0.6;
            // float2 planeSize = make_float2(gameState->settingsToSave.windowX, gameState->settingsToSave.windowY);
            // float2 mouseScreenP = getWorldPFromMouse(gameState, planeSize);
            // float2 at = make_float2(-0.5*planeSize.x, 0.5*planeSize.y - scaleFactor*gameState->editorFont.fontHeight);
            // float16 viewT = make_ortho_matrix_origin_center(planeSize.x, planeSize.y, MATH_3D_NEAR_CLIP_PlANE, MATH_3D_FAR_CLIP_PlANE);


        }
    }
}