void goToGameOver(GameState *gameState) {
    gameState->prevMode = gameState->currentMode;
    gameState->currentMode = GAME_MODE_GAME_OVER;
    gameState->clockSpeed = 0;
}

void setGameMode(GameState *gameState, GameMode targetMode) {
    gameState->prevMode = targetMode;
    gameState->currentMode = targetMode;

    for(int i = 0; i < GAME_MODE_COUNT; ++i) {
        if(i == (int)targetMode) {
            gameState->gameModeTimers[i] = 1;
        } else {
            gameState->gameModeTimers[i] = 0;
        }
    }
}

void queueRemoveEntityFromWorld(GameState *gameState, Entity *e) {
    if(gameState->entitiesToRemove < arrayCount(gameState->entitiesToRemoveForFrame)) {
        gameState->entitiesToRemoveForFrame[gameState->entitiesToRemove++] = e->id;
        e->flags |= ENTITY_FLAG_QUEUED_FOR_DELETE;
    }
}

//NOTE: You should always use the above function for deleting entities which queues them for after the frame finishes, but because the room gets deleted
//       before the frame starts we use the below function becuase the tile the entity is on gets removed.
void deleteEntity(GameState *gameState, Entity *e, int indexAt) {
    getTileAndSubtractEntity(&gameState->roomManager, e);
    freeMemoryForEntityDelete(&gameState->animationState, &gameState->entities.entities[indexAt]);
    gameState->entities.entities[indexAt] = gameState->entities.entities[--gameState->entities.entityCount];
}

void hurtEntity(GameState *gameState, AnimationState *animationState, Entity *e, int damage) {
    if(!entityIsHurtOrDyingAnimation(e) && e->health > 0) {
        e->health -= damage;

        if(entityHasFlags(e, ENTITY_FLAG_BRAIN_PLAYER)) {
            gameState->camera.shakeTimer = 0.4f;
        }

        if(entityHasFlags(e, ENTITY_FLAG_BRAIN_PLAYER)) {
            playPlayerHurtSound(gameState);
        } else if(entityHasFlags(e, ENTITY_FLAG_BRAIN_GRUNT)) {
            playEnemyHurtSound(gameState);
        }

        easyAnimation_emptyAnimationContoller(&e->animationController, &animationState->animationItemFreeListPtr);
        if(e->health <= 0) {
            //NOTE: Died
            e->flags &= ~(ENTITY_FLAG_COLLIDABLE);
            easyAnimation_addAnimationToController(&e->animationController, &animationState->animationItemFreeListPtr, &e->animations->death, 0.08f);
            easyAnimation_addAnimationToController(&e->animationController, &animationState->animationItemFreeListPtr, &e->animations->completeDeath, 0.08f);
            e->flags |= (u64)ENTITY_FLAG_FINISH_ON_ANIMATION_END;

            if(entityHasFlags(e, ENTITY_FLAG_VASE)) {
                playVaseBreakSound(gameState);

                float r = random_between_float(0, 1);
                if(r < 0.3f) {
                    addHeartEntity(&gameState->roomManager, &gameState->entities, &gameState->entityAnimations, &gameState->animationState, e->T.pos);
                } else if(r < 0.6f) {
                    addKeyEntity(&gameState->roomManager, &gameState->entities, &gameState->entityAnimations, &gameState->animationState, e->T.pos);
                }
            }

        } else {
            easyAnimation_addAnimationToController(&e->animationController, &animationState->animationItemFreeListPtr, &e->animations->hurt, 0.08f);
            easyAnimation_addAnimationToController(&e->animationController, &animationState->animationItemFreeListPtr, &e->animations->hurt, 0.08f);
            //NOTE: And back to the idle animation
            easyAnimation_addAnimationToController(&e->animationController, &animationState->animationItemFreeListPtr, &e->animations->idle, 0.08f);
        }
    }
}

