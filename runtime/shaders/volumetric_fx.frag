#version 460
// Depth-Tested 3D Volumetric Optical VFX Shader:
// shape 0: 3D plasma slash ribbon / laser beam / lightning column
// shape 1: expanding golden Perfect Parry shockwave ring
// shape 2: glowing floating pickup orb (Med-Cell / Battery)
// shape 3: 3D Volumetric Streetlamp Rain-Cone Light Beam
// shape 4: 3D Translucent Holographic Energy Riot Shield (hex shimmer + rim!)

layout(location = 0) in vec3 inWorldPos;
layout(location = 1) in mediump vec3 inNormal;
layout(location = 2) in mediump vec2 inUV;
layout(location = 3) in mediump vec4 inColorRough;
layout(location = 4) in mediump vec4 inEmissionMat;

layout(location = 0) out mediump vec4 outColor;

void main() {
    vec2 uv = vec2(inUV);
    float shape = inEmissionMat.x;
    vec3 col = inColorRough.rgb;
    float alpha = inColorRough.a;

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
    } else {
        // 3D Translucent Holographic Energy Riot Shield with glowing edge & scanlines
        float edge = min(min(uv.x, 1.0 - uv.x), min(uv.y, 1.0 - uv.y));
        float border = smoothstep(0.14, 0.0, edge);
        float scan = 0.78 + 0.22 * sin(uv.y * 42.0);
        col = mix(col * scan, vec3(1.0, 0.92, 0.65), border * 0.75) * 1.35;
        alpha = clamp(alpha * 0.65 + border * 0.45, 0.0, 0.92);
    }

    outColor = vec4(col, alpha);
}
