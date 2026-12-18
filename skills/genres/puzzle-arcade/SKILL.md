---
name: puzzle-arcade
description: Compositional genre skill for deterministic grid puzzles (Sokoban, Match-3, Tetris-likes) and tight one-more-run fixed-screen arcade games with exact undo, solver-verified levels, and instant retry.
layer: genre
---

# Genre Skill: Deterministic Puzzle & Fixed-Screen Arcade

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `disciplines/game-feel-and-juice`, `disciplines/procedural-gen-levels`, `disciplines/handheld-ui-controls`, `disciplines/screen-readability-balance`.

## Canonical Handheld Controls & Camera
- **Camera**: Crisp centered Diorama / Top-Down Board with subtle parallax lighting, gentle celebration zoom on level clear, and zero obstructing HUD over the board.
- **Controls**:
  - *Puzzle*: `D-Pad/Stick` Move / Swap Cursor | `A` Select / Rotate / Push | `B` Exact 1-Step Undo (unlimited!) | `Y` Instant Level Reset | `L1/R1` Prev/Next Unlocked Level.
  - *Arcade*: 1–2 primary action buttons + `Left Stick/D-Pad` + 1-button instant retry (`[A]`) on Game Over.

## Mandatory Genre Mechanics
1. **Pure-State Grid Engine + Exact Undo Stack**:
   - Represent board state as a compact immutable snapshot pushed onto an undo ring buffer on every valid move — `[B]` restores the exact prior board in 1 frame with a crisp rewind chirp.
2. **Solver-Verified Solvability**:
   - Every puzzle level (handcrafted or generated) MUST be verified solvable (via embedded BFS/A* check or reverse-shuffle construction) — zero accidental unsolvable grids!
3. **Cascading Chain Juice (Match-3 / Arcade)**:
   - Escalating harmonic pitch scale (`C5 → D5 → E5 → G5 → A5 → C6`) per cascade/combo step, snappy tile squash/pop, micro hitstop on 4+/5-match clears, and score multiplier fever glow.
4. **Arcade Ceremony & High-Score Persistence**:
   - Crisp 3-2-1 start or immediate-input start, clear risk-reward scoring (graze/chain multiplier), atomic local high-score/par-moves table, and `< 0.3s` instant restart.

## Automated Playtest Scenario
1. Run deterministic level solver / move sequence on every shipped puzzle stage to assert 100% solvability.
2. Test move → `[B]` Undo → `[Y]` Reset → Level Clear transition and verify zero desync between logical grid and rendered 3D tiles.
