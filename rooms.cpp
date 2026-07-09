// Assuming ROOM_SIZE is 9x9 = 81
#define EXPECTED_ROOM_SIZE 81

enum RoomLightType {
    ROOM_LIGHT_NONE,
    ROOM_LIGHT_DARK,
    ROOM_LIGHT_BRIGHT,
};

enum RoomTerrainType {
    ROOM_LIGHT_GRASS,
    ROOM_LIGHT_CAVE,
};

struct RoomAttributes {
    RoomType roomType;
    RoomLightType lightType;
    RoomTerrainType terrainType;
};

//NOTE: What gets stored as a room loaded from a file at startup. This contains the rooms attributes and the actual room data string
struct RoomLevelData {
    int3 worldPos; //NOTE: Only important for the overworld ones
    RoomAttributes attributes;
    char *roomStr; //NOTE: Null Terminated string stored on the long term arena
};

struct RoomLevelCategory {
    int count;
    RoomLevelData levels[64];
};

struct RoomLevels {
    RoomLevelCategory safetyLevels;
    RoomLevelCategory coverLevels;
    RoomLevelCategory skirmishLevels;
    RoomLevelCategory hazardLevels;
    RoomLevelCategory ambushLevels;
    RoomLevelCategory eliteLevels;
    RoomLevelCategory easyBossLevels;
    RoomLevelCategory hardBossLevels;
};


RoomLevelData getEmptyRoom() {
    RoomLevelData data = {};
    data.roomStr = "---------------------------------------------------------------------------------";
    return data;
}

//NOTE: Helper funciton since the simplex lib I'm using for 3d noise maps between -1 -> 1, and we want 0 -> 1
float mapSimplexNoiseTo01(float value) {
    value += 1;
    value *= 0.5f;

    assert(value >= 0 && value <= 1);

    return value;
}

// The Transition Matrix
// Rows: Where we are | Columns: Where we could go
static const float MARKOV_TRANSITION_MATRIX[ROOM_COUNT][ROOM_COUNT] = {
    // TO:      SAFE    COVER   SKIRM   HAZARD  AMBUSH  ELITE
    /*SAFE*/  {0.05f,  0.15f,  0.40f,  0.20f,  0.15f,  0.05f}, // Safe almost always leads to combat
    /*COVR*/  {0.10f,  0.10f,  0.30f,  0.20f,  0.20f,  0.10f}, // Cover is a transition to aggression
    /*SKRM*/  {0.10f,  0.15f,  0.30f,  0.20f,  0.15f,  0.10f}, // Skirmishes stay in the combat loop
    /*HAZD*/  {0.05f,  0.10f,  0.20f,  0.25f,  0.30f,  0.10f}, // Hazards often lead to Ambushes
    /*AMSH*/  {0.10f,  0.05f,  0.15f,  0.20f,  0.30f,  0.20f}, // Ambushes loop or escalate to Elite
    /*ELIT*/  {0.20f,  0.05f,  0.15f,  0.15f,  0.25f,  0.20f}  // Elite rooms are now much "stickier"
};

RoomType get_next_room_type(RoomType current) {
    // 1. Get a random float between 0.0 and 1.0
    // float r = random_between_float(0, 1.0f);
    // float cumulative_probability = 0.0f;

    // // 2. Iterate through the possible "Next" types (the columns)
    // for (int next = 0; next < ROOM_COUNT; next++) {
    //     cumulative_probability += MARKOV_TRANSITION_MATRIX[current][next];

    //     // 3. If our random number falls within this "slice," return this type
    //     if (r <= cumulative_probability) {
    //         return (RoomType)next;
    //     }
    // }

    // Fallback: In case of rounding errors, return Safety
    return ROOM_TYPE_SAFETY;
}


bool terrainIsGrass(float2 entP) {
    float perlin = mapSimplexNoiseTo01(SimplexNoise_fractal_2d(8, entP.x, entP.y, 0.1f));
    return (perlin > 0.5f);
}

