struct HitPacket {
    Entity *e;
    float tAt;
    float2 normal;
    bool hit;
};

struct HitTest {
    float side;
    float ray;
    float otherAxisRay;
    float2 testBounds;
    float2 normal;
};

void castRayAgainstEntity(HitPacket *result, Entity *e, Entity *testE, float2 testEntPos, float2 testEntScale, float2 ray, float flipNormals = 1.0f, u32 sidesToCheck = 15, float2 extraCheckDim = make_float2(0, 0)) { //NOTE: 15 is 0b1111
    float epsilon = 0.01f;
    float2 testP = minus_float2(testEntPos, e->T.pos.xy);
    float2 minkowskiDim = scale_float2(0.5f, plus_float2(testEntScale, scale_float2(flipNormals, e->collisionScale)));

    int sideCount = 0;
    HitTest sides[4] = {};

    if(sidesToCheck & COLLISION_SIDE_BOTTOM) {
        sides[sideCount++] = {.side = testP.y - minkowskiDim.y, .ray = ray.y, .otherAxisRay = ray.x, .testBounds = make_float2(testP.x - minkowskiDim.x - extraCheckDim.x, testP.x + minkowskiDim.x + extraCheckDim.x), .normal = make_float2(0, -1*flipNormals)};
    }
    if(sidesToCheck & COLLISION_SIDE_TOP) {
        sides[sideCount++] = {.side = testP.y + minkowskiDim.y, .ray = ray.y, .otherAxisRay = ray.x, .testBounds = make_float2(testP.x - minkowskiDim.x - extraCheckDim.x, testP.x + minkowskiDim.x + extraCheckDim.x), .normal = make_float2(0, 1*flipNormals)};
    }
    if(sidesToCheck & COLLISION_SIDE_LEFT) {
        sides[sideCount++] = {.side = testP.x - minkowskiDim.x, .ray = ray.x, .otherAxisRay = ray.y, .testBounds = make_float2(testP.y - minkowskiDim.y - extraCheckDim.y, testP.y + minkowskiDim.y + extraCheckDim.x), .normal = make_float2(-1*flipNormals, 0)};
    }
    if(sidesToCheck & COLLISION_SIDE_RIGHT) {
        sides[sideCount++] = {.side = testP.x + minkowskiDim.x, .ray = ray.x, .otherAxisRay = ray.y, .testBounds = make_float2(testP.y - minkowskiDim.y - extraCheckDim.y, testP.y + minkowskiDim.y + extraCheckDim.x), .normal = make_float2(1*flipNormals, 0)};
    }

    for(int sIndex = 0; sIndex < sideCount; sIndex++) {
        HitTest test = sides[sIndex];

        //NOTE: Check dot product of the normal with our movement vector. If pointing same direction,don;t check
        if(float2_dot(test.normal, ray) < 0) {
            if(test.ray > 0.0001f || test.ray < -0.0001f)
            {
                float t = test.side / test.ray;
                if(t < result->tAt && t > 0 && t <= 1) {
                    float otherT = test.otherAxisRay*t;
                    if(otherT >= test.testBounds.x && otherT <= test.testBounds.y) {
                        result->tAt = t - epsilon;
                        if(result->tAt < 0) {
                            result->tAt = 0;
                        }
                        result->normal = test.normal;
                        result->e = testE;
                        result->hit = true;
                    }
                }
            }
        }
    }
}


HitPacket castRayAgainstRoomBounds(RoomManager *roomManager, Entity *e, float2 ray) {

    HitPacket result = {.tAt = FLT_MAX};

    float2 roomScale = make_float2(ROOM_WIDTH, ROOM_HEIGHT);
    float2 halfScale = scale_float2(0.5f, roomScale);

    for(int i = 0; i < roomManager->roomCount; i++) {
        Room *room = &roomManager->rooms[i];

        float2 roomOrigin = int2_to_float2(room->worldP);
        roomOrigin.x -=0.5f;
        roomOrigin.y -=0.5f;
        float2 roomCenterPos = plus_float2(roomOrigin, halfScale);

        castRayAgainstEntity(&result, e, 0, roomCenterPos, roomScale, ray, -1, room->collisionFlags, make_float2(1, 1));
    }
    return result;
}

HitPacket castRayAgainstEntities(Entities *entities, Entity *e, float2 ray, u64 flags) {

    HitPacket result = {.tAt = FLT_MAX};

    for(int i = 0; i < entities->entityCount; i++) {
        Entity *testE = &entities->entities[i];

        if(testE != e && ((testE->flags & flags))) {
            castRayAgainstEntity(&result, e, testE, testE->T.pos.xy, testE->collisionScale, ray);
        }
    }

    return result;
}