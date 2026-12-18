---
name: handheld-ui-controls
description: Design gamepad-first handheld HUDs, menus, safe areas, readable OLED typography, instant-restart flows, and live Dear ImGui telemetry/tweak overlays for Qualcomm handhelds.
layer: discipline
---

# Handheld UI & Controls Discipline

Every AdrenoForge cartridge runs on a dedicated handheld console (`1920×1080` landscape, 6"–7" screen, dual sticks + D-Pad + ABXY + L1/R1/L2/R2 + Start/Select).

## Gamepad-First UX Rules
1. **Zero Mouse Assumptions**: Every menu, dialogue option, inventory slot, card hand, and pause screen MUST navigate smoothly with `D-Pad / Left Stick` + `A (Confirm)` + `B (Back/Cancel)` + `L1/R1 (Tab/Page Switch)`.
2. **Stick Deadzones & Repeat Rate**:
   - Apply radial deadzone (`0.14–0.18`) on analog sticks so slight stick drift never moves characters or menu cursors.
   - Menu auto-repeat: initial delay `320 ms`, repeat rate `110 ms`.
3. **1-Button Instant Restart & Ceremony Loop**:
   - Every cartridge MUST provide complete **Title → Playing → Pause (`[Start]`) → Victory / Defeat → 1-Button Instant Restart (`[A]`)** flow with zero dead-end screens.
4. **6" OLED Layout & Safe Margins**:
   - Keep all interactive HUD elements inside a `24 px` safe margin from screen edges.
   - Minimum body font size `>= 22 px` at 1080p; HUD banners auto-expire cleanly (`1.2–3.5s`) and NEVER permanently cover the central combat/play zone.
   - Display a compact bottom control hint strip (`[A] ... [X] ... [B] ...`) that matches the current genre's exact active bindings.
5. **Developer Telemetry & Tweak Panel (`[Select]`)**:
   - Keep `[Select]` wired to the pre-rotated **Dear ImGui** overlay (`width >= 760 px` so zero lines clip on the right edge) for live FPS, GPU ms, Jolt/ozz/VMA/Recast telemetry and optional live gameplay tuning sliders.
