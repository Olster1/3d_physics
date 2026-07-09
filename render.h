struct TextureHandle {
    void *handle;
};

struct Texture {
    int width;
    int height;

    float4 uv;

    TextureHandle handle;
};

struct Vertex {
    float3 pos;
    float2 texUV;
    float3 normal;
};

Vertex makeVertex(float3 pos, float2 texUV, float3 normal) {
    Vertex v = {};

    v.pos = pos;
    v.texUV = texUV;
    v.normal = normal;

    return v;
}


static Vertex global_cubeData[] = {
    // Top face (y = 1.0f)
    makeVertex(make_float3(-0.5f, 0.5f, -0.5f), make_float2(0,1), make_float3(0, 1, 0)),
    makeVertex(make_float3(-0.5f, 0.5f,  0.5f), make_float2(1, 1), make_float3(0, 1, 0)),
    makeVertex(make_float3(0.5f, 0.5f,  0.5f), make_float2(1, 0), make_float3(0, 1, 0)),
    makeVertex(make_float3(0.5f, 0.5f, -0.5f), make_float2(0, 0), make_float3(0, 1, 0)),

    // Bottom face (y = -1.0f)
    makeVertex(make_float3(0.5f, -0.5f,  0.5f), make_float2(0, 0), make_float3(0, -1, 0)),
    makeVertex(make_float3(-0.5f, -0.5f,  0.5f), make_float2(0, 1), make_float3(0, -1, 0)),
    makeVertex(make_float3(-0.5f, -0.5f, -0.5f), make_float2(1, 1), make_float3(0, -1, 0)),
    makeVertex(make_float3(0.5f, -0.5f, -0.5f), make_float2(1, 0), make_float3(0, -1, 0)),

    // Front face  (z = 1.0f)
    makeVertex(make_float3(-0.5f, -0.5f, 0.5f), make_float2(0, 1), make_float3(0, 0, 1)),
    makeVertex(make_float3(0.5f, -0.5f, 0.5f), make_float2(1,1), make_float3(0, 0, 1)),
    makeVertex(make_float3(0.5f, 0.5f, 0.5f), make_float2(1,0), make_float3(0, 0, 1)),
    makeVertex(make_float3(-0.5f, 0.5f, 0.5f), make_float2(0, 0), make_float3(0, 0, 1)),
    // Back face (z = -1.0f)
    makeVertex(make_float3(0.5f, -0.5f, -0.5f), make_float2(0,1), make_float3(0, 0, -1)),
    makeVertex(make_float3(-0.5f, -0.5f, -0.5f), make_float2(1,1), make_float3(0, 0, -1)),
    makeVertex(make_float3(-0.5f, 0.5f, -0.5f), make_float2(1,0), make_float3(0, 0, -1)),
    makeVertex(make_float3(0.5f, 0.5f, -0.5f), make_float2(0,0), make_float3(0, 0, -1)),
    // Left face (x = -1.0f)
    makeVertex(make_float3(-0.5f, 0.5f, -0.5f), make_float2(0, 0), make_float3(-1, 0, 0)),
    makeVertex(make_float3(-0.5f, -0.5f, -0.5f), make_float2(0, 1), make_float3(-1, 0, 0)),
    makeVertex(make_float3(-0.5f, -0.5f, 0.5f), make_float2(1,1), make_float3(-1, 0, 0)),
    makeVertex(make_float3(-0.5f, 0.5f, 0.5f), make_float2(1,0), make_float3(-1, 0, 0)),
    // Right face (x = 1.0f)
    makeVertex(make_float3(0.5f, -0.5f, -0.5f), make_float2(1,1), make_float3(1, 0, 0)),
    makeVertex(make_float3(0.5f, 0.5f, -0.5f), make_float2(1,0), make_float3(1, 0, 0)),
    makeVertex(make_float3(0.5f, 0.5f, 0.5f), make_float2(0, 0), make_float3(1, 0, 0)),
    makeVertex(make_float3(0.5f, -0.5f, 0.5f), make_float2(0, 1), make_float3(1, 0, 0)),
};

static u32 global_cubeIndices[] = {
    0, 1, 2, 0, 2, 3,
    4, 5, 6, 4, 6, 7,
    8, 9, 10, 8, 10, 11,
    12, 13, 14, 12, 14, 15,
    16, 17, 18, 16, 18, 19,
    20, 21, 22, 20, 22, 23,
};


static Vertex global_quadData[] = {
    makeVertex(make_float3(0.5f, -0.5f, 0), make_float2(1, 1), make_float3(0, 0, 1)),
    makeVertex(make_float3(-0.5f, -0.5f, 0), make_float2(0, 1), make_float3(0, 0, 1)),
    makeVertex(make_float3(-0.5f,  0.5f, 0), make_float2(0, 0), make_float3(0, 0, 1)),
    makeVertex(make_float3(0.5f, 0.5f, 0), make_float2(1, 0), make_float3(0, 0, 1)),
};

static unsigned int global_quadIndices[] = {
    0, 1, 2, 0, 2, 3,
};

static unsigned int global_lineIndicies[] = {
    0, 1
};

static Vertex global_lineModelData[] = {
    makeVertex(make_float3(-0.5f, 0, 0), make_float2(0, 1), make_float3(0, 0, 1)),
    makeVertex(make_float3(0.5f, 0, 0), make_float2(1, 1), make_float3(0, 0, 1)),
};

