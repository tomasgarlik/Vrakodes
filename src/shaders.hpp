// =============================================================================
// SHADERS — LEVEL 0 (albedo only, no lighting)
// =============================================================================
static const char* v_shader_3d_0 =
"#version 330 core\n"
"layout(location=0) in vec3 p; layout(location=2) in vec2 u; out vec2 uv;\n"
"uniform mat4 m,v,pr;\n"
"void main(){uv=u;gl_Position=pr*v*m*vec4(p,1.0);}\n";

static const char* f_shader_3d_0 =
"#version 330 core\n"
"in vec2 uv; out vec4 color; uniform sampler2D texAlbedo;\n"
"void main(){color=texture(texAlbedo,uv);}\n";
// =============================================================================
// SHADERS — LEVEL 1 (VKDR1 / OpenGL 1.x Gouraud + separate specular)
// =============================================================================
static const char* v_shader_3d_1 = R"(
#version 330 core
layout(location=0) in vec3 p;
layout(location=1) in vec3 n;
layout(location=2) in vec2 u;

uniform mat4 m, v, pr;
uniform vec3 lpos;
uniform vec3 camPos;
uniform vec3 matSpecular; // other_specular pro mapu, metal_specular pro auta

out vec2 uv;
out vec3 vPrimary;
out vec3 vSpecular;

void main() {
    vec4 worldPos = m * vec4(p, 1.0);
    gl_Position = pr * v * worldPos;
    uv = u;

    vec3 N = normalize(n);
    vec3 L = normalize(lpos - worldPos.xyz);
    vec3 V = normalize(camPos - worldPos.xyz);
    vec3 H = normalize(L + V);

    float NdotL = max(dot(N, L), 0.0);

    // OpenGL 1.x: scene ambient (0.2) + LIGHT0 ambient (0.2) + LIGHT0 diffuse (1.0)
    float primary = min(0.4 + NdotL, 1.0);
    vPrimary = vec3(primary);

    // Blinn-Phong specular s GL_SHININESS = 70.0
    float spec = (NdotL > 0.0) ? pow(max(dot(N, H), 0.0), 70.0) : 0.0;
    vSpecular = min(matSpecular * spec, vec3(1.0));
}
)";

static const char* f_shader_3d_1 = R"(
#version 330 core
in vec2 uv;
in vec3 vPrimary;
in vec3 vSpecular;

uniform sampler2D texAlbedo;
out vec4 color;

void main() {
    // 0.5 odpovídá GL_TEXTURE_LOD_BIAS = 0.5f z VKDR1
    vec4 texColor = texture(texAlbedo, uv, 0.5);
    if (texColor.a < 0.99) discard;

    // GL_SEPARATE_SPECULAR_COLOR: odlesk se přičítá až po textuře
    vec3 finalRGB = clamp(texColor.rgb * vPrimary + vSpecular, 0.0, 1.0);
    color = vec4(finalRGB, texColor.a);
}
)";
// =============================================================================
// SHADERS — LEVEL 2 VERTEX (shared by both level-2 fragment shaders)
// =============================================================================
static const char* v_shader_3d_2_tmpl = R"(
#version 330 core
layout(location=0) in vec3 p;
layout(location=1) in vec3 n;
layout(location=2) in vec2 u;
uniform mat4 m,v,pr;
%%SHADOW_VERT_UNIFORMS%%
out vec2 uv; out vec3 fragPos; out vec3 normal;
%%SHADOW_VERT_OUTS%%
void main(){
    vec4 worldPos=m*vec4(p,1.0);
    gl_Position=pr*v*worldPos;
    uv=u; fragPos=worldPos.xyz; normal=n;
    %%SHADOW_VERT_MAIN%%
}
)";

