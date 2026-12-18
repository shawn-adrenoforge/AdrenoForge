---
name: rpg-adventure
description: Compositional genre skill for compact 3D ARPGs, turn-based JRPGs, and HD-2.5D story adventures (Octopath / Zelda-like / Pocket ARPG) with quests, branching dialogue, inventory/equipment, and atomic saves.
layer: genre
---

# Genre Skill: Compact 3D / HD-2.5D RPG & Adventure

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `disciplines/camera-and-visual-direction`, `disciplines/progression-economy-save`, `disciplines/handheld-ui-controls`, `disciplines/ai-and-encounters`.

## Canonical Handheld Controls & Camera
- **Camera**: Third-Person Orbit ARPG (`Right Stick` orbit + `L2` lock-on) OR HD-2.5D Diorama (`32–38°` pitch, subtle Bokeh DoF).
- **Controls**: `Left Stick` Move | `A` Interact / Confirm / Talk | `B` Dodge / Cancel | `X` Attack / Skill Menu | `Y` Quick Item / Map | `L1/R1` Switch Party Member or Menu Tab | `Start` Inventory/Quest/Save Menu.

## Mandatory Genre Mechanics
1. **Hub → Zone → Encounter Flow**: Connect at least 1 safe Hub (NPCs, Shop, Save Point) to 1–2 compact Adventure Zones via explicit portal/trigger transitions (avoid premature seamless open-world streaming).
2. **Data-Driven Quests & Branching Dialogue**: Store dialogue trees and quest states as clean JSON/TS data graphs with condition flags (`hasItem`, `defeatedBoss`), choices, and crisp OLED dialogue boxes (`>= 24px` font, typewriter SFX, `[A]` fast-forward).
3. **Inventory, Equipment & Stat Stack**: Equip weapons/armor via gamepad grid (`D-Pad` + `[A]`), displaying live green/red stat deltas computed through the composable modifier stack.
4. **Combat Style Choice (from Brief)**:
   - *Real-Time ARPG*: Blend `genres/action-brawler` stamina/dodge/lock-on combat with RPG damage formulas & elemental weaknesses.
   - *Turn-Based / Break JRPG*: Initiative timeline bar, elemental/weapon Break Shield system, Boost points (`[R1]` boost), crisp camera cut-ins on skills.
5. **Atomic Multi-Slot Save**: Persist player location, HP/MP, party stats, inventory, and quest flags with `schema_version`.

## Automated Playtest Scenario
1. Talk to Hub NPC → accept Quest → verify Quest tracker updates on HUD.
2. Equip weapon in Inventory via D-Pad → verify stat delta increases → enter Adventure Zone → defeat encounter → save & reload verifying exact state persistence.
