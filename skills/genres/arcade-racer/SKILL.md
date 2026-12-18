---
name: arcade-racer
description: Compositional genre skill for arcade racing, karting, and touge drift games using Jolt Physics VehicleConstraint, spline tracks, controllable drift-boost, ghost runs, and dynamic FOV chase camera.
layer: genre
---

# Genre Skill: Arcade Racer, Kart & Touge Drift

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `engine/adreno-physics-animation`, `engine/adreno-audio-haptics`, `disciplines/camera-and-visual-direction`, `disciplines/procedural-gen-levels`, `disciplines/progression-economy-save`.

## Canonical Handheld Controls & Camera
- **Camera**: Elastic Chase Cam with lateral drift-angle lag + dynamic FOV boost (`58° → 74°`) + rear-view look (`[L1]`).
- **Controls**: `R2 / A` Throttle | `L2 / X` Brake & Reverse | `Left Stick` Steer | `B` Handbrake / Drift Initiate | `Y / R1` Nitro Boost / Item | `Select` Telemetry + Tweak Sliders.

## Mandatory Genre Mechanics
1. **Jolt `VehicleConstraint` Chassis**: 4-wheel suspension spring/damper, anti-roll stability (no accidental flipping on flat curbs), tunable rear tire lateral slip curve so initiating drift (`B` + steer) holds a controllable counter-steer slide.
2. **Clean-Line Reward Over Wall-Riding**: Wall scrape MUST incur strong speed penalty + sparks + haptic grind, while holding a clean drift through an apex charges Mini-Turbo / Nitro exit boost.
3. **Spline Track + Ordered Checkpoints**: Closed Catmull-Rom track with clear chevron corner signs, braking boards before hairpins, optional high-risk shortcut that cannot skip sequential checkpoints.
4. **Ghost Replay & Instant Restart**: Record compact position/yaw keyframes (`10 Hz`) of the player's fastest run; render translucent ghost car + live split delta (`-0.42s`); preserve best lap times across 1-button instant restart.
5. **Continuous RPM & Tire Audio**: Synthesize engine pitch/harmonics from wheel RPM + tire screech filtered noise scaled by lateral slip angle.

## Automated Playtest Scenario
1. Run 3 corner strategies on the sharpest hairpin: early brake, drift apex, and guardrail wall-ride — verify clean drift exits fastest and wall-riding loses time.
2. Verify shortcut does not break lap counter, instant restart preserves best ghost, and `GPU <= 14.5 ms` (60fps) or `<= 7.5 ms` (120fps).
