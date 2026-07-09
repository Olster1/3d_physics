#include "../libs/GLAD/include/glad/glad.h"
#include "../libs/GLAD/src/glad.c"
#ifndef __APPLE__
#include <GL/gl.h>
#endif

#define VERTEX_ATTRIB_LOCATION 0
#define NORMAL_ATTRIB_LOCATION 1
#define UV_ATTRIB_LOCATION 2
//----------- After this is per instance variables -----------//
#define UVATLAS_ATTRIB_LOCATION 3
#define COLOR_ATTRIB_LOCATION 4
#define MODEL_TRANSFORM_ATTRIB_LOCATION 5

#include "../shaders/shaders_opengl.cpp"
#include "../shaders/gbuffer_composite_shader.h"

#define renderCheckError() renderCheckError_(__LINE__, (char *)__FILE__)
void renderCheckError_(int lineNumber, char *fileName) {
    #define RENDER_CHECK_ERRORS 1
    #if RENDER_CHECK_ERRORS
    GLenum err = glGetError();
    if(err) {
        printf((char *)"GL error check: %x at %d in %s\n", err, lineNumber, fileName);
        assert(!err);
    }
    #endif
}

Texture *platform_loadImage(char *fileName, Arena *arena) {
    int width, height, channels;
    unsigned char* data = stbi_load(fileName, &width, &height, &channels, 4);

    if (!data) return 0;

    unsigned int texture;
    glGenTextures(1, &texture);
    renderCheckError();
    glBindTexture(GL_TEXTURE_2D, texture);
    renderCheckError();

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    renderCheckError();

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    renderCheckError();
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    renderCheckError();

    glBindTexture(GL_TEXTURE_2D, 0);
    renderCheckError();

    Texture *result = pushStruct(arena, Texture);

    result->width = width;
    result->height = height;
    result->uv = make_float4(0, 0, 1, 1);
    result->handle.handle = (void *)(uintptr_t)texture;

    return result;
}

Texture *platform_loadImageFromData(u8 *data, int width, int height, int bytesPerPixel, Arena *arena) {
    unsigned int texture;
    glGenTextures(1, &texture);
    renderCheckError();
    glBindTexture(GL_TEXTURE_2D, texture);
    renderCheckError();

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    renderCheckError();

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    renderCheckError();
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    renderCheckError();

    glBindTexture(GL_TEXTURE_2D, 0);
    renderCheckError();

    Texture *result = pushStruct(arena, Texture);

    result->width = width;
    result->height = height;
    result->uv = make_float4(0, 0, 1, 1);
    result->handle.handle = (void *)(uintptr_t)texture;

    return result;
}


Shader loadShader(char *vertexShader, char *fragShader) {
    Shader result = {};

    result.valid = true;

    GLuint vertexShaderHandle = glCreateShader(GL_VERTEX_SHADER);
    renderCheckError();
    GLuint fragShaderHandle = glCreateShader(GL_FRAGMENT_SHADER);
    renderCheckError();

    glShaderSource(vertexShaderHandle, 1, (const GLchar **)(&vertexShader), 0);
    renderCheckError();
    glShaderSource(fragShaderHandle, 1, (const GLchar **)(&fragShader), 0);
    renderCheckError();

    glCompileShader(vertexShaderHandle);
    renderCheckError();
    glCompileShader(fragShaderHandle);
    renderCheckError();
    result.handle = glCreateProgram();
    renderCheckError();
    glAttachShader(result.handle, vertexShaderHandle);
    renderCheckError();
    glAttachShader(result.handle, fragShaderHandle);
    renderCheckError();

    int max_attribs;
    glGetIntegerv (GL_MAX_VERTEX_ATTRIBS, &max_attribs);
    renderCheckError();

    glBindAttribLocation(result.handle, VERTEX_ATTRIB_LOCATION, "vertex");
    renderCheckError();
    glBindAttribLocation(result.handle, NORMAL_ATTRIB_LOCATION, "normal");
    renderCheckError();
    glBindAttribLocation(result.handle, UV_ATTRIB_LOCATION, "texUV");
    renderCheckError();
    glBindAttribLocation(result.handle, UVATLAS_ATTRIB_LOCATION, "uvAtlas");
    renderCheckError();
    glBindAttribLocation(result.handle, COLOR_ATTRIB_LOCATION, "color");
    renderCheckError();
    glBindAttribLocation(result.handle, MODEL_TRANSFORM_ATTRIB_LOCATION, "M");
    renderCheckError();

    glLinkProgram(result.handle);
    renderCheckError();
    glUseProgram(result.handle);
    renderCheckError();

    GLint success = 0;
    glGetShaderiv(vertexShaderHandle, GL_COMPILE_STATUS, &success);
    renderCheckError();

    GLint success1 = 0;
    glGetShaderiv(fragShaderHandle, GL_COMPILE_STATUS, &success1);
    renderCheckError();

    if(success == GL_FALSE || success1 == GL_FALSE) {
        result.valid = false;
        int  vlength,    flength,    plength;
        char vlog[2048];
        char flog[2048];
        char plog[2048];
        glGetShaderInfoLog(vertexShaderHandle, 2048, &vlength, vlog);
        renderCheckError();
        glGetShaderInfoLog(fragShaderHandle, 2048, &flength, flog);
        renderCheckError();
        glGetProgramInfoLog(result.handle, 2048, &plength, plog);
        renderCheckError();


        if(vlength || flength || plength) {
            printf("%s\n", vertexShader);
            printf("%s\n", fragShader);
            printf("%s\n", vlog);
            printf("%s\n", flog);
            printf("%s\n", plog);

        }
    }

    assert(result.valid);

    return result;
}

