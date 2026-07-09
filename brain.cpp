inline bool entityIsHurtOrDyingAnimation(Entity *e) {
    return easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->hurt) || easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->death) || easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->completeDeath);
}

inline bool entityIsIdleAnimation(Entity *e) {
    return easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->idle) || easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->idleLeft) || easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->idleRight) || easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->idleUp) || easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->idleDown);
}

inline bool entityIsRunAnimation(Entity *e) {
    return easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->run) || easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->runLeft) || easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->runRight) || easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->runUp) || easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->runDown);
}

struct AnimationFacing {
    Animation *idle;
    Animation *run;
};

AnimationFacing getEntityFacingDirection(Entity *e) {
    AnimationFacing result = {};
    if(get_abs_value(e->velocity.x) > get_abs_value(e->velocity.y)) {
        if(e->velocity.x > 0) {
            result.idle = &e->animations->idleRight;
            result.run = &e->animations->runRight;
        } else {
            result.idle = &e->animations->idleLeft;
            result.run = &e->animations->runLeft;
        }
    } else {
        if(e->velocity.y > 0) {
            result.idle = &e->animations->idleUp;
            result.run = &e->animations->runUp;
        } else {
            result.idle = &e->animations->idleDown;
            result.run = &e->animations->runDown;
        }
    }
    return result;
}

struct NavCell {
    int2 p;
    int2 cameFrom;
    NavCell *next;
    NavCell *prev;
};

bool brain_isNotVisitedAndInBounds(RoomManager *roomManager, int2 originOfGrid, bool *visited, int arraySize, int2 p) {
    bool safe = false;
    int2 testP = {.x = p.x - originOfGrid.x, .y = p.y - originOfGrid.y};
    if(testP.x >= 0 && testP.x < arraySize && testP.y >= 0 && testP.y < arraySize) {
        //NOTE: In Bounds
        safe = !visited[(testP.y * arraySize) + testP.x];
        if(safe) {
            //NOTE: Check whether there's an entity in the way
            Tile *tile = getTileFromWorldPos(roomManager, make_float2(p.x, p.y));
            if(!(tile && tile->collisionEntityIds.count == 0)) {
                safe = false;
            }
            visited[(testP.y * arraySize) + testP.x] = true;
        }

    }
    return safe;
}

void navList_PushBack(RoomManager *roomManager, int2 originOfGrid, bool *visited, int arraySize, NavCell *sentinel, int2 p, int2 cameFrom) {
    if(brain_isNotVisitedAndInBounds(roomManager, originOfGrid, visited, arraySize, p)) {
        // 1. Allocate from the arena
        NavCell *newCell = pushStruct(&globalPerFrameArena, NavCell);

        // 2. Set the data
        newCell->p = p;
        newCell->cameFrom = cameFrom;

        // 3. Link it into the doubly-linked list (at the end, before sentinel)
        newCell->next = sentinel;
        newCell->prev = sentinel->prev;

        newCell->prev->next = newCell;
        sentinel->prev = newCell;
    }
}

void entityMakeRun(Entity *e, AnimationState *animationState, Animation *animation) {
    if(!entityIsHurtOrDyingAnimation(e) && !easyAnimation_getCurrentAnimation(&e->animationController, animation)) {
        easyAnimation_emptyAnimationContoller(&e->animationController, &animationState->animationItemFreeListPtr);
        easyAnimation_addAnimationToController(&e->animationController, &animationState->animationItemFreeListPtr, animation, e->animationSpeed);
    }
}

void entityMakeIdle(Entity *e, AnimationState *animationState, Animation *animation) {
    if(!entityIsHurtOrDyingAnimation(e) && !easyAnimation_getCurrentAnimation(&e->animationController, animation)) {
        easyAnimation_emptyAnimationContoller(&e->animationController, &animationState->animationItemFreeListPtr);
        easyAnimation_addAnimationToController(&e->animationController, &animationState->animationItemFreeListPtr, animation, e->animationSpeed);
    }
}

