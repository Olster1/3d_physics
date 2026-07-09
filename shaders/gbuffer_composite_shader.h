
static char *compositeTextureVertexShader =
"#version 330\n"
//per vertex variables
"in vec3 vertex;"
"in vec3 normal;"
"in vec2 texUV;	"

//per instanced variables
"in mat4 M;"
"in vec4 uvAtlas;"
"in vec4 color;"

//outgoing variables
"out vec4 color_frag;"
"out vec2 uv_frag;"

"void main() {"
    "gl_Position = M * vec4((vertex), 1);"
    "color_frag = color;"
    "uv_frag = vec2(texUV.x, -1*texUV.y);"
"}";


static char *compositeTextureFragShader =
"#version 330\n"
"in vec4 color_frag;"
"in vec2 uv_frag; "
"uniform sampler2D diffuse;"
"uniform sampler2D normal;"
"uniform sampler2D material;"
"uniform sampler2D motion;"
"uniform sampler2D worldPosition;"
"uniform sampler2D hyperbolicDepth;"
"uniform float healthNormalized;"
"out vec4 color;"
// "vec3 sunAngle = vec3(0, -1, 0);"
"vec3 sunAngle = vec3(0.17364817766, 0.98480775301, 0);"

"struct Light {"
    "vec3 worldP;"
    "vec3 color;"
"};"

"uniform float darknessValue;"
"uniform int lightCount;"
"uniform Light lights[64];"
"float maxLightDist = 3;"
"float lightContribution = 0.4f;"

"void main() {"
    "float depth = texture(hyperbolicDepth, uv_frag).r;"
    "vec3 worldP = texture(worldPosition, uv_frag).rgb;"
    "depth = pow(depth, 20.0); "
    "vec4 albedo = texture(diffuse, uv_frag);"
    "vec3 worldNormal = texture(normal, uv_frag).xyz;"
    "float mixValue = max(dot(worldNormal, sunAngle), 0.4);"
    "vec3 mappedColor = (worldNormal.xyz + vec3(1.0)) * 0.5;"
    "vec4 color1 = vec4(mappedColor, 1);"
    // "vec4 color1 = vec4(depth, depth, depth, 1);"

    "float shadowValue = 1;"

    // "vec4 lightValue = vec4(darknessValue, darknessValue, darknessValue, 1);"
    // "for(int i = 0; i < lightCount; i++) {"
    //     "Light l = lights[i];"
    //     "float scalar = 1.0 - clamp(length(worldP - l.worldP) / maxLightDist, 0, 1);"

    //     "scalar = mix(0, lightContribution, scalar);"

    //     "lightValue.rgb += scalar * l.color;"
    // "}"

    "float grey = dot(albedo.rgb, vec3(0.2126, 0.7152, 0.0722));"
    "vec4 greyScale = vec4(grey, grey, grey, albedo.w);"

    // "color = color1;"
    "color = vec4((mixValue*albedo).rgb, 1);"
    // "color = vec4(mixValue, mixValue, mixValue, albedo.a);"
"}";


