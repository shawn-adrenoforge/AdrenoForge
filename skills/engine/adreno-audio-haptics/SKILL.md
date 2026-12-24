---
name: adreno-audio-haptics
description: Design low-latency miniaudio AAudio 24-voice spatial SFX, adaptive BGM, audio-clock rhythm sync, and Android 13+ USAGE_MEDIA multi-pattern full-amplitude linear-actuator haptic waveforms for Qualcomm handhelds.
layer: engine
---

# Adreno Audio (miniaudio AAudio) & Haptics Skill

Sound and tactile vibration deliver half of handheld immersion. AdrenoForge runs **miniaudio v0.11.21** directly on Android's low-latency **AAudio** backend with 24 stereo-panned voices and an analog soft-clipping limiter.

## 1. Layered SFX & Spatial Mixing Rules
1. **Never Reuse One Flat Hit Sound & Match Duration to Action**: Differentiate impact weights acoustically and ensure sustained actions (e.g., `1.5–2.0s` turbo boosts, beam charges) have matching sustained audio envelopes rather than prematurely cutting off at `0.5s`:
   - Light hit / slash whoosh (`sfx_katana_slash`, `sfx_hit_impact`)
   - Heavy launcher / shatter / crit (`sfx_hit_heavy` — sub-bass punch `195→32Hz` + crack + harmonic ring)
   - Seismic slam / explosion (`sfx_ground_slam` — `128→26Hz` boom + debris noise)
   - Blocked / armored hit (`sfx_guard_clang` — high-Q metallic deflect)
   - Perfect parry / rhythm exact (`sfx_perfect_parry` — harmonic chime + sharp transient)
2. **Pitch & Stereo Panning Variation**:
   - Vary pitch (`±6%`, or musical scale progression for combo/pickup chains) so rapid events feel rewarding and never robotic.
   - Map world X offset relative to camera center into stereo pan (`-0.85 .. +0.85`).
3. **Adaptive BGM & Genre Sound Kits**:
   - Switch `audio.setBgmIntensity(0 | 1 | 2)` smoothly across Title/Pause (`0`), Exploration/Normal (`1`), and Boss/Climax/Fever (`2`).
   - For **Rhythm**: drive judgment strictly from the audio playback sample clock (never raw frame `dt` accumulation) and expose a ±50ms audio offset calibration.

## 2. Handheld Linear-Actuator Haptics Engineering (Android 13+ / Qualcomm HV-Haptics)
Single short `14–28ms` `DEFAULT_AMPLITUDE` calls under default `Usage=TOUCH` are frequently attenuated or **completely imperceptible** through thick `6"–7"` handheld shells. Follow these 4 hardware rules:
1. **Always Use `VibrationAttributes.USAGE_MEDIA` (API 33+)**:
   - Drive Android's `VibratorManager` (`CombinedVibration.createParallel(effect)`) with `VibrationAttributes.Builder().setUsage(VibrationAttributes.USAGE_MEDIA).build()` (falling back to `AudioAttributes.USAGE_GAME` on API < 33) so game rumble is never muted or softened by system touch-feedback policies.
   - Optionally mirror the same `VibrationEffect` to any attached external controller via `InputDevice.getVibratorManager()`.
2. **Design Multi-Segment Full-Amplitude Waveforms (`VibrationEffect.createWaveform`)**:
   - **Micro Pickup Tick** (coin, crystal, UI confirm): `24–30 ms`, amplitude `140–160`
   - **Spring Takeoff / Light Action** (jump, double jump, parry, card play): dual-step `60–90 ms`, peak amplitude `200–225`
   - **Touchdown / Solid Head-Bonk**: crisp `45–55 ms`, amplitude `195–210`
   - **Heavy Impact / Obstacle Shatter / Finisher**: punchy 2–3 segment crunch `200–260 ms`, peak amplitude `255` (`[0, 80, 20, 70, 18, 48]`)
   - **Sustained Boost / Engine Surge**: multi-stage decaying launch wave (`450–520 ms`, amplitude `255 → 125`) followed by subtle rhythmic continuation pulses every `~280 ms` while active
   - **Damage / Hard Wall Bonk**: sharp triple-buzz `260–300 ms`, amplitude `255 → 185`
   - **Victory / Milestone Fanfare**: celebratory rhythmic cadence (`~400–450 ms`, peaking at `255`)
3. **Priority Non-Interruption & Low-Latency Polling**:
   - Poll native haptic queues at `<= 12 ms` (`>= 80 Hz`) and track `(activePriority, activeUntilMs)` so low-priority pickup ticks NEVER cancel an active heavy impact or launch waveform, while a higher-priority impact can immediately override a subtle engine hum.
4. **Verify on Real Hardware**: Always inspect `dumpsys vibrator_manager` during device QA to confirm `Usage=MEDIA`, full amplitude (`1.0`), and exact multi-segment waveform execution.