// =============================================================================
// SHADERS — LEVEL 2 MAP (Phong + shadows, NO skybox reflections)
// Used for static map geometry.
// =============================================================================
static const char* f_shader_3d_2_map_tmpl = R"(
#version 330 core
in vec2 uv; in vec3 fragPos; in vec3 normal;
%%SHADOW_FRAG_INS%%
uniform sampler2D texAlbedo;
%%SHADOW_FRAG_UNIFORMS%%
uniform vec3 lpos,camPos;
uniform float ambientStrength;
out vec4 color;

%%SHADOW_FUNC%%

void main(){
    vec4 texColor = texture(texAlbedo, uv);
    vec3 albedo = texColor.rgb;
    float alpha = texColor.a;
    if(alpha < 0.99) discard;

    vec3 N = normalize(normal);
    vec3 L = normalize(lpos - fragPos);

    float diff = max(dot(N, L), 0.0);

    float shadow = calculateShadow(%%SHADOW_CALL_ARGS%%, N, L);

    vec3 ambient = albedo * ambientStrength;
    vec3 lighting = ambient + (albedo * diff * 0.7) * shadow;

    color = vec4(lighting, alpha);
}
)";

// =============================================================================
// SHADERS — LEVEL 2 CAR (Phong + shadows + skybox reflections)
// Used for car geometry only.
// =============================================================================
static const char* f_shader_3d_2_car_tmpl = R"(
#version 330 core
in vec2 uv; in vec3 fragPos; in vec3 normal;
%%SHADOW_FRAG_INS%%
uniform sampler2D texAlbedo;
uniform sampler2D texRoughness;
uniform sampler2D texSkybox;
%%SHADOW_FRAG_UNIFORMS%%
uniform vec3 lpos,camPos;
uniform float ambientStrength;
out vec4 color;

%%SHADOW_FUNC%%

void main(){
    vec4 texColor = texture(texAlbedo, uv);
    vec3 albedo = texColor.rgb;
    float alpha = texColor.a;
    if(alpha < 0.01) discard;

    float roughness = texture(texRoughness, uv).r;
    vec3 N = normalize(normal);
    vec3 V = normalize(camPos - fragPos);
    vec3 L = normalize(lpos - fragPos);
    vec3 R = reflect(-V, N);

    float diff = max(dot(N, L), 0.0);

    vec2 skyUV = vec2(atan(R.z, R.x) / 6.2831 + 0.5, acos(clamp(R.y, -1.0, 1.0)) / 3.1415);
    vec3 reflection = texture(texSkybox, skyUV).rgb;

    if(roughness > 0.05) {
        vec3 blurredRef = texture(texSkybox, skyUV + vec2(0.01 * roughness)).rgb;
        blurredRef += texture(texSkybox, skyUV - vec2(0.01 * roughness)).rgb;
        reflection = mix(reflection, blurredRef * 0.5, roughness);
    }

    float specExp = mix(128.0, 2.0, roughness);
    float spec = pow(max(dot(V, reflect(-L, N)), 0.0), specExp);
    if (roughness >= 0.8) spec = 0.0;

    float shadow = calculateShadow(%%SHADOW_CALL_ARGS%%, N, L);

    vec3 ambient = albedo * ambientStrength + (reflection * (1.0 - roughness) * 0.2);
    vec3 lighting = ambient + (albedo * diff * 0.7 + vec3(spec * 0.5)) * shadow;

    color = vec4(lighting, alpha);
}
)";



// =============================================================================
// SHADERS — POST PROCESS
// =============================================================================
static const char* post_process_shader = R"(
#version 330 core
in vec2 uv;
uniform sampler2D hdrBuffer;
uniform float exposure;
out vec4 color;

vec3 aces_tonemap(vec3 x) {
    float a = 2.51;
    float b = 0.03;
    float c = 2.43;
    float d = 0.59;
    float e = 0.14;
    return clamp((x*(a*x+b))/(x*(c*x+d)+e), 0.0, 1.0);
}

void main() {
    vec3 hdr = texture(hdrBuffer, uv).rgb;
    color = vec4(aces_tonemap(hdr * exposure), 1.0);
}
)";
static const char* effect_post_process_shader = R"(
#version 330 core
in vec2 uv;
out vec4 FragColor;

