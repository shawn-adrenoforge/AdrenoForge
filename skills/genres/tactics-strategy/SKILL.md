---
name: tactics-strategy
description: Compositional genre skill for grid/hex turn-based tactical SRPGs (Fire Emblem / Into the Breach style) and 3D tower defense games with elevation, action points, path previews, and wave economy verification.
layer: genre
---

# Genre Skill: Turn-Based Tactics (SRPG) & Tower Defense

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `disciplines/handheld-ui-controls`, `disciplines/ai-and-encounters`, `disciplines/progression-economy-save`, `disciplines/camera-and-visual-direction`.

## Canonical Handheld Controls & Camera
- **Camera**: Isometric 3D Diorama (`36°–45°` pitch) with `Right Stick` pan, `L1/R1` 90° camera snap rotation, and automatic smooth pan to active enemy turns.
- **Controls**: `D-Pad / Left Stick` Snap Tile Cursor | `A` Select Unit / Confirm Action / Build Tower | `B` Undo Move / Cancel | `X` Inspect Enemy Range / Stats | `Y` End Turn / Start Next Wave (or 2× Speed toggle) | `L2/R2` Cycle Idle Units.

## Mandatory Genre Mechanics
1. **Crystal-Clear Tactical Overlays**:
   - Blue glowing tiles = reachable movement range; Red tiles = attack/threat zone; Yellow arrows = exact enemy planned path or push-collision preview (*Into the Breach* clarity!).
2. **Terrain & Positioning Matter**:
   - At least 3 meaningful tile traits (High Ground `+25% dmg/range`, Cover `-30% dmg`, Hazard/Water/Chokepoint) that reward tactical placement.
3. **Preview Before Commit (Zero Regret UX)**:
   - Before confirming an attack or tower placement, show exact **Forecast Box** (`HP 45 → 12`, `Crit 15%`, `Counter dmg`, or Tower DPS/Range ring) and allow `[B]` Undo Move before attacking.
4. **Tower Defense Mode Specifics**:
   - Dynamic pathing check (never allow towers to completely wall off spawn-to-goal), distinct enemy counters (Armored / Swarm / Flying), and verified wave-gold economy curve.
5. **Fast Enemy Turn Pacing**: Support holding `[A]` or toggling `2×` speed so enemy turns never drag.

## Automated Playtest Scenario
1. Navigate tile grid purely via `D-Pad + [A]/[B]` — verify cursor never leaves board bounds and Undo restores exact tile & AP.
2. Verify enemy AI chooses legal targets, forecast math matches actual applied damage, and win/loss triggers cleanly.
