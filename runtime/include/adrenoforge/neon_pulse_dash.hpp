#pragma once

#include "adrenoforge/mesh_3d.hpp"
#include "adrenoforge/physics_3d.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace adrenoforge {

struct NpdLevelMeta {
    int id;
    int chapter;
    const char* name;
    int stars;
    float bpm;
    float duration_sec;
    float speed_scale;
    int biome; // 0=skyway, 1=gyro_port, 2=valkyrie_tunnel, 3=antigrav_reactor, 4=cyber_abyss, 5=overdrive_sanctum
    bool default_chase_cam;
    bool has_ship;
    bool has_grav;
    bool has_barrier;
    bool has_orb;
    bool has_slam_pad;
    bool has_moving_saw;
    bool has_laser_gate;
    bool has_boss;
};

static constexpr std::array<NpdLevelMeta, 18> kNpdCampaign18 = {{
    { 1, 1, "第1关 · 棉花糖晴空赛道",   1, 110.0f, 170.0f, 0.96f, 0, false, false, false, false, false, false, false, false, false},
    { 2, 1, "第2关 · 彩虹跳跳糖大桥",   1, 118.0f, 175.0f, 1.00f, 0, false, false, false, false, false, false, false, false, false},
    { 3, 1, "第3关 · 脆皮饼干冲刺道",   2, 124.0f, 180.0f, 1.03f, 0, false, false, false, true,  false, false, false, false, false},
    { 4, 2, "第4关 · 芒果布丁摩天轮",   2, 126.0f, 180.0f, 1.06f, 1, false, false, false, true,  true,  false, false, false, false},
    { 5, 2, "第5关 · 草莓奶昔云端弯",   3, 130.0f, 184.0f, 1.08f, 1, false, false, false, true,  true,  true,  false, false, false},
    { 6, 2, "第6关 · 糖果海港嘉年华",   3, 134.0f, 188.0f, 1.11f, 1, false, false, false, true,  true,  true,  false, false, false},
    { 7, 3, "第7关 · 星光滑翔大冒险",   3, 132.0f, 185.0f, 1.12f, 2, false, true,  false, false, true,  false, false, false, false},
    { 8, 3, "第8关 · 旋转棒棒糖乐园",   4, 138.0f, 190.0f, 1.15f, 2, false, true,  false, true,  false, false, true,  false, false},
    { 9, 3, "第9关 · 泡泡糖飞行赛道",   4, 142.0f, 195.0f, 1.18f, 2, false, true,  false, true,  true,  true,  true,  false, false},
    {10, 4, "第10关 · 奇幻倒立冰淇淋",  4, 144.0f, 190.0f, 1.20f, 3, false, false, true,  false, true,  false, false, false, false},
    {11, 4, "第11关 · 梦幻水晶镜子城",  5, 148.0f, 195.0f, 1.23f, 3, false, false, true,  true,  true,  true,  false, false, false},
    {12, 4, "第12关 · 缤纷糖果大派对",  5, 152.0f, 200.0f, 1.26f, 3, true,  true,  true,  true,  true,  true,  true,  true,  false},
    {13, 5, "第13关 · 星星连跳彩虹谷",  5, 155.0f, 195.0f, 1.28f, 4, false, false, false, true,  true,  true,  false, false, false},
    {14, 5, "第14关 · 云朵滑翔奇遇记",  5, 160.0f, 200.0f, 1.31f, 4, false, true,  true,  true,  true,  false, true,  false, false},
    {15, 5, "第15关 · 闪电柠檬汽水湾",  5, 166.0f, 205.0f, 1.34f, 4, true,  true,  true,  true,  true,  true,  true,  true,  false},
    {16, 6, "第16关 · 冰雪薄荷甜甜圈",  6, 168.0f, 205.0f, 1.36f, 5, false, true,  true,  true,  true,  true,  true,  true,  false},
    {17, 6, "第17关 · 糖果国王大游行",  6, 172.0f, 215.0f, 1.38f, 5, true,  true,  false, true,  true,  true,  true,  true,  true },
    {18, 6, "第18关 · 终极彩虹王冠杯",  6, 176.0f, 225.0f, 1.42f, 5, true,  true,  true,  true,  true,  true,  true,  true,  true }
}};

enum class NpdObjType : uint8_t {
    Spike = 0,
    SpikeTop,
    Block,
    Pad,
    SuperPad,
    Orb,
    Barrier,
    Shard,
    Saw,
    LaserGate,
    PortalShip,
    PortalCube,
    PortalGrav,
    PortalGravNorm,
    RelayGate,
    BossNode,
    // New Dynamic Moving Obstacles & Rich 3D Shapes
    HoverSpike,   // Horizontal/vertical rail-sliding patrol laser turret
    Crusher,      // Beat-synced hydraulic ceiling crusher pillar
    Pendulum,     // Swinging plasma mace pendulum suspended from gantry
    PatrolDrone,  // Hovering winged security interceptor drone
    MovingBlock,  // Vertically/horizontally gliding maglev sky-platform
    // New Collectible Reward Items (4 total with Shard!)
    Crystal,      // Cyan pulse crystal jump-arc ribbons (score + combo + magnet-pullable)
    ShieldPickup, // Emerald Aegis Shield Core (absorbs 1 fatal hit!)
    MagnetPickup, // Violet-Gold Hyper-Magnet Core (6.5s crystal magnet + instant dash reset + 2x combo)
    BoostPad      // Mario-Kart Rainbow Chevron Road Boost Panel (auto Super Nitro Turbo!)
};

struct NpdObject {
    NpdObjType type = NpdObjType::Spike;
    float x = 0.0f;
    float y = 0.0f;
    float w = 1.0f;
    float h = 1.2f;
    float base_y = 0.0f;
    float amp = 0.0f;
    float freq = 0.0f;
    bool flag = false; // broken / taken / used / ceiling-mount
    float base_x = 0.0f;
    float phase = 0.0f;
};

struct NpdShockRing {
    float x, y, z;
    float r, max_r;
    float life, max_life;
    float cr, cg, cb;
    bool vertical = false; // True for vertical Mach sonic-boom rings perpendicular to the track!
};

struct NpdParticle {
    float x, y, z;
    float vx, vy, vz;
    float r, g, b;
    float size;
    float life, max_life;
    float grav;
};

struct NpdCheckpoint {
    float x = 4.0f;
    float y = 0.55f;
    bool ship_mode = false;
    float grav = 1.0f;
    bool is_relay = false;
};

struct NpdInput {
    bool jump_down = false;
    bool jump_pressed = false;
    bool jump_released = false;
    bool dash_pressed = false;
    bool slam_pressed = false;
    bool cam_toggle_pressed = false;
    bool practice_pressed = false;
    bool prev_level_pressed = false;
    bool next_level_pressed = false;
};

struct NpdSfxEvent {
    const char* id;
    float vol;
    float pitch;
};

// Full 18-Level (~3-Minute 5-Act) 3D Action-Rhythm Game Engine backed by Jolt 120Hz CCD + Constraints
class NeonPulseDashEngine {
public:
    static constexpr float kBaseSpeed = 14.5f;
    static constexpr float kTrackH = 4.85f;
    static constexpr float kFixedDt = 1.0f / 120.0f;

    int level_index = 0; // 0..17 (all 18 levels!)
    float course_len = 2400.0f;
    float speed = kBaseSpeed;
    float bpm = 110.0f;

    // Player deterministic 120Hz kinematics + Scheme A Double Jump + Powerups
    float px = 4.0f;
    float py = 0.55f;
    float pvy = 0.0f;
    float prot = 0.0f;
    bool ship_mode = false;
    float grav = 1.0f; // +1 normal, -1 inverted
    bool grounded = true;
    float coyote_timer = 0.0f;
    float jump_hold_timer = 0.0f;
    float jump_buffer = 0.0f;
    bool jump_holding_active = false;
    bool is_high_jumping = false;
    int air_jumps_left = 1;       // Scheme A: 1 Tactical Jet Double Jump (refreshed on land/pad/orb/dash-break!)
    float djump_spin_timer = 0.0f;
    bool double_jumped = false;
    float dash_timer = 0.0f;
    float dash_max_dur = 0.68f;
    float dash_cd = 0.0f;
    float dash_cd_max = 0.85f;
    float boost_flash = 0.0f;      // White-gold ignition flash on turbo start!
    float boost_ring_accum = 0.0f; // Periodic vertical Mach sonic-boom ring emitter!
    bool slamming = false;
    bool has_shield = false;      // Emerald Aegis Shield Core (absorbs 1 fatal impact!)
    float invuln_timer = 0.0f;
    float magnet_timer = 0.0f;    // Hyper-Magnet Pulse Field (pulls nearby Pulse Crystals!)
    int crystals_collected = 0;
    int crystal_streak = 0;       // Drives C-Major Do-Re-Mi-Fa-So-La-Ti-Do music-box scale!
    float crystal_streak_timer = 0.0f;
    int perfect_beats = 0;
    float beat_flash_timer = 0.0f;
    float synced_beat_phase = -1.0f; // >=0 when driven sample-accurately by AAudio PCM clock!
    bool dead = false;
    float dead_timer = 0.0f;
    bool cleared = false;

    // Feature 1 & 3: Kids Candy Mode (3 Hearts, Rainbow Checkpoints, Forgiving) & 5 Mario-Kart 3D Skins!
    bool kids_mode = true;        // Default ON for 7-year-old daughter! Toggleable anytime!
    int hearts = 3;
    int max_hearts = 3;
    int skin_id = 0;              // 0=草莓猫耳车, 1=奶油公主车, 2=彩虹独角兽, 3=樱花兔兔车, 4=星星魔法车
    static constexpr int kSkinCount = 5;

    static const char* skin_name(int id) {
        static constexpr const char* kNames[kSkinCount] = {
            "草莓猫耳车", "奶油公主车", "彩虹独角兽", "樱花兔兔车", "星星魔法车"
        };
        return kNames[((id % kSkinCount) + kSkinCount) % kSkinCount];
    }

    void cycle_skin() {
        skin_id = (skin_id + 1) % kSkinCount;
        sfx_queue.push_back({"sfx_crystal", 0.78f, 1.2599f + skin_id * 0.14f});
        emit_burst(px, py + 0.45f, 0.0f, 1.0f, 0.52f, 0.76f, 26, 6.2f, 0.13f, 0.42f, -6.0f);
        banner = std::string("✨ 换上新赛车：") + skin_name(skin_id) + "！";
        banner_timer = 1.6f;
    }

    void toggle_kids_mode(Physics3DWorld* phys = nullptr) {
        kids_mode = !kids_mode;
        load_level(level_index, phys);
        sfx_queue.push_back({"sfx_beat_perfect", 0.78f, kids_mode ? 1.15f : 0.92f});
        banner = kids_mode ? "💗 宝宝糖果模式：3颗红心 + 彩虹旗！" : "🔥 挑战冲刺模式：全速3分钟赛道！";
        banner_timer = 1.8f;
    }

    // Campaign Progression, Checkpoints & Boss
    bool practice_mode = false;
    bool iron_pulse_1cc = true; // True until player hits a relay/dies
    bool chase_camera = false;
    int attempt = 1;
    int score = 0;
    int combo = 1;
    int max_combo = 1;
    int shards_collected = 0;
    int boss_hp = 6;
    int boss_max_hp = 6;
    float hitstop_timer = 0.0f;
    float shake = 0.0f;
    float elapsed = 0.0f;
    float fixed_accum = 0.0f;
    int last_beat_idx = -1;
    uint32_t rng_ = 0xCAFEBABEu;

    // Critically damped second-order springs for tactile mechanical motion
    SpringDamper1D wing_flare_spring;
    SpringDamper1D cam_y_spring;
    SpringDamper1D cam_chase_blend;
    SpringDamper1D boost_fov_spring;     // Smooth Mario-Kart FOV Warp kick (0..1)
    SpringDamper1D kart_wheelie_spring;  // Natural nose-up wheelie lift on turbo ignition
    SpringDamper1D squash_spring;        // Pixar/Nintendo anticipation squat & rebound (1.0 = rest)
    SpringDamper1D driver_lean_spring;   // Mochi-Bot G-force backward lean on launch -> forward lean at speed
    float wheel_spin_rad = 0.0f;         // Integrated high-speed tire rotation angle

    // Real Jolt SliderConstraint piston for tactile mechanical recoil
    uint32_t jolt_piston_body = 0xFFFFFFFFu;

    std::string banner = "第1关 · 棉花糖晴空赛道";
    float banner_timer = 2.5f;

    std::vector<NpdObject> objects;
    std::vector<NpdCheckpoint> checkpoints;
    std::vector<Vec3f> trail;
    std::vector<NpdParticle> particles;
    std::vector<NpdShockRing> shock_rings;
    std::vector<NpdSfxEvent> sfx_queue;

    float current_beat_phase() const {
        if (synced_beat_phase >= 0.0f) return synced_beat_phase;
        float bf = elapsed * (bpm / 60.0f);
        return bf - std::floor(bf);
    }

    // Returns true if current moment is within +/- 17% of a musical quarter-note beat (~85-95ms)!
    bool is_on_beat() const {
        float bp = current_beat_phase();
        return (bp <= 0.17f || bp >= 0.83f);
    }

    float boost_intensity() const {
        if (dash_timer <= 0.0f) return 0.0f;
        float u = std::clamp(dash_timer / std::max(dash_max_dur, 0.01f), 0.0f, 1.0f);
        return std::min(1.0f, std::pow(u, 0.65f) * 1.15f);
    }

    float dash_charge_pct() const {
        if (dash_timer > 0.0f) return 1.0f;
        if (dash_cd <= 0.0f) return 1.0f;
        return std::clamp(1.0f - (dash_cd / std::max(dash_cd_max, 0.01f)), 0.0f, 1.0f);
    }

    int display_speed_kmh() const {
        float base_kmh = kids_mode ? 118.0f : 156.0f;
        float b = std::max(boost_intensity(), boost_fov_spring.value);
        return static_cast<int>(base_kmh + b * 172.0f + std::sin(elapsed * 18.0f) * 2.0f);
    }

    void emit_shock_ring(float x, float y, float z, float max_r, float cr, float cg, float cb,
                         float life = 0.38f, bool vertical = false) {
        if (shock_rings.size() >= 24) shock_rings.erase(shock_rings.begin());
        shock_rings.push_back({x, y, z, 0.25f, max_r, life, life, cr, cg, cb, vertical});
    }

    float rand01() {
        rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
        return static_cast<float>(rng_ & 0xFFFFu) / 65535.0f;
    }

    const NpdLevelMeta& current_meta() const {
        return kNpdCampaign18[static_cast<size_t>(std::clamp(level_index, 0, 17))];
    }

    int current_act() const {
        float pct = progress_pct();
        if (pct < 20.0f) return 1;
        if (pct < 42.0f) return 2;
        if (pct < 62.0f) return 3;
        if (pct < 84.0f) return 4;
        return 5;
    }

    float progress_pct() const {
        return std::clamp((px / std::max(course_len, 1.0f)) * 100.0f, 0.0f, 100.0f);
    }

    void emit_particle(float x, float y, float z, float vx, float vy, float vz,
                       float r, float g, float b, float size, float life, float g_acc = -12.0f) {
        if (particles.size() >= 580) particles.erase(particles.begin());
        particles.push_back({x, y, z, vx, vy, vz, r, g, b, size, life, life, g_acc});
    }

    void emit_burst(float x, float y, float z, float r, float g, float b,
                    int count, float spd, float size = 0.14f, float life = 0.50f, float g_acc = -14.0f) {
        for (int i = 0; i < count; ++i) {
            float th = rand01() * 6.28318f;
            float ph = (rand01() - 0.35f) * 3.14159f;
            float s = spd * (0.4f + rand01() * 0.9f);
            emit_particle(x, y, z,
                          std::cos(th) * std::cos(ph) * s,
                          std::sin(ph) * s + spd * 0.25f,
                          std::sin(th) * std::cos(ph) * s,
                          r, g, b, size * (0.65f + rand01() * 0.7f), life * (0.65f + rand01() * 0.55f), g_acc);
        }
    }

    void load_level(int idx, Physics3DWorld* phys = nullptr) {
        level_index = ((idx % 18) + 18) % 18;
        const auto& m = current_meta();
        bpm = m.bpm;
        const float base_lvl_speed = kBaseSpeed * m.speed_scale;
        speed = base_lvl_speed * (kids_mode ? 0.72f : 1.0f);
        // Mario-Kart ~85s race length in Kids Mode; full ~3-minute endurance course in Challenge Mode!
        course_len = kids_mode ? (speed * (82.0f + m.stars * 3.5f)) : (base_lvl_speed * m.duration_sec);
        chase_camera = m.default_chase_cam;
        attempt = 1;
        iron_pulse_1cc = true;
        hearts = max_hearts;
        elapsed = 0.0f;
        checkpoints.clear();
        build_5act_course(m);
        reset_to_checkpoint(false, phys);
        banner = std::string(m.name);
        banner_timer = 2.6f;
    }

