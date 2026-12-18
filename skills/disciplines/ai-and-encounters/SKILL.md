---
name: ai-and-encounters
description: Architect responsive enemy/NPC/bot AI using FSMs, Behavior Trees, Utility AI, Recast & Detour 3D NavMesh pathfinding, fair attack telegraphs, boss phase design, and racing AI rubber-banding.
layer: discipline
---

# AI & Encounter Design Discipline

Good AI is not about unbeatable perfection — it is about **readable intent, fair challenge, and exciting counterplay**.

## Picking the Right AI Architecture
- **Action / Fighting / Arcade Minibosses**: Clean **Finite State Machine (FSM)** (`Idle → Approach → Telegraph → Strike → Recover → Hitstun`).
- **RPG Companions / Tactical Enemies / Stealth**: **Behavior Tree** or **Utility Scoring** (score actions by distance, HP, line-of-sight, cooldowns, and ally roles).
- **3D Navigation**: Always route ground NPCs/enemies via **Recast & Detour (`nav.findPath(...)`)** so they navigate around obstacles, crates, corners, and doorways instead of walking blindly into walls.
- **Racing Opponents**: Follow track racing-line splines with dynamic overtake lane offset and subtle, fair rubber-banding (never blatantly teleporting ahead on the last corner).

## Fair Telegraph & Encounter Rules
1. **Anticipation Before Danger**: Every melee strike, laser, boss slam, or AoE hazard MUST broadcast a `350–650 ms` telegraph (glowing windup animation + distinct color cue + audio chime) so skilled players can dodge, block, or parry on reaction.
2. **Distinct Enemy Archetypes (Role Triangle)**:
   - Mix contrasting roles in waves rather than cloning identical enemies (e.g., *Frontline Shield Tank* + *Fast Flanker* + *Ranged Aerial Drone*).
3. **Boss Multi-Phase Escalation**:
   - Include a clear **Posture / Stagger Bar** rewarding aggressive parries/combos, and a **Phase 2 Shift (`<= 50% HP`)** with escalated BGM (`audio.setBgmIntensity(2)`), visual overheat shift, and 1 new signature pattern.
4. **No Off-Screen Cheap Shots**: Never let enemies initiate unblockable attacks while completely outside the camera viewport.