static inline void addInstanceAttribForMatrix(int index, GLuint attribLoc, int numOfFloats, size_t offsetForStruct, size_t offsetInStruct) {
    glEnableVertexAttribArray(attribLoc + index);
    renderCheckError();

    glVertexAttribPointer(attribLoc + index, numOfFloats, GL_FLOAT, GL_FALSE, offsetForStruct, (void*)(uintptr_t)(offsetInStruct + (4 * sizeof(float) * index)));
    renderCheckError();
    glVertexAttribDivisor(attribLoc + index, 1);
    renderCheckError();
}

static inline void addInstancingAttrib (GLuint attribLoc, int numOfFloats, size_t offsetForStruct, size_t offsetInStruct) {
    assert(offsetForStruct > 0);
    if(numOfFloats == 16) {
        addInstanceAttribForMatrix(0, attribLoc, 4, offsetForStruct, offsetInStruct);
        renderCheckError();
        addInstanceAttribForMatrix(1, attribLoc, 4, offsetForStruct, offsetInStruct);
        renderCheckError();
        addInstanceAttribForMatrix(2, attribLoc, 4, offsetForStruct, offsetInStruct);
        renderCheckError();
        addInstanceAttribForMatrix(3, attribLoc, 4, offsetForStruct, offsetInStruct);
        renderCheckError();
    } else {
        glEnableVertexAttribArray(attribLoc);
        renderCheckError();

        assert(numOfFloats <= 4);
        glVertexAttribPointer(attribLoc, numOfFloats, GL_FLOAT, GL_FALSE, offsetForStruct, ((char *)0) + offsetInStruct);
        renderCheckError();

        glVertexAttribDivisor(attribLoc, 1);
        renderCheckError();
    }
}

void addInstancingAttribsForShader() {
    size_t offsetForStruct = sizeof(InstanceDataWithRotation);

    unsigned int uvOffset = (intptr_t)(&(((InstanceDataWithRotation *)0)->uv));
    addInstancingAttrib (UVATLAS_ATTRIB_LOCATION, 4, offsetForStruct, uvOffset);
    renderCheckError();
    unsigned int colorOffset = (intptr_t)(&(((InstanceDataWithRotation *)0)->color));
    addInstancingAttrib (COLOR_ATTRIB_LOCATION, 4, offsetForStruct, colorOffset);
    renderCheckError();
    unsigned int modelOffset = (intptr_t)(&(((InstanceDataWithRotation *)0)->T));
    addInstancingAttrib (MODEL_TRANSFORM_ATTRIB_LOCATION, 16, offsetForStruct, modelOffset);
    renderCheckError();
}