    void reset_to_checkpoint(bool use_cp, Physics3DWorld* phys = nullptr) {
        const NpdCheckpoint* cp = (use_cp && !checkpoints.empty()) ? &checkpoints.back() : nullptr;
        px = cp ? cp->x : 4.0f;
        py = cp ? cp->y : 0.55f;
        pvy = 0.0f;
        prot = 0.0f;
        ship_mode = cp ? cp->ship_mode : false;
        grav = cp ? cp->grav : 1.0f;
        grounded = (py <= 0.62f && grav > 0.0f) || (py >= kTrackH - 0.1f && grav < 0.0f);
        coyote_timer = grounded ? (kids_mode ? 0.135f : 0.085f) : 0.0f;
        jump_hold_timer = 0.0f;
        jump_buffer = 0.0f;
        jump_holding_active = false;
        is_high_jumping = false;
        air_jumps_left = 1;
        djump_spin_timer = 0.0f;
        double_jumped = false;
        dash_timer = 0.0f;
        dash_max_dur = 0.68f;
        dash_cd = 0.0f;
        dash_cd_max = kids_mode ? 0.72f : 0.95f;
        boost_flash = 0.0f;
        boost_ring_accum = 0.0f;
        slamming = false;
        invuln_timer = use_cp && kids_mode ? 1.6f : 0.0f;
        magnet_timer = 0.0f;
        beat_flash_timer = 0.0f;
        crystal_streak = 0;
        crystal_streak_timer = 0.0f;
        hearts = max_hearts;
        dead = false;
        dead_timer = 0.0f;
        cleared = false;
        hitstop_timer = 0.0f;
        shake = 0.0f;
        wing_flare_spring.reset(0.0f);
        cam_y_spring.reset(py);
        cam_chase_blend.reset(chase_camera ? 1.0f : 0.0f);
        boost_fov_spring.reset(0.0f);
        kart_wheelie_spring.reset(0.0f);
        squash_spring.reset(1.0f);
        driver_lean_spring.reset(0.0f);
        wheel_spin_rad = 0.0f;
        trail.clear();
        shock_rings.clear();
        if (!use_cp) {
            score = 0;
            combo = 1;
            max_combo = 1;
            elapsed = 0.0f;
            shards_collected = 0;
            crystals_collected = 0;
            perfect_beats = 0;
            has_shield = false;
            boss_hp = boss_max_hp;
            for (auto& o : objects) {
                if (o.type == NpdObjType::Barrier || o.type == NpdObjType::Shard ||
                    o.type == NpdObjType::Orb || o.type == NpdObjType::BossNode ||
                    o.type == NpdObjType::BoostPad ||
                    o.type == NpdObjType::Crystal || o.type == NpdObjType::ShieldPickup ||
                    o.type == NpdObjType::MagnetPickup || o.type == NpdObjType::Spike ||
                    o.type == NpdObjType::HoverSpike || o.type == NpdObjType::PatrolDrone ||
                    o.type == NpdObjType::Pendulum ||
                    o.type == NpdObjType::Crusher || o.type == NpdObjType::RelayGate) {
                    o.flag = false;
                }
                if (o.base_x > 0.1f) o.x = o.base_x;
                if (o.type == NpdObjType::Crystal) o.y = o.base_y;
            }
        }
        if (phys) {
            phys->reset_harbor_props();
            jolt_piston_body = phys->create_hydraulic_piston(0.0f, 0.35f, 0.0f, -0.22f, 0.38f, 5.0f, 0.72f);
        }
    }

    // Deterministic 5-Act Level Generator with Moving 3D Obstacles & 4 Distinct Reward Items!
    void build_5act_course(const NpdLevelMeta& m) {
        objects.clear();
        uint32_t seed = 0x51A7E001u ^ static_cast<uint32_t>(m.id * 2654435761u);
        auto next_r = [&]() -> float {
            seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
            return static_cast<float>(seed & 0xFFFFu) / 65535.0f;
        };
        auto add_crystal_arc = [&](float x0, float y_low, float y_peak, int count, float step_x) {
            for (int k = 0; k < count; ++k) {
                float t = (count > 1) ? (static_cast<float>(k) / static_cast<float>(count - 1)) : 0.5f;
                float cy = y_low + (y_peak - y_low) * std::sin(t * 3.14159f);
                float cx = x0 + static_cast<float>(k) * step_x;
                objects.push_back({NpdObjType::Crystal, cx, cy, 0.65f, 0.65f, cy, 0.0f, 0.0f, false, cx, static_cast<float>(k) * 0.5f});
            }
        };

        const float base_lvl_speed = kBaseSpeed * m.speed_scale;
        const float beat_dx = speed * (60.0f / m.bpm); // Matches actual running speed so every beat jump fits cleanly!
        const float act2_x = course_len * 0.20f;
        const float act3_x = course_len * 0.42f;
        const float act4_x = course_len * 0.62f;
        const float act5_x = course_len * 0.80f;

        // Place Auto Rainbow Relay Checkpoints (5 dense flags at 16/32/48/64/80% for zero-frustration play!)
        const float relay_fracs[5] = { 0.16f, 0.32f, 0.48f, 0.64f, 0.80f };
        for (float rf : relay_fracs) {
            float rx = course_len * rf - beat_dx * 2.0f;
            objects.push_back({NpdObjType::RelayGate, rx, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, rx, 0.0f});
        }

        // Place 3 Reachable Gold Stars across 28%, 58%, 88% with crystal jump-guide arcs leading right to each star!
        const float shard_xs[3] = { course_len * 0.28f, course_len * 0.58f, course_len * 0.88f };
        const float shard_y = kids_mode ? 2.15f : 3.25f;
        for (int s = 0; s < 3; ++s) {
            objects.push_back({NpdObjType::Shard, shard_xs[s], shard_y, 0.9f, 0.9f, shard_y, 0.0f, 0.0f, false, shard_xs[s], static_cast<float>(s)});
            add_crystal_arc(shard_xs[s] - 2.4f, 1.15f, shard_y - 0.15f, 3, 1.15f);
        }

        // Act 3 Form-Shift Portals (Mario-Kart Hang-Glider or Anti-Grav)
        bool in_ship_zone = false;
        bool in_grav_zone = false;
        if (m.has_ship) {
            objects.push_back({NpdObjType::PortalShip, act3_x, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, act3_x, 0.0f});
            objects.push_back({NpdObjType::PortalCube, act4_x, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, act4_x, 0.0f});
        } else if (m.has_grav) {
            objects.push_back({NpdObjType::PortalGrav, act3_x, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, act3_x, 0.0f});
            objects.push_back({NpdObjType::PortalGravNorm, act4_x, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, act4_x, 0.0f});
        }
        if (m.has_grav && m.has_ship) {
            objects.push_back({NpdObjType::PortalGrav, act4_x + beat_dx * 6.0f, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, act4_x + beat_dx * 6.0f, 0.0f});
            objects.push_back({NpdObjType::PortalGravNorm, act5_x - beat_dx * 4.0f, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, act5_x - beat_dx * 4.0f, 0.0f});
        }

        // Opening Showcase Set-Pieces (x = 12 .. 68m): Mario-Kart Rainbow Boost Pad + moving obstacles + rewards!
        const float pup_y = kids_mode ? 2.45f : 3.25f;
        objects.push_back({NpdObjType::BoostPad, 12.2f, 0.0f, 3.2f, 0.22f, 0.0f, 0.0f, 0.0f, false, 12.2f, 0.0f});
        add_crystal_arc(14.5f, 1.3f, 2.65f, 4, 1.35f);
        objects.push_back({NpdObjType::HoverSpike, 18.0f, 0.0f, 1.0f, 1.35f, 0.0f, 1.65f, 2.1f, false, 18.0f, 0.0f});
        objects.push_back({NpdObjType::MovingBlock, 27.0f, 1.45f, 4.6f, 0.55f, 1.45f, 0.60f, 2.0f, false, 27.0f, 0.5f});
        objects.push_back({NpdObjType::ShieldPickup, 31.5f, pup_y, 0.85f, 0.85f, pup_y, 0.0f, 0.0f, false, 31.5f, 0.0f});
        objects.push_back({NpdObjType::Pendulum, 42.0f, 2.2f, 1.2f, 1.2f, 5.85f, 0.65f, 2.3f, false, 42.0f, 0.0f});
        add_crystal_arc(40.0f, 1.15f, 1.85f, 4, 1.25f);
        objects.push_back({NpdObjType::MagnetPickup, 51.0f, pup_y, 0.85f, 0.85f, pup_y, 0.0f, 0.0f, false, 51.0f, 0.0f});
        objects.push_back({NpdObjType::PatrolDrone, 54.5f, 2.55f, 1.2f, 0.8f, 2.55f, kids_mode ? 0.72f : 1.0f, 2.5f, false, 54.5f, 1.2f});
        objects.push_back({NpdObjType::BoostPad, 60.5f, 0.0f, 3.2f, 0.22f, 0.0f, 0.0f, 0.0f, false, 60.5f, 0.0f});
        objects.push_back({NpdObjType::Crusher, 66.0f, 2.6f, 1.6f, 2.8f, 5.75f, 2.75f, m.bpm / 60.0f, false, 66.0f, 0.0f});
        add_crystal_arc(63.5f, 1.10f, 2.30f, 5, 1.30f);

        // Populate every 2.8-3.8 beats along the course with dynamic moving obstacles & reward ribbons!
        float x = 76.0f;
        int boss_nodes_placed = 0;
        int setpiece_idx = 0;
        (void)base_lvl_speed;
        while (x < course_len - 18.0f) {
            if (std::fabs(x - act3_x) < beat_dx * 2.5f ||
                std::fabs(x - act4_x) < beat_dx * 2.5f ||
                std::fabs(x - act5_x) < beat_dx * 2.5f) {
                x += beat_dx * 2.0f;
                continue;
            }

            in_ship_zone = (m.has_ship && x > act3_x && x < act4_x);
            in_grav_zone = (!in_ship_zone && m.has_grav &&
                            ((!m.has_ship && x > act3_x && x < act4_x) ||
                             (m.has_ship && x > act4_x + beat_dx * 6.0f && x < act5_x - beat_dx * 4.0f)));

            float r = next_r();
            float spacing_beats = (x > act4_x) ? 2.7f : (x > act2_x ? 3.2f : 3.7f);
            if (kids_mode) spacing_beats *= 1.15f;
            if (m.stars >= 5) spacing_beats *= 0.90f;
            setpiece_idx++;

            // Periodic Mint Shield, Berry Star-Magnet & Mario-Kart Rainbow Boost Pads!
            if ((setpiece_idx % 8) == 0) {
                objects.push_back({NpdObjType::ShieldPickup, x - beat_dx * 0.8f, pup_y, 0.85f, 0.85f, pup_y, 0.0f, 0.0f, false, x - beat_dx * 0.8f, 0.0f});
            } else if ((setpiece_idx % 10) == 0) {
                objects.push_back({NpdObjType::MagnetPickup, x - beat_dx * 0.8f, pup_y, 0.85f, 0.85f, pup_y, 0.0f, 0.0f, false, x - beat_dx * 0.8f, 0.0f});
            } else if (!in_ship_zone && !in_grav_zone && (setpiece_idx % 6) == 3) {
                objects.push_back({NpdObjType::BoostPad, x - beat_dx * 1.1f, 0.0f, 3.2f, 0.22f, 0.0f, 0.0f, 0.0f, false, x - beat_dx * 1.1f, 0.0f});
            }

            if (in_ship_zone) {
                bool ceil_mount = (r > 0.5f);
                float sy = ceil_mount ? 3.60f : 1.35f;
                float amp = m.has_moving_saw ? 0.78f : 0.40f;
                objects.push_back({NpdObjType::Saw, x, sy, 2.0f, 2.0f, sy, amp, 2.3f + m.stars * 0.14f, ceil_mount, x, r * 6.28f});
                add_crystal_arc(x - 1.5f, ceil_mount ? 1.4f : 3.5f, ceil_mount ? 1.7f : 3.8f, 3, 1.4f);
                if (m.has_barrier && r > 0.72f) {
                    objects.push_back({NpdObjType::Barrier, x + beat_dx * 1.4f, 1.15f, 0.6f, 2.6f, 1.15f, 0.0f, 0.0f, false, x + beat_dx * 1.4f, 0.0f});
                }
            } else if (in_grav_zone) {
                objects.push_back({NpdObjType::SpikeTop, x, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false, x, 0.0f});
                add_crystal_arc(x - 1.5f, 2.8f, 1.9f, 3, 1.4f);
                if (r > 0.62f) {
                    objects.push_back({NpdObjType::PatrolDrone, x + beat_dx * 1.1f, 2.5f, 1.2f, 0.8f, 2.5f, kids_mode ? 0.75f : 1.0f, 2.6f, false, x + beat_dx * 1.1f, r * 6.28f});
                }
            } else {
                if (m.has_boss && boss_nodes_placed < boss_max_hp && x > act2_x + boss_nodes_placed * (course_len * 0.11f)) {
                    objects.push_back({NpdObjType::BossNode, x, 1.2f, 0.8f, 2.6f, 1.2f, 0.0f, 0.0f, false, x, 0.0f});
                    boss_nodes_placed++;
                } else if (m.has_barrier && r < 0.14f) {
                    objects.push_back({NpdObjType::Barrier, x, 0.0f, 0.6f, 2.8f, 0.0f, 0.0f, 0.0f, false, x, 0.0f});
                    add_crystal_arc(x + 1.5f, 1.5f, 3.1f, 4, 1.2f);
                } else if (r < 0.27f) {
                    objects.push_back({NpdObjType::Pendulum, x, 2.2f, 1.2f, 1.2f, 5.85f, 0.65f + m.stars * 0.03f, 2.3f + m.stars * 0.18f, false, x, r * 6.28f});
                    add_crystal_arc(x - 1.8f, 1.2f, 2.5f, 4, 1.2f);
                } else if (r < 0.39f) {
                    objects.push_back({NpdObjType::Crusher, x, 2.6f, 1.6f, 2.8f, 5.75f, 2.75f, m.bpm / 60.0f, false, x, (setpiece_idx & 1) ? 3.14159f : 0.0f});
                    add_crystal_arc(x - 1.8f, 1.1f, 2.2f, 4, 1.2f);
                } else if (r < 0.51f) {
                    objects.push_back({NpdObjType::HoverSpike, x, 0.0f, 1.0f, 1.35f, 0.0f, 1.75f, 2.0f + m.stars * 0.15f, false, x, r * 6.28f});
                    add_crystal_arc(x - 2.0f, 1.5f, 3.0f, 4, 1.35f);
                } else if (r < 0.63f) {
                    objects.push_back({NpdObjType::PatrolDrone, x, 2.60f, 1.2f, 0.8f, 2.60f, kids_mode ? 0.72f : 1.05f, 2.4f + m.stars * 0.14f, false, x, r * 6.28f});
                    if (m.has_orb) {
                        objects.push_back({NpdObjType::Orb, x + 0.5f, 3.65f, 1.4f, 1.4f, 3.65f, 0.0f, 0.0f, false, x + 0.5f, 0.0f});
                    }
                    add_crystal_arc(x - 1.5f, 1.0f, 1.4f, 3, 1.4f);
                } else if (r < 0.75f) {
                    objects.push_back({NpdObjType::MovingBlock, x, 1.70f, 4.8f, 0.58f, 1.70f, 0.75f, 2.0f + m.stars * 0.12f, false, x, r * 6.28f});
                    add_crystal_arc(x + 0.6f, 2.6f, 3.6f, 4, 1.15f);
                    x += 4.2f;
                } else if (r < 0.86f) {
                    NpdObjType ptype = (m.has_slam_pad && r > 0.80f) ? NpdObjType::SuperPad : NpdObjType::Pad;
                    objects.push_back({ptype, x, 0.0f, 1.5f, 0.35f, 0.0f, 0.0f, 0.0f, false, x, 0.0f});
                    objects.push_back({NpdObjType::Spike, x + 3.0f, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false, x + 3.0f, 0.0f});
                    objects.push_back({NpdObjType::Spike, x + 4.35f, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false, x + 4.35f, 0.0f});
                    add_crystal_arc(x + 1.4f, 2.4f, 3.9f, 5, 1.25f);
                    x += beat_dx * 1.4f;
                } else if (m.has_laser_gate && r > 0.93f) {
                    objects.push_back({NpdObjType::LaserGate, x, 0.0f, 0.6f, 2.8f, 0.0f, 0.0f, m.bpm / 60.0f, false, x, 0.0f});
                } else {
                    float h = (m.id == 1 && x < act2_x) ? 1.45f : 2.00f;
                    objects.push_back({NpdObjType::Block, x, 0.0f, 4.8f, h, 0.0f, 0.0f, 0.0f, false, x, 0.0f});
                    add_crystal_arc(x + 0.6f, h + 0.80f, h + 1.55f, 4, 1.1f);
                    x += 4.2f;
                }
            }
            x += beat_dx * spacing_beats;
        }
    }

    void trigger_dash(Physics3DWorld* phys, bool from_pad = false) {
        if (dead) return;
        if (!from_pad && (dash_cd > 0.0f || dash_timer > 0.0f)) return;
        bool on_beat = from_pad || is_on_beat();
        dash_max_dur = from_pad ? 0.74f : (on_beat ? 0.78f : 0.64f);
        dash_timer = dash_max_dur;
        dash_cd_max = kids_mode ? 0.72f : 0.95f;
        dash_cd = from_pad ? 0.0f : dash_cd_max;
        boost_flash = 0.16f;
        boost_ring_accum = 0.0f;
        hitstop_timer = 0.024f; // Crisp 1.5-frame ignition punch before launch
        shake = kids_mode ? 0.12f : 0.20f;
        kart_wheelie_spring.velocity += 5.4f;  // Natural Mario-Kart front-wheel lift!
        squash_spring.velocity -= 4.4f;        // Coiled rear-suspension squat -> rebound!
        driver_lean_spring.velocity -= 6.8f;   // Mochi-Bot jolted back into seat by G-force!
        pvy = std::max(pvy, 0.0f);
        slamming = false;
        air_jumps_left = 1;
        sfx_queue.push_back({"sfx_dash", 0.98f, from_pad ? 1.18f : (on_beat ? 1.14f : 1.04f)});

        // Single crisp aerodynamic Prandtl-Glauert Mach condensation ring expanding behind the nose!
        emit_shock_ring(px - 0.10f, py + 0.18f, 0.0f, 2.35f, 0.65f, 0.94f, 1.00f, 0.24f, true);

        if (from_pad) {
            combo = std::min(8, combo + 1);
            if (combo > max_combo) max_combo = combo;
            score += 180 * combo;
            beat_flash_timer = 0.34f;
            sfx_queue.push_back({"sfx_beat_perfect", 0.72f, 1.12f});
            banner = "🌈 踩中彩虹加速带！极速起飞啦！！";
            banner_timer = 1.25f;
        } else if (on_beat) {
            perfect_beats++;
            combo = std::min(8, combo + 1);
            if (combo > max_combo) max_combo = combo;
            score += 160 * combo;
            beat_flash_timer = 0.36f;
            sfx_queue.push_back({"sfx_beat_perfect", 0.72f, 1.06f});
            banner = "⚡ 完美节拍！超级彩虹冲刺！！";
            banner_timer = 1.2f;
        } else {
            banner = "🔥 超级氮气冲刺！冲呀！！";
            banner_timer = 1.05f;
        }

        // Focused directional rear-exhaust plasma & tire burnout spark jets (shoots strictly backward -X!)
        for (int i = 0; i < 26; ++i) {
            float side = (i & 1) ? 0.26f : -0.26f;
            float spd_b = 10.5f + rand01() * 14.0f;
            float vy_b = 0.8f + rand01() * 3.8f;
            float vz_b = side * (1.2f + rand01() * 3.2f) + (rand01() - 0.5f) * 1.4f;
            bool is_blue = (i % 3 == 0);
            emit_particle(px - 0.78f, py - 0.04f, side,
                          -spd_b, vy_b, vz_b,
                          is_blue ? 0.24f : 1.00f, is_blue ? 0.86f : 0.72f, is_blue ? 1.00f : 0.16f,
                          0.11f + rand01() * 0.07f, 0.26f + rand01() * 0.16f, -11.5f);
        }
        if (phys && jolt_piston_body != 0xFFFFFFFFu) {
            phys->impulse_body(jolt_piston_body, {0.0f, 340.0f, 0.0f});
        }
    }

