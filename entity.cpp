enum EntityFlags {
    ENTITY_FLAG_EXPLOSIVE = 1 << 0,
    ENTITY_FLAG_BRAIN_GRUNT = 1 << 1,
    ENTITY_FLAG_BRAIN_PLAYER = 1 << 2,
    ENTITY_FLAG_HURT_PLAYER = 1 << 3,
    ENTITY_FLAG_BULLET = 1 << 4,
    ENTITY_FLAG_COLLIDABLE = 1 << 5,
    ENTITY_FLAG_TRIGGER = 1 << 6,
    ENTITY_FLAG_AMMO = 1 << 7,
    ENTITY_FLAG_FINISH_ON_ANIMATION_END = 1 << 8,
    ENTITY_FLAG_HURTABLE_PLAYER = 1 << 9,
    ENTITY_FLAG_HURTABLE_ENEMY = 1 << 10,
    ENTITY_FLAG_FROM_PLAYER = 1 << 11,
    ENTITY_FLAG_FROM_ENEMY = 1 << 12,
    ENTITY_FLAG_ADDED_TO_TILE = 1 << 13,
    ENTITY_FLAG_FLIPPED_ON_Y = 1 << 14,
    ENTITY_FLAG_INTERACTBLE_CHEST = 1 << 15,
    ENTITY_FLAG_KEY = 1 << 16,
    ENTITY_FLAG_CLOCK = 1 << 17,
    ENTITY_FLAG_CHEST_CLOCK = 1 << 18,
    ENTITY_FLAG_CHEST_KEY = 1 << 19,
    ENTITY_FLAG_QUEUED_FOR_DELETE = 1 << 20,
    ENTITY_FLAG_INTERACTBLE_LOCK_DOOR = 1 << 21,
    ENTITY_FLAG_VASE = 1 << 22,
    ENTITY_FLAG_SHADOW = 1 << 23,
    ENTITY_SPINNER_BRAIN = 1 << 24,
    ENTITY_IMMUNE_TO_EXPLOSION = 1 << 25,
    ENTITY_FLAG_LIGHT = 1 << 26,
    ENTITY_FLAG_BRAIN_BOSS_1 = 1 << 27,
    ENTITY_FLAG_HEART = 1 << 28,
};

enum EntityAiPhase {
    ENTITY_AI_PHASE_1,
    ENTITY_AI_PHASE_2,
};

struct Entity {
    TransformX T;
    u64 flags;

    DefaultEntityAnimations *animations; //NOTE: This points to animations stored on the gameState
    EasyAnimation_Controller animationController;

    u32 id;

    char entityTypeId; //NOTE: we store a character that represents the entity type for saving. Not used by the gameplay code.

    float2 velocity;
    float2 collisionScale;
    float speed;
    float damage;
    float health;
    float drag;
    float coolDownTimer;
    int ammo;
    float animationSpeed;
    int keyCount;
    float cooldownFootstepSound;
    float2 shadowScale;
    float shadowOffsetY;
    int renderLayer;

    float recentItemTimer;
    float maxRecentItemTimer;
    Texture *recentItem;

    //NOTE: For entities with different AI phases
    EntityAiPhase aiPhase;
    float aiTimer; //NOTE: Multipurpose timer for ai behaviour

    //NOTE: For the spinner entity
    float3 startPosition;
    float3 targetPosition;
    u8 indexPosition;//NOTE: 0 for start, 1 for target
    float stunCoolDown;

    float2 shootDirection;

};

typedef struct RoomManager RoomManager;
Tile *getTileFromWorldPos(RoomManager *roomManager, float2 worldP);

void freeMemoryForEntityDelete(AnimationState *animationState, Entity *e) {
    easyAnimation_endAnimationController(&e->animationController, &animationState->animationItemFreeListPtr);
}

struct Entities {
    int entityCount;
    Entity entities[MAX_ENTITY_COUNT];
};

bool entityHasFlags(Entity *e, u64 flags) {
    return (e->flags & flags);
}

struct EntityQuery {
    Entity *e;
    int arrayIndex;
};

