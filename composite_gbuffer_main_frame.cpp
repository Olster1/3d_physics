void compositeGameGBufferToMainFrame(GameState *gameState, BackendRenderer *backendRenderer, Shader *shader, u32 frameHandle) {
    pushRenderFrameBuffer(&gameState->renderer, frameHandle);

    pushRenderShader(&gameState->renderer, shader);
    pushRenderView(&gameState->renderer, float16_identity());
    float health = 0;
    Entity *player = getLowestHealthPlayer(gameState);
    if(player) {
        health = player->health / MAX_HEALTH;
    }

    GBufferUniformData gBufferData = {};
    gBufferData.gBuffer = &backendRenderer->gBuffer;
    gBufferData.healthNormalized = health;

    float opacity = gameState->gameModeTimers[GAME_MODE_PLAY_MODE];
    pushRenderGBuffer(&gameState->renderer, &gBufferData, opacity);
}