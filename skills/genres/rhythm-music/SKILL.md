---
name: rhythm-music
description: Compositional genre skill for handheld rhythm games and beat-synced action games (Hi-Fi RUSH / Rhythm Heaven / Muse Dash style) anchored strictly to miniaudio AAudio sample clocks with latency calibration and tactile beat haptics.
layer: genre
---

# Genre Skill: Rhythm & Beat-Synced Action

**Orchestrates**: `engine/adrenoforge-luau-sdk`, `engine/adreno-audio-haptics`, `disciplines/game-feel-and-juice`, `disciplines/handheld-ui-controls`, `disciplines/screen-readability-balance`.

## Canonical Handheld Controls & Camera
- **Camera**: Dynamic beat-pulsing stage camera (subtle `1.5%` FOV/scale pulse locked strictly to BPM quarter-notes) keeping note highways or rhythm telegraph rings 100% unobstructed.
- **Controls**:
  - *4-Lane / Dual-Side Handheld*: `D-Pad Left/Up` + `X/A` (or `L1` / `R1` for 2-lane arcade) — ergonomic thumb + shoulder mapping so players never cross hands!
  - *Beat-Action Hybrid*: Standard movement/attack buttons rewarded with `1.5×` damage, golden starburst, and combo multiplier when pressed on the beat.

## Mandatory Genre Mechanics
1. **Audio-Clock-Locked Timing (NEVER Frame-Count `dt`!)**:
   - Compute song time directly from the **miniaudio AAudio** playback clock (`songSec = audioClockSec - userOffsetSec`) so audio and visuals NEVER drift over a 3-minute track even if a frame hiccups.
2. **Clear Judgment Windows & Feedback**:
   - `PERFECT` (`±38 ms` — gold starburst + harmonic chime + crisp haptic tick)
   - `GREAT` (`±78 ms` — cyan flash)
   - `GOOD` (`±115 ms` — soft green)
   - `MISS` (`> 115 ms` — muted thud + combo break)
   - Show subtle `EARLY / LATE` indicator so players immediately self-correct.
3. **Latency Calibration Tool**:
   - Provide a 1-screen Beat Offset Calibration (`-100 ms .. +100 ms` in `5 ms` steps via `L1/R1`) persisted in local settings for Bluetooth vs built-in speaker play.
4. **Data-Driven Beatmaps**: Author tracks as `{ bpm, offsetSec, notes: [{ beat, lane, type ("tap"|"hold"|"double") }] }` so new songs/difficulties (`Normal / Hard`) drop in purely as data.

## Automated Playtest Scenario
1. Run an automated bot hitting notes at `0 ms`, `+30 ms`, and `+90 ms` offsets; verify exact `PERFECT / PERFECT / GOOD` grading and zero audio-visual drift across 120 seconds.
2. Assert `120 Hz` mode stays `<= 7.5 ms` GPU for ultra-low input-to-photon latency.