struct BackgroundElement {
    Texture *t;
    float2 pos;
    float scale;
    float parralax;
    int layerId;
};

enum SidesToCheck {
    COLLISION_SIDE_BOTTOM = 1 << 0,
    COLLISION_SIDE_TOP = 1 << 1,
    COLLISION_SIDE_LEFT = 1 << 2,
    COLLISION_SIDE_RIGHT = 1 << 3,
};

#define ROOM_WIDTH 9
#define ROOM_HEIGHT 9

struct Room {
    int2 worldP;
    u32 collisionFlags;
    bool active;

    int backgroundElementCount;
    BackgroundElement elements[8];

    int backgroundElementForegroundCount;
    BackgroundElement elementForeground[8];

    Tile tiles[ROOM_HEIGHT*ROOM_WIDTH];
    RoomAttributes attributes;

    static float2 getBackgroundElementPos(Room *room, BackgroundElement *elm, bool bottom = false) {
        float x = random_between_float(room->worldP.x, room->worldP.x + ROOM_WIDTH);
        float offset = 1;
        float y = (room->worldP.y) + (ROOM_HEIGHT - 0.5) + 0.5f*elm->scale - 0.2f;
        if(bottom) {
            y = (room->worldP.y - 0.5f) + 0.5f*elm->scale;
        }
        return make_float2(x, y);
    }

