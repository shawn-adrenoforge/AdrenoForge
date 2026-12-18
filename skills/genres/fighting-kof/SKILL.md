---
name: fighting-kof
description: Compositional genre skill for 1v1 and 3v3 deterministic 60Hz fighting games (King of Fighters / Street Fighter style) with frame data, Hitbox/Hurtbox, motion inputs (236/623), MAX mode, and Super Freeze cinematics.
layer: genre
---

# Genre Skill: Hardcore 1v1 / 3v3 Fighter (KOF / SF Style)

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `engine/adreno-physics-animation`, `disciplines/game-feel-and-juice`, `disciplines/camera-and-visual-direction`, `disciplines/handheld-ui-controls`.

## Canonical Handheld Controls & Camera
- **Camera**: 1v1 Midpoint Stage Rig (clamped dynamic zoom between P1 & P2) + dramatic **Super Freeze** darken + close-up orbit for Super Arts.
- **Controls**: `D-Pad/Stick` 8-way Movement + Back-to-Block | `X` Light Punch (LP) | `Y` Heavy Punch (HP) | `A` Light Kick (LK) | `B` Heavy Kick (HK) | `L1` Emergency Roll (`AB`) | `R1` Blowback (`CD`) | `L2/R2` MAX Mode (`BC`) / Macro.

## Mandatory Genre Mechanics
1. **Deterministic 60Hz Frame-Data Engine**: Step combat logic at exact fixed `1/60s` ticks. Define every move via a data table: `{ startupF, activeF, recoveryF, hitstunF, blockstunF, pushback, dmg, chipDmg, guardHeight ("high"|"mid"|"low"), cancelInto[] }`.
2. **Explicit Hitbox / Hurtbox / Pushbox**: Separate 2D combat-plane boxes per move frame; support High/Low blocking (standing blocks High/Mid, crouching blocks Low/Mid), invincible reversal frames (Shoryuken startup), throws, and Clash.
3. **Motion Input Parser (18-Frame Ring Buffer)**: Recognize `236+P/K` (QCF), `214+P/K` (QCB), `623+P/K` (DP), `236236+P/K` (Super) with diagonal leniency and negative-edge support.
4. **Match Structure**: 99s timer, Best-of-3 rounds (or KOF 3v3 team order with meter carryover), KO slow-motion finish, and instant rematch (`[A]`).
5. **Debug Visualization**: Toggle red/green/blue Hitbox/Hurtbox/Pushbox overlays & live Frame Advantage (`+4F` / `-2F`) inside `[Select]` Dear ImGui!

## Automated Playtest Scenario
1. Verify P1/P2 pushbox prevents overlap and auto-faces on cross-up jump.
2. Execute `LP → HP → 236+P` cancel combo + `623+P` anti-air + blocking pushback; verify frame advantage matches table and `GPU <= 7.5 ms` at 60/120fps.
