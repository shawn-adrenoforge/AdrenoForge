---
name: shooter-twin-stick
description: Compositional genre skill for twin-stick bullet-hell shooters, horde survivors (Vampire Survivors / Brotato style), and 3D third-person shooters with pooled projectiles, crisp aim assist, and explosive feedback.
layer: genre
---

# Genre Skill: Twin-Stick Shooter, Horde Survivors & 3D TPS

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `engine/adreno-gpu-pbr-budget`, `disciplines/game-feel-and-juice`, `disciplines/ai-and-encounters`, `disciplines/progression-economy-save`.

## Canonical Handheld Controls & Camera
- **Camera**: Top-Down / Angled Arena (`48°–58°` pitch) with aim-direction offset (`right_stick * 1.5m`) OR Over-Shoulder 3D TPS with ADS zoom (`L2`).
- **Controls**: `Left Stick` Move | `Right Stick` 360° Aim (or Auto-Aim toggle for Survivors mode) | `R2 / R1` Fire | `L1 / B` Dodge Roll (i-frames) | `X` Reload / Active Gadget | `Y` Screen-Clear Overdrive.

## Mandatory Genre Mechanics
1. **Zero-Allocation Projectile & Enemy Pooling**: Pre-allocate fixed pools (up to 512 bullets, 128 enemies) inside EnTT/Luau tables so intense bullet-hell waves run at rock-solid 60/120fps with zero GC/memory spikes.
2. **Readable Bullet Hierarchy**: Player shots = cool cyan/gold; Enemy bullets = high-contrast glowing crimson/magenta with white core + clear smaller player hurtbox (`65%` of visual torso) for fair grazing.
3. **Gun Feel & Recoil**: Muzzle flash point light (`vfx.flashLight`), shell/spark burst, subtle opposite recoil push, reload rhythm bar, and satisfying enemy shatter + XP gem magnet pickup cascade.
4. **Weapon Evolution / Loadout**: Support at least 3 distinct weapon archetypes (Rapid Pulse, Spread Shotgun, Piercing Railgun) + Survivors-style level-up 3-choice upgrade modal.
5. **Wave Director**: Dynamic spawn budget pacing that mixes swarmers, snipers, chargers, and bullet-pattern Elites without spawning inside the player's immediate safety radius (`>= 6m`).

## Automated Playtest Scenario
1. Stress-test peak wave (60 enemies + 200 active projectiles) on Odin 2 / simulator; assert `GPU <= 8.33 ms` (120Hz) or `<= 16.67 ms` (60Hz).
2. Verify twin-stick aiming, dodge roll i-frames through bullets, level-up upgrade selection via D-pad + `[A]`, and zero off-screen unfair spawns.
