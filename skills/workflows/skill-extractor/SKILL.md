---
name: skill-extractor
description: Distill newly built AdrenoForge engine features, genre mechanics, or hard-won Odin 2 debugging lessons into reusable skills, sharp-edges entries, and automated checks so the platform gets smarter with every game shipped.
layer: workflow
---

# Self-Evolving Skill Extractor Workflow

Every time a creator's wish forces us to extend the C++ engine, build a new genre mechanic, or solve a nasty Adreno hardware bug, capture that knowledge permanently so future games inherit it for free.

## When to Trigger
- A new API was added to `sdk/engine.d.ts` (e.g. Jolt `VehicleConstraint`, 60Hz Frame-Data Fighter Engine, Save API).
- A non-obvious hardware, shader, rigging, or compiler bug was diagnosed and fixed on real Snapdragon hardware.
- A reusable genre pattern or playtest script proved valuable across multiple iterations.

## Extraction Rules (Keep Skills Lean & High-Signal)
1. **Generalize, Never Dump History**: Do NOT paste chronological chat logs or one-off file line numbers into `SKILL.md`. Extract only the durable rule, failure mode, or architectural contract that changes future agent behavior.
2. **Route to the Right Layer**:
   - Compiler / GPU / Rigging gotcha → append to `skills/engine/adrenoforge-luau-sdk/references/sharp-edges.md`.
   - New native engine capability → update the corresponding `skills/engine/*/SKILL.md` AND `sdk/engine.d.ts`.
   - Cross-genre craft improvement → update `skills/disciplines/*/SKILL.md`.
   - New game genre → add `skills/genres/<new-genre>/SKILL.md` and register it in `skills/adrenoforge-router/SKILL.md` + `references/routing-table.md`.
3. **Validate & Regenerate Catalog**:
   ```bash
   node tools/src/validate_skills.mjs --write-catalog
   node tools/test/run_tests.mjs
   ```
   Never leave orphaned skills, broken relative links, or stale `skills/CATALOG.md` entries.
