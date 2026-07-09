static char *pixelArtFragShader =
"#version 330\n"
"in vec3 worldP;"
"in vec4 color_frag;"
"in vec2 uv_frag; "
"uniform sampler2D diffuse;"
"layout(location = 0) out vec4 color;"
"layout(location = 1) out vec4 normalOut;"
"layout(location = 2) out vec4 materialOut;"
"layout(location = 3) out vec4 motionOut;"
"layout(location = 4) out vec4 worldPositionOut;"

"void main() {"
    "vec2 size = textureSize(diffuse, 0);"
    "vec2 uv = uv_frag * size;"
    "vec2 duv = fwidth(uv);"
    "uv = floor(uv) + 0.5 + clamp(((fract(uv) - 0.5 + duv)/duv), 0.0, 1.0);"
    "uv /= size;"
    "vec4 sample = texture(diffuse, uv);"

    "sample.rgb *= sample.a;"

    "color = sample*color_frag;"
    "normalOut = vec4(0.0);"
    "materialOut = vec4(0.0);"
    "motionOut = vec4(0.0);"
    "worldPositionOut = vec4(worldP.x, worldP.y, worldP.z, 1.0);"
    // "worldPositionOut = vec4(1, 0, 0, 1);"
"}";

static char *lineVertexShader =
"#version 330\n"
//per vertex variables
"in vec3 vertex;"
"in vec3 normal;"
"in vec2 texUV;	"

//per instanced variables
"in mat4 M;"
"in vec4 uvAtlas;"
"in vec4 color;"

//uniform variables
"uniform mat4 V;"
"uniform mat4 projection;"

//outgoing variables
"out vec4 color_frag;"
"out vec2 uv_frag;"

"void main() {"
    "mat4 MV = V * M;"
    "gl_Position = projection * MV * vec4((vertex), 1);"
    "color_frag = color;"
    "uv_frag =  vec2(0, 0);"
"}";


static char *lineFragShader =
"#version 330\n"
"in vec4 color_frag;"
"in vec2 uv_frag;"
"out vec4 color;"
"uniform sampler2D diffuse;"
"void main() {"
    "color = color_frag;"
"}";


static char *quadVertexShader =
"#version 330\n"
//per vertex variables
"in vec3 vertex;"
"in vec3 normal;"
"in vec2 texUV;	"

//per instanced variables
"in mat4 M;"
"in vec4 uvAtlas;"
"in vec4 color;"

//uniform variables
"uniform mat4 V;"
"uniform mat4 projection;"

//outgoing variables
"out vec4 color_frag;"
"out vec2 uv_frag;"
"out vec3 worldP;"
"out vec3 worldPWithScale;"
"out vec3 normalWorld;"

"void main() {"
    "mat4 MV = V * M;"
    "gl_Position = projection * MV * vec4((vertex), 1);"
    "color_frag = color;"
    "worldP = (M * vec4((vertex), 1)).xyz;"
    "worldPWithScale = (M * vec4((vertex), 0)).xyz;"

    "normalWorld = (M * vec4((normal), 0)).xyz;"

   "uv_frag = vec2(mix(uvAtlas.x, uvAtlas.z, texUV.x), mix(uvAtlas.y, uvAtlas.w, texUV.y));"
"}";


static char *checkedTextureFragShader =
"#version 330\n"
"in vec4 color_frag;\n"
"in vec2 uv_frag;\n"
"in vec3 worldP;\n"
"in vec3 worldPWithScale;\n"
"in vec3 normalWorld;\n"

"uniform sampler2D diffuse;\n"
"layout(location = 0) out vec4 color;"
"layout(location = 1) out vec4 normalOut;"
"layout(location = 2) out vec4 materialOut;"
"layout(location = 3) out vec4 motionOut;"
"layout(location = 4) out vec4 worldPositionOut;"

"void main() {\n"
"    vec4 diffSample = texture(diffuse, uv_frag);\n"
"\n"
"    // Adjust 'checkSize' to change the size of the squares in world units\n"
"    float checkSize = 0.5;\n"
"    vec3 coord = worldPWithScale.xyz / checkSize;\n"
"\n"
"    // Calculate checkers on all 3 axes independently\n"
"    float chX = mod(floor(coord.y) + floor(coord.z), 2.0);\n"
"    float chY = mod(floor(coord.x) + floor(coord.z), 2.0);\n"
"    float chZ = mod(floor(coord.x) + floor(coord.y), 2.0);\n"
"\n"
"    // Blend weights based on the absolute world normal\n"
"    vec3 blendWeights = abs(normalize(normalWorld));\n"
"    blendWeights = pow(blendWeights, vec3(10.0));\n"
"    blendWeights /= (blendWeights.x + blendWeights.y + blendWeights.z);\n"
"\n"
"    // Combine the patterns and sharpen the blend\n"
"    float pattern = chX * blendWeights.x + chY * blendWeights.y + chZ * blendWeights.z;\n"
"    pattern = step(0.5, pattern);\n"
"\n"
"    // Create a two-tone gray checkerboard overlay\n"
"    vec4 checkColor = mix(vec4(0.4, 0.4, 0.4, 1.0), vec4(0.6, 0.6, 0.6, 1.0), pattern);\n"
"\n"
"    // Combine the checker pattern with your texture and vertex color\n"
    "color = vec4((checkColor * diffSample * color_frag).rgb, 1);"
    "normalOut = vec4(normalWorld, 0);"
    "materialOut = vec4(0.0);"
    "motionOut = vec4(0.0);"
    "worldPositionOut = vec4(worldP.x, worldP.y, worldP.z, 1.0);"
