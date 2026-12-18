#version 460
// Additive HDR VFX Shader for Drone Laser Telegraph, Parry Shockwave Ring,
// Overdrive Slash Wave, and Boss Phase 2 Lightning Strike Columns!

layout(location = 0) in vec3 inWorldPos;
layout(location = 1) in mediump vec3 inNormal;
layout(location = 2) in mediump vec2 inUV;
layout(location = 3) in mediump vec4 inColorRough;  // rgb = glow color, a = opacity
layout(location = 4) in mediump vec4 inEmissionMat; // x = shape (0=beam, 1=ring, 2=orb/pickup)

layout(location = 0) out mediump vec4 outColor;

void main() {
    vec2 uv = vec2(inUV);
    float shape = inEmissionMat.x;
    float intensity = 0.0;

    if (shape < 0.5) {
        // Crisp glowing beam (laser / lightning column / slash ribbon)
        float dist = abs(uv.y - 0.5) * 2.0;
        float core = exp(-dist * dist * 16.0);
        float halo = exp(-dist * dist * 3.5) * 0.55;
        float ends = smoothstep(0.0, 0.08, uv.x) * smoothstep(1.0, 0.92, uv.x);
        intensity = (core + halo) * ends;
    } else if (shape < 1.5) {
        // Expanding golden Perfect Parry shockwave ring
        float d = length(uv - 0.5) * 2.0;
        float ring = exp(-pow((d - 0.78) * 11.0, 2.0));
        float burst = exp(-d * d * 7.0) * 0.45;
        intensity = ring + burst;
    } else {
        // Glowing floating pickup orb (Med-Cell emerald / Energy Battery cyan)
        float d = length(uv - 0.5) * 2.0;
        float core = smoothstep(0.55, 0.15, d);
        float halo = exp(-d * d * 3.2) * 0.65;
        intensity = core + halo;
    }

    vec3 col = mix(inColorRough.rgb, vec3(1.0), clamp(intensity * 0.55, 0.0, 0.75));
    outColor = vec4(col * intensity * 1.4, clamp(intensity * inColorRough.a, 0.0, 1.0));
}
