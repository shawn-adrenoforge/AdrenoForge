---
name: wish-game-loop
description: End-to-end wish-driven game creation loop for AdrenoForge — runs a 1-round high-leverage wish interview, writes a 1-page Game Brief, builds a playable vertical slice, runs multi-pass automated handheld playtesting & visual audits, and delivers a transparent Handover Card.
layer: workflow
---

# Wish-Driven Game Loop Workflow (AdrenoForge)

Turn a natural-language creator wish into a polished, real-hardware-verified Qualcomm handheld game cartridge (`.agpak`) across ANY genre or hybrid genre.

## Phase 0: 1-Round Wish Interview & 1-Page Game Brief
1. If the wish is broad (e.g., "做一个赛车游戏"), offer 2–3 crisp one-line pitches first; if specific, ask **AT MOST ONE round** of 3–4 high-leverage questions (visual mood, core feel/difficulty, win/loss loop, target FPS `60` vs `120`), each with a recommended default so the user can simply reply "你定 / 默认".
2. Write `demos/<slug>/design/game-brief.md` using [templates/game-brief.md](templates/game-brief.md) — preserving the creator's exact words, controls, core loop, "keep / avoid" constraints, and explicitly scoping V1 to a **tight, complete 2–5 minute vertical slice**.
3. Wait for user approval (or proceed immediately if the user explicitly asked to go straight to building).

## Phase 1: Vertical Slice Construction
1. Load the routed `genres/*` (1–2 skills), `disciplines/*`, and `engine/adrenoforge-luau-sdk` (+ `references/sharp-edges.md`).
2. Create `demos/<slug>/cartridge.json`, `scenes/*.scene.json`, and `scripts/main.ts`.
3. Source/bake assets via `engine/adreno-3d-assets-bakery` (no raw placeholder boxes or emoji art!).
4. Run static & simulator gates:
   ```bash
   node tools/src/cli.mjs validate demos/<slug>
   node tools/src/cli.mjs pack demos/<slug>
   ./build/adrenoforge_runtime --cartridge dist/<slug>.agpak --frames 120 --simulate-combat
   ```

## Phase 2: Iterative Playtest & Polish Passes
Run improvement passes up to the user's Effort Tier (`Quick Play = 3`, `Arcade = 8`, `Overdrive = 16`, `Ultra = milestone checkpoints`):
- **Pass 1–2 (Core Controls & Restart)**: Verify Title → Play → Core Mechanic → Lose/Win → 1-Button Instant Restart works with zero crashes or script errors.
- **Pass 3–5 (Game Feel, Audio & Visual Readability)**: Execute `workflows/adreno-device-playtest` + `disciplines/screen-readability-balance` (inspect real screenshots via Vision, apply the **Intent Legibility Blind Gate**, tune hitstop/camera/SFX/haptics).
- **Pass 6+ (Balance, Exploits & Performance)**: Test naive vs skilled play (e.g., wall-riding vs drifting, button-mashing vs parrying), enforce `engine/adreno-gpu-pbr-budget`, and snapshot a clean checkpoint after each accepted milestone.

## Phase 3: Transparent Handover Card
Deliver the build using [templates/handover-card.md](templates/handover-card.md) — listing exact handheld controls, real Adreno 740 GPU/FPS metrics, verified screenshots, every Brief item marked `BUILT & VERIFIED` / `BUILT (UNVERIFIED)` / `DEFERRED`, and ending clearly with what needs real human playtest feedback.