    static void init(RoomManager *manager, Room *room, Entities *entities, EntityAnimations *entityAnimations, AnimationState *animationState, char *roomData, float2 worldP, int roomCount, RoomAttributes attributes, ImageFiles *imageFiles) {
        room->backgroundElementCount = 0;
        room->backgroundElementForegroundCount = 0;
        room->attributes = attributes;

        room->worldP.x = round(worldP.x);
        room->worldP.y = round(worldP.y);
        room->collisionFlags = COLLISION_SIDE_TOP | COLLISION_SIDE_BOTTOM;
        room->active = true;

        if(roomCount == 1) {
            //NOTE: First room so put a left side in
            room->collisionFlags |= COLLISION_SIDE_LEFT;
        };

        //NOTE: Make some background elements;
        {
            BackgroundElement *elm =  &room->elements[room->backgroundElementCount++];
            elm->t = imageFiles->bgTrees2;
            elm->scale = random_between_float(4, 7);
            elm->parralax = 0.6;
            elm->layerId = 0;
            elm->pos = Room::getBackgroundElementPos(room, elm);
        }

        //NOTE: Make some background elements;
        {
            BackgroundElement *elm =  &room->elements[room->backgroundElementCount++];
            elm->t = imageFiles->bgTrees2;
            elm->scale = random_between_float(4, 7);
            elm->parralax = 0.5;
            elm->layerId = 1;
            elm->pos = Room::getBackgroundElementPos(room, elm);
        }

         {
            BackgroundElement *elm =  &room->elements[room->backgroundElementCount++];
            elm->t = imageFiles->bgTrees3;
            elm->scale = random_between_float(4, 7);
            elm->parralax = 0.4;
            elm->layerId = 2;
            elm->pos = Room::getBackgroundElementPos(room, elm);
        }

        {
            BackgroundElement *elm =  &room->elements[room->backgroundElementCount++];
            elm->t = imageFiles->bgTrees5;
            elm->scale = random_between_float(4, 7);
            elm->parralax = 0.3;
            elm->layerId = 3;
            elm->pos = Room::getBackgroundElementPos(room, elm);
        }

        // BackgroundElement *elm =  &room->elementForeground[room->backgroundElementForegroundCount++];
        // elm->t = imageFiles->bgTrees4;
        // elm->scale = random_between_float(2, 4);
        // elm->pos = Room::getBackgroundElementPos(room, elm, true);

        // assert(room->backgroundElementForegroundCount < arrayCount(room->elementForeground));

        for(int y = 0; y < ROOM_HEIGHT; ++y) {
            for(int x = 0; x < ROOM_WIDTH; ++x) {
                float3 positionAt = make_float3(x, y, 0);
                assert(positionAt.x < ROOM_WIDTH);
                assert(positionAt.y < ROOM_HEIGHT);

                float3 entP = plus_float3(positionAt, make_float3(worldP.x, worldP.y, 0));

                u8 bits = 15;

                Tile *tile = &room->tiles[(int)positionAt.y*ROOM_WIDTH + (int)positionAt.x];
                //NOTE: Reuse the entity id array
                if(tile->collisionEntityIds.isInited()) {
                    tile->collisionEntityIds.clear();
                } else {
                    tile->collisionEntityIds = List<u32>::init(&globalPerEntityLoadArena);
                }
                if(tile->allEntityIds.isInited()) {
                    tile->allEntityIds.clear();
                } else {
                    tile->allEntityIds = List<u32>::init(&globalPerEntityLoadArena);
                }
                List<u32> collisionEntityIds = tile->collisionEntityIds;
                List<u32> allEntityIds = tile->allEntityIds;
                easyPlatform_clearMemory(tile, sizeof(Tile));
                tile->collisionEntityIds = collisionEntityIds;
                tile->allEntityIds = allEntityIds;

                assert(tile->collisionEntityIds.count == 0);
                assert(tile->allEntityIds.count == 0);
                tile->bottomTile = global_tileLookup[bits];
                tile->bottomTile.x += 10;

                if(terrainIsGrass(entP.xy)) {
                    u8 grassBits = 0;
                    if (terrainIsGrass(make_float2(entP.x, entP.y + 1))) (grassBits |= 1 << 0);
                    if (terrainIsGrass(make_float2(entP.x, entP.y - 1))) (grassBits |= 1 << 1);
                    if (terrainIsGrass(make_float2(entP.x + 1, entP.y))) (grassBits |= 1 << 2);
                    if (terrainIsGrass(make_float2(entP.x - 1, entP.y))) (grassBits |= 1 << 3);
                    tile->topTile = global_tileLookup[grassBits & bits];
                    tile->useTopTile = true;
                }
            }
        }

        char *at = roomData;
        int index = 0;
        while(*at) {
            float3 positionAt = make_float3(index % ROOM_WIDTH, index / ROOM_WIDTH, 0);
            assert(positionAt.x < ROOM_WIDTH);
            assert(positionAt.y < ROOM_HEIGHT);

            float3 entP = plus_float3(positionAt, make_float3(worldP.x, worldP.y, 0));

            if(*at == '#') {
                addGruntEntity(manager, entities, entityAnimations, animationState, entP);
            } else if(*at == '@') {
                addBarrellEntity(manager, entities, entityAnimations, animationState, entP);
            } else if(*at == '&') {
                addChestEntity(manager, entities, entityAnimations, animationState, entP, ENTITY_FLAG_CHEST_CLOCK);
            } else if(*at == '*') {
                addChestEntity(manager, entities, entityAnimations, animationState, entP, ENTITY_FLAG_CHEST_KEY);
            } else if(*at == '%') {
                addBreakableVaseEntity(manager, entities, entityAnimations, animationState, entP);
            } else if(*at == '!') {
                addExplosiveBarrellEntity(manager, entities, entityAnimations, animationState, entP);
            } else if(*at == '^') {
                addLockedDoorEntity(manager, entities, entityAnimations, animationState, entP);
            } else if(*at == '$') {
                addAmmoEntity(manager, entities, entityAnimations, animationState, entP);
            } else if(*at == '|') {
                addWallEntity(manager, entities, entityAnimations, animationState, entP);
            } else if(*at == '+') {
                addSpinnerEntity(manager, entities, entityAnimations, animationState, entP);
            }

            index++;
            at++;
        }
        assert(index == EXPECTED_ROOM_SIZE);
    }
};

struct RoomManager {
    RoomType currentRoomType;

    RoomLevels *roomLevels;

    //NOTE: Max n rooms alive at a time
    //NOTE: Ring buffer array
    int roomCount;
    int roomIndex;
    Room rooms[3];
    int totalRoomsCreated;

