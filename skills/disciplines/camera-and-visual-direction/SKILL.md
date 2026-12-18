---
name: camera-and-visual-direction
description: Direct 6 handheld-ready camera rigs, OLED-calibrated contrast, lighting hierarchies, silhouette separation, and environmental storytelling for 6-to-7 inch 1080p screens.
layer: discipline
---

# Camera & Visual Direction Discipline

Handheld screens (`6"–7"` 1080p OLED) punish muddy dark scenes, tiny actors, and noisy backgrounds. Direct every scene for instant 0.2-second visual comprehension.

## 6 Canonical Handheld Camera Rigs
1. **2.5D Action / Platformer Follow**: Slight horizontal velocity look-ahead (`+vx * 0.14`), gentle vertical deadzone (`y * 0.35`), spring-damped tracking (`dt * 6.5`), FOV `36–44°`.
2. **1v1 Fighting Stage Rig (KOF / SF)**: Midpoint tracking between P1 & P2, dynamic zoom distance clamped to `[min_dist, max_dist]` as fighters close in or separate, plus scripted **Super Freeze** close-up orbit for ultimates.
3. **Arcade Racing Chase Rig**: Low elastic chase cam (`height ~1.8m`, `dist ~5.2m`), lateral drift lag so car body yaw shows clearly, dynamic FOV ramp (`58° → 74°`) during turbo/nitro.
4. **Top-Down / Isometric ARPG & Twin-Stick**: Pitch `42–55°`, subtle aim-direction offset (`right_stick * 1.4m`) so threats ahead are always visible.
5. **Third-Person Orbit ARPG**: Shoulder offset with right-stick orbit + soft auto-align when moving + lock-on target framing (`[R3]` / `[L2]`).
6. **Fixed Diorama / Board (Tactics / Card / Puzzle / Rhythm)**: Clean orthographic or narrow-FOV (`28–36°`) framing with 100% of playable board inside safe margins.

## OLED Silhouette & Lighting Hierarchy
1. **3-Tier Value Separation**:
   - **Background** (sky, distant city/mountains): lower contrast, cool atmospheric fog.
   - **Playable Ground** (pier, track, dungeon floor): clear specular cues, wet reflections, readable lane/hazard boundaries.
   - **Foreground Actors & Projectiles**: highest luminance contrast, emissive rim/visor accents, crisp grounded 2K PCF contact shadows so actors never look "pasted on".
2. **Purposeful Lighting Over Noise**:
   - Place key lights on landmarks, streetlamps, player weapon/headlights, and enemy telegraphs — never spam random lights that wash out shadows.
3. **Danger Color Discipline**:
   - Reserve bright **Crimson / Hot Magenta / High-Contrast Amber** strictly for enemy attack telegraphs, hazards, and incoming projectiles.
