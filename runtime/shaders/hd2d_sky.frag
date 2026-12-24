#version 460
// Sky background quad rendered in Forward+ 4x MSAA GMEM RenderPass
// Supports both Cyberpunk Night Sky (themeParams.x < 2.5) and Nintendo Candy-Toon Sunny Cumulus Sky (themeParams.x >= 2.5)!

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
    vec4 themeParams; // x >= 2.5 => Nintendo Candy-Toon mode; y = biome (0..5); z = beatPulse
    uvec4 lightCountAndPad;
    PointLight lights[128];
} uScene;

layout(location = 0) in mediump vec2 inUV;
layout(location = 0) out mediump vec4 outColor;

vec3 aces_tonemap(vec3 x) {
    x = clamp(x, 0.0, 16.0);
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

// Crisp scalloped Nintendo/Mario-Wonder fluffy cartoon cloud puff SDF
float cloud_layer(vec2 uv, float yBase, float scale, float speed, float time, float seed) {
    vec2 p = vec2(uv.x * scale + time * speed + seed, (uv.y - yBase) * scale * 1.45);
    float cell = floor(p.x);
    vec2 f = vec2(fract(p.x) - 0.5, p.y);
    float h = fract(sin(cell * 127.1 + seed * 31.7) * 43758.5453);
    f.y -= (h - 0.5) * 0.24;
    // 4 overlapping round cartoon cloud puffs
    float d = length(f * vec2(1.0, 1.35) - vec2(0.0, -0.02)) - 0.26;
    d = min(d, length(f * vec2(1.0, 1.35) - vec2(-0.22, 0.05)) - 0.20);
    d = min(d, length(f * vec2(1.0, 1.35) - vec2( 0.22, 0.06)) - 0.19);
    d = min(d, length(f * vec2(1.0, 1.35) - vec2( 0.05, -0.10)) - 0.21);
    // Flat bottom cut for classic stylized Nintendo cumulus silhouette
    float bottomCut = f.y - 0.14;
    return max(d, bottomCut);
}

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

    // === NINTENDO CANDY-TOON SUNNY SKY & FLUFFY CUMULUS CLOUDS + SUPER TURBO WARP ===
    if (uScene.themeParams.x >= 2.5) {
        float t = uScene.cameraPosAndTime.w;
        float biome = uScene.themeParams.y;
        float beatP = uScene.themeParams.z;
        float boostI = clamp(uScene.themeParams.w, 0.0, 1.0);

        // 6 cheerful macaron sky palettes per chapter (default Lv.01: Sunny Mario Wonder Sky + Creamy Peach Horizon!)
        vec3 topCol = vec3(0.18, 0.64, 0.99); // Bright cheerful Nintendo cerulean
        vec3 midCol = vec3(0.50, 0.86, 1.00); // Airy cotton-candy sky blue
        vec3 botCol = vec3(1.00, 0.94, 0.93); // Warm creamy sunlit peach-blush horizon!
        vec3 sunCol = vec3(1.00, 0.97, 0.78);
        vec3 cloudShade = vec3(0.84, 0.87, 0.99);

        if (biome > 0.5 && biome < 1.5) { // Ch.2: Golden Tropical Sunset
            topCol = vec3(0.28, 0.58, 0.98);
            midCol = vec3(1.00, 0.72, 0.64);
            botCol = vec3(1.00, 0.94, 0.80);
            cloudShade = vec3(0.98, 0.82, 0.84);
        } else if (biome >= 1.5 && biome < 2.5) { // Ch.3: Cotton-Candy Pastel
            topCol = vec3(0.42, 0.68, 0.99);
            midCol = vec3(0.98, 0.74, 0.94);
            botCol = vec3(1.00, 0.93, 0.97);
            cloudShade = vec3(0.90, 0.80, 0.97);
        } else if (biome >= 2.5 && biome < 3.5) { // Ch.4: Mint Lagoon Soda
            topCol = vec3(0.14, 0.74, 0.92);
            midCol = vec3(0.44, 0.94, 0.88);
            botCol = vec3(0.90, 0.99, 0.96);
            cloudShade = vec3(0.78, 0.95, 0.94);
        } else if (biome >= 3.5 && biome < 4.5) { // Ch.5: Berry Starlight
            topCol = vec3(0.38, 0.36, 0.88);
            midCol = vec3(0.82, 0.54, 0.95);
            botCol = vec3(1.00, 0.84, 0.92);
            cloudShade = vec3(0.86, 0.78, 0.97);
        } else if (biome >= 4.5) { // Ch.6: Rainbow Boss Sky Kingdom
            topCol = vec3(0.24, 0.54, 0.99);
            midCol = vec3(0.62, 0.78, 1.00);
            botCol = vec3(1.00, 0.92, 0.84);
            cloudShade = vec3(0.86, 0.86, 0.99);
        }

        float h = clamp(uv.y, 0.0, 1.0);
        vec3 sky = (h < 0.54) ? mix(topCol, midCol, h / 0.54) : mix(midCol, botCol, (h - 0.54) / 0.46);

        // Cheerful stylized cartoon sun / sunset / crescent moon per biome!
        vec2 sunPos = (biome > 0.5 && biome < 1.5) ? vec2(0.74, 0.44) : vec2(0.78, 0.21);
        vec2 sd = (uv - sunPos) * vec2(1.77, 1.0);
        float sr = length(sd);
        if (biome >= 3.5 && biome < 4.5) {
            // Ch.5 Starlight Galaxy: Twinkling pastel starfield + glowing golden crescent moon!
            vec2 sg = floor(uv * vec2(52.0, 28.0));
            vec2 sf = fract(uv * vec2(52.0, 28.0)) - 0.5;
            float sh = fract(sin(dot(sg, vec2(127.1, 311.7))) * 43758.5453);
            if (sh > 0.86 && uv.y < 0.72) {
                float tw = 0.55 + 0.45 * sin(t * (3.0 + sh * 6.0) + sh * 40.0);
                float starD = smoothstep(0.24, 0.04, length(sf));
                sky += vec3(1.00, 0.96, 0.82) * starD * tw * 0.90;
            }
            float moonFull = smoothstep(0.115, 0.102, sr);
            float moonCut  = smoothstep(0.105, 0.092, length(sd - vec2(0.045, -0.025)));
            float crescent = clamp(moonFull - moonCut, 0.0, 1.0);
            float moonHalo = smoothstep(0.24, 0.10, sr) * 0.28;
            sky = mix(sky, vec3(1.00, 0.92, 0.65), moonHalo);
            sky = mix(sky, vec3(1.00, 0.98, 0.80), crescent);
        } else {
            float sunSize = (biome > 0.5 && biome < 1.5) ? 0.165 : 0.125;
            float sunCore = smoothstep(sunSize + beatP * 0.012 + boostI * 0.025, sunSize - 0.013 + beatP * 0.012, sr);
            float sunRing1 = smoothstep(sunSize + 0.075 + beatP * 0.018 + boostI * 0.04, sunSize + 0.060 + beatP * 0.018, sr) * 0.34;
            float sunRing2 = smoothstep(sunSize + 0.160 + beatP * 0.022 + boostI * 0.06, sunSize + 0.145 + beatP * 0.022, sr) * 0.15;
            sky = mix(sky, sunCol, clamp(sunRing1 + sunRing2, 0.0, 0.58));
            sky = mix(sky, vec3(1.0, 0.99, 0.90), sunCore);
            // Subtle sunlit sky diagonal candy rays
            float rayAngle = atan(sd.y, sd.x) + t * 0.12;
            float rays = smoothstep(0.55, 0.95, sin(rayAngle * 10.0)) * smoothstep(0.75, 0.12, sr) * (0.09 + boostI * 0.07);
            sky += vec3(1.0, 0.98, 0.90) * rays;
        }

        // Ch.4 Mint Lagoon: Soft waving pastel aqua-lavender northern aurora ribbon!
        if (biome >= 2.5 && biome < 3.5) {
            float waveY = 0.28 + 0.06 * sin(uv.x * 6.5 + t * 0.85) + 0.03 * cos(uv.x * 13.0 - t * 1.1);
            float band = exp(-pow((uv.y - waveY) * 11.0, 2.0));
            vec3 aurCol = mix(vec3(0.42, 1.00, 0.88), vec3(0.84, 0.66, 1.00), 0.5 + 0.5 * sin(uv.x * 4.0 + t * 0.6));
            sky = mix(sky, aurCol, band * 0.42);
        }

        // Ch.6 Rainbow Crown Castle: Giant sweeping pastel 7-color rainbow arc across the sky!
        if (biome >= 4.5) {
            vec2 rc = (uv - vec2(0.50, 0.74)) * vec2(1.45, 1.0);
            float rr = length(rc);
            if (rr > 0.36 && rr < 0.58 && uv.y < 0.72) {
                float u_rb = (rr - 0.36) / 0.22;
                float edgeA = smoothstep(0.0, 0.12, u_rb) * smoothstep(1.0, 0.88, u_rb);
                vec3 rbCol = 0.62 + 0.38 * cos(6.28318 * (u_rb * 0.85 + vec3(0.00, 0.33, 0.67)));
                sky = mix(sky, rbCol, edgeA * 0.48);
            }
        }

        // 2 Parallax layers of crisp stylized Nintendo fluffy clouds (steady scroll speed, zero teleport!)
        float cBack = cloud_layer(uv, 0.42, 3.2, 0.022, t, 1.7);
        float mBack = smoothstep(0.015, -0.008, cBack);
        vec3 colBack = mix(vec3(1.00, 0.99, 1.00), cloudShade, smoothstep(0.36, 0.48, uv.y) * 0.55);
        sky = mix(sky, colBack, mBack * 0.88);

        float cFront = cloud_layer(uv, 0.58, 2.3, 0.042, t, 5.3);
        float mFront = smoothstep(0.014, -0.008, cFront);
        vec3 colFront = mix(vec3(1.00, 1.00, 1.00), cloudShade, smoothstep(0.52, 0.65, uv.y) * 0.62);
        sky = mix(sky, colFront, mFront * 0.96);

        // Ch.2 Sunset Harbor: Shimmering tropical ocean horizon band at bottom!
        if (biome > 0.5 && biome < 1.5 && uv.y > 0.70) {
            float sea = smoothstep(0.70, 0.76, uv.y);
            float glint = smoothstep(0.22, 0.02, abs(uv.x - 0.74)) * (0.55 + 0.45 * sin(uv.y * 95.0 - t * 5.0));
            vec3 seaCol = mix(vec3(0.28, 0.74, 0.96), vec3(1.00, 0.78, 0.58), 0.38 + glint * 0.52);
            sky = mix(sky, seaCol, sea * 0.78);
        }

        // Subtle cheerful pastel sakura-aqua sky radiance on outer edges during Super Turbo
        if (boostI > 0.01) {
            vec2 cOff = (uv - vec2(0.50, 0.52)) * vec2(1.77, 1.0);
            float edgeMask = smoothstep(0.45, 1.05, length(cOff));
            vec3 boostGlow = mix(vec3(1.00, 0.68, 0.84), vec3(0.55, 0.92, 1.00), uv.x);
            sky += boostGlow * edgeMask * boostI * 0.14;
        }

        // Soft warm pastel horizon glow at bottom
        sky = mix(sky, botCol, smoothstep(0.82, 1.0, h) * 0.48);
        outColor = vec4(clamp(sky, 0.0, 1.0), 1.0);
        return;
    }

    // === ORIGINAL CYBERPUNK NIGHT SKY (for Harbor / Shrine / Crypt cartridges) ===
    vec3 skyTop = uScene.ambientColor.rgb * 0.75;
    vec3 skyBot = uScene.fogColorAndDensity.rgb * 1.45;
    vec3 sky = mix(skyTop, skyBot, clamp(uv.y * 1.15, 0.0, 1.0));
    float moon = smoothstep(0.15, 0.02, length(uv - vec2(0.76, 0.18)));
    sky += uScene.dirLightColor.rgb * moon * 0.95;
    outColor = vec4(pow(aces_tonemap(sky), vec3(1.0 / 2.2)), 1.0);
}
