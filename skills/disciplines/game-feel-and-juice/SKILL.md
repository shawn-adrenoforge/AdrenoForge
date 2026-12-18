---
name: game-feel-and-juice
description: Apply cross-genre game feel ("juice") — hitstop, directional camera recoil & zoom-punch, squash-and-stretch, input buffering, coyote time, cancel windows, and readable impact feedback.
layer: discipline
---

# Game Feel & Juice Discipline

Great handheld games feel alive on the very first button press. Apply these cross-genre techniques systematically (adapt intensity to the genre — crisp & snappy for fighters/platformers, gentle & tactile for puzzles/cozy sims).

## The 6 Pillars of Tactile Feel
1. **Input Forgiveness (Controls Never Drop)**:
   - **Input Buffer (`120–180 ms`)**: Buffer attack, jump, dash, or card confirm presses right before recovery ends (`input.buffer("action", 0.16)`).
   - **Coyote Time (`90–130 ms`)**: Allow jumps briefly after leaving a ledge (`input.refreshCoyote(...)`).
   - **Cancel Windows**: Let players cancel attack recovery into Dodge (`[B]`), Parry (`[L1]`), or Jump-Cancel after launchers so combat feels responsive rather than sluggish.
2. **Anticipation → Contact → Follow-Through**:
   - Every strong action needs a visible **windup (50–100 ms)**, an unmistakable **active peak**, and a **settle frame**. Never teleport instantly from idle to damage.
3. **Hitstop / Freeze-Frames**:
   - Light strike: `45–60 ms`; Heavy launcher: `75–90 ms`; Finisher / Perfect Parry / KO: `95–140 ms`.
   - Freeze animation & physics during hitstop while vibrating struck targets at 50Hz and keeping contact VFX (`ImpactStar3D`) at peak luminance.
4. **Directional Camera Feedback**:
   - Combine **Trauma Shake** (`juice.cameraShake`) with **Directional Camera Kick** along the blow/boost vector (`camera_kick_x/y`) and **Micro Zoom-Punch** (`camera_zoom_punch` or FOV kick on racing boost).
5. **Elastic Squash & Stretch**:
   - Jump launch (`squash_y = 1.22`), landing (`0.78`), heavy slam compression (`0.65`), uppercut stretch (`1.26`), decaying back to `1.0` smoothly via exponential spring.
6. **Multi-Channel Confirmation**:
   - Every meaningful player event (hit, parry, drift lock, card play, match-3 cascade, rhythm perfect, catch fish) MUST confirm across at least **3 channels**: Visual flash/starburst + Layered SFX + Linear Haptics.
