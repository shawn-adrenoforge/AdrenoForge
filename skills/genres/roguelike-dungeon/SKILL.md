---
name: roguelike-dungeon
description: Compositional genre skill for run-based top-down or side-view roguelike dungeon crawlers (Hades / Binding of Isaac style) with seeded room graphs, 3-pick build synergies, permadeath, and meta-progression.
layer: genre
---

# Genre Skill: Roguelike Dungeon Crawler

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `disciplines/procedural-gen-levels`, `disciplines/progression-economy-save`, `disciplines/ai-and-encounters`, `disciplines/game-feel-and-juice`.

## Canonical Handheld Controls & Camera
- **Camera**: Top-Down / Isometric (`45°–55°` pitch) with subtle aim lead, OR 2.5D side-scrolling room camera.
- **Controls**: `Left Stick` Move | `X` Primary Attack | `Y` Special / Cast | `B` I-Frame Dash | `A` Interact / Confirm Relic | `L1/R1` Cycle Boon/Relic Details | `Start` Build Summary & Pause.

## Mandatory Genre Mechanics
1. **Seeded Run Architecture**: Deterministic `runSeed` generates a connected room graph (`Start → Combat → Boon/Shop → Elite → Boss`) with guaranteed BFS reachability and zero soft-locks.
2. **Room Lock & Reward Loop**: Entering a combat room locks exits until cleared; clearing spawns a readable reward pedestal (3 mutually exclusive Boons/Relics with distinct synergies — never plain linear stat clones).
3. **Composable Build Synergies**: Use stat modifier stacks + event hooks (`onHit`, `onDash`, `onKill`, `onCrit`) so relics combine into wild builds (e.g., *Dash leaves lightning* + *Lightning chains on crit*).
4. **Permadeath + Meta-Progression**: Death summarizes run stats (seed, rooms cleared, build icons, cause of death), banks meta-currency atomically to local save, and offers 1-button New Run (`[A]`).
5. **3D Recast NavMesh Pathing**: Enemies route cleanly around dungeon pillars, lava pits, and destructible urns.

## Automated Playtest Scenario
1. Generate 5 distinct seeds; assert every floor graph reaches the Boss room with zero isolated rooms.
2. Clear Room 1 → pick Relic via D-pad + `[A]` → verify stat modifier applies in Room 2 → verify Death → 1-button restart resets run HP/room while preserving meta-currency.