uniform sampler2D hdrBuffer;
uniform sampler2D depthBuffer;
uniform float exposure;
uniform float time;

// Pohyb, zkreslení a stopy
uniform float swayAmp;
uniform float doubleVision;
uniform float jitterAmp;
uniform float lensWarp;
uniform float frameAlpha;

// Oční vady
uniform float nearPlane;
uniform float farPlane;
uniform float myopia;
uniform float hyperopia;
uniform float astigmatism;
uniform float astigmatismAngle;

// Barvy a překryvy
uniform mat3 colorMatrix;
uniform float waveAmp;
uniform float tunnelVignette;
uniform float eyelidClose;
uniform float grainAmp;

vec3 aces_tonemap(vec3 x) {
    float a = 2.51;
    float b = 0.03;
    float c = 2.43;
    float d = 0.59;
    float e = 0.14;
    return clamp((x*(a*x+b))/(x*(c*x+d)+e), 0.0, 1.0);
}

float getDistanceMeters(vec2 texUV) {
    float z = texture(depthBuffer, texUV).r * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane) / (farPlane + nearPlane - z * (farPlane - nearPlane));
}

vec3 hueShift(vec3 col, float angle) {
    const vec3 k = vec3(0.57735, 0.57735, 0.57735);
    float cosA = cos(angle);
    return col * cosA + cross(k, col) * sin(angle) + k * dot(k, col) * (1.0 - cosA);
}

vec3 sampleSceneHDR(vec2 sampleUv) {
    if (myopia <= 0.001 && hyperopia <= 0.001 && astigmatism <= 0.001) {
        return texture(hdrBuffer, sampleUv).rgb;
    }

    float dist = getDistanceMeters(sampleUv);
    float blurNear = clamp((2.5 - dist) / 2.5, 0.0, 1.0) * hyperopia;
    float blurFar  = clamp((dist - 3.0) / 35.0, 0.0, 1.0) * myopia;
    float radius   = (blurNear + blurFar) * 0.015;

    float stretchX = radius + astigmatism * 0.018;
    float stretchY = radius;

    if (stretchX + stretchY <= 0.0005) {
        return texture(hdrBuffer, sampleUv).rgb;
    }

    float c = cos(astigmatismAngle);
    float s = sin(astigmatismAngle);
    mat2 rot = mat2(c, -s, s, c);

    vec3 sum = texture(hdrBuffer, sampleUv).rgb;
    for (int i = 0; i < 8; i++) {
        float a = float(i) * 0.785398;
        vec2 offset = vec2(cos(a) * stretchX, sin(a) * stretchY);
        sum += texture(hdrBuffer, clamp(sampleUv + rot * offset, 0.001, 0.999)).rgb;
    }
    return sum / 9.0;
}