    List<BackgroundElement> layer0;
    List<BackgroundElement> layer1;
    List<BackgroundElement> layer2;
    List<BackgroundElement> layer3;
};

int2 getRoomWorldPos(float2 worldP) {
    int2 roomWorldP = {};

    roomWorldP.x = floor(round(worldP.x) / ROOM_WIDTH);
    roomWorldP.y = floor(round(worldP.y) / ROOM_HEIGHT);

    return roomWorldP;
}

int2 getTileLocalPosToRoomFromWorldPos(float2 worldP) {
    int2 roomWorldP = {};
    roomWorldP.x = floor(round(worldP.x) / ROOM_WIDTH) * ROOM_WIDTH;
    roomWorldP.y = floor(round(worldP.y) / ROOM_HEIGHT) * ROOM_HEIGHT;

    int2 localP = {.x = (int)(round(worldP.x) - roomWorldP.x), .y = (int)(round(worldP.y) - roomWorldP.y)};
    assert(localP.x >= 0 && localP.x < ROOM_WIDTH && localP.x >= 0 && localP.y < ROOM_HEIGHT);

    return localP;
}

void initRoomManager(RoomManager *manager, RoomLevels *roomLevels) {

    manager->layer0 = List<BackgroundElement>::init(&globalPerEntityLoadArena);
    manager->layer1 = List<BackgroundElement>::init(&globalPerEntityLoadArena);
    manager->layer2 = List<BackgroundElement>::init(&globalPerEntityLoadArena);
    manager->layer3 = List<BackgroundElement>::init(&globalPerEntityLoadArena);

    manager->roomLevels = roomLevels;
}


void refreshRoomManagerForFrame(RoomManager *manager) {
    manager->layer0.clear();
    manager->layer1.clear();
    manager->layer2.clear();
    manager->layer3.clear();
}

    void readjustRoomBoundaries(RoomManager *roomManager) {
    float minRoomX = FLT_MAX;
    float maxRoomX = -FLT_MAX;
    Room *maxRoom = 0;
    Room *minRoom = 0;
    for(int i = 0; i < roomManager->roomCount; i++) {
        Room *r = roomManager->rooms + i;

        if(r->worldP.x < minRoomX) {
            minRoomX = r->worldP.x;
            minRoom = r;
        }
        if(r->worldP.x > maxRoomX) {
            maxRoomX = r->worldP.x;
            maxRoom = r;
        }

        r->collisionFlags &= ~(COLLISION_SIDE_LEFT | COLLISION_SIDE_RIGHT);
        assert(!(r->collisionFlags & COLLISION_SIDE_RIGHT));
        assert(!(r->collisionFlags & COLLISION_SIDE_LEFT));
    }
    assert(maxRoom);
    assert(minRoom);

    //NOTE: We need to put the end walls up to stop things exiting th efield
    maxRoom->collisionFlags |= COLLISION_SIDE_RIGHT;
    minRoom->collisionFlags |= COLLISION_SIDE_LEFT;
}

RoomLevelData getHardBossRoom(RoomManager *manager) {
    RoomLevelData result = getEmptyRoom();
    RoomLevels *rooms = manager->roomLevels;
    if(rooms->hardBossLevels.count > 0) {
        result = rooms->hardBossLevels.levels[random_between_int(0, (rooms->hardBossLevels.count))];
    } else {
        assert(false);
    }
    return result;
}

RoomLevelData getEasyBossRoom(RoomManager *manager) {
    RoomLevelData result = getEmptyRoom();
    RoomLevels *rooms = manager->roomLevels;
    if(rooms->easyBossLevels.count > 0) {
        result = rooms->easyBossLevels.levels[random_between_int(0, (rooms->easyBossLevels.count))];
    } else {
        // assert(false);
    }
    return result;
}