void deleteAllEntitiesOutOfBounds(GameState *gameState, Room *room) {
    //NOTE: Delete all the entities out of bounds now
    if(room->active) {
        Rect2f roomBounds = getRoomWorldBounds(room);
        for(int j = 0; j < gameState->entities.entityCount; ) {
            int addend = 1;
            Entity *e = &gameState->entities.entities[j];
            if(in_rect2f_bounds(roomBounds, e->T.pos.xy) || e->T.pos.x < room->worldP.x) {
                //NOTE: Is Player so game over
                if(entityHasFlags(e, ENTITY_FLAG_BRAIN_PLAYER) && gameState->currentMode == GAME_MODE_PLAY_MODE) {
                    goToGameOver(gameState);
                }
                deleteEntity(gameState, e, j);

                addend = 0;
            }
            j += addend;
        }
    }
}

// Room *addOverworldRoom(GameState *gameState, float2 worldP) {

// }

Room *addRoom(GameState *gameState, float2 worldP, RoomLevelData *roomData_) {
    RoomLevelData roomData = {};
    bool createBossEntity = false;
    if(!roomData_) {
        if(!gameState->isBossActive && !gameState->createdBoss && (gameState->roomManager.totalRoomsCreated % 10) == 0 && gameState->roomManager.totalRoomsCreated > 0) {
            //NOTE: Create a boss
            gameState->isBossActive = true;
            easySound_fadeSoundOut(gameState->backgroundMainAudio, 1);
            gameState->backgroundMainAudio = playSound(&gameState->soundAssets.bossMusic);
            createBossEntity = true;
            gameState->bossRoomsCount = 0;
            gameState->createdBoss = true;
        }

        if(gameState->isBossActive) {
            gameState->bossRoomsCount++;
            if(gameState->bossRoomsCount > 2) {
                roomData = getHardBossRoom(&gameState->roomManager);
            } else {
                roomData = getEasyBossRoom(&gameState->roomManager);
            }

        } else {
            roomData = getNextRandomRoom(&gameState->roomManager);
        }

    } else {
         roomData = *roomData_;
    }

    assert(gameState->roomManager.roomIndex < arrayCount(gameState->roomManager.rooms));
    Room *room = gameState->roomManager.rooms + gameState->roomManager.roomIndex;

    setBrightnessValueForRoom(gameState, roomData.attributes);

    deleteAllEntitiesOutOfBounds(gameState, room);

    gameState->roomManager.roomCount++;
    gameState->roomManager.totalRoomsCreated++;
    if(gameState->roomManager.roomCount > arrayCount(gameState->roomManager.rooms)) {
        gameState->roomManager.roomCount = arrayCount(gameState->roomManager.rooms);
    }
    Room::init(&gameState->roomManager, room, &gameState->entities,  &gameState->entityAnimations, &gameState->animationState, roomData.roomStr, worldP, gameState->roomManager.roomCount, roomData.attributes, &gameState->imageFiles);

    readjustRoomBoundaries(&gameState->roomManager);

    gameState->roomManager.roomIndex++;
    if(gameState->roomManager.roomIndex >= arrayCount(gameState->roomManager.rooms)) {
        gameState->roomManager.roomIndex = 0;
    }

    if(gameState->roomDirection == ROOM_DIR_RIGHT) {
        gameState->lastRoomPos.x = ROOM_WIDTH + worldP.x;
    } else {
        gameState->lastRoomPos.y = ROOM_HEIGHT + worldP.y;
    }

    if(createBossEntity) {
        gameState->bossEntityId = addBossEntity(&gameState->roomManager, &gameState->entities, &gameState->entityAnimations, &gameState->animationState, make_float3(gameState->camera.T.pos.x, 0, 0))->id;
    }

    // if(gameState->roomDirection == ROOM_DIR_UP) {
    //     gameState->roomDirection = ROOM_DIR_RIGHT;
    // } else if(gameState->roomDirection == ROOM_DIR_RIGHT) {
    //     gameState->roomDirection = ROOM_DIR_UP;
    // }

    return room;
}

void addStartingPlayers(GameState *gameState) {
    DefaultEntityAnimations *playerAnimations[4] = {&gameState->entityAnimations.player, &gameState->entityAnimations.player2, &gameState->entityAnimations.player, &gameState->entityAnimations.player};

    int startY = (int)(0.5f*ROOM_HEIGHT);
    for(int i = 0; i < gameState->playerNumber; i++) {
        float3 playerStartP = {};
        playerStartP.xy = int2_to_float2(getClosestSafePosition(gameState, {.x = 0, .y = startY }, {.x = 0, .y = startY}));
        Entity *e = addPlayerEntity(&gameState->roomManager, &gameState->entities,  playerAnimations[i], &gameState->animationState, playerStartP);
        gameState->playerIds[i] = e->id;
    }
}

