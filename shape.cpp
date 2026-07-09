enum ShapeType {
    SHAPE_CIRCLE,
    SHAPE_CUBE,
};

struct Body {
    ShapeType type;

    TransformX T;

    float3 linearVelocity;
    float4 angularVelocity;

    float9 I;
    float inverseMass;
    float elasticity;

    void init(float3 pos, float3 scale, ShapeType type, float inverseMass) {
        this->type = type;
        this->inverseMass = inverseMass;
        T = make_transformX(pos, scale);
        elasticity = 1.0f;
    }

    float9 getModelToWorldRotationT() {
        return transform_getRotation(T);
    }

    float9 geWorldToModelRotationT() {
        return transform_getInverseRotation(T);
    }

    //NOTE: If we need the actual mass (not inverse) but don't want to divide by zero
    float getSafeMass() {
        float result = 0.0f;
        if(inverseMass > 0.0f) {
            result = 1.0f / inverseMass;
        }
        return result;
    }

    void applyImpulse(float3 impulse) {
        if(inverseMass > 0.0f) {
            linearVelocity.x += impulse.x * inverseMass;
            linearVelocity.y += impulse.y * inverseMass;
            linearVelocity.z += impulse.z * inverseMass;
        }

    }

    void integrateVelocity(float dt) {
        if(inverseMass > 0.0f) {
            T.pos.x += linearVelocity.x*dt;
            T.pos.y += linearVelocity.y*dt;
            T.pos.z += linearVelocity.z*dt;
        }
    }
};

struct ContactPoint {
    float seperationDist; //NOTE: Positive when not inerpetrating
    float3 normal; //NOTE: In world space

    float3 worldPositionA;
    float3 worldPositionB;

    float3 localPositionA;
    float3 localPositionB;

    Body *bodyA;
    Body *bodyB;
};

struct PhysicsWorld {
    int bodyCount;
    Body bodies[1024];

    float accumDt;

    void resolveCollision(Body *a, Body *b, ContactPoint *contactPoint) {
        //------------------------ Velocity Correction ------------------------//
        //NOTE: Update the velocities

        float elasticity = a->elasticity*b->elasticity; //NOTE: Ratio of the outgoing and ingoing velocities
        float relVel = float3_dot((b->linearVelocity - a->linearVelocity), contactPoint->normal);
        float J = -(1 + elasticity)*relVel/(a->inverseMass + b->inverseMass);

        float3 vectorImpulse = J*contactPoint->normal;

        a->applyImpulse(vectorImpulse);
        b->applyImpulse(-vectorImpulse);

        //------------------------ Position Correction ------------------------//

        //NOTE: Projection method to resolve overlap
        float totalInverseMass = a->inverseMass + b->inverseMass;
        assert(totalInverseMass > 0.0f);

        //NOTE: Using the effective center of mass of the two bodies
        //      and keeping this constant across the position change,
        //      we convserve the conservation of momentum.
        float weightingA = a->inverseMass / totalInverseMass;
        float weightingB = b->inverseMass / totalInverseMass;

        assert(contactPoint->seperationDist <= 0.0);
        //NOTE: Make the seperation value positive
        float seperationValue = -1*contactPoint->seperationDist;

        float3 sepA = scale_float3(weightingA*seperationValue, contactPoint->normal);
        float3 sepB = scale_float3(-weightingB*seperationValue, contactPoint->normal);
        a->T.pos = plus_float3(sepA, a->T.pos);
        b->T.pos = plus_float3(sepB, b->T.pos);
    }

    bool intersectBodies(Body *a, Body *b, ContactPoint *contactPoint) {
        bool result = false;
        float3 sep = minus_float3(b->T.pos, a->T.pos);
        float seperation = float3_magnitude(sep);

        float r = a->T.scale.x + b->T.scale.y;

        contactPoint->seperationDist = seperation - r;

        if(seperation <= r) {
            contactPoint->bodyA = a;
            contactPoint->bodyB = b;

            contactPoint->normal = normalize_float3(sep);

            contactPoint->worldPositionA = plus_float3(a->T.pos, scale_float3(a->T.scale.x, contactPoint->normal));
            contactPoint->worldPositionB = plus_float3(b->T.pos, scale_float3(-b->T.scale.x, contactPoint->normal));

            contactPoint->localPositionA = scale_float3(a->T.scale.x,  float9_transform(a->geWorldToModelRotationT(), contactPoint->normal));
            contactPoint->localPositionB = scale_float3(-b->T.scale.x, float9_transform(b->geWorldToModelRotationT(), contactPoint->normal));


            result = true;
        }

        return result;
    }

    void addSphere(float3 pos, float diameter, float inverseMass) {
        assert(bodyCount < arrayCount(bodies));
        if(bodyCount < arrayCount(bodies)) {
            Body *s = bodies + bodyCount++;
            s->init(pos, make_float3(diameter, diameter, diameter), SHAPE_CIRCLE, inverseMass);
        }
    }

    void addCube(float3 pos, float3 scale, float inverseMass) {
        assert(bodyCount < arrayCount(bodies));
        if(bodyCount < arrayCount(bodies)) {
            Body *s = bodies + bodyCount++;
            s->init(pos, scale, SHAPE_CUBE, inverseMass);
        }
    }

    void init() {
        addSphere(make_float3(0, 0, 0), 5, 1);
        addCube(make_float3(0, -2, 0), make_float3(10, 1, 10), 0);
    }

    void update(float gameDt) {
        accumDt += gameDt;

        float dt = (1.0f / 60.0f);
        while(accumDt > dt) {
            //NOTE: Process collisions and apply impulses
            for(int i = 0; i < bodyCount; i++) {
                Body *s = bodies + i;

                float3 gravityImpulse = scale_float3(s->getSafeMass()*dt, make_float3(0, -10, 0));
                //NOTE: Apply gravity impulse
                s->applyImpulse(gravityImpulse);

                for(int j = i + 1; j < bodyCount; j++) {
                    Body *s1 = bodies + j;

                    if(s->inverseMass == 0.0f && s1->inverseMass == 0.0f) {
                        continue;
                    } else {
                        //NOTE: Test collision
                        ContactPoint point = {};
                        // if(intersectBodies(s, s1, &point)) {
                        //     resolveCollision(s, s1, &point);
                        // }
                    }
                }
            }

            //NOTE: Update positions
             for(int i = 0; i < bodyCount; i++) {
                Body *s = bodies + i;
                s->integrateVelocity(dt);
            }

            accumDt -= dt;
        }
    }
};


