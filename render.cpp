void render_mergeRendererCommands(RendererCommands *a, RendererCommands *b) {
    if(a && b) {
        for(int i = 0; i < b->renderCommands.count; ++i) {
            a->renderCommands.push(b->renderCommands[i]);
        }
    } else {
        assert(false);
    }
}

void pushRender3dModel(ModelBuffer model, RendererCommands *renderCommands, TransformX T, Texture *texture, float4 color = make_float4(1, 1, 1, 1)) {
    RenderItem item = {};
    item.instance.T = getModelToViewSpace_euler(T);
    item.type = RENDER_3D_MODEL;
    item.model = model;
    assert(texture && texture->handle.handle);
    item.texture = texture;
    item.instance.uv = texture->uv;
    item.instance.color = color;
    renderCommands->renderCommands.push(item);
}

void pushRenderTexture(RendererCommands *renderCommands, TransformX T, Texture *texture, float4 color = make_float4(1, 1, 1, 1)) {
    RenderItem item = {};
    assert(texture && texture->handle.handle);
    item.texture = texture;
    item.instance.T = getModelToViewSpace_euler(T);
    item.type = RENDER_TEXTURE;
    item.instance.color = color;
    item.instance.uv = texture->uv;
    renderCommands->renderCommands.push(item);
}

void pushRenderRect(RendererCommands *renderCommands, float3 p, float2 s, float4 color = make_float4(1, 1, 1, 1)) {
    pushRenderTexture(renderCommands, make_transformX_float2(p.xy, s), global_white_image, color);
}

void pushRenderLine(Renderer *renderer, float2 P1, float2 P2, float4 color = make_float4(1, 1, 1, 1)) {
    RenderItem item = {};
    float2 offsetPosition = scale_float2(0.5f, plus_float2(P1, P2));
    float length = float2_magnitude(minus_float2(P2, P1));
    float3 scale = make_float3(length, 1.0f, 1.0f);

    TransformX T = {};
    T.pos.xy = offsetPosition;
    T.scale = scale;

    float2 diff = minus_float2(P2, offsetPosition);
    T.rotation.z = ATan2_0to360(diff.y, diff.x);

    item.instance.T = getModelToViewSpace_euler(T);
    item.type = RENDER_LINE;
    item.instance.color = color;
    item.instance.uv = {};
    renderer->renderCommands.renderCommands.push(item);
}

void pushRenderGlyph(Renderer *renderer, float3 pos, float3 scale, float4 uvCoords, float4 color, Texture *fontTexture) {
    RenderItem item = {};
    assert(fontTexture && fontTexture->handle.handle);
    item.texture = fontTexture;
    item.instance.T = getModelToViewSpace_euler(make_transformX(pos, scale, make_float4(0, 0, 0, 1)));
    item.type = RENDER_TEXTURE;
    item.instance.color = color;
    item.instance.uv = uvCoords;
    renderer->renderCommands.renderCommands.push(item);
}

void pushRenderView(Renderer *renderer, float16 T) {
    RenderItem item = {};
    item.type = RENDER_VIEW_MATRIX;
    item.instance.T = T;
    renderer->renderCommands.renderCommands.push(item);
}

void pushRenderShader(Renderer *renderer, Shader *shader) {
    RenderItem item = {};
    item.type = RENDER_SHADER;
    item.shader = shader;
    renderer->renderCommands.renderCommands.push(item);
}

void pushRenderFrameBuffer(Renderer *renderer, u32 frameBufferHandle) {
        RenderItem item = {};
        item.type = RENDER_BIND_FRAME_BUFFER;
        item.bufferId = frameBufferHandle;
        renderer->renderCommands.renderCommands.push(item);
}

void pushRenderClearFrameBuffer(Renderer *renderer, float4 clearColor) {
        RenderItem item = {};
        item.type = RENDER_CLEAR_FRAME_BUFFER;
        item.clearColor = clearColor;
        renderer->renderCommands.renderCommands.push(item);
}


void pushRenderBlendState(Renderer *renderer, bool on) {
        RenderItem item = {};
        item.type = (on) ? RENDER_BLEND_ON : RENDER_BLEND_OFF;
        renderer->renderCommands.renderCommands.push(item);
}

void pushRenderGBuffer(Renderer *renderer, GBufferUniformData *gBufferData, float alpha) {
        RenderItem item = {};
        item.type = RENDER_G_BUFFER;
        item.gBufferData = *gBufferData;
        //NOTE: Scale by two since quad is specificed as total scale 1 but NDC coordinates are total scale 2
        item.instance.T = float16_set_pos(float16_scale(float16_identity(), make_float3(2, 2, 1)), make_float3(0, 0, 1));
        item.instance.color = make_float4(alpha, alpha, alpha, alpha);
        renderer->renderCommands.renderCommands.push(item);
}

void pushRenderLight(Renderer *renderer, float3 pos, float3 color) {
     assert(renderer->lightCount < arrayCount(renderer->lights));
     if(renderer->lightCount < arrayCount(renderer->lights)) {
            GameLight *l = renderer->lights + renderer->lightCount++;
            l->worldP = pos;
            l->color = color;
     }
}