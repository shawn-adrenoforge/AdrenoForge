#version 460
// Subpass 2: Instanced Billboarded GPU Particles rendered directly inside GMEM RenderPass

struct Particle {
    vec4 posAndLife;
    vec4 velAndScale;
    vec4 color;
};

layout(std430, set = 0, binding = 0) readonly buffer ParticleBuffer {
    Particle particles[];
};

layout(push_constant) uniform DrawPC {
    mat4 viewProj;
    vec4 rightVec;
    vec4 upVec;
} pc;

layout(location = 0) out mediump vec2 outQuadUV;
layout(location = 1) out mediump vec4 outColor;

void main() {
    Particle p = particles[gl_InstanceIndex];
    vec2 offsets[6] = vec2[](
        vec2(-0.5, -0.5), vec2(0.5, -0.5), vec2(0.5, 0.5),
        vec2(-0.5, -0.5), vec2(0.5,  0.5), vec2(-0.5, 0.5)
    );
    vec2 o = offsets[gl_VertexIndex];
    float sz = p.velAndScale.w;
    // Elongate rain streaks vertically when moving fast downward
    float stretchY = (p.velAndScale.y < -5.0) ? 7.5 : 1.0;
    float stretchX = (p.velAndScale.y < -5.0) ? 0.35 : 1.0;
    vec3 worldPos = p.posAndLife.xyz +
                    pc.rightVec.xyz * (o.x * sz * stretchX) +
                    pc.upVec.xyz * (o.y * sz * stretchY);
    outQuadUV = o + 0.5;
    outColor = p.color;
    gl_Position = pc.viewProj * vec4(worldPos, 1.0);
}
