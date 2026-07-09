bool renderButtonText(GameState *gameState, char *label, float2 *at, float2 mouseScreenP, bool isButton = true) {
    float scaleFactor = 0.1f;

    bool result = false;
    Rect2f bounds = renderText(&gameState->renderer, &gameState->mainFont, label, *at, scaleFactor, MY_COLOR_WHITE, false);
    float4 color = MY_COLOR_WHITE;
    if(in_rect2f_bounds(bounds, mouseScreenP) && isButton) {
        color = MY_COLOR_TOMATO;
        if(easyUi_isHoverAllowed(&gameState->uiState) && gameState->mouseBtn[MOUSE_BUTTON_LEFT_CLICK] == MY_KEY_STATE_PRESSED) {
            result = true;
        }
    }
    renderText(&gameState->renderer, &gameState->mainFont, label, *at, scaleFactor, color);
    at->y -= scaleFactor*gameState->mainFont.fontHeight;
    return result;
}

bool renderButtonTextCenter(GameState *gameState, char *label, float2 *at, float2 mouseScreenP, bool isButton = true) {
    float scaleFactor = 0.1f;

    bool result = false;
    Rect2f bounds = renderText_centered(&gameState->renderer, &gameState->mainFont, label, *at, scaleFactor, MY_COLOR_WHITE, false);
    float4 color = MY_COLOR_WHITE;
    if(in_rect2f_bounds(bounds, mouseScreenP) && isButton) {
        color = MY_COLOR_TOMATO;
        if(easyUi_isHoverAllowed(&gameState->uiState) && gameState->mouseBtn[MOUSE_BUTTON_LEFT_CLICK] == MY_KEY_STATE_PRESSED) {
            result = true;
        }
    }
    renderText_centered(&gameState->renderer, &gameState->mainFont, label, *at, scaleFactor, color);
    at->y -= scaleFactor*gameState->mainFont.fontHeight;
    return result;
}

void updateRenderStartMenuScreen(GameState *gameState, BackendRenderer *backendRenderer, float aspectRatio) {
    if(gameState->gameModeTimers[GAME_MODE_START_MENU] > 0) {

        float fov = 100;
        float2 plane = make_float2(fov, fov*aspectRatio);
        float16 viewT = make_ortho_matrix_origin_center(plane.x, plane.y, MATH_3D_NEAR_CLIP_PlANE, MATH_3D_FAR_CLIP_PlANE);
        float2 mouseScreenP = getWorldPFromMouse(gameState, plane);

        pushRenderFrameBuffer(&gameState->renderer, backendRenderer->startMenuFrame.handle);
        pushRenderView(&gameState->renderer, viewT);
        pushRenderShader(&gameState->renderer, &gameState->renderer.shaders->pixelArtShader);
        pushRenderClearFrameBuffer(&gameState->renderer, color_hexARGBTo01(BACKGROUND_SKY_COLOR));

        gameState->startMenuState.updateRenderElements(&gameState->imageFiles, &gameState->renderer, plane, &gameState->renderer.shaders->atmosphereShader, gameState->dt);

        pushRenderShader(&gameState->renderer, &gameState->renderer.shaders->pixelArtShader);

        float2 at = make_float2(-0.5f*plane.x + 10, 0.3f*plane.y);
        float scale = BODY_FONT_SCALE*0.7;

        if(renderButtonText(gameState, "JUNGLE RUN", &at, mouseScreenP, false)) {
        }

        if(renderButtonText(gameState, "Single Player", &at, mouseScreenP)) {
            gameState->prevMode = gameState->currentMode;
            gameState->currentMode = GAME_MODE_PLAY_MODE;
            gameState->playerNumber = 1;
            startGame(gameState);
        }

        if(renderButtonText(gameState, "Co-op", &at, mouseScreenP)) {
            gameState->prevMode = gameState->currentMode;
            gameState->currentMode = GAME_MODE_PLAY_MODE;
            gameState->playerNumber = 2;
            startGame(gameState);
        }

        if(renderButtonText(gameState, "Settings", &at, mouseScreenP)) {

        }

        if(renderButtonText(gameState, "Quit", &at, mouseScreenP)) {
            gameState->quit = true;

        }

        pushRenderFrameBuffer(&gameState->renderer, 0);
        float alpha = gameState->gameModeTimers[GAME_MODE_START_MENU];
        pushRenderTexture(&gameState->renderer.renderCommands, make_transformX_float2(make_float2(0, 0), plane), &backendRenderer->startMenuFrame.texture, make_float4(alpha, alpha, alpha, alpha));
    }
}