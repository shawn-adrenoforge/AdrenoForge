# AdrenoForge Sharp Edges (Real Odin 2 / Adreno 740 Pitfalls)

Every item below was hit and verified on real Qualcomm Snapdragon 8 Gen 2 (`Adreno740v2`) hardware. Never repeat these mistakes.

## 1. [CRITICAL] `ts2luau.mjs` Compiler Constraints
- **No JS ternary `cond ? a : b`**: Breaks Luau transpilation. Always expand to `let x: T = b; if (cond) { x = a; }`.
- **No single-line `if (cond) { stmt; }`**: Always put opening brace, body, and closing brace on separate lines.
- **No bitwise operators (`&`, `|`, `^`, `<<`, `>>`)**: Luau does not use C bitwise operators; use arithmetic comparisons or integer flags (`ev >= 4`, `(x % 2) === 0`).
- **No dynamic `any` or untyped object literals**: Explicitly annotate all local variables and helper parameters.

## 2. [CRITICAL] Android APK Asset Packaging (`android_launcher/build_apk.sh`)
- Adding any new asset directory (such as `assets/textures/*.astc`, `assets/models/*.glb`, or `assets/audio/*.wav`) MUST also be copied inside `android_launcher/build_apk.sh` into `$OUT/assets/...`, otherwise Android `AAssetManager_open()` fails silently at boot.
- Always run `node tools/src/cli.mjs pack demos/<name>` before `build_apk.sh` so the latest `.agpak` is embedded.

## 3. [HIGH] Qualcomm Adreno `PRE_ROT_90` Pre-Rotation
- Odin 2's OLED panel reports `VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR` (`1080x1920` physical vs `1920x1080` landscape display).
- All 3D projection matrices multiply `Mat4::pre_rotate_z(pre_rot_deg)` to avoid SurfaceFlinger secondary rotation bandwidth cost.
- Any 2D overlay rendered inside Vulkan (such as **Dear ImGui**) MUST transform its vertices and clip rects with `prerotate_imgui_draw_data(...)` and set `DisplaySize` to landscape `(1920, 1080)`, otherwise UI renders sideways!

## 4. [HIGH] GLSL Vulkan 1.3 Mobile Qualifiers
- In fragment shaders (`pbr_3d_lrz.frag`), do NOT write `outColor = mediump vec4(...)` — `mediump` is only valid on variable declarations, not constructor expressions. Write `outColor = vec4(...)`.
- Always check `vkCreateGraphicsPipelines` and `vkCreateComputePipelines` return codes in logcat (`cull=0 comp=0 shadow=0 sky=0 pbr=0 vol=0 part=0`).

## 5. [HIGH] Mixamo & Blender Bone Axes (`glb_loader.cpp`)
- On Mixamo rigs (`hero_soldier.glb`):
  - `mixamorig:Hips` translation is in **centimeters** (`T[2]` = vertical height ~98cm idle, `+T[1]` = forward).
  - Knees (`LeftLeg`, `RightLeg`): **`+rx` bends backward** anatomically (`-rx` hyperextends forward — never use negative!).
  - Thighs (`LeftUpLeg`, `RightUpLeg`): **`-rx` lifts thigh forward**, `+rx` extends leg backward.
  - Forearms are **mirrored**: `RightForeArm` bends inward with `+rx`; `LeftForeArm` bends inward with `-rx`.
- Always visually inspect synthesized or imported clips on real hardware via `screencap` + Vision before trusting bone math.

## 6. [MEDIUM] Android Gamepad Button Interception (`MainActivity.java`)
- Never hijack standard gameplay buttons (`Select`, `Start`, `A/B/X/Y`, `L1/R1`) in Java unless intended as a console OS shortcut; forward `Select` (`BTN_SELECT = 1 << 13`) to native C++ for ImGui telemetry/tweak panels and keep `R1` or pause menu for cartridge switching.

## 7. [MEDIUM] Hitstop & Combat Sync
- Never apply damage, hitstop, and knockback on Frame 0 of `[X]` press — delay active hitbox resolution `50–95 ms` to match the animated weapon/limb contact frame, and freeze `anim_dt = 0` during hitstop while vibrating struck targets at 50Hz.
- During `hitstop`, do NOT advance `impact_stars` age so the 3D KOF Contact Starburst stays razor-bright throughout the freeze frame.