ModelBuffer generateVertexBuffer(void *triangleData, int vertexCount, unsigned int *indicesData, int indexCount) {
    ModelBuffer result = {};
    glGenVertexArrays(1, &result.handle);
    renderCheckError();
    glBindVertexArray(result.handle);
    renderCheckError();

    GLuint vertices;
    GLuint indices;

    glGenBuffers(1, &vertices);
    renderCheckError();

    glBindBuffer(GL_ARRAY_BUFFER, vertices);
    renderCheckError();

    size_t sizeOfVertex = sizeof(Vertex);

    glBufferData(GL_ARRAY_BUFFER, vertexCount*sizeOfVertex, triangleData, GL_STATIC_DRAW);
    renderCheckError();

    glGenBuffers(1, &indices);
    renderCheckError();

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices);
    renderCheckError();

    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indexCount*sizeof(unsigned int), indicesData, GL_STATIC_DRAW);
    renderCheckError();

    result.indexCount = indexCount;

    //NOTE: Assign the attribute locations with the data offsets & types
    GLint vertexAttrib = VERTEX_ATTRIB_LOCATION;
    glEnableVertexAttribArray(vertexAttrib);
    renderCheckError();
    glVertexAttribPointer(vertexAttrib, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0);
    renderCheckError();

    GLint texUVAttrib = UV_ATTRIB_LOCATION;
    glEnableVertexAttribArray(texUVAttrib);
    renderCheckError();
    unsigned int uvByteOffset = (intptr_t)(&(((Vertex *)0)->texUV));
    glVertexAttribPointer(texUVAttrib, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), ((char *)0) + uvByteOffset);
    renderCheckError();

    GLint normalsAttrib = NORMAL_ATTRIB_LOCATION;
    glEnableVertexAttribArray(normalsAttrib);
    renderCheckError();
    unsigned int normalOffset = (intptr_t)(&(((Vertex *)0)->normal));
    glVertexAttribPointer(normalsAttrib, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), ((char *)0) + normalOffset);
    renderCheckError();

    // vbo instance buffer
    {
        glGenBuffers(1, &result.instanceBufferhandle);
        renderCheckError();

        glBindBuffer(GL_ARRAY_BUFFER, result.instanceBufferhandle);
        renderCheckError();

        glBufferData(GL_ARRAY_BUFFER, 0, 0, GL_DYNAMIC_DRAW);
        renderCheckError();

        addInstancingAttribsForShader();
        renderCheckError();
    }

    glBindVertexArray(0);
    renderCheckError();

    //we can delete these buffers since they are still referenced by the VAO
    glDeleteBuffers(1, &vertices);
    renderCheckError();
    glDeleteBuffers(1, &indices);
    renderCheckError();

    return result;
}

void rendererBindFrameBuffer(FrameBuffer *b) {
    glBindFramebuffer(GL_FRAMEBUFFER, b->handle);
}

FrameBuffer createFrameBuffer(int width, int height, void *data = 0) {
    FrameBuffer result;
    glGenFramebuffers(1, &result.handle);
    glBindFramebuffer(GL_FRAMEBUFFER, result.handle);

    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    Texture t = {};
    t.width = width;
    t.height = height;
    t.handle.handle = (void *)((uintptr_t)texture);
    t.uv = make_float4(0, 1, 1, 0);
    result.texture = t;

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    glBindTexture(GL_TEXTURE_2D, 0);

    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        assert(false);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    return result;
}

void backendRenderer_deleteFrameBuffer(FrameBuffer *buffer) {
    glDeleteFramebuffers(1, &buffer->handle);
}

void backendRenderer_deleteFrameBufferWithHandle(u32 handle) {
    glDeleteFramebuffers(1, &handle);
}

void backendRenderer_deleteTexture(Texture *t) {
    u32 handle = ((u32)(uintptr_t)t->handle.handle);
    glDeleteTextures(1, &handle);
}

void backendRenderer_deleteTextureWithHandle(void *handle_) {
    u32 handle = ((u32)(uintptr_t)handle_);
    glDeleteTextures(1, &handle);
}

GBuffer createGBuffer(int width, int height) {
    GBuffer result = {};
    result.resolution = make_float2(width, height);

    GLuint frameBufferHandle;
    glGenFramebuffers(1, &frameBufferHandle);
    renderCheckError();
    glBindFramebuffer(GL_FRAMEBUFFER, frameBufferHandle);
    renderCheckError();

    result.frameBufferHandle = frameBufferHandle;

    {
        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, 0);
        renderCheckError();

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        renderCheckError();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        renderCheckError();

        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
        renderCheckError();

        result.albedo.handle = (void *)(uintptr_t)texture;
    }

    {
        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8_SNORM, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, 0);
        renderCheckError();

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        renderCheckError();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        renderCheckError();

        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, texture, 0);
        renderCheckError();

        result.normal.handle =  (void *)(uintptr_t)texture;
    }

    {
        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, 0);
        renderCheckError();

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        renderCheckError();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        renderCheckError();

        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, texture, 0);
        renderCheckError();

        result.material.handle =  (void *)(uintptr_t)texture;
    }

    {
        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, 0);
        renderCheckError();

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        renderCheckError();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        renderCheckError();

        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT3, GL_TEXTURE_2D, texture, 0);
        renderCheckError();

        result.motion.handle =  (void *)(uintptr_t)texture;
    }

     {
        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, 0);
        renderCheckError();

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        renderCheckError();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        renderCheckError();

        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT4, GL_TEXTURE_2D, texture, 0);
        renderCheckError();

        result.worldPosition.handle =  (void *)(uintptr_t)texture;
    }

    unsigned int attachments[5] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3, GL_COLOR_ATTACHMENT4};
    glDrawBuffers(5, attachments);

    {
        GLuint depthId;
        glGenTextures(1, &depthId);
        renderCheckError();

        glBindTexture(GL_TEXTURE_2D, depthId);
        renderCheckError();

        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, 0);
        renderCheckError();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);

        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthId, 0);
        renderCheckError();

        result.depth.handle =  (void *)(uintptr_t)depthId;
    }

    assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    renderCheckError();


    return result;
}

