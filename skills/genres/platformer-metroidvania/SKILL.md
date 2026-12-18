---
name: platformer-metroidvania
description: Compositional genre skill for precision 2.5D/3D platformers and Metroidvania exploration games (Celeste / Hollow Knight style) with variable jump height, coyote time, wall-jump, and ability-gated maps.
layer: genre
---

# Genre Skill: Precision Platformer & Metroidvania

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `disciplines/game-feel-and-juice`, `disciplines/procedural-gen-levels`, `disciplines/camera-and-visual-direction`, `disciplines/progression-economy-save`.

## Canonical Handheld Controls & Camera
- **Camera**: 2.5D Side-Scroller with horizontal look-ahead, grounded vertical lock (only shifts vertically on landing or ledge peak so platforms stay readable), and room-bound clamping.
- **Controls**: `Left Stick/D-Pad` Move | `A` Variable Jump / Wall-Jump / Double Jump | `B` Air Dash | `X` Slash / Pogo Strike | `L1` Map Overlay | `Start` Pause / Instant Retry Room.

## Mandatory Genre Mechanics
1. **S-Tier Jump Curve**:
   - **Variable Jump Height**: Releasing `[A]` early cuts upward velocity (`vy *= 0.48`) for surgical short hops.
   - **Asymmetric Gravity**: Falling gravity `1.55–1.75×` rising gravity, with slight apex hang-time reduction (`0.75×` near `|vy| < 1.2`) for razor-sharp mid-air control.
   - **Coyote Time (`110 ms`) + Jump Buffer (`140 ms`) + Corner Correction** (nudge head past 4–8px ceiling corners instead of bonking).
2. **Wall Slide & Wall Jump**: Controlled friction descent on vertical walls + crisp angled launch away from wall with brief horizontal lock (`120 ms`) so players cannot cheese infinite climb on one wall without skill.
3. **Metric-Verified Gaps & Ability Gating**: Every platform gap stays `<= 80%` of jump/dash reach; Metroidvania ability gates (Double Jump, Air Dash, Wall Cling) are visibly marked and verified soft-lock free.
4. **Zero-Friction Retry**: Hazard/spike death respawns at the room's safe checkpoint in `< 0.45s` with crisp dissolve + audio cue (never boot back to Title Screen!).

## Automated Playtest Scenario
1. Run jump calculator check: verify short-hop vs full-hold height ratio and coyote jump after ledge exit.
2. Execute full room traversal (jump → wall-jump → dash → checkpoint → hazard respawn) and verify zero stuck corners or camera jitters.
