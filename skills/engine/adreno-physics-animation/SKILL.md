---
name: adreno-physics-animation
description: Engineer visceral Jolt Physics v5.2.0 rigid bodies, ragdolls, character pushboxes, VehicleConstraint cars, and ozz-animation ARM64 NEON SIMD skeletal BlendingJob combat/movement clips.
layer: engine
---

# Adreno Physics (Jolt v5.2) & Skeletal Animation (ozz-animation) Skill

You bridge raw math and **visceral physical weight ("拳拳到肉" / weighty chassis / grounded footwork)** using AdrenoForge's native Jolt Physics v5.2.0 and ozz-animation NEON SIMD subsystems.

## Jolt Physics v5.2.0 Standards
1. **Body Discipline**:
   - Keep active dynamic bodies `<= 80` per combat arena (`< 1 ms` CPU on Snapdragon 8 Gen 2).
   - Always give characters a physical **Pushbox** so bodies collide rather than phasing like ghosts (except during explicit invulnerable dash/roll or airborne states).
   - Use Jolt NarrowPhase `raycast_ground()` so characters can land and stand cleanly on stacked dynamic crates or moving platforms.
2. **Genre Physics Modes**:
   - **Action / Fighting**: Dynamic props (crates, explosive barrels), directional impact sparks, wall-bounce, ground-bounce (`vy` rebound + ripple), and 7-part articulated **Ragdoll KO** on lethal blow.
   - **Racing**: Use Jolt's native `VehicleConstraint` + `WheeledVehicleController` (4-wheel suspension spring/damper, lateral slip curve for controllable drift, anti-roll bars, angular damping against unintended rollover).
   - **Platformer / Party**: Fixed `1/60s` substepping, swept/CCD collision for fast projectiles, tunable coyote time & variable gravity (`fall_gravity = 1.6× rise_gravity`).

## ozz-animation NEON SIMD Standards
1. **Multi-Keyframe Full-Body Articulation**:
   - Never animate only arms/wrists while hips and knees stay frozen. Every martial-arts, run, jump, or recoil clip MUST articulate **hips (drop/leap/lunge) → thighs/knees (bent athletic load) → spine/chest (S-curve torque) → head (counter-rotated eyes-locked on target) → shoulders/elbows/wrists**.
2. **Smooth Per-Entity `ozz::animation::BlendingJob`**:
   - Track per-entity previous/current clips (`SceneAnimBank`): use fast `60–75 ms` cubic cross-fades for attack/recoil snaps and `120–150 ms` fades when returning to `CombatIdle` or blending `Idle ↔ Run` proportionally to horizontal velocity.
3. **True Startup → Active Contact → Follow-Through Sync**:
   - Delay active damage/knockback/hitstop by `50–100 ms` after button press so contact erupts on the exact frame the blade/fist intersects the target.
   - Freeze `anim_dt = 0` during hitstop while vibrating struck bodies at ~50Hz and applying directional `impact_squash`.
   - Maintain distinct directional victim recoil clips (`Recoil_Gut`, `Recoil_Uppercut`, `Recoil_SlamBounce`).
