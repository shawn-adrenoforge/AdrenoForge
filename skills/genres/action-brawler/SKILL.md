---
name: action-brawler
description: Compositional genre skill for side-view or 3D melee action brawlers, hack-and-slash, and parry-focused boss rush games (DMC / Sekiro / Neon Rain Harbor style) on AdrenoForge.
layer: genre
---

# Genre Skill: Action Brawler & Hack-and-Slash

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `engine/adreno-physics-animation`, `engine/adreno-audio-haptics`, `disciplines/game-feel-and-juice`, `disciplines/ai-and-encounters`.

## Canonical Handheld Controls & Camera
- **Camera**: 2.5D Action Follow (or 3D Orbit with Lock-On) + directional impact kick & micro zoom-punch.
- **Controls**: `Left Stick/D-Pad` Move | `A` Jump / Double Jump / Jump-Cancel | `X` 4-Hit Combo / Air Juggle / Air Slam | `B` Invulnerable Dash (Cancel) | `L1` Perfect Parry (Cancel) | `Y` Overdrive Ultimate | `Select` Telemetry.

## Mandatory Genre Mechanics
1. **Startup → Active Contact → Follow-Through Combo**: 3–4 escalating ground strikes ending in a Launcher (`Hit 3`) and Guard-Crush Ground-Bounce Finisher (`Hit 4`).
2. **Aerial Loop**: Jump-cancel out of Launcher into 2 mid-air juggle slashes + downward plasma/earth cleave.
3. **Defensive Counterplay**: Perfect Parry (`160–180 ms` window) refills energy, breaks posture, and triggers golden shockwave + heavy hitstop; Shielded enemies deflect light hits with metallic clang + hero recoil.
4. **Interactive Arena Physics**: Jolt destructible crates, explosive fuel barrels, wall-bounce, and 7-part Ragdoll KO on lethal blow.
5. **Wave & Boss Cadence**: 3 escalating enemy-triangle waves + multi-phase Boss with Posture Bar and Phase 2 Overheat.

## Automated Playtest Scenario
1. Press `[A]` from Title → verify low martial-arts `CombatIdle` stance.
2. Advance into range → execute `[X] → [X] → [X] → [A] → [X]` → capture active starburst contact, airborne juggle, and slam bounce.
3. Verify zero broken limbs, crisp shadows, `<= 8.33 ms` (120Hz) or `<= 16.67 ms` (60Hz).
