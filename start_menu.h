struct StartMenuElement {
    TransformX T;
    Texture *t;
    float layer;
    int layerIndex;
};

struct StartMenuState {
    int count;
    int index;
    StartMenuElement elms[128];

    float cameraPX;

    float xAt;

    void init(ImageFiles *imageFiles) {
        //NOTE: Start off screen a bit
        xAt -= PARRALAX_BOUNDS;
        for(int i = 0; i < 3; i++) {
            pushNextElements(imageFiles);
        }
    }

    void pushNextElements(ImageFiles *imageFiles) {
        float scale = 8;
        float halfBounds = 0.5f*PARRALAX_BOUNDS;
        int indexLimit = 6;
        for(int i = 0; i < indexLimit; i++) {
            StartMenuElement *elm = elms + index;

            if(i == 0) {
                elm->t = imageFiles->bgTrees2;
                elm->T.scale.x = elm->T.scale.y = scale*random_between_float(4, 7);
                elm->layer = 0.6;
                elm->layerIndex = 0;
                elm->T.pos = make_float3(xAt + random_between_float(-halfBounds, 0), 0, 0);
            } else if(i == 1) {
                elm->layerIndex = 1;
                elm->t = imageFiles->bgTrees3;
                elm->T.scale.x = elm->T.scale.y = scale*random_between_float(4, 7);
                elm->layer = 0.4;
                elm->T.pos = make_float3(xAt + random_between_float(-halfBounds, halfBounds), 0, 0);
            } else if(i == 2) {
                elm->layerIndex = 2;
                elm->t = imageFiles->bgTrees5;
                elm->T.scale.x = elm->T.scale.y = scale*random_between_float(4, 7);
                elm->layer = 0.3;
                elm->T.pos = make_float3(xAt + random_between_float(-halfBounds, halfBounds), 0, 0);
            } else if(i == 3) {
                elm->layerIndex = 3;
                elm->t = imageFiles->bgTrees4;
                elm->T.scale.x = elm->T.scale.y = scale*random_between_float(2, 4);
                elm->layer = 0;
                elm->T.pos = make_float3(xAt + random_between_float(-halfBounds, 0), 0, 0);
            } else if(i == 4) {
                elm->layerIndex = 3;
                elm->t = imageFiles->bgTrees4;
                elm->T.scale.x = elm->T.scale.y = scale*random_between_float(2, 4);
                elm->layer = 0;
                elm->T.pos = make_float3(xAt + random_between_float(0, halfBounds), 0, 0);
            } else if(i == 5) {
                elm->layerIndex = 0;
                elm->t = imageFiles->bgTrees2;
                elm->T.scale.x = elm->T.scale.y = scale*random_between_float(2, 4);
                elm->layer = 0.5;
                elm->T.pos = make_float3(xAt + random_between_float(0, halfBounds), 0, 0);
            }

            index++;
            if(index >= arrayCount(elms)) {
                index = 0;
            }
            count = MathMin(arrayCount(elms), count + 1);
        }
        xAt += PARRALAX_BOUNDS;
    }

    void updateRenderElements(ImageFiles *imageFiles, Renderer *renderer, float2 plane, Shader *atmosphereShader, float dt) {
        RendererCommands layers[4] = {};

        pushRenderTexture(&renderer->renderCommands, make_transformX(make_float3(0, 0.2f*plane.y, 1), make_float3(plane.x, 0.5f*plane.y, 0), make_float4(0, 0, 0, 1)), imageFiles->bgTrees1, MY_COLOR_WHITE);

        for(int i = 0; i < arrayCount(layers); i++) {
            layers[i].init(&globalPerFrameArena);
        }

        while(cameraPX > (xAt - (3*PARRALAX_BOUNDS))) {
            pushNextElements(imageFiles);
        }

        float speed = 3;
        cameraPX += speed*dt;

        for(int i = 0; i < count; ++i) {
            StartMenuElement *e = elms + i;

            TransformX T = e->T;
            T.pos.z = 1;

            T.pos.x = lerp(T.pos.x, cameraPX, make_lerpTValue(e->layer));
            T.pos.x -= cameraPX;
            T.pos.y = -0.6f*plane.y + 0.5f*T.scale.y;

            assert(e->layerIndex < arrayCount(layers));
            pushRenderTexture(&layers[e->layerIndex], T, e->t, MY_COLOR_WHITE);
        }

        render_mergeRendererCommands(&layers[0], &layers[1]);
        render_mergeRendererCommands(&layers[0], &layers[2]);
        render_mergeRendererCommands(&layers[0], &layers[3]);
        render_mergeRendererCommands(&renderer->renderCommands, &layers[0]);

        pushRenderShader(renderer, atmosphereShader);
        pushRenderTexture(&renderer->renderCommands, make_transformX(make_float3(0, 0, 1), make_float3(plane.x, plane.y, 0), make_float4(0, 0, 0, 0)), global_white_image, MY_COLOR_WHITE);
    }
};