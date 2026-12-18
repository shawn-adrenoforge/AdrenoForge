---
name: cozy-sim-party
description: Compositional genre skill for cozy life/fishing/farming/crafting sims and hilarious Jolt-physics party minigames with day-night atmospheres, tactile minigame loops, and local save persistence.
layer: genre
---

# Genre Skill: Cozy Life Sim & Jolt Physics Party Minigames

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `engine/adreno-physics-animation`, `disciplines/camera-and-visual-direction`, `disciplines/progression-economy-save`, `disciplines/handheld-ui-controls`.

## Canonical Handheld Controls & Camera
- **Camera**: Warm Diorama / Angled 3D Island (`34°–42°` pitch, golden-hour dusk lighting transitions) for Cozy Sims; Dynamic multi-actor framing arena for Physics Party games.
- **Controls**:
  - *Cozy Sim*: `Left Stick` Walk/Boat | `A` Primary Tool / Cast / Harvest / Talk | `X` Quick Wheel / Bag | `L1/R1` Cycle Equipped Tool | `Y` Journal / Orders | `Start` Save & Sleep.
  - *Physics Party*: `Left Stick` Move | `A` Jump | `X` Grab / Throw (Jolt constraint!) | `B` Dive / Tackle | `Y` Emote.

## Mandatory Genre Mechanics
1. **Cozy Sim Core Loop (Relaxing Yet Tactile)**:
   - **Day-Night & Weather Cycle**: Smooth directional light & sky tint progression (`Dawn → Noon → Golden Dusk → Starry Night`), with rare fish/crops/events tied to time & weather (e.g., *rare fish bite at dusk or rain*).
   - **Tactile Micro-Minigame**: Make gathering/fishing feel genuinely fun with handheld haptics (tension bar + gentle rod-pull linear vibration + splash water ripples via Jolt `spawn_ripple`).
   - **Craft / Order / Upgrade Loop**: Sell or fulfill village orders → upgrade gear (better rod, larger boat, cozy camp props) → save atomically on sleep or manual save.
2. **Jolt Physics Party Minigame Loop**:
   - Lean hard into **Jolt Physics v5.2.0** comedy: ragdoll tumbles, grab-and-toss physics props, tipping platforms, bouncy hazards, 60-second chaotic rounds with instant leaderboard + 1-button Next Round (`[A]`).
3. **Cozy Audio & Visual Polish**: Warm ambient beds (gentle harbor waves, rain patter, campfire crackle), pastel-to-amber lighting contrast, zero stressful timers unless explicitly in Party mode.

## Automated Playtest Scenario
1. *Cozy*: Walk to dock → cast line (`[A]`) → complete catch tension minigame → verify item added to bag → sell/upgrade → sleep/save and verify persistence.
2. *Party*: Spawn 4 physics actors + props → run 60s round with throws/knockbacks → verify zero physics NaN explosions and clean round reset.
