void enterEditorMode(GameState *gameState, bool setOpen = false) {
    if(setOpen) {
        gameState->editorState.gameEditorIsOpen = true;
    }

    if(gameState->editorState.gameEditorIsOpen) {
        //NOTEL Remove auto scroll behavior when we open the editor up
        gameState->gameplayFlags &= ~(GAME_PLAY_CAMERA_AUTO_SCROLL | GAME_PLAY_AUTO_CREATE_ROOMS);
    } else {
        gameState->gameplayFlags |= (GAME_PLAY_CAMERA_AUTO_SCROLL | GAME_PLAY_AUTO_CREATE_ROOMS);
    }
}


void updateHotKeys(GameState *gameState, float aspectRatio) {
    bool commandDown = gameState->keys.keys[KEY_COMMAND] == MY_KEY_STATE_DOWN;

    if(gameState->keys.keys[KEY_1] == MY_KEY_STATE_PRESSED && commandDown) {
        gameState->gameplayFlags ^= (GAME_PLAY_CAMERA_AUTO_SCROLL);
    }
    if(gameState->keys.keys[KEY_2] == MY_KEY_STATE_PRESSED && commandDown) {
        // gameState->player->health = MAX_HEALTH;
    }

    if(gameState->keys.keys[KEY_3] == MY_KEY_STATE_PRESSED && commandDown) {
        gameState->editorState.gameEditorIsOpen = !gameState->editorState.gameEditorIsOpen;
        enterEditorMode(gameState);
    }

    if(gameState->keys.keys[KEY_4] == MY_KEY_STATE_PRESSED && commandDown) {
        if(gameState->roomDirection == ROOM_DIR_UP) {
            gameState->roomDirection = ROOM_DIR_RIGHT;
        } else if(gameState->roomDirection == ROOM_DIR_RIGHT) {
            gameState->roomDirection = ROOM_DIR_UP;
        }
    }

    bool wasJustOpened = false;
	if(gameState->keys.keys[KEY_2] == MY_KEY_STATE_PRESSED && commandDown) {
		int value = gameState->debug_commandBuffer.debug_InputBufferOpenState;
		if(value == DEBUG_COMMAND_BUFFER_CLOSED) {
            platform_startTextEditing();
		}

		if(value == 0) {
			wasJustOpened = true;
		}
		value++;
		if(value > DEBUG_COMMAND_BUFFER_OPEN_FULL) {
			value = 0;
		}

		gameState->debug_commandBuffer.debug_InputBufferOpenState = (DebugCommandBufferState)value;

		if(value == DEBUG_COMMAND_BUFFER_CLOSED) {
		  platform_stopTextEditing();
		}
	}

	if(!wasJustOpened && gameState->debug_commandBuffer.debug_InputBufferOpenState != DEBUG_COMMAND_BUFFER_CLOSED) {
		debug_drawUpdateInputBuffer(&gameState->renderer, gameState);
		enterEditorMode(gameState, true);
	}
}