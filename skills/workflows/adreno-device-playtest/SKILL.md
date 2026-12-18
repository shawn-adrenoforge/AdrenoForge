---
name: adreno-device-playtest
description: Deploy cartridges or native builds to a real Qualcomm Snapdragon/Adreno handheld (e.g. Odin 2), run automated gamepad playtest sequences, capture multi-phase screencaps + GPU/Jolt/VMA logcat telemetry, and visually audit every screenshot via Vision.
layer: workflow
---

# Adreno Real-Device Playtest & QA Workflow

This is AdrenoForge's signature closed-loop verification gate. Never declare visual, animation, or performance work "done" from compilation alone.

## Fast Path vs Full Native Path
1. **Cartridge-Only Change (`scripts/main.ts` or `scenes/*.scene.json`)**:
   - Pack `.agpak` (`node tools/src/cli.mjs pack demos/<slug>`) and push over **Wi-Fi Live-Link (`TCP :19877`)** or MCP `device_hot_reload` for 1-second hot reload!
2. **C++ Engine / Shader / Asset Change (`runtime/`, `android_launcher/`)**:
   - Rebuild host + tests: `cmake --build build -j4 && node tools/test/run_tests.mjs`
   - Rebuild ARM64 APK: `bash android_launcher/build_apk.sh`
   - Deploy cleanly to the handheld (on throttled remote links, use `xz` compression + parallel verified chunks + SHA-256 verification before `pm install -r`).

## Mandatory Multi-Phase Capture Protocol
On the real Android handheld (`chroot /proc/1/root /system/bin/{am,input,screencap,logcat}` or `adb shell`):
1. Clear `logcat`, force-stop & launch `com.adrenoforge.launcher/.MainActivity`, wait `3.5s` for full Vulkan/GLB/ASTC boot.
2. Enter gameplay (`KEYCODE_BUTTON_A = 96`) and capture **4–5 phase screenshots** tailored to the active genre:
   - **Frame 1**: Neutral gameplay stance / starting grid / board readability.
   - **Frame 2**: Active core action & contact feedback (slash starburst / drift apex / card cast / beat hit).
   - **Frame 3**: Peak conflict / aerial juggle / physics interaction / hazard telegraph.
   - **Frame 4**: Victory / Defeat / Menu / Instant Restart verification.
   - **Frame 5**: `[Select]` (`KEYCODE_BUTTON_SELECT = 109`) Dear ImGui 12-Engine Telemetry Overlay.
3. Dump `logcat -d -s AdrenoForgeVK` and check:
   - Zero `E AdrenoForgeVK` errors, zero Luau runtime errors, zero missing assets.
   - `GPU ms <= budget`, `FPS >= target`, `VMA`, `Jolt us`, `ozz` clip counts, `Recast` NavMesh queries.
4. **MANDATORY Vision Inspection**: Pull every `.png` and open ALL of them with `view_file`. Apply `disciplines/screen-readability-balance` (anatomy, shadows, HUD clipping, VFX balance, Intent Legibility Blind Gate). Fix any defect and re-capture.
5. **Clean Exit**: Always leave the user's physical handheld cleanly restarted on the Title Screen so they can pick it up and play immediately!
