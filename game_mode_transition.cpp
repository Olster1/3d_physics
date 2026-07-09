void updateGameTransition(GameState *gameState) {
    if(gameState->gameModeTimers[gameState->currentMode] < 1) {
        gameState->gameModeTimers[gameState->currentMode] += gameState->dt;
        if(gameState->gameModeTimers[gameState->currentMode] > 1) {
            gameState->gameModeTimers[gameState->currentMode] = 1;
        }
    }
    if(gameState->gameModeTimers[gameState->prevMode] > gameState->valueForPrevTimers[gameState->prevMode]) {
        gameState->gameModeTimers[gameState->prevMode] -= gameState->dt;
        if(gameState->gameModeTimers[gameState->prevMode] < gameState->valueForPrevTimers[gameState->prevMode]) {
            gameState->gameModeTimers[gameState->prevMode] = gameState->valueForPrevTimers[gameState->prevMode];
        }
    }
}