struct Shader {
    bool valid;
    uint32_t handle;
};

struct ModelBuffer {
    uint32_t handle;
    uint32_t instanceBufferhandle;
    int indexCount;
};

static Texture *global_white_image;

enum RenderItemType {
    RENDER_TEXTURE,
    RENDER_VIEW_MATRIX,
    RENDER_RECT,
    RENDER_LINE,
    RENDER_GLYPH,
    RENDER_SHADER,
    RENDER_BIND_FRAME_BUFFER,
    RENDER_CLEAR_FRAME_BUFFER,
    RENDER_G_BUFFER,
    RENDER_3D_MODEL,
    RENDER_BLEND_ON,
    RENDER_BLEND_OFF,
};

struct InstanceDataWithRotation {
    float16 T;
    float4 color;
    float4 uv;
};

struct GBuffer {
    float2 resolution;

    u32 frameBufferHandle;
    TextureHandle albedo;
    TextureHandle normal;
    TextureHandle material;
    TextureHandle motion;
    TextureHandle worldPosition;

    TextureHandle depth;
};

struct GBufferUniformData {
    float healthNormalized;
    GBuffer *gBuffer;
};

struct GameLight {
    float3 worldP;
    float3 color;
};

struct RenderItem {
    RenderItemType type;
    InstanceDataWithRotation instance;
    Texture *texture;
    Shader *shader;
    u32 bufferId;
    float4 clearColor;
    GBufferUniformData gBufferData;
    ModelBuffer model;
};

struct RendererCommands {
    List<RenderItem> renderCommands;

    void init(Arena *arena) {
        renderCommands = List<RenderItem>::init(arena);
    }
};

struct ShaderParameters {
    float totalTime;
    float blurTimer;
};

struct FrameBuffer {
    uint32_t handle;
    Texture texture;
};

struct Shaders {
    Shader quadTextureShader;
    Shader pixelArtShader;
    Shader atmosphereShader;
    Shader compositeGBufferShader;
    Shader blurShader;
    Shader lineShader;
    Shader checkeredShader;
};

struct BackendRenderer {
    Shaders shaders;
    ModelBuffer quadModel;
    ModelBuffer lineModel;
    ModelBuffer sphereModel;
    ModelBuffer cubeModel;
    GBuffer gBuffer;
    FrameBuffer startMenuFrame;
    FrameBuffer intermediateFrameBuffer;
    ShaderParameters shaderParameters;
};

struct Renderer {
    Shaders *shaders;
    RendererCommands renderCommands;

    float lightDarkeness;
    int lightCount;
    GameLight lights[MAX_LIGHT_COUNT];
};

ModelBuffer generateVertexBuffer(void *triangleData, int vertexCount, unsigned int *indicesData, int indexCount);
ModelBuffer generateSphere(int sectorCount, int stackCount) {
    MemoryArenaMark memoryMark = takeMemoryMark(&globalPerFrameArena);

    // Initialize your custom lists using the global arena allocator
    List<Vertex> vertices = List<Vertex>::init(&globalPerFrameArena);
    List<u32> indices = List<u32>::init(&globalPerFrameArena);

    float radius = 0.5f; // Diameter of 1
    float lengthInv = 1.0f / radius;

    float sectorStep = 2 * PI32 / sectorCount;
    float stackStep = PI32 / stackCount;
    float sectorAngle, stackAngle;

    // 1. Generate Vertices
    for(int i = 0; i <= stackCount; ++i) {
        stackAngle = PI32 / 2 - i * stackStep;        // starting from pi/2 to -pi/2
        float xy = radius * cosf(stackAngle);         // r * cos(u)
        float z = radius * sinf(stackAngle);          // r * sin(u)

        for(int j = 0; j <= sectorCount; ++j) {
            sectorAngle = j * sectorStep;             // starting from 0 to 2pi

            // Position
            float x = xy * cosf(sectorAngle);         // r * cos(u) * cos(v)
            float y = xy * sinf(sectorAngle);         // r * cos(u) * sin(v)

            // Normal
            float nx = x * lengthInv;
            float ny = y * lengthInv;
            float nz = z * lengthInv;

            // UV Coordinates
            float s = (float)j / sectorCount;
            float t = (float)i / stackCount;

            // Add to your custom list using .push()
            vertices.push(makeVertex(
                make_float3(x, z, y),     // Position (Y and Z swapped for Y-up)
                make_float2(s, t),        // UV
                make_float3(nx, nz, ny)   // Normal
            ));
        }
    }

    // 2. Generate Indices (Updated for CW Winding)
    int k1, k2;
    for(int i = 0; i < stackCount; ++i) {
        k1 = i * (sectorCount + 1);     // beginning of current stack
        k2 = k1 + sectorCount + 1;      // beginning of next stack

        for(int j = 0; j < sectorCount; ++j, ++k1, ++k2) {
            // 2 triangles per sector excluding first and last stacks

            // Triangle 1: k1 => k1+1 => k2
            if(i != 0) {
                indices.push(k1);
                indices.push(k1 + 1);
                indices.push(k2);
            }

            // Triangle 2: k1+1 => k2+1 => k2
            if(i != (stackCount - 1)) {
                indices.push(k1 + 1);
                indices.push(k2 + 1);
                indices.push(k2);
            }
        }
    }

    ModelBuffer result = generateVertexBuffer(vertices.data, vertices.count, indices.data, indices.count);

    releaseMemoryMark(&memoryMark);

    return result;
}