void main() {
    vec2 baseUv = uv;

    // 1A. Zkreslení perspektivy (rybí oko u THC / prohnutí hloubky u ketaminu)
    if (abs(lensWarp) > 0.001) {
        vec2 c = baseUv - 0.5;
        float r2 = dot(c, c);
        baseUv = clamp(0.5 + c * (1.0 + lensWarp * r2), 0.002, 0.998);
    }

    // 1B. Vysokofrekvenční mikrotřes (stimulanty / delirogeny)
    if (jitterAmp > 0.001) {
        vec2 jitter = vec2(
            sin(time * 47.0) + cos(time * 71.0),
            cos(time * 53.0) - sin(time * 67.0)
        ) * (0.0025 * jitterAmp);
        baseUv = clamp(baseUv + jitter, 0.002, 0.998);
    }

    // 1C. Pomalé bimbání a vlnění obrazu (alkohol / THC)
    if (swayAmp > 0.001) {
        float sw = clamp(swayAmp, 0.0, 1.5);
        float swayAngle = (sin(time * 0.65) * 0.14 + sin(time * 0.37) * 0.06) * sw;
        vec2 swayShift  = vec2(sin(time * 0.65) * 0.025, abs(sin(time * 0.65)) * 0.015) * sw;

        float zoom = 1.0 - 0.14 * clamp(sw, 0.0, 1.2);
        vec2 p = (baseUv - 0.5) * zoom;

        float cs = cos(swayAngle);
        float sn = sin(swayAngle);
        vec2 tiltedUv = vec2(p.x * cs - p.y * sn, p.x * sn + p.y * cs) + 0.5 + swayShift;

        vec2 wave = vec2(
            sin(tiltedUv.y * 5.0 + time * 2.4) + 0.5 * cos(tiltedUv.x * 3.2 - time * 1.9),
            cos(tiltedUv.x * 4.5 + time * 2.1) + 0.5 * sin(tiltedUv.y * 3.5 + time * 1.7)
        ) * (0.011 * sw);

        baseUv = clamp(tiltedUv + wave, 0.002, 0.998);
    }

    // 2. Čtení scény (oční vady + případné dvojité vidění u alkoholu)
    vec3 hdr;
    float dv = clamp(doubleVision, 0.0, 1.5);
    float dvNorm = clamp(dv, 0.0, 1.0);

    if (dv <= 0.001) {
        hdr = sampleSceneHDR(baseUv);
    } else {
        vec2 ghostOffset = vec2(sin(time * 1.6) * 0.020, cos(time * 1.2) * 0.009) * dv;
        float blur = 0.0035 * dv;
        vec2 uvA = clamp(baseUv + ghostOffset, 0.002, 0.998);
        vec2 uvB = clamp(baseUv - ghostOffset * 0.75, 0.002, 0.998);

        if (myopia <= 0.001 && hyperopia <= 0.001 && astigmatism <= 0.001) {
            vec3 s1 = texture(hdrBuffer, clamp(uvA + vec2( blur,  blur * 0.5), 0.001, 0.999)).rgb;
            vec3 s2 = texture(hdrBuffer, clamp(uvA - vec2( blur,  blur * 0.5), 0.001, 0.999)).rgb;
            vec3 s3 = texture(hdrBuffer, clamp(uvB + vec2(-blur,  blur * 0.5), 0.001, 0.999)).rgb;
            vec3 s4 = texture(hdrBuffer, clamp(uvB - vec2(-blur,  blur * 0.5), 0.001, 0.999)).rgb;

            vec3 mainCol  = vec3(s1.r, (s1.g + s2.g) * 0.5, s2.b);
            vec3 ghostCol = (s3 + s4) * 0.5;
            hdr = mix(mainCol, ghostCol, 0.45 * dvNorm);
        } else {
            vec3 cR = sampleSceneHDR(clamp(uvA + vec2( blur,  blur * 0.5), 0.001, 0.999));
            vec3 cB = sampleSceneHDR(clamp(uvA - vec2( blur,  blur * 0.5), 0.001, 0.999));
            vec3 mainCol  = vec3(cR.r, (cR.g + cB.g) * 0.5, cB.b);
            vec3 ghostCol = sampleSceneHDR(uvB);
            hdr = mix(mainCol, ghostCol, 0.45 * dvNorm);
        }

        // Vyblednutí barev u alkoholu
        float luma = dot(hdr, vec3(0.299, 0.587, 0.114));
        hdr = mix(hdr, vec3(luma), 0.72 * dvNorm);
    }

    // 3. ACES tonemapping
    vec3 mapped = aces_tonemap(hdr * exposure);

    // 4. LSD duhové vlny (opravená amplituda nezávislá na délce běhu hry) + matice barev
    if (waveAmp > 0.001) {
        float luma = dot(mapped, vec3(0.299, 0.587, 0.114));
        float wavePattern = sin(time * 1.8 + baseUv.x * 5.0 + luma * 4.0)
                          + cos(time * 1.3 - baseUv.y * 5.0);
        float angle = waveAmp * 3.14159 * wavePattern;
        mapped = hueShift(mapped, angle);
    }
    mapped = mapped * colorMatrix;

    // 5A. Šum a periferní stíny (delirogeny / horečka)
    if (grainAmp > 0.001) {
        float noise = fract(sin(dot(uv * (fract(time) + 1.0), vec2(12.9898, 78.233))) * 43758.5453);
        mapped += (noise - 0.5) * 0.25 * grainAmp;

        float flicker = smoothstep(0.65, 1.0, sin(time * 7.3) * cos(time * 3.1)) * grainAmp;
        float edgeDist = length(uv - 0.5);
        mapped *= 1.0 - flicker * smoothstep(0.18, 0.55, edgeDist) * 0.85;
    }

    // 5B. Pulzující viněta alkoholu + tunelové vidění stimulantů
    if (dvNorm > 0.001 || tunnelVignette > 0.001) {
        vec2 centered = uv - 0.5;
        float dist = dot(centered, centered);

        if (dvNorm > 0.001) {
            float vigPulse = 1.35 + 0.35 * sin(time * 1.2);
            float vigAlc = 1.0 - smoothstep(0.12, 0.52, dist * vigPulse * dvNorm);
            mapped *= mix(1.0, vigAlc, 0.85 * dvNorm);
        }
        if (tunnelVignette > 0.001) {
            float vigStim = 1.0 - smoothstep(0.05, 0.34, dist * (0.6 + 1.4 * tunnelVignette));
            mapped *= mix(1.0, vigStim, clamp(tunnelVignette, 0.0, 1.0));
        }
    }

    // 5C. Zavírající se víčka / mikrospánky (opiáty / tlumivé léky / únava)
    if (eyelidClose > 0.001) {
        float blinkWave = pow(max(0.0, sin(time * 1.1 + sin(time * 0.4) * 1.5)), 6.0);
        float lidHeight = clamp(eyelidClose * 0.32 + eyelidClose * blinkWave * 0.82, 0.0, 1.15);
        float distY = abs(uv.y - 0.5) * 2.0;
        float eyelidMask = 1.0 - smoothstep(1.0 - lidHeight - 0.12, 1.0 - lidHeight + 0.02, distY);
        mapped *= eyelidMask;
    }

    FragColor = vec4(clamp(mapped, 0.0, 1.0), frameAlpha);
}
)";
// =============================================================================
// SHADERS — DEPTH / HUD / SKYBOX / QUAD
// =============================================================================
static const char* v_shader_depth =
"#version 330 core\n"
"layout(location=0) in vec3 p;\n"
"uniform mat4 lightSpaceMatrix,m;\n"
"void main(){gl_Position=lightSpaceMatrix*m*vec4(p,1.0);}\n";
static const char* f_shader_depth =
"#version 330 core\nvoid main(){}\n";

