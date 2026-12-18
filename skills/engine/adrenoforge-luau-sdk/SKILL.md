---
name: adrenoforge-luau-sdk
description: Write strict TypeScript gameplay scripts compiled to --!strict Luau ARM64-JIT for AdrenoForge cartridges, using only sdk/engine.d.ts APIs (world, physics, nav, input, juice, vfx, audio, hud) and avoiding ts2luau/runtime sharp edges.
layer: engine
---

# AdrenoForge Luau SDK Skill

You write `scripts/main.ts` inside a cartridge directory (`demos/<name>/scripts/main.ts`) targeting the **AdrenoForge Luau ARM64-JIT** sandboxed VM via `tools/src/ts2luau.mjs`.

## Always Read First Before Writing Complex Scripts
- API Contract (Single Source of Truth): `sdk/engine.d.ts`
- Battle-Tested Pitfalls (MUST READ on any compiler or physics/rig issue): [references/sharp-edges.md](references/sharp-edges.md)

## Hard Contract Rules
1. **Required Exports**: Every cartridge entry MUST export:
   - `export function onInit(): void`
   - `export function onUpdate(dt: number): void`
2. **Strict TypeScript Subset (`ts2luau.mjs`)**:
   - Explicitly type every variable, parameter, and return type.
   - **FORBIDDEN**: `any`, `eval`, `require`, `process`, `new Function`, JS ternary `a ? b : c`, single-line `if (...) { ... }`, bitwise operators `& | ^ << >>`.
   - Always write multi-line `if (...) { ... } else { ... }` blocks.
3. **Engine API Namespaces (`sdk/engine.d.ts`)**:
   - `world.*` — Entities (synced automatically to **EnTT v3.14.0 ECS**), `heroPhysicsStep`, Jolt rigid boxes/barrels/ragdolls (`spawnRigidBox`, `spawnFuelBarrel`, `spawnRagdollKO`, `applyImpulse`, `raycastGround`), skeletal poses (`setCombatPose`, `launchEntity` with `recoilType`).
   - `nav.*` — **Recast & Detour v1.6.0** 3D NavMesh (`polyCount()`, `findPath(sx, sy, sz, tx, ty, tz)`).
   - `input.*` — Gamepad axes (`axisX`, `axisY`), buttons (`isDown`, `wasPressed`), `buffer`, `consumeBuffer`, `refreshCoyote`, `canCoyoteJump`.
   - `juice.*` — `hitstop`, `cameraShake`, `cameraFollow`, `hapticsPulse`.
   - `vfx.*` — `spawnBurst`, `flashLight`, `spawnBeam`, `parryRing`, `dashGhost`, `impactBurst`, `setWeather`.
   - `audio.*` — **miniaudio AAudio** `playSfx`, `playBgm`, `setBgmIntensity`.
   - `hud.*` — `setHealth`, `setEnergy`, `setCombo`, `setWave`, `setBoss`, `setGameMode`, `showBanner`.
4. **Data-Driven Cleanliness**: Separate tuning tables (enemy stats, combo frame timings, track checkpoints, card effects, XP curves) at the top of `main.ts` so balance passes never require rewriting core loops.

## Verification Command
Always verify syntax, transpilation, schema, and runtime execution before handoff:
```bash
node tools/src/cli.mjs validate demos/<cartridge>
node tools/src/cli.mjs pack demos/<cartridge>
./build/adrenoforge_runtime --cartridge dist/<cartridge>.agpak --frames 60
```
