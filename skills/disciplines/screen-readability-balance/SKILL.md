---
name: screen-readability-balance
description: Audit real gameplay screenshots for HUD overlap, silhouette clarity, Intent Legibility Blind Gate (can a fresh viewer read goal/controls/risks from a frame alone?), and telemetry-guided balance checks.
layer: discipline
---

# Screen Readability & Balance Audit Discipline

Inspired by battle-tested indie agentic QA methodologies: **code compiling is NOT quality**. Audit what the player actually sees and experiences.

## 1. Frame Readability Audit (Inspect Real Screenshots via Vision)
Capture at least 4 distinct gameplay moments (Title/Idle, Active Core Action, Peak VFX/Conflict, UI/Telemetry Overlay) and fail the build if ANY of these occur:
- **HUD / Banner Collision**: Text clipped off-screen, ImGui panel truncated, or banners obscuring the player/enemy focal plane.
- **Silhouette Mud**: Player character, incoming projectiles, or road apexes blend into the background color/noise.
- **Broken Anatomy / Floating Geometry**: Inverted knees/elbows, weapons detached from hands, cars clipping through guardrails, or characters floating above floors without contact shadows.
- **VFX Over-Saturation**: Additive particles or flashes turning the entire screen white for more than 1–2 frames.

## 2. Intent Legibility Blind Gate
Look at a single mid-gameplay screenshot with fresh eyes (as if you had never read the code) and ask 4 questions:
1. **Who am I?** (Is the player entity unmistakably clear within 0.2 seconds?)
2. **What is my goal right now?** (Enemy to defeat, next corner/checkpoint, tile to match, beat lane to hit?)
3. **What is dangerous right now?** (Telegraphed attack, laser beam, hazard pit, hairpin turn?)
4. **What button should I press?** (Are controls immediately legible from on-screen cues?)
If any answer is ambiguous, fix the visual cue before shipping.

## 3. Telemetry-Guided Balance & Exploit Audit
Compare **naive play** (e.g., mashing `[X]` only, wall-riding a racing guardrail, spamming 1 card) against **intended skillful play** (combo+parry, clean drift line, deck synergy):
- If riding the wall is faster than drifting, increase wall friction & reward clean drift exits with boost.
- If mashing `[X]` beats shielded enemies as fast as flanking/guard-crushing, reinforce shield mitigation + recoil feedback.
- Verify no soft-locks, out-of-bounds escapes, or instant-death spawn traps.
