#version 460

layout(location = 0) in mediump vec2 inQuadUV;
layout(location = 1) in mediump vec4 inColor;

layout(location = 0) out mediump vec4 outColor;

void main() {
    mediump float d = length(inQuadUV - 0.5) * 2.0;
    mediump float glow = exp(-d * d * 7.5);
    if (glow < 0.04) discard;
    outColor = vec4(inColor.rgb * glow * 0.95, inColor.a * glow * 0.65);
}
