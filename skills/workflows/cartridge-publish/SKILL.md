---
name: cartridge-publish
description: Pre-publish verification checklist and packaging workflow for shipping an AdrenoForge .agpak virtual cartridge to the handheld console store with sandbox, memory, FPS, and licensing guarantees.
layer: workflow
---

# Cartridge Publish & Store Readiness Workflow

Run this checklist before listing any `.agpak` cartridge in the AdrenoForge Handheld Store or sharing it with other players.

## 1. Automated Gate (Must Exit 0)
- `node tools/src/cli.mjs validate demos/<slug>` — zero schema, PPU, or TS→Luau errors.
- `node tools/src/cli.mjs pack demos/<slug>` — produces deterministic `.agpak` with SHA-256 digest.
- `node tools/test/run_tests.mjs` — all end-to-end runtime, GMEM, and skills checks pass.

## 2. Store & Platform Compliance Checklist
- **Cartridge Size**: Script-only cartridge `<= 256 KB`; full custom-asset cartridge `<= 25 MB` (all textures ASTC 4×4/6×6 compressed).
- **Sandbox Safety**: Zero forbidden globals (`eval`, `require`, `os`, `io`, `debug`); memory budget declared `<= 256 MB` in `cartridge.json`.
- **Hardware Performance**: Verified on Adreno 740 at `<= 8.33 ms` (120Hz) or `<= 16.67 ms` (60Hz) with `gmem_resident_pass === true` and zero thermal crash over a 5-minute continuous soak.
- **Complete Console UX**: Title Screen, Pause Menu (`[Start]`), Clean Audio Mute/Pause handling, Victory/Defeat Ceremony, 1-Button Instant Restart (`[A]`), and accurate bottom control legend.
- **Licensing & Attribution**: All third-party `.glb` models, textures, fonts, and audio carry permissive licenses (`MIT`, `CC0`, `Apache-2.0`, or original creator work) recorded in `CREDITS.md`.
- **Store Media**: 16:9 1080p key-art cover + 3 real handheld gameplay screenshots (`screencap`, zero debug overlays).
