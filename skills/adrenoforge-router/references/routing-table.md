# AdrenoForge Routing Table & Hybrid Genre Recipes

Use this table to map natural-language creator wishes to the exact minimal skill bundle.

## Single-Intent Routing

| Creator Wish Example | Skill Bundle to Load |
| :--- | :--- |
| "做一个赛博朋克横版动作游戏" | `workflows/wish-game-loop` + `genres/action-brawler` + `disciplines/game-feel-and-juice` + `engine/adrenoforge-luau-sdk` |
| "用我们引擎重制一个拳皇风格 1v1 格斗" | `workflows/wish-game-loop` + `genres/fighting-kof` + `engine/adreno-physics-animation` + `disciplines/game-feel-and-juice` |
| "做一个海边公路漂移赛车，支持和幽灵车竞速" | `workflows/wish-game-loop` + `genres/arcade-racer` + `engine/adreno-physics-animation` + `disciplines/procedural-gen-levels` |
| "做一个类似哈迪斯的俯视角肉鸽地牢" | `workflows/wish-game-loop` + `genres/roguelike-dungeon` + `disciplines/procedural-gen-levels` + `disciplines/progression-economy-save` |
| "做一个八方旅人风 HD-2.5D 回合制 RPG" | `workflows/wish-game-loop` + `genres/rpg-adventure` + `disciplines/camera-and-visual-direction` + `disciplines/progression-economy-save` |
| "做一个像蔚蓝或空洞骑士的平台跳跃" | `workflows/wish-game-loop` + `genres/platformer-metroidvania` + `disciplines/game-feel-and-juice` + `disciplines/procedural-gen-levels` |
| "做一个双摇杆弹幕割草 / 吸血鬼幸存者" | `workflows/wish-game-loop` + `genres/shooter-twin-stick` + `disciplines/ai-and-encounters` + `disciplines/progression-economy-save` |
| "做一个像素战棋或 3D 塔防" | `workflows/wish-game-loop` + `genres/tactics-strategy` + `disciplines/ai-and-encounters` + `disciplines/handheld-ui-controls` |
| "做一个杀戮尖塔风格的掌机卡牌构筑" | `workflows/wish-game-loop` + `genres/deckbuilder-card` + `disciplines/handheld-ui-controls` + `disciplines/progression-economy-save` |
| "做一个极简推箱子 / 三消 / 一分钟街机小游戏" | `workflows/wish-game-loop` + `genres/puzzle-arcade` + `disciplines/screen-readability-balance` |
| "做一个踩节拍打怪的音游动作游戏" | `workflows/wish-game-loop` + `genres/rhythm-music` + `engine/adreno-audio-haptics` + `disciplines/game-feel-and-juice` |
| "做一个黄昏钓鱼模拟经营或搞笑物理派对" | `workflows/wish-game-loop` + `genres/cozy-sim-party` + `disciplines/progression-economy-save` + `engine/adreno-physics-animation` |
| "人物打斗毫无物理感、不够拳拳到肉" | `disciplines/game-feel-and-juice` + `engine/adreno-physics-animation` + `engine/adreno-audio-haptics` |
| "画面贴图感太重、太暗或 UI 重叠看不清" | `disciplines/camera-and-visual-direction` + `disciplines/screen-readability-balance` + `engine/adreno-3d-assets-bakery` |
| "帮我把卡带推到 Odin 2 上真机跑测验收" | `workflows/adreno-device-playtest` + `engine/adreno-gpu-pbr-budget` |

## Hybrid Genre Composition Rules

When a wish blends 2 genres, assign ONE **Primary Loop** (owns camera, controls, win/lose) and ONE **Secondary System** (grafts progression, rules, or timing):
- **卡牌肉鸽 (Deckbuilder Roguelike)**: Primary `genres/deckbuilder-card` + Secondary `genres/roguelike-dungeon`
- **节奏格斗 / 节奏地牢 (Rhythm Action)**: Primary `genres/action-brawler` (or `roguelike-dungeon`) + Secondary `genres/rhythm-music`
- **战棋 RPG (Tactical JRPG)**: Primary `genres/tactics-strategy` + Secondary `genres/rpg-adventure`
- **开放箱庭钓鱼冒险**: Primary `genres/cozy-sim-party` + Secondary `genres/rpg-adventure`
- **车辆战斗 / 道具卡丁车**: Primary `genres/arcade-racer` + Secondary `genres/shooter-twin-stick`
- **银河城 + 魂系动作**: Primary `genres/platformer-metroidvania` + Secondary `genres/action-brawler`
