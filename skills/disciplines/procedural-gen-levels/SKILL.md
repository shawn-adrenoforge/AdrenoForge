---
name: procedural-gen-levels
description: Build seeded procedural dungeons, spline racing tracks, platformer metric grids, wave-function collapse maps, and automated soft-lock / solvability checks.
layer: discipline
---

# Procedural Generation & Level Design Discipline

Whether authoring a single hand-crafted stage or generating infinite runs, every playable space must obey player movement metrics and guarantee solvability.

## Player-Metric First Level Design
- Define exact player metrics before placing any geometry:
  - `max_jump_height`, `max_jump_distance`, `dash_distance`, `car_width` & `min_turn_radius`, `tile_size`.
- Every mandatory gap, ledge, doorway, or hairpin bend MUST leave a `15–25%` safety margin within those metrics (or be intentionally gated behind an unlockable ability in Metroidvania layouts).

## Seeded Procedural Generators
1. **Deterministic Seeded PRNG**: Never rely on unseeded `Math.random()` for level layouts or loot tables — use a lightweight deterministic Mulberry32 / Xorshift32 PRNG keyed by `runSeed` so every generated dungeon, track, or puzzle is 100% reproducible for debugging and daily challenges.
2. **Genre Generators**:
   - **Roguelike Dungeons**: Connected room graph (`Start → Combat → Treasure/Shop → Miniboss → Boss`) with guaranteed path validation (BFS/DFS connectivity check).
   - **Racing Tracks**: Closed Catmull-Rom / Bezier spline with curvature check (no self-intersections, bank angle proportional to curvature, clear braking markers before hairpins, optional high-risk shortcut that never skips mandatory checkpoints).
   - **Puzzle Grids**: Generate backward from a solved state or run a lightweight BFS/A* solver to guarantee **at least 1 valid solution** and zero unsolvable deadlocks.
3. **Pacing Rhythm**: Alternate **Tension → Peak → Breathing Room → Reward** (never chain 5 identical combat rooms or 5 blind hairpins with zero visual landmark variation).
