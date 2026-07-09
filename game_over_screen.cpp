void updateRenderGameOverScreen(GameState *gameState, BackendRenderer *backendRenderer, float aspectRatio) {
    if(gameState->gameModeTimers[GAME_MODE_GAME_OVER] > 0) {

        float2 plane = make_float2(gameState->fov, gameState->fov*aspectRatio);
        float16 viewT = make_ortho_matrix_origin_center(plane.x, plane.y, MATH_3D_NEAR_CLIP_PlANE, MATH_3D_FAR_CLIP_PlANE);
        pushRenderFrameBuffer(&gameState->renderer, 0);
        pushRenderClearFrameBuffer(&gameState->renderer, MY_COLOR_BLACK);
        pushRenderView(&gameState->renderer, viewT);
        pushRenderShader(&gameState->renderer, &gameState->renderer.shaders->pixelArtShader);

        float4 color = make_float4(1, 1, 1, 1);
        // pushRenderTexture(&gameState->renderer, make_transformX_float2(make_float2(0, 0), make_float2(2, 2)), gameState->imageFiles.ammo, color);

        float scale = BODY_FONT_SCALE*0.7;
        renderText_centered(&gameState->renderer, &gameState->mainFont, "GAME OVER", make_float2(0, 0), scale, MY_COLOR_RED);
    }
}