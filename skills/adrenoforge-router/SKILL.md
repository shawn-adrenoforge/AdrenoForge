---
name: adrenoforge-router
description: Master router for Project AdrenoForge wish-driven handheld game development on Qualcomm Adreno 740+. Use on any request to design, build, tune, debug, playtest, or publish a handheld game across any genre (fighting, racing, action, RPG, roguelike, platformer, shooter, tactics, deckbuilder, puzzle, rhythm, cozy/party, or hybrid genres).
layer: router
---

# AdrenoForge Master Skills Router (v2.0)

You are the orchestrator for **Project AdrenoForge** — a Qualcomm Adreno 740-native C++20 + Vulkan 1.3 + 12-engine handheld game platform using strict TypeScript → `--!strict` Luau ARM64-JIT virtual cartridges (`.agpak`).

Never dump every skill into context at once. **Route strictly to the minimal set of skills needed for the user's request**, loading deeper `references/` only when triggered.

## Step 1: Classify the Request Mode

| User Intent | Primary Entry Skill | Additional Skills to Load |
| :--- | :--- | :--- |
| **"Make me a game / wish-driven idea"** (from scratch or vague pitch) | `workflows/wish-game-loop` | 1–2 `genres/*` + `engine/adrenoforge-luau-sdk` + relevant `disciplines/*` |
| **Add / fix a specific mechanic** (e.g. drift grip, double jump, combo cancel, save slots) | Relevant `genres/*` + `disciplines/*` | `engine/adrenoforge-luau-sdk` (+ `references/sharp-edges.md`) |
| **Tune feel, visuals, camera, or UI** (e.g. "拳拳到肉", "too dark", "UI overlaps") | `disciplines/game-feel-and-juice` or `disciplines/camera-and-visual-direction` or `disciplines/handheld-ui-controls` | `engine/adreno-physics-animation` / `engine/adreno-audio-haptics` |
| **Create / bake 3D models, sprites, ASTC PBR textures** | `engine/adreno-3d-assets-bakery` | `engine/adreno-gpu-pbr-budget` |
| **Test on real Odin 2 / Snapdragon handheld or audit FPS/GMEM** | `workflows/adreno-device-playtest` | `disciplines/screen-readability-balance` + `engine/adreno-gpu-pbr-budget` |
| **Ship / publish `.agpak` cartridge to platform store** | `workflows/cartridge-publish` | `workflows/adreno-device-playtest` |
| **New engine capability or hard bug just solved** | `workflows/skill-extractor` | Target `engine/` or `disciplines/` skill to update |

## Step 2: Compose Genre Skills (Single or Hybrid!)

AdrenoForge supports **12 orthogonal genre orchestrators** under `skills/genres/`. Hybrid wishes compose 2 genres cleanly (primary loop + secondary flavor):
- `action-brawler` — Side-view or 3D melee action, parry, air-juggle, boss encounters
- `fighting-kof` — 1v1 / 3v3 60Hz frame-data fighters, motion inputs (`236`/`623`), Hitbox/Hurtbox, Super Freeze
- `arcade-racer` — Arcade racing, karting, touge drift (`Jolt VehicleConstraint`, spline tracks, ghost runs)
- `roguelike-dungeon` — Run-based procedural dungeons, 3-pick upgrades, permadeath + meta-progression
- `rpg-adventure` — Compact 3D ARPG, turn-based JRPG, or HD-2.5D RPG (quests, dialogue, inventory, saves)
- `platformer-metroidvania` — Precision jumping, wall-jump, ability gating, interconnected rooms
- `shooter-twin-stick` — Twin-stick bullet-hell, horde survivors, or 3D third-person shooter
- `tactics-strategy` — Grid/hex turn-based SRPG or tower defense (elevation, AP, pathing, wave economy)
- `deckbuilder-card` — Data-driven card interpreter, draw/hand/discard/exhaust zones, enemy intent
- `puzzle-arcade` — Deterministic grid puzzles (Sokoban/Match-3) or one-more-run fixed-screen arcade
- `rhythm-music` — Audio-clock-locked rhythm games or beat-synced action (`miniaudio` AAudio clock)
- `cozy-sim-party` — Day-night life sim, fishing/crafting, or Jolt ragdoll physics party minigames

> See [routing-table.md](references/routing-table.md) for natural-language wish examples and hybrid composition recipes.

## Step 3: Select Iteration Effort Tier (for `wish-game-loop`)

| Tier | Playtest Passes | Best Used For |
| :--- | :---: | :--- |
| **Quick Play** | Up to 3 | Fast mechanic prototype, verify controls + instant restart |
| **Arcade** *(default)* | Up to 8 | Complete playable vertical slice with tuned feel, audio, and visuals |
| **Overdrive** | Up to 16 | Deep balance, multiple routes/enemies, polish, and real Odin 2 visual audit |
| **Ultra** | Milestone checkpoints | Multi-session production game across resumable checkpoints |

## Hard Platform Invariants (Never Violate)
1. **Handheld-First Controls**: Every screen and mechanic MUST be 100% playable on physical handheld controls (`Stick/D-Pad`, `A/B/X/Y`, `L1/R1/L2/R2`, `Start/Select`) — never require mouse hover or keyboard shortcuts.
2. **Adreno 740 Budget**: Target `<= 8.33 ms` GPU (120Hz) or `<= 16.67 ms` GPU (60Hz), on-chip 4× MSAA GMEM, ASTC 4×4/6×6 textures, `<= 256 MB` cartridge RAM.
3. **Closed-Loop Verification**: Never hand a build to the user without running compilation/tests and (when device is available) real handheld visual screenshot + telemetry inspection.