void startGame(GameState *gameState, bool isEmpty = false) {
    initRoomManager(&gameState->roomManager, &gameState->roomLevels);
    RoomLevelData emptyRoom = getEmptyRoom();
    addRoom(gameState,  make_float2(0, 0), (isEmpty) ? &emptyRoom : 0 );

    addStartingPlayers(gameState);

    gameState->clockSpeed = 0;

    gameState->slowTimer = MAX_SPEED_TIMER_START_GAME;
    gameState->startGameTimer = MAX_SPEED_TIMER_START_GAME;
}

void clearWorld(GameState *gameState, RoomManager *manager, Entities *entities, bool startWorld = true) {
    for(int j = 0; j < entities->entityCount; ) {
        Entity *e = &entities->entities[j];
        deleteEntity(gameState, e, j);
    }

    easyMemory_zeroSize(manager, sizeof(RoomManager));

    entities->entityCount = 0;
    manager->roomCount = 0;
    manager->roomIndex = 0;
    gameState->isBossActive = false;
    manager->totalRoomsCreated = 0;
    gameState->animationState.clear();

    gameState->lastRoomPos = make_float2(0, 0);
    refreshEntityLoadArena();

    gameState->isRoomDark = false;
    gameState->darknessTimer = 0;
    gameState->renderer.lightDarkeness = 1;

    if(startWorld) {
        startGame(gameState, true);
    } else {
        initRoomManager(&gameState->roomManager, &gameState->roomLevels);
    }

}

void explodeEntity(GameState *gameState, Entity *e, Entity *hitEnt) {
    addExplosionEntity(&gameState->roomManager, &gameState->entities, &gameState->entityAnimations, &gameState->animationState, hitEnt->T.pos);
    queueRemoveEntityFromWorld(gameState, hitEnt);

    float explosionRadiusSqr = sqr_float(EXPLOSIVE_BARRELL_RADIUS);

    playExplosionSound(gameState);

    for(int i = 0; i < gameState->entities.entityCount; i++) {
        Entity *testE = &gameState->entities.entities[i];
        if(testE != e && !entityHasFlags(testE, ENTITY_FLAG_QUEUED_FOR_DELETE)) {
            float2 vec = minus_float2(testE->T.pos.xy, hitEnt->T.pos.xy);
            float vecLength = float2_magnitude_sqr(vec);
            if(vecLength <= explosionRadiusSqr) {
                if(entityHasFlags(testE, ENTITY_FLAG_HURTABLE_ENEMY | ENTITY_FLAG_HURTABLE_PLAYER)) {
                    float normalize = 1.0f - (vecLength / explosionRadiusSqr);
                    float2 normal = normalize_float2(vec);
                    //NOTE: Hurt entity and hit them back
                    float knockBackMagnitude = normalize*30;
                    if(!entityHasFlags(testE, ENTITY_IMMUNE_TO_EXPLOSION)) {
                        testE->velocity = plus_float2(testE->velocity, scale_float2(knockBackMagnitude, normal));
                    }
                    hurtEntity(gameState, &gameState->animationState, testE, normalize*e->damage);
                } else if(entityHasFlags(testE, ENTITY_FLAG_EXPLOSIVE)) {
                    if(testE->coolDownTimer <= 0) {
                        testE->coolDownTimer = 0.4f;
                    }
                }
                gameState->camera.shakeTimer = 1;
            }
        }
    }
}

void hurtEntityAndKnockBack(GameState *gameState, float2 direction, Entity *hitEnt, int damage) {
    float2 normal = normalize_float2(direction);
    float knockBackMagnitude = 50;
    hitEnt->velocity = plus_float2(hitEnt->velocity, scale_float2(knockBackMagnitude, normal));
    hurtEntity(gameState, &gameState->animationState, hitEnt, damage);
}