void backendRenderer_deleteGBuffer(GBuffer *gBuffer) {
    backendRenderer_deleteFrameBufferWithHandle((u32)(uintptr_t)gBuffer->frameBufferHandle);
    backendRenderer_deleteTextureWithHandle(gBuffer->albedo.handle);
    backendRenderer_deleteTextureWithHandle(gBuffer->normal.handle);
    backendRenderer_deleteTextureWithHandle(gBuffer->motion.handle);
    backendRenderer_deleteTextureWithHandle(gBuffer->material.handle);
    backendRenderer_deleteTextureWithHandle(gBuffer->worldPosition.handle);
    backendRenderer_deleteTextureWithHandle(gBuffer->depth.handle);
}


void backendRenderer_bindTexture2D(uint32_t handle) {
    glBindTexture(GL_TEXTURE_2D, handle);
    renderCheckError();
}


void backendRenderer_bindFrameBuffer(FrameBuffer *b) {
    glBindFramebuffer(GL_FRAMEBUFFER, b->handle);
}

void backendRenderer_bindFrameBufferWithHandle(u32 handle) {
    glBindFramebuffer(GL_FRAMEBUFFER, handle);
}

void backend_render_swapFrame(SDL_Window *hwnd) {
    SDL_GL_SwapWindow(hwnd);
    renderCheckError();
}

void backend_render_clearFrame(float4 color) {
    glClearColor(color.x, color.y, color.z, color.w);
    renderCheckError();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    renderCheckError();
}

void backendRender_clearGBuffer(float4 color) {
    glClearColor(color.x, color.y, color.z, color.w);
    renderCheckError();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    renderCheckError();

    // float lightBlue[] = { 0.678f, 0.847f, 0.902f, 1.0f };
    // float black[]     = { 0.0f, 0.0f, 0.0f, 0.0f };

    // // Clear Attachment 0 to Light Blue
    // glClearBufferfv(GL_COLOR, 0, lightBlue);

    // // Clear Attachment 1 to Black
    // glClearBufferfv(GL_COLOR, 1, black);
}

void backendRenderer_setViewport(float x0, float y0, float x1, float y1) {
    glViewport(x0, y0, x1, y1);
}

void backend_render_getOutputSize(int *w, int *h) {
}

void backend_render_init(SDL_Window *hwnd, BackendRenderer *r, int bufferResolutionX, int bufferResolutionY) {
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_COMPATIBILITY );

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_ACCELERATED_VISUAL, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);

    SDL_GLContext context = SDL_GL_CreateContext(hwnd);

    if(context) {
        if(SDL_GL_MakeCurrent(hwnd, context)) {

            if(SDL_GL_SetSwapInterval(1)) {
                // Success
            } else {
                printf("Couldn't set swap interval\n");
            }
        } else {
            printf("Couldn't make context current\n");
        }
    }

    if (!gladLoadGL()) {
      assert(false);
    }

    ImGuiIO& imguiIo = initMyImGui(context, hwnd);

    glEnable(GL_DEPTH_TEST);
    renderCheckError();
    glDepthFunc(GL_LEQUAL);
    renderCheckError();

    glEnable(GL_BLEND);
    renderCheckError();

    glEnable(GL_CULL_FACE);
    renderCheckError();
    glCullFace(GL_BACK);
    renderCheckError();
    glFrontFace(GL_CW);
    renderCheckError();

    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    renderCheckError();

    r->shaders.quadTextureShader = loadShader(quadVertexShader, quadTextureFragShader);
    r->shaders.pixelArtShader = loadShader(quadVertexShader, pixelArtFragShader);
    r->shaders.atmosphereShader = loadShader(quadVertexShader, atmosphereFragShader);
    r->shaders.blurShader = loadShader(quadVertexShader, quadFragBlurShader);
    r->shaders.compositeGBufferShader = loadShader(compositeTextureVertexShader, compositeTextureFragShader);
    r->shaders.lineShader = loadShader(lineVertexShader, lineFragShader);
    r->shaders.checkeredShader = loadShader(quadVertexShader, checkedTextureFragShader);

    r->gBuffer = createGBuffer(bufferResolutionX, bufferResolutionY);
    r->startMenuFrame = createFrameBuffer(bufferResolutionX, bufferResolutionY);
    r->intermediateFrameBuffer = createFrameBuffer(bufferResolutionX, bufferResolutionY);

    r->quadModel = generateVertexBuffer(global_quadData, 4, global_quadIndices, 6);
    r->lineModel = generateVertexBuffer(global_lineModelData, 2, global_lineIndicies, 2);

    r->sphereModel = generateSphere(36, 18);
    r->cubeModel = generateVertexBuffer(global_cubeData, arrayCount(global_cubeData), global_cubeIndices, arrayCount(global_cubeIndices));
}

