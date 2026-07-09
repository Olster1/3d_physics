float3 camera_shakeOffset(Camera *camera) {
    float3 p = make_float3(0, 0, 0);
    if(camera->shakeTimer > 0) {

        float trauma = camera->shakeTimer;
        float max_trans = 0.5f;
        float speed = 3;
        p.x = max_trans * trauma * trauma * SimplexNoise_fractal_1d(1, speed*camera->shakeTimer, 3);
        p.y = max_trans * trauma * trauma * SimplexNoise_fractal_1d(1, speed*camera->shakeTimer + 1, 3);
    }
    return p;
}

float16 makeWorldToCameraT(Camera *camera) {
    TransformX cameraTX = camera->T;
    cameraTX.pos = plus_float3(cameraTX.pos, camera_shakeOffset(camera));
    float16 T = transform_getInverseX(cameraTX);

    return T;
}

void updateCameraMovementViaKeys(GameState *gameState) {
       float speed = 10;

        if(gameState->keys.keys[KEY_SHIFT]) {
            speed = 60;
        }
        float rotSpeed = 13.0f;


        float2 mouseDelta = gameState->relMouseP;

        gameState->camera.T.rotation.y += gameState->dt*rotSpeed*-mouseDelta.x;
        gameState->camera.T.rotation.x += gameState->dt*rotSpeed*-mouseDelta.y;

        float16 rot = eulerAnglesToTransform(gameState->camera.T.rotation.y, gameState->camera.T.rotation.x, gameState->camera.T.rotation.z);

        float3 zAxis = make_float3(rot.E_[2][0], rot.E_[2][1], rot.E_[2][2]);
        float3 yAxis = make_float3(rot.E_[1][0], rot.E_[1][1], rot.E_[1][2]);
        float3 xAxis = make_float3(rot.E_[0][0], rot.E_[0][1], rot.E_[0][2]);

        if(gameState->keys.keys[KEY_LEFT]) {
            gameState->camera.T.pos = plus_float3(gameState->camera.T.pos, scale_float3(-gameState->dt*speed, xAxis));
        }
        if(gameState->keys.keys[KEY_RIGHT]) {
            gameState->camera.T.pos = plus_float3(gameState->camera.T.pos, scale_float3(gameState->dt*speed, xAxis));
        }
        if(gameState->keys.keys[KEY_DOWN]) {
            gameState->camera.T.pos = plus_float3(gameState->camera.T.pos, scale_float3(-gameState->dt*speed, zAxis));
        }
        if(gameState->keys.keys[KEY_UP]) {
            gameState->camera.T.pos = plus_float3(gameState->camera.T.pos, scale_float3(gameState->dt*speed, zAxis));
        }
}


void updateCamera(GameState *gameState, Camera *camera, float dt, bool followPlayer = true) {
    if(camera->shakeTimer > 0) {
        camera->shakeTimer -= dt;
        if(camera->shakeTimer < 0) {
            camera->shakeTimer = 0;
        }
    }

    updateCameraMovementViaKeys(gameState);

    if(followPlayer) {
        // 1. Define a smoothing constant (adjust this to your liking)
        // Higher values = faster tracking. Try values between 5.0f and 25.0f.
        float lambda = 5.0f;

        // 2. Calculate the exponential decay factor
        float exp_factor = expf(-lambda * dt);

        // 3. Apply the decay
        float3 target_pos = make_float3(camera->targetP.x, camera->targetP.y, camera->T.pos.z);

        camera->T.pos.x = target_pos.x + (camera->T.pos.x - target_pos.x) * exp_factor;
        camera->T.pos.y = target_pos.y + (camera->T.pos.y - target_pos.y) * exp_factor;
    }
}

void camera_reset(Camera *camera) {
    easyPlatform_clearMemory(camera, sizeof(Camera));
}

void camera_lookAt() {

}

void camera_titCameraForBillboardEffect(Camera *camera) {
    float dist = 10;
    camera->T.pos.y = -SIN45*dist;
    camera->T.pos.z = -SIN45*dist;
    camera->T.rotation.x = -45;
}