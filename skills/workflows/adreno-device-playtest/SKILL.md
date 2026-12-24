---
name: adreno-device-playtest
description: Deploy cartridges or native builds (via 1-second hot-reload or zstd binary delta patches) to a real Qualcomm Snapdragon/Adreno handheld, run automated gamepad playtests, capture still screenshots + 60fps motion storyboards + GPU/Jolt/haptics telemetry, and visually audit every frame via Vision.
layer: workflow
---

# Adreno Real-Device Playtest & QA Workflow

This is AdrenoForge's signature closed-loop verification gate. Never declare visual, animation, camera, physics, or haptic work "done" from compilation alone.

## Fast Path vs Full Native Path (Delta-First Deployment)
1. **Cartridge-Only Change (`scripts/`, `scenes/`, data/palettes)**:
   - Pack `.agpak` (`node tools/src/cli.mjs pack demos/<slug>`) and push over **Wi-Fi Live-Link (`TCP :19877`)** or MCP `device_hot_reload` for 1-second hot reload!
2. **C++ Engine / Shader / Android Launcher Change (`runtime/`, `android_launcher/`)**:
   - Rebuild host + physics/unit tests: `cmake --build build -j4 && ./build/adrenoforge_runtime --test-physics && node tools/test/run_tests.mjs`
   - Cache the previous APK before rebuilding (`cp android_launcher/build/AdrenoForgeLauncher.apk /tmp/prev.apk`), then run `bash android_launcher/build_apk.sh`.
   - **Binary Delta Deploy (20x–40x Faster on Remote/Throttled SSH Links)**: Never raw-`scp` a full ~10MB APK over slow tunnels. Generate a `zstd` binary patch (`zstd -f -19 --long=27 --patch-from=/tmp/prev.apk <new.apk> -o /tmp/apk_delta.zst`, typically 2–4% of APK size), transfer only the patch, reconstruct on-device (`zstd -d --long=27 --patch-from=/tmp/AdrenoForgeLauncher.apk ...`), copy to `/data/local/tmp/`, and run `pm install -r`. (If no baseline exists yet, seed `/tmp/AdrenoForgeLauncher.apk` from the installed APK or use `rsync --inplace --no-whole-file`.)

## Mandatory Dual-Gate Capture Protocol (Still Frames + 60fps Motion Strip)
On the real Android handheld (`nsenter -t 1 -m -- /system/bin/sh -c "..."` or `adb shell`):
1. Clear `logcat`, force-stop & launch `com.adrenoforge.launcher/.MainActivity`, wait `2.2–3.5s` for full Vulkan/GLB/ASTC boot.
2. **Still Screencap Gate (4–5 Phases)** tailored to the active genre:
   - **Frame 1**: Neutral gameplay stance / starting layout / figure-ground readability.
   - **Frame 2**: Active core action & contact feedback (strike starburst, boost/drift, jump arc, spell cast, beat hit).
   - **Frame 3**: Peak conflict / physics interaction / multi-biome variety check.
   - **Frame 4**: Victory / Defeat / Menu / Instant Restart verification.
   - **Frame 5**: `[Select]` (`KEYCODE_BUTTON_SELECT = 109`) Dear ImGui Telemetry Overlay.
3. **Motion-Strip Gate (Mandatory for Camera, Physics, Movement, or VFX Changes)**:
   - Still screenshots cannot detect camera whiplash, sudden FOV jumps, ghosting/phasing, or clunky impact pacing.
   - Capture a **5–7s 60fps clip** via `screenrecord --size 960x540 --bit-rate 1400000 --time-limit 6 /data/local/tmp/verify.mp4` while firing real gamepad `input keyevent` sequences.
   - Stream media back efficiently in a single SSH tar pipe (`ssh ... 'tar -C /proc/1/root/data/local/tmp -cf - ...' | tar -xf -`) and generate an **8–12 frame tiled storyboard** (`ffmpeg -vf "fps=5,scale=480:-1,tile=4x3"`) + preview GIF.
4. **Hardware Telemetry Gate**:
   - Check `logcat -d -s AdrenoForgeVK`: zero `E` errors, zero script errors, GPU ms within target frame budget.
   - Check `dumpsys vibrator_manager` after triggering core impacts: verify real hardware motor execution (`Usage=MEDIA`, full non-zero amplitude, expected multi-segment waveform durations).
5. **MANDATORY Vision Inspection**: Open ALL still PNGs AND the tiled motion storyboard with `view_file`. Apply `disciplines/screen-readability-balance` (figure-ground contrast, outlines, contact shadows, HUD overlap, camera smoothness, Intent Legibility Blind Gate). Fix any defect and re-capture.
6. **Clean Exit**: Always leave the user's physical handheld cleanly restarted on the Title Screen so they can pick it up and play immediately!
