---
name: procedural-gen-levels
description: Build seeded procedural dungeons, multi-biome stages, Kishotenketsu set-piece tracks, platformer metric grids, geometric clearance invariants, and automated soft-lock / solvability checks.
layer: discipline
---

# Procedural Generation & Level Design Discipline

Whether authoring hand-crafted stages or generating infinite runs, every playable space must obey player movement metrics, maintain genuine multi-stage variety, and guarantee solvability.

## 1. Player-Metric & Clearance-First Level Design
- Define exact actor bounding metrics before placing any geometry:
  - `actor_half_width`, `actor_standing_height`, `max_jump_height`, `max_jump_distance`, `dash_distance`, `turn_radius`, `tile_size`.
- **Mandatory Safety Margin**: Every required gap, ledge, doorway, or hairpin bend MUST leave a `15–25%` safety margin within those metrics (or be intentionally gated behind an unlockable ability).
- **Overhead & Pass-Under Clearance Invariant**: Any floating slab, moving elevator, or low arch intended to be traversed underneath MUST guarantee `min_underside_y >= actor_standing_top + 0.20m` across its entire oscillation range so solid underside physics never causes unfair crushes.
- **Honest Structural Affordance**: Visually distinguish climbable ramps/slopes (angled geometry + directional cues) from jump-required vertical solid walls (flat bumper/trim edges) and destructible barriers.

## 2. Anti-Reskin Multi-Stage Variety (Kishotenketsu Pacing)
Never generate multiple stages by only swapping sky colors and scaling speed multipliers. Distinct worlds/stages MUST differentiate across 4 axes:
1. **Unique 3D Biome Landmarks & Silhouettes**: Give each world unmistakable macro silhouettes (e.g., Ferris wheels, sky arches, crystal spires, floating ruins, planetary rings, castles) and distinct ground materials.
2. **Hand-Crafted Set-Piece Library**: Compose levels from reusable, distinct **Set-Piece Templates** (e.g., high/low dual routes, trampoline/orb chains, pendulum/crusher timing gauntlets, elevator bridges, combat arenas) rather than uniform random obstacle spam.
3. **Unique First-15-Second Opening Hook**: Every stage should open with a memorable signature moment that immediately signals how it plays differently from the previous stage.
4. **Kishotenketsu Arc**: Structure each stage as **Intro (safe mechanic teach) → Development (combined twists) → Climax (high-intensity finale) → Breathing/Reward**.

## 3. Seeded Procedural Generators & Solvability Gates
1. **Deterministic Seeded PRNG**: Never rely on unseeded `Math.random()` — use a deterministic Mulberry32 / Xorshift32 PRNG keyed by `runSeed` so every dungeon, course, or puzzle is 100% reproducible for debugging and automated regression tests.
2. **Genre Generators**:
   - **Roguelike Dungeons**: Connected room graph (`Start → Combat → Treasure/Shop → Miniboss → Boss`) with BFS/DFS connectivity verification.
   - **Racing / Runner Courses**: Spline or segmented courses with curvature/sightline checks, optional high-risk/high-reward upper routes, and guaranteed checkpoint coverage.
   - **Puzzle Grids**: Generate backward from a solved state or run a lightweight BFS/A* solver guaranteeing **at least 1 valid solution** and zero unsolvable deadlocks.
