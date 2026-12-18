---
name: adreno-gpu-pbr-budget
description: Enforce Qualcomm Adreno 740 TBDR GPU architecture best practices — single-pass 4x MSAA on-chip GMEM, PRE_ROT_90 pre-rotation, ASTC 4x4/6x6 textures, meshoptimizer ACMR, LRZ, FP16 mediump, and strict 60/120 FPS frame budgets.
layer: engine
---

# Adreno 740 GPU & PBR Budget Skill

AdrenoForge targets Qualcomm Adreno 7xx+ Tile-Based Deferred Rendering (TBDR) GPUs. Follow these hardware rules whenever editing shaders, render passes, lighting, particles, or scene complexity.

## Adreno TBDR Architecture Rules
1. **Keep 4× MSAA & Depth 100% On-Chip (GMEM)**:
   - Allocate MSAA color & depth with `VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT` via **VMA**.
   - Use `LOAD_OP_CLEAR` + `STORE_OP_DONT_CARE` on MSAA attachments, resolving directly to the swapchain image in a single render pass.
   - Target `>= 55%` (typically `~70%`) estimated DDR bandwidth savings.
2. **Hardware Pre-Rotation (`PRE_ROT_90`)**:
   - Always query `VkSurfaceCapabilitiesKHR::currentTransform` and pre-rotate in projection/UI shaders rather than forcing SurfaceFlinger GPU composition rotation.
3. **Hardware ASTC Compression**:
   - All 2D/3D PBR albedo & normal maps MUST be baked offline with `astc-encoder` into `VK_FORMAT_ASTC_4x4_UNORM_BLOCK` (hero/UI/critical detail) or `ASTC_6x6` (environment tiles) — saves **75%–88% VRAM & texture bandwidth** vs RGBA8.
4. **Precision & Early-Z (LRZ)**:
   - Use `mediump` (FP16) for colors, normals, UVs, and lighting math to unlock Adreno's 2× FP16 ALU throughput. Keep world positions and shadow matrix projections in `highp` (FP32).
   - Avoid `discard` in opaque PBR passes so Adreno's Low-Resolution Z (LRZ) pass stays enabled.
5. **Adreno Vertex Cache (`meshoptimizer`)**:
   - Run `meshopt_optimizeVertexCache`, `meshopt_optimizeOverdraw`, and `meshopt_optimizeVertexFetch` on every imported `.glb` mesh (proven ACMR reduction `0.96 -> 0.71` on `hero_soldier.glb`).

## Hard Frame Budgets (1080p OLED Handheld)

| Target Mode | GPU Frame Budget | Max Opaque Tris | Max Active Lights (64×64 Tiled) | Max GPU Compute Particles | Shadow Map |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **120 Hz Esports** (Fighting / Action / Rhythm) | `<= 7.5 ms` | `<= 45,000` | `<= 64` | `<= 16,000` | `2048×2048` 1-pass PCF |
| **60 Hz Showcase** (RPG / Racer / Diorama) | `<= 14.5 ms` | `<= 90,000` | `<= 96` | `<= 32,000` | `2048×2048` 1-pass PCF |

## Profiling Discipline
- Measure first with Vulkan GPU timestamps (`smooth_gpu_ms`), `VmaTotalStatistics`, and `/sys/class/kgsl/kgsl-3d0/{clock_mhz,temp}`.
- Toggle `[Select]` for the live Dear ImGui 12-Engine Telemetry Overlay to verify CPU (Jolt μs) vs GPU (ms) bottleneck before optimizing.
