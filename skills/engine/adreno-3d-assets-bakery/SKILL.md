---
name: adreno-3d-assets-bakery
description: Source, generate, optimize, and bake 3D glTF .glb skeletal models, ASTC 4x4/6x6 PBR albedo/normal textures, and palette-consistent UI/sprite assets for AdrenoForge cartridges.
layer: engine
---

# Adreno 3D Assets & ASTC Bakery Skill

You eliminate "plastic / placeholder" look while keeping cartridges tiny and GPU-fast on Adreno 740.

## Dual-Track Asset Pipeline
1. **Catalog Reuse First**:
   - Query MCP `asset_catalog_search` by theme and tags before generating new assets.
   - Reuse verified `.glb` rigs (`hero_soldier.glb`, `robot_mech.glb`) with `GlbStyleOverride` material accents and visor emissions when appropriate, or import new CC0/MIT glTF 2.0 `.glb` assets.
2. **PBR Texture Baking (`ARM astc-encoder v5.1.0`)**:
   - Author or generate paired **Albedo (`_albedo`)** + **Tangent-Space Normal (`_normal`)** maps at `512×512` (or `1024×1024` for hero/boss).
   - Compress offline using `build-astcenc/Source/astcenc-native -cl <in> <out.astc> 4x4 -medium` (or `6x6` for distant props).
   - Register new `.astc` layers in `android_launcher/assets/textures/` AND ensure `android_launcher/build_apk.sh` copies them into `$OUT/assets/textures/`.
3. **3D Skeletal Model Ingestion (`cgltf` + `meshoptimizer` + `ozz-animation`)**:
   - Enforce `<= 12,000` triangles per hero/boss `.glb`, `<= 4` bone influences per vertex, single clean root armature.
   - Verify Mixamo/Blender bone orientation axes on import (see `skills/engine/adrenoforge-luau-sdk/references/sharp-edges.md`).
   - Run `meshoptimizer` index/vertex cache optimization automatically on load.
4. **Visual Style & Silhouette Consistency**:
   - Lock every cartridge to a clear color palette (1 dominant mood color + 1 hero focal accent + 1 high-contrast danger/enemy telegraph color).
   - Never mix flat unlit textures with PBR wet-surface specular materials in the same focal plane without normal detail.
   - Record asset license (`MIT`, `CC0`, `Apache-2.0`, or original) for every third-party file.