static const char* v_shader_hud =
"#version 330 core\n"
"layout(location=0) in vec2 p;layout(location=1) in vec2 u;out vec2 uv;\n"
"void main(){uv=u;gl_Position=vec4(p,0.0,1.0);}";
static const char* f_shader_hud =
"#version 330 core\n"
"in vec2 uv;out vec4 color;uniform sampler2D tex;\n"
"void main(){color=texture(tex,uv);if(color.a<0.1)discard;}";

static const char* v_shader_skybox = R"(

#version 330 core

// layout(location=0) in vec3 p;layout(location=1) in vec2 u;out vec2 uv;uniform mat4 vp;
// void main(){uv=u;gl_Position=vp*vec4(p,1.0);}

layout(location=0) in vec2 p;
out vec2 screenPos;
void main() {
    screenPos = p;
    gl_Position = vec4(p, 1.0, 1.0); // depth = 1.0, renders behind everything
}

)";

static const char* f_shader_skybox = R"(
#version 330 core
// in vec2 uv;out vec4 color;uniform sampler2D tex;
// void main(){color=texture(tex,uv);}

in vec2 screenPos;
uniform sampler2D texSkybox;
uniform mat4 invVP;
out vec4 color;

void main() {
    vec4 dir = invVP * vec4(screenPos, 1.0, 1.0);
    vec3 d = normalize(dir.xyz);
    vec2 uv = vec2(atan(d.z, d.x) / 6.2831 + 0.5, acos(clamp(d.y, -1.0, 1.0)) / 3.1415);
    uv.x = fract(uv.x);  // <-- this
    color = texture(texSkybox, uv);
}

)";