void handleEntityCollision(GameState *gameState, Entity *e, Entity *hitEnt) {
    if(e->flags & (u64)ENTITY_FLAG_BULLET) {
        queueRemoveEntityFromWorld(gameState, e);

        bool willHurt = (hitEnt->flags & (u64)ENTITY_FLAG_HURTABLE_ENEMY) && (e->flags & (u64)ENTITY_FLAG_FROM_PLAYER);
        bool willHurt1 = (hitEnt->flags & (u64)ENTITY_FLAG_HURTABLE_PLAYER) && (e->flags & (u64)ENTITY_FLAG_FROM_ENEMY);
        if(willHurt || willHurt1) {
            if(!entityIsHurtOrDyingAnimation(hitEnt)) {
                queueRemoveEntityFromWorld(gameState, e);
                hurtEntity(gameState, &gameState->animationState, hitEnt, e->damage);
            }
        }

        if(hitEnt->flags & (u64)ENTITY_FLAG_EXPLOSIVE) {
            explodeEntity(gameState, e, hitEnt);
        }
    }

    if(!entityIsHurtOrDyingAnimation(hitEnt) && !entityIsHurtOrDyingAnimation(e)) {
        if(entityHasFlags(e, ENTITY_SPINNER_BRAIN) && entityHasFlags(hitEnt, ENTITY_FLAG_HURTABLE_ENEMY | ENTITY_FLAG_HURTABLE_PLAYER) && !entityHasFlags(hitEnt, ENTITY_SPINNER_BRAIN)) {
            hurtEntityAndKnockBack(gameState, minus_float2(hitEnt->T.pos.xy, e->T.pos.xy), hitEnt, e->damage);
            hitEnt->stunCoolDown = MAX_STUN_TIMER;
        }
    }

    if(!entityIsHurtOrDyingAnimation(hitEnt) && !entityIsHurtOrDyingAnimation(e)) {
        if(entityHasFlags(e, ENTITY_FLAG_BRAIN_GRUNT | ENTITY_FLAG_BRAIN_PLAYER)  && entityHasFlags(hitEnt, ENTITY_SPINNER_BRAIN)) {
            hurtEntityAndKnockBack(gameState, minus_float2(e->T.pos.xy, hitEnt->T.pos.xy), e, hitEnt->damage);
            e->stunCoolDown = MAX_STUN_TIMER;
        }
    }
}

void handleEntityTrigger(GameState *gameState, Entity *e, Entity *hitEnt) {
    if((e->flags & (u64)ENTITY_FLAG_BRAIN_PLAYER)) {
        if((hitEnt->flags & (u64)ENTITY_FLAG_AMMO)) {
            //NOTE: Pick up the ammo
            queueRemoveEntityFromWorld(gameState, hitEnt);
            e->ammo += 5;
            playSound(&gameState->soundAssets.reload);
        } else if((hitEnt->flags & (u64)ENTITY_FLAG_KEY)) {
            //NOTE: Pick up key
            queueRemoveEntityFromWorld(gameState, hitEnt);
            e->keyCount++;
            playSound(&gameState->soundAssets.keyPickup);
         } else if((hitEnt->flags & (u64)ENTITY_FLAG_CLOCK)) {
            //NOTE: Pick up clock
            queueRemoveEntityFromWorld(gameState, hitEnt);
            gameState->slowTimer = MAX_SPEED_TIMER;
            gameState->clockSpeed = 0;
            e->recentItemTimer = MAX_SPEED_TIMER;
            e->maxRecentItemTimer = MAX_SPEED_TIMER;
            e->recentItem = gameState->imageFiles.clock;
            playSound(&gameState->soundAssets.dialogClock);
            playSound(&gameState->soundAssets.clockPickup);
        } else if((hitEnt->flags & (u64)ENTITY_FLAG_HEART)) {
            //NOTE: Pick up heart
            queueRemoveEntityFromWorld(gameState, hitEnt);
            // e->recentItem = gameState->imageFiles.heart;
            playSound(&gameState->soundAssets.heartPickup);
            e->health += 2;
        }
    }
}

