---
name: adreno-audio-haptics
description: Design low-latency miniaudio AAudio 24-voice spatial SFX, adaptive BGM, audio-clock rhythm sync, and Qualcomm handheld linear-actuator haptic waveforms.
layer: engine
---

# Adreno Audio (miniaudio AAudio) & Haptics Skill

Sound and tactile vibration deliver half of handheld immersion. AdrenoForge runs **miniaudio v0.11.21** directly on Android's low-latency **AAudio** backend with 24 stereo-panned voices and an analog soft-clipping limiter.

## Layered SFX & Spatial Mixing Rules
1. **Never Reuse One Flat Hit Sound**: Differentiate impact weights acoustically:
   - Light hit / slash whoosh (`sfx_katana_slash`, `sfx_hit_impact`)
   - Heavy launcher / crit (`sfx_hit_heavy` — sub-bass punch `195→32Hz` + crack + metallic ring)
   - Seismic slam / explosion (`sfx_ground_slam` — `128→26Hz` boom + debris noise)
   - Blocked / armored hit (`sfx_guard_clang` — high-Q metallic deflect)
   - Perfect parry / rhythm exact (`sfx_perfect_parry` — harmonic chime + sharp transient)
2. **Pitch & Stereo Panning Variation**:
   - Slightly vary pitch (`±6%` or escalating per combo hit `1.04 → 1.12 → 1.22`) so rapid hits never sound robotic.
   - Map world X offset relative to camera center into stereo pan (`-0.85 .. +0.85`).
3. **Adaptive BGM & Genre Sound Kits**:
   - Switch `audio.setBgmIntensity(0 | 1 | 2)` smoothly across Title/Pause (`0`), Exploration/Normal Combat (`1`), and Boss Phase 2 / Final Lap / Low-HP Fever (`2`).
   - For **Racing**: map engine RPM to continuous harmonic saw/sine oscillator pitch + filtered white noise for tire slip/drift.
   - For **Rhythm**: drive note judgment strictly from the audio playback sample clock (never frame-count `dt` accumulation) and expose a user ±50ms audio offset calibration.

## Linear-Actuator Haptics Ladder (`juice.hapticsPulse(intensity, durationSec)`)
- **Micro tick** (UI scroll, jump take-off, landing): `intensity 0.18–0.30`, `18–30 ms`
- **Crisp tap** (light slash, dash, card play, rhythm beat): `intensity 0.45–0.65`, `40–55 ms`
- **Heavy thud** (launcher, parry, turbo boost, wall crash): `intensity 0.80–0.95`, `70–100 ms`
- **Seismic finisher** (Earth Breaker slam, KO, boss phase break): `intensity 1.0`, `100–150 ms`