static const char* v_shader_quad =
"#version 330 core\n"
"layout(location=0) in vec2 p; layout(location=1) in vec2 u; out vec2 uv;\n"
"void main(){uv=u;gl_Position=vec4(p,0.0,1.0);}\n";

static const char* v_shader_debug = R"(
#version 330 core
layout(location=0) in vec3 pos;
layout(location=1) in vec3 norm;
uniform mat4 mvp;
uniform mat4 model;
out vec3 n;
out vec3 fp;
void main(){
    fp = vec3(model * vec4(pos,1.0));
    n = normalize(mat3(transpose(inverse(model))) * norm);
    gl_Position = mvp * vec4(pos,1.0);
}
)";

static const char* f_shader_debug = R"(
#version 330 core
in vec3 n; in vec3 fp;
uniform vec3 col;
uniform vec3 lpos;
out vec4 o;
void main(){
    float d = max(dot(normalize(n), normalize(lpos-fp)), 0.0);
    o = vec4(col * (0.3 + 0.7*d), 1.0);
}
)";











static const char* f_shader_car_tech = R"(
#version 330 core
in vec3 vNormal;
in vec3 vLocalPosition;
in vec3 vWorldPosition;
in vec2 vUv;
in float vStrain;

uniform vec3 uBaseColor = vec3(0.10, 0.12, 0.15);
uniform vec3 uGridColor = vec3(0.0, 0.75, 0.9);
uniform vec3 uEdgeColor = vec3(0.8, 0.9, 1.0);
uniform float uGridScale = 8.0;

out vec4 FragColor;

void main() {
    // 1. Matný osvit
    vec3 lightDir = normalize(vec3(0.4, 0.8, 0.6));
    float NdotL = max(dot(vNormal, lightDir), 0.0);
    vec3 baseTech = uBaseColor * (0.25 + 0.75 * NdotL);

    // 2. CAD Mřížka
    vec3 grid = abs(fract(vLocalPosition * uGridScale - 0.5) - 0.5) / fwidth(vLocalPosition * uGridScale);
    float linePattern = min(min(grid.x, grid.y), grid.z);
    float gridMask = 1.0 - min(linePattern, 1.0);

    // 3. Telemetrický sken

    // 4. CAD Outline
    vec3 viewDir = vec3(0.0, 0.0, 1.0);
    float edgeFactor = pow(1.0 - max(dot(vNormal, viewDir), 0.0), 2.5);

    vec3 finalColor = baseTech;
    finalColor = mix(finalColor, uGridColor, gridMask * 0.35);
    finalColor += uGridColor * 0.25;
    finalColor += uEdgeColor * edgeFactor * 0.4;

    vec3 strainColor = mix(vec3(0.05, 0.2, 1.0), vec3(1.0, 0.05, 0.0), vStrain);
    float strainMask = smoothstep(0.02, 0.2, vStrain) * 0.9;
    finalColor = mix(finalColor, strainColor, strainMask);

    FragColor = vec4(finalColor, 1.0);
}
)";

static const char* v_shader_car_tech = R"(
#version 330 core
layout(location=0) in vec3 p;
layout(location=1) in vec3 n;
layout(location=2) in vec2 u;
layout(location=3) in float aStrain;

uniform mat4 m, v, pr;

