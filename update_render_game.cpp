void updateRenderGame(GameState *gameState, BackendRenderer *backendRenderer, float aspectRatio) {
    refreshRoomManagerForFrame(&gameState->roomManager);
    if(gameState->gameModeTimers[GAME_MODE_PLAY_MODE] > 0) {
        //NOTE: Can zoom in/out with scroll wheel
        gameState->fov += gameState->scrollWheelDelta.y;
        pushRenderFrameBuffer(&gameState->renderer, backendRenderer->gBuffer.frameBufferHandle);
        pushRenderClearFrameBuffer(&gameState->renderer, color_hexARGBTo01(BACKGROUND_SKY_COLOR));

        float2 plane = make_float2(gameState->fov, gameState->fov*aspectRatio);
        float16 viewT = make_perspective_matrix_origin_center(gameState->fov, MATH_3D_NEAR_CLIP_PlANE, MATH_3D_FAR_CLIP_PlANE, aspectRatio);

        updateCamera(gameState, &gameState->camera, gameState->dt, !(gameState->gameplayFlags & GAME_PLAY_CAMERA_AUTO_SCROLL));

        pushRenderShader(&gameState->renderer, &gameState->renderer.shaders->checkeredShader);
        viewT = float16_multiply(viewT, makeWorldToCameraT(&gameState->camera));
        pushRenderView(&gameState->renderer, viewT);

        // gameState->physicsWorld.update(gameState->dt);

        pushRenderBlendState(&gameState->renderer, false);
        for(int i = 0; i < gameState->physicsWorld.bodyCount; i++) {
                Body *b = &gameState->physicsWorld.bodies[i];

                ModelBuffer buffer = backendRenderer->sphereModel;

                if(b->type == SHAPE_CIRCLE) {
                        buffer = backendRenderer->sphereModel;
                } else if(b->type == SHAPE_CUBE) {
                        buffer = backendRenderer->cubeModel;
                }
                pushRender3dModel(buffer, &gameState->renderer.renderCommands, b->T, global_white_image);
        }
        pushRenderBlendState(&gameState->renderer, true);

       updateRenderGameEditor(gameState, aspectRatio);
       compositeGameGBufferToMainFrame(gameState, backendRenderer, &gameState->renderer.shaders->compositeGBufferShader, 0);

    }
}