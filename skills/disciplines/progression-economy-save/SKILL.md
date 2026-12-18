---
name: progression-economy-save
description: Design balanced RPG stat modifier stacks, XP/loot/wave curves, roguelike meta-progression, tycoon/sim economies, and atomic versioned local save systems.
layer: discipline
---

# Progression, Economy & Save Systems Discipline

Applicable to RPGs, Roguelikes, Deckbuilders, Tower Defense, Racing Championships, and Cozy/Sim games.

## Stat & Economy Engineering
1. **Composable Stat Modifier Stack**:
   - Compute derived stats cleanly as `final = (base + sum_flat) * (1 + sum_pct_add) * prod_pct_mul` — never mutate base stats directly when equipping items or applying temporary buffs!
2. **Smooth Progression Curves**:
   - **XP / Level Curve**: `xpToNext(lvl) = floor(base * lvl^1.55)` — fast early wins (first level-up within 90 seconds!), steady mid-game cadence.
   - **Tycoon / Sim Cost vs Income**: Cost scales exponentially (`base * 1.15^n`) while income scales sub-exponentially or unlocks tier leaps so players feel meaningful milestone jumps rather than flat grinding.
   - **Tower Defense / Wave Budget**: Track total enemy effective HP per wave vs expected player DPS at that gold income to verify zero impossible difficulty walls or trivial snowballs.
3. **Meaningful Choices (No Strict Dominators)**:
   - When offering 3 roguelike upgrades, cards, or equipment choices, separate synergies (e.g., *Speed/Crit* vs *Armor/Thorns* vs *Elemental AoE*) rather than offering `+5% dmg` vs `+10% dmg`.

## Atomic Versioned Save Systems
1. **Explicit Save Schema**: Store a top-level `schema_version: number` alongside player progress, inventory, unlocks, best lap ghosts, and settings.
2. **Never Lose Player Progress**:
   - Write to a temp file and atomically rename on save; validate checksum/fields on load with graceful fallback to previous backup.
   - Never erase player best times, unlocks, or save files on quick-restart or game-over!
3. **Deterministic Seeds**: Save the run seed for roguelikes, deckbuilders, and daily challenges so runs can be resumed or shared identically.
