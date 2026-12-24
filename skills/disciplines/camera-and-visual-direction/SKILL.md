---
name: camera-and-visual-direction
description: Direct 6 handheld-ready camera rigs, motion-sickness-free camera transitions, gentle FOV dynamics, OLED 3-tier figure-ground separation, silhouette outlines, and clean VFX color harmony for 6-to-7 inch 1080p screens.
layer: discipline
---

# Camera & Visual Direction Discipline

Handheld screens (`6"–7"` 1080p OLED) punish muddy dark scenes, washed-out pastel-on-pastel soup, jarring camera snaps, and noisy backgrounds. Direct every scene for instant 0.2-second visual comprehension across ANY genre.

## 6 Canonical Handheld Camera Rigs
1. **2.5D Action / Platformer Follow**: Slight horizontal velocity look-ahead (`+vx * 0.14`), gentle vertical deadzone (`y * 0.35`), critically damped tracking, FOV `38–44°`.
2. **1v1 Fighting Stage Rig**: Midpoint tracking between combatants, clamped zoom distance `[min_dist, max_dist]` as fighters close/separate, plus scripted **Super Freeze** close-up orbit for ultimates.
3. **Arcade Racing / Runner Chase Rig**: Centered (`z = 0`), elevated horizon chase cam (`height ~4.0–4.6m`, `dist ~7.5–8.5m`, generous forward look-ahead) so upcoming hazards never slam into the lens; subtle lateral drift lag where turning applies.
4. **Top-Down / Isometric ARPG & Twin-Stick**: Pitch `42–55°`, subtle aim-direction offset (`right_stick * 1.4m`) so threats ahead are always visible.
5. **Third-Person Orbit ARPG**: Shoulder offset with right-stick orbit + soft auto-align when moving + lock-on target framing (`[R3]` / `[L2]`).
6. **Fixed Diorama / Board (Tactics / Card / Puzzle / Rhythm)**: Clean orthographic or narrow-FOV (`28–36°`) framing with 100% of playable board inside safe margins.

## Motion-Sickness-Free Camera Dynamics & Transitions
1. **Gentle FOV Glides Only**: Never jump FOV abruptly (`> 6°` or `> 4 Hz` underdamped) during boosts, sprints, or dashes — sudden wide-angle pops feel jarring on handhelds. Cap speed/action FOV ramps to **`+2° to +5°`** using a critically damped spring (`2.0–2.5 Hz`, `zeta = 1.0`, ~`0.35–0.40s` smooth ramp, zero overshoot).
2. **Spherical Orbit Perspective Switching**: When blending between distinct angles (e.g., Side ↔ Rear Chase, Exploration ↔ Lock-On), **NEVER linearly lerp Cartesian eye positions** (cuts diagonally through level geometry) and never use fast springs (`> 2 Hz`). Use **critically damped `1.0–1.3 Hz` (`~0.6–0.75s`) + smoothstep constant-radius spherical azimuth rotation**.
3. **No Rhythmic Camera Pumping**: Never couple musical beat pulses directly to camera zoom/distance (induces motion fatigue); express rhythm via lighting, shaders, props, and character animation instead.
4. **Unobstructed Sightlines**: Never allow thick decorative foreground arches, pillars, or trees to cross between the camera and the playable focal plane; lower, fade, or retract near-camera props automatically in side/isometric rigs.

## 3-Tier Figure-Ground Separation & Color Discipline
1. **Background Layer (Receding)**: Lower saturation by `25–35%`, dampen specular highlights, and blend `30–60%` atmospheric depth fog so scenery supports the mood without competing with gameplay.
2. **Playable Ground / Track Layer (Grounding)**: Maintain clear lane/edge markers and calm surface glare (~5–8% below pure white) so actors, shadows, and ground telegraphs never wash out.
3. **Foreground Gameplay Layer (Unmistakable Pop)**:
   - **Never disable silhouette outlines on emissive/glowing items**: Keep crisp, hue-harmonized dark contours on ALL interactive foreground actors, collectibles, powerups, and hazards so bright collectibles never melt into bright skies or ice/cloud biomes.
   - **Hue Contrast Discipline**: Pick collectible hues that contrast sharply against dominant sky/environment tones (e.g., warm gold/amber + dark-contrast halo against cool skies/biomes); reserve vivid crimson/magenta strictly for danger telegraphs and hazards.
   - **Dynamic Contact Drop Shadows**: Always project a grounded contact shadow directly beneath the player entity onto the nearest surface below (scaling with height above ground) so hero position and jump landing height are immediately legible.
4. **Clean VFX Color Mixing**: Never alpha-blend complementary colors (e.g., cyan + orange) over bright backgrounds (linear mixing cancels into muddy gray/black smoke). Use analogous high-luminance palettes with bright cores for fire, energy, and speed trails.