RoomLevelData getNextRandomRoom(RoomManager *manager) {
    RoomType next_type = get_next_room_type(manager->currentRoomType);
    RoomLevelData result = getEmptyRoom();

    RoomLevels *rooms = manager->roomLevels;

    switch(next_type) {
        case ROOM_TYPE_SAFETY:
            if(rooms->safetyLevels.count > 0) {
                result = rooms->safetyLevels.levels[random_between_int(0, (rooms->safetyLevels.count))];
            }
            break;

        case ROOM_TYPE_COVER:
            if(rooms->coverLevels.count > 0) {
                result = rooms->coverLevels.levels[random_between_int(0, (rooms->coverLevels.count))];
            }
            break;

        case ROOM_TYPE_SKIRMISH:
            if(rooms->skirmishLevels.count > 0) {
                result = rooms->skirmishLevels.levels[random_between_int(0, (rooms->skirmishLevels.count))];
            }
            break;

        case ROOM_TYPE_HAZARD:
            if(rooms->hazardLevels.count > 0) {
                result = rooms->hazardLevels.levels[random_between_int(0, (rooms->hazardLevels.count))];
            }
            break;

        case ROOM_TYPE_AMBUSH:
            if(rooms->ambushLevels.count > 0) {
                result = rooms->ambushLevels.levels[random_between_int(0, (rooms->ambushLevels.count))];
            }
            break;

        case ROOM_TYPE_ELITE:
            if(rooms->eliteLevels.count > 0) {
                result = rooms->eliteLevels.levels[random_between_int(0, (rooms->eliteLevels.count))];
            }

            break;
        default:
            break;
    }
    manager->currentRoomType = manager->currentRoomType;
    return result;
}

Tile *getTileFromWorldPos(RoomManager *roomManager, float2 worldP) {
    Tile *result = 0;

    int2 roomWorldP = {};
    roomWorldP.x = floor(round(worldP.x) / ROOM_WIDTH) * ROOM_WIDTH;
    roomWorldP.y = floor(round(worldP.y) / ROOM_HEIGHT) * ROOM_HEIGHT;

    int2 localP = {.x = (int)(round(worldP.x) - roomWorldP.x), .y = (int)(round(worldP.y) - roomWorldP.y)};
    assert(localP.x >= 0 && localP.x < ROOM_WIDTH && localP.x >= 0 && localP.y < ROOM_HEIGHT);

    for(int i = 0; i < roomManager->roomCount && !result; i++) {
        Room *room = &roomManager->rooms[i];
        if(room->worldP.x == roomWorldP.x && room->worldP.y == roomWorldP.y) {
            //NOTE: the correct room so get the tile
            result = &room->tiles[(localP.y * ROOM_WIDTH) +  localP.x];
        }
    }
    return result;
}

bool isTileEmptyForCollisions(RoomManager *roomManager, float2 worldP) {
    bool result = false;

    Tile *t = getTileFromWorldPos(roomManager, worldP);
    if(t && t->collisionEntityIds.count == 0) {
        result = true;
    }
    return result;
}

bool isTileEmpty(RoomManager *roomManager, float2 worldP) {
    bool result = false;

    Tile *t = getTileFromWorldPos(roomManager, worldP);
    if(t && t->allEntityIds.count == 0) {
        result = true;
    }
    return result;
}

static void renderBackgroundElement(Renderer *renderer, float2 planeSize, float2 cameraP, bool isBottom, BackgroundElement *elm) {
    float zAt = 1;
    float alpha = 1;
    if(isBottom) {
        zAt = -1;
    }

    float3 p = make_float3(elm->pos.x, elm->pos.y, zAt);
    float3 s = make_float3(elm->scale, elm->scale, 0);

    p.x = lerp(p.x, cameraP.x,  { .value = elm->parralax });
    // if(player) {
    //     float2 minkScale = plus_float2(s.xy, player->T.scale.xy);
    //     Rect2f bounds = make_rect2f_center_dim(p.xy, minkScale);
    //     if(isBottom && in_rect2f_bounds(bounds, player->T.pos.xy)) {
    //         alpha = 0.4f;
    //     }
    // }

    pushRenderTexture(&renderer->renderCommands, make_transformX(p, s, make_float4(0, 0, 0, 1)), elm->t, make_float4(1, 1, 1, alpha));
}

