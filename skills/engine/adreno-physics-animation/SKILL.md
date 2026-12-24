---
name: adreno-physics-animation
description: Engineer visceral Jolt Physics v5.2.0 rigid bodies, ragdolls, complete 4-sided swept kinematic controllers, moving-platform coupling, automated physics invariant tests, and ozz-animation ARM64 NEON SIMD skeletal BlendingJob clips.
layer: engine
---

# Adreno Physics (Jolt v5.2) & Skeletal Animation (ozz-animation) Skill

You bridge raw math and **visceral, honest physical weight** using AdrenoForge's native Jolt Physics v5.2.0, custom kinematic character controllers, and ozz-animation NEON SIMD subsystems.

## 1. Jolt Physics v5.2.0 Standards
1. **Body Discipline**:
   - Keep active dynamic bodies `<= 80` per combat arena (`< 1 ms` CPU on Snapdragon 8 Gen 2).
   - Always give actors a physical **Pushbox** so bodies collide rather than phasing like ghosts (except during explicit invulnerable dodge/roll frames).
   - Use Jolt NarrowPhase `raycast_ground()` or swept queries so characters stand cleanly on stacked dynamic props or moving platforms.
2. **Genre Physics Modes**:
   - **Action / Fighting**: Dynamic props (crates, explosive barrels), directional impact sparks, wall-bounce, ground-bounce (`vy` rebound + ripple), and articulated **Ragdoll KO** on lethal blow.
   - **Racing**: Use Jolt's native `VehicleConstraint` + `WheeledVehicleController` (4-wheel suspension spring/damper, lateral slip curve, anti-roll bars, angular damping) or coupled kinematic + Jolt debris/pistons for arcade runners.
   - **Platformer / Party**: Fixed `1/60s` or `1/120s` substepping, swept/CCD collision for fast actors/projectiles, tunable coyote time & variable jump height.

## 2. Kinematic Controller & Solid Geometry Integrity Checklist
Whenever a game pairs Jolt rigid bodies with a custom kinematic character/vehicle controller (for tight platformer/arcade feel), **NEVER ship one-way top-only collision on thick 3D solid geometry**. Enforce all 6 invariants:
1. **Complete 4-Sided Swept AABB**: Track pre-step `(prev_x, prev_y) → (x, y)` every fixed step:
   - **Top surface**: Swept crossing check so high-speed slams/falls (e.g., `-26 m/s`) NEVER tunnel through thin slabs.
   - **Underside surface**: Jumping upward into the bottom of a thick solid slab MUST trigger a solid **head-bonk rebound** (cancel jump-hold, bounce downward, trigger thud SFX/haptics) — never pass upward through solid blocks unless explicitly styled as thin one-way pass-through platforms.
   - **Vertical front/side walls**: Hitting an unbreakable vertical wall MUST stop/recoil honestly (cancel dash/boost + backward bounce + impact feedback) — never teleport the actor onto the roof. Smooth climb-over requires explicit **3D ramp/slope geometry** with continuous slope-height + pitch math.
2. **Moving Platform Coupling**: Record `prev_x / prev_y` on moving slabs before advancing them; apply the slab's exact `(dx, dy)` delta to any grounded rider before gravity/jump runs so riders never jitter or detach on descending elevators.
3. **Per-Step Grounded Reset**: Reset `grounded = false` every fixed step before surface contact resolution so walking/driving off any ledge immediately enters airborne state & starts `coyote_timer`.
4. **Gravity-Direction Symmetry**: If a game includes inverted or directional gravity, symmetrically swap landing vs. head-bonk surfaces (`grav > 0` vs. `grav < 0`).
5. **Spring Unit Hygiene**: Document clearly whether spring-damper helpers take **Hz** (`omega = 2*pi*f`) or **rad/s** — passing `5–14` to a Hz parameter snaps in `0.03–0.15s` and causes visual whiplash!
6. **Mandatory Headless Physics Regression Tests (`--test-physics`)**: Encode every movement/collision invariant (short vs. long jump, edge-triggered no-repeat-hop, double jump, ramp climb, solid wall recoil, underside head-bonk, high-speed anti-tunnel, ledge drop-off) as automated assertions run on every build.

## 3. ozz-animation NEON SIMD Standards
1. **Multi-Keyframe Full-Body Articulation**:
   - Never animate only arms/wrists while hips and knees stay frozen. Every martial-arts, run, jump, or recoil clip MUST articulate **hips → thighs/knees → spine/chest → head → shoulders/elbows/wrists**.
2. **Smooth Per-Entity `ozz::animation::BlendingJob`**:
   - Use fast `60–75 ms` cubic cross-fades for attack/recoil snaps and `120–150 ms` fades when returning to idle or velocity-blending `Idle ↔ Run`.
3. **True Startup → Active Contact → Follow-Through Sync**:
   - Delay active damage/knockback/hitstop by `50–100 ms` after button press so contact erupts on the exact frame of intersection; freeze `anim_dt = 0` during hitstop.