    void trigger_slam() {
        if (dead || grounded || ship_mode || dash_timer > 0.0f) return;
        slamming = true;
        pvy = -26.0f * grav;
        jump_hold_timer = 0.0f;
        jump_holding_active = false;
        sfx_queue.push_back({"sfx_ground_slam", 0.78f, 1.15f});
    }

    void kill_player(Physics3DWorld* phys, NpdObject* hit_obj = nullptr) {
        if (dead || invuln_timer > 0.0f) return;
        // Emerald Candy Bubble Shield absorbs 1 crash cleanly!
        if (has_shield) {
            has_shield = false;
            invuln_timer = 1.45f;
            hitstop_timer = 0.03f;
            shake = kids_mode ? 0.08f : 0.28f;
            air_jumps_left = 1;
            sfx_queue.push_back({"sfx_shield_break", 0.90f, 1.05f});
            emit_shock_ring(px, py, 0.0f, 2.65f, 0.10f, 0.98f, 0.58f, 0.45f);
            emit_burst(px, py, 0.0f, 0.10f, 0.98f, 0.58f, 36, 9.0f, 0.15f, 0.50f, -8.0f);
            banner = "🛡️ 糖果护盾挡住啦！继续冲！";
            banner_timer = 1.4f;
            return;
        }
        // FEATURE 1: KIDS CANDY MODE — 3 Hearts + Playful Bounce + Rainbow Confetti + 2s Invulnerability!
        if (kids_mode) {
            if (hit_obj && (hit_obj->type == NpdObjType::Spike || hit_obj->type == NpdObjType::HoverSpike ||
                            hit_obj->type == NpdObjType::PatrolDrone || hit_obj->type == NpdObjType::Pendulum ||
                            hit_obj->type == NpdObjType::Crusher)) {
                hit_obj->flag = true; // Pop obstacle gently into rainbow candy stars!
            }
            if (hearts > 1) {
                hearts--;
                invuln_timer = 2.0f;
                shake = 0.07f;
                air_jumps_left = 1;
                if (!ship_mode && pvy * grav < 7.0f) pvy = 8.4f * grav;
                sfx_queue.push_back({"sfx_boing", 0.85f, 1.05f});
                emit_shock_ring(px, py, 0.0f, 2.2f, 1.0f, 0.48f, 0.72f, 0.40f);
                emit_burst(px, py, 0.0f, 1.0f, 0.52f, 0.76f, 24, 7.5f, 0.14f, 0.48f, -10.0f);
                emit_burst(px, py, 0.0f, 1.0f, 0.86f, 0.18f, 18, 6.8f, 0.13f, 0.45f, -9.0f);
                banner = "💗 没关系！还有 " + std::to_string(hearts) + " 颗爱心，加油！";
                banner_timer = 1.5f;
                return;
            }
            // Out of 3 hearts: soft zero-frustration rainbow flag respawn (NEVER shatters or restarts at 0!)
            hearts = max_hearts;
            attempt++;
            sfx_queue.push_back({"sfx_boing", 0.82f, 0.92f});
            emit_burst(px, py, 0.0f, 1.0f, 0.65f, 0.85f, 34, 8.2f, 0.15f, 0.50f, -10.0f);
            reset_to_checkpoint(!checkpoints.empty(), phys);
            invuln_timer = 1.8f;
            banner = checkpoints.empty() ? "🌈 满血重新出发！你一定可以的！" : "🌈 彩虹旗满血复活！冲呀小赛车手！";
            banner_timer = 1.8f;
            return;
        }
        dead = true;
        dead_timer = 0.35f;
        shake = 0.34f;
        iron_pulse_1cc = false;
        sfx_queue.push_back({"sfx_hurt", 0.92f, 0.85f});
        emit_burst(px, py, 0.0f, 0.0f, 0.95f, 1.0f, 64, 11.5f, 0.16f, 0.55f, -15.0f);
        if (phys) {
            phys->spawn_debris_burst(px, py, 0.0f, 14, 0.18f, 0.85f, 1.0f, 2.2f, 9.5f, 0.14f);
        }
    }