void addPlayerTrail(GameState *gameState, TransformX T, Texture *t) {
    assert(gameState->playerTrailIndex < arrayCount(gameState->playerTrails));
    PlayerSlowDownTrail *r = gameState->playerTrails + gameState->playerTrailIndex;
    gameState->playerTrailCount++;
    if(gameState->playerTrailCount > arrayCount(gameState->playerTrails)) {
        gameState->playerTrailCount = arrayCount(gameState->playerTrails);
    }

    gameState->playerTrailIndex++;
    if(gameState->playerTrailIndex >= arrayCount(gameState->playerTrails)) {
        gameState->playerTrailIndex = 0;
    }

    r->t = t;
    r->T = T;
}

void renderPlayerTrail(GameState *gameState) {
    float trailLength = (gameState->slowTimer / MAX_SPEED_TIMER);
    if(gameState->startGameTimer > 0) {
        //NOTE: If starting scene of the game, don't render the trail.
        trailLength = 0;
    }
    int capacity = arrayCount(gameState->playerTrails);
    int count = gameState->playerTrailCount;
    int index = gameState->playerTrailIndex;

    int indexStart = round((1.0f - trailLength) * count);

    int start = (count < capacity) ? 0 : index;

    for(int i = indexStart; i < count; i++) {
        int currentIndex = (start + i) % capacity;

        PlayerSlowDownTrail *trail = gameState->playerTrails + currentIndex;

        float alpha = 0.2f*((float)i / (float)count);

        pushRenderTexture(&gameState->renderer.renderCommands,
                          make_transformX(trail->T.pos, trail->T.scale, trail->T.rotation),
                          trail->t,
                          make_float4(1, 1, 1, alpha));
    }
}

void integrateVelocity(GameState *gameState, Entities *entities, Entity *e, float dt) {
    float2 deltaP = {};
    deltaP.x = e->velocity.x * dt;
    deltaP.y = e->velocity.y * dt;

    assert(!entityHasFlags(e, ENTITY_FLAG_QUEUED_FOR_DELETE));

    int iterations = 4;
    float tRemaining = 1.0f;

    for(int i = 0; i < iterations && tRemaining > 0.001f; i++) {
        HitPacket hitInfo = castRayAgainstEntities(entities, e, deltaP, (u64)ENTITY_FLAG_COLLIDABLE);
        HitPacket roomHitInfo = castRayAgainstRoomBounds(&gameState->roomManager, e, deltaP);
        if(roomHitInfo.tAt < hitInfo.tAt) {
            //NOTE: use the room
            hitInfo = roomHitInfo;
        }

        if(hitInfo.hit) {
            getTileAndSubtractEntity(&gameState->roomManager, e);
            e->T.pos.xy = plus_float2(e->T.pos.xy, scale_float2(hitInfo.tAt, deltaP));
            getTileAndAddEntity(&gameState->roomManager, e);

            float2 remainingP = scale_float2(1.0f - hitInfo.tAt, deltaP);

            deltaP = minus_float2(remainingP, scale_float2(float2_dot(remainingP, hitInfo.normal), hitInfo.normal));
            e->velocity = minus_float2(e->velocity, scale_float2(float2_dot(e->velocity, hitInfo.normal), hitInfo.normal));

            tRemaining *= (1.0f - hitInfo.tAt);

            if(hitInfo.e) {
                handleEntityCollision(gameState, e, hitInfo.e);
            }
        } else {
            getTileAndSubtractEntity(&gameState->roomManager, e);
            e->T.pos.xy = plus_float2(e->T.pos.xy, deltaP);
            getTileAndAddEntity(&gameState->roomManager, e);
            tRemaining = 0;
        }
    }

    for(int i = 0; i < entities->entityCount; i++) {
        Entity *testE = &entities->entities[i];
        if(testE != e && ((testE->flags & (u64)ENTITY_FLAG_TRIGGER))) {
            float2 scale = scale_float2(0.5f, plus_float2(testE->collisionScale, e->collisionScale));

            Rect2f r = make_rect2f_center_dim(testE->T.pos.xy, scale);

            if(in_rect2f_bounds(r, e->T.pos.xy)) {
                handleEntityTrigger(gameState, e, testE);
            }
        }
    }

    float drag = e->drag;
    float decay_factor = expf(-drag * dt);
    e->velocity.x *= decay_factor;
    e->velocity.y *= decay_factor;
}