void playFootstepSound(GameState *gameState, Entity *e) {
    if(e->cooldownFootstepSound > FOOTSTEP_TIME_INTERVAL) {
        int soundIndex = random_between_int(0, arrayCount(gameState->soundAssets.footsteps));
        assert(soundIndex < arrayCount(gameState->soundAssets.footsteps));
        playSound(&gameState->soundAssets.footsteps[soundIndex]);
        e->cooldownFootstepSound = 0;
    }
}


void playExplosionSound(GameState *gameState) {
    int soundIndex = random_between_int(0, arrayCount(gameState->soundAssets.explosion));
    assert(soundIndex < arrayCount(gameState->soundAssets.explosion));
    playSound(&gameState->soundAssets.explosion[soundIndex]);
}
void playVaseBreakSound(GameState *gameState) {
    int soundIndex = random_between_int(0, arrayCount(gameState->soundAssets.vaseBreak));
    assert(soundIndex < arrayCount(gameState->soundAssets.vaseBreak));
    playSound(&gameState->soundAssets.vaseBreak[soundIndex]);
}

void playPlayerHurtSound(GameState *gameState) {
    int soundIndex = random_between_int(0, arrayCount(gameState->soundAssets.hurtPlayer));
    assert(soundIndex < arrayCount(gameState->soundAssets.hurtPlayer));
    playSound(&gameState->soundAssets.hurtPlayer[soundIndex]);
}

void playEnemyHurtSound(GameState *gameState) {
    int soundIndex = random_between_int(0, arrayCount(gameState->soundAssets.hurtEnemy));
    assert(soundIndex < arrayCount(gameState->soundAssets.hurtEnemy));
    playSound(&gameState->soundAssets.hurtEnemy[soundIndex]);
}

void playGunshotSound(GameState *gameState) {
    int soundIndex = random_between_int(0, arrayCount(gameState->soundAssets.gunshot));
    assert(soundIndex < arrayCount(gameState->soundAssets.gunshot));
    playSound(&gameState->soundAssets.gunshot[soundIndex]);
}

inline void updateFootstepTimer(GameState *gameState, Entity *e) {
    e->cooldownFootstepSound += gameState->dt;
}

inline void updateStunTimer(GameState *gameState, Entity *e) {
    e->stunCoolDown -= gameState->dt;
    if(e->stunCoolDown < 0) {
        e->stunCoolDown = 0;
    }
}

Entity *getClosestPlayer(GameState *gameState, float2 pos) {
    Entity *result = 0;
    float maxDist = FLT_MAX;
    for(int i = 0; i < gameState->entities.entityCount; i++) {
        Entity *e = &gameState->entities.entities[i];
        if(!entityHasFlags(e, ENTITY_FLAG_QUEUED_FOR_DELETE) && entityHasFlags(e, ENTITY_FLAG_BRAIN_PLAYER)) {
            float d = float2_magnitude(minus_float2(pos, e->T.pos.xy));
            if(d < maxDist) {
                maxDist = d;
                result = e;
            }
        }
    }
    return result;
}

Entity *getLowestHealthPlayer(GameState *gameState) {
    Entity *result = 0;
    float lowestHealth = FLT_MAX;
    for(int i = 0; i < gameState->entities.entityCount; i++) {
        Entity *e = &gameState->entities.entities[i];
        if(!entityHasFlags(e, ENTITY_FLAG_QUEUED_FOR_DELETE) && entityHasFlags(e, ENTITY_FLAG_BRAIN_PLAYER)) {
            if(e->health < lowestHealth) {
                lowestHealth = e->health;
                result = e;
            }
        }
    }
    return result;
}

Entity *getFirstPlayer(GameState *gameState) {
    Entity *result = 0;
    for(int i = 0; i < gameState->entities.entityCount; i++) {
        Entity *e = &gameState->entities.entities[i];
        if(!entityHasFlags(e, ENTITY_FLAG_QUEUED_FOR_DELETE) && entityHasFlags(e, ENTITY_FLAG_BRAIN_PLAYER)) {
            result = e;
            break;
        }
    }
    return result;
}

void pushNavCellOnLinkedList(NavCell *sentinel, int2 p) {
    NavCell *newCell = pushStruct(&globalPerFrameArena, NavCell);

    // 2. Set the data
    newCell->p = p;

    // 3. Link it into the doubly-linked list (at the end, before sentinel)
    newCell->next = sentinel;
    newCell->prev = sentinel->prev;

    newCell->prev->next = newCell;
    sentinel->prev = newCell;

}

int2 getClosestSafePosition(GameState *gameState, int2 startP, int2 fallbackPosition) {
    // 1. Define the search radius based on your max iterations.
    // If searchCount < 100, we can't possibly step more than 100 tiles away.
    int maxSearchCount = 100;
    int radius = maxSearchCount;
    int vistiedDim = (radius * 2) + 1; // 201x201 buffer

    // 2. Allocate and zero the visited buffer
    unsigned char *visited = (unsigned char *)pushSize(&globalPerFrameArena, vistiedDim * vistiedDim);

    // 3. Define the origin (the world coordinate that maps to the center of our array)
    int2 origin = { startP.x - radius, startP.y - radius };

    NavCell *sentinel = pushStruct(&globalPerFrameArena, NavCell);
    sentinel->next = sentinel->prev = sentinel;

    // Push start and mark visited at the center of the buffer
    pushNavCellOnLinkedList(sentinel, startP);
    visited[radius * vistiedDim + radius] = 1;

    int2 result = fallbackPosition;
    int searchCount = 0;
    bool found = false;

    while(sentinel->next != sentinel && !found && searchCount < maxSearchCount) {
        NavCell *test = sentinel->next;

        // Pop
        sentinel->next = test->next;
        test->next->prev = sentinel;

        Tile *t = getTileFromWorldPos(&gameState->roomManager, { (float)test->p.x, (float)test->p.y });

        if(t && t->allEntityIds.count == 0) {
            found = true;
            result = test->p;
        } else if(t) {
            int2 neighbors[] = {
                {test->p.x + 1, test->p.y}, {test->p.x - 1, test->p.y},
                {test->p.x, test->p.y + 1}, {test->p.x, test->p.y - 1}
            };

            for(int i = 0; i < 4; ++i) {
                int2 n = neighbors[i];

                // Map world coordinate to local array index
                int localX = n.x - origin.x;
                int localY = n.y - origin.y;

                // Safety check: stay within the allocated buffer bounds
                if(localX >= 0 && localX < vistiedDim && localY >= 0 && localY < vistiedDim) {
                    int index = localY * vistiedDim + localX;
                    if(!visited[index]) {
                        visited[index] = 1;
                        pushNavCellOnLinkedList(sentinel, n);
                    }
                }
            }
        }
        searchCount++;
    }
    return result;
}

bool isEntityStunned(Entity *e) {
    return e->stunCoolDown > 0;
}

void updateEntityBrain(GameState *gameState, Entity *e, AnimationState *animationState, float2 planeSize) {
    if(e->flags & (u64)ENTITY_SPINNER_BRAIN) {
        //NOTE: Spinner brain so move back and forward
        if(easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->idle)) {
            //NOTE: Spin
            e->T.rotation.z += 100*gameState->dt;
        }

        if(!easyAnimation_getCurrentAnimation(&e->animationController, &e->animations->death)) {
            float epsilon = 0.1;
            float2 diffVector = {};
            //NOTE: Travel from point A to B
            if(e->indexPosition == 0) {
                diffVector = minus_float2(e->targetPosition.xy, e->T.pos.xy);
                if(float2_magnitude(minus_float2(e->targetPosition.xy, e->T.pos.xy)) < epsilon) {
                    e->indexPosition = 1;
                }
            } else if(e->indexPosition == 1) {
                diffVector = minus_float2(e->startPosition.xy, e->T.pos.xy);
                if(float2_magnitude(minus_float2(e->startPosition.xy, e->T.pos.xy)) < epsilon) {
                    e->indexPosition = 0;
                }

            }
            e->velocity = scale_float2(10, normalize_float2(diffVector));
        }
    } else if(e->flags & (u64)ENTITY_FLAG_BRAIN_BOSS_1) {
        //NOTE: Move through different phases
        float movementSpeed = 1;
        float healthFraction = e->health / MAX_BOSS_HEALTH;
        if(healthFraction < 0.8f && healthFraction > 0.4f) {
            movementSpeed = 3;
        } else if(healthFraction < 0.4f) {
            movementSpeed = 4;
        }

        // if(e->aiPhase == ENTITY_AI_PHASE_1) {
        // } else if() {

        // }
        getTileAndSubtractEntity(&gameState->roomManager, e);

        e->T.pos.x = gameState->camera.T.pos.x + 0.5f*ROOM_WIDTH;
        float halfLevelHeight = 0.5f * ROOM_HEIGHT;
        e->T.pos.y = (0.2f*ROOM_HEIGHT)*sin(e->aiTimer) +halfLevelHeight;

        getTileAndAddEntity(&gameState->roomManager, e);

        e->aiTimer += movementSpeed*gameState->dt;
        //NOTE: Make sure the timer stays within bounds
        while(e->aiTimer > TAU32) {
            e->aiTimer -= TAU32;
        }

        //NOTE: Shoot and move
        e->coolDownTimer += movementSpeed*gameState->dt;
        if(e->coolDownTimer > 1 && !entityIsHurtOrDyingAnimation(e)) {
            float3 startP = e->T.pos;
            Entity *bullet = addEnemyBulletEntity(&gameState->roomManager, &gameState->entities,  &gameState->entityAnimations, &gameState->animationState, startP, true);
            if(bullet) {
                bullet->velocity = scale_float2(10, make_float2(-1, 0));

            }
            e->coolDownTimer = 0;
        }
    } else if(e->flags & (u64)ENTITY_FLAG_BRAIN_GRUNT) {
        Entity *closestPlayer = getClosestPlayer(gameState, e->T.pos.xy);

        if(gameState->gameplayFlags & GAME_PLAY_GRUNTS_ATTACK) { //NOTE: Gameplay flag that can be set if the grunts are actively searching and attacking
            if(!entityIsHurtOrDyingAnimation(e) && closestPlayer && !isEntityStunned(e)) {
                e->coolDownTimer += gameState->dt;
                float shootDistance = 3.0f;
                float2 rayDir = normalize_float2(minus_float2(closestPlayer->T.pos.xy, e->T.pos.xy));
                float2 ray = scale_float2(shootDistance, rayDir);
                HitPacket rayPacket = castRayAgainstEntities(&gameState->entities, e, ray, (u64)(ENTITY_FLAG_COLLIDABLE | ENTITY_FLAG_BRAIN_PLAYER));
                float distFromExplosiveBarrell = sqr_float(EXPLOSIVE_BARRELL_RADIUS);
                if(rayPacket.hit && (rayPacket.e == closestPlayer || (entityHasFlags(rayPacket.e, ENTITY_FLAG_EXPLOSIVE) && float2_magnitude_sqr(minus_float2(rayPacket.e->T.pos.xy, closestPlayer->T.pos.xy)) < distFromExplosiveBarrell))) {
                    if(e->coolDownTimer > 1 && !entityIsHurtOrDyingAnimation(e)) {
                        float3 startP = e->T.pos;
                        Entity *bullet = addEnemyBulletEntity(&gameState->roomManager, &gameState->entities,  &gameState->entityAnimations, &gameState->animationState, startP);
                        if(bullet) {
                            bullet->velocity = scale_float2(10, rayDir);

                        }
                        e->coolDownTimer = 0;
                    }
                    entityMakeIdle(e, &gameState->animationState, &e->animations->idle);
                } else  {
                    //NOTE: Can't see player so try move toward him
                    RoomManager *roomManager = &gameState->roomManager;

                    int searchSize = GRUNT_SEARCH_SIZE;
                    bool *visited = pushArray(&globalPerFrameArena, searchSize*searchSize, bool);
                    NavCell *sentinel = pushStruct(&globalPerFrameArena, NavCell);
                    sentinel->next = sentinel->prev = sentinel;

                    int2 goalP = { .x = (int)(round(e->T.pos.x)),  .y = (int)(round(e->T.pos.y)) };
                    int2 originOfGrid = { goalP.x - (searchSize / 2), goalP.y - (searchSize / 2) };

                    int2 startP = { .x = (int)(round(closestPlayer->T.pos.x)), .y = (int)(round(closestPlayer->T.pos.y)) };
                    navList_PushBack(roomManager, originOfGrid, visited, searchSize, sentinel, startP, startP);

                    NavCell *found = 0;
                    while(sentinel->next != sentinel && !found) {
                        NavCell *test = sentinel->next;
                        sentinel->next = test->next;
                        test->next->prev = sentinel;

                        if(test->p.x == goalP.x && test->p.y == goalP.y) {
                            //NOTE: Found the entity so finish
                            found = test;
                            //NOTE: Now see if the entity is in the center region of the tile or not
                            float bounds = 0.2f;
                        } else {
                            //NOTE: Push all the other ones on
                            navList_PushBack(roomManager, originOfGrid,  visited, searchSize, sentinel, {.x = test->p.x + 1, .y = test->p.y}, test->p);
                            navList_PushBack(roomManager, originOfGrid, visited, searchSize, sentinel,  {.x = test->p.x - 1, .y = test->p.y}, test->p);
                            navList_PushBack(roomManager, originOfGrid, visited, searchSize, sentinel,  {.x = test->p.x, .y = test->p.y + 1}, test->p);
                            navList_PushBack(roomManager, originOfGrid, visited, searchSize, sentinel,  {.x = test->p.x, .y = test->p.y - 1}, test->p);
                        }
                    }

                    if(found) {
                        e->velocity = scale_float2(e->speed*gameState->dt, normalize_float2(minus_float2(int2_to_float2(found->cameFrom), e->T.pos.xy)));
                        entityMakeRun(e, &gameState->animationState, &e->animations->run);
                        pushRenderTexture(&gameState->renderer.renderCommands, make_transformX_float2(int2_to_float2(found->cameFrom), make_float2(0.3f, 0.3f)), gameState->imageFiles.whiteImage, MY_COLOR_TOMATO);

                        if(e->velocity.x < 0) {
                            e->flags |= ENTITY_FLAG_FLIPPED_ON_Y;
                        } else {
                             e->flags &= ~(ENTITY_FLAG_FLIPPED_ON_Y);
                        }
                    } else {
                        entityMakeIdle(e, &gameState->animationState, &e->animations->idle);
                    }
                }
            }
        }
    } else if(e->flags & (u64)ENTITY_FLAG_BRAIN_PLAYER) {
    #if REGENERATE_HEALTH
        e->health += gameState->dt;
    #endif

        if(e->health > MAX_HEALTH) {
            e->health = MAX_HEALTH;
        }

        bool isRunning = false;
        float2 dP = {};
        assert(gameState->gamepadCount > 0);
        GamePad *gamepad = &gameState->gamepads[0];

        dP = gamepad->sticks[0];

        if(float2_magnitude(dP) > 0) {
            isRunning = true;
        }

        if(!(dP.x == 0 && dP.y == 0)) {
            playFootstepSound(gameState, e);
        }

        dP = normalize_float2(dP);
        if(e->stunCoolDown > 0) {
            //NOTE: Can't move while stunned
            dP = make_float2(0, 0);
        }
        e->velocity = plus_float2(e->velocity, scale_float2(gameState->dt*e->speed, dP));

        float2 mouseP = getWorldPFromMouse(gameState, planeSize, true);
        float2 mouseVector = minus_float2(mouseP, e->T.pos.xy);

        if(!gamepad->isKeyboard) {
            if(float2_magnitude(gamepad->sticks[1]) > 0) {
                //NOTE: use second stick for aiming
                mouseVector = gamepad->sticks[1];
                e->shootDirection = mouseVector;
            } else {
                //NOTE: Default to the last valid shoot direction if user wasn't holding the stick in any direction
                mouseVector = e->shootDirection;
            }
        }

        if(mouseVector.x < 0) {
            e->flags |= ENTITY_FLAG_FLIPPED_ON_Y;
        } else {
             e->flags &= ~(ENTITY_FLAG_FLIPPED_ON_Y);
        }

        // AnimationFacing facingAnimation = getEntityFacingDirection(e);
        if(isRunning) {
            entityMakeRun(e, &gameState->animationState, &e->animations->run);
        } else {
            entityMakeIdle(e, &gameState->animationState, &e->animations->idle);
        }

        if(!entityIsHurtOrDyingAnimation(e) && !isEntityStunned(e)) {
            bool wasInteraction = false;
            if(wasKeyPressed(gameState->keys.keys[KEY_SPACE])) {
                //NOTE: See if it's an interaction first like opening a chest. If there's no interaction, try shoot
                float2 ray = { .x = 0, .y = 0.1f };
                HitPacket hitPacket = castRayAgainstEntities(&gameState->entities, e, ray, ENTITY_FLAG_COLLIDABLE);

                if(!hitPacket.hit) {
                    ray = { .x = 0.1f, .y = 0 };
                    hitPacket = castRayAgainstEntities(&gameState->entities, e, ray, ENTITY_FLAG_COLLIDABLE);

                    if(!hitPacket.hit) {
                        ray = { .x = -0.1f, .y = 0 };
                        hitPacket = castRayAgainstEntities(&gameState->entities, e, ray, ENTITY_FLAG_COLLIDABLE);
                    }
                }

                if(hitPacket.hit) {
                    Entity *interactionE = hitPacket.e;
                    if(interactionE && entityHasFlags(interactionE, ENTITY_FLAG_INTERACTBLE_CHEST | ENTITY_FLAG_INTERACTBLE_LOCK_DOOR) && easyAnimation_getCurrentAnimation(&interactionE->animationController, &interactionE->animations->idle)) {
                        //NOTE: Is chest so open the chest
                        wasInteraction = true;

                        if(entityHasFlags(interactionE, ENTITY_FLAG_INTERACTBLE_CHEST)) {
                            easyAnimation_emptyAnimationContoller(&interactionE->animationController, &animationState->animationItemFreeListPtr);
                            easyAnimation_addAnimationToController(&interactionE->animationController, &animationState->animationItemFreeListPtr, &interactionE->animations->run, interactionE->animationSpeed);
                            easyAnimation_addAnimationToController(&interactionE->animationController, &animationState->animationItemFreeListPtr, &interactionE->animations->hurt, interactionE->animationSpeed);
                            playSound(&gameState->soundAssets.chestOpen);

                            //NOTE: Spawn a key
                            int2 keyP = getClosestSafePosition(gameState, { .x = (int)(round(interactionE->T.pos.x)), .y = (int)(round(interactionE->T.pos.y)) }, {.x = (int)e->T.pos.x, .y = (int)e->T.pos.y });

                            float3 placementPos = make_float3(keyP.x, keyP.y, e->T.pos.z);

                            if(entityHasFlags(interactionE, ENTITY_FLAG_CHEST_CLOCK)) {
                                addClockEntity(&gameState->roomManager, &gameState->entities, &gameState->entityAnimations, &gameState->animationState, placementPos);
                            } else {
                                addKeyEntity(&gameState->roomManager, &gameState->entities, &gameState->entityAnimations, &gameState->animationState, placementPos);
                            }
                        } else if(entityHasFlags(interactionE, ENTITY_FLAG_INTERACTBLE_LOCK_DOOR)) {
                            if(e->keyCount > 0) {
                                //NOTE: Remove the colliable flag
                                interactionE->flags &= ~(ENTITY_FLAG_COLLIDABLE);
                                e->keyCount--;
                                easyAnimation_emptyAnimationContoller(&interactionE->animationController, &animationState->animationItemFreeListPtr);
                                easyAnimation_addAnimationToController(&interactionE->animationController, &animationState->animationItemFreeListPtr, &interactionE->animations->run, interactionE->animationSpeed);
                                easyAnimation_addAnimationToController(&interactionE->animationController, &animationState->animationItemFreeListPtr, &interactionE->animations->hurt, interactionE->animationSpeed);
                                playSound(&gameState->soundAssets.doorOpen);
                            } else {

                            }
                        }
                    }
                }
            }

            //NOTE: Player shoots
            if(!wasInteraction && e->ammo > 0 && gamepad->btns[CONTROLLER_BTN_SOUTH] == MY_KEY_STATE_PRESSED && (!gameState->editorState.gameEditorIsOpen || gameState->editorState.editorStateMode == EDITOR_STATE_PLAY)) {
                e->ammo--;
                float3 startP = e->T.pos;
                // startP.x += 0.4f;
                Entity *bullet = addPlayerBulletEntity(&gameState->roomManager, &gameState->entities,  &gameState->entityAnimations, &gameState->animationState, startP);
                if(bullet) {
                    bullet->velocity = scale_float2(10, normalize_float2(mouseVector));
                    playGunshotSound(gameState);
                }
            }
        }
    }
}