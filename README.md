# Project AdrenoForge

**高通 Adreno 740+ 专属原生 C++20 / Vulkan 1.3 掌机游戏引擎 · 虚拟卡带平台 · 全品类 AI 许愿式开发 Skills 生态**

> **实机验证基线**：Qualcomm Snapdragon 8 Gen 2 / G3x Gen 2（**Adreno 740**, Odin 2, 1080p OLED）  
> **实测数据**：1080p 4× MSAA 片上 GMEM + 2K PCF 实时阴影 + ASTC 4×4 PBR + HDR IBL + 16k Compute 粒子 + 12 套全身武术 `ozz` SIMD 骨骼动画：**GPU `5.57–5.87 ms`**，稳锁 **60/120 FPS**，整包原生 APK 仅 **9.0 MB**！

---

## 一、核心特性与架构总览

1. **高通 Adreno TBDR 芯片级渲染核 (`runtime/`)**
   - 单 Pass **4× MSAA 片上 GMEM**（`TRANSIENT_ATTACHMENT` 零 DDR 写回，实测节省 >70% 带宽）
   - 硬件预旋转（`PRE_ROT_90`，同步适配 3D 投影与 Dear ImGui 叠加层）
   - 硬件 **ASTC 4×4 PBR** 纹理阵列（省 75% 显存）+ `meshoptimizer` 顶点缓存重排（ACMR `0.96 → 0.71`）+ FP16 (`mediump`) + LRZ + 64×64 Compute 分块光照 + 2048×2048 PCF 阴影图
2. **12 大商业友好（MIT / Apache-2.0 / Zlib）工业级开源引擎全量直连**
   - **Jolt Physics v5.2.0**（刚体/堆叠木箱油桶/布娃娃 KO/车辆动力学）
   - **ozz-animation**（ARM64 NEON SIMD 骨骼混合 + 离线编译 12 套全身格斗与定向受击动画）
   - **ARM astc-encoder v5.1.0** · **meshoptimizer v0.22** · **VulkanMemoryAllocator (VMA) v3.2.1**
   - **miniaudio v0.11.21**（Android 原生低延迟 `AAudio` 24 声道立体声混音 + 多层打击音效）
   - **EnTT v3.14.0**（ECS 组件池）· **Recast & Detour v1.6.0**（3D NavMesh 实时寻路）
   - **Dear ImGui v1.91.8**（`[Select]` 实机呼出 12 引擎遥测面板）· **Luau（Roblox 官方 ARM64-JIT）** · **cgltf** · **stb_image**
3. **零拷贝虚拟卡带平台（`.agpak` + Wi-Fi 热重载）**
   - 掌机常驻 9 MB 极简底座（`android_launcher/`），玩法以轻量 `.agpak` 虚拟卡带分发，支持 TCP `:19877` Wi-Fi 1 秒热重载与热切换卡带。
4. **全品类 AI 许愿式开发 Skills 生态 v2.0 (`skills/`)**
   - **29 个正交 Skills**（1 总路由 + 5 硬件/引擎核 + 7 跨品类工艺学科 + **12 个掌机品类编排器** + 4 个许愿闭环工作流），覆盖动作、拳皇格斗、漂移赛车、肉鸽、RPG、平台跳跃、双摇杆射击、战棋/塔防、卡牌构筑、益智解谜、音游、休闲模拟/物理派对及跨品类混搭。详见 [skills/CATALOG.md](skills/CATALOG.md)。

---

## 二、目录结构

```text
adrenoforge/
├── runtime/           # C++20 / Vulkan 1.3 原生引擎核、GLSL 着色器、Jolt/ozz/Recast/Luau/ImGui 集成
├── android_launcher/  # Android ARM64 零拷贝掌机底座 (Java HUD + JNI + ASTC/GLB 资产 + build_apk.sh)
├── sdk/               # AI 唯一真相源：engine.d.ts / engine.d.luau 强类型契约、JSON Schema、光照预设
├── skills/            # 29 个全品类 AI 许愿式开发 Skills (router / engine / disciplines / genres / workflows)
├── tools/             # 零依赖 Node 22 工具链：TS->Luau 编译器、预算校验器、.agpak 打包器、Skills 校验器、MCP Server
├── demos/             # 3 个标杆虚拟卡带工程 (neon-rain-harbor / ember-crypt-rogue / lantern-mist-shrine)
├── scripts/           # fetch_third_party.sh（一键拉取 7 个锁定版本的上游 C++ 开源库）
└── third_party/       # 内置 5 个单头文件库 (cgltf / stb / vma / entt / miniaudio)
```

---

## 三、快速上手

### 1. 拉取上游 C++ 开源依赖（首次克隆）
```bash
bash scripts/fetch_third_party.sh
```

### 2. Linux 主机编译与端到端全量验证
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
node tools/test/run_tests.mjs
```

### 3. 常用 CLI & Skills 校验命令
```bash
node tools/src/cli.mjs validate demos/neon-rain-harbor
node tools/src/cli.mjs pack demos/neon-rain-harbor
node tools/src/validate_skills.mjs --write-catalog
```

### 4. 编译高通 Android ARM64 零拷贝掌机 APK（Android NDK r27+）
```bash
bash android_launcher/build_apk.sh
# 输出：android_launcher/build/AdrenoForgeLauncher.apk (~9.0 MB)
```

### 5. 接入 MCP Server（Antigravity / Claude Code / Cursor）
```json
{
  "mcpServers": {
    "adrenoforge": {
      "command": "node",
      "args": ["/path/to/adrenoforge/tools/src/mcp_server.mjs"]
    }
  }
}
```

---

## License
[MIT](LICENSE)（全部 12 项集成开源组件均为 MIT / Apache-2.0 / Zlib 商业友好协议）。