static void room_renderRoomBackgroundElements(Renderer *renderer, float2 planeSize, float2 cameraP, bool isBottom, List<BackgroundElement> elms) {
    for(int i = 0; i < elms.count; i++) {
        BackgroundElement *elm = &elms[i];
        renderBackgroundElement(renderer, planeSize, cameraP, isBottom, elm);
    }
}

static void room_pushRoomBackgroundElements(RoomManager *manager, Room *room) {
    for(int i = 0; i < room->backgroundElementCount; i++) {
        BackgroundElement *elm = &room->elements[i];
        if(elm->layerId == 0) {
            manager->layer0.push(*elm);
        }
        if(elm->layerId == 1) {
            manager->layer1.push(*elm);
        }
        if(elm->layerId == 2) {
            manager->layer2.push(*elm);
        }
        if(elm->layerId == 3) {
            manager->layer3.push(*elm);
        }
    }
}

static void room_renderRoomBackgroundElements(Renderer *renderer, float2 planeSize, float2 cameraP, bool isBottom, BackgroundElement *elms, int elmCount) {
    for(int i = 0; i < elmCount; i++) {
        BackgroundElement *elm = &elms[i];
        renderBackgroundElement(renderer, planeSize, cameraP, isBottom, elm);
    }
}

// static Room *getLeastRecentlyAddedRoom(RoomManager *roomManager) {
//     int index = roomManager->roomIndex - 1;

//     if(index < 0) {
//         //Wrap the index if the most recent one was the last one in the array
//         index = roomManager->roomCount - 1;
//     }

//     assert(index >= 0 && index < roomManager->roomCount);
//     return &roomManager->rooms[index];
// }


static Room *getMostRecentlyAddedRoom(RoomManager *roomManager) {
    int index = roomManager->roomIndex - 1;

    if(index < 0) {
        //Wrap the index if the most recent one was the last one in the array
        index = roomManager->roomCount - 1;
    }

    assert(index >= 0 && index < roomManager->roomCount);
    return &roomManager->rooms[index];
}

static void room_renderRoom(Renderer *renderer, Room *room, TileSet *tileSet, List<float4> *linesForFrame, float2 planeSize, float2 cameraP) {
    float worldTileZ = 1;
    for(int y = 0; y < ROOM_HEIGHT; ++y) {
        for(int x = 0; x < ROOM_WIDTH; ++x) {
            Tile coords = room->tiles[(int)y*ROOM_WIDTH + (int)x];

            {
                Texture *t = getTileTexture(tileSet, coords.bottomTile);
                pushRenderTexture(&renderer->renderCommands, make_transformX(make_float3(x + room->worldP.x, y + room->worldP.y, worldTileZ), make_float3(1, 1, 0), make_float4(0, 0, 0, 1)), t, make_float4(1, 1, 1, 1));
            }
            if(coords.useTopTile) {
                Texture *t = getTileTexture(tileSet, coords.topTile);
                pushRenderTexture(&renderer->renderCommands, make_transformX(make_float3(x + room->worldP.x, y + room->worldP.y, worldTileZ), make_float3(1, 1, 0), make_float4(0, 0, 0, 1)), t, make_float4(1, 1, 1, 1));
            }
        }
    }

}

Rect2f getRoomWorldBounds(Room *room) {
    float2 roomScale = make_float2(ROOM_WIDTH, ROOM_HEIGHT);
    float2 halfScale = scale_float2(0.5f, roomScale);

    float2 roomOrigin = int2_to_float2(room->worldP);
    roomOrigin.x -=0.5f;
    roomOrigin.y -=0.5f;
    float2 roomCenterPos = plus_float2(roomOrigin, halfScale);

    return make_rect2f_center_dim(roomCenterPos, roomScale);
}