void updateAndRenderEntity(GameState *gameState, Renderer *renderer, RendererCommands *commands, Entity *e, float dt, float2 planeSize) {
    //DEBUG CODE:
    if(gameState->debug_commandBuffer.debug_InputBufferOpenState != DEBUG_COMMAND_BUFFER_CLOSED) {
        gameState->dt = 0;
    }

    integrateVelocity(gameState, &gameState->entities, e, gameState->dt);

    Texture *t = 0;

    if(easyAnimation_isControllerValid(&e->animationController)) {
        t = easyAnimation_updateAnimation_getTexture(&e->animationController, &gameState->animationState.animationItemFreeListPtr, dt);
    } else {
        assert(false);
    }

    if((e->flags & (u64)ENTITY_FLAG_FINISH_ON_ANIMATION_END) && e->animationController.finishedAnimationLastUpdate){
        if(entityHasFlags(e, ENTITY_FLAG_BRAIN_PLAYER)) {
            if(gameState->currentMode == GAME_MODE_PLAY_MODE) {
                //NOTE: Is Player so game over
                goToGameOver(gameState);
            }
        } else {
            //NOTE: Check if is the boss
            if(entityHasFlags(e, ENTITY_FLAG_BRAIN_BOSS_1) && gameState->isBossActive) {
                //NOTE: Boss was killed so deactivate the boss state
                gameState->isBossActive = false;
                easySound_fadeSoundOut(gameState->backgroundMainAudio, 1);
                gameState->backgroundMainAudio = playSound(&gameState->soundAssets.backgroundMusic[0]);
                gameState->backgroundMainAudio->volume = 0.5f;
            }
            queueRemoveEntityFromWorld(gameState, e);
            //NOTE: Don't render this frame
            t = 0;
        }
    }

    updateStunTimer(gameState, e);
    updateFootstepTimer(gameState, e);
    updateEntityBrain(gameState, e, &gameState->animationState, planeSize);

    if(entityHasFlags(e, ENTITY_FLAG_LIGHT)) {
        pushRenderLight(&gameState->renderer, e->T.pos, make_float3(1, 1, 1));
    }

    if(entityHasFlags(e, ENTITY_FLAG_EXPLOSIVE) && e->coolDownTimer > 0) {
        e->coolDownTimer -= gameState->dt;
        if(e->coolDownTimer <= 0) {
            explodeEntity(gameState, e, e);
        }
    }

    float3 pos = e->T.pos;
    float3 scale = e->T.scale;

    if(t) {
        float4 color = make_float4(1, 1, 1, 1);

        if(entityHasFlags(e, ENTITY_FLAG_FLIPPED_ON_Y)) {
            scale.x *= -1;
        }
        if(entityHasFlags(e, ENTITY_FLAG_BRAIN_PLAYER)) {
            renderPlayerTrail(gameState);
            TransformX TX = e->T;
            TX.scale = scale;
            addPlayerTrail(gameState, TX, t);
        }

        if(entityHasFlags(e, ENTITY_FLAG_SHADOW)) {
            float3 shadowPos = pos;
            shadowPos.y -= e->shadowOffsetY;
            pushRenderTexture(commands, make_transformX(shadowPos, make_float3(e->shadowScale.x, e->shadowScale.y, 1), e->T.rotation), gameState->imageFiles.shadow, make_float4(1, 1, 1, 0.1f));
        }
        pushRenderTexture(commands, make_transformX(pos, scale, e->T.rotation), t, color);
    }

    //NOTE: Render the recent pickup item above the player's or entities head
    if(e->recentItem) {
        e->recentItemTimer -= gameState->dt;
        float3 renderP = e->T.pos;
        renderP.y += 0.5f*e->T.scale.y;
        float alpha = gameState->slowTimer / MAX_SPEED_TIMER;
        pushRenderTexture(&gameState->renderer.renderCommands, make_transformX(renderP, make_float3(0.5f, 0.5f, 1), e->T.rotation), e->recentItem, make_float4(1, 1, 1, alpha));
        if(e->recentItemTimer <= 0) {
            e->recentItem = 0;
        }
    }
}