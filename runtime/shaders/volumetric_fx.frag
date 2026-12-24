#version 460
// Depth-Tested 3D Volumetric Optical VFX Shader:
// shape 0: 3D plasma slash ribbon / laser beam / lightning column
// shape 1: expanding golden Perfect Parry shockwave ring
// shape 2: glowing floating pickup orb (Med-Cell / Battery)
// shape 3: 3D Volumetric Streetlamp Rain-Cone Light Beam
// shape 4: 3D Translucent Holographic Energy Riot Shield (hex shimmer + rim!)
// shape 6: Procedural Turbulent Mario-Kart Jet Afterburner Flame (blackbody + Fresnel soft edge!)
// shape 7: Silky Continuous Aerodynamic Speed Ribbon (smooth Gaussian core + speed flow!)
// shape 8: Translucent Fresnel Mach Condensation Vapor (delicate aerodynamic shock dome / ring!)
// shape 9: Soft Glowing Spark / Tapered Wind-Wisp Sprite (zero hard quad edges!)

struct PointLight {
    vec4 posRadius;
    vec4 colorIntensity;
};

layout(std140, set = 0, binding = 0) uniform SceneUBO {
    mat4 viewProj;
    mat4 invViewProj;
    vec4 cameraPosAndTime;
    vec4 ambientColor;
    vec4 fogColorAndDensity;
    vec4 dirLightDir;
    vec4 dirLightColor;
    vec4 themeParams;
    uvec4 lightCountAndPad;
    PointLight lights[128];
} uScene;

layout(location = 0) in vec3 inWorldPos;
layout(location = 1) in mediump vec3 inNormal;
layout(location = 2) in mediump vec2 inUV;
layout(location = 3) in mediump vec4 inColorRough;
layout(location = 4) in mediump vec4 inEmissionMat;

layout(location = 0) out mediump vec4 outColor;

float vhash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453123);
}

float vnoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = vhash(i);
    float b = vhash(i + vec2(1.0, 0.0));
    float c = vhash(i + vec2(0.0, 1.0));
    float d = vhash(i + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float vfbm(vec2 p) {
    float v = 0.0;
    v += 0.58 * vnoise(p);
    v += 0.28 * vnoise(p * 2.13 + vec2(3.7, 1.9));
    v += 0.14 * vnoise(p * 4.27 - vec2(1.3, 5.1));
    return v;
}

void main() {
    vec2 uv = vec2(inUV);
    float shape = inEmissionMat.x;
    vec3 col = inColorRough.rgb;
    float alpha = inColorRough.a;
    float time = uScene.cameraPosAndTime.w;

    if (shape < 0.5) {
        // 3D Plasma Slash Arc / Laser Beam / Lightning Strike
        float dist = abs(uv.y - 0.5) * 2.0;
        float core = exp(-dist * dist * 12.0);
        float halo = exp(-dist * dist * 2.8) * 0.55;
        float ends = smoothstep(0.0, 0.08, uv.x) * smoothstep(1.0, 0.92, uv.x);
        float i = (core + halo) * ends;
        col = mix(col, vec3(1.0), clamp(i * 0.55, 0.0, 0.78)) * i * 1.65;
        alpha = clamp(i * alpha, 0.0, 1.0);
    } else if (shape < 1.5) {
        // Expanding Golden Parry Shockwave Ring
        float d = length(uv - 0.5) * 2.0;
        float ring = exp(-pow((d - 0.78) * 10.0, 2.0));
        float burst = exp(-d * d * 6.5) * 0.45;
        float i = ring + burst;
        col = mix(col, vec3(1.0), clamp(i * 0.5, 0.0, 0.75)) * i * 1.55;
        alpha = clamp(i * alpha, 0.0, 1.0);
    } else if (shape < 2.5) {
        // Floating Glowing Pickup Orb
        float d = length(uv - 0.5) * 2.0;
        float i = smoothstep(0.58, 0.14, d) + exp(-d * d * 3.0) * 0.65;
        col = mix(col, vec3(1.0), clamp(i * 0.5, 0.0, 0.75)) * i * 1.4;
        alpha = clamp(i * alpha, 0.0, 1.0);
    } else if (shape < 3.5) {
        // 3D Volumetric Streetlamp Light Cone (soft vertical attenuation)
        float vFade = pow(1.0 - clamp(uv.y, 0.0, 1.0), 1.45) * smoothstep(0.0, 0.12, uv.y);
        col = col * 1.35;
        alpha = clamp(vFade * alpha, 0.0, 0.42);
    } else if (shape < 5.5) {
        // 3D Translucent Holographic Energy Riot Shield with glowing edge & scanlines
        float edge = min(min(uv.x, 1.0 - uv.x), min(uv.y, 1.0 - uv.y));
        float border = smoothstep(0.14, 0.0, edge);
        float scan = 0.78 + 0.22 * sin(uv.y * 42.0);
        col = mix(col * scan, vec3(1.0, 0.92, 0.65), border * 0.75) * 1.35;
        alpha = clamp(alpha * 0.65 + border * 0.45, 0.0, 0.92);
    } else if (shape < 6.5) {
        // === SHAPE 6: RADIANT CANDY-STARLIGHT TURBULENT JET AFTERBURNER FLAME ===
        // uv.y = 0 at nozzle exit -> 1 at flame tip; uv.x = 0..1 seamless around circumference
        vec3 N = normalize(inNormal);
        vec3 V = normalize(uScene.cameraPosAndTime.xyz - inWorldPos);
        float facing = clamp(abs(dot(N, V)), 0.0, 1.0);
        // Seamless radial noise scrolling rapidly backward along the plume
        float ang = uv.x * 6.2831853;
        vec2 flowUV = vec2(cos(ang) * 1.65 + sin(ang) * 0.85, uv.y * 5.0 - time * 24.0);
        float turb = vfbm(flowUV);
        // Organic turbulent tongues dissolving the tail cleanly (zero hard plastic cone!)
        float tipMask = smoothstep(1.0, 0.20, uv.y + (turb - 0.48) * 0.40);
        float baseMask = smoothstep(0.0, 0.06, uv.y);
        float edgeSoft = pow(facing, 0.56);
        // Sparkling Mach-diamond energy pulses inside the jet core
        float machDiamonds = pow(max(0.0, sin(uv.y * 20.0 - time * 14.0)), 4.0) * (1.0 - uv.y) * 0.42;
        float heat = clamp((1.0 - uv.y * 0.86) + (turb - 0.5) * 0.26 + machDiamonds, 0.0, 1.0);
        // Analogous luminous candy-starlight gradient (ZERO dark brown/gray/black soot!)
        // mode=0: Pearl-White -> Sunny Honey-Gold -> Juicy Sakura-Strawberry Pink
        // mode=1: Pearl-White -> Sparkling Sky-Aqua -> Dreamy Cotton-Candy Lavender-Pink
        vec3 hotCore = vec3(1.00, 1.00, 0.96);
        vec3 midCol  = max(col, vec3(0.42));
        vec3 tailCol = mix(vec3(1.00, 0.46, 0.74), vec3(0.86, 0.56, 1.00), clamp(inEmissionMat.y, 0.0, 1.0));
        vec3 flameRGB = mix(tailCol, midCol, smoothstep(0.08, 0.56, heat));
        flameRGB = mix(flameRGB, hotCore, smoothstep(0.58, 0.94, heat) * (0.50 + 0.50 * facing));
        // Guarantee luminous pastel brightness so daytime alpha-blending NEVER looks like black smoke!
        flameRGB = max(flameRGB, vec3(0.52, 0.40, 0.56));
        float finalA = clamp(tipMask * baseMask * edgeSoft * (0.76 + 0.30 * turb) * alpha, 0.0, 0.92);
        col = flameRGB;
        alpha = finalA;
    } else if (shape < 7.5) {
        // === SHAPE 7: SILKY LUMINOUS CANDY AERODYNAMIC SPEED RIBBON ===
        // uv.x = 0 (tail) .. 1 (nozzle/kart), uv.y = 0..1 across width
        float d = abs(uv.y - 0.5) * 2.0;
        float body = exp(-d * d * 4.2);
        float core = exp(-d * d * 18.0);
        float flow = 0.78 + 0.22 * vnoise(vec2(uv.x * 14.0 - time * 26.0, uv.y * 3.0));
        float lenFade = pow(clamp(uv.x, 0.0, 1.0), 1.30) * smoothstep(1.0, 0.90, uv.x);
        vec3 ribCol = mix(max(col, vec3(0.48)), vec3(1.00, 0.99, 0.96), core * 0.76);
        col = clamp(ribCol * (0.96 + 0.14 * flow), 0.0, 1.0);
        alpha = clamp(body * lenFade * flow * alpha, 0.0, 0.82);
    } else if (shape < 8.5) {
        // === SHAPE 8: TRANSLUCENT IRIDESCENT CLOUD-CRYSTAL MACH VAPOR ===
        vec3 N = normalize(inNormal);
        vec3 V = normalize(uScene.cameraPosAndTime.xyz - inWorldPos);
        float ndv = abs(dot(N, V));
        float fres = pow(1.0 - clamp(ndv, 0.0, 1.0), 1.65);
        float ang = uv.x * 6.2831853;
        float wisp = 0.58 + 0.42 * vnoise(vec2(cos(ang) * 2.4 + time * 4.0, uv.y * 4.5 - time * 18.0));
        float vFade = smoothstep(0.0, 0.22, uv.y) * smoothstep(1.0, 0.14, uv.y);
        // Pure luminous pearl-pastel air condensation (zero gray tint!)
        vec3 vaporCol = mix(max(col, vec3(0.68)), vec3(1.00, 0.99, 1.00), 0.62 + 0.34 * fres);
        col = vaporCol;
        alpha = clamp((0.14 + 0.86 * fres) * vFade * wisp * alpha, 0.0, 0.54);
    } else {
        // === SHAPE 9: SOFT JEWEL-BRIGHT CANDY SPARK / AIRY WIND-WISP ===
        vec2 p = (uv - 0.5) * 2.0;
        float core = exp(-(p.x * p.x * 6.0 + p.y * p.y * 12.0));
        float glow = exp(-(p.x * p.x * 2.2 + p.y * p.y * 4.5)) * 0.55;
        float edgeCut = smoothstep(1.0, 0.62, max(abs(p.x), abs(p.y)));
        float inten = (core + glow) * edgeCut;
        col = mix(max(col, vec3(0.52)), vec3(1.00, 1.00, 0.96), clamp(core * 0.78, 0.0, 0.88));
        alpha = clamp(inten * alpha, 0.0, 0.92);
    }

    outColor = vec4(col, alpha);
}
