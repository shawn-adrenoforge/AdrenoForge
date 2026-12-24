---
name: screen-readability-balance
description: Audit real gameplay screenshots and 60fps motion storyboards for HUD overlap, 3-tier figure-ground clarity, cross-biome collectible contrast, Intent Legibility Blind Gate, and telemetry-guided balance checks.
layer: discipline
---

# Screen Readability & Balance Audit Discipline

Inspired by battle-tested indie agentic QA methodologies: **code compiling is NOT quality**. Audit what the player actually sees, reads, and feels in real motion.

## 1. Dual Frame & Motion Readability Audit (Inspect via Vision)
Audit BOTH **still phase screenshots** (Title/Idle, Active Core Action, Peak Conflict/VFX, Multiple Biomes, HUD/Telemetry) AND **tiled 60fps motion storyboards** (8–12 frames across jumps, dashes, impacts, and camera switches). Fail the build if ANY of these occur:
- **HUD / Banner Collision**: Text clipped off-screen, ImGui panel truncated, or banners obscuring the player/enemy focal plane.
- **Figure-Ground Washout**: Player, collectibles, powerups, or hazards blend into the sky, floor, or background scenery (audit across **ALL** biomes/lighting moods, not just Stage 1 — e.g., cool blue collectibles invisible against blue sky or ice biomes).
- **Sightline Obstruction**: Decorative foreground pillars, foliage, or arches blocking the hero or incoming hazards from the camera.
- **Broken Anatomy / Floating Geometry**: Inverted joints, detached weapons, clipping through solid platforms/walls, or airborne characters lacking a projected ground contact shadow.
- **Motion & VFX Defects**: Camera snapping/whiplash (`< 0.3s` perspective jumps), sudden FOV fish-eye pop, ghosting/phasing through destructible obstacles, or muddy/black alpha-blended VFX smoke over bright scenes.

## 2. Intent Legibility Blind Gate
Look at a single mid-gameplay screenshot with fresh eyes (as if you had never read the code) and ask 4 questions:
1. **Who am I?** (Is the player entity unmistakably clear within 0.2 seconds?)
2. **What is my goal right now?** (Enemy to defeat, collectible line, next corner/checkpoint, tile to match, beat lane to hit?)
3. **What is dangerous vs. safe right now?** (Telegraphed attack, solid jump-required wall vs. climbable ramp, hazard vs. collectible?)
4. **What button should I press?** (Are controls immediately legible from on-screen cues?)
If any answer is ambiguous, fix the visual cue before shipping.

## 3. Telemetry-Guided Balance & Exploit Audit
Compare **naive play** (e.g., holding jump continuously, mashing `[X]` only, wall-riding a guardrail, spamming 1 card) against **intended skillful play** (edge-triggered timing, combo+parry, clean drift/ramp line, deck synergy):
- If riding the wall is faster than drifting, increase wall friction & reward clean drift exits with boost.
- If mashing beats shielded enemies or solid walls as easily as flanking/jumping, reinforce guard mitigation or physical recoil.
- Verify no soft-locks, out-of-bounds escapes, unfair overhead crush clearances, or instant-death spawn traps.