    void step_fixed(float dt, const NpdInput& in, Physics3DWorld* phys) {
        if (hitstop_timer > 0.0f) {
            hitstop_timer -= dt;
            dt *= 0.08f;
        }
        elapsed += dt;

        // Beat pulse & Practice auto-drone checkpoint every 8 beats
        float beat_f = elapsed * (bpm / 60.0f);
        int beat_i = static_cast<int>(std::floor(beat_f));
        if (beat_i != last_beat_idx) {
            last_beat_idx = beat_i;
            if (practice_mode && (beat_i % 8 == 0) && grounded && !dead && !cleared) {
                checkpoints.push_back({px, py, ship_mode, grav, false});
                if (checkpoints.size() > 8) checkpoints.erase(checkpoints.begin());
                emit_burst(px, py + 0.5f, 0.0f, 0.1f, 0.96f, 0.6f, 18, 5.5f, 0.13f, 0.45f, -2.0f);
            }
        }

        if (shake > 0.0f) shake = std::max(0.0f, shake - dt * 1.6f);
        if (boost_flash > 0.0f) boost_flash = std::max(0.0f, boost_flash - dt);
        if (jump_buffer > 0.0f) jump_buffer = std::max(0.0f, jump_buffer - dt);
        if (dash_cd > 0.0f && dash_timer <= 0.0f) dash_cd = std::max(0.0f, dash_cd - dt);
        if (banner_timer > 0.0f) banner_timer = std::max(0.0f, banner_timer - dt);
        if (djump_spin_timer > 0.0f) djump_spin_timer = std::max(0.0f, djump_spin_timer - dt);
        if (invuln_timer > 0.0f) invuln_timer = std::max(0.0f, invuln_timer - dt);
        if (magnet_timer > 0.0f) magnet_timer = std::max(0.0f, magnet_timer - dt);
        if (beat_flash_timer > 0.0f) beat_flash_timer = std::max(0.0f, beat_flash_timer - dt);
        if (crystal_streak_timer > 0.0f) {
            crystal_streak_timer = std::max(0.0f, crystal_streak_timer - dt);
            if (crystal_streak_timer <= 0.0f) crystal_streak = 0;
        }

        // Animate ALL dynamic moving 3D obstacles + Hyper-Magnet crystal attraction!
        const float bp = current_beat_phase();
        for (auto& o : objects) {
            if (o.x < px - 18.0f || o.x > px + 62.0f) continue;
            if (o.type == NpdObjType::Saw && o.amp > 0.01f) {
                o.y = o.base_y + std::sin(elapsed * o.freq + o.phase) * o.amp;
            } else if (o.type == NpdObjType::HoverSpike && !o.flag) {
                o.x = o.base_x + std::sin(elapsed * o.freq + o.phase) * o.amp;
            } else if (o.type == NpdObjType::PatrolDrone && !o.flag) {
                o.y = o.base_y + std::sin(elapsed * o.freq + o.phase) * o.amp;
                o.x = o.base_x + std::cos(elapsed * o.freq * 0.7f + o.phase) * 0.75f;
            } else if (o.type == NpdObjType::MovingBlock) {
                o.y = o.base_y + std::sin(elapsed * o.freq + o.phase) * o.amp;
            } else if (o.type == NpdObjType::Crusher && !o.flag) {
                float cyc = std::sin(elapsed * o.freq * 3.14159f + o.phase);
                float slam_u = std::clamp((cyc + 0.15f) * 1.45f, 0.0f, 1.0f);
                o.y = o.base_y - slam_u * o.amp;
            } else if (o.type == NpdObjType::Pendulum && !o.flag) {
                float th = std::sin(elapsed * o.freq + o.phase) * o.amp;
                const float L = 3.65f;
                o.x = o.base_x + std::sin(th) * L;
                o.y = o.base_y - std::cos(th) * L;
            } else if (o.type == NpdObjType::Crystal && !o.flag && (magnet_timer > 0.0f || kids_mode || dash_timer > 0.0f)) {
                float dx = px - o.x;
                float dy = py - o.y;
                float dist = std::hypot(dx, dy);
                float pull_r = (magnet_timer > 0.0f) ? 8.2f : (dash_timer > 0.0f ? 4.8f : 2.35f);
                if (dist < pull_r && dist > 0.05f) {
                    float pull = ((magnet_timer > 0.0f || dash_timer > 0.0f) ? 32.0f : 11.5f) * dt;
                    o.x += (dx / dist) * pull;
                    o.y += (dy / dist) * pull;
                }
            }
        }
        (void)bp;

        // Update expanding 3D shockwave torus rings
        for (size_t i = 0; i < shock_rings.size(); ) {
            auto& sr = shock_rings[i];
            sr.life -= dt;
            if (sr.life <= 0.0f) {
                shock_rings.erase(shock_rings.begin() + static_cast<ptrdiff_t>(i));
                continue;
            }
            float u = 1.0f - (sr.life / std::max(sr.max_life, 0.01f));
            sr.r = 0.25f + (sr.max_r - 0.25f) * (1.0f - (1.0f - u) * (1.0f - u));
            ++i;
        }

        // Update 3D particles with bouncy candy floor
        for (size_t i = 0; i < particles.size(); ) {
            auto& pt = particles[i];
            pt.life -= dt;
            if (pt.life <= 0.0f) {
                particles.erase(particles.begin() + static_cast<ptrdiff_t>(i));
                continue;
            }
            pt.vy += pt.grav * dt;
            pt.x += pt.vx * dt; pt.y += pt.vy * dt; pt.z += pt.vz * dt;
            if (pt.y < 0.05f && pt.vy < 0.0f) {
                pt.y = 0.05f;
                pt.vy = -pt.vy * 0.45f;
                pt.vx *= 0.85f;
            }
            ++i;
        }

        if (dead) {
            dead_timer -= dt;
            if (dead_timer <= 0.0f) {
                attempt++;
                reset_to_checkpoint(!checkpoints.empty(), phys);
            }
            return;
        }
        if (cleared) return;

        bool prev_grounded = grounded;
        float b_norm = (dash_timer > 0.0f) ? std::clamp(dash_timer / std::max(dash_max_dur, 0.01f), 0.0f, 1.0f) : 0.0f;
        // Explosive rocket surge curve: hits 2.48x on ignition, tapers smoothly through 1.45x tail!
        float spd_mult = (dash_timer > 0.0f) ? (1.38f + 1.10f * b_norm * b_norm) : 1.0f;
        float cur_spd = speed * spd_mult;
        px += cur_spd * dt;
        wheel_spin_rad += cur_spd * dt * (dash_timer > 0.0f ? 6.8f : 4.0f);
        if (dash_timer > 0.0f) {
            dash_timer = std::max(0.0f, dash_timer - dt);
            boost_ring_accum += dt;
            // Restrained delicate Fresnel Mach condensation ring pulse every 0.22s (pure pearl-sky mist!)
            if (boost_ring_accum >= 0.22f && b_norm > 0.25f) {
                boost_ring_accum = 0.0f;
                emit_shock_ring(px - 0.15f, py + 0.16f, 0.0f, 2.05f + b_norm * 0.55f,
                                0.82f, 0.95f, 1.00f, 0.22f, true);
            }
        }

        // Critically damped mechanical spring bounce + FOV Warp + Wheelie + Squash + Driver G-Force Lean!
        float tgt_flare = (dash_timer > 0.0f) ? (2.2f + b_norm * 0.6f) :
                          (djump_spin_timer > 0.0f ? 1.65f :
                          (grounded ? 0.0f : (is_high_jumping ? 1.35f : 0.45f)));
        wing_flare_spring.update(tgt_flare, dt, 8.2f, 0.68f);
        boost_fov_spring.update(boost_intensity(), dt, (dash_timer > 0.0f) ? 14.0f : 5.2f, 0.76f);
        float tgt_wheelie = (dash_timer > 0.0f && grounded) ? (0.22f * b_norm) : 0.0f;
        kart_wheelie_spring.update(tgt_wheelie, dt, 10.5f, 0.58f);
        float tgt_squash = (dash_timer > 0.0f) ? (1.0f - 0.10f * b_norm) : (grounded ? 1.0f : 1.06f);
        squash_spring.update(tgt_squash, dt, 13.0f, 0.52f);
        float tgt_lean = (dash_timer > 0.0f) ? (-0.32f * b_norm + 0.14f * (1.0f - b_norm)) : 0.04f;
        driver_lean_spring.update(tgt_lean, dt, 11.0f, 0.58f);

        // Subtle Mario-Kart exhaust sparkles when cruising; radiant sakura-gold star sparks when boosting!
        if (dash_timer > 0.0f) {
            // Crisp rear-exhaust candy-starlight embers streaming straight back (-X)
            for (float ez : {-0.26f, 0.26f}) {
                bool is_pink = (rand01() < 0.48f);
                emit_particle(px - 0.92f, py - 0.02f + (rand01() - 0.5f) * 0.10f, ez + (rand01() - 0.5f) * 0.12f,
                              -cur_spd * (0.55f + rand01() * 0.35f), (rand01() - 0.35f) * 2.2f, ez * (0.8f + rand01() * 1.4f),
                              1.00f, is_pink ? 0.52f : 0.90f, is_pink ? 0.80f : 0.36f,
                              0.09f + b_norm * 0.05f, 0.22f, -3.5f);
            }
            // Rear-tire sunny golden glitter sparks that physically bounce off the road!
            if (grounded && rand01() < 0.72f) {
                float tz = (rand01() > 0.5f ? 0.50f : -0.50f);
                emit_particle(px - 0.48f, 0.09f, tz,
                              -cur_spd * (0.58f + rand01() * 0.32f), 2.4f + rand01() * 3.0f, tz * (1.5f + rand01() * 2.0f),
                              1.00f, 0.88f, 0.34f, 0.085f, 0.24f, -15.0f);
            }
            // Sparse whisper-thin translucent pearl-white 3D air-stream wisps gliding smoothly past!
            if (rand01() < 0.42f) {
                float wz = (rand01() > 0.5f ? 1.0f : -1.0f) * (1.45f + rand01() * 2.6f);
                float wy = 0.55f + rand01() * 3.8f;
                emit_particle(px + 12.0f + rand01() * 5.0f, wy, wz,
                              -cur_spd * 1.45f, 0.0f, 0.0f,
                              0.96f, 0.98f, 1.00f, 0.055f, 0.24f, 0.0f);
            }
        } else if (rand01() < 0.55f) {
            static constexpr float kRainR[5] = {1.0f, 1.0f, 0.22f, 0.22f, 0.86f};
            static constexpr float kRainG[5] = {0.42f, 0.84f, 0.94f, 0.82f, 0.45f};
            static constexpr float kRainB[5] = {0.68f, 0.20f, 0.72f, 1.0f, 1.0f};
            int rci = (static_cast<int>(elapsed * 14.0f) + skin_id) % 5;
            float pr = double_jumped ? kRainR[rci] : (is_high_jumping ? 1.0f : kRainR[skin_id % 5]);
            float pg = double_jumped ? kRainG[rci] : (is_high_jumping ? 0.85f : kRainG[skin_id % 5]);
            float pb = double_jumped ? kRainB[rci] : (is_high_jumping ? 0.22f : kRainB[skin_id % 5]);
            emit_particle(px - 0.68f, py - 0.06f, (rand01() - 0.5f) * 0.36f,
                          -cur_spd * 0.26f, 0.4f + (rand01() - 0.5f) * 1.1f, (rand01() - 0.5f) * 0.9f,
                          pr, pg, pb, (is_high_jumping || double_jumped) ? 0.10f : 0.075f, 0.22f, -3.5f);
        }

        // Brief zero-gravity air-dash lock only during peak 0.13s ignition if airborne; otherwise full jump control!
        bool air_dash_hover = (dash_timer > dash_max_dur - 0.13f && !grounded && !ship_mode);
        if (!air_dash_hover) {
            if (!ship_mode) {
                if (grounded) coyote_timer = kids_mode ? 0.135f : 0.085f;
                else if (coyote_timer > 0.0f) coyote_timer = std::max(0.0f, coyote_timer - dt);

                // Strictly edge-triggered takeoff via jump_buffer (holding [A] after landing NEVER auto-hops!)
                if (jump_buffer > 0.0f && (grounded || coyote_timer > 0.0f)) {
                    bool on_beat = is_on_beat();
                    pvy = (on_beat ? 11.8f : 11.4f) * grav;
                    grounded = false;
                    coyote_timer = 0.0f;
                    jump_hold_timer = 0.20f;
                    jump_holding_active = in.jump_down;
                    is_high_jumping = false;
                    double_jumped = false;
                    slamming = false;
                    jump_buffer = 0.0f;
                    squash_spring.velocity += 4.5f;
                    sfx_queue.push_back({"sfx_slash", 0.55f, on_beat ? 1.48f : 1.35f});
                    if (on_beat) {
                        perfect_beats++;
                        score += 80 * combo;
                        beat_flash_timer = 0.24f;
                        sfx_queue.push_back({"sfx_beat_perfect", 0.52f, 1.0f});
                        emit_shock_ring(px, py - 0.32f * grav, 0.0f, 1.35f, 1.0f, 0.84f, 0.10f, 0.30f);
                    }
                    emit_burst(px, py - 0.35f * grav, 0.0f, 1.0f, 0.88f, 0.45f, 12, 5.2f, 0.10f, 0.28f, -14.0f);
                } else if (jump_buffer > 0.0f && !grounded && coyote_timer <= 0.0f && air_jumps_left > 0) {
                    // SCHEME A: MARIO-KART AERIAL TRICK DOUBLE JUMP (Velocity Reset + 360 Flip + Rainbow Ring!)
                    bool on_beat = is_on_beat();
                    air_jumps_left--;
                    pvy = (on_beat ? 15.2f : 13.8f) * grav;
                    jump_hold_timer = 0.09f;
                    jump_holding_active = in.jump_down;
                    is_high_jumping = on_beat;
                    double_jumped = true;
                    djump_spin_timer = 0.32f;
                    slamming = false;
                    jump_buffer = 0.0f;
                    sfx_queue.push_back({"sfx_double_jump", 0.88f, on_beat ? 1.18f : 1.0f});
                    if (on_beat) {
                        perfect_beats++;
                        combo = std::min(8, combo + 1);
                        score += 150 * combo;
                        beat_flash_timer = 0.34f;
                        sfx_queue.push_back({"sfx_beat_perfect", 0.72f, 1.15f});
                        emit_shock_ring(px, py - 0.25f * grav, 0.0f, 2.25f, 1.0f, 0.84f, 0.08f, 0.38f);
                        emit_burst(px, py - 0.25f * grav, 0.0f, 1.0f, 0.84f, 0.08f, 28, 7.8f, 0.14f, 0.42f, -8.0f);
                        banner = "🌈 完美空中特技！跳得真棒！";
                        banner_timer = 1.1f;
                    } else {
                        emit_shock_ring(px, py - 0.25f * grav, 0.0f, 1.75f, 1.0f, 0.52f, 0.76f, 0.34f);
                        emit_burst(px, py - 0.25f * grav, 0.0f, 0.25f, 0.90f, 1.0f, 20, 6.4f, 0.13f, 0.38f, -10.0f);
                    }
                }

                // Long-Hold Ion Boosted High Jump (active ONLY for the current jump, cleared on release or landing!)
                if (jump_holding_active && in.jump_down && jump_hold_timer > 0.0f && !grounded && !slamming) {
                    jump_hold_timer -= dt;
                    pvy += (double_jumped ? 14.0f : 32.0f) * grav * dt;
                    if (!double_jumped && jump_hold_timer < 0.13f && !is_high_jumping) {
                        is_high_jumping = true;
                        sfx_queue.push_back({"sfx_pickup", 0.65f, 1.3f});
                        emit_burst(px, py - 0.3f * grav, 0.0f, 1.0f, 0.82f, 0.12f, 16, 5.8f, 0.13f, 0.36f, -8.0f);
                    }
                } else if (!in.jump_down) {
                    jump_hold_timer = 0.0f;
                    jump_holding_active = false;
                }
                pvy -= 48.0f * grav * dt;
                py += pvy * dt;
                if (!grounded) {
                    float spin_v = (djump_spin_timer > 0.0f) ? 20.5f : (is_high_jumping ? 3.2f : 2.2f);
                    prot += spin_v * grav * dt;
                } else {
                    // Gently level the Mario-Kart back onto its 4 wheels when landing!
                    float snap = std::round(prot / 6.283185f) * 6.283185f;
                    prot += (snap - prot) * std::min(1.0f, dt * 24.0f);
                }
            } else {
                float acc = in.jump_down ? 30.0f : -26.0f;
                pvy = std::clamp(pvy + acc * grav * dt, -9.2f, 9.2f);
                py += pvy * dt;
                prot = std::atan2(pvy, speed) * 0.65f;
                grounded = false;
                jump_holding_active = false;
            }
        }

        // Floor & Ceiling bounds
        if (py <= 0.55f) {
            py = 0.55f;
            if (grav > 0.0f) {
                if (!prev_grounded && slamming) {
                    shake = kids_mode ? 0.08f : 0.22f;
                    emit_shock_ring(px, 0.14f, 0.0f, 2.2f, 0.0f, 0.96f, 1.0f, 0.36f);
                    emit_burst(px, 0.12f, 0.0f, 0.0f, 0.96f, 1.0f, 24, 8.0f, 0.13f, 0.38f, -8.0f);
                }
                pvy = 0.0f; grounded = true; slamming = false; is_high_jumping = false;
                double_jumped = false; air_jumps_left = 1;
                jump_hold_timer = 0.0f; jump_holding_active = false;
            } else if (ship_mode) {
                pvy = std::max(0.0f, pvy);
            }
        }
        if (py >= kTrackH) {
            py = kTrackH;
            if (grav < 0.0f) {
                pvy = 0.0f; grounded = true; slamming = false; is_high_jumping = false;
                double_jumped = false; air_jumps_left = 1;
                jump_hold_timer = 0.0f; jump_holding_active = false;
            } else if (ship_mode) {
                pvy = std::min(0.0f, pvy);
            }
        }

        // Forgiving hitbox multiplier in Kids Mode (26% smaller hazard hitboxes!)
        const float hb = kids_mode ? 0.74f : 1.0f;

        // C-Major Music-Box Scale (Do-Re-Mi-Fa-So-La-Ti-Do!)
        static constexpr float kCMajorScale[8] = {
            1.0000f, 1.1225f, 1.2599f, 1.3348f, 1.4983f, 1.6818f, 1.8877f, 2.0000f
        };
        static constexpr const char* kPraiseBanners[4] = {
            "✨ 连吃糖果水晶！太棒啦！",
            "⭐ 小小音乐家！叮咚响！",
            "🌈 冲刺真厉害！继续加油！",
            "🎀 超级糖果赛车手！好棒！"
        };

        // Collisions against active window of objects, moving hazards & 4 collectible rewards!
        for (auto& o : objects) {
            if (o.x < px - 7.0f || o.x > px + 9.0f) continue;

            if (o.type == NpdObjType::RelayGate && !o.flag && px >= o.x) {
                o.flag = true;
                checkpoints.push_back({o.x, 0.55f, ship_mode, grav, true});
                if (kids_mode && hearts < max_hearts) hearts++;
                sfx_queue.push_back({"sfx_beat_perfect", 0.85f, 1.18f});
                emit_burst(o.x, py, 0.0f, 0.1f, 0.96f, 0.6f, 32, 7.6f, 0.14f, 0.5f, -4.0f);
                banner = kids_mode ? "💖 彩虹旗存盘成功！你真棒！" : "🏁 存盘点已点亮！继续冲！";
                banner_timer = 1.6f;
            } else if (o.type == NpdObjType::Crystal && !o.flag && std::hypot(px - o.x, py - o.y) < (kids_mode ? 1.35f : 1.15f)) {
                // Reward 1: Pulse Crystal — Ascending Do-Re-Mi-Fa-So-La-Ti-Do Music-Box Melody!
                o.flag = true;
                crystals_collected++;
                float scale_pitch = kCMajorScale[crystal_streak % 8];
                crystal_streak++;
                crystal_streak_timer = 2.0f;
                score += 60 * combo;
                if ((crystals_collected % 6) == 0) combo = std::min(8, combo + 1);
                if (crystal_streak > 0 && (crystal_streak % 8) == 0) {
                    banner = kPraiseBanners[(crystals_collected / 8) % 4];
                    banner_timer = 1.25f;
                }
                sfx_queue.push_back({"sfx_crystal", 0.66f, scale_pitch});
                emit_burst(o.x, o.y, 0.0f, 0.18f, 0.96f, 1.0f, 12, 5.2f, 0.11f, 0.32f, -4.0f);
            } else if (o.type == NpdObjType::Shard && !o.flag && std::hypot(px - o.x, py - o.y) < (kids_mode ? 2.05f : 1.25f)) {
                // Reward 2: Gold Star Shard!
                o.flag = true;
                shards_collected++;
                combo = std::min(8, combo + 1);
                score += 250 * combo;
                sfx_queue.push_back({"sfx_beat_perfect", 0.90f, 1.25f});
                emit_shock_ring(o.x, o.y, 0.0f, 2.0f, 1.0f, 0.84f, 0.10f, 0.38f);
                emit_burst(o.x, o.y, 0.0f, 1.0f, 0.82f, 0.08f, 26, 7.0f, 0.14f, 0.45f, -4.0f);
                banner = "⭐ 收集到金星碎片 " + std::to_string(shards_collected) + " / 3！真棒！";
                banner_timer = 1.5f;
            } else if (o.type == NpdObjType::ShieldPickup && !o.flag && std::hypot(px - o.x, py - o.y) < 1.40f) {
                // Reward 3: Mint Candy Bubble Shield (+1 Heart in Kids Mode!)
                o.flag = true;
                has_shield = true;
                if (kids_mode && hearts < max_hearts) hearts++;
                score += 200 * combo;
                sfx_queue.push_back({"sfx_overdrive", 0.78f, 1.35f});
                emit_shock_ring(o.x, o.y, 0.0f, 2.1f, 0.10f, 0.98f, 0.58f, 0.42f);
                emit_burst(o.x, o.y, 0.0f, 0.10f, 0.98f, 0.58f, 26, 7.2f, 0.14f, 0.45f, -3.0f);
                banner = kids_mode ? "🛡️ 获得糖果泡泡护盾 + 爱心满满！" : "🛡️ 糖果泡泡护盾启动！";
                banner_timer = 1.5f;
            } else if (o.type == NpdObjType::MagnetPickup && !o.flag && std::hypot(px - o.x, py - o.y) < 1.40f) {
                // Reward 4: Berry-Gold Star Magnet (+1 Heart in Kids Mode!)
                o.flag = true;
                magnet_timer = 6.5f;
                dash_cd = 0.0f;
                air_jumps_left = 1;
                if (kids_mode && hearts < max_hearts) hearts++;
                combo = std::min(8, combo + 2);
                score += 300 * combo;
                sfx_queue.push_back({"sfx_beat_perfect", 0.88f, 1.05f});
                emit_shock_ring(o.x, o.y, 0.0f, 2.3f, 0.92f, 0.25f, 1.0f, 0.42f);
                emit_burst(o.x, o.y, 0.0f, 0.92f, 0.25f, 1.0f, 30, 7.8f, 0.14f, 0.48f, -3.0f);
                banner = "🧲 超级吸星磁铁启动！水晶都飞过来啦！";
                banner_timer = 1.5f;
            } else if ((o.type == NpdObjType::Barrier || o.type == NpdObjType::BossNode) && !o.flag &&
                       std::fabs(px - o.x) < 0.78f && py > o.y && py < o.y + o.h) {
                // In Kids Mode, Mochi-Kart automatically triggers Mario-Kart Star-Boost right through barriers!
                if (dash_timer > 0.0f || kids_mode) {
                    if (kids_mode && dash_timer < 0.35f) trigger_dash(phys, true);
                    o.flag = true;
                    dash_cd = 0.0f;
                    air_jumps_left = 1;
                    hitstop_timer = kids_mode ? 0.024f : 0.040f;
                    shake = kids_mode ? 0.14f : 0.28f;
                    combo = std::min(8, combo + 1);
                    if (combo > max_combo) max_combo = combo;
                    score += 500 * combo;
                    if (o.type == NpdObjType::BossNode && boss_hp > 0) boss_hp--;
                    sfx_queue.push_back({"sfx_hit_heavy", 0.90f, 1.18f});
                    emit_shock_ring(o.x, py, 0.0f, 2.85f, 1.0f, 0.52f, 0.05f, 0.40f, true);
                    emit_burst(o.x, py, 0.0f, 1.0f, 0.45f, 0.04f, 44, 10.5f, 0.15f, 0.55f, -14.0f);
                    if (phys) phys->spawn_debris_burst(o.x, py, 0.0f, 10, 1.0f, 0.48f, 0.06f, 2.6f, 10.5f, 0.14f);
                    banner = (o.type == NpdObjType::BossNode) ? "👑 击中糖果大王啦！太厉害了！" : "⭐ 彩虹星冲破饼干墙！好棒！";
                    banner_timer = 1.4f;
                } else {
                    kill_player(phys, &o);
                }
            } else if (o.type == NpdObjType::BoostPad && !o.flag &&
                       std::fabs(px - o.x) < 1.85f && py < 1.25f) {
                o.flag = true;
                trigger_dash(phys, true);
            } else if (o.type == NpdObjType::Block || o.type == NpdObjType::MovingBlock) {
                if (px + 0.42f > o.x && px - 0.42f < o.x + o.w) {
                    float top = o.y + o.h + 0.52f;
                    if (pvy <= 0.0f && py >= top - (kids_mode ? 0.95f : 0.72f) && py <= top + 0.45f) {
                        py = top; pvy = 0.0f; grounded = true; is_high_jumping = false; slamming = false;
                        double_jumped = false; air_jumps_left = 1;
                        jump_hold_timer = 0.0f; jump_holding_active = false;
                    } else if (o.type == NpdObjType::Block && py < top - (kids_mode ? 0.95f : 0.72f) && py + 0.4f > o.y && dash_timer <= 0.0f) {
                        if (kids_mode) {
                            // Gently hop Mochi-Kart onto the block in Kids Mode instead of crashing into its side!
                            py = top; pvy = 5.5f; grounded = false; air_jumps_left = 1;
                            sfx_queue.push_back({"sfx_boing", 0.65f, 1.25f});
                        } else {
                            kill_player(phys, &o);
                        }
                    }
                }
            } else if ((o.type == NpdObjType::Pad || o.type == NpdObjType::SuperPad) &&
                       std::fabs(px - o.x) < 0.98f && py < 1.05f) {
                float boost = (o.type == NpdObjType::SuperPad && slamming) ? 24.5f : 19.5f;
                pvy = boost * grav;
                grounded = false;
                is_high_jumping = true;
                double_jumped = false;
                air_jumps_left = 1;
                slamming = false;
                sfx_queue.push_back({"sfx_overdrive", 0.72f, 1.35f});
                emit_shock_ring(o.x, 0.35f, 0.0f, 1.85f, 1.0f, 0.82f, 0.08f, 0.35f);
                emit_burst(o.x, 0.35f, 0.0f, 1.0f, 0.80f, 0.05f, 28, 8.2f, 0.14f, 0.48f, -12.0f);
                if (phys && jolt_piston_body != 0xFFFFFFFFu) {
                    phys->impulse_body(jolt_piston_body, {0.0f, 360.0f, 0.0f});
                }
            } else if (o.type == NpdObjType::Orb && !o.flag &&
                       std::hypot(px - o.x, py - o.y) < (kids_mode ? 1.72f : 1.48f) && jump_buffer > 0.0f) {
                o.flag = true;
                pvy = 15.8f * grav;
                grounded = false;
                is_high_jumping = true;
                double_jumped = false;
                air_jumps_left = 1;
                jump_buffer = 0.0f;
                jump_hold_timer = 0.10f;
                jump_holding_active = in.jump_down;
                sfx_queue.push_back({"sfx_pickup", 0.8f, 1.5f});
                emit_shock_ring(o.x, o.y, 0.0f, 1.9f, 1.0f, 0.84f, 0.08f, 0.34f);
                emit_burst(o.x, o.y, 0.0f, 1.0f, 0.82f, 0.05f, 32, 8.2f, 0.14f, 0.46f, -6.0f);
            } else if ((o.type == NpdObjType::Spike || o.type == NpdObjType::HoverSpike) && !o.flag && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < 0.50f * hb && py < 1.30f * hb) {
                kill_player(phys, &o);
            } else if (o.type == NpdObjType::SpikeTop && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < 0.50f * hb && py > kTrackH - 0.85f * hb) {
                kill_player(phys, &o);
            } else if (o.type == NpdObjType::Saw && dash_timer <= 0.0f &&
                       std::hypot(px - o.x, py - o.y) < 1.22f * hb) {
                kill_player(phys, &o);
            } else if (o.type == NpdObjType::Pendulum && !o.flag && dash_timer <= 0.0f &&
                       std::hypot(px - o.x, py - o.y) < 0.92f * hb) {
                kill_player(phys, &o);
            } else if (o.type == NpdObjType::PatrolDrone && !o.flag && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < 0.82f * hb && std::fabs(py - o.y) < 0.62f * hb) {
                kill_player(phys, &o);
            } else if (o.type == NpdObjType::Crusher && !o.flag && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < (o.w * 0.46f + 0.35f) * hb && py > (o.y - 0.32f * hb)) {
                kill_player(phys, &o);
            } else if (o.type == NpdObjType::LaserGate && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < 0.45f * hb) {
                bool laser_on = (std::sin(elapsed * o.freq * 3.14159f) > 0.15f);
                if (laser_on && py < 2.8f * hb) kill_player(phys, &o);
            } else if (o.type == NpdObjType::PortalShip && std::fabs(px - o.x) < 0.9f && !ship_mode) {
                ship_mode = true; grav = 1.0f; pvy = 2.0f;
                sfx_queue.push_back({"sfx_overdrive", 0.85f, 1.15f});
                emit_burst(o.x, py, 0.0f, 0.0f, 0.96f, 1.0f, 40, 9.0f, 0.15f, 0.52f, -2.0f);
                banner = "✈️ 展开彩虹滑翔翼！飞上蓝天啦！";
                banner_timer = 1.8f;
            } else if (o.type == NpdObjType::PortalCube && std::fabs(px - o.x) < 0.9f && ship_mode) {
                ship_mode = false; grav = 1.0f; air_jumps_left = 1;
                sfx_queue.push_back({"sfx_pickup", 0.78f, 1.0f});
                emit_burst(o.x, py, 0.0f, 0.0f, 0.96f, 1.0f, 28, 7.6f, 0.14f, 0.46f, -2.0f);
                banner = "🏎️ 收起滑翔翼！卡丁车着陆啦！";
                banner_timer = 1.4f;
            } else if (o.type == NpdObjType::PortalGrav && std::fabs(px - o.x) < 0.9f && grav > 0.0f) {
                grav = -1.0f; pvy = 5.0f; grounded = false; air_jumps_left = 1;
                sfx_queue.push_back({"sfx_overdrive", 0.85f, 1.3f});
                emit_burst(o.x, py, 0.0f, 1.0f, 0.14f, 0.56f, 40, 9.0f, 0.15f, 0.52f, 0.0f);
                banner = "🌀 奇幻反重力赛道！倒立赛车啦！";
                banner_timer = 1.8f;
            } else if (o.type == NpdObjType::PortalGravNorm && std::fabs(px - o.x) < 0.9f && grav < 0.0f) {
                grav = 1.0f; pvy = -5.0f; grounded = false; air_jumps_left = 1;
                sfx_queue.push_back({"sfx_pickup", 0.8f, 1.1f});
                emit_burst(o.x, py, 0.0f, 1.0f, 0.80f, 0.06f, 32, 8.2f, 0.14f, 0.46f, 0.0f);
            }
        }

        if (combo > max_combo) max_combo = combo;

        trail.push_back({px, py, 0.0f});
        if (trail.size() > 28) trail.erase(trail.begin());

        if (px >= course_len) {
            cleared = true;
            sfx_queue.push_back({"sfx_victory", 0.95f, 1.0f});
            banner = "🏆 恭喜通关！你是最棒的小冠军！";
            banner_timer = 4.0f;
        }
    }

