#include "./includes.h"

void updateGame(GameState *gameState, BackendRenderer *backendRenderer) {
    assert(gameState->initialized);
    float aspectRatio = (float)gameState->settingsToSave.windowY / (float)gameState->settingsToSave.windowX;

    updateRenderGameOverScreen(gameState, backendRenderer, aspectRatio);

    backend_render_clearFrame(MY_COLOR_BLACK);

    if(gameState->keys.keys[KEY_ESCAPE] == MY_KEY_STATE_PRESSED && gameState->currentMode == GAME_MODE_PLAY_MODE) {
        gameState->mainMenuOpen = !gameState->mainMenuOpen;
        backendRenderer->shaderParameters.blurTimer = 0;
    }

    if(gameState->mainMenuOpen) {
        backendRenderer->shaderParameters.blurTimer += gameState->dt;
        backendRenderer->shaderParameters.blurTimer = clamp(0, MAX_BLUR_TIME, backendRenderer->shaderParameters.blurTimer);
        compositeGameGBufferToMainFrame(gameState, backendRenderer, &gameState->renderer.shaders->compositeGBufferShader, backendRenderer->intermediateFrameBuffer.handle);
        pushRenderShader(&gameState->renderer, &gameState->renderer.shaders->blurShader);
        pushRenderView(&gameState->renderer, make_ortho_matrix_origin_center(gameState->settingsToSave.windowX, gameState->settingsToSave.windowY, MATH_3D_NEAR_CLIP_PlANE, MATH_3D_FAR_CLIP_PlANE));
        pushRenderFrameBuffer(&gameState->renderer, 0);
        pushRenderTexture(&gameState->renderer.renderCommands, make_transformX(make_float3(0, 0, 0), make_float3(gameState->settingsToSave.windowX, gameState->settingsToSave.windowY, 0), make_float4(0, 0, 0, 1)), &backendRenderer->intermediateFrameBuffer.texture, MY_COLOR_WHITE);
        renderPauseMenu(gameState, backendRenderer, aspectRatio);

    } else {
        updateRenderGame(gameState, backendRenderer, aspectRatio);
    }

    updateRenderStartMenuScreen(gameState, backendRenderer, aspectRatio);
    updateGameTransition(gameState);

    updateHotKeys(gameState, aspectRatio);
    easyUi_clearHoverId(&gameState->uiState);
    updateSoundsFade(gameState->dt);
    easyAudio_mixAudio(gameState->audioSpec.stream);
}