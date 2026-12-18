---
name: deckbuilder-card
description: Compositional genre skill for roguelike deckbuilders and strategy card games (Slay the Spire / Balatro style) featuring a single data-driven effect interpreter, draw/hand/discard/exhaust zones, enemy intent, and silky handheld shoulder-button controls.
layer: genre
---

# Genre Skill: Deckbuilder & Tactical Card Game

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `disciplines/handheld-ui-controls`, `disciplines/progression-economy-save`, `disciplines/game-feel-and-juice`, `disciplines/screen-readability-balance`.

## Canonical Handheld Controls & Camera
- **Camera**: Clean 3D/HD-2.5D Battle Stage framing Hero (left) & Enemies (right) above an unobstructed bottom curved Card Fan.
- **Controls**: `D-Pad Left/Right` or `L1/R1` Select Card in Hand | `A` Play Card (and choose target if needed) | `B` Cancel Selection | `X` View Draw Pile | `Y` End Turn (with brief hold or confirm if energy remains) | `L2/R2` Inspect Discard Pile / Relics.

## Mandatory Genre Mechanics
1. **Cards as Pure Data + Single Effect Interpreter**:
   - Never hardcode 50 separate `if (card === "Strike")` branches! Define every card as declarative data (`{ id, cost, target, effects: [{ op: "damage", val: 6 }, { op: "applyStatus", status: "vulnerable", stacks: 2 }] }`) executed by ONE clean effect interpreter + trigger stack (`onPlay`, `onTurnStart`, `onBlockBroken`).
2. **Complete Deck Zone State Machine**:
   - Seeded Fisher-Yates shuffle across `Draw → Hand → Discard → Exhaust` piles, automatic reshuffle with snappy flip SFX + card count badges.
3. **100% Transparent Enemy Intent**:
   - Display unmistakable icons + exact numbers above each enemy's head every turn (Sword `14`, Shield `8`, Buff/Debuff icon) so players solve tactical math cleanly on a handheld screen.
4. **OLED Card Readability**:
   - Focused card scales up `1.28×` and pops above the fan with crisp `>= 22px` keyword text and live dynamically calculated damage numbers (factoring Strength/Weak/Vulnerable).
5. **Juicy Card Resolution**: Card swooshes toward target → `ozz` hero attack pose → contact starburst + hitstop + haptic tap + floating damage pop.

## Automated Playtest Scenario
1. Play a full multi-turn combat purely with `D-Pad + [A] + [Y]` — verify energy spending, reshuffle when draw pile empties, status decay, enemy intent execution, and post-battle 3-card reward pick + Skip button.