"}\n";

static char *quadTextureFragShader =
"#version 330\n"
"in vec4 color_frag;"
"in vec2 uv_frag; "
"in vec3 worldP; "
"uniform sampler2D diffuse;"
"out vec4 color;"

"void main() {"
    "vec4 diffSample = texture(diffuse, uv_frag);"
    "if(diffSample.w == 0) {"
        "discard;"
    "}"
    "color = diffSample*color_frag;"
"}";


static char *atmosphereFragShader =
"#version 330\n"
"in vec2 uv_frag;"
"uniform float time;"
"out vec4 color;"

"float hash(vec2 p) {"
"    return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453123);"
"}"

"float noise(vec2 p) {"
"    vec2 i = floor(p);"
"    vec2 f = fract(p);"
"    float a = hash(i);"
"    float b = hash(i + vec2(1.0, 0.0));"
"    float c = hash(i + vec2(0.0, 1.0));"
"    float d = hash(i + vec2(1.0, 1.0));"
"    vec2 u = f * f * (3.0 - 2.0 * f);"
"    return mix(a, b, u.x) + (c - a) * u.y * (1.0 - u.x) + (d - b) * u.x * u.y;"
"}"

"void main() {"
"    vec2 uv = uv_frag;"

    // 1. Create a moving noise pattern
    "float speed = 2;"
"    float n = noise(uv * 4.0 + vec2(speed * time * 0.1, speed * time * 0.05));"
"    n += noise(uv * 8.0 - vec2(time * 0.05)) * 0.5;"
"    n /= 1.5;" // Normalize

    // 2. Control the "thickness" (0.1 is very subtle, 1.0 is solid)
"    float mask = n * 1.0;"

    // 3. Optional: Fade out towards the top so it doesn't cover everything
"    mask *= (uv.y);"

"    color = vec4(1.0*mask, 1.0*mask, 1.0*mask, mask);"
"}";

static char *quadFragShader =
"#version 330\n"
"in vec4 color_frag;"
"in vec2 uv_frag; "
"out vec4 color;"
"void main() {"
    "color = color_frag;"
"}";

static char *quadFragBlurShader =
"#version 330\n"
"in vec4 color_frag;\n"
"in vec2 uv_frag;\n"
"in vec3 worldP;\n"
"uniform float blurTime;"
"uniform sampler2D diffuse;\n"


"out vec4 color;\n"

"void main() {\n"
    "float blurRadius = blurTime*5.0; // Increase this (e.g., 2.0, 4.0) to make the blur noticeable\n"

"    ivec2 texSize = textureSize(diffuse, 0);\n"
"    // Multiply the base texel size by the radius\n"
"    vec2 texelSize = (1.0 / vec2(texSize)) * blurRadius;\n"
"    \n"
"    vec4 totalColor = vec4(0.0);\n"
"    \n"
"    totalColor += texture(diffuse, uv_frag + vec2(-1.0, -1.0) * texelSize) * (1.0 / 16.0);\n"
"    totalColor += texture(diffuse, uv_frag + vec2( 0.0, -1.0) * texelSize) * (2.0 / 16.0);\n"
"    totalColor += texture(diffuse, uv_frag + vec2( 1.0, -1.0) * texelSize) * (1.0 / 16.0);\n"
"    \n"
"    totalColor += texture(diffuse, uv_frag + vec2(-1.0,  0.0) * texelSize) * (2.0 / 16.0);\n"
"    totalColor += texture(diffuse, uv_frag + vec2( 0.0,  0.0) * texelSize) * (4.0 / 16.0);\n"
"    totalColor += texture(diffuse, uv_frag + vec2( 1.0,  0.0) * texelSize) * (2.0 / 16.0);\n"
"    \n"
"    totalColor += texture(diffuse, uv_frag + vec2(-1.0,  1.0) * texelSize) * (1.0 / 16.0);\n"
"    totalColor += texture(diffuse, uv_frag + vec2( 0.0,  1.0) * texelSize) * (2.0 / 16.0);\n"
"    totalColor += texture(diffuse, uv_frag + vec2( 1.0,  1.0) * texelSize) * (1.0 / 16.0);\n"

"    if (totalColor.a == 0.0) {\n"
"        discard;\n"
"    }\n"
    "float c = mix(1, 0.5, blurTime);"
"    color = totalColor * vec4(c, c, c, 1);\n"
"}";