void renderPauseMenu(GameState *gameState, BackendRenderer *backendRenderer, float aspectRatio) {
    float fov = 100;
    float2 plane = make_float2(fov, fov*aspectRatio);
    float16 viewT = make_ortho_matrix_origin_center(plane.x, plane.y, MATH_3D_NEAR_CLIP_PlANE, MATH_3D_FAR_CLIP_PlANE);
    float2 mouseScreenP = getWorldPFromMouse(gameState, plane);

    pushRenderFrameBuffer(&gameState->renderer, 0);
    pushRenderView(&gameState->renderer, viewT);
    pushRenderShader(&gameState->renderer, &gameState->renderer.shaders->pixelArtShader);
    // pushRenderClearFrameBuffer(&gameState->renderer, color_hexARGBTo01(BACKGROUND_SKY_COLOR));

    float2 at = make_float2(0, 0);
    float scale = BODY_FONT_SCALE*0.7;

    if(renderButtonTextCenter(gameState, "Settings", &at, mouseScreenP)) {

    }

    if(renderButtonTextCenter(gameState, "Quit", &at, mouseScreenP)) {
        gameState->quit = true;

    }
}