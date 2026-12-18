#version 460
// Adreno 740 HD 2.5D Hand-Painted Rainy Harbor Backdrop Shader
// Supports hardware PRE_ROT_90/180/270 UV transform, subtle camera parallax,
// dynamic wet-dock neon puddle flash illumination, and parry screen-flash!

struct PointLight {
    vec4 posRadius;
    vec4 colorIntensity;
};

layout(std140, set = 0, binding = 0) uniform SceneUBO {
    mat4 viewProj;
    mat4 invViewProj;
    vec4 cameraPosAndTime;   // x = camX, y = screenFlash, z = bossPhase2, w = time
    vec4 ambientColor;
    vec4 fogColorAndDensity;
    vec4 dirLightDir;        // w = preRotCode (0=id, 1=90, 2=180, 3=270)
    vec4 dirLightColor;
    vec4 themeParams;
    uvec4 lightCountAndPad;
    PointLight lights[128];
} uScene;

layout(set = 0, binding = 1) uniform sampler2D uBackdropTex;

layout(location = 0) in mediump vec2 inUV;
layout(location = 0) out mediump vec4 outColor;

void main() {
    vec2 uv = vec2(inUV);
    float rot = uScene.dirLightDir.w;
    if (rot > 0.5 && rot < 1.5) {
        uv = vec2(inUV.y, 1.0 - inUV.x);
    } else if (rot > 1.5 && rot < 2.5) {
        uv = vec2(1.0 - inUV.x, 1.0 - inUV.y);
    } else if (rot > 2.5) {
        uv = vec2(1.0 - inUV.y, inUV.x);
    }

    // Subtle horizontal camera parallax across the wide harbor dock (keeps full coverage)
    float parallax = clamp(uScene.cameraPosAndTime.x * 0.0085, -0.055, 0.055);
    vec2 sampleUV = vec2(uv.x * 0.89 + 0.055 + parallax, uv.y);
    vec3 col = texture(uBackdropTex, sampleUV).rgb;

    // Wet dock animated rain-ripple sheen in the lower combat deck (uv.y > 0.68)
    float time = uScene.cameraPosAndTime.w;
    if (uv.y > 0.68) {
        float floorMask = smoothstep(0.68, 0.78, uv.y);
        float ripple = sin(uv.x * 55.0 + time * 4.5) * cos(uv.y * 40.0 - time * 3.2);
        col += vec3(0.03, 0.10, 0.14) * floorMask * max(ripple, 0.0) * 0.45;
    }

    // Dynamic combat flash light tint (parry gold / slash cyan / Boss Phase 2 crimson heat)
    float phase2 = uScene.cameraPosAndTime.z;
    if (phase2 > 0.5) {
        float pulse = 0.5 + 0.5 * sin(time * 6.0);
        col = mix(col, col * vec3(1.18, 0.88, 0.92), 0.35 * pulse);
    }

    // Vignette & brief parry/overdrive impact flash
    float vig = 1.0 - dot(uv - 0.5, uv - 0.5) * 0.32;
    col *= vig;
    float flash = clamp(uScene.cameraPosAndTime.y, 0.0, 0.55);
    col = mix(col, vec3(0.92, 0.98, 1.0), flash * 0.42);

    outColor = vec4(col, 1.0);
}