    void update(float dt, const NpdInput& in, Physics3DWorld* phys = nullptr) {
        if (in.prev_level_pressed) { load_level(level_index - 1, phys); return; }
        if (in.next_level_pressed) { load_level(level_index + 1, phys); return; }
        if (in.cam_toggle_pressed) {
            chase_camera = !chase_camera;
            banner = chase_camera ? "🏎️ 切换：马里奥赛车 3D 追尾视角！" : "🎬 切换：3D 糖果横版视角！";
            banner_timer = 1.4f;
        }
        if (in.practice_pressed) {
            practice_mode = !practice_mode;
            banner = practice_mode ? "🚩 自动存盘旗：已开启！" : "🚩 自动存盘旗：已关闭";
            banner_timer = 1.6f;
        }
        if (in.jump_pressed) jump_buffer = kids_mode ? 0.18f : 0.14f;
        if (in.jump_released && !ship_mode && !grounded && pvy * grav > 3.2f && dash_timer <= 0.0f && !double_jumped) {
            pvy *= 0.48f; // Crisp Variable Short-Hop cutoff on 1st jump!
            jump_hold_timer = 0.0f;
        }
        if (in.dash_pressed) trigger_dash(phys);
        if (in.slam_pressed) trigger_slam();

        // 120Hz Fixed-Timestep Accumulator
        fixed_accum += std::min(dt, 1.0f / 20.0f);
        int sub = 0;
        while (fixed_accum >= kFixedDt && sub < 4) {
            step_fixed(kFixedDt, in, phys);
            fixed_accum -= kFixedDt;
            sub++;
        }
        cam_y_spring.update(py, std::min(dt, 0.05f), 4.8f, 0.92f);
        cam_chase_blend.update(chase_camera ? 1.0f : 0.0f, std::min(dt, 0.05f), 3.6f, 0.95f);
    }

