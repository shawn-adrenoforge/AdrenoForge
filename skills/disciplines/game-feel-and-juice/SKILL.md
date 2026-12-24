---
name: game-feel-and-juice
description: Apply cross-genre game feel ("juice") — edge-triggered input discipline, hitstop, honest physical impact & shatter feedback, gentle directional camera recoil, squash-and-stretch, input buffering, coyote time, and multi-channel confirmation.
layer: discipline
---

# Game Feel & Juice Discipline

Great handheld games feel alive and physically honest on the very first button press. Apply these cross-genre techniques systematically (adapt intensity to the genre — crisp & snappy for fighters/platformers/racers, gentle & tactile for puzzles/cozy sims).

## The 7 Pillars of Tactile Feel
1. **Input Forgiveness & Edge-Trigger Discipline (Controls Never Drop or Mis-Fire)**:
   - **Strict Edge-Triggered Actions (`was_pressed`)**: Separate initial trigger (`was_pressed`) from held modifiers (`is_down`, such as variable jump height, charge attacks, or flight thrust). Holding a button across landing MUST NEVER cause accidental auto-repeat hops or unwanted re-triggers.
   - **Input Buffer (`120–180 ms`)**: Buffer attack, jump, dash, or confirm presses right before recovery/landing ends (`input.buffer("action", 0.16)`).
   - **Coyote Time (`90–130 ms`)**: Allow jumps briefly after genuinely leaving a ledge (`input.refreshCoyote(...)`).
   - **Cancel Windows**: Let players cancel recovery into Dodge (`[B]`), Parry (`[L1]`), or Jump-Cancel where appropriate so actions feel responsive rather than sluggish.
2. **Anticipation → Contact → Follow-Through**:
   - Every strong action needs a visible **windup (50–100 ms)**, an unmistakable **active peak** with sufficient readable duration (avoid ultra-brief `< 0.7s` boosts/buffs that end before registering), and a **settle frame**. Never teleport instantly from idle to impact.
3. **Physical Consequence & Anti-Ghosting**:
   - **Destructibles during Empowered States**: When dashing, boosting, or using super-armor through breakable hazards/props, **physically shatter or knock them away** (hide intact mesh + launch forward-projected tumbling 3D debris chunks + hitstop + shockwave + crunch audio/haptics) — NEVER ghost silently through obstacles.
   - **Indestructible Solids**: Hitting an unbreakable vertical wall or ceiling MUST produce honest physical feedback (cancel dash/boost, backward recoil or downward head-bonk rebound, impact sparks, heavy thud & haptics) — NEVER magically teleport the player onto the roof. If smooth climb-over is desired, build an explicit physical ramp/slope with matching visual affordance.
4. **Hitstop / Freeze-Frames**:
   - Light strike / shatter: `20–55 ms`; Heavy launcher / wall-slam: `32–85 ms`; Finisher / Perfect Parry / KO: `95–140 ms`.
   - Freeze animation & physics during hitstop while vibrating struck targets and keeping contact VFX at peak luminance.
5. **Restrained Directional Camera Feedback**:
   - Combine damped **Trauma Shake** (`juice.cameraShake`) with subtle **Directional Camera Kick** along the blow/boost vector and gentle **Micro FOV Glide** (`+2° to +5°`, critically damped `2.0–2.5 Hz`, zero sudden zoom-out pop).
6. **Elastic Squash & Stretch + G-Force Lean**:
   - Jump launch (`squash_y = 1.18–1.22`), landing (`0.78–0.84`), heavy slam/wall-bonk compression (`0.65–0.78`), launch wheelie/lean, decaying smoothly via spring-damper.
7. **Multi-Channel Confirmation**:
   - Every meaningful player event (hit, shatter, wall bonk, parry, jump, land, pickup, drift lock, card play, rhythm perfect) MUST confirm across **3 channels**: Visual burst/flash + Layered SFX (matched in duration to the action) + Distinct Linear-Actuator Haptic Waveform.
