#version 460
// Adreno 740 HD 2.5D Hand-Drawn Cel-Shaded Sprite Shader
// Samples high-res RGBA transparent atlases with smooth VK_FILTER_LINEAR blending,
// wet-dock mirror reflections, hit-flash white, parry telegraph rim, dash cyan ghosting,
// and Boss Phase 2 molten overheat glow!

layout(location = 0) in vec3 inWorldPos;
layout(location = 1) in mediump vec3 inNormal;
layout(location = 2) in mediump vec2 inUV;
layout(location = 3) in mediump vec4 inColorRough;   // rgb = tint, a = alpha multiplier
layout(location = 4) in mediump vec4 inEmissionMat;  // x = hitFlash, y = telegraph, z = ghostMode, w = phase2Overheat

layout(set = 0, binding = 1) uniform sampler2D uSpriteTex;

layout(location = 0) out mediump vec4 outColor;

void main() {
    vec4 tex = texture(uSpriteTex, vec2(inUV));
    if (tex.a < 0.04) discard;

    vec3 col = tex.rgb * inColorRough.rgb;

    // Neon Dash afterimage cyan ghost tint
    if (inEmissionMat.z > 0.5) {
        float lum = dot(col, vec3(0.299, 0.587, 0.114));
        col = mix(vec3(0.05, 0.72, 1.0), vec3(0.55, 0.98, 1.0), lum);
    }

    // Boss Phase 2 Overheat molten orange-crimson surge
    if (inEmissionMat.w > 0.5) {
        col *= vec3(1.22, 0.92, 0.82);
        float hot = smoothstep(0.55, 0.95, max(tex.r, tex.g));
        col += vec3(0.45, 0.16, 0.04) * hot;
    }

    // Attack Telegraph warning rim/glow (clear visual cue for [L1] Perfect Parry!)
    float tele = clamp(inEmissionMat.y, 0.0, 1.0);
    if (tele > 0.01) {
        col = mix(col, vec3(1.0, 0.28, 0.55), tele * 0.45) + vec3(0.55, 0.12, 0.25) * tele;
    }

    // Hit-flash white on damage impact
    float hit = clamp(inEmissionMat.x, 0.0, 1.0);
    if (hit > 0.01) {
        col = mix(col, vec3(1.0, 0.99, 0.96), hit * 0.85);
    }

    float outA = clamp(tex.a * inColorRough.a, 0.0, 1.0);
    outColor = vec4(col, outA);
}