    // Build Bright Nintendo Candy-Toon 3D World (Super Mario Wonder / Fall Guys / Kirby Style!)
    void build_3d_scene(std::vector<Vertex3D>& op_v, std::vector<uint32_t>& op_i,
                        std::vector<Vertex3D>& fx_v, std::vector<uint32_t>& fx_i,
                        const Physics3DWorld& phys, Vec3f& out_eye, Vec3f& out_tgt) const {
        op_v.clear(); op_i.clear();
        fx_v.clear(); fx_i.clear();

        const auto& m = current_meta();
        const float bp = current_beat_phase();
        const float beat_pulse = std::exp(-bp * 5.8f); // Sample-accurate musical kick bounce!
        const float bp_glow = 0.70f + beat_pulse * 0.55f;

        // === CURATED NINTENDO CANDY-WONDERLAND PALETTE (Glossy Macaron Toy-Plastic & Satin Vinyl!) ===
        const Vec4f cream_col   = {1.00f, 0.98f, 0.95f, 0.20f};
        const Vec4f snow_col    = {1.00f, 1.00f, 1.00f, 0.28f};
        const Vec4f sky_col     = {0.36f, 0.80f, 1.00f, 0.16f};
        const Vec4f mint_col    = {0.32f, 0.92f, 0.78f, 0.16f};
        const Vec4f mango_col   = {1.00f, 0.86f, 0.28f, 0.14f};
        const Vec4f coral_col   = {1.00f, 0.40f, 0.58f, 0.16f};
        const Vec4f peach_col   = {1.00f, 0.74f, 0.56f, 0.18f};
        const Vec4f berry_col   = {0.72f, 0.48f, 1.00f, 0.16f};
        const Vec4f sakura_town = {1.00f, 0.70f, 0.84f, 0.18f};
        const Vec4f indigo_col  = {0.48f, 0.36f, 0.82f, 0.18f}; // Cheerful royal-plum (never gloomy black!)
        const Vec4f tire_col    = {0.30f, 0.28f, 0.46f, 0.16f}; // Velvety blueberry-slate toy rubber
        const Vec4f ink_col     = {0.14f, 0.12f, 0.28f, 0.14f}; // Used strictly for glossy cartoon eyes & finish checks

        // matType: 0=checkerboard skyway road, 2=candy toy with soft cartoon rim, 4=pastel background toy-town
        const Vec4f toon_mat   = {0.0f, 0.0f, 0.0f, 2.0f};
        const Vec4f town_mat   = {0.0f, 0.0f, 0.0f, 4.0f};
        const Vec4f sky_em     = {0.22f * bp_glow, 0.88f * bp_glow, 1.20f * bp_glow, 2.0f};
        const Vec4f gold_em    = {1.25f * bp_glow, 0.98f * bp_glow, 0.24f, 2.0f};
        const Vec4f coral_em   = {1.30f * bp_glow, 0.32f, 0.56f, 2.0f};
        const Vec4f mint_em    = {0.22f, 1.25f * bp_glow, 0.82f * bp_glow, 2.0f};
        const Vec4f berry_em   = {0.96f * bp_glow, 0.44f, 1.35f * bp_glow, 2.0f};
        const Vec4f orange_em  = {1.30f, 0.66f, 0.24f, 2.0f};

        // Biome accent bumper color (varies cheerfully across the 6 chapters!)
        Vec4f rail_col = coral_col;
        Vec4f arch_col = sky_col;
        if (m.biome == 1)      { rail_col = mango_col; arch_col = peach_col; }
        else if (m.biome == 2) { rail_col = berry_col; arch_col = coral_col; }
        else if (m.biome == 3) { rail_col = mint_col;  arch_col = sky_col; }
        else if (m.biome == 4) { rail_col = coral_col; arch_col = berry_col; }
        else if (m.biome == 5) { rail_col = mango_col; arch_col = berry_col; }

        // 1. Glossy Warm Vanilla-Cream Checkerboard Candy Skyway Deck + Rounded Strawberry/Mango Bumper Rails!
        mesh3d::push_obox(op_v, op_i, {px + 18.0f, -0.26f, 0.0f}, {56.0f, 0.26f, 3.20f}, {0,0,0},
                          {0.99f, 0.96f, 0.93f, 0.16f}, {0,0,0, 0.0f});
        // Chunky rounded candy-colored side bumper rails + sky-blue under-bridge fascia
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f, -0.02f,  2.76f}, {56.0f, 0.22f, 0.34f}, 0.09f, {0,0,0}, rail_col, toon_mat);
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f, -0.02f, -2.76f}, {56.0f, 0.22f, 0.34f}, 0.09f, {0,0,0}, rail_col, toon_mat);
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f,  0.14f,  2.46f}, {56.0f, 0.06f + beat_pulse * 0.015f, 0.10f}, 0.025f, {0,0,0}, mango_col, gold_em);
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f,  0.14f, -2.46f}, {56.0f, 0.06f + beat_pulse * 0.015f, 0.10f}, 0.025f, {0,0,0}, mango_col, gold_em);
        mesh3d::push_obox(op_v, op_i, {px + 18.0f, -0.82f, 0.0f}, {56.0f, 0.32f, 2.15f}, {0,0,0}, sky_col, toon_mat);
        // Cheerful Mario-Kart striped racing curbs & mint-candy road tiles pulsing on every beat!
        float coil0 = std::floor(px / 4.0f) * 4.0f;
        for (float kx = coil0 - 12.0f; kx <= coil0 + 52.0f; kx += 4.0f) {
            int ci = std::abs(static_cast<int>(std::round(kx / 4.0f)));
            Vec4f curb_c = (ci & 1) ? snow_col : rail_col;
            mesh3d::push_beveled_box(op_v, op_i, {kx, 0.06f,  2.42f}, {1.85f, 0.06f, 0.22f}, 0.025f, {0,0,0}, curb_c, toon_mat);
            mesh3d::push_beveled_box(op_v, op_i, {kx, 0.06f, -2.42f}, {1.85f, 0.06f, 0.22f}, 0.025f, {0,0,0}, curb_c, toon_mat);
            mesh3d::push_beveled_box(op_v, op_i, {kx, 0.02f, 0.0f}, {0.58f, 0.03f, 0.68f}, 0.02f, {0,0,0}, sky_col, toon_mat);
            mesh3d::push_beveled_box(op_v, op_i, {kx, 0.055f, 0.0f}, {0.22f, 0.015f, 0.42f}, 0.01f, {0,0,0}, mint_col, mint_em);
        }

        // 2. Playful Candy Balloon Arches + Spinning Pinwheels + 3D Fluffy Cloud Islands + Pastel Toy-Town!
        float arch0 = std::floor(px / 15.0f) * 15.0f;
        for (float ax = arch0 - 15.0f; ax <= arch0 + 60.0f; ax += 15.0f) {
            // Chunky pastel viaduct bridge piers
            mesh3d::push_cylinder(op_v, op_i, {ax, -9.5f, -2.1f}, 0.46f, 0.46f, 8.8f, {0,0,0}, 10, cream_col, toon_mat);
            mesh3d::push_cylinder(op_v, op_i, {ax, -9.5f,  2.1f}, 0.46f, 0.46f, 8.8f, {0,0,0}, 10, cream_col, toon_mat);
            // Smooth candy-colored rounded arch posts + sunny-yellow accent collars
            mesh3d::push_cylinder(op_v, op_i, {ax, 3.05f, -3.15f}, 0.26f, 0.26f, 3.10f, {0,0,0}, 12, arch_col, toon_mat);
            mesh3d::push_cylinder(op_v, op_i, {ax, 3.05f,  3.15f}, 0.26f, 0.26f, 3.10f, {0,0,0}, 12, arch_col, toon_mat);
            mesh3d::push_torus(op_v, op_i, {ax, 1.55f, -3.15f}, 0.30f, 0.07f, {0,0,0}, 14, 6, mango_col, toon_mat);
            mesh3d::push_torus(op_v, op_i, {ax, 1.55f,  3.15f}, 0.30f, 0.07f, {0,0,0}, 14, 6, mango_col, toon_mat);
            // Rounded overhead candy crossbar + cute bouncing balloon spheres at corners!
            mesh3d::push_beveled_box(op_v, op_i, {ax, 6.18f, 0.0f}, {0.34f, 0.28f, 3.55f}, 0.12f, {0,0,0}, cream_col, toon_mat);
            float pop_r = 0.42f + beat_pulse * 0.08f;
            mesh3d::push_ellipsoid(op_v, op_i, {ax, 6.45f, -3.15f}, {pop_r, pop_r, pop_r}, {0,0,0}, 12, 7, coral_col, toon_mat);
            mesh3d::push_ellipsoid(op_v, op_i, {ax, 6.45f,  3.15f}, {pop_r, pop_r, pop_r}, {0,0,0}, 12, 7, mango_col, toon_mat);
        }

        // 2.5 Festive Mario-Kart Checkered Finish Line Arch right at x = course_len!
        if (std::fabs(course_len - px) < 62.0f) {
            float fx = course_len;
            for (float fz : {-3.15f, 3.15f}) {
                mesh3d::push_cylinder(op_v, op_i, {fx, 3.35f, fz}, 0.34f, 0.34f, 3.35f, {0,0,0}, 14, coral_col, toon_mat);
                for (int r = 0; r < 4; ++r) {
                    mesh3d::push_torus(op_v, op_i, {fx, 1.1f + r * 1.45f, fz}, 0.37f, 0.08f, {0,0,0}, 16, 6, (r & 1) ? mango_col : snow_col, toon_mat);
                }
                mesh3d::push_ellipsoid(op_v, op_i, {fx, 7.15f, fz}, {0.54f, 0.54f, 0.54f}, {0, elapsed * 2.0f, 0}, 12, 8, mango_col, gold_em);
            }
            // Checkered Mario-Kart overhead finish banner + ground finish strip!
            for (int c = 0; c < 10; ++c) {
                float cz = -2.70f + c * 0.60f;
                mesh3d::push_beveled_box(op_v, op_i, {fx, 6.45f, cz}, {0.36f, 0.30f, 0.30f}, 0.04f, {0,0,0}, (c & 1) ? snow_col : ink_col, toon_mat);
                mesh3d::push_beveled_box(op_v, op_i, {fx, 5.85f, cz}, {0.36f, 0.30f, 0.30f}, 0.04f, {0,0,0}, (c & 1) ? ink_col : snow_col, toon_mat);
                mesh3d::push_beveled_box(op_v, op_i, {fx, 0.04f, cz * 0.80f}, {0.55f, 0.02f, 0.24f}, 0.01f, {0,0,0}, (c & 1) ? snow_col : ink_col, toon_mat);
            }
        }

        // Background Pastel Toy-Town Macaron Towers (5 harmonious Sanrio/Kirby pastels, ZERO olive-yellow!) + 3D Fluffy Cloud Puffs!
        const Vec4f town_cols[5] = {sakura_town, sky_col, mint_col, berry_col, peach_col};
        float city0 = std::floor(px / 9.0f) * 9.0f;
        for (float cx = city0 - 18.0f; cx <= city0 + 72.0f; cx += 9.0f) {
            int idx = std::abs(static_cast<int>(std::round(cx / 9.0f)));
            float top_y = (4.8f + 5.8f * std::fabs(std::sin(idx * 1.43f + 0.6f))) * (0.94f + beat_pulse * 0.08f);
            float bot_y = -18.0f;
            float hh = (top_y - bot_y) * 0.5f;
            float zpos = -16.5f - static_cast<float>(idx % 3) * 3.8f;
            float w = 1.85f + static_cast<float>(idx % 2) * 0.45f;
            Vec4f bcol = town_cols[idx % 5];
            mesh3d::push_obox(op_v, op_i, {cx, bot_y + hh, zpos}, {w, hh, w}, {0,0,0}, bcol, town_mat);
            mesh3d::push_ellipsoid(op_v, op_i, {cx, top_y, zpos}, {w * 1.04f, 1.15f, w * 1.04f}, {0,0,0}, 14, 7, cream_col, town_mat);
            mesh3d::push_ellipsoid(op_v, op_i, {cx, top_y + 1.45f, zpos}, {0.42f, 0.42f, 0.42f}, {0,0,0}, 10, 6,
                                   town_cols[(idx + 2) % 5], town_mat);

            if ((idx % 2) == 0) {
                float cl_x = cx + 3.8f;
                float cl_y = 6.2f + static_cast<float>(idx % 3) * 1.6f + std::sin(elapsed * 1.2f + idx) * 0.35f;
                float cl_z = -11.5f - static_cast<float>(idx % 2) * 3.0f;
                mesh3d::push_ellipsoid(op_v, op_i, {cl_x,        cl_y,        cl_z}, {1.35f, 0.85f, 0.90f}, {0,0,0}, 12, 7, snow_col, town_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {cl_x - 1.05f, cl_y - 0.18f, cl_z}, {0.95f, 0.65f, 0.78f}, {0,0,0}, 10, 6, snow_col, town_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {cl_x + 1.05f, cl_y - 0.14f, cl_z}, {1.00f, 0.68f, 0.80f}, {0,0,0}, 10, 6, snow_col, town_mat);
            }
        }

        // 3. Playful Nintendo Candy-Toon Moving Obstacles & 4 Juicy Reward Items!
        for (const auto& o : objects) {
            if (o.x < px - 14.0f || o.x > px + 52.0f) continue;

            if ((o.type == NpdObjType::Spike || o.type == NpdObjType::SpikeTop || o.type == NpdObjType::HoverSpike) && !o.flag) {
                bool top = (o.type == NpdObjType::SpikeTop);
                float base_y = top ? (kTrackH + 0.45f) : 0.0f;
                Vec3f flip_rot = top ? Vec3f{3.14159f, 0.0f, 0.0f} : Vec3f{0.0f, 0.0f, 0.0f};
                float dir = top ? -1.0f : 1.0f;
                if (o.type == NpdObjType::HoverSpike) {
                    mesh3d::push_beveled_box(op_v, op_i, {o.base_x, 0.05f, 0.0f}, {o.amp + 0.74f, 0.05f, 0.54f}, 0.025f, {0,0,0}, cream_col, toon_mat);
                    mesh3d::push_beveled_box(op_v, op_i, {o.base_x, 0.10f,  0.42f}, {o.amp + 0.66f, 0.03f, 0.06f}, 0.015f, {0,0,0}, peach_col, orange_em);
                    mesh3d::push_beveled_box(op_v, op_i, {o.base_x, 0.10f, -0.42f}, {o.amp + 0.66f, 0.03f, 0.06f}, 0.015f, {0,0,0}, peach_col, orange_em);
                }
                static constexpr float base_r[5] = {0.56f, 0.54f, 0.45f, 0.44f, 0.34f};
                static constexpr float base_y_p[5] = {0.00f, 0.14f, 0.22f, 0.34f, 0.40f};
                // Glossy cream-white Mario-Kart cone pedestal (no dark charcoal disc!)
                mesh3d::push_lathe(op_v, op_i, {o.x, base_y, 0.0f}, base_r, base_y_p, 5, flip_rot, 14, cream_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, base_y + dir * 0.38f, 0.0f}, 0.38f, 0.09f, flip_rot, 18, 8, mango_col, toon_mat);
                static constexpr float lance_r[5] = {0.32f, 0.29f, 0.20f, 0.09f, 0.012f};
                static constexpr float lance_y[5] = {0.38f, 0.56f, 0.90f, 1.24f, 1.46f};
                mesh3d::push_lathe(op_v, op_i, {o.x, base_y, 0.0f}, lance_r, lance_y, 5,
                                   {flip_rot.x, elapsed * 1.4f, 0.0f}, 14, coral_col, coral_em);
            } else if (o.type == NpdObjType::Crusher && !o.flag) {
                float head_bot = o.y;
                float head_h = 0.96f;
                float shaft_top = 6.10f;
                float shaft_mid = (head_bot + head_h + shaft_top) * 0.5f;
                float shaft_hh = std::max(0.15f, (shaft_top - (head_bot + head_h)) * 0.5f);
                mesh3d::push_cylinder(op_v, op_i, {o.x, shaft_mid, 0.0f}, 0.22f, 0.22f, shaft_hh, {0,0,0}, 12, cream_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, head_bot + head_h + 0.08f, 0.0f}, 0.32f, 0.08f, {0,0,0}, 14, 6, mango_col, toon_mat);
                // Playful Raspberry-Coral Nintendo Toy-Thwomp block (bright & cute, never pitch black!)
                mesh3d::push_beveled_box(op_v, op_i, {o.x, head_bot + head_h * 0.5f, 0.0f}, {o.w * 0.5f, head_h * 0.5f, 1.02f}, 0.16f, {0,0,0}, coral_col, toon_mat);
                mesh3d::push_beveled_box(op_v, op_i, {o.x, head_bot + 0.08f, 0.0f}, {o.w * 0.46f, 0.08f, 0.94f}, 0.04f, {0,0,0}, cream_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - 0.28f, head_bot + 0.54f, 1.02f}, {0.16f, 0.18f, 0.06f}, {0,0,0}, 10, 6, mango_col, gold_em);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x + 0.28f, head_bot + 0.54f, 1.02f}, {0.16f, 0.18f, 0.06f}, {0,0,0}, 10, 6, mango_col, gold_em);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - o.w * 0.5f, head_bot + 0.54f, -0.28f}, {0.06f, 0.18f, 0.16f}, {0,0,0}, 10, 6, mango_col, gold_em);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - o.w * 0.5f, head_bot + 0.54f,  0.28f}, {0.06f, 0.18f, 0.16f}, {0,0,0}, 10, 6, mango_col, gold_em);
                mesh3d::push_obox(fx_v, fx_i, {o.x, 0.04f, 0.0f}, {o.w * 0.50f, 0.02f, 1.0f}, {0,0,0}, {1.0f, 0.44f, 0.62f, 0.30f + beat_pulse * 0.14f}, {4.0f, 0.0f, 0.0f, 0.0f});
            } else if (o.type == NpdObjType::Pendulum && !o.flag) {
                float dx = o.x - o.base_x;
                float dy = o.base_y - o.y;
                float ang = std::atan2(dx, dy);
                float len = std::hypot(dx, dy);
                mesh3d::push_ellipsoid(op_v, op_i, {o.base_x, o.base_y, 0.0f}, {0.38f, 0.32f, 0.38f}, {0,0,0}, 12, 7, mango_col, toon_mat);
                mesh3d::push_cylinder(op_v, op_i, {o.base_x + dx * 0.5f, o.base_y - dy * 0.5f, 0.0f}, 0.09f, 0.11f, len * 0.5f,
                                      {0, 0, ang}, 10, cream_col, toon_mat);
                // Glossy Plump Grape-Berry Candy Toy-Ball (bright royal violet with cute white eyes & rosy cheeks!)
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y, 0.0f}, {0.60f, 0.60f, 0.60f}, {0,0,0}, 16, 10, berry_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - 0.16f, o.y + 0.10f, 0.56f}, {0.11f, 0.15f, 0.07f}, {0,0,0}, 10, 6, snow_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x + 0.16f, o.y + 0.10f, 0.56f}, {0.11f, 0.15f, 0.07f}, {0,0,0}, 10, 6, snow_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - 0.30f, o.y - 0.04f, 0.52f}, {0.09f, 0.06f, 0.05f}, {0,0,0}, 8, 5, sakura_town, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x + 0.30f, o.y - 0.04f, 0.52f}, {0.09f, 0.06f, 0.05f}, {0,0,0}, 8, 5, sakura_town, toon_mat);
                for (int sp = 0; sp < 6; ++sp) {
                    float sa = static_cast<float>(sp) * 1.0472f + elapsed * 2.2f;
                    mesh3d::push_cylinder(op_v, op_i, {o.x + std::cos(sa) * 0.68f, o.y + std::sin(sa) * 0.68f, 0.0f},
                                          0.16f, 0.015f, 0.28f, {0, 0, sa - 1.5708f}, 8, (sp & 1) ? mango_col : coral_col, toon_mat);
                }
            } else if (o.type == NpdObjType::PatrolDrone && !o.flag) {
                float flap = std::sin(elapsed * 18.0f + o.phase) * 0.42f;
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y, 0.0f}, {0.62f, 0.42f, 0.46f}, {0,0,0}, 16, 10, mango_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.44f, 0.09f, {0, 0, 1.5708f}, 18, 8, berry_col, toon_mat);
                mesh3d::push_wing_foil(op_v, op_i, {o.x, o.y + 0.22f,  0.32f}, 0.52f, 0.22f,  0.72f, 0.15f, 0.07f, { flap, 0, 0}, snow_col, toon_mat);
                mesh3d::push_wing_foil(op_v, op_i, {o.x, o.y + 0.22f, -0.32f}, 0.52f, 0.22f, -0.72f, 0.15f, 0.07f, {-flap, 0, 0}, snow_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - 0.52f, o.y + 0.06f,  0.18f}, {0.14f, 0.15f, 0.12f}, {0,0,0}, 10, 6, coral_col, coral_em);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - 0.52f, o.y + 0.06f, -0.18f}, {0.14f, 0.15f, 0.12f}, {0,0,0}, 10, 6, coral_col, coral_em);
            } else if (o.type == NpdObjType::Block || o.type == NpdObjType::MovingBlock) {
                float cx = o.x + o.w * 0.5f;
                bool moving = (o.type == NpdObjType::MovingBlock);
                mesh3d::push_beveled_box(op_v, op_i, {cx, o.y + o.h * 0.5f, 0.0f}, {o.w * 0.5f, o.h * 0.5f, 0.96f}, 0.14f, {0,0,0},
                                         moving ? peach_col : sky_col, toon_mat);
                mesh3d::push_beveled_box(op_v, op_i, {cx, o.y + o.h - 0.07f, 0.0f}, {o.w * 0.52f, 0.11f, 1.04f}, 0.05f, {0,0,0},
                                         moving ? mango_col : mint_col, toon_mat);
                if (moving) {
                    mesh3d::push_torus(op_v, op_i, {o.x + 1.0f, o.y - 0.08f, 0.0f}, 0.42f, 0.075f, {0,0,0}, 16, 6, cream_col, gold_em);
                    mesh3d::push_torus(op_v, op_i, {o.x + o.w - 1.0f, o.y - 0.08f, 0.0f}, 0.42f, 0.075f, {0,0,0}, 16, 6, cream_col, gold_em);
                } else {
                    int studs = std::max(2, static_cast<int>(o.w / 1.4f));
                    for (int r = 0; r <= studs; ++r) {
                        float rx = o.x + 0.45f + (o.w - 0.90f) * (static_cast<float>(r) / static_cast<float>(studs));
                        mesh3d::push_ellipsoid(op_v, op_i, {rx, o.y + o.h * 0.45f, 0.96f}, {0.14f, 0.14f, 0.08f}, {0,0,0}, 10, 6, cream_col, toon_mat);
                    }
                }
            } else if (o.type == NpdObjType::Pad || o.type == NpdObjType::SuperPad) {
                float piston_y = 0.28f + beat_pulse * 0.14f;
                if (jolt_piston_body != 0xFFFFFFFFu) {
                    piston_y += std::clamp(phys.get_body_position(jolt_piston_body).y - 0.35f, -0.14f, 0.26f);
                }
                Vec4f pad_c = (o.type == NpdObjType::SuperPad) ? mint_col : mango_col;
                Vec4f pad_e = (o.type == NpdObjType::SuperPad) ? mint_em : gold_em;
                mesh3d::push_beveled_box(op_v, op_i, {o.x, 0.10f, 0.0f}, {0.82f, 0.10f, 0.78f}, 0.05f, {0,0,0}, cream_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, piston_y * 0.45f, 0.0f}, 0.48f, 0.07f, {0,0,0}, 18, 6, coral_col, toon_mat);
                mesh3d::push_beveled_box(op_v, op_i, {o.x, piston_y, 0.0f}, {0.72f, 0.09f, 0.66f}, 0.045f, {0,0,0}, pad_c, pad_e);
                mesh3d::push_torus(op_v, op_i, {o.x, piston_y + 0.09f, 0.0f}, 0.44f, 0.055f, {0,0,0}, 18, 6, snow_col, pad_e);
            } else if (o.type == NpdObjType::Orb && !o.flag) {
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y, 0.0f}, {0.28f, 0.28f, 0.28f}, {0,0,0}, 14, 8, mango_col, gold_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.56f, 0.065f, {elapsed * 2.8f, elapsed * 3.4f, 0.0f}, 20, 8, snow_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.70f, 0.055f, {-elapsed * 2.2f, 1.1f, elapsed * 2.6f}, 22, 8, mango_col, gold_em);
            } else if (o.type == NpdObjType::Barrier || o.type == NpdObjType::BossNode) {
                Vec4f bem = (o.type == NpdObjType::BossNode) ? coral_em : orange_em;
                for (float pz : {-1.25f, 1.25f}) {
                    mesh3d::push_cylinder(op_v, op_i, {o.x, o.y + o.h * 0.5f, pz}, 0.20f, 0.20f, o.h * 0.5f, {0,0,0}, 12, cream_col, toon_mat);
                    mesh3d::push_torus(op_v, op_i, {o.x, o.y + o.h * 0.30f, pz}, 0.25f, 0.06f, {0,0,0}, 14, 6, peach_col, bem);
                    mesh3d::push_torus(op_v, op_i, {o.x, o.y + o.h * 0.70f, pz}, 0.25f, 0.06f, {0,0,0}, 14, 6, peach_col, bem);
                }
                if (!o.flag) {
                    mesh3d::push_obox(fx_v, fx_i, {o.x, o.y + o.h * 0.5f, 0.0f}, {0.07f, o.h * 0.48f, 1.08f}, {0,0,0}, {1.0f, 0.62f, 0.18f, 0.48f}, {4.0f, 0.0f, 0.0f, 0.0f});
                }
            } else if (o.type == NpdObjType::Crystal && !o.flag) {
                float bob = std::sin(elapsed * 5.2f + o.phase) * 0.11f;
                static constexpr float cry_r[3] = {0.005f, 0.23f, 0.005f};
                static constexpr float cry_y[3] = {-0.32f, 0.00f, 0.32f};
                mesh3d::push_lathe(op_v, op_i, {o.x, o.y + bob, 0.0f}, cry_r, cry_y, 3,
                                   {0.0f, elapsed * 4.2f + o.phase, 0.0f}, 6, sky_col, sky_em, true);
            } else if (o.type == NpdObjType::Shard && !o.flag) {
                float bob = std::sin(elapsed * 5.0f + o.x) * 0.16f;
                static constexpr float gem_r[4] = {0.005f, 0.36f, 0.24f, 0.005f};
                static constexpr float gem_y[4] = {-0.48f, 0.02f, 0.24f, 0.48f};
                mesh3d::push_lathe(op_v, op_i, {o.x, o.y + bob, 0.0f}, gem_r, gem_y, 4,
                                   {0.25f, elapsed * 3.6f, 0.0f}, 6, mango_col, gold_em, true);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.54f, 0.042f, {1.2f, elapsed * 2.8f, 0.4f}, 20, 6, snow_col, gold_em);
            } else if (o.type == NpdObjType::ShieldPickup && !o.flag) {
                float bob = std::sin(elapsed * 4.6f + o.x) * 0.15f;
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y + bob, 0.0f}, {0.28f, 0.28f, 0.28f}, {0,0,0}, 14, 8, mint_col, mint_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.48f, 0.052f, {elapsed * 3.2f, elapsed * 2.0f, 0.0f}, 20, 6, snow_col, mint_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.58f, 0.036f, {-elapsed * 2.4f, 1.57f, elapsed * 2.8f}, 20, 6, mint_col, toon_mat);
            } else if (o.type == NpdObjType::MagnetPickup && !o.flag) {
                float bob = std::sin(elapsed * 5.2f + o.x) * 0.15f;
                static constexpr float mag_r[4] = {0.01f, 0.32f, 0.19f, 0.01f};
                static constexpr float mag_y[4] = {-0.40f, 0.00f, 0.24f, 0.40f};
                mesh3d::push_lathe(op_v, op_i, {o.x, o.y + bob, 0.0f}, mag_r, mag_y, 4, {0.3f, elapsed * 4.5f, 0.0f}, 5, berry_col, berry_em, true);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.50f, 0.048f, {elapsed * 3.5f, 0.4f, elapsed * 2.1f}, 20, 6, mango_col, gold_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.60f, 0.036f, {-elapsed * 2.8f, 1.4f, 0.0f}, 20, 6, coral_col, coral_em);
            } else if (o.type == NpdObjType::Saw) {
                float anchor_y = o.flag ? (kTrackH + 0.5f) : 0.0f;
                mesh3d::push_cylinder(op_v, op_i, {o.x, (anchor_y + o.y) * 0.5f, -0.34f}, 0.12f, 0.12f, std::fabs(o.y - anchor_y) * 0.5f,
                                      {0,0,0}, 10, cream_col, toon_mat);
                mesh3d::push_cylinder(op_v, op_i, {o.x, o.y, 0.0f}, 0.50f, 0.50f, 0.18f, {1.5708f, 0.0f, -elapsed * 8.5f}, 16, cream_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y, 0.0f}, {0.26f, 0.26f, 0.26f}, {0,0,0}, 12, 6, mango_col, gold_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.66f, 0.10f, {1.5708f, 0.0f, 0.0f}, 22, 8, coral_col, toon_mat);
                for (int t = 0; t < 10; ++t) {
                    float a = static_cast<float>(t) * (6.28318f / 10.0f) - elapsed * 8.5f;
                    mesh3d::push_beveled_box(op_v, op_i, {o.x + std::cos(a) * 0.86f, o.y + std::sin(a) * 0.86f, 0.0f},
                                             {0.23f, 0.09f, 0.07f}, 0.03f, {0, 0, a + 0.34f}, (t & 1) ? coral_col : mango_col, toon_mat);
                }
            } else if (o.type == NpdObjType::LaserGate) {
                bool on = (std::sin(elapsed * o.freq * 3.14159f) > 0.15f);
                mesh3d::push_beveled_box(op_v, op_i, {o.x, 0.14f, 0.0f}, {0.40f, 0.14f, 0.95f}, 0.05f, {0,0,0}, cream_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, 0.28f, 0.0f}, 0.30f, 0.06f, {0,0,0}, 16, 6, coral_col, on ? coral_em : toon_mat);
                if (on) {
                    mesh3d::push_obox(fx_v, fx_i, {o.x, 1.48f, 0.0f}, {0.10f, 1.32f, 0.88f}, {0,0,0}, {1.0f, 0.38f, 0.56f, 0.54f}, {4.0f, 0.0f, 0.0f, 0.0f});
                }
            } else if (o.type == NpdObjType::PortalShip || o.type == NpdObjType::PortalCube ||
                       o.type == NpdObjType::PortalGrav || o.type == NpdObjType::PortalGravNorm ||
                       o.type == NpdObjType::RelayGate) {
                // Rainbow Candy Arch / Stargate Donut Ring!
                Vec4f pcol = (o.type == NpdObjType::RelayGate) ? mint_col :
                             ((o.type == NpdObjType::PortalGrav || o.type == NpdObjType::PortalGravNorm) ? berry_col : sky_col);
                Vec4f pem = (o.type == NpdObjType::RelayGate) ? mint_em :
                            ((o.type == NpdObjType::PortalGrav || o.type == NpdObjType::PortalGravNorm) ? berry_em : sky_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 2.18f, 0.24f, {0.0f, 0.0f, 1.5708f}, 28, 10, cream_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 1.92f, 0.09f, {elapsed * 1.4f, 0.0f, 1.5708f}, 24, 8, pcol, pem);
                const Vec4f rb_c[4] = {coral_col, mango_col, mint_col, sky_col};
                for (int s = 0; s < 8; ++s) {
                    float a = static_cast<float>(s) * (6.28318f / 8.0f) + elapsed * 0.45f;
                    mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y + std::cos(a) * 2.24f, std::sin(a) * 2.24f},
                                           {0.24f, 0.24f, 0.24f}, {0,0,0}, 10, 6, (o.type == NpdObjType::RelayGate) ? rb_c[s & 3] : ((s & 1) ? mango_col : pcol), toon_mat);
                }
                mesh3d::push_cylinder(fx_v, fx_i, {o.x, o.y, 0.0f}, 1.84f, 1.84f, 0.04f, {0.0f, 0.0f, 1.5708f}, 20, {0.48f, 0.92f, 1.0f, 0.22f}, {4.0f, 0.0f, 0.0f, 0.0f});
            } else if (o.type == NpdObjType::BoostPad) {
                // MARIO-KART 3D CRYSTAL SKY-CANDY RAINBOW BOOST PANEL (glossy sky-ice base, ZERO dark charcoal slab!)
                const Vec4f pad_glass = {0.56f, 0.86f, 1.00f, 0.12f};
                mesh3d::push_beveled_box(op_v, op_i, {o.x, 0.04f, 0.0f}, {1.85f, 0.045f, 1.38f}, 0.025f, {0,0,0}, pad_glass, toon_mat);
                mesh3d::push_beveled_box(op_v, op_i, {o.x, 0.06f,  1.42f}, {1.88f, 0.065f, 0.09f}, 0.02f, {0,0,0}, mango_col, gold_em);
                mesh3d::push_beveled_box(op_v, op_i, {o.x, 0.06f, -1.42f}, {1.88f, 0.065f, 0.09f}, 0.02f, {0,0,0}, mango_col, gold_em);
                const Vec4f chev_col[3] = {coral_col, mango_col, mint_col};
                const Vec4f chev_em[3]  = {coral_em,  gold_em,   mint_em};
                int lit_c = static_cast<int>(elapsed * 12.0f) % 3;
                for (int ci = 0; ci < 3; ++ci) {
                    float cx = o.x - 1.05f + ci * 1.05f;
                    bool hot = (ci == lit_c) || !o.flag;
                    Vec4f cem = (ci == lit_c) ? Vec4f{chev_em[ci].x * 1.7f, chev_em[ci].y * 1.7f, chev_em[ci].z * 1.7f, 2.0f} : (hot ? chev_em[ci] : toon_mat);
                    // V-shaped chevron pointing +X!
                    mesh3d::push_beveled_box(op_v, op_i, {cx, 0.095f,  0.46f}, {0.48f, 0.045f, 0.16f}, 0.02f, {0, -0.58f, 0}, chev_col[ci], cem);
                    mesh3d::push_beveled_box(op_v, op_i, {cx, 0.095f, -0.46f}, {0.48f, 0.045f, 0.16f}, 0.02f, {0,  0.58f, 0}, chev_col[ci], cem);
                }
            }
        }

        // 4. ADORABLE 3D MARIO-KART "MOCHI-KART" + 5 DRESS-UP SKINS + HANG-GLIDER WINGS!
        if (!dead) {
            const Vec4f sakura_col = {1.00f, 0.68f, 0.82f, 0.18f};
            const Vec4f strawb_col = {1.00f, 0.42f, 0.64f, 0.16f};
            const Vec4f lav_col    = {0.78f, 0.56f, 1.00f, 0.16f};

            // Pick each skin's signature Mario-Kart body & trim palette!
            Vec4f kart_col = strawb_col;
            Vec4f trim_col = mint_col;
            Vec4f wheel_rim = mango_col;
            if (skin_id == 1)      { kart_col = peach_col;  trim_col = mango_col; wheel_rim = coral_col; }
            else if (skin_id == 2) { kart_col = lav_col;    trim_col = sky_col;   wheel_rim = sakura_col; }
            else if (skin_id == 3) { kart_col = sakura_col; trim_col = cream_col; wheel_rim = mint_col; }
            else if (skin_id == 4) { kart_col = sky_col;    trim_col = mango_col; wheel_rim = berry_col; }

            // Kart dynamic Pixar/Mario-Kart animation: Squash-and-Stretch + Wheelie + Driver G-Force Lean!
            float b_int = boost_intensity();
            float wheelie_rad = std::clamp(kart_wheelie_spring.value, -0.05f, 0.28f);
            float sy_sq = std::clamp(squash_spring.value, 0.82f, 1.16f);
            float sx_sq = 1.0f / std::sqrt(sy_sq); // Volume-preserving horizontal stretch on launch!
            float d_lean = std::clamp(driver_lean_spring.value, -0.42f, 0.24f);
            float kart_pitch = grounded ? (std::sin(elapsed * 16.0f) * 0.022f + wheelie_rad) :
                               (djump_spin_timer > 0.0f ? -prot : std::clamp(pvy * 0.025f + wheelie_rad * 0.45f, -0.35f, 0.42f));
            float engine_bob = grounded ? (beat_pulse * 0.038f + (b_int > 0.01f ? std::sin(elapsed * 78.0f) * 0.018f * b_int : 0.0f)) : 0.0f;
            float ky = py - 0.10f + engine_bob + wheelie_rad * 0.16f - (1.0f - sy_sq) * 0.12f;

            // --- CHASSIS: Glossy Rounded Mario-Kart Body + Nose Cone + Cream Racing Stripe + Rear Spoiler ---
            mesh3d::push_beveled_box(op_v, op_i, {px, ky, 0.0f}, {0.66f * sx_sq, 0.21f * sy_sq, 0.46f}, 0.10f, {0, 0, kart_pitch}, kart_col, toon_mat);
            mesh3d::push_ellipsoid(op_v, op_i, {px + 0.56f * sx_sq, ky - 0.02f, 0.0f}, {0.32f * sx_sq, 0.18f * sy_sq, 0.36f}, {0, 0, kart_pitch}, 14, 8, kart_col, toon_mat);
            // Cream-white racing stripe & front bumper guard
            mesh3d::push_beveled_box(op_v, op_i, {px + 0.28f * sx_sq, ky + 0.19f * sy_sq, 0.0f}, {0.42f * sx_sq, 0.04f, 0.14f}, 0.015f, {0, 0, kart_pitch}, snow_col, toon_mat);
            mesh3d::push_torus(op_v, op_i, {px + 0.72f * sx_sq, ky - 0.08f, 0.0f}, 0.24f, 0.055f, {0, 0, kart_pitch}, 16, 6, trim_col, toon_mat);
            // Sporty Mario-Kart Rear Spoiler Wing + Twin Angled Golden Turbo Exhaust Pipes!
            mesh3d::push_beveled_box(op_v, op_i, {px - 0.64f * sx_sq, ky + 0.36f * sy_sq, 0.0f}, {0.14f, 0.05f, 0.54f}, 0.025f, {0, 0, kart_pitch - 0.15f}, trim_col, toon_mat);
            for (float sz : {-0.28f, 0.28f}) {
                mesh3d::push_cylinder(op_v, op_i, {px - 0.58f * sx_sq, ky + 0.18f * sy_sq, sz}, 0.055f, 0.055f, 0.18f, {0, 0, kart_pitch}, 8, cream_col, toon_mat);
                // Twin Golden Turbo Exhausts firing behind!
                mesh3d::push_cylinder(op_v, op_i, {px - 0.66f * sx_sq, ky + 0.04f, sz * 0.85f}, 0.085f, 0.115f, 0.22f,
                                      {0, 0, kart_pitch + 1.25f}, 10, mango_col, (b_int > 0.08f || double_jumped) ? gold_em : toon_mat);
            }

            // --- 4 HIGH-SPEED SPINNING MARIO-KART TIRES (Independent Front Wheelie Lift + Rim Spokes!) ---
            const float wheel_x[2] = {-0.44f, 0.44f};
            const float wheel_z[2] = {-0.50f, 0.50f};
            for (int wx = 0; wx < 2; ++wx) {
                for (int wz = 0; wz < 2; ++wz) {
                    float wr = (wx == 0) ? 0.22f : 0.19f;
                    float wpos_x = px + wheel_x[wx] * sx_sq;
                    float wpos_y = ky - 0.18f + (wx == 1 ? wheelie_rad * 0.42f : 0.0f);
                    float wpos_z = wheel_z[wz];
                    mesh3d::push_torus(op_v, op_i, {wpos_x, wpos_y, wpos_z}, wr, 0.095f, {1.5708f, 0.0f, -wheel_spin_rad}, 16, 8, tire_col, toon_mat);
                    mesh3d::push_ellipsoid(op_v, op_i, {wpos_x, wpos_y, wpos_z}, {wr * 0.58f, wr * 0.58f, 0.08f}, {0, 0, -wheel_spin_rad}, 10, 6, wheel_rim, toon_mat);
                }
            }

            // --- ADORABLE MOCHI-BOT DRIVER WITH EXPRESSIVE G-FORCE LEAN + STEERING WHEEL ---
            float hx = px - 0.04f + d_lean * 0.24f;
            float hy = ky + 0.38f * sy_sq + beat_pulse * 0.025f;
            float head_tilt = kart_pitch * 0.5f + d_lean;
            mesh3d::push_ellipsoid(op_v, op_i, {hx, hy, 0.0f}, {0.32f, 0.30f * (0.95f + 0.05f * sy_sq), 0.32f}, {0, 0, head_tilt}, 18, 12, cream_col, toon_mat);
            // Cute cartoon steering wheel right in front of Mochi-Bot
            mesh3d::push_torus(op_v, op_i, {px + 0.32f * sx_sq, ky + 0.30f * sy_sq, 0.0f}, 0.14f, 0.032f, {0, 0, 1.15f + kart_pitch * 0.4f}, 14, 6, indigo_col, toon_mat);
            // Expressive glossy dark-indigo eyes + white sparkles + rosy coral cheeks (follow head lean!)
            mesh3d::push_ellipsoid(op_v, op_i, {hx + 0.25f, hy + 0.04f,  0.13f}, {0.085f, 0.115f, 0.08f}, {0,0,0}, 10, 6, ink_col, toon_mat);
            mesh3d::push_ellipsoid(op_v, op_i, {hx + 0.25f, hy + 0.04f, -0.13f}, {0.085f, 0.115f, 0.08f}, {0,0,0}, 10, 6, ink_col, toon_mat);
            mesh3d::push_ellipsoid(op_v, op_i, {hx + 0.12f, hy + 0.05f,  0.29f}, {0.085f, 0.110f, 0.065f}, {0,0,0}, 10, 6, ink_col, toon_mat);
            mesh3d::push_ellipsoid(op_v, op_i, {hx + 0.16f, hy + 0.09f,  0.34f}, {0.035f, 0.040f, 0.025f}, {0,0,0}, 8, 5, snow_col, gold_em);
            mesh3d::push_ellipsoid(op_v, op_i, {hx + 0.04f, hy - 0.07f,  0.29f}, {0.068f, 0.042f, 0.038f}, {0,0,0}, 8, 5, coral_col, toon_mat);

            // --- FEATURE 3: 5 SUPER-CUTE 3D DRESS-UP HEADGEAR SKINS (React organically to G-force & slipstream!) ---
            if (skin_id == 0) {
                // Skin 0: 🎀 草莓猫耳蝴蝶结
                mesh3d::push_cylinder(op_v, op_i, {hx, hy + 0.34f,  0.18f}, 0.12f, 0.015f, 0.16f, { 0.24f, 0, head_tilt * 0.8f}, 10, strawb_col, toon_mat);
                mesh3d::push_cylinder(op_v, op_i, {hx, hy + 0.34f, -0.18f}, 0.12f, 0.015f, 0.16f, {-0.24f, 0, head_tilt * 0.8f}, 10, strawb_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {hx + 0.10f, hy + 0.29f,  0.11f}, {0.08f, 0.09f, 0.12f}, {0, 0, 0.25f + head_tilt}, 10, 6, coral_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {hx + 0.10f, hy + 0.29f, -0.11f}, {0.08f, 0.09f, 0.12f}, {0, 0, 0.25f + head_tilt}, 10, 6, coral_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {hx + 0.12f, hy + 0.29f,  0.00f}, {0.06f, 0.06f, 0.06f}, {0, 0, 0}, 8, 5, mango_col, gold_em);
            } else if (skin_id == 1) {
                // Skin 1: 👑 奶油公主皇冠
                mesh3d::push_torus(op_v, op_i, {hx, hy + 0.30f, 0.0f}, 0.20f, 0.048f, {0, 0, head_tilt * 0.6f}, 18, 6, mango_col, gold_em);
                for (int c = 0; c < 5; ++c) {
                    float ca = static_cast<float>(c) * (6.28318f / 5.0f) + elapsed * 0.6f;
                    mesh3d::push_cylinder(op_v, op_i, {hx + std::cos(ca) * 0.19f, hy + 0.42f, std::sin(ca) * 0.19f},
                                          0.058f, 0.010f, 0.11f, {0,0,0}, 8, mango_col, gold_em);
                    mesh3d::push_ellipsoid(op_v, op_i, {hx + std::cos(ca) * 0.19f, hy + 0.53f, std::sin(ca) * 0.19f},
                                           {0.038f, 0.038f, 0.038f}, {0,0,0}, 8, 5, coral_col, coral_em);
                }
            } else if (skin_id == 2) {
                // Skin 2: 🦄 彩虹独角兽 (Mane flutters horizontally back in boost wind!)
                mesh3d::push_cylinder(op_v, op_i, {hx + 0.16f, hy + 0.42f, 0.0f}, 0.085f, 0.012f, 0.24f, {0, 0, -0.42f + head_tilt * 0.5f}, 12, mango_col, gold_em);
                mesh3d::push_torus(op_v, op_i, {hx + 0.14f, hy + 0.38f, 0.0f}, 0.075f, 0.022f, {0, 0, -0.42f + head_tilt * 0.5f}, 12, 5, snow_col, toon_mat);
                const Vec4f mane_c[4] = {coral_col, mango_col, mint_col, sky_col};
                for (int m_i = 0; m_i < 4; ++m_i) {
                    float mx = hx - 0.08f - m_i * (0.11f + b_int * 0.05f);
                    float my = hy + 0.30f - m_i * (0.08f - b_int * 0.03f) + std::sin(elapsed * (8.0f + b_int * 24.0f) + m_i) * (0.03f + b_int * 0.025f);
                    mesh3d::push_ellipsoid(op_v, op_i, {mx, my, 0.0f}, {0.10f, 0.10f, 0.11f}, {0,0,0}, 10, 6, mane_c[m_i], toon_mat);
                }
            } else if (skin_id == 3) {
                // Skin 3: 🐰 樱花长兔耳朵 (Whip backward dynamically in the slipstream!)
                float ear_sway = -0.25f - std::clamp(pvy * 0.045f, -0.45f, 0.45f) - b_int * 0.75f + std::sin(elapsed * (10.0f + b_int * 26.0f)) * (0.09f + b_int * 0.06f);
                mesh3d::push_ellipsoid(op_v, op_i, {hx - 0.06f, hy + 0.46f,  0.14f}, {0.09f, 0.28f, 0.075f}, { 0.16f, 0, ear_sway}, 12, 8, snow_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {hx - 0.06f, hy + 0.46f, -0.14f}, {0.09f, 0.28f, 0.075f}, {-0.16f, 0, ear_sway}, 12, 8, snow_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {hx - 0.03f, hy + 0.45f,  0.16f}, {0.05f, 0.20f, 0.045f}, { 0.16f, 0, ear_sway}, 10, 6, sakura_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {hx - 0.03f, hy + 0.45f, -0.16f}, {0.05f, 0.20f, 0.045f}, {-0.16f, 0, ear_sway}, 10, 6, sakura_col, toon_mat);
            } else {
                // Skin 4: ⭐ 星星魔法小尖帽
                float hat_tilt = 0.26f + b_int * 0.22f - head_tilt * 0.5f;
                mesh3d::push_torus(op_v, op_i, {hx - 0.01f, hy + 0.26f, 0.0f}, 0.34f, 0.06f, {0, 0, 0.16f + b_int * 0.12f}, 20, 6, berry_col, toon_mat);
                mesh3d::push_cylinder(op_v, op_i, {hx - 0.06f, hy + 0.48f, 0.0f}, 0.24f, 0.02f, 0.24f, {0, 0, hat_tilt}, 14, berry_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {hx - 0.02f, hy + 0.32f, 0.0f}, 0.23f, 0.036f, {0, 0, 0.20f + b_int * 0.12f}, 16, 6, mango_col, gold_em);
                mesh3d::push_ellipsoid(op_v, op_i, {hx - 0.12f - b_int * 0.08f, hy + 0.72f, 0.0f}, {0.095f, 0.095f, 0.095f}, {0,0,0}, 10, 6, mango_col, gold_em);
            }

            // --- MARIO-KART HANG-GLIDER WINGS (unfold smoothly in Flight / Ship Portals!) ---
            if (ship_mode) {
                float gy = hy + 0.68f;
                mesh3d::push_cylinder(op_v, op_i, {px - 0.15f, hy + 0.34f,  0.26f}, 0.032f, 0.032f, 0.36f, { 0.32f, 0, 0}, 8, mango_col, toon_mat);
                mesh3d::push_cylinder(op_v, op_i, {px - 0.15f, hy + 0.34f, -0.26f}, 0.032f, 0.032f, 0.36f, {-0.32f, 0, 0}, 8, mango_col, toon_mat);
                mesh3d::push_wing_foil(op_v, op_i, {px - 0.05f, gy,  0.04f}, 0.88f, 0.42f,  1.25f, -0.22f, 0.08f, { 0.18f, 0, kart_pitch}, trim_col, toon_mat);
                mesh3d::push_wing_foil(op_v, op_i, {px - 0.05f, gy, -0.04f}, 0.88f, 0.42f, -1.25f, -0.22f, 0.08f, {-0.18f, 0, kart_pitch}, kart_col, toon_mat);
            }

            // === RADIANT CANDY-STARLIGHT VOLUMETRIC GPU NITRO BOOST VFX (ZERO dark/muddy spray!) ===
            if (b_int > 0.02f) {
                float flicker = 0.92f + 0.16f * std::sin(elapsed * 58.0f);
                float flame_len = (1.70f + 1.45f * b_int) * flicker;
                float flame_rad = (0.20f + 0.11f * b_int);
                // Analogous luminous Candy-Starlight Fire: Pure Pearl Core -> Sunny Honey-Gold -> Juicy Sakura-Strawberry Pink!
                // (ZERO complementary cyan+orange linear mud — mathematically impossible to look like black smoke!)
                Vec4f jet_col_gold = {1.00f, 0.90f, 0.38f, std::min(0.92f, 0.48f + 0.48f * b_int)};
                Vec4f jet_col_pink = {1.00f, 0.56f, 0.84f, std::min(0.92f, 0.48f + 0.48f * b_int)};
                Vec4f jet_shape    = {6.0f, 0.0f, 0.0f, 0.0f}; // Shape 6 = Luminous Honey-Gold -> Sakura-Pink Turbulent Fire!

                // 1) TWIN ROARING CANDY-STARLIGHT TURBULENT JET PLUMES (left sakura-gold, right honey-gold, pure pearl cores!)
                for (float sz : {-0.24f, 0.24f}) {
                    float ex = px - 0.76f * sx_sq;
                    float ey = ky + 0.03f;
                    float o_r[7] = {flame_rad * 0.48f, flame_rad * 0.98f, flame_rad * 1.08f, flame_rad * 0.88f, flame_rad * 0.56f, flame_rad * 0.24f, 0.01f};
                    float o_y[7] = {0.0f, flame_len * 0.12f, flame_len * 0.28f, flame_len * 0.48f, flame_len * 0.70f, flame_len * 0.88f, flame_len};
                    mesh3d::push_lathe(fx_v, fx_i, {ex, ey, sz}, o_r, o_y, 7,
                                       {0.0f, 0.0f, 1.5708f + kart_pitch * 0.4f}, 18, (sz < 0.0f) ? jet_col_pink : jet_col_gold, jet_shape);
                    // Pure creamy pearl-white supersonic core inside the exhaust!
                    float i_r[5] = {flame_rad * 0.32f, flame_rad * 0.60f, flame_rad * 0.46f, flame_rad * 0.18f, 0.01f};
                    float i_y[5] = {0.0f, flame_len * 0.14f, flame_len * 0.34f, flame_len * 0.52f, flame_len * 0.64f};
                    mesh3d::push_lathe(fx_v, fx_i, {ex + 0.04f, ey, sz}, i_r, i_y, 5,
                                       {0.0f, 0.0f, 1.5708f + kart_pitch * 0.4f}, 12, {1.00f, 0.99f, 0.96f, 0.90f * b_int}, {6.0f, 0.0f, 0.0f, 0.0f});
                }

                // 2) DELICATE IRIDESCENT PEARL-PASTEL MACH VAPOR SHROUD (Shape 8: crystal clear center, airy sunlit rim!)
                if (b_int > 0.32f) {
                    float vapor_a = std::clamp((b_int - 0.32f) * 0.58f, 0.0f, 0.34f);
                    float v_r[5] = {1.12f, 0.88f, 0.54f, 0.22f, 0.02f};
                    float v_y[5] = {-0.55f, 0.05f, 0.58f, 0.98f, 1.28f};
                    mesh3d::push_lathe(fx_v, fx_i, {px + 0.38f, ky + 0.18f, 0.0f}, v_r, v_y, 5,
                                       {0.0f, 0.0f, -1.5708f + kart_pitch * 0.35f}, 20, {0.92f, 0.97f, 1.00f, vapor_a}, {8.0f, 0.0f, 0.0f, 0.0f});
                }
            }
            // Invulnerability Rainbow Star Halo (Shape 8 Fresnel vapor ring!)
            if (invuln_timer > 0.0f && (static_cast<int>(invuln_timer * 14.0f) % 2 == 0)) {
                mesh3d::push_torus(fx_v, fx_i, {px, py + 0.12f, 0.0f}, 1.05f, 0.065f, {elapsed * 4.5f, elapsed * 3.0f, 0.0f}, 22, 6, {1.0f, 0.55f, 0.80f, 0.55f}, {8.0f, 0.0f, 0.0f, 0.0f});
            }
            // Mint Candy Soap-Bubble Shield around Mochi-Kart (Shape 8 translucent soap bubble!)
            if (has_shield) {
                mesh3d::push_ellipsoid(fx_v, fx_i, {px, py + 0.16f, 0.0f}, {1.12f, 0.96f, 0.96f}, {0, elapsed * 1.2f, 0}, 20, 14, {0.25f, 0.96f, 0.80f, 0.42f}, {8.0f, 0.0f, 0.0f, 0.0f});
            }
            if (magnet_timer > 0.0f) {
                float mr = 1.14f + std::sin(elapsed * 12.0f) * 0.10f;
                mesh3d::push_torus(fx_v, fx_i, {px, py + 0.10f, 0.0f}, mr, 0.048f, {1.5708f, elapsed * 5.0f, 0.0f}, 22, 6, {0.82f, 0.38f, 1.0f, 0.48f}, {8.0f, 0.0f, 0.0f, 0.0f});
            }
        }

        // 5. Giant Crowned Nintendo Candy Boss — "KING GUMMY-BOT" (Lv.17 & Lv.18!)
        if (m.has_boss && boss_hp > 0) {
            float bx = px + 14.2f;
            float by = 2.75f + std::sin(elapsed * 2.1f) * 0.72f;
            // Glossy royal-berry plump spherical king body!
            mesh3d::push_ellipsoid(op_v, op_i, {bx, by, 0.0f}, {1.38f, 1.38f, 1.38f}, {0, elapsed * 0.55f, 0}, 22, 14, berry_col, toon_mat);
            // Chunky 3D Golden Cartoon Crown sitting right on top of his head!
            mesh3d::push_torus(op_v, op_i, {bx, by + 1.38f, 0.0f}, 0.82f, 0.16f, {0, elapsed * 0.8f, 0}, 20, 8, mango_col, gold_em);
            for (int c = 0; c < 5; ++c) {
                float ca = static_cast<float>(c) * (6.28318f / 5.0f) + elapsed * 0.8f;
                mesh3d::push_cylinder(op_v, op_i, {bx + std::cos(ca) * 0.78f, by + 1.78f, std::sin(ca) * 0.78f},
                                      0.20f, 0.03f, 0.36f, {0, 0, 0}, 8, mango_col, gold_em);
                mesh3d::push_ellipsoid(op_v, op_i, {bx + std::cos(ca) * 0.78f, by + 2.14f, std::sin(ca) * 0.78f},
                                       {0.11f, 0.11f, 0.11f}, {0,0,0}, 8, 5, coral_col, coral_em);
            }
            // 6 Macaron-Colored Rotating Bumper Shields around King Gummy-Bot!
            const Vec4f mac_c[6] = {coral_col, mango_col, mint_col, sky_col, peach_col, cream_col};
            for (int p = 0; p < 6; ++p) {
                float a = static_cast<float>(p) * (6.28318f / 6.0f) + elapsed * 0.65f;
                mesh3d::push_beveled_box(op_v, op_i, {bx + std::cos(a) * 1.48f, by, std::sin(a) * 1.48f},
                                         {0.24f, 0.78f, 0.44f}, 0.10f, {0.0f, -a, 0.12f}, mac_c[p], toon_mat);
            }
            // Big Expressive Glossy Cyclops Visor Eye facing player (-X)!
            mesh3d::push_torus(op_v, op_i, {bx - 1.28f, by, 0.0f}, 0.76f, 0.14f, {0.0f, 0.0f, 1.5708f}, 24, 8, cream_col, toon_mat);
            mesh3d::push_ellipsoid(op_v, op_i, {bx - 1.24f, by, 0.0f}, {0.30f, 0.56f, 0.56f}, {0,0,0}, 16, 10, snow_col, toon_mat);
            mesh3d::push_ellipsoid(op_v, op_i, {bx - 1.46f, by, 0.0f}, {0.14f, 0.34f, 0.34f}, {0,0,0}, 14, 8, coral_col, coral_em);
            // Giant Golden & Mint Musical Halo Rings pulsing with the beat!
            mesh3d::push_torus(op_v, op_i, {bx, by, 0.0f}, 2.20f + beat_pulse * 0.14f, 0.14f, {elapsed * 1.1f, 0.25f, 1.5708f}, 30, 8, mint_col, toon_mat);
            mesh3d::push_torus(op_v, op_i, {bx, by, 0.0f}, 2.58f + beat_pulse * 0.18f, 0.09f, {-elapsed * 0.85f, -0.35f, 1.5708f}, 30, 8, mango_col, gold_em);
            // Twin Floating Candy Toy-Cannon Pods!
            for (float side : {-1.0f, 1.0f}) {
                float py_pod = by + std::cos(elapsed * 2.6f + side) * 0.34f;
                float pz_pod = side * 2.65f;
                mesh3d::push_beveled_box(op_v, op_i, {bx - 0.35f, py_pod, pz_pod}, {0.68f, 0.42f, 0.40f}, 0.14f, {0,0,0}, cream_col, toon_mat);
                mesh3d::push_wing_foil(op_v, op_i, {bx - 0.15f, py_pod, pz_pod + side * 0.32f}, 1.05f, 0.34f, side * 0.90f, -0.25f, 0.12f,
                                       {side * 0.24f, 0, 0}, coral_col, toon_mat);
                mesh3d::push_cylinder(op_v, op_i, {bx - 1.35f, py_pod, pz_pod}, 0.20f, 0.15f, 0.65f, {0, 0, 1.5708f}, 12, sky_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {bx - 2.02f, py_pod, pz_pod}, 0.20f, 0.055f, {0, 0, 1.5708f}, 14, 6, mango_col, gold_em);
            }
        }

        // 6. Translucent Fresnel Mach Vapor Rings (Shape 8) + Continuous Silky 3D Speed Ribbons (Shape 7) + Soft Glowing Sparks (Shape 9)
        for (const auto& sr : shock_rings) {
            float al = std::clamp(sr.life / std::max(sr.max_life, 0.01f), 0.0f, 1.0f);
            Vec3f ring_rot = sr.vertical ? Vec3f{0.0f, 0.0f, 1.5708f} : Vec3f{0.0f, 0.0f, 0.0f};
            // Delicate wispy aerodynamic shock condensation (NEVER solid plastic hoops!)
            float tube_r = (sr.vertical ? 0.095f : 0.055f) * (0.45f + 0.55f * al);
            mesh3d::push_torus(fx_v, fx_i, {sr.x, sr.y, sr.z}, sr.r, tube_r, ring_rot, 24, 6,
                               {sr.cr, sr.cg, sr.cb, al * (sr.vertical ? 0.42f : 0.48f)}, {8.0f, 0.0f, 0.0f, 0.0f});
        }
        for (const auto& d : phys.debris) {
            mesh3d::push_beveled_box(op_v, op_i, {d.x, d.y, d.z}, {d.size, d.size * 0.65f, d.size * 0.85f}, d.size * 0.25f, {0.4f, 0.7f, 0.2f},
                                     {d.r, d.g, d.b, 0.18f}, toon_mat);
        }

        // TRUE CONTINUOUS TRIANGLE-STRIP 3D AERODYNAMIC SPEED RIBBONS (Shape 7: silky Mario-Kart slipstreams!)
        const float b_trail = boost_intensity();
        auto push_ribbon_strip = [&](float z_off, float y_off, float half_w, Vec4f rcol, bool vertical_strip) {
            if (trail.size() < 3) return;
            uint32_t base = static_cast<uint32_t>(fx_v.size());
            const size_t n = trail.size();
            for (size_t i = 0; i < n; ++i) {
                float u = static_cast<float>(i) / static_cast<float>(n - 1);
                float hw = half_w * (0.15f + 0.85f * u);
                Vec3f p = {trail[i].x - 0.70f, trail[i].y + y_off, z_off};
                Vec3f off = vertical_strip ? Vec3f{0.0f, hw, 0.0f} : Vec3f{0.0f, 0.0f, hw};
                Vec3f nrm = vertical_strip ? Vec3f{0.0f, 0.0f, 1.0f} : Vec3f{0.0f, 1.0f, 0.0f};
                Vertex3D v0{}, v1{};
                v0.pos[0] = p.x - off.x; v0.pos[1] = p.y - off.y; v0.pos[2] = p.z - off.z;
                v1.pos[0] = p.x + off.x; v1.pos[1] = p.y + off.y; v1.pos[2] = p.z + off.z;
                v0.normal[0] = v1.normal[0] = nrm.x; v0.normal[1] = v1.normal[1] = nrm.y; v0.normal[2] = v1.normal[2] = nrm.z;
                v0.uv[0] = u; v0.uv[1] = 0.0f;
                v1.uv[0] = u; v1.uv[1] = 1.0f;
                v0.color[0] = v1.color[0] = rcol.x;
                v0.color[1] = v1.color[1] = rcol.y;
                v0.color[2] = v1.color[2] = rcol.z;
                v0.color[3] = v1.color[3] = rcol.w;
                v0.emission[0] = v1.emission[0] = 7.0f; // Shape 7 = Silky Continuous Speed Ribbon!
                fx_v.push_back(v0);
                fx_v.push_back(v1);
                if (i > 0) {
                    uint32_t k = base + static_cast<uint32_t>(i - 1) * 2u;
                    fx_i.push_back(k);     fx_i.push_back(k + 1); fx_i.push_back(k + 2);
                    fx_i.push_back(k + 1); fx_i.push_back(k + 3); fx_i.push_back(k + 2);
                }
            }
        };
        if (b_trail > 0.04f) {
            // Luminous Sakura-Strawberry (left) & Sunny Honey-Gold (right) twin silk ribbons + Pearl-White wingtip trails!
            // Analogous warm candy spectrum: ZERO complementary cyan+orange cancellation into muddy gray!
            Vec4f pink_rib = {1.00f, 0.56f, 0.84f, 0.72f * b_trail};
            Vec4f gold_rib = {1.00f, 0.88f, 0.38f, 0.68f * b_trail};
            Vec4f wing_rib = {1.00f, 0.99f, 1.00f, 0.46f * b_trail};
            push_ribbon_strip(-0.28f, -0.04f, 0.22f * b_trail + 0.06f, pink_rib, false);
            push_ribbon_strip(-0.28f, -0.04f, 0.17f * b_trail + 0.05f, pink_rib, true);
            push_ribbon_strip( 0.28f, -0.04f, 0.22f * b_trail + 0.06f, gold_rib, false);
            push_ribbon_strip( 0.28f, -0.04f, 0.17f * b_trail + 0.05f, gold_rib, true);
            for (float wz : {-0.54f, 0.54f}) {
                push_ribbon_strip(wz, 0.26f, 0.075f * b_trail + 0.02f, wing_rib, false);
                push_ribbon_strip(wz, 0.26f, 0.075f * b_trail + 0.02f, wing_rib, true);
            }
        } else if (double_jumped || is_high_jumping) {
            push_ribbon_strip(0.0f, -0.08f, 0.16f, {1.0f, 0.88f, 0.38f, 0.48f}, true);
            push_ribbon_strip(0.0f, -0.08f, 0.16f, {1.0f, 0.56f, 0.84f, 0.48f}, false);
        }

        // VELOCITY-ALIGNED SOFT GLOWING SPARKS & DELICATE TRANSLUCENT AIR-STREAM WISPS (Shape 9: ZERO cube edges!)
        auto push_spark_quad = [&](Vec3f pos, Vec3f dir, float half_len, float half_wid, Vec4f col) {
            float dlen = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
            Vec3f fwd = (dlen > 1e-4f) ? Vec3f{dir.x / dlen, dir.y / dlen, dir.z / dlen} : Vec3f{1.0f, 0.0f, 0.0f};
            // Emit crossed horizontal + vertical ribbon-quads so sparks & wind wisps look razor-sharp in BOTH Side & Chase cams!
            Vec3f up1 = (std::fabs(fwd.y) < 0.9f) ? Vec3f{0.0f, 1.0f, 0.0f} : Vec3f{0.0f, 0.0f, 1.0f};
            // right = cross(fwd, up1)
            Vec3f r1 = {fwd.y * up1.z - fwd.z * up1.y, fwd.z * up1.x - fwd.x * up1.z, fwd.x * up1.y - fwd.y * up1.x};
            float rl = std::sqrt(r1.x * r1.x + r1.y * r1.y + r1.z * r1.z);
            if (rl > 1e-4f) { r1.x /= rl; r1.y /= rl; r1.z /= rl; }
            Vec3f u2 = {r1.y * fwd.z - r1.z * fwd.y, r1.z * fwd.x - r1.x * fwd.z, r1.x * fwd.y - r1.y * fwd.x};

            const Vec3f axes[2] = {r1, u2};
            for (int p = 0; p < 2; ++p) {
                Vec3f s_ax = axes[p];
                Vec3f nrm = axes[1 - p];
                uint32_t base = static_cast<uint32_t>(fx_v.size());
                Vec3f corners[4] = {
                    {pos.x - fwd.x * half_len - s_ax.x * half_wid, pos.y - fwd.y * half_len - s_ax.y * half_wid, pos.z - fwd.z * half_len - s_ax.z * half_wid},
                    {pos.x + fwd.x * half_len - s_ax.x * half_wid, pos.y + fwd.y * half_len - s_ax.y * half_wid, pos.z + fwd.z * half_len - s_ax.z * half_wid},
                    {pos.x + fwd.x * half_len + s_ax.x * half_wid, pos.y + fwd.y * half_len + s_ax.y * half_wid, pos.z + fwd.z * half_len + s_ax.z * half_wid},
                    {pos.x - fwd.x * half_len + s_ax.x * half_wid, pos.y - fwd.y * half_len + s_ax.y * half_wid, pos.z - fwd.z * half_len + s_ax.z * half_wid}
                };
                const float uvs[4][2] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
                for (int c = 0; c < 4; ++c) {
                    Vertex3D vx{};
                    vx.pos[0] = corners[c].x; vx.pos[1] = corners[c].y; vx.pos[2] = corners[c].z;
                    vx.normal[0] = nrm.x; vx.normal[1] = nrm.y; vx.normal[2] = nrm.z;
                    vx.uv[0] = uvs[c][0]; vx.uv[1] = uvs[c][1];
                    vx.color[0] = col.x; vx.color[1] = col.y; vx.color[2] = col.z; vx.color[3] = col.w;
                    vx.emission[0] = 9.0f; // Shape 9 = Soft Glowing Spark / Wind-Wisp Sprite!
                    fx_v.push_back(vx);
                }
                fx_i.push_back(base);     fx_i.push_back(base + 1); fx_i.push_back(base + 2);
                fx_i.push_back(base);     fx_i.push_back(base + 2); fx_i.push_back(base + 3);
            }
        };
        for (const auto& pt : particles) {
            float al = std::clamp(pt.life / std::max(pt.max_life, 0.01f), 0.0f, 1.0f);
            float sz = pt.size * (0.45f + 0.55f * al);
            bool is_wind = (std::fabs(pt.vx) > 20.0f && std::fabs(pt.grav) < 0.1f);
            if (is_wind) {
                // Whisper-thin translucent aerodynamic white-cyan wind wisp (NOT a yellow plastic ruler!)
                push_spark_quad({pt.x, pt.y, pt.z}, {pt.vx, pt.vy, pt.vz}, sz * 22.0f, sz * 0.55f,
                                {0.92f, 0.98f, 1.00f, al * 0.34f});
            } else {
                // Crisp velocity-stretched fiery spark / candy glitter streak!
                float vmag = std::sqrt(pt.vx * pt.vx + pt.vy * pt.vy + pt.vz * pt.vz);
                float hlen = sz * (1.25f + std::min(vmag * 0.16f, 3.8f));
                push_spark_quad({pt.x, pt.y, pt.z}, {pt.vx, pt.vy, pt.vz}, hlen, sz * 0.95f,
                                {pt.r, pt.g, pt.b, al * 0.90f});
            }
        }

        // 7. Smooth Spring-Blended Dual 3D Cinema Camera + Mario-Kart Boost Pull-Back Kick & Micro-Rumble!
        float blend = std::clamp(cam_chase_blend.value, 0.0f, 1.0f);
        float cy = cam_y_spring.value;
        float beat_zoom = beat_pulse * 0.26f;
        float b_kick = std::clamp(boost_fov_spring.value, 0.0f, 1.2f);
        float sh_x = (shake > 0.005f) ? (std::sin(elapsed * 145.0f) * shake * 0.24f) : 0.0f;
        float sh_y = (shake > 0.005f) ? (std::cos(elapsed * 172.0f) * shake * 0.22f) : 0.0f;
        float turbo_rumble = (b_trail > 0.05f) ? (std::sin(elapsed * 95.0f) * 0.045f * b_trail) : 0.0f;
        // During Boost: Side cam lags slightly left & widens so the kart rockets across the screen; Chase cam pulls back for 200cc speed sensation!
        Vec3f side_eye{px + 2.3f - b_kick * 1.15f + sh_x, 3.10f + cy * 0.24f + sh_y + turbo_rumble, 12.6f - beat_zoom + b_kick * 0.75f};
        Vec3f side_tgt{px + 3.1f + b_kick * 1.25f, 1.68f + cy * 0.24f + sh_y * 0.4f, 0.0f};
        Vec3f chase_eye{px - 6.8f - b_kick * 1.45f + beat_zoom * 0.6f, 2.95f + cy * 0.42f + sh_y + turbo_rumble, 0.95f + sh_x * 0.5f};
        Vec3f chase_tgt{px + 10.5f + b_kick * 2.5f, 1.75f + cy * 0.30f, 0.0f};
        out_eye = {
            side_eye.x + (chase_eye.x - side_eye.x) * blend,
            side_eye.y + (chase_eye.y - side_eye.y) * blend,
            side_eye.z + (chase_eye.z - side_eye.z) * blend
        };
        out_tgt = {
            side_tgt.x + (chase_tgt.x - side_tgt.x) * blend,
            side_tgt.y + (chase_tgt.y - side_tgt.y) * blend,
            side_tgt.z + (chase_tgt.z - side_tgt.z) * blend
        };
    }
};

} // namespace adrenoforge
