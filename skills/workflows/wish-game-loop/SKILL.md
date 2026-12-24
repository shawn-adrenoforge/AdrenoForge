---
name: wish-game-loop
description: End-to-end wish-driven game creation loop for AdrenoForge — runs a 1-round high-leverage wish interview (including player profile & visual anchor), writes a 1-page Game Brief, builds a data/script-driven vertical slice, runs automated physics/motion/hardware QA gates, and delivers a transparent Handover Card.
layer: workflow
---

# Wish-Driven Game Loop Workflow (AdrenoForge)

Turn a natural-language creator wish into a polished, real-hardware-verified Qualcomm handheld game cartridge (`.agpak`) across ANY genre or hybrid genre.

## Phase 0: 1-Round Wish Interview & 1-Page Game Brief
1. If the wish is broad (e.g., "做一个赛车游戏"), offer 2–3 crisp one-line pitches first; if specific, ask **AT MOST ONE round** of 3–4 high-leverage questions, each with a recommended default so the user can reply "你定 / 默认":
   - **Target Player & Forgiveness Profile** (e.g., kids/casual assist mode vs. arcade vs. hardcore 1CC).
   - **Visual Style & Reference Anchor** (e.g., stylized cel-shaded, HD-2.5D PBR, dark atmospheric — anchored to 1–2 recognizable reference games).
   - **Core Loop & Win/Lose Feel** (session length, restart cadence, key verb).
   - **Target Frame Rate** (`60` FPS max fidelity vs. `120` FPS ultra-low latency).
2. Write `demos/<slug>/design/game-brief.md` using [templates/game-brief.md](templates/game-brief.md) — preserving the creator's exact words, player profile, controls, core loop, "keep / avoid" constraints, and explicitly scoping V1 to a **tight, complete 2–5 minute vertical slice**.
3. Wait for user approval (or proceed immediately if the user explicitly asked to go straight to building).

## Phase 1: Vertical Slice Construction & Engine/Cartridge Boundary
1. Load the routed `genres/*` (1–2 skills), `disciplines/*`, and `engine/adrenoforge-luau-sdk` (+ `references/sharp-edges.md`).
2. **Respect the Engine vs. Cartridge Boundary**:
   - Keep **reusable systems** (physics solvers, camera rigs, VFX shaders, haptic waveform playback, audio mixer, 3-tier rendering pipeline) in native C++ engine code.
   - Keep **game-specific content** (color palettes, tuning curves, level set-pieces, enemy stats, UI layout, gameplay rules) in cartridge scripts/data (`demos/<slug>/`) so feel/palette/level iterations hot-reload in ~1 second instead of requiring full APK rebuilds.
3. **Validate in Real 3D Early (No Flat Stand-In Approval)**:
   - Source/bake real assets via `engine/adreno-3d-assets-bakery` (no raw untextured placeholder boxes or emoji art).
   - Confirm visual direction, palette readability, and core motion using **real engine 3D captures / short 60fps clips** rather than static 2D concept mockups or HTML stand-ins.
4. Run static, physics, and simulator gates:
   ```bash
   node tools/src/cli.mjs validate demos/<slug>
   node tools/src/cli.mjs pack demos/<slug>
   ./build/adrenoforge_runtime --test-physics
   ./build/adrenoforge_runtime --cartridge dist/<slug>.agpak --frames 120 --simulate-combat
   ```

## Phase 2: Iterative Playtest, Motion & Hardware Polish Passes
Run improvement passes up to the user's Effort Tier (`Quick Play = 3`, `Arcade = 8`, `Overdrive = 16`, `Ultra = milestone checkpoints`):
- **Pass 1–2 (Core Controls, Physics Invariants & Restart)**: Verify Title → Play → Core Mechanic → Lose/Win → 1-Button Instant Restart with zero crashes. Encode every fixed physics/control invariant (jump curves, no-auto-repeat, solid geometry, anti-tunneling) as permanent automated headless tests so regressions never return.
- **Pass 3–5 (Dynamic Feel, Readability, Audio & Haptics)**: Execute `workflows/adreno-device-playtest` + `disciplines/screen-readability-balance` — inspect **BOTH still screenshots AND 60fps motion storyboards** via Vision (still frames miss camera whiplash, FOV pop, phasing, and animation pacing!), apply the **Intent Legibility Blind Gate**, and verify real linear-actuator waveforms via hardware telemetry.
- **Pass 6+ (Variety, Exploit Audit & Performance)**: Test naive vs. skilled play, audit multi-stage visual/mechanical variety (no palette-only reskins), enforce `engine/adreno-gpu-pbr-budget`, and snapshot a clean git checkpoint after each accepted milestone.

## Phase 3: Transparent Handover Card
Deliver the build using [templates/handover-card.md](templates/handover-card.md) — listing exact handheld controls, real Adreno GPU/FPS/haptics telemetry, verified screenshots & motion clips, every Brief item marked `BUILT & VERIFIED` / `BUILT (UNVERIFIED)` / `DEFERRED`, and ending clearly with what needs real human hands-on feel feedback.