void backendRenderer_recalculateFrameBuffers(BackendRenderer *backendRenderer, int w, int h) {
    backendRenderer_deleteGBuffer(&backendRenderer->gBuffer);
    backendRenderer_deleteFrameBuffer(&backendRenderer->startMenuFrame);
    backendRenderer_deleteFrameBuffer(&backendRenderer->intermediateFrameBuffer);
    backendRenderer->gBuffer = createGBuffer(w, h);
    backendRenderer->startMenuFrame = createFrameBuffer(w, h);
    backendRenderer->intermediateFrameBuffer = createFrameBuffer(w, h);
}

void updateInstanceData(uint32_t bufferHandle, void *data, size_t sizeInBytes) {
    glBindBuffer(GL_ARRAY_BUFFER, bufferHandle);
    renderCheckError();
    glBufferData(GL_ARRAY_BUFFER, sizeInBytes, data, GL_STREAM_DRAW);
    renderCheckError();
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    renderCheckError();
}

void bindTextureForShader(char *uniformName, int slotId, GLint textureId, Shader *shader) {
    GLint texUniform = glGetUniformLocation(shader->handle, uniformName);
    renderCheckError();

    glUniform1i(texUniform, slotId);
    renderCheckError();
    glActiveTexture(GL_TEXTURE0 + slotId);
    renderCheckError();
    glBindTexture(GL_TEXTURE_2D, textureId);
    renderCheckError();
}

void drawModels(ModelBuffer *model, Shader *shader, uint32_t textureId, int instanceCount, float16 projectionTransform, float16 modelViewTransform, ShaderParameters *parameters, GLenum primitive = GL_TRIANGLES) {
    glUseProgram(shader->handle);
    renderCheckError();

    glBindVertexArray(model->handle);
    renderCheckError();

    glUniformMatrix4fv(glGetUniformLocation(shader->handle, "V"), 1, GL_FALSE, modelViewTransform.E);
    renderCheckError();
    glUniformMatrix4fv(glGetUniformLocation(shader->handle, "projection"), 1, GL_FALSE, projectionTransform.E);
    renderCheckError();

    glUniform1f(glGetUniformLocation(shader->handle, "time"), parameters->totalTime);
    renderCheckError();

    glUniform1f(glGetUniformLocation(shader->handle, "blurTime"), parameters->blurTimer / MAX_BLUR_TIME);
    renderCheckError();

    bindTextureForShader("diffuse", 1, textureId, shader);
    renderCheckError();

    glDrawElementsInstanced(primitive, model->indexCount, GL_UNSIGNED_INT, 0, instanceCount);
    renderCheckError();

    glBindVertexArray(0);
    renderCheckError();
    glUseProgram(0);
    renderCheckError();
}