out vec3 vNormal;
out vec3 vLocalPosition;
out vec3 vWorldPosition;
out vec2 vUv;
out float vStrain;

void main() {
    vUv = u;
    vStrain = aStrain;
    vNormal = normalize(mat3(m) * n); // Rychlá rotace normály bez inverse()
    vLocalPosition = p;
    vec4 worldPos = m * vec4(p, 1.0);
    vWorldPosition = worldPos.xyz;
    gl_Position = pr * v * worldPos;
}
)";

static const char* v_shader_map_tech = R"(
#version 330 core
layout(location=0) in vec3 p;
layout(location=1) in vec3 n;
layout(location=2) in vec2 u;

uniform mat4 m, v, pr;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vUv;

void main() {
    vUv = u;
    vNormal = normalize(mat3(m) * n); // Rychlá rotace normály bez inverse()
    vec4 worldPos = m * vec4(p, 1.0);
    vWorldPosition = worldPos.xyz;
    gl_Position = pr * v * worldPos;
}
)";

static const char* f_shader_map_tech = R"(
#version 330 core
in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vUv;

uniform float uContourInterval = 0.5;
uniform float uGridScale = 1.0;
uniform float uMajorGridScale = 5.0;

uniform vec3 uBgColor = vec3(0.05, 0.08, 0.12);
uniform vec3 uHighColor = vec3(0.12, 0.18, 0.25);
uniform vec3 uContourColor = vec3(0.0, 0.95, 0.45);
uniform vec3 uGridColor = vec3(0.18, 0.28, 0.38);
uniform vec3 uMajorGridColor = vec3(0.30, 0.48, 0.62);

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);

    // 1. Hillshading
    vec3 lightDir = normalize(vec3(0.4, 0.8, 0.3));
    float NdotL = max(dot(N, lightDir), 0.0);

    float heightFactor = clamp(vWorldPosition.y * 0.04 + 0.25, 0.0, 1.0);
    vec3 baseTech = mix(uBgColor, uHighColor, heightFactor);
    vec3 terrainBase = baseTech * (0.4 + 0.6 * NdotL);

    // 2. 1m Mřížka (bezpečné dělení max)
    vec2 grid1mUV = vWorldPosition.xz / uGridScale;
    vec2 grid1mGrad = abs(fract(grid1mUV - 0.5) - 0.5) / max(fwidth(grid1mUV), vec2(0.0001));
    float line1m = 1.0 - min(min(grid1mGrad.x, grid1mGrad.y), 1.0);

    // 3. 5m Mřížka (bezpečné dělení max)
    vec2 grid5mUV = vWorldPosition.xz / uMajorGridScale;
    vec2 grid5mGrad = abs(fract(grid5mUV - 0.5) - 0.5) / max(fwidth(grid5mUV), vec2(0.0001));
    float line5m = 1.0 - min(min(grid5mGrad.x, grid5mGrad.y), 1.0);

    // 4. Vrstevnice (bezpečné dělení max)
    float height = vWorldPosition.y-0.05;
    float hStep = height / uContourInterval;
    float contour = abs(fract(hStep - 0.5) - 0.5) / max(fwidth(hStep), 0.0001);
    float minorLines = 1.0 - min(contour, 1.0);

    float hMajorStep = hStep / 5.0;
    float majorContour = abs(fract(hMajorStep - 0.5) - 0.5) / max(fwidth(hMajorStep), 0.0001);
    float majorLines = 1.0 - min(majorContour, 1.0);

    // Skladba
    vec3 finalMap = terrainBase;
    finalMap = mix(finalMap, uGridColor, line1m * 0.45);
    finalMap = mix(finalMap, uMajorGridColor, line5m * 0.80);
    finalMap = mix(finalMap, uContourColor * 0.7, minorLines * 0.55);
    finalMap = mix(finalMap, uContourColor * 1.4, majorLines * 0.95);

    FragColor = vec4(finalMap, 1.0);
}
)";