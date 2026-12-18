# Handover Card: <Game Title> (v<N>)

## 1. Brief Checklist (Honest Verification Status)
- [ ] Core loop & win/lose flow — `VERIFIED ON DEVICE` / `SIMULATOR ONLY` / `MISSING`
- [ ] Controls & 1-button instant restart — `...`
- [ ] Visual readability & Intent Legibility Blind Gate — `...`
- [ ] Audio & linear-actuator haptics — `...`
- [ ] Adreno 740 GPU frame budget (`<= 8.33ms` @ 120Hz or `<= 16.67ms` @ 60Hz) — `...`

## 2. Real Hardware Telemetry (Odin 2 / Adreno 740)
- **FPS / GPU Time**: `... FPS | ... ms (4x MSAA GMEM)`
- **Scene Load**: `... verts / ... tris | ... Jolt bodies | ... MB VMA | ... MB ASTC`
- **Automated Checks**: `validate`, `pack`, `run_tests.mjs`, `screencap` frames inspected via Vision

## 3. Controls Quick Reference
- `[A]` ... | `[B]` ... | `[X]` ... | `[Y]` ... | `[L1/R1]` ... | `[Select]` ImGui Telemetry

## 4. Known Gaps & Next Tuning Ideas
- ...
- **Status**: *Ready for human hands-on feel playtest on handheld.*