void drawGBufferModels(ModelBuffer *model, Shader *shader, GBufferUniformData *gBufferData, Renderer *renderer) {
    GBuffer *gBuffer = gBufferData->gBuffer;

    glUseProgram(shader->handle);
    renderCheckError();

    glBindVertexArray(model->handle);
    renderCheckError();

    glUniform1f(glGetUniformLocation(shader->handle, "healthNormalized"), gBufferData->healthNormalized);
    renderCheckError();

    bindTextureForShader("diffuse", 1, (u32)(uintptr_t)gBuffer->albedo.handle, shader);
    renderCheckError();

    bindTextureForShader("normal", 2, (u32)(uintptr_t)gBuffer->normal.handle, shader);
    renderCheckError();

    bindTextureForShader("material", 3, (u32)(uintptr_t)gBuffer->material.handle, shader);
    renderCheckError();

    bindTextureForShader("motion", 4, (u32)(uintptr_t)gBuffer->motion.handle, shader);
    renderCheckError();

    bindTextureForShader("worldPosition", 5, (u32)(uintptr_t)gBuffer->worldPosition.handle, shader);
    renderCheckError();

    bindTextureForShader("hyperbolicDepth", 6, (u32)(uintptr_t)gBuffer->depth.handle, shader);
    renderCheckError();

    glUniform1i(glGetUniformLocation(shader->handle, "lightCount"), renderer->lightCount);
    renderCheckError();

    glUniform1f(glGetUniformLocation(shader->handle, "darknessValue"), renderer->lightDarkeness);
    renderCheckError();


    for(int i = 0; i < renderer->lightCount; i++) {
        GameLight *l = renderer->lights + i;
        glUniform3f(glGetUniformLocation(shader->handle, "lights[0].worldP"), l->worldP.x, l->worldP.y, l->worldP.z);
        renderCheckError();

        glUniform3f(glGetUniformLocation(shader->handle, "lights[0].color"), l->color.x, l->color.y, l->color.z);
        renderCheckError();
    }

    glDrawElementsInstanced(GL_TRIANGLES, model->indexCount, GL_UNSIGNED_INT, 0, 1);
    renderCheckError();

    glBindVertexArray(0);
    renderCheckError();
    glUseProgram(0);
    renderCheckError();
}

void processRenderGroup(Renderer *renderer, BackendRenderer *backendRenderer) {
    float16 currentViewMatrix = float16_identity();
    Shader *currentShader = &backendRenderer->shaders.quadTextureShader;
    for(int i = 0; i < renderer->renderCommands.renderCommands.count; ++i) {
        RenderItem *item = &renderer->renderCommands.renderCommands[i];

        if(item->type == RENDER_TEXTURE) {
            updateInstanceData(backendRenderer->quadModel.instanceBufferhandle, &item->instance, 1*sizeof(InstanceDataWithRotation));
            drawModels(&backendRenderer->quadModel, currentShader, (u32)(uintptr_t)item->texture->handle.handle, 1, currentViewMatrix, float16_identity(), &backendRenderer->shaderParameters);
        } else if(item->type == RENDER_3D_MODEL) {
            ModelBuffer model = item->model;
            updateInstanceData(model.instanceBufferhandle, &item->instance, 1*sizeof(InstanceDataWithRotation));
            drawModels(&model, currentShader, (u32)(uintptr_t)item->texture->handle.handle, 1, currentViewMatrix, float16_identity(), &backendRenderer->shaderParameters);
        } else if(item->type == RENDER_LINE) {
            updateInstanceData(backendRenderer->lineModel.instanceBufferhandle, &item->instance, 1*sizeof(InstanceDataWithRotation));
            drawModels(&backendRenderer->lineModel, currentShader,  (u32)(uintptr_t)global_white_image->handle.handle, 1, currentViewMatrix, float16_identity(), &backendRenderer->shaderParameters, GL_LINES);
        } else if(item->type == RENDER_VIEW_MATRIX) {
            currentViewMatrix = item->instance.T;
        } else if(item->type == RENDER_SHADER) {
            currentShader = item->shader;
        } else if(item->type == RENDER_BIND_FRAME_BUFFER) {
            backendRenderer_bindFrameBufferWithHandle(item->bufferId);
        } else if(item->type == RENDER_BLEND_ON) {
            glEnable(GL_BLEND);
            renderCheckError();
        } else if(item->type == RENDER_BLEND_OFF) {
            glDisable(GL_BLEND);
            renderCheckError();
        } else if(item->type == RENDER_CLEAR_FRAME_BUFFER) {
            backend_render_clearFrame(item->clearColor);
        } else if(item->type == RENDER_G_BUFFER) {
            updateInstanceData(backendRenderer->quadModel.instanceBufferhandle, &item->instance, 1*sizeof(InstanceDataWithRotation));
            drawGBufferModels(&backendRenderer->quadModel, currentShader, &item->gBufferData, renderer);
        }

    }
    renderer->renderCommands.renderCommands.clear();
    renderer->lightCount = 0;
}