# Handover Card: <Game Title> (v<N>)

## 1. Brief Checklist (Honest Verification Status)
- [ ] Core loop & win/lose flow — `VERIFIED ON DEVICE` / `SIMULATOR ONLY` / `MISSING`
- [ ] Controls, edge-trigger feel & 1-button instant restart — `...`
- [ ] Solid physics invariants (`--test-physics` regression suite) — `...`
- [ ] Visual readability, 3-tier figure-ground contrast & Intent Legibility Blind Gate — `...`
- [ ] Dynamic motion & camera smoothness (60fps storyboard verified) — `...`
- [ ] Audio & linear-actuator haptics (`dumpsys vibrator_manager` verified) — `...`
- [ ] Adreno GPU frame budget (`<= 8.33ms` @ 120Hz or `<= 16.67ms` @ 60Hz) — `...`

## 2. Real Hardware Telemetry (Snapdragon / Adreno Handheld)
- **FPS / GPU Time**: `... FPS | ... ms (4x MSAA GMEM)`
- **Scene Load**: `... verts / ... tris | ... Jolt bodies | ... MB VMA | ... MB ASTC`
- **Automated Checks**: `validate`, `pack`, `--test-physics`, `run_tests.mjs`, still `screencap` + 60fps `screenrecord` motion strip inspected via Vision, `dumpsys vibrator_manager` (`Usage=MEDIA`)

## 3. Controls Quick Reference
- `[A]` ... | `[B]` ... | `[X]` ... | `[Y]` ... | `[L1/R1]` ... | `[Select]` ImGui Telemetry

## 4. Known Gaps & Next Tuning Ideas
- ...
- **Status**: *Ready for human hands-on feel playtest on handheld.*
