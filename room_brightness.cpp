void setBrightnessValueForRoom (GameState *gameState, RoomAttributes roomLightData) {
    if(roomLightData.lightType == ROOM_LIGHT_NONE) {
        gameState->darknessTimer = 0;
        gameState->renderer.lightDarkeness = 1;
    } else if(roomLightData.lightType == ROOM_LIGHT_DARK) {
        if(!gameState->isRoomDark) {
            gameState->isRoomDark = true;
            gameState->darknessTimer = MAX_DARK_TIME;
        }
    } else if(roomLightData.lightType == ROOM_LIGHT_BRIGHT) {
        if(gameState->isRoomDark) {
            gameState->isRoomDark = false;
            gameState->darknessTimer = MAX_DARK_TIME;
        }
    }
}

void setTerrainTypeForRoom(Room *room, RoomTerrainType type) {
    room->attributes.terrainType = type;
}

void updateDarknessTimer(GameState *gameState) {
    if(gameState->editorState.flags & EDITOR_STATE_FLAG_ROOM_LIGHTING) {
        if(gameState->darknessTimer > 0) {
           gameState->darknessTimer -= gameState->dt;

           float minValue = 0.4f;

           if(gameState->isRoomDark) {
                gameState->renderer.lightDarkeness = clamp(0, 1, lerp(minValue, 1,  make_lerpTValue(gameState->darknessTimer / MAX_DARK_TIME)));
           } else {
                gameState->renderer.lightDarkeness = clamp(0, 1, lerp(1, minValue,  make_lerpTValue(gameState->darknessTimer / MAX_DARK_TIME)));
           }
        }
    } else {
        gameState->renderer.lightDarkeness = 1;
    }
}