void getTileAndSubtractEntity(RoomManager *roomManager, Entity *e) {
    Tile *t = getTileFromWorldPos(roomManager, e->T.pos.xy);
    assert(t);
    if(entityHasFlags(e, ENTITY_FLAG_ADDED_TO_TILE))
    {
        assert(t->collisionEntityIds.count > 0);
        if(t && t->collisionEntityIds.count > 0) {
            bool found = false;
            for(int i = 0; i < t->collisionEntityIds.count; ++i) {
                if(t->collisionEntityIds[i] == e->id) {
                    t->collisionEntityIds.removeAt(i);
                    found = true;
                    break;
                }
            }
            assert(found);
        }
    }
    if(t && t->allEntityIds.count > 0) {
        bool found = false;
        for(int i = 0; i < t->allEntityIds.count; ++i) {
            if(t->allEntityIds[i] == e->id) {
                t->allEntityIds.removeAt(i);
                found = true;
                break;
            }
        }
        assert(found);
    }
}

void getTileAndAddEntity(RoomManager *roomManager, Entity *e) {
    Tile *t = getTileFromWorldPos(roomManager, e->T.pos.xy);
    if(!t) {
        printf("ERROR: %llu, %f, %f\n", e->flags, e->T.pos.x,e->T.pos.y);
    }
    assert(t);
    if(t) {
        if(entityHasFlags(e, ENTITY_FLAG_ADDED_TO_TILE)) {
            t->collisionEntityIds.push(e->id);
        }

        t->allEntityIds.push(e->id);
    }
}

void updateEntityPosition(RoomManager *roomManager, Entity *e, float3 newPos) {
    getTileAndSubtractEntity(roomManager, e);
    e->T.pos = newPos;
    getTileAndAddEntity(roomManager, e);
}


EntityQuery findEntityById(Entities *entities, u32 id) {
    EntityQuery result = {};
    for(int i = 0; i < entities->entityCount && !result.e; i++) {
        Entity *e = entities->entities + i;
        if(e->id == id) {
            result.e = e;
            result.arrayIndex = i;
            break;
        }
    }
    return result;
}

static int global_entityId = 1;

Entity *makeNewEntity(RoomManager *manager, Entities *entities, DefaultEntityAnimations *entityAnimation, AnimationState *animationState, float3 worldP, u64 flags = 0, float animationSpeed = 0.13f) {
    Entity *e = 0;
    if(entities->entityCount < arrayCount(entities->entities)) {
        e = entities->entities + entities->entityCount++;

        memset(e, 0, sizeof(Entity));

        e->id = global_entityId++;
        e->velocity = make_float2(0, 0);
        e->T.scale = make_float3(0.9f, 0.9f, 1);
        e->collisionScale =  e->T.scale.xy;
        e->shadowScale = make_float2(0.7, 0.7);
        e->T.pos = make_float3(worldP.x, worldP.y, worldP.z);
        // print_float3(e->T.pos);
        // e->T.rotation = make_float4(-45, 0, 0, 0);
        e->speed = 150.0f;
        e->damage = 2;
        e->health = MAX_HEALTH;
        e->drag = 30.0f;
        e->ammo = 50;
        e->animationSpeed = animationSpeed;
        e->shadowOffsetY = 0.5f*e->T.scale.y;
        e->shootDirection = make_float2(1, 0);
        e->flags |= flags;


        easyAnimation_initController(&e->animationController);
        easyAnimation_addAnimationToController(&e->animationController, &animationState->animationItemFreeListPtr, &entityAnimation->idle, animationSpeed);
        e->animations = entityAnimation;

        assert(manager);
        Tile *tile = getTileFromWorldPos(manager, worldP.xy);
        assert(tile);
        if(entityHasFlags(e, ENTITY_FLAG_ADDED_TO_TILE)) {
            //NOTE: Add to the floor tile
            if(tile) {
                tile->collisionEntityIds.push(e->id);
            }
        }
        if(tile) {
            tile->allEntityIds.push(e->id);
        }
    }

    return e;
}

Entity *addGruntEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->grunt, animationState, worldP);
    if(e) {
        e->flags |= (u64)ENTITY_FLAG_BRAIN_GRUNT |(u64)ENTITY_FLAG_HURTABLE_ENEMY | (u64)ENTITY_FLAG_COLLIDABLE  | ENTITY_FLAG_SHADOW;
        e->health = 2;
        e->entityTypeId = '#';
    }
    return e;
}

Entity *addBossEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->boss, animationState, worldP);
    if(e) {
        e->flags |= (u64)ENTITY_FLAG_BRAIN_BOSS_1 |(u64)ENTITY_FLAG_HURTABLE_ENEMY | (u64)ENTITY_FLAG_COLLIDABLE  | ENTITY_FLAG_SHADOW;
        e->collisionScale = e->T.scale.xy = make_float2(5, 5);
        // e->shadowScale.x = 1.5f;
        // e->shadowOffsetY = 0.4f*e->T.scale.y;
        e->entityTypeId = '-';
        e->renderLayer = 1; //NOTE: On top of everything
        e->health = MAX_BOSS_HEALTH;
    }
    return e;
}


Entity *addHeartEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->heart, animationState, worldP, 0, 0.07f);
    if(e) {
        e->flags |= ENTITY_FLAG_TRIGGER | ENTITY_FLAG_HEART;
        e->collisionScale = e->T.scale.xy = make_float2(0.5f, 0.5f);
    }
    return e;
}

Entity *addPlayerEntity(RoomManager *roomManager, Entities *entities, DefaultEntityAnimations *entityAnimation, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, entityAnimation, animationState, worldP);
    if(e) {
        e->flags |= (u64)ENTITY_FLAG_BRAIN_PLAYER |(u64)ENTITY_FLAG_HURTABLE_PLAYER | (u64)ENTITY_FLAG_COLLIDABLE | ENTITY_FLAG_SHADOW;
        e->collisionScale = make_float2(0.6, 0.6);
    }
    return e;
}

Entity *addBarrellEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->barrell, animationState, worldP, ENTITY_FLAG_ADDED_TO_TILE);
     if(e) {
        e->flags |=(u64)ENTITY_FLAG_COLLIDABLE | ENTITY_FLAG_SHADOW;
        e->shadowScale.x = 1.5f;
        e->shadowOffsetY = 0.4f*e->T.scale.y;
        e->entityTypeId = '@';
    }
    return e;
}

Entity *addExplosiveBarrellEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->explosiveBarrell, animationState, worldP, ENTITY_FLAG_ADDED_TO_TILE);
    if(e) {
        e->flags |= (u64)ENTITY_FLAG_EXPLOSIVE | (u64)ENTITY_FLAG_COLLIDABLE | ENTITY_FLAG_SHADOW;
        e->damage = 10;
        e->shadowScale.x = 1.5f;
        e->shadowOffsetY = 0.4f*e->T.scale.y;
        e->entityTypeId = '!';
    }
    return e;
}

Entity *addAmmoEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->ammo, animationState, worldP);
    if(e) {
        e->flags |= (u64)ENTITY_FLAG_TRIGGER | (u64)ENTITY_FLAG_AMMO | ENTITY_FLAG_SHADOW;
        e->entityTypeId = '$';
    }

    return e;
}

Entity *addPlayerBulletEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->playerBullet, animationState, worldP);
    if(e) {
        e->drag = 0;
        e->collisionScale = e->T.scale.xy = make_float2(0.2f, 0.2f);
        e->flags |= (u64)ENTITY_FLAG_BULLET |  (u64)ENTITY_FLAG_TRIGGER | (u64)ENTITY_FLAG_FINISH_ON_ANIMATION_END | (u64)ENTITY_FLAG_FROM_PLAYER | ENTITY_FLAG_LIGHT;
    }
    return e;
}

Entity *addEnemyBulletEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP, bool isBossBullet = false) {
    DefaultEntityAnimations *anim= &entityAnimations->playerBullet;
    float scale = 0.2f;
    if(isBossBullet) {
        anim = &entityAnimations->bossBullet;
        scale = 1.0f;
    }
    Entity *e = makeNewEntity(roomManager, entities, anim, animationState, worldP);
    if(e) {
        e->drag = 0;
        e->collisionScale = e->T.scale.xy = make_float2(scale, scale);
        e->flags |= (u64)ENTITY_FLAG_BULLET |  (u64)ENTITY_FLAG_TRIGGER | (u64)ENTITY_FLAG_FINISH_ON_ANIMATION_END | (u64)ENTITY_FLAG_FROM_ENEMY | ENTITY_FLAG_LIGHT;
    }
    return e;
}

Entity *addExplosionEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->explosion, animationState, worldP, 0, 0.07f);
    if(e) {
        e->flags |= (u64)ENTITY_FLAG_FINISH_ON_ANIMATION_END;
        e->collisionScale = e->T.scale.xy = make_float2(3, 3);
    }
    return e;
}

Entity *addBreakableVaseEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->vase, animationState, worldP, ENTITY_FLAG_ADDED_TO_TILE, 0.07f);
    if(e) {
        e->flags |= (u64)ENTITY_FLAG_HURTABLE_ENEMY | (u64)ENTITY_FLAG_HURTABLE_PLAYER | (u64)ENTITY_FLAG_COLLIDABLE | ENTITY_FLAG_VASE | ENTITY_FLAG_SHADOW;
        e->collisionScale = e->T.scale.xy = make_float2(0.7f, 0.7f);
        e->health = 1;
        e->entityTypeId = '%';
    }
    return e;
}


Entity *addChestEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP, u64 chestContents) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->chest, animationState, worldP, ENTITY_FLAG_ADDED_TO_TILE, 0.07f);
    if(e) {
        e->flags |= (u64)ENTITY_FLAG_COLLIDABLE | (u64)ENTITY_FLAG_INTERACTBLE_CHEST | chestContents | ENTITY_FLAG_SHADOW;
        if(chestContents & ENTITY_FLAG_CHEST_CLOCK) {
            e->entityTypeId = '&';
        } else if(chestContents & ENTITY_FLAG_CHEST_KEY) {
            e->entityTypeId = '*';
        }
    }
    return e;
}

Entity *addKeyEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->key, animationState, worldP, 0, 0.07f);
    if(e) {
        e->flags |= ENTITY_FLAG_TRIGGER | ENTITY_FLAG_KEY;
        e->collisionScale = e->T.scale.xy = make_float2(0.5f, 0.5f);
    }
    return e;
}

Entity *addClockEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->clock, animationState, worldP, 0, 0.07f);
    if(e) {
        e->flags |= ENTITY_FLAG_TRIGGER | ENTITY_FLAG_CLOCK;
        e->collisionScale = e->T.scale.xy = make_float2(0.5f, 0.5f);
    }
    return e;
}

Entity *addLockedDoorEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    //NOTE: Offset the entity to the middle

    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->lockDoor, animationState, worldP, 0, 0.07f);
    if(e) {
        e->flags |= (u64)ENTITY_FLAG_COLLIDABLE | (u64)ENTITY_FLAG_INTERACTBLE_LOCK_DOOR;
        e->T.scale.y = 2;
        e->entityTypeId = '^';

        updateEntityPosition(roomManager, e, {.x = e->T.pos.x, .y = e->T.pos.y + 0.5f, .z = e->T.pos.z});
    }
    return e;
}

Entity *addWallEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->lockDoor, animationState, worldP, 0, 0.07f);
    if(e) {
        e->flags |= (u64)ENTITY_FLAG_COLLIDABLE;
        e->entityTypeId = '|';
    }
    return e;
}

Entity *addSpinnerEntity(RoomManager *roomManager, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, float3 worldP) {
    Entity *e = makeNewEntity(roomManager, entities, &entityAnimations->spinner, animationState, worldP, 0, 0.07f);
    if(e) {
        e->flags |= ENTITY_FLAG_COLLIDABLE | ENTITY_SPINNER_BRAIN | ENTITY_FLAG_SHADOW | ENTITY_IMMUNE_TO_EXPLOSION | ENTITY_FLAG_HURTABLE_ENEMY;
        e->startPosition = worldP;
        e->targetPosition = plus_float3(worldP, make_float3(3, 0, 0));
        e->shadowScale.x = 1.0f;
        e->shadowScale.y = 1.5f;
        e->shadowOffsetY = 0;
        e->entityTypeId = '+';
    }
    return e;
}