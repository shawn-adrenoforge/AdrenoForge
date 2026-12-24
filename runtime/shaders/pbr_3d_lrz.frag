#version 460
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
// Adreno 740 True 3D Cook-Torrance GGX PBR + Hardware ASTC 4x4 Albedo/Normal Atlas + HDR Cyberpunk IBL
// + 3x3 PCF 2048px Soft Shadows + Live Water Ripples + 64x64 Tiled Lights
// ZERO discard + layout(early_fragment_tests) in + VK_CULL_MODE_BACK_BIT => 100% Hardware LRZ Early-Z!

layout(early_fragment_tests) in;

layout(location = 0) in vec3 inWorldPos;
layout(location = 1) in mediump vec3 inNormal;
layout(location = 2) in mediump vec2 inUV;
layout(location = 3) in mediump vec4 inColorRough;
layout(location = 4) in mediump vec4 inEmissionMat;

struct PointLight {
    vec4 posRadius;
    vec4 colorIntensity;
};

layout(std140, set = 0, binding = 0) uniform SceneUBO {
    mat4 viewProj;
    mat4 lightViewProj;
    vec4 cameraPosAndTime;
    vec4 ambientColor;
    vec4 fogColorAndDensity;
    vec4 dirLightDir;
    vec4 dirLightColor;
    vec4 themeParams;
    uvec4 lightCountAndPad; // x=lightCount, y=tilesX, z=tilesY, w=screenFlash(fixed-point)
    PointLight lights[128];
} uScene;

struct TileLightList {
    uint count;
    uint indices[31];
};

layout(std430, set = 0, binding = 1) readonly buffer TileLightBuffer {
    TileLightList tiles[];
};

layout(set = 0, binding = 2) uniform sampler2D uShadowMap;

layout(std140, set = 0, binding = 3) uniform RippleUBO {
    uvec4 countAndPad;
    vec4 ripples[16]; // x, z, age, strength
} uRipples;

// 6-Layer 512x512 ARM Hardware ASTC 4x4 PBR Texture Array (allocated via VMA on Adreno 740!)
// 0: Concrete Albedo | 1: Concrete Normal+Rough | 2: Crate Albedo | 3: Crate Normal+Rough | 4: Armor Albedo | 5: Armor Normal+Rough
layout(set = 0, binding = 4) uniform sampler2DArray uPbrAtlas;

layout(location = 0) out mediump vec4 outColor;

vec3 aces_tonemap(vec3 x) {
    x = clamp(x, 0.0, 16.0);
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

// Orthonormal tangent basis from world normal (zero vertex tangent bloat!)
vec3 perturb_normal(vec3 N, vec3 tsN, float strength) {
    vec3 up = (abs(N.y) < 0.99) ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
    vec3 T = normalize(cross(up, N));
    vec3 B = cross(N, T);
    vec3 m = tsN * 2.0 - 1.0;
    m.xy *= strength;
    return normalize(T * m.x + B * m.y + N * max(m.z, 0.2));
}

// Procedural HDR Cyberpunk Harbor IBL Environment Reflection (moonlit zenith + neon cyan/magenta horizon)
vec3 sample_cyber_ibl(vec3 R, float rough) {
    float up = clamp(R.y, -1.0, 1.0);
    vec3 horizonL = vec3(0.10, 0.85, 1.15); // Neon cyan pier lamps
    vec3 horizonR = vec3(1.05, 0.22, 0.72); // Magenta skyline signage
    vec3 horizon  = mix(horizonL, horizonR, clamp(R.x * 0.5 + 0.5, 0.0, 1.0));
    vec3 zenith   = vec3(0.14, 0.24, 0.42);
    vec3 ground   = vec3(0.05, 0.07, 0.12);
    float band    = exp(-abs(up) * mix(6.5, 1.8, rough));
    vec3 sky      = (up >= 0.0) ? mix(horizon * 0.65, zenith, pow(up, 0.55)) : mix(horizon * 0.35, ground, pow(-up, 0.5));
    // Crisp specular moonlight reflection lobe
    float moon    = pow(max(dot(R, normalize(vec3(-0.35, 0.75, -0.55))), 0.0), mix(48.0, 4.0, rough));
    return sky + horizon * band * 0.85 + vec3(0.75, 0.90, 1.15) * moon * (1.0 - rough * 0.75);
}

float sample_shadow_pcf(vec3 worldPos, vec3 N, vec3 Ldir) {
    vec4 ls = uScene.lightViewProj * vec4(worldPos + N * 0.04, 1.0);
    vec3 proj = ls.xyz / ls.w;
    vec2 suv = proj.xy * 0.5 + 0.5;
    if (suv.x < 0.01 || suv.x > 0.99 || suv.y < 0.01 || suv.y > 0.99 || proj.z <= 0.0 || proj.z >= 1.0) {
        return 1.0;
    }
    float ndl = max(dot(N, Ldir), 0.0);
    float bias = max(0.0008, 0.0032 * (1.0 - ndl));
    float texel = 1.0 / 2048.0;
    float vis = 0.0;
    for (int oy = -1; oy <= 1; ++oy) {
        for (int ox = -1; ox <= 1; ++ox) {
            float d = texture(uShadowMap, suv + vec2(ox, oy) * texel * 1.55).r;
            vis += (proj.z - bias <= d) ? 1.0 : 0.06;
        }
    }
    return vis * (1.0 / 9.0);
}

vec3 eval_ggx_brdf(vec3 N, vec3 V, vec3 L, vec3 albedo, float rough, float metallic) {
    vec3 H = normalize(V + L);
    float ndl = max(dot(N, L), 0.0);
    float ndv = max(dot(N, V), 0.001);
    float ndh = max(dot(N, H), 0.0);
    float hdv = max(dot(H, V), 0.0);

    float a = max(rough * rough, 0.032);
    float a2 = a * a;
    float denom = ndh * ndh * (a2 - 1.0) + 1.0;
    float D = a2 / (3.14159265 * denom * denom + 0.0001);

    float k = (rough + 1.0);
    k = (k * k) * 0.125;
    float G = (ndv / (ndv * (1.0 - k) + k)) * (ndl / (ndl * (1.0 - k) + k));

    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    vec3 F = F0 + (1.0 - F0) * pow(1.0 - hdv, 5.0);

    vec3 spec = (D * G * F) / max(4.0 * ndv * ndl, 0.001);
    vec3 kd = (1.0 - F) * (1.0 - metallic);
    return (kd * albedo * 0.3183099 + spec) * ndl;
}

void main() {
    vec3 albedo = inColorRough.rgb;
    float rough = clamp(inColorRough.a, 0.04, 0.95);
    float metallic = 0.08;
    vec3 N = normalize(inNormal);
    vec3 em = inEmissionMat.rgb;
    float matType = inEmissionMat.w;
    float time = uScene.cameraPosAndTime.w;

    // === NINTENDO CANDY-TOON CEL-SHADING PIPELINE (Super Mario Wonder / Fall Guys / Kirby style!) ===
    if (uScene.themeParams.x >= 2.5) {
        vec3 V = normalize(uScene.cameraPosAndTime.xyz - inWorldPos);
        vec3 Ldir = normalize(vec3(0.45, 0.85, 0.42)); // Crisp sunny cartoon key light!
        float shadow = sample_shadow_pcf(inWorldPos, N, Ldir);
        float boostI = clamp(uScene.themeParams.w, 0.0, 1.0);

        float biome = uScene.themeParams.y;
        // Distinct biome road deck materials (matType < 0.5): Candy Tiles / Wooden Pier / Cloud Stripes / Mint Ice / Starlight / Rainbow Road!
        if (matType < 0.5) {
            if (biome > 0.5 && biome < 1.5) {
                // Ch.2 Sunset Harbor: Warm sunlit wooden boardwalk planks!
                float plank = fract(inWorldPos.x * 1.15);
                float gap = smoothstep(0.03, 0.08, plank) * smoothstep(0.98, 0.93, plank);
                float grain = 0.94 + 0.06 * sin(inWorldPos.z * 7.5 + floor(inWorldPos.x * 1.15) * 2.1);
                albedo = mix(albedo * vec3(0.80, 0.68, 0.56), albedo * grain, gap);
            } else if (biome >= 1.5 && biome < 2.5) {
                // Ch.3 Cloudtop Balloon Park: Soft pastel cotton-candy diagonal candy stripes!
                float stripe = sin((inWorldPos.x * 0.75 + inWorldPos.z * 0.95) * 2.2);
                vec3 sA = albedo;
                vec3 sB = mix(albedo, vec3(0.88, 0.80, 1.00), 0.42);
                albedo = mix(sA, sB, smoothstep(-0.15, 0.15, stripe));
            } else if (biome >= 2.5 && biome < 3.5) {
                // Ch.4 Mint Crystal Lagoon: Sparkling glacial ice-tile mosaic!
                vec2 tile = floor(inWorldPos.xz * 0.65);
                float chk = mod(tile.x + tile.y, 2.0);
                vec2 fuv = fract(inWorldPos.xz * 0.65);
                float seam = smoothstep(0.03, 0.07, min(min(fuv.x, 1.0 - fuv.x), min(fuv.y, 1.0 - fuv.y)));
                vec3 iceA = albedo;
                vec3 iceB = albedo * vec3(0.86, 0.98, 1.04);
                albedo = mix(vec3(0.96, 1.00, 1.00), mix(iceA, iceB, chk), seam);
                em += vec3(0.10, 0.32, 0.36) * (1.0 - seam);
            } else if (biome >= 3.5 && biome < 4.5) {
                // Ch.5 Starlight Galaxy: Twilight berry-lavender glass road with twinkling gold stars!
                vec2 sc = floor(inWorldPos.xz * 0.85);
                vec2 sf = fract(inWorldPos.xz * 0.85) - 0.5;
                float sh = fract(sin(dot(sc, vec2(127.1, 311.7))) * 43758.5453);
                float dotStar = smoothstep(0.22, 0.04, length(sf)) * step(0.68, sh);
                float lane = smoothstep(0.90, 0.99, abs(sin(inWorldPos.z * 1.45)));
                albedo = mix(albedo, vec3(0.66, 0.54, 0.96), lane * 0.45);
                em += vec3(1.00, 0.90, 0.45) * dotStar * 0.85 + vec3(0.95, 0.52, 0.88) * lane * 0.28;
            } else if (biome >= 4.5) {
                // Ch.6 Rainbow Crown Castle: TRUE MARIO-KART 7-COLOR RAINBOW PRISM ROAD!
                float u_z = clamp((inWorldPos.z + 2.6) / 5.2, 0.0, 1.0);
                float wave = fract(u_z * 1.05 + inWorldPos.x * 0.035 - time * 0.18);
                vec3 prism = 0.66 + 0.34 * cos(6.28318 * (wave + vec3(0.00, 0.33, 0.67)));
                vec2 fuv = fract(inWorldPos.xz * 0.55);
                float grid = smoothstep(0.03, 0.06, min(min(fuv.x, 1.0 - fuv.x), min(fuv.y, 1.0 - fuv.y)));
                albedo = mix(vec3(1.00, 0.98, 0.90), prism, grid);
                em += prism * 0.34;
            } else {
                // Ch.1 Candy Kingdom: Glossy vanilla-cream & soft sky-lavender checkerboard!
                vec2 tile = floor(inWorldPos.xz * 0.55);
                float chk = mod(tile.x + tile.y, 2.0);
                vec2 fuv = fract(inWorldPos.xz * 0.55);
                float seam = smoothstep(0.028, 0.058, min(min(fuv.x, 1.0 - fuv.x), min(fuv.y, 1.0 - fuv.y)));
                vec3 tileA = albedo;
                vec3 tileB = albedo * vec3(0.93, 0.95, 1.04);
                vec3 seamCol = albedo * vec3(0.88, 0.89, 0.97);
                albedo = mix(seamCol, mix(tileA, tileB, chk), seam);
            }
            // High-speed Mario-Kart sakura-pink & sunny-gold glowing road speed-streaks during Turbo Boost!
            if (boostI > 0.02) {
                float laneLine = smoothstep(0.86, 0.99, abs(sin(inWorldPos.z * 3.8)));
                float dashWave = smoothstep(0.35, 0.95, sin(inWorldPos.x * 1.4 - time * 42.0));
                vec3 streakCol = mix(vec3(1.00, 0.52, 0.82), vec3(1.00, 0.90, 0.36), 0.5 + 0.5 * sin(inWorldPos.z * 2.2 + time * 12.0));
                em += streakCol * laneLine * dashWave * boostI * 1.25;
            }
        } else if (matType > 3.5 && inWorldPos.z < -12.0 && length(em) < 0.05 && biome < 0.5) {
            // Cozy storybook macaron toy-town building rounded windows (butter-cream & pearl-rose!)
            vec2 wuv = fract(vec2(inWorldPos.x * 0.85, inWorldPos.y * 0.72));
            vec2 wid = floor(vec2(inWorldPos.x * 0.85, inWorldPos.y * 0.72));
            float wh = fract(sin(dot(wid, vec2(12.9898, 78.233))) * 43758.5453);
            vec2 wd = abs(wuv - 0.5);
            float winMask = smoothstep(0.28, 0.24, max(wd.x, wd.y));
            if (winMask > 0.1 && inWorldPos.y > -2.0) {
                vec3 winCol = (wh > 0.45) ? vec3(1.00, 0.97, 0.82) : vec3(1.00, 0.92, 0.97);
                albedo = mix(albedo, winCol, winMask * 0.88);
                em += winCol * winMask * 0.24;
            }
        }

        // 3-Band Quantized Pixar/Nintendo Cel-Shading (Warm sunlit top -> Pure candy mid -> Airy rose-lavender shadow!)
        bool isBgProp = (matType > 3.5);
        bool isHeroOrItem = (matType > 1.5 && matType < 3.5);
        float ndl = dot(N, Ldir) * 0.5 + 0.5;
        float litFactor = ndl * (0.48 + 0.52 * shadow);
        float bandHigh = smoothstep(0.72, 0.77, litFactor);
        float bandMid  = smoothstep(0.40, 0.47, litFactor);

        // Airy rose-periwinkle shadow (keeps yellows warm apricot-honey instead of muddy olive-green!)
        vec3 shadowTint = isBgProp ? vec3(0.86, 0.84, 0.96) : vec3(0.70, 0.65, 0.88);
        vec3 midTint    = vec3(0.99, 0.99, 1.00);
        vec3 sunTint    = isBgProp ? vec3(1.05, 1.04, 1.01) : vec3(1.12, 1.10, 1.04);
        vec3 celLight   = mix(shadowTint, mix(midTint, sunTint, bandHigh), bandMid);

        // Gently desaturate background scenery (~30%) so foreground kart, collectibles & hazards POP immediately!
        if (isBgProp) {
            float luma = dot(albedo, vec3(0.299, 0.587, 0.114));
            albedo = mix(albedo, vec3(luma), 0.30);
        } else if (matType < 0.5) {
            // Calm road glare slightly (~6%) so white track never washes out the kart or collectibles
            albedo *= 0.94;
        }

        // Crisp glossy candy/toy-plastic specular highlight pill (Kirby / Mario Wonder shine!)
        vec3 H = normalize(V + Ldir);
        float ndh = max(dot(N, H), 0.0);
        float specThresh = mix(0.88, 0.96, rough);
        float candySpec = smoothstep(specThresh, specThresh + 0.025, ndh) * (0.48 + 0.52 * shadow) * (1.0 - rough * 0.62);
        if (isBgProp) candySpec *= 0.25;

        // Soft bright sky bounce rim-light (shifts to joyful pastel peach-gold sparkle during Super Boost!)
        float ndv = max(dot(N, V), 0.0);
        float rim = smoothstep(0.62, 0.86, 1.0 - ndv) * max(N.y * 0.5 + 0.5, 0.28);
        vec3 rimCol = mix(vec3(0.92, 0.97, 1.00), vec3(1.00, 0.88, 0.52), boostI);

        vec3 color = albedo * celLight + vec3(1.0, 0.99, 0.96) * candySpec * (0.50 + boostI * 0.24) + rimCol * rim * (isBgProp ? 0.10 : (0.26 + boostI * 0.38));

        // Clean additive candy glow for crystals, gems, rings & road speed-streaks (restrained so core stays saturated!)
        color += em * (isBgProp ? 0.18 : (0.28 + boostI * 0.22));

        // Crisp Nintendo figurine silhouette contour on ALL foreground gameplay objects (INCLUDING glowing coins, powerups & hazards!)
        if (isHeroOrItem && inWorldPos.z > -8.0) {
            float inkEdge = smoothstep(0.32, 0.13, ndv);
            vec3 softInk = max(albedo * vec3(0.36, 0.26, 0.50), vec3(0.16, 0.11, 0.30));
            color = mix(color, softInk, inkEdge * 0.72);
        }

        // True atmospheric depth separation: push background scenery softly into dreamy sky haze while keeping foreground razor-sharp!
        float camDist = length(uScene.cameraPosAndTime.xyz - inWorldPos);
        float fogAmt = isBgProp ? clamp(0.30 + (camDist - 14.0) / 52.0, 0.30, 0.62)
                                : clamp((camDist - 24.0) / 68.0, 0.0, 0.32);
        vec3 baseSkyFog = clamp(uScene.fogColorAndDensity.rgb * 1.12, vec3(0.68, 0.86, 0.99), vec3(1.0));
        vec3 skyFog = mix(baseSkyFog, vec3(1.00, 0.94, 0.96), 0.18);
        color = mix(color, skyFog, fogAmt);

        // Vibrant Nintendo sRGB output (preserves bright candy saturation!)
        color = color / (1.0 + max(vec3(0.0), color - 0.94) * 0.60);
        outColor = vec4(clamp(color, 0.0, 1.0), 1.0);
        return;
    }

    if (matType < 0.5) {
        // Material 0: Hardware ASTC 4x4 Wet Concrete Harbor Slabs + Normal Map + Live Rain/Combat Ripples!
        vec2 cUV = inWorldPos.xz * 0.32;
        vec3 cAlb = texture(uPbrAtlas, vec3(cUV, 0.0)).rgb;
        vec4 cNrmR = texture(uPbrAtlas, vec3(cUV, 1.0));
        albedo = albedo * (0.45 + 1.25 * cAlb);

        float p1 = sin(inWorldPos.x * 0.52 + 0.4) * cos(inWorldPos.z * 0.74 - 0.3);
        float p2 = sin(inWorldPos.x * 1.35 - inWorldPos.z * 1.15) * 0.45;
        float puddle = smoothstep(0.18, 0.62, (p1 + p2) * 0.5 + 0.5);
        albedo *= mix(1.0, 0.72, puddle);
        rough = mix(clamp(cNrmR.a, 0.18, 0.72), 0.04, puddle);
        metallic = mix(0.14, 0.46, puddle);

        N = perturb_normal(N, cNrmR.rgb, mix(0.85, 0.15, puddle));

        if (inNormal.y > 0.7) {
            vec2 rippleN = vec2(0.0);
            float micro = sin(inWorldPos.x * 9.5 + time * 5.2) * cos(inWorldPos.z * 9.5 - time * 4.4);
            rippleN += vec2(micro, -micro) * 0.022 * puddle;

            uint rCnt = min(uRipples.countAndPad.x, 16u);
            for (uint r = 0u; r < rCnt; ++r) {
                vec4 rp = uRipples.ripples[r];
                vec2 dv = inWorldPos.xz - rp.xy;
                float dist = length(dv);
                float waveR = rp.z * 3.8;
                float ring = dist - waveR;
                if (abs(ring) < 0.65 && dist > 0.02) {
                    float fade = max(0.0, 1.0 - rp.z / 1.35) * rp.w;
                    float env = exp(-ring * ring * 14.0) * fade;
                    float slope = cos(ring * 16.0) * env * 0.48;
                    rippleN += (dv / dist) * slope;
                    em += vec3(0.10, 0.52, 0.68) * max(0.0, sin(ring * 16.0)) * env * 0.75;
                }
            }
            N = normalize(N + vec3(rippleN.x, 0.0, rippleN.y));
        }
    } else if (matType < 1.5) {
        // Material 1: Animated Reflective Harbor Bay Water
        float w1 = sin(inWorldPos.x * 1.9 + time * 2.1) * cos(inWorldPos.z * 2.4 - time * 1.6);
        float w2 = sin((inWorldPos.x - inWorldPos.z) * 3.8 + time * 3.2);
        N = normalize(vec3((w1 + w2) * 0.09, 1.0, (w1 - w2) * 0.11));
        rough = 0.04;
        metallic = 0.45;
    } else if (matType < 2.5) {
        // Material 2: Hardware ASTC 4x4 Brushed Titanium & Carbon-Fiber Hex Armor (KAI-09 / Ninjas / Mechs / Ragdolls)
        vec2 aUV = (abs(inUV.x) + abs(inUV.y) > 0.001) ? inUV * 3.2 : (inWorldPos.xy + inWorldPos.zy) * 1.4;
        vec3 aAlb = texture(uPbrAtlas, vec3(aUV, 4.0)).rgb;
        vec4 aNrmR = texture(uPbrAtlas, vec3(aUV, 5.0));
        albedo *= (0.62 + 0.52 * aAlb);
        rough = clamp(mix(rough, aNrmR.a, 0.45), 0.10, 0.55);
        metallic = 0.84;
        N = perturb_normal(N, aNrmR.rgb, 0.55);
    } else if (matType < 3.5) {
        // Material 3: Hardware ASTC 4x4 Wooden Cargo Crates with Steel Frame & Real Wood Grain Normal Map
        vec3 wAlb = texture(uPbrAtlas, vec3(inUV, 2.0)).rgb;
        vec4 wNrmR = texture(uPbrAtlas, vec3(inUV, 3.0));
        albedo = mix(albedo, albedo * wAlb * 1.45, 0.82);
        rough = clamp(wNrmR.a, 0.22, 0.90);
        metallic = (wNrmR.a < 0.35) ? 0.65 : 0.04; // Steel frame border reflects metallically!
        N = perturb_normal(N, wNrmR.rgb, 0.95);
    } else {
        // Material 4: Industrial Shipping Containers (ASTC metal panels) & Distant Megacity Skyline Windows
        vec2 mUV = vec2(inWorldPos.x + inWorldPos.z, inWorldPos.y) * 0.45;
        vec3 mAlb = texture(uPbrAtlas, vec3(mUV, 4.0)).rgb;
        vec4 mNrmR = texture(uPbrAtlas, vec3(mUV, 5.0));
        float bands = step(0.14, fract(inWorldPos.y * 1.9));
        albedo *= (0.68 + 0.20 * bands + 0.24 * mAlb);
        metallic = 0.36;
        rough = clamp(mix(rough, mNrmR.a, 0.4), 0.25, 0.78);
        if (inWorldPos.z > -16.0) {
            N = perturb_normal(N, mNrmR.rgb, 0.45);
        }
        if (inWorldPos.z < -16.0 && length(em) < 0.02) {
            vec2 win = fract(vec2(inWorldPos.x * 1.4, inWorldPos.y * 1.2));
            float hash = fract(sin(dot(floor(vec2(inWorldPos.x * 1.4, inWorldPos.y * 1.2)), vec2(12.9898, 78.233))) * 43758.5453);
            if (win.x > 0.22 && win.x < 0.78 && win.y > 0.28 && win.y < 0.74 && hash > 0.58) {
                em = mix(vec3(0.10, 0.95, 1.0), vec3(1.0, 0.22, 0.68), step(0.78, hash)) * 1.85;
            }
        }
    }

    vec3 V = normalize(uScene.cameraPosAndTime.xyz - inWorldPos);
    vec3 Ldir = normalize(-uScene.dirLightDir.xyz);
    float shadow = sample_shadow_pcf(inWorldPos, N, Ldir);

    // Direct 2048px PCF Shadowed Moonlight + HDR Cyberpunk IBL Specular Environment Reflection!
    vec3 dirContrib = eval_ggx_brdf(N, V, Ldir, albedo, rough, metallic) * uScene.dirLightColor.rgb * 3.8 * shadow;
    vec3 skyAmb = mix(uScene.fogColorAndDensity.rgb * 0.42, uScene.ambientColor.rgb * 1.25, N.y * 0.5 + 0.5);

    vec3 R = reflect(-V, N);
    float ndv = max(dot(N, V), 0.001);
    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    vec3 F_ibl = F0 + (max(vec3(1.0 - rough), F0) - F0) * pow(1.0 - ndv, 5.0);
    vec3 iblSpec = sample_cyber_ibl(R, rough) * F_ibl * (0.42 + 0.58 * shadow) * mix(0.32, 0.72, metallic);

    vec3 kd_amb = (1.0 - F_ibl) * (1.0 - metallic * 0.7);
    vec3 lit = albedo * kd_amb * skyAmb * (0.30 + 0.70 * shadow) + dirContrib + iblSpec;

    // 64x64 Compute Tiled Dynamic Point Lights
    uint tilesX = max(uScene.lightCountAndPad.y, 1u);
    uint tilesY = max(uScene.lightCountAndPad.z, 1u);
    uint tx = min(uint(gl_FragCoord.x) >> 6u, tilesX - 1u);
    uint ty = min(uint(gl_FragCoord.y) >> 6u, tilesY - 1u);
    uint tileIdx = ty * tilesX + tx;
    uint count = min(tiles[tileIdx].count, 31u);

    for (uint k = 0u; k < count; ++k) {
        uint i = tiles[tileIdx].indices[k];
        vec3 Lvec = uScene.lights[i].posRadius.xyz - inWorldPos;
        float distSq = dot(Lvec, Lvec);
        float radius = uScene.lights[i].posRadius.w;
        float rSq = radius * radius;
        if (distSq < rSq) {
            float atten = 1.0 - distSq / rSq;
            atten = atten * atten;
            vec3 L = Lvec * inversesqrt(max(distSq, 0.04));
            vec3 lcol = uScene.lights[i].colorIntensity.rgb * uScene.lights[i].colorIntensity.w;
            lit += eval_ggx_brdf(N, V, L, albedo, rough, metallic) * lcol * atten * 2.15;
        }
    }

    vec3 hdr = lit + em * uScene.themeParams.w;

    // Atmospheric Depth Fog
    float camDist = length(uScene.cameraPosAndTime.xyz - inWorldPos);
    float heightFade = exp(-max(inWorldPos.y, 0.0) * 0.18);
    float fogAmt = 1.0 - exp(-max(camDist - 11.5, 0.0) * uScene.fogColorAndDensity.w * (0.45 + 0.55 * heightFade));
    hdr = mix(hdr, uScene.fogColorAndDensity.rgb * 1.05, clamp(fogAmt, 0.0, 0.72));

    // Brief Parry / Overdrive screen flash
    float flash = float(uScene.lightCountAndPad.w) / 1000.0;
    hdr += vec3(0.45, 0.55, 0.65) * clamp(flash, 0.0, 0.55);

    vec3 mapped = aces_tonemap(hdr);
    outColor = vec4(pow(mapped, vec3(1.0 / 2.2)), 1.0);
}
