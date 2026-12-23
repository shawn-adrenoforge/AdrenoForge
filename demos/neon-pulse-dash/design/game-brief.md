# Game Brief: Neon Pulse Dash（霓虹脉动冲刺 · V2 赛博机甲雕塑版）

- **Cartridge ID**: `neon-pulse-dash`
- **Creator's Exact Wish**:
  - Original: "导演版本：自动高速横版奔跑，按 `[A]` 或 `[R1]` 跳跃（按住连跳），包含普通方块跳跃、黄色自动弹跳板、飞船传送门（按住上升松开下降）、重力反转门；关卡严格踩 132 BPM 合成器电音鼓点，全长约 60 秒；锁定 120Hz，跳跃旋转 90° 严丝合缝落地，死亡炸成 Jolt 物理碎块 + 0.35 秒瞬间重开，支持 `[X]` 切换练习模式自动插旗。"
  - Art Direction Revision: "游戏元素正方形，三角形等，是不是太单调了" → Upgraded every geometric primitive to **articulated AAA Cyber-Mecha Sci-Fi Sculptures** (*Ghostrunner* × *Thumper* × *Geometry Dash*) while preserving razor-sharp hitboxes and 0.2s OLED color readability.
- **Genre Composition**: Primary `genres/platformer-metroidvania` + Secondary `genres/rhythm-music`
- **Disciplines Loaded**: `game-feel-and-juice`, `camera-and-visual-direction`, `handheld-ui-controls`, `screen-readability-balance`
- **Engine Skills Loaded**: `adrenoforge-luau-sdk`, `adreno-gpu-pbr-budget`, `adreno-physics-animation`, `adreno-audio-haptics`
- **Target Hardware & FPS**: Qualcomm Adreno 740 (Odin 2, 1080p OLED, **120 FPS / GPU `<= 7.5 ms`**)
- **Effort Tier**: `Arcade` (up to 8 playtest & polish passes)

## 1. V2 Cyber-Mecha Element Grammar (Exact Hitbox + AAA Mechanical Silhouette)
- **Hero (Cube Mode) → Articulated Cyber-Core Drone**: 4 beveled brushed-titanium wing-petals orbiting a blazing spinning `#00F0FF` gyro core. Petals flare open on jump/boost and snap shut flush on landing with cyan maglev spark burst.
- **Ship Mode → Cyber Valkyrie Twin-Wing Jet**: Sleek cyber-fighter chassis docking the glowing core, dual ion afterburners, pitch smoothly tracks flight velocity.
- **Spikes → High-Voltage Plasma Laser-Pylons**: Industrial hazard-striped steel base + focusing emitter + crackling `#FF1E56` crimson plasma spire.
- **Sawblades → Gantry-Mounted Ion Saw Rotors**: Metallic articulated arm + beveled tungsten hub + glowing crimson plasma teeth + flying sparks.
- **Jump Pads & Orbs → Hydraulic Golden Catapults & Dual-Gimbal Gyro Boost Rings**: Piston-driven golden deck launchers + dual counter-rotating golden mechanical gyroscopes.
- **Portals → Armored Mechanical Warp Stargates**: Heavy titanium octagonal stargate frames with swirling cyan (Ship) or magenta (Gravity Flip) plasma vortices.
- **Practice Checkpoints & Death → Emerald Hover-Drone Beacon & Jolt Armor Shard Explosion**: Floating hover-drone projecting holographic emerald flag; death shatters 4 titanium armor plates + glowing core sparks via Jolt Physics with `0.35s` zero-friction restart.

## 2. 18-Level Full-Track Campaign (2:50–3:45 / 5 Acts per Stage)
- **Full Campaign Spec**: See `demos/neon-pulse-dash/design/campaign-18-levels.json` — **6 Chapters × 3 Levels = 18 full-length (~3-minute) rhythm-action stages** (`110 BPM → 176 BPM`, ~58 minutes total track runtime).
- **5-Act Musical Structure per Stage**: `Act 1 Intro (0-20%)` → `Act 2 Verse & Dual Route (20-42%)` → `Act 3 Breakdown & Form Shift (42-62%)` → `Act 4 Chorus Overdrive Drop (62-84%)` → `Act 5 Finale / Boss Takedown (84-100%)`.
- **Smart 3-Minute Checkpoints**: Normal Mode provides **2 Auto Relay Gates (`42%` & `80%`)** for zero-frustration progression; **1CC Iron Pulse Mode** disables relays for a full 3-minute no-death Pulse Crown run; `[X]` Practice Mode drops Hover-Drone checkpoints every 8 beats.

## 3. Handheld Controls & Deep Action-Rhythm Mechanics (100% Gamepad Playable)
| Input | Action |
| :--- | :--- |
| `A` or `R1` (Short Tap vs Long Hold) | **Short Tap**: crisp low-arc Short Hop (cuts ascent on release) / **Long Hold**: 200ms Ion-Boosted High Jump (golden flare + higher arc) / Thrust Up in Valkyrie Jet |
| `R2` | **Phase Dash & Shield-Break**: 0.19s invulnerable burst that shatters orange Laser Shield Barriers (38ms hitstop + shard burst + **instant cooldown reset** + combo multiplier) |
| `B` (Mid-Air / Menu) | **Maglev Ground Slam** in mid-air (fast drop + 360° cyan shockwave ring) / Remove last checkpoint or Back in Menus |
| `L1` | Live toggle between **3D Cinematic Side Perspective** & **3D Over-the-Shoulder Chase** camera |
| `X` | Toggle Practice Mode (`ON`: auto-deploy Hover-Drone checkpoint every 8 beats + manual drop) |
| `Start` / `Select` | Pause (Audio Offset `±50ms` / Restart) / Dear ImGui 120Hz Telemetry Overlay |

## 4. Must Keep / Must Avoid
- **Keep**: Instant `[A]` entry, `< 0.35s` zero-friction restart, rock-solid 120Hz frame pacing, crisp high-contrast OLED colors with tight surgical Bloom (`threshold 0.82+`, zero constant chromatic blur), distinct short-hop vs long-hold jump arcs, rewarding Phase Dash shield-breaks & high-route Gold Beat Shards, full ~3-minute 5-Act stage pacing.
- **Avoid**: Plain flat primitives, washed-out/milky over-bloomed colors, passive 1-button monotony, short 1-minute filler stages, frame-rate-dependent audio drift.

## 5. V1 Delivery Scope vs Deferred
- **In V1**: Data-driven 18-level campaign loader (`campaign-18-levels.json`, all 18 full 3-minute 5-Act stages playable with chapter select, 54 Gold Beat Shards, Auto Relay Gates, 1CC Crowns & Practice Drones), native Vulkan 1.3 3D PBR Cyber-Mecha renderer + GPU particle engine + surgical HDR Bloom, Jolt 3D armor shatter physics, `miniaudio` AAudio BPM-locked procedural synthwave engine (110–176 BPM), `.agpak` cartridge + Odin 2 verification.
- **Deferred to V2**: User custom level editor, online ghost leaderboards.
