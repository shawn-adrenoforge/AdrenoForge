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
    bool smashed = false; // Physically shattered into flying 3D shards during Turbo Boost!
    float prev_y = 0.0f;  // Previous physics step Y for swept AABB & smooth elevator riding
};

struct NpdSmashChunk {
    float x, y, z;
    float vx, vy, vz;
    float rx, ry, rz;
    float wrx, wry, wrz;
    float r, g, b;
    float size;
    float life, max_life;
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
    bool user_cam_override = false; // Respect player's L1 camera choice across levels!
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
    float wall_bonk_timer = 0.0f;        // Physical hard-wall recoil recovery timer (0.42s)
    float wall_bonk_vx = 0.0f;           // Backward bounce velocity on flat solid block impact
    float ramp_pitch = 0.0f;             // Smooth nose-up tilt when driving up a 3D Rainbow Ramp
    static constexpr float kRampLen = 2.45f;

    // Real Jolt SliderConstraint piston for tactile mechanical recoil
    uint32_t jolt_piston_body = 0xFFFFFFFFu;

    std::string banner = "第1关 · 棉花糖晴空赛道";
    float banner_timer = 2.5f;

    enum class NpdHaptic : uint8_t {
        None = 0,
        CrystalTick    = 1, // Crisp light jewel tick
        JumpPop        = 2, // Snappy spring takeoff / double jump / pad
        LandThud       = 3, // Solid wheel touchdown
        StarPickup     = 4, // Celebratory double-beat pickup (Star / Shield / Magnet / Portal)
        BoostPurr      = 5, // Rhythmic sustained turbine pulse while boosting
        BoostIgnite    = 6, // Heavy roaring turbine launch waveform
        SmashCrunch    = 7, // Crunchy double-punch when shattering 3D obstacles / ground slam
        DamageHit      = 8, // Sharp triple-buzz warning on hit / shield break
        VictoryFanfare = 9  // Celebratory level-clear fanfare
    };

    std::vector<NpdObject> objects;
    std::vector<NpdCheckpoint> checkpoints;
    std::vector<Vec3f> trail;
    std::vector<NpdParticle> particles;
    std::vector<NpdSmashChunk> smash_chunks;
    std::vector<NpdShockRing> shock_rings;
    std::vector<NpdSfxEvent> sfx_queue;
    std::vector<uint8_t> haptic_queue;
    float boost_haptic_accum = 0.0f;

    void emit_haptic(NpdHaptic h) {
        if (h != NpdHaptic::None) haptic_queue.push_back(static_cast<uint8_t>(h));
    }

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

    void emit_smash_chunks(float x, float y, float z, float fwd_spd,
                           float r1, float g1, float b1, float r2, float g2, float b2, int count = 16) {
        for (int i = 0; i < count; ++i) {
            if (smash_chunks.size() >= 110) smash_chunks.erase(smash_chunks.begin());
            bool alt = (i & 1) != 0;
            float side = ((i % 2 == 0) ? 1.0f : -1.0f) * (2.8f + rand01() * 6.5f);
            // Blast shards FORWARD (+X) faster than the kart + UPWARD (+Y) so they explode visibly across the screen!
            float vx = fwd_spd * (1.28f + rand01() * 0.55f) + 3.5f + rand01() * 8.0f;
            float vy = 5.2f + rand01() * 8.5f;
            float sz = 0.19f + rand01() * 0.19f;
            float life = 0.78f + rand01() * 0.42f;
            smash_chunks.push_back({
                x + (rand01() - 0.5f) * 0.55f,
                std::max(0.35f, y + (rand01() - 0.5f) * 0.65f),
                z + (rand01() - 0.5f) * 0.55f,
                vx, vy, side,
                rand01() * 6.28f, rand01() * 6.28f, rand01() * 6.28f,
                (rand01() - 0.5f) * 20.0f, (rand01() - 0.5f) * 20.0f, (rand01() - 0.5f) * 20.0f,
                alt ? r2 : r1, alt ? g2 : g1, alt ? b2 : b1,
                sz, life, life
            });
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
        if (!user_cam_override) chase_camera = m.default_chase_cam;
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
        dash_max_dur = 1.55f;
        dash_cd = 0.0f;
        dash_cd_max = kids_mode ? 0.65f : 0.90f;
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
        wall_bonk_timer = 0.0f;
        wall_bonk_vx = 0.0f;
        ramp_pitch = 0.0f;
        trail.clear();
        smash_chunks.clear();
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
                o.smashed = false;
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

    // Nintendo Kishotenketsu (起·承·转·合) 18-Stage Handcrafted Set-Piece Composer!
    // Every stage opens with its OWN signature mechanic right in the first 3 seconds & develops through 4 distinct acts!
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

        const float beat_dx = speed * (60.0f / m.bpm);
        const float pup_y = kids_mode ? 2.45f : 3.25f;
        const float pace = kids_mode ? 1.12f : 1.0f;

        // === 9 HAND-CRAFTED SIGNATURE 3D SET-PIECE TEMPLATES (Returns X advance!) ===
        // SP 0: Turbo Highway — Chained Rainbow Boost Pads + optional smashable biscuit walls!
        auto sp_turbo_highway = [&](float sx, bool with_barriers) -> float {
            objects.push_back({NpdObjType::BoostPad, sx, 0.0f, 3.2f, 0.22f, 0.0f, 0.0f, 0.0f, false, sx, 0.0f});
            add_crystal_arc(sx + 2.2f, 1.15f, 1.45f, 5, 1.45f);
            if (with_barriers) {
                objects.push_back({NpdObjType::Barrier, sx + 7.2f, 0.0f, 0.6f, 2.8f, 0.0f, 0.0f, 0.0f, false, sx + 7.2f, 0.0f});
            }
            objects.push_back({NpdObjType::BoostPad, sx + 11.5f, 0.0f, 3.2f, 0.22f, 0.0f, 0.0f, 0.0f, false, sx + 11.5f, 0.0f});
            add_crystal_arc(sx + 13.8f, 1.20f, 2.55f, 5, 1.45f);
            if (with_barriers) {
                objects.push_back({NpdObjType::Barrier, sx + 18.8f, 0.0f, 0.6f, 2.8f, 0.0f, 0.0f, 0.0f, false, sx + 18.8f, 0.0f});
            }
            return 23.5f * pace;
        };

        // SP 1: Ascending Sky Staircase — Ramped 3D Rainbow Launch Block (with_ramp=true) OR Vertical Solid Block (jump required!)
        auto sp_sky_staircase = [&](float sx, bool add_pickup, bool with_ramp = true) -> float {
            objects.push_back({NpdObjType::Block, sx,        0.0f, 4.4f, 1.35f, 0.0f, 0.0f, 0.0f, with_ramp, sx, 0.0f});
            add_crystal_arc(sx + 0.6f, 2.05f, 2.65f, 3, 1.25f);
            objects.push_back({NpdObjType::MovingBlock, sx + 6.4f, 1.85f, 4.6f, 0.58f, 1.85f, 0.35f, 1.8f, false, sx + 6.4f, 0.0f});
            add_crystal_arc(sx + 7.2f, 3.15f, 3.75f, 3, 1.25f);
            objects.push_back({NpdObjType::MovingBlock, sx + 13.2f, 3.05f, 5.2f, 0.58f, 3.05f, 0.35f, 1.8f, false, sx + 13.2f, 1.57f});
            add_crystal_arc(sx + 14.0f, 4.25f, 4.65f, 4, 1.20f);
            if (add_pickup) {
                objects.push_back({NpdObjType::MagnetPickup, sx + 16.0f, 4.35f, 0.85f, 0.85f, 4.35f, 0.0f, 0.0f, false, sx + 16.0f, 0.0f});
            }
            // Lower road alternative: single gentle boost pad underneath the upper bridge!
            objects.push_back({NpdObjType::BoostPad, sx + 10.2f, 0.0f, 3.2f, 0.22f, 0.0f, 0.0f, 0.0f, false, sx + 10.2f, 0.0f});
            return 22.0f * pace;
        };

        // SP 2: Trampoline Bounce-Chain — 3 Consecutive Spring Pads bouncing across high crystal rainbows!
        auto sp_trampoline_chain = [&](float sx, bool super_pad) -> float {
            NpdObjType pt = super_pad ? NpdObjType::SuperPad : NpdObjType::Pad;
            float step = super_pad ? 8.6f : 7.4f;
            for (int k = 0; k < 3; ++k) {
                float px_k = sx + k * step;
                objects.push_back({pt, px_k, 0.0f, 1.6f, 0.35f, 0.0f, 0.0f, 0.0f, false, px_k, 0.0f});
                add_crystal_arc(px_k + 1.4f, 2.35f, super_pad ? 4.35f : 3.65f, 4, (step - 2.6f) / 3.0f);
                if (k < 2) {
                    objects.push_back({NpdObjType::Spike, px_k + step * 0.52f, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false, px_k + step * 0.52f, 0.0f});
                }
            }
            return (step * 3.0f + 4.5f) * pace;
        };

        // SP 3: Sky-Orb Chain — Tap Jump on Mid-Air Glowing Orbs onto an Elevated Crystal Platform!
        auto sp_orb_skyline = [&](float sx) -> float {
            objects.push_back({NpdObjType::Pad, sx, 0.0f, 1.6f, 0.35f, 0.0f, 0.0f, 0.0f, false, sx, 0.0f});
            objects.push_back({NpdObjType::Orb, sx + 4.6f, 3.05f, 1.4f, 1.4f, 3.05f, 0.0f, 0.0f, false, sx + 4.6f, 0.0f});
            add_crystal_arc(sx + 1.5f, 2.2f, 3.3f, 3, 1.2f);
            objects.push_back({NpdObjType::Orb, sx + 10.2f, 3.55f, 1.4f, 1.4f, 3.55f, 0.0f, 0.0f, false, sx + 10.2f, 0.0f});
            add_crystal_arc(sx + 6.4f, 3.1f, 4.1f, 3, 1.3f);
            objects.push_back({NpdObjType::Block, sx + 14.4f, 2.45f, 5.4f, 0.58f, 2.45f, 0.0f, 0.0f, false, sx + 14.4f, 0.0f});
            add_crystal_arc(sx + 15.2f, 3.5f, 4.0f, 4, 1.15f);
            return 23.0f * pace;
        };

        // SP 4: Pendulum Carnival Parade — Synchronized Twin Swinging Candy Balls!
        auto sp_pendulum_parade = [&](float sx) -> float {
            objects.push_back({NpdObjType::Pendulum, sx + 2.0f, 2.2f, 1.2f, 1.2f, 5.85f, 0.68f, 2.25f + m.stars * 0.14f, false, sx + 2.0f, 0.0f});
            add_crystal_arc(sx, 1.15f, 2.25f, 4, 1.25f);
            objects.push_back({NpdObjType::Pendulum, sx + 11.2f, 2.2f, 1.2f, 1.2f, 5.85f, 0.68f, 2.25f + m.stars * 0.14f, false, sx + 11.2f, 3.14159f});
            add_crystal_arc(sx + 9.2f, 1.15f, 2.25f, 4, 1.25f);
            return 19.0f * pace;
        };

        // SP 5: Rhythm Crusher Wave — Alternating Beat-Synced Toy-Thwomp Crushers!
        auto sp_crusher_wave = [&](float sx) -> float {
            objects.push_back({NpdObjType::Crusher, sx + 2.0f, 2.6f, 1.6f, 2.8f, 5.75f, 2.75f, m.bpm / 60.0f, false, sx + 2.0f, 0.0f});
            add_crystal_arc(sx + 0.5f, 1.15f, 2.15f, 3, 1.35f);
            objects.push_back({NpdObjType::Crusher, sx + 10.6f, 2.6f, 1.6f, 2.8f, 5.75f, 2.75f, m.bpm / 60.0f, false, sx + 10.6f, 3.14159f});
            add_crystal_arc(sx + 9.0f, 1.15f, 2.15f, 3, 1.35f);
            return 18.5f * pace;
        };

        // SP 6: Gliding Maglev Elevator Sky-Bridge — Vertical Moving Platforms + Hover Bee!
        auto sp_elevator_sky = [&](float sx) -> float {
            objects.push_back({NpdObjType::MovingBlock, sx, 1.88f, 4.8f, 0.58f, 1.88f, 0.50f, 2.0f + m.stars * 0.10f, false, sx, 0.0f});
            add_crystal_arc(sx + 0.7f, 2.95f, 3.65f, 4, 1.10f);
            objects.push_back({NpdObjType::PatrolDrone, sx + 8.5f, 2.55f, 1.2f, 0.8f, 2.55f, kids_mode ? 0.68f : 0.95f, 2.4f, false, sx + 8.5f, 1.2f});
            objects.push_back({NpdObjType::MovingBlock, sx + 11.4f, 2.25f, 4.8f, 0.58f, 2.25f, 0.62f, 2.1f + m.stars * 0.10f, false, sx + 11.4f, 3.14159f});
            add_crystal_arc(sx + 12.1f, 3.35f, 4.10f, 4, 1.10f);
            return 20.5f * pace;
        };

        // SP 7: Cone & Hover-Cone Slalom — Classic Rhythmic Short/High Jump Hurdles!
        auto sp_cone_slalom = [&](float sx) -> float {
            objects.push_back({NpdObjType::Spike, sx, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false, sx, 0.0f});
            add_crystal_arc(sx - 1.4f, 1.35f, 2.55f, 3, 1.35f);
            objects.push_back({NpdObjType::HoverSpike, sx + 8.4f, 0.0f, 1.0f, 1.35f, 0.0f, 1.55f, 2.0f + m.stars * 0.12f, false, sx + 8.4f, 0.5f});
            add_crystal_arc(sx + 6.8f, 1.45f, 2.85f, 4, 1.25f);
            return 16.5f * pace;
        };

        // SP 8: Pinwheel Saw / Laser Rhythm Gate Showcase!
        auto sp_pinwheel_gauntlet = [&](float sx, bool laser) -> float {
            if (laser && m.has_laser_gate) {
                objects.push_back({NpdObjType::LaserGate, sx + 1.0f, 0.0f, 0.6f, 2.8f, 0.0f, 0.0f, m.bpm / 60.0f, false, sx + 1.0f, 0.0f});
                objects.push_back({NpdObjType::BoostPad, sx + 5.8f, 0.0f, 3.2f, 0.22f, 0.0f, 0.0f, 0.0f, false, sx + 5.8f, 0.0f});
                objects.push_back({NpdObjType::LaserGate, sx + 11.8f, 0.0f, 0.6f, 2.8f, 0.0f, 0.0f, m.bpm / 60.0f, false, sx + 11.8f, 1.57f});
                add_crystal_arc(sx + 6.5f, 1.35f, 2.65f, 4, 1.35f);
                return 17.5f * pace;
            }
            objects.push_back({NpdObjType::Saw, sx + 2.0f, 1.45f, 2.0f, 2.0f, 1.45f, 0.65f, 2.4f + m.stars * 0.12f, false, sx + 2.0f, 0.0f});
            add_crystal_arc(sx + 0.4f, 2.45f, 3.75f, 4, 1.25f);
            objects.push_back({NpdObjType::Saw, sx + 10.5f, 3.45f, 2.0f, 2.0f, 3.45f, 0.55f, 2.4f + m.stars * 0.12f, true, sx + 10.5f, 2.2f});
            add_crystal_arc(sx + 8.8f, 1.15f, 1.55f, 4, 1.25f);
            return 18.0f * pace;
        };

        // 1. Place Auto Rainbow Relay Checkpoints (5 dense flags for zero-frustration play!)
        const float relay_fracs[5] = { 0.18f, 0.36f, 0.54f, 0.72f, 0.86f };
        for (float rf : relay_fracs) {
            float rx = course_len * rf - beat_dx * 1.5f;
            objects.push_back({NpdObjType::RelayGate, rx, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, rx, 0.0f});
        }

        // 2. Place 3 Reachable Gold Stars across 28%, 58%, 88% with crystal jump-guide arcs!
        const float shard_xs[3] = { course_len * 0.28f, course_len * 0.58f, course_len * 0.88f };
        const float shard_y = kids_mode ? 2.25f : 3.25f;
        for (int s = 0; s < 3; ++s) {
            objects.push_back({NpdObjType::Shard, shard_xs[s], shard_y, 0.9f, 0.9f, shard_y, 0.0f, 0.0f, false, shard_xs[s], static_cast<float>(s)});
            add_crystal_arc(shard_xs[s] - 2.4f, 1.20f, shard_y - 0.15f, 3, 1.15f);
        }

        // 3. PER-LEVEL SIGNATURE FORM-SHIFT ZONES (Lv.7/8/9 launch Hang-Glider EARLY; Lv.10/11 flip Gravity EARLY!)
        struct Zone { float a; float b; bool ship; };
        std::vector<Zone> zones;
        if (m.id == 7 || m.id == 8) {
            // Ch.3 Hang-Glider Showcase: Immediate Glider Flight right in Act 1 + Second Glider Run in Act 3!
            zones.push_back({22.0f, course_len * 0.34f, true});
            zones.push_back({course_len * 0.58f, course_len * 0.80f, true});
        } else if (m.id == 9) {
            zones.push_back({course_len * 0.24f, course_len * 0.48f, true});
            zones.push_back({course_len * 0.66f, course_len * 0.84f, true});
        } else if (m.id == 10) {
            // Ch.4 Upside-Down Ice Cream: Immediate Anti-Grav Ceiling Run right in Act 1 + Act 3!
            zones.push_back({22.0f, course_len * 0.34f, false});
            zones.push_back({course_len * 0.56f, course_len * 0.78f, false});
        } else if (m.id == 11) {
            // Mirror City: 3x Rapid Floor <-> Ceiling Mirror Flips!
            zones.push_back({24.0f, course_len * 0.26f, false});
            zones.push_back({course_len * 0.42f, course_len * 0.60f, false});
            zones.push_back({course_len * 0.74f, course_len * 0.88f, false});
        } else if (m.has_ship && m.has_grav) {
            zones.push_back({course_len * 0.26f, course_len * 0.46f, true});
            zones.push_back({course_len * 0.58f, course_len * 0.76f, false});
        } else if (m.has_ship) {
            zones.push_back({course_len * 0.34f, course_len * 0.60f, true});
        } else if (m.has_grav) {
            zones.push_back({course_len * 0.34f, course_len * 0.60f, false});
        }

        for (const auto& z : zones) {
            objects.push_back({z.ship ? NpdObjType::PortalShip : NpdObjType::PortalGrav, z.a, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, z.a, 0.0f});
            objects.push_back({z.ship ? NpdObjType::PortalCube : NpdObjType::PortalGravNorm, z.b, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, z.b, 0.0f});
        }

        auto near_portal = [&](float tx) -> bool {
            for (const auto& z : zones) {
                if (std::fabs(tx - z.a) < 7.5f || std::fabs(tx - z.b) < 7.5f) return true;
            }
            return false;
        };
        auto zone_at = [&](float tx) -> int { // 0=normal, 1=ship, 2=grav
            for (const auto& z : zones) {
                if (tx > z.a + 3.0f && tx < z.b - 3.0f) return z.ship ? 1 : 2;
            }
            return 0;
        };

        // 4. DISTINCT PER-LEVEL OPENING SHOWCASE (x = 12m..40m — NO MORE COPY-PASTE LV.1..18!)
        float x = 12.5f;
        switch (m.id) {
            case 1: // 棉花糖晴空赛道: Welcome Boost + Sky Staircase!
                x += sp_turbo_highway(x, false);
                x += sp_sky_staircase(x, false);
                break;
            case 2: // 彩虹跳跳糖大桥: Immediate 3-Pad Trampoline Bounce Bridge!
                x += sp_trampoline_chain(x, false);
                x += sp_sky_staircase(x, true);
                break;
            case 3: // 脆皮饼干冲刺道: Immediate Boost-Smash through Biscuit Barriers!
                x += sp_turbo_highway(x, true);
                x += sp_cone_slalom(x);
                break;
            case 4: // 芒果布丁摩天轮: Sunset Ferris Wheel Elevators + Mid-Air Sky-Orbs!
                x += sp_elevator_sky(x);
                x += sp_orb_skyline(x);
                break;
            case 5: // 草莓奶昔云端弯: Super-Trampoline High/Low Dual-Deck Skyway!
                x += sp_trampoline_chain(x, true);
                x += sp_sky_staircase(x, true);
                break;
            case 6: // 糖果海港嘉年华: Carnival Twin Pendulums + Rhythm Crushers!
                x += sp_pendulum_parade(x);
                x += sp_crusher_wave(x);
                break;
            case 7: // 星光滑翔大冒险: Boost into Immediate Hang-Glider Cloud Canyon (Portal at 22m)!
            case 8: // 旋转棒棒糖乐园: Boost into Immediate Glider + Spinning Pinwheels!
                objects.push_back({NpdObjType::BoostPad, x, 0.0f, 3.2f, 0.22f, 0.0f, 0.0f, 0.0f, false, x, 0.0f});
                add_crystal_arc(x + 2.0f, 1.4f, 2.5f, 4, 1.3f);
                x = 27.5f;
                break;
            case 9: // 泡泡糖飞行赛道: Biscuit Smash into Flight!
                x += sp_turbo_highway(x, true);
                x += sp_pinwheel_gauntlet(x, false);
                break;
            case 10: // 奇幻倒立冰淇淋: Boost into Immediate Anti-Grav Crystal Ceiling (Portal at 22m)!
            case 11: // 梦幻水晶镜子城: Mirror Flips right from start!
                objects.push_back({NpdObjType::BoostPad, x, 0.0f, 3.2f, 0.22f, 0.0f, 0.0f, 0.0f, false, x, 0.0f});
                add_crystal_arc(x + 2.0f, 1.3f, 2.3f, 4, 1.3f);
                x = 27.5f;
                break;
            case 12: // 缤纷糖果大派对: 3D Chase Cam Ice Crystal Fiesta!
                x += sp_turbo_highway(x, true);
                x += sp_elevator_sky(x);
                break;
            case 13: // 星星连跳彩虹谷: Starlight Galaxy Sky-Orb & Trampoline Valley!
                x += sp_orb_skyline(x);
                x += sp_trampoline_chain(x, true);
                break;
            case 14: // 云朵滑翔奇遇记: Starlight Elevators -> Cosmic Glider!
                x += sp_elevator_sky(x);
                x += sp_pinwheel_gauntlet(x, false);
                break;
            case 15: // 闪电柠檬汽水湾: 3D Chase Turbo Highway + Rhythm Laser Gates!
                x += sp_turbo_highway(x, true);
                x += sp_pinwheel_gauntlet(x, true);
                break;
            case 16: // 冰雪薄荷甜甜圈: Rainbow Castle Grand Staircase + Turbo!
                x += sp_sky_staircase(x, true);
                x += sp_turbo_highway(x, true);
                break;
            default: // Lv.17 & 18: Rainbow Castle King Gummy-Bot Boss Parade!
                x += sp_turbo_highway(x, true);
                objects.push_back({NpdObjType::BossNode, x + 2.0f, 1.2f, 0.8f, 2.6f, 1.2f, 0.0f, 0.0f, false, x + 2.0f, 0.0f});
                x += 12.0f;
                break;
        }

        // 5. PER-LEVEL SIGNATURE SET-PIECE PLAYLISTS FOR ACTS 2, 3, 4 (Kishotenketsu Development -> Twist -> Finale!)
        // Codes: 0=Turbo, 1=Staircase, 2=Trampoline, 3=OrbSky, 4=Pendulum, 5=Crusher, 6=Elevator, 7=ConeSlalom, 8=Pinwheel/Laser
        static constexpr int kLevelPlaylist[18][6] = {
            {1, 7, 6, 0, 1, 2}, // Lv.01 Candy Welcome: Sky Staircase, Slalom, Gentle Elevators, Turbo, Trampoline
            {2, 1, 2, 0, 2, 1}, // Lv.02 Trampoline Bridge: Heavy Bounce Chains!
            {0, 7, 0, 5, 0, 1}, // Lv.03 Biscuit Smash: Turbo-Barrier Chains!
            {6, 3, 1, 6, 3, 0}, // Lv.04 Ferris Wheel: Elevators & Mid-Air Orbs!
            {2, 1, 3, 2, 6, 0}, // Lv.05 Dual-Deck Skyway: Super-Trampolines & High Bridges!
            {4, 5, 6, 4, 0, 5}, // Lv.06 Harbor Carnival: Pendulums & Rhythm Crushers!
            {1, 0, 6, 2, 3, 0}, // Lv.07 Glider Adventure (ground bridges between glider canyons)
            {8, 4, 0, 8, 6, 0}, // Lv.08 Pinwheel Park: Saws & Pendulums!
            {0, 8, 3, 1, 0, 8}, // Lv.09 Bubblegum Relay: Smash + Saws + Orbs!
            {6, 2, 1, 0, 3, 0}, // Lv.10 Upside-Down Ice (ground bridges between ceiling zones)
            {0, 1, 4, 0, 2, 0}, // Lv.11 Mirror City: Crisp bursts between rapid gravity flips!
            {0, 5, 6, 8, 2, 0}, // Lv.12 3D Chase Crystal Fiesta!
            {3, 2, 3, 1, 2, 0}, // Lv.13 Starlight Orb Valley: Sky-Hopping!
            {6, 3, 8, 0, 4, 0}, // Lv.14 Cosmic Glider Odyssey!
            {0, 8, 0, 5, 8, 0}, // Lv.15 3D Chase Lemon-Bolt Highway: Turbo + Lasers!
            {1, 0, 2, 3, 8, 0}, // Lv.16 Rainbow Prism Sky-Castle!
            {0, 4, 8, 5, 0, 2}, // Lv.17 King Gummy-Bot Parade!
            {0, 3, 8, 2, 5, 0}  // Lv.18 Grand Rainbow Crown Finale!
        };

        int boss_nodes_placed = (m.has_boss && m.id >= 17) ? 1 : 0;
        int sp_step = 0;
        while (x < course_len - 22.0f) {
            if (near_portal(x)) {
                x += 7.5f;
                continue;
            }
            int ztype = zone_at(x);
            float r = next_r();
            sp_step++;

            // Generous periodic Shield / Star-Magnet pickups so kids feel empowered!
            if ((sp_step % 4) == 2 && ztype == 0) {
                bool is_shield = ((sp_step % 8) == 2);
                objects.push_back({is_shield ? NpdObjType::ShieldPickup : NpdObjType::MagnetPickup,
                                   x - 1.5f, pup_y, 0.85f, 0.85f, pup_y, 0.0f, 0.0f, false, x - 1.5f, 0.0f});
            }

            if (ztype == 1) {
                // HANG-GLIDER SKY CANYON: Wide airy sky-slalom with crystal rings & floating pinwheels!
                bool ceil_mount = ((sp_step & 1) == 0);
                float sy = ceil_mount ? 3.75f : 1.25f;
                float amp = m.has_moving_saw ? 0.72f : 0.36f;
                objects.push_back({NpdObjType::Saw, x, sy, 2.0f, 2.0f, sy, amp, 2.2f + m.stars * 0.12f, ceil_mount, x, r * 6.28f});
                add_crystal_arc(x - 1.5f, ceil_mount ? 1.55f : 3.45f, ceil_mount ? 1.85f : 3.95f, 4, 1.35f);
                if (m.has_barrier && (sp_step % 3) == 0) {
                    objects.push_back({NpdObjType::Barrier, x + 5.5f, 1.25f, 0.6f, 2.5f, 1.25f, 0.0f, 0.0f, false, x + 5.5f, 0.0f});
                }
                x += 11.5f * pace;
            } else if (ztype == 2) {
                // ANTI-GRAVITY CEILING RUN: Upside-down ice cones, sky bees & crystal arcs!
                objects.push_back({NpdObjType::SpikeTop, x, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false, x, 0.0f});
                add_crystal_arc(x - 1.4f, 3.0f, 2.0f, 4, 1.30f);
                if ((sp_step & 1) == 0) {
                    objects.push_back({NpdObjType::PatrolDrone, x + 5.6f, 2.45f, 1.2f, 0.8f, 2.45f, kids_mode ? 0.68f : 0.95f, 2.4f, false, x + 5.6f, r * 6.28f});
                }
                x += 11.0f * pace;
            } else {
                // Act 4 Finale Climax (last 18% of course): Always deliver a thrilling Turbo-Boost Victory Sprint!
                if (x > course_len * 0.82f) {
                    x += sp_turbo_highway(x, m.has_barrier);
                    continue;
                }
                if (m.has_boss && boss_nodes_placed < boss_max_hp &&
                    x > course_len * (0.18f + boss_nodes_placed * 0.11f)) {
                    objects.push_back({NpdObjType::BoostPad, x - 3.5f, 0.0f, 3.2f, 0.22f, 0.0f, 0.0f, 0.0f, false, x - 3.5f, 0.0f});
                    objects.push_back({NpdObjType::BossNode, x + 3.5f, 1.2f, 0.8f, 2.6f, 1.2f, 0.0f, 0.0f, false, x + 3.5f, 0.0f});
                    boss_nodes_placed++;
                    x += 13.5f * pace;
                    continue;
                }
                int code = kLevelPlaylist[std::clamp(m.id - 1, 0, 17)][sp_step % 6];
                switch (code) {
                    case 0: x += sp_turbo_highway(x, m.has_barrier); break;
                    case 1: x += sp_sky_staircase(x, (sp_step % 3) == 0, (sp_step % 2) == 0); break;
                    case 2: x += sp_trampoline_chain(x, m.has_slam_pad); break;
                    case 3: x += sp_orb_skyline(x); break;
                    case 4: x += sp_pendulum_parade(x); break;
                    case 5: x += sp_crusher_wave(x); break;
                    case 6: x += sp_elevator_sky(x); break;
                    case 7: x += sp_cone_slalom(x); break;
                    default: x += sp_pinwheel_gauntlet(x, m.has_laser_gate); break;
                }
            }
        }
    }

    void trigger_dash(Physics3DWorld* phys, bool from_pad = false) {
        if (dead) return;
        if (!from_pad && (dash_cd > 0.0f || dash_timer > 0.0f)) return;
        bool on_beat = from_pad || is_on_beat();
        float new_dur = from_pad ? 1.75f : (on_beat ? 1.85f : 1.55f);
        // Chaining Rainbow Boost Pads extends the super-speed rush up to 2.05s!
        if (from_pad && dash_timer > 0.0f) {
            dash_timer = std::min(2.05f, std::max(dash_timer + 0.85f, new_dur));
            dash_max_dur = std::max(dash_max_dur, dash_timer);
        } else {
            dash_max_dur = new_dur;
            dash_timer = dash_max_dur;
        }
        dash_cd_max = kids_mode ? 0.65f : 0.90f;
        dash_cd = from_pad ? 0.0f : dash_cd_max;
        boost_flash = 0.16f;
        boost_ring_accum = 0.0f;
        boost_haptic_accum = -0.22f; // Let the 515ms ignition surge finish before sustained engine purrs begin
        hitstop_timer = 0.022f; // Crisp ignition punch before launch
        shake = kids_mode ? 0.12f : 0.18f;
        kart_wheelie_spring.velocity += 5.4f;  // Natural Mario-Kart front-wheel lift!
        squash_spring.velocity -= 4.4f;        // Coiled rear-suspension squat -> rebound!
        driver_lean_spring.velocity -= 6.8f;   // Mochi-Bot jolted back into seat by G-force!
        pvy = std::max(pvy, 0.0f);
        slamming = false;
        air_jumps_left = 1;
        sfx_queue.push_back({"sfx_dash", 0.98f, from_pad ? 1.15f : (on_beat ? 1.12f : 1.02f)});
        emit_haptic(NpdHaptic::BoostIgnite);

        // Single crisp aerodynamic Prandtl-Glauert Mach condensation ring expanding behind the nose!
        emit_shock_ring(px - 0.10f, py + 0.18f, 0.0f, 2.35f, 0.86f, 0.96f, 1.00f, 0.26f, true);

        if (from_pad) {
            combo = std::min(8, combo + 1);
            if (combo > max_combo) max_combo = combo;
            score += 180 * combo;
            beat_flash_timer = 0.34f;
            sfx_queue.push_back({"sfx_beat_perfect", 0.72f, 1.12f});
            banner = "🌈 踩中彩虹加速带！极速起飞啦！！";
            banner_timer = 1.45f;
        } else if (on_beat) {
            perfect_beats++;
            combo = std::min(8, combo + 1);
            if (combo > max_combo) max_combo = combo;
            score += 160 * combo;
            beat_flash_timer = 0.36f;
            sfx_queue.push_back({"sfx_beat_perfect", 0.72f, 1.06f});
            banner = "⚡ 完美节拍！超级彩虹冲刺！！";
            banner_timer = 1.40f;
        } else {
            banner = "🔥 超级氮气冲刺！冲呀！！";
            banner_timer = 1.25f;
        }

        // Focused directional rear-exhaust candy-starlight spark jets (shoots strictly backward -X!)
        for (int i = 0; i < 26; ++i) {
            float side = (i & 1) ? 0.26f : -0.26f;
            float spd_b = 10.5f + rand01() * 14.0f;
            float vy_b = 0.8f + rand01() * 3.8f;
            float vz_b = side * (1.2f + rand01() * 3.2f) + (rand01() - 0.5f) * 1.4f;
            bool is_pink = (i % 2 == 0);
            emit_particle(px - 0.78f, py - 0.04f, side,
                          -spd_b, vy_b, vz_b,
                          1.00f, is_pink ? 0.54f : 0.90f, is_pink ? 0.82f : 0.36f,
                          0.11f + rand01() * 0.07f, 0.26f + rand01() * 0.16f, -11.5f);
        }
        if (phys && jolt_piston_body != 0xFFFFFFFFu) {
            phys->impulse_body(jolt_piston_body, {0.0f, 340.0f, 0.0f});
        }
    }

    // Physically smash & shatter ANY hazard hit during Turbo Boost into flying 3D chunks + sparks + shockwave!
    void smash_obstacle(NpdObject& o, Physics3DWorld* phys, float cur_spd,
                        float hit_x, float hit_y,
                        float r1, float g1, float b1, float r2, float g2, float b2,
                        const char* msg) {
        o.smashed = true;
        if (o.type != NpdObjType::Saw) o.flag = true;
        combo = std::min(8, combo + 1);
        if (combo > max_combo) max_combo = combo;
        score += 320 * combo;
        hitstop_timer = 0.022f;
        shake = kids_mode ? 0.16f : 0.24f;
        squash_spring.velocity -= 3.2f; // Tactile bumper crunch!
        sfx_queue.push_back({"sfx_hit_heavy", 0.92f, 1.12f + rand01() * 0.16f});
        emit_haptic(NpdHaptic::SmashCrunch);
        emit_shock_ring(hit_x, hit_y, 0.0f, 2.95f, r1, g1, b1, 0.36f, true);
        emit_burst(hit_x, hit_y, 0.0f, r1, g1, b1, 24, 11.5f, 0.15f, 0.50f, -14.0f);
        emit_burst(hit_x, hit_y, 0.0f, r2, g2, b2, 18, 9.5f, 0.14f, 0.46f, -12.0f);
        emit_smash_chunks(hit_x, hit_y, 0.0f, cur_spd, r1, g1, b1, r2, g2, b2, 16);
        if (phys) phys->spawn_debris_burst(hit_x, hit_y, 0.0f, 10, r1, g1, b1, 1.6f, 11.5f, 0.18f);
        if (msg && msg[0] != '\0') {
            banner = msg;
            banner_timer = 1.25f;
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
            emit_haptic(NpdHaptic::DamageHit);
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
                emit_haptic(NpdHaptic::DamageHit);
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
            emit_haptic(NpdHaptic::DamageHit);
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
        emit_haptic(NpdHaptic::DamageHit);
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
                o.prev_y = o.y;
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

        // Update tumbling forward-blasted 3D shattered obstacle chunks!
        for (size_t i = 0; i < smash_chunks.size(); ) {
            auto& sc = smash_chunks[i];
            sc.life -= dt;
            if (sc.life <= 0.0f) {
                smash_chunks.erase(smash_chunks.begin() + static_cast<ptrdiff_t>(i));
                continue;
            }
            sc.vy -= 26.0f * dt;
            sc.x += sc.vx * dt; sc.y += sc.vy * dt; sc.z += sc.vz * dt;
            sc.rx += sc.wrx * dt; sc.ry += sc.wry * dt; sc.rz += sc.wrz * dt;
            if (sc.y < sc.size * 0.55f && sc.vy < 0.0f) {
                sc.y = sc.size * 0.55f;
                sc.vy = -sc.vy * 0.52f;
                sc.vx *= 0.82f;
                sc.vz *= 0.82f;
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

        constexpr float kKartHalfW = 0.45f;
        constexpr float kKartBot   = 0.52f;
        constexpr float kKartTop   = 0.62f;

        bool prev_grounded = grounded;
        float prev_px = px;
        float prev_py = py;
        // Smooth MovingBlock elevator carry: if standing on a moving slab, move seamlessly with its vertical delta!
        if (prev_grounded && !ship_mode) {
            for (const auto& o : objects) {
                if (o.type != NpdObjType::MovingBlock) continue;
                if (prev_px + kKartHalfW <= o.x || prev_px - kKartHalfW >= o.x + o.w) continue;
                float surf_prev = (grav > 0.0f) ? (o.prev_y + o.h + kKartBot) : (o.prev_y - kKartTop);
                if (std::fabs(prev_py - surf_prev) < 0.18f) {
                    float dy_m = o.y - o.prev_y;
                    py += dy_m;
                    prev_py += dy_m;
                    break;
                }
            }
        }
        float b_norm = (dash_timer > 0.0f) ? std::clamp(dash_timer / std::max(dash_max_dur, 0.01f), 0.0f, 1.0f) : 0.0f;
        // Sustained Mario-Kart rocket surge curve: holds blazing speed across 65% of boost then glides down smoothly!
        float spd_mult = (dash_timer > 0.0f) ? (1.42f + 0.96f * std::pow(b_norm, 0.72f)) : 1.0f;
        float cur_spd = speed * spd_mult;
        if (wall_bonk_timer > 0.0f) {
            wall_bonk_timer = std::max(0.0f, wall_bonk_timer - dt);
            float u = 1.0f - (wall_bonk_timer / 0.42f);
            float bonk_spd = wall_bonk_vx * (1.0f - u) * (1.0f - u) + speed * (u * u);
            px += bonk_spd * dt;
            wheel_spin_rad += bonk_spd * dt * 4.0f;
            cur_spd = std::max(0.0f, bonk_spd);
        } else {
            px += cur_spd * dt;
            wheel_spin_rad += cur_spd * dt * (dash_timer > 0.0f ? 6.8f : 4.0f);
        }
        ramp_pitch += (0.0f - ramp_pitch) * std::min(1.0f, dt * 16.0f);
        if (dash_timer > 0.0f) {
            dash_timer = std::max(0.0f, dash_timer - dt);
            boost_ring_accum += dt;
            // Restrained delicate Fresnel Mach condensation ring pulse every 0.22s (pure pearl-sky mist!)
            if (boost_ring_accum >= 0.22f && b_norm > 0.25f) {
                boost_ring_accum = 0.0f;
                emit_shock_ring(px - 0.15f, py + 0.16f, 0.0f, 2.05f + b_norm * 0.55f,
                                0.82f, 0.95f, 1.00f, 0.22f, true);
            }
            // Sustained subtle engine turbine purr every 0.28s so you feel the whole 1.55-2.05s boost in your hands!
            boost_haptic_accum += dt;
            if (boost_haptic_accum >= 0.28f && dash_timer > 0.25f) {
                boost_haptic_accum = 0.0f;
                emit_haptic(NpdHaptic::BoostPurr);
            }
        }

        // Critically damped mechanical spring bounce + gentle non-jarring FOV Glide + Wheelie + Squash + Driver Lean!
        float tgt_flare = (dash_timer > 0.0f) ? (2.2f + b_norm * 0.6f) :
                          (djump_spin_timer > 0.0f ? 1.65f :
                          (grounded ? 0.0f : (is_high_jumping ? 1.35f : 0.45f)));
        wing_flare_spring.update(tgt_flare, dt, 8.2f, 0.68f);
        // Critically damped 2.2 Hz (~0.38s gentle ramp) -> 1.5 Hz (~0.55s ease-out): ZERO sudden FOV pop or overshoot!
        boost_fov_spring.update(boost_intensity(), dt, (dash_timer > 0.0f) ? 2.2f : 1.5f, 1.0f);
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
                    emit_haptic(NpdHaptic::JumpPop);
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
                    emit_haptic(NpdHaptic::JumpPop);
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

        // Reset grounded every physics step; only true if genuinely supported by floor/ceiling/ramp/platform THIS step!
        grounded = false;

        // Floor & Ceiling bounds
        if (py <= 0.55f) {
            py = 0.55f;
            if (grav > 0.0f) {
                if (!prev_grounded) {
                    if (slamming) {
                        shake = kids_mode ? 0.08f : 0.22f;
                        emit_haptic(NpdHaptic::SmashCrunch);
                        emit_shock_ring(px, 0.14f, 0.0f, 2.2f, 0.0f, 0.96f, 1.0f, 0.36f);
                        emit_burst(px, 0.12f, 0.0f, 0.0f, 0.96f, 1.0f, 24, 8.0f, 0.13f, 0.38f, -8.0f);
                    } else if (pvy < -7.5f) {
                        emit_haptic(NpdHaptic::LandThud);
                    }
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
                if (!prev_grounded && pvy > 7.5f) emit_haptic(NpdHaptic::LandThud);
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
                emit_haptic(NpdHaptic::StarPickup);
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
                emit_haptic(NpdHaptic::CrystalTick);
                emit_burst(o.x, o.y, 0.0f, 1.00f, 0.82f, 0.12f, 14, 5.4f, 0.12f, 0.34f, -4.0f);
            } else if (o.type == NpdObjType::Shard && !o.flag && std::hypot(px - o.x, py - o.y) < (kids_mode ? 2.05f : 1.25f)) {
                // Reward 2: Gold Star Shard!
                o.flag = true;
                shards_collected++;
                combo = std::min(8, combo + 1);
                score += 250 * combo;
                sfx_queue.push_back({"sfx_beat_perfect", 0.90f, 1.25f});
                emit_haptic(NpdHaptic::StarPickup);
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
                emit_haptic(NpdHaptic::StarPickup);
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
                emit_haptic(NpdHaptic::StarPickup);
                emit_shock_ring(o.x, o.y, 0.0f, 2.3f, 0.92f, 0.25f, 1.0f, 0.42f);
                emit_burst(o.x, o.y, 0.0f, 0.92f, 0.25f, 1.0f, 30, 7.8f, 0.14f, 0.48f, -3.0f);
                banner = "🧲 超级吸星磁铁启动！水晶都飞过来啦！";
                banner_timer = 1.5f;
            } else if ((o.type == NpdObjType::Barrier || o.type == NpdObjType::BossNode) && !o.flag && !o.smashed &&
                       std::fabs(px - o.x) < 0.85f && py > o.y && py < o.y + o.h) {
                // In Kids Mode or during Turbo Boost, smash right through barriers & boss shields into flying chunks!
                if (dash_timer > 0.0f || kids_mode) {
                    if (kids_mode && dash_timer < 0.45f) trigger_dash(phys, true);
                    dash_cd = 0.0f;
                    air_jumps_left = 1;
                    if (o.type == NpdObjType::BossNode && boss_hp > 0) boss_hp--;
                    smash_obstacle(o, phys, cur_spd, o.x, py,
                                   1.00f, 0.72f, 0.24f, 1.00f, 0.42f, 0.62f,
                                   (o.type == NpdObjType::BossNode) ? "👑 轰碎糖果大王护盾！太厉害了！" : "💥 砰！撞碎脆皮饼干墙！");
                } else {
                    kill_player(phys, &o);
                }
            } else if (o.type == NpdObjType::BoostPad && !o.flag &&
                       std::fabs(px - o.x) < 1.85f && py < 1.25f) {
                o.flag = true;
                trigger_dash(phys, true);
            } else if (o.type == NpdObjType::Block || o.type == NpdObjType::MovingBlock) {
                float top_surf = o.y + o.h;
                float bot_surf = o.y;
                float prev_top = (o.type == NpdObjType::MovingBlock) ? (o.prev_y + o.h) : top_surf;
                float prev_bot = (o.type == NpdObjType::MovingBlock) ? o.prev_y : bot_surf;

                // 1) Ramped Launch Block (o.flag == true): Continuous 3D slope climbing + Mario-Kart ramp-lip launch!
                bool climbed_ramp = false;
                if (o.type == NpdObjType::Block && o.flag && grav > 0.0f &&
                    px >= o.x - kRampLen - 0.18f && px <= o.x + 0.16f) {
                    float rt = std::clamp((px - (o.x - kRampLen)) / kRampLen, 0.0f, 1.0f);
                    float slope_y = o.y + o.h * rt + kKartBot;
                    if (py <= slope_y + 0.45f && py >= o.y - 0.15f && pvy <= 12.5f) {
                        py = slope_y;
                        pvy = std::max(0.0f, pvy);
                        grounded = true;
                        climbed_ramp = true;
                        is_high_jumping = false;
                        slamming = false;
                        double_jumped = false;
                        air_jumps_left = 1;
                        ramp_pitch = std::atan2(o.h, kRampLen); // ~28.9 deg nose-up climb!
                        // Cresting the ramp lip under Turbo Boost launches smoothly like Mario Kart 8!
                        if (rt >= 0.88f && dash_timer > 0.0f) {
                            pvy = std::max(pvy, 7.6f);
                            grounded = false;
                            kart_wheelie_spring.velocity += 3.8f;
                            sfx_queue.push_back({"sfx_boing", 0.62f, 1.32f});
                            emit_haptic(NpdHaptic::JumpPop);
                            emit_burst(o.x, top_surf + 0.1f, 0.0f, 1.0f, 0.88f, 0.25f, 14, 6.4f, 0.11f, 0.34f, -10.0f);
                        }
                    }
                }

                // 2) Full 4-Sided Swept Solid AABB (Top Landing + Underside Head-Bonk + Front Wall Bonk for BOTH Block & MovingBlock!)
                if (!climbed_ramp && px + kKartHalfW > o.x && px - kKartHalfW < o.x + o.w) {
                    bool was_above = (prev_py - kKartBot >= prev_top - 0.22f);
                    bool was_below = (prev_py + kKartTop <= prev_bot + 0.22f);
                    bool overlaps_y = (py + kKartTop > bot_surf + 0.01f) && (py - kKartBot < top_surf - 0.01f);
                    bool crossed_top = was_above && (py - kKartBot <= top_surf + 0.08f) && (pvy <= 0.6f);
                    bool crossed_bot = was_below && (py + kKartTop >= bot_surf - 0.04f) && (pvy >= -0.6f);

                    if (crossed_top) {
                        // Solid TOP surface contact (swept anti-tunneling even during -26 m/s Ground Slam!)
                        py = top_surf + kKartBot;
                        if (grav > 0.0f && !ship_mode) {
                            if (!prev_grounded && pvy < -6.5f) emit_haptic(NpdHaptic::LandThud);
                            pvy = 0.0f; grounded = true; is_high_jumping = false; slamming = false;
                            double_jumped = false; air_jumps_left = 1;
                            jump_hold_timer = 0.0f; jump_holding_active = false;
                        } else if (grav < 0.0f && !ship_mode) {
                            // Anti-grav head bonk against top of slab!
                            pvy = std::max(2.8f, -pvy * 0.32f);
                            jump_hold_timer = 0.0f; jump_holding_active = false;
                            squash_spring.velocity -= 4.4f;
                            shake = std::max(shake, 0.09f);
                            sfx_queue.push_back({"sfx_boing", 0.62f, 0.78f});
                            emit_haptic(NpdHaptic::LandThud);
                            emit_burst(px, top_surf + 0.06f, 0.0f, 1.00f, 0.88f, 0.32f, 10, 5.2f, 0.10f, 0.28f, 12.0f);
                        } else {
                            pvy = std::max(2.4f, -pvy * 0.35f);
                            emit_haptic(NpdHaptic::LandThud);
                        }
                    } else if (crossed_bot || (!was_above && overlaps_y && pvy > 0.0f && py < bot_surf + o.h * 0.35f)) {
                        // Solid UNDERSIDE surface contact (ZERO jumping UP through solid floating slabs!)
                        py = bot_surf - kKartTop;
                        if (grav > 0.0f && !ship_mode) {
                            // Solid roof/underside head-bonk rebound!
                            pvy = std::min(-2.8f, -pvy * 0.28f);
                            jump_hold_timer = 0.0f;
                            jump_holding_active = false;
                            squash_spring.velocity -= 4.6f;
                            shake = std::max(shake, 0.09f);
                            sfx_queue.push_back({"sfx_boing", 0.65f, 0.78f});
                            emit_haptic(NpdHaptic::LandThud);
                            emit_burst(px, bot_surf - 0.05f, 0.0f, 1.00f, 0.88f, 0.32f, 10, 5.2f, 0.10f, 0.28f, -12.0f);
                        } else if (grav < 0.0f && !ship_mode) {
                            // Anti-grav upside-down landing on bottom face!
                            if (!prev_grounded && pvy > 6.5f) emit_haptic(NpdHaptic::LandThud);
                            pvy = 0.0f; grounded = true; is_high_jumping = false; slamming = false;
                            double_jumped = false; air_jumps_left = 1;
                            jump_hold_timer = 0.0f; jump_holding_active = false;
                        } else {
                            pvy = std::min(-2.4f, -pvy * 0.35f);
                            emit_haptic(NpdHaptic::LandThud);
                        }
                    } else if (overlaps_y && !(o.type == NpdObjType::Block && o.flag)) {
                        // Solid VERTICAL FRONT WALL BONK (applies to BOTH flat Block AND MovingBlock!)
                        if (prev_px + kKartHalfW <= o.x + 0.45f || px < o.x + 1.25f) {
                            px = o.x - kKartHalfW - 0.05f;
                            if (wall_bonk_timer <= 0.08f) {
                                dash_timer = 0.0f;
                                boost_fov_spring.velocity -= 2.2f;
                                wall_bonk_timer = 0.42f;
                                wall_bonk_vx = -9.2f;
                                pvy = std::max(pvy, 5.4f * grav);
                                grounded = false;
                                air_jumps_left = 1;
                                slamming = false;
                                hitstop_timer = 0.032f;
                                shake = kids_mode ? 0.18f : 0.30f;
                                combo = std::max(1, combo / 2);
                                kart_wheelie_spring.velocity -= 6.5f;
                                squash_spring.velocity -= 6.5f;
                                driver_lean_spring.velocity += 7.5f;
                                sfx_queue.push_back({"sfx_hit_heavy", 0.92f, 0.72f});
                                emit_haptic(NpdHaptic::DamageHit);
                                emit_shock_ring(o.x - 0.05f, py, 0.0f, 1.85f, 1.00f, 0.86f, 0.28f, 0.32f, true);
                                emit_burst(o.x - 0.05f, py, 0.0f, 1.00f, 0.86f, 0.25f, 22, 8.8f, 0.13f, 0.42f, -12.0f);
                                emit_burst(o.x - 0.05f, py, 0.0f, 1.00f, 0.46f, 0.58f, 14, 7.2f, 0.12f, 0.38f, -10.0f);
                                banner = "🧱 砰！撞到硬积木啦！按 A 跳上去！";
                                banner_timer = 1.35f;
                            }
                        } else {
                            // Safety depenetration: push out of whichever face is closer (never stay trapped inside solid geometry!)
                            float pen_top = std::fabs((top_surf + kKartBot) - py);
                            float pen_bot = std::fabs(py - (bot_surf - kKartTop));
                            if (pen_top <= pen_bot) {
                                py = top_surf + kKartBot;
                                if (grav > 0.0f) { pvy = std::max(0.0f, pvy); grounded = true; }
                            } else {
                                py = bot_surf - kKartTop;
                                if (grav > 0.0f) pvy = std::min(-2.0f, pvy);
                            }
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
                emit_haptic(NpdHaptic::JumpPop);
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
                emit_haptic(NpdHaptic::JumpPop);
                emit_shock_ring(o.x, o.y, 0.0f, 1.9f, 1.0f, 0.84f, 0.08f, 0.34f);
                emit_burst(o.x, o.y, 0.0f, 1.0f, 0.82f, 0.05f, 32, 8.2f, 0.14f, 0.46f, -6.0f);
            } else if ((o.type == NpdObjType::Spike || o.type == NpdObjType::HoverSpike) && !o.flag && !o.smashed) {
                float r_hit = (dash_timer > 0.0f) ? 1.05f : (0.50f * hb);
                if (std::fabs(px - o.x) < r_hit && py < (dash_timer > 0.0f ? 1.75f : 1.30f * hb)) {
                    if (dash_timer > 0.0f) {
                        smash_obstacle(o, phys, cur_spd, o.x, 0.72f, 1.00f, 0.40f, 0.58f, 1.00f, 0.88f, 0.32f, "💥 砰！撞飞糖果路障！");
                    } else {
                        kill_player(phys, &o);
                    }
                }
            } else if (o.type == NpdObjType::SpikeTop && !o.smashed) {
                float r_hit = (dash_timer > 0.0f) ? 1.05f : (0.50f * hb);
                if (std::fabs(px - o.x) < r_hit && py > kTrackH - (dash_timer > 0.0f ? 1.45f : 0.85f * hb)) {
                    if (dash_timer > 0.0f) {
                        smash_obstacle(o, phys, cur_spd, o.x, kTrackH - 0.35f, 1.00f, 0.40f, 0.58f, 1.00f, 0.96f, 0.92f, "💥 撞碎倒立雪糕锥！");
                    } else {
                        kill_player(phys, &o);
                    }
                }
            } else if (o.type == NpdObjType::Saw && !o.smashed) {
                float r_hit = (dash_timer > 0.0f) ? 1.65f : (1.22f * hb);
                if (std::hypot(px - o.x, py - o.y) < r_hit) {
                    if (dash_timer > 0.0f) {
                        smash_obstacle(o, phys, cur_spd, o.x, o.y, 1.00f, 0.40f, 0.58f, 1.00f, 0.86f, 0.28f, "💥 轰碎旋转糖果大风车！");
                    } else {
                        kill_player(phys, &o);
                    }
                }
            } else if (o.type == NpdObjType::Pendulum && !o.flag && !o.smashed) {
                float r_hit = (dash_timer > 0.0f) ? 1.45f : (0.92f * hb);
                if (std::hypot(px - o.x, py - o.y) < r_hit) {
                    if (dash_timer > 0.0f) {
                        smash_obstacle(o, phys, cur_spd, o.x, o.y, 0.72f, 0.48f, 1.00f, 1.00f, 0.86f, 0.28f, "💥 撞飞葡萄大摆锤！！");
                    } else {
                        kill_player(phys, &o);
                    }
                }
            } else if (o.type == NpdObjType::PatrolDrone && !o.flag && !o.smashed) {
                float rx = (dash_timer > 0.0f) ? 1.35f : (0.82f * hb);
                float ry = (dash_timer > 0.0f) ? 1.15f : (0.62f * hb);
                if (std::fabs(px - o.x) < rx && std::fabs(py - o.y) < ry) {
                    if (dash_timer > 0.0f) {
                        smash_obstacle(o, phys, cur_spd, o.x, o.y, 1.00f, 0.86f, 0.28f, 0.72f, 0.48f, 1.00f, "💥 撞飞巡逻小蜜蜂！");
                    } else {
                        kill_player(phys, &o);
                    }
                }
            } else if (o.type == NpdObjType::Crusher && !o.flag && !o.smashed) {
                float rx = (dash_timer > 0.0f) ? (o.w * 0.55f + 0.65f) : ((o.w * 0.46f + 0.35f) * hb);
                if (std::fabs(px - o.x) < rx && py > (o.y - (dash_timer > 0.0f ? 0.65f : 0.32f * hb))) {
                    if (dash_timer > 0.0f) {
                        smash_obstacle(o, phys, cur_spd, o.x, o.y + 0.45f, 1.00f, 0.40f, 0.58f, 1.00f, 0.96f, 0.90f, "💥 撞碎草莓砸地机！！");
                    } else {
                        kill_player(phys, &o);
                    }
                }
            } else if (o.type == NpdObjType::LaserGate && !o.smashed) {
                float rx = (dash_timer > 0.0f) ? 0.95f : (0.45f * hb);
                if (std::fabs(px - o.x) < rx) {
                    if (dash_timer > 0.0f) {
                        smash_obstacle(o, phys, cur_spd, o.x, 1.25f, 1.00f, 0.40f, 0.58f, 0.36f, 0.92f, 1.00f, "💥 冲破激光闸门！");
                    } else {
                        bool laser_on = (std::sin(elapsed * o.freq * 3.14159f) > 0.15f);
                        if (laser_on && py < 2.8f * hb) kill_player(phys, &o);
                    }
                }
            } else if (o.type == NpdObjType::PortalShip && std::fabs(px - o.x) < 0.9f && !ship_mode) {
                ship_mode = true; grav = 1.0f; pvy = 2.0f;
                sfx_queue.push_back({"sfx_overdrive", 0.85f, 1.15f});
                emit_haptic(NpdHaptic::StarPickup);
                emit_burst(o.x, py, 0.0f, 0.0f, 0.96f, 1.0f, 40, 9.0f, 0.15f, 0.52f, -2.0f);
                banner = "✈️ 展开彩虹滑翔翼！飞上蓝天啦！";
                banner_timer = 1.8f;
            } else if (o.type == NpdObjType::PortalCube && std::fabs(px - o.x) < 0.9f && ship_mode) {
                ship_mode = false; grav = 1.0f; air_jumps_left = 1;
                sfx_queue.push_back({"sfx_pickup", 0.78f, 1.0f});
                emit_haptic(NpdHaptic::StarPickup);
                emit_burst(o.x, py, 0.0f, 0.0f, 0.96f, 1.0f, 28, 7.6f, 0.14f, 0.46f, -2.0f);
                banner = "🏎️ 收起滑翔翼！卡丁车着陆啦！";
                banner_timer = 1.4f;
            } else if (o.type == NpdObjType::PortalGrav && std::fabs(px - o.x) < 0.9f && grav > 0.0f) {
                grav = -1.0f; pvy = 5.0f; grounded = false; air_jumps_left = 1;
                sfx_queue.push_back({"sfx_overdrive", 0.85f, 1.3f});
                emit_haptic(NpdHaptic::StarPickup);
                emit_burst(o.x, py, 0.0f, 1.0f, 0.14f, 0.56f, 40, 9.0f, 0.15f, 0.52f, 0.0f);
                banner = "🌀 奇幻反重力赛道！倒立赛车啦！";
                banner_timer = 1.8f;
            } else if (o.type == NpdObjType::PortalGravNorm && std::fabs(px - o.x) < 0.9f && grav < 0.0f) {
                grav = 1.0f; pvy = -5.0f; grounded = false; air_jumps_left = 1;
                sfx_queue.push_back({"sfx_pickup", 0.8f, 1.1f});
                emit_haptic(NpdHaptic::StarPickup);
                emit_burst(o.x, py, 0.0f, 1.0f, 0.80f, 0.06f, 32, 8.2f, 0.14f, 0.46f, 0.0f);
            }
        }

        if (combo > max_combo) max_combo = combo;

        trail.push_back({px, py, 0.0f});
        if (trail.size() > 28) trail.erase(trail.begin());

        if (px >= course_len) {
            cleared = true;
            sfx_queue.push_back({"sfx_victory", 0.95f, 1.0f});
            emit_haptic(NpdHaptic::VictoryFanfare);
            banner = "🏆 恭喜通关！你是最棒的小冠军！";
            banner_timer = 4.0f;
        }
    }

    void update(float dt, const NpdInput& in, Physics3DWorld* phys = nullptr) {
        if (in.prev_level_pressed) { load_level(level_index - 1, phys); return; }
        if (in.next_level_pressed) { load_level(level_index + 1, phys); return; }
        if (in.cam_toggle_pressed) {
            chase_camera = !chase_camera;
            user_cam_override = true;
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
        cam_y_spring.update(py, std::min(dt, 0.05f), 4.8f, 0.96f);
        // Critically damped (zeta = 1.0) smooth cinema orbit blend: ZERO overshoot, ZERO nausea!
        // Critically damped 1.15 Hz (~0.65s smooth cinema sweep — zero whiplash, zero overshoot!)
        cam_chase_blend.update(chase_camera ? 1.0f : 0.0f, std::min(dt, 0.05f), 1.15f, 1.0f);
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

        // === CURATED NINTENDO FIGURE-GROUND PALETTE (Bold Foreground Heroes/Items/Hazards vs Dreamy Pastel Worlds!) ===
        const Vec4f cream_col   = {1.00f, 0.98f, 0.94f, 0.20f};
        const Vec4f snow_col    = {1.00f, 1.00f, 1.00f, 0.26f};
        const Vec4f sky_col     = {0.22f, 0.64f, 0.96f, 0.15f}; // Richer cobalt-sky for foreground solid blocks
        const Vec4f mint_col    = {0.16f, 0.84f, 0.66f, 0.15f}; // Deeper emerald-mint so it never melts into ice skies
        const Vec4f mango_col   = {1.00f, 0.78f, 0.12f, 0.12f}; // Vivid honey-gold!
        const Vec4f amber_col   = {1.00f, 0.46f, 0.06f, 0.12f}; // Rich tangerine-amber contrast accent!
        const Vec4f coral_col   = {0.96f, 0.18f, 0.36f, 0.14f}; // Bold Nintendo danger crimson-berry (pops against all 6 biomes!)
        const Vec4f emerald_col = {0.04f, 0.80f, 0.46f, 0.12f}; // Vivid emerald-jewel shield core
        const Vec4f ruby_col    = {0.90f, 0.12f, 0.56f, 0.12f}; // Vivid hot-magenta ruby magnet core
        const Vec4f peach_col   = {0.95f, 0.56f, 0.24f, 0.16f}; // Warm caramel-apricot moving blocks
        const Vec4f berry_col   = {0.62f, 0.28f, 0.96f, 0.14f}; // Rich royal grape-berry (pendulums & portals)
        const Vec4f sakura_town = {1.00f, 0.70f, 0.84f, 0.18f};
        const Vec4f indigo_col  = {0.36f, 0.24f, 0.70f, 0.16f}; // Deep royal plum for crisp contrast rims
        const Vec4f tire_col    = {0.24f, 0.22f, 0.40f, 0.16f}; // Velvety blueberry-slate toy rubber
        const Vec4f ink_col     = {0.12f, 0.10f, 0.24f, 0.14f}; // Glossy cartoon eyes & finish checks

        // matType: 0=checkerboard skyway road, 2=foreground candy toy with crisp silhouette contour, 4=receding pastel background
        const Vec4f toon_mat   = {0.0f, 0.0f, 0.0f, 2.0f};
        const Vec4f town_mat   = {0.0f, 0.0f, 0.0f, 4.0f};
        const Vec4f sky_em     = {0.16f * bp_glow, 0.72f * bp_glow, 1.05f * bp_glow, 2.0f};
        const Vec4f gold_em    = {1.15f * bp_glow, 0.80f * bp_glow, 0.10f, 2.0f};
        const Vec4f amber_em   = {1.18f * bp_glow, 0.48f * bp_glow, 0.06f, 2.0f};
        const Vec4f coral_em   = {1.20f * bp_glow, 0.18f, 0.36f, 2.0f};
        const Vec4f mint_em    = {0.10f, 1.05f * bp_glow, 0.62f * bp_glow, 2.0f};
        const Vec4f berry_em   = {0.88f * bp_glow, 0.22f, 1.15f * bp_glow, 2.0f};
        const Vec4f orange_em  = {1.20f, 0.56f, 0.14f, 2.0f};

        // Biome accent bumper, arch & road deck colors (6 completely distinct Nintendo worlds!)
        Vec4f rail_col = coral_col;
        Vec4f arch_col = sky_col;
        Vec4f deck_col = {0.96f, 0.93f, 0.89f, 0.18f}; // Ch.1 Warm Vanilla-Biscuit Skyway (calmer glare -> kart & gold gems POP!)
        if (m.biome == 1)      { rail_col = mango_col; arch_col = peach_col; deck_col = {0.94f, 0.80f, 0.58f, 0.22f}; } // Ch.2 Wooden Pier Boardwalk
        else if (m.biome == 2) { rail_col = berry_col; arch_col = sakura_town; deck_col = {0.96f, 0.87f, 0.94f, 0.16f}; } // Ch.3 Cotton-Candy Cloud Bridge
        else if (m.biome == 3) { rail_col = mint_col;  arch_col = sky_col;   deck_col = {0.78f, 0.95f, 0.93f, 0.12f}; } // Ch.4 Glacial Mint-Ice Crystal Road
        else if (m.biome == 4) { rail_col = coral_col; arch_col = berry_col; deck_col = {0.42f, 0.34f, 0.72f, 0.14f}; } // Ch.5 Starlight Galaxy Glass Highway
        else if (m.biome == 5) { rail_col = mango_col; arch_col = berry_col; deck_col = {0.96f, 0.95f, 0.91f, 0.12f}; } // Ch.6 7-Color Rainbow Prism Road

        // 1. Biome-Specific 3D Skyway Deck + Rounded Bumper Rails!
        mesh3d::push_obox(op_v, op_i, {px + 18.0f, -0.26f, 0.0f}, {56.0f, 0.26f, 3.20f}, {0,0,0},
                          deck_col, {0,0,0, 0.0f});
        // Chunky rounded candy-colored side bumper rails + biome under-bridge fascia
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f, -0.02f,  2.76f}, {56.0f, 0.22f, 0.34f}, 0.09f, {0,0,0}, rail_col, toon_mat);
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f, -0.02f, -2.76f}, {56.0f, 0.22f, 0.34f}, 0.09f, {0,0,0}, rail_col, toon_mat);
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f,  0.14f,  2.46f}, {56.0f, 0.06f + beat_pulse * 0.015f, 0.10f}, 0.025f, {0,0,0}, mango_col, gold_em);
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f,  0.14f, -2.46f}, {56.0f, 0.06f + beat_pulse * 0.015f, 0.10f}, 0.025f, {0,0,0}, mango_col, gold_em);
        mesh3d::push_obox(op_v, op_i, {px + 18.0f, -0.82f, 0.0f}, {56.0f, 0.32f, 2.15f}, {0,0,0}, arch_col, town_mat);
        // Cheerful Mario-Kart striped racing curbs & center road tiles pulsing on every beat!
        float coil0 = std::floor(px / 4.0f) * 4.0f;
        for (float kx = coil0 - 12.0f; kx <= coil0 + 52.0f; kx += 4.0f) {
            int ci = std::abs(static_cast<int>(std::round(kx / 4.0f)));
            Vec4f curb_c = (ci & 1) ? snow_col : rail_col;
            mesh3d::push_beveled_box(op_v, op_i, {kx, 0.06f,  2.42f}, {1.85f, 0.06f, 0.22f}, 0.025f, {0,0,0}, curb_c, toon_mat);
            mesh3d::push_beveled_box(op_v, op_i, {kx, 0.06f, -2.42f}, {1.85f, 0.06f, 0.22f}, 0.025f, {0,0,0}, curb_c, toon_mat);
            mesh3d::push_beveled_box(op_v, op_i, {kx, 0.02f, 0.0f}, {0.58f, 0.03f, 0.68f}, 0.02f, {0,0,0}, arch_col, town_mat);
            mesh3d::push_beveled_box(op_v, op_i, {kx, 0.055f, 0.0f}, {0.22f, 0.015f, 0.42f}, 0.01f, {0,0,0}, (m.biome == 5) ? mango_col : mint_col, (m.biome == 5) ? gold_em : mint_em);
        }

        // 2. Biome-Themed Track Arches (In Side Cam, keep near-camera z=+3.15f low so ZERO poles obstruct the kart or hazards!)
        float chase_v = std::clamp(cam_chase_blend.value, 0.0f, 1.0f);
        float arch0 = std::floor(px / 15.0f) * 15.0f;
        for (float ax = arch0 - 15.0f; ax <= arch0 + 60.0f; ax += 15.0f) {
            mesh3d::push_cylinder(op_v, op_i, {ax, -9.5f, -2.1f}, 0.46f, 0.46f, 8.8f, {0,0,0}, 10, cream_col, town_mat);
            mesh3d::push_cylinder(op_v, op_i, {ax, -9.5f,  2.1f}, 0.46f, 0.46f, 8.8f, {0,0,0}, 10, cream_col, town_mat);
            // Far-side grand arch pillar (always visible behind track!)
            mesh3d::push_cylinder(op_v, op_i, {ax, 3.05f, -3.15f}, 0.24f, 0.24f, 3.10f, {0,0,0}, 12, arch_col, town_mat);
            mesh3d::push_torus(op_v, op_i, {ax, 1.55f, -3.15f}, 0.28f, 0.065f, {0,0,0}, 14, 6, mango_col, town_mat);
            float pop_r = 0.40f + beat_pulse * 0.07f;
            if (chase_v > 0.35f) {
                // Full overhead archway in 3D Mario-Kart Chase Cam!
                mesh3d::push_cylinder(op_v, op_i, {ax, 3.05f,  3.15f}, 0.24f, 0.24f, 3.10f, {0,0,0}, 12, arch_col, town_mat);
                mesh3d::push_torus(op_v, op_i, {ax, 1.55f,  3.15f}, 0.28f, 0.065f, {0,0,0}, 14, 6, mango_col, town_mat);
                mesh3d::push_beveled_box(op_v, op_i, {ax, 6.18f, 0.0f}, {0.32f, 0.26f, 3.55f}, 0.12f, {0,0,0}, cream_col, town_mat);
            } else {
                // Sleek low trackside bollard on the near side in Side Cam (crystal-clear sightline!)
                mesh3d::push_cylinder(op_v, op_i, {ax, 0.42f, 3.15f}, 0.16f, 0.18f, 0.42f, {0,0,0}, 10, cream_col, town_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {ax, 0.92f, 3.15f}, {0.22f, 0.22f, 0.22f}, {0,0,0}, 10, 6, mango_col, town_mat);
            }
            if (m.biome == 3) {
                // Crystal Ice Arch Toppers
                static constexpr float ic_r[3] = {0.01f, 0.34f, 0.01f};
                static constexpr float ic_y[3] = {-0.50f, 0.0f, 0.50f};
                mesh3d::push_lathe(op_v, op_i, {ax, 6.55f, -3.15f}, ic_r, ic_y, 3, {0, elapsed * 1.4f, 0}, 6, mint_col, town_mat, true);
                if (chase_v > 0.35f) mesh3d::push_lathe(op_v, op_i, {ax, 6.55f, 3.15f}, ic_r, ic_y, 3, {0, -elapsed * 1.4f, 0}, 6, sky_col, town_mat, true);
            } else if (m.biome == 5) {
                // Royal Rainbow Crown Arch Toppers
                if (chase_v > 0.35f) {
                    mesh3d::push_torus(op_v, op_i, {ax, 6.65f, 0.0f}, 0.52f, 0.12f, {0, elapsed * 1.2f, 0}, 16, 6, mango_col, gold_em);
                    mesh3d::push_ellipsoid(op_v, op_i, {ax, 6.55f, 3.15f}, {pop_r, pop_r, pop_r}, {0,0,0}, 10, 6, coral_col, town_mat);
                }
                mesh3d::push_ellipsoid(op_v, op_i, {ax, 6.55f, -3.15f}, {pop_r, pop_r, pop_r}, {0,0,0}, 10, 6, mango_col, town_mat);
            } else {
                mesh3d::push_ellipsoid(op_v, op_i, {ax, 6.45f, -3.15f}, {pop_r, pop_r, pop_r}, {0,0,0}, 12, 7, coral_col, town_mat);
                if (chase_v > 0.35f) mesh3d::push_ellipsoid(op_v, op_i, {ax, 6.45f, 3.15f}, {pop_r, pop_r, pop_r}, {0,0,0}, 12, 7, mango_col, town_mat);
            }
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

        // === 2.8 SIX COMPLETELY DISTINCT 3D BIOME WORLDS (Zero Copy-Paste Scenery Across Chapters!) ===
        const Vec4f town_cols[5] = {sakura_town, sky_col, mint_col, berry_col, peach_col};
        const Vec4f leaf_col = {0.26f, 0.86f, 0.54f, 0.18f};
        const Vec4f trunk_col = {0.92f, 0.66f, 0.42f, 0.22f};
        float city0 = std::floor(px / 10.0f) * 10.0f;
        for (float cx = city0 - 20.0f; cx <= city0 + 70.0f; cx += 10.0f) {
            int idx = std::abs(static_cast<int>(std::round(cx / 10.0f)));
            float zpos = -15.5f - static_cast<float>(idx % 3) * 3.8f;

            if (m.biome == 0) {
                // CH.1 CANDY KINGDOM: Alternating Pastel Macaron Towers & GIANT 3D SWIRL LOLLIPOPS!
                if ((idx % 3) == 1) {
                    // Giant 3D Candy Lollipop with cream stick & swirl ring!
                    float lol_y = 6.2f + static_cast<float>(idx % 2) * 2.2f;
                    Vec4f lcol = town_cols[(idx + 1) % 5];
                    mesh3d::push_cylinder(op_v, op_i, {cx, lol_y * 0.5f - 5.0f, zpos}, 0.24f, 0.24f, lol_y * 0.5f + 5.0f, {0,0,0}, 10, snow_col, town_mat);
                    mesh3d::push_cylinder(op_v, op_i, {cx, lol_y, zpos}, 2.15f, 2.15f, 0.42f, {1.5708f, 0, elapsed * 0.6f}, 20, lcol, town_mat);
                    mesh3d::push_torus(op_v, op_i, {cx, lol_y, zpos + 0.40f}, 1.35f, 0.16f, {1.5708f, 0, 0}, 20, 6, snow_col, town_mat);
                    mesh3d::push_torus(op_v, op_i, {cx, lol_y, zpos + 0.42f}, 0.62f, 0.14f, {1.5708f, 0, 0}, 16, 6, mango_col, town_mat);
                } else {
                    float top_y = (4.8f + 5.4f * std::fabs(std::sin(idx * 1.43f + 0.6f))) * (0.94f + beat_pulse * 0.08f);
                    float bot_y = -18.0f;
                    float hh = (top_y - bot_y) * 0.5f;
                    float w = 1.85f + static_cast<float>(idx % 2) * 0.45f;
                    Vec4f bcol = town_cols[idx % 5];
                    mesh3d::push_obox(op_v, op_i, {cx, bot_y + hh, zpos}, {w, hh, w}, {0,0,0}, bcol, town_mat);
                    mesh3d::push_ellipsoid(op_v, op_i, {cx, top_y, zpos}, {w * 1.04f, 1.15f, w * 1.04f}, {0,0,0}, 14, 7, cream_col, town_mat);
                    mesh3d::push_ellipsoid(op_v, op_i, {cx, top_y + 1.45f, zpos}, {0.42f, 0.42f, 0.42f}, {0,0,0}, 10, 6, coral_col, town_mat);
                }
            } else if (m.biome == 1) {
                // CH.2 SUNSET HARBOR CARNIVAL: GIANT SPINNING 3D FERRIS WHEELS + TROPICAL PALM TREES!
                if ((idx % 3) == 0) {
                    // Giant Live-Rotating 3D Ferris Wheel with 8 Colorful Hanging Gondolas!
                    float fy = 6.8f;
                    float fr = 5.2f;
                    float fz = -20.0f;
                    mesh3d::push_cylinder(op_v, op_i, {cx - 2.2f, fy * 0.5f - 4.0f, fz - 0.5f}, 0.28f, 0.22f, 6.2f, {0, 0, -0.34f}, 8, cream_col, town_mat);
                    mesh3d::push_cylinder(op_v, op_i, {cx + 2.2f, fy * 0.5f - 4.0f, fz - 0.5f}, 0.28f, 0.22f, 6.2f, {0, 0,  0.34f}, 8, cream_col, town_mat);
                    mesh3d::push_torus(op_v, op_i, {cx, fy, fz}, fr, 0.24f, {1.5708f, 0, 0}, 28, 8, mango_col, gold_em);
                    mesh3d::push_torus(op_v, op_i, {cx, fy, fz}, fr * 0.62f, 0.14f, {1.5708f, 0, 0}, 24, 6, cream_col, town_mat);
                    mesh3d::push_ellipsoid(op_v, op_i, {cx, fy, fz}, {0.75f, 0.75f, 0.55f}, {0,0,0}, 10, 6, coral_col, coral_em);
                    for (int g = 0; g < 8; ++g) {
                        float ga = static_cast<float>(g) * (6.28318f / 8.0f) + elapsed * 0.45f;
                        float gx = cx + std::cos(ga) * fr;
                        float gy = fy + std::sin(ga) * fr;
                        mesh3d::push_cylinder(op_v, op_i, {cx + std::cos(ga) * fr * 0.5f, fy + std::sin(ga) * fr * 0.5f, fz},
                                              0.08f, 0.08f, fr * 0.5f, {0, 0, ga - 1.5708f}, 6, snow_col, town_mat);
                        mesh3d::push_beveled_box(op_v, op_i, {gx, gy - 0.55f, fz + 0.35f}, {0.58f, 0.55f, 0.48f}, 0.16f, {0,0,0}, town_cols[g % 5], town_mat);
                    }
                } else {
                    // Lush 3D Tropical Palm Tree + Striped Beach Umbrella!
                    float ty = 5.4f + static_cast<float>(idx % 2) * 1.8f;
                    mesh3d::push_cylinder(op_v, op_i, {cx, ty * 0.5f - 4.5f, zpos}, 0.52f, 0.32f, ty * 0.5f + 4.5f, {0, 0, (idx & 1) ? 0.12f : -0.12f}, 10, trunk_col, town_mat);
                    for (int f = 0; f < 5; ++f) {
                        float fa = static_cast<float>(f) * (6.28318f / 5.0f) + elapsed * 0.25f;
                        mesh3d::push_ellipsoid(op_v, op_i, {cx + std::cos(fa) * 1.65f, ty + 0.25f, zpos + std::sin(fa) * 1.35f},
                                               {1.85f, 0.42f, 0.72f}, {0, -fa, -0.35f}, 10, 6, leaf_col, town_mat);
                    }
                    mesh3d::push_ellipsoid(op_v, op_i, {cx + 0.3f, ty - 0.2f, zpos + 0.3f}, {0.35f, 0.35f, 0.35f}, {0,0,0}, 8, 5, mango_col, town_mat);
                }
            } else if (m.biome == 2) {
                // CH.3 CLOUDTOP BALLOON PARK: FLOATING 3D HOT-AIR BALLOONS + GIANT SPINNING PINWHEELS!
                if ((idx & 1) == 0) {
                    // Graceful Bobbing 3D Hot-Air Balloon with Wicker Basket!
                    float by = 6.2f + static_cast<float>(idx % 3) * 1.9f + std::sin(elapsed * 1.3f + idx) * 0.85f;
                    Vec4f bal_c = town_cols[idx % 5];
                    mesh3d::push_ellipsoid(op_v, op_i, {cx, by, zpos}, {2.25f, 2.75f, 2.25f}, {0, elapsed * 0.3f, 0}, 16, 10, bal_c, town_mat);
                    mesh3d::push_torus(op_v, op_i, {cx, by, zpos}, 2.28f, 0.26f, {0,0,0}, 20, 6, snow_col, town_mat);
                    mesh3d::push_cylinder(op_v, op_i, {cx, by - 3.05f, zpos}, 0.10f, 0.10f, 0.75f, {0,0,0}, 6, cream_col, town_mat);
                    mesh3d::push_beveled_box(op_v, op_i, {cx, by - 3.85f, zpos}, {0.68f, 0.52f, 0.68f}, 0.12f, {0,0,0}, peach_col, town_mat);
                } else {
                    // Giant Live-Spinning 4-Blade Candy Pinwheel!
                    float py_w = 5.8f + static_cast<float>(idx % 2) * 2.0f;
                    mesh3d::push_cylinder(op_v, op_i, {cx, py_w * 0.5f - 5.0f, zpos}, 0.24f, 0.24f, py_w * 0.5f + 5.0f, {0,0,0}, 8, cream_col, town_mat);
                    for (int b = 0; b < 4; ++b) {
                        float ba = static_cast<float>(b) * 1.5708f + elapsed * 1.65f;
                        mesh3d::push_beveled_box(op_v, op_i, {cx + std::cos(ba) * 1.45f, py_w + std::sin(ba) * 1.45f, zpos + 0.35f},
                                                 {1.35f, 0.55f, 0.14f}, 0.10f, {0, 0, ba + 0.22f}, town_cols[b], town_mat);
                    }
                    mesh3d::push_ellipsoid(op_v, op_i, {cx, py_w, zpos + 0.45f}, {0.48f, 0.48f, 0.36f}, {0,0,0}, 10, 6, mango_col, gold_em);
                }
            } else if (m.biome == 3) {
                // CH.4 MINT CRYSTAL LAGOON: FACETED 3D GLOWING ICE-CRYSTAL SPIRES + RISING SODA BUBBLES!
                float ch = 6.5f + static_cast<float>(idx % 3) * 2.6f;
                static constexpr float sp_r[4] = {1.55f, 1.38f, 0.62f, 0.02f};
                float sp_y[4] = {-8.0f, ch * 0.35f, ch * 0.78f, ch};
                Vec4f ccol = (idx & 1) ? mint_col : sky_col;
                Vec4f cem  = (idx & 1) ? mint_em  : sky_em;
                mesh3d::push_lathe(op_v, op_i, {cx, 0.0f, zpos}, sp_r, sp_y, 4, {0, static_cast<float>(idx) * 0.7f, (idx & 1) ? 0.14f : -0.14f}, 6, ccol, cem, true);
                // Companion mini crystal + rising pastel soda bubbles!
                float bub_y = std::fmod(elapsed * 2.2f + idx * 3.1f, 11.0f);
                mesh3d::push_ellipsoid(op_v, op_i, {cx + 2.8f, bub_y, zpos + 3.0f}, {0.65f, 0.65f, 0.65f}, {0,0,0}, 12, 8, snow_col, sky_em);
                mesh3d::push_ellipsoid(op_v, op_i, {cx - 2.2f, std::fmod(bub_y + 4.5f, 11.0f), zpos + 2.5f}, {0.42f, 0.42f, 0.42f}, {0,0,0}, 10, 6, mint_col, mint_em);
            } else if (m.biome == 4) {
                // CH.5 STARLIGHT GALAXY: 3D RINGED SATURN CANDY PLANETS + GLOWING STAR PILLARS!
                if ((idx & 1) == 0) {
                    float py_p = 6.2f + static_cast<float>(idx % 3) * 1.8f + std::sin(elapsed * 0.9f + idx) * 0.5f;
                    Vec4f pcol = town_cols[idx % 5];
                    mesh3d::push_ellipsoid(op_v, op_i, {cx, py_p, zpos - 2.0f}, {2.15f, 2.15f, 2.15f}, {0, elapsed * 0.4f, 0}, 18, 10, pcol, town_mat);
                    mesh3d::push_torus(op_v, op_i, {cx, py_p, zpos - 2.0f}, 3.45f, 0.24f, {0.48f, elapsed * 0.35f, 0.32f}, 26, 6, mango_col, gold_em);
                } else {
                    // Glowing Starlight Obelisk with Hovering Golden Star!
                    float sy = 5.5f + static_cast<float>(idx % 2) * 2.4f;
                    mesh3d::push_cylinder(op_v, op_i, {cx, sy * 0.5f - 6.0f, zpos}, 0.95f, 0.42f, sy * 0.5f + 6.0f, {0,0,0}, 6, berry_col, town_mat);
                    static constexpr float st_r[3] = {0.02f, 0.95f, 0.02f};
                    static constexpr float st_y[3] = {-1.15f, 0.0f, 1.15f};
                    mesh3d::push_lathe(op_v, op_i, {cx, sy + 1.4f + std::sin(elapsed * 2.5f + idx) * 0.35f, zpos}, st_r, st_y, 3, {0, elapsed * 1.8f, 0}, 5, mango_col, gold_em, true);
                }
            } else {
                // CH.6 RAINBOW CROWN CASTLE: FAIRY-TALE 3D CANDY CASTLE TURRETS + GOLDEN CROWN ISLANDS!
                float cy_t = 5.8f + static_cast<float>(idx % 3) * 2.2f;
                mesh3d::push_cylinder(op_v, op_i, {cx, cy_t * 0.5f - 7.0f, zpos}, 1.55f, 1.45f, cy_t * 0.5f + 7.0f, {0,0,0}, 12, cream_col, town_mat);
                mesh3d::push_torus(op_v, op_i, {cx, cy_t, zpos}, 1.68f, 0.24f, {0,0,0}, 16, 6, mango_col, gold_em);
                // Tall Fairy-Tale Pointed Castle Spire + Golden Star Finial!
                mesh3d::push_cylinder(op_v, op_i, {cx, cy_t + 2.15f, zpos}, 1.72f, 0.06f, 2.15f, {0,0,0}, 12, (idx & 1) ? coral_col : berry_col, town_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {cx, cy_t + 4.55f, zpos}, {0.48f, 0.48f, 0.48f}, {0,0,0}, 10, 6, mango_col, gold_em);
            }

            // Soft 3D Fluffy Cloud Puffs floating across daytime biomes (Ch.1, 3, 6)
            if ((m.biome == 0 || m.biome == 2 || m.biome == 5) && (idx % 2) == 0) {
                float cl_x = cx + 4.2f;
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

            if ((o.type == NpdObjType::Spike || o.type == NpdObjType::SpikeTop || o.type == NpdObjType::HoverSpike) && !o.flag && !o.smashed) {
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
            } else if (o.type == NpdObjType::Crusher && !o.flag && !o.smashed) {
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
            } else if (o.type == NpdObjType::Pendulum && !o.flag && !o.smashed) {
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
            } else if (o.type == NpdObjType::PatrolDrone && !o.flag && !o.smashed) {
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
                    if (o.flag) {
                        // REAL 3D RAINBOW CANDY LAUNCH RAMP (x = o.x - kRampLen .. o.x, sloping 0 -> o.h!)
                        float rlen = kRampLen;
                        float rh = o.h;
                        float r_ang = std::atan2(rh, rlen);
                        float diag = std::hypot(rlen, rh);
                        float r_mid_x = o.x - rlen * 0.5f;
                        float r_mid_y = o.y + rh * 0.5f;
                        // Solid stepped cream-pastel wedge under-core so ramp looks chunky & grounded from every angle!
                        for (int st = 0; st < 3; ++st) {
                            float u0 = (static_cast<float>(st) + 0.5f) / 3.0f;
                            float sh = rh * u0 * 0.88f;
                            float sx_st = o.x - rlen * (1.0f - u0);
                            mesh3d::push_beveled_box(op_v, op_i, {sx_st, o.y + sh * 0.5f, 0.0f},
                                                     {rlen * 0.19f, std::max(0.10f, sh * 0.5f), 0.90f}, 0.06f, {0,0,0}, cream_col, toon_mat);
                        }
                        // Angled glossy sky-candy ramp deck + twin mango-gold side curb rails!
                        mesh3d::push_beveled_box(op_v, op_i, {r_mid_x, r_mid_y - 0.04f, 0.0f},
                                                 {diag * 0.50f, 0.085f, 0.98f}, 0.035f, {0, 0, r_ang}, mint_col, toon_mat);
                        for (float rz : {-0.98f, 0.98f}) {
                            mesh3d::push_beveled_box(op_v, op_i, {r_mid_x, r_mid_y + 0.03f, rz},
                                                     {diag * 0.50f, 0.06f, 0.075f}, 0.025f, {0, 0, r_ang}, mango_col, gold_em);
                        }
                        // 3 Animated Glowing Rainbow Up-Chevrons climbing the slope (instant visual affordance!)
                        const Vec4f rc[3] = {coral_col, mango_col, sky_col};
                        const Vec4f re[3] = {coral_em,  gold_em,   sky_em};
                        int lit_r = static_cast<int>(elapsed * 10.0f) % 3;
                        for (int ci = 0; ci < 3; ++ci) {
                            float fu = 0.22f + ci * 0.28f;
                            float cx_r = o.x - rlen * (1.0f - fu);
                            float cy_r = o.y + rh * fu + 0.06f;
                            Vec4f cem = (ci == lit_r) ? Vec4f{re[ci].x * 1.6f, re[ci].y * 1.6f, re[ci].z * 1.6f, 2.0f} : re[ci];
                            mesh3d::push_beveled_box(op_v, op_i, {cx_r, cy_r, 0.0f},
                                                     {0.18f, 0.045f, 0.72f}, 0.02f, {0, 0, r_ang}, rc[ci], cem);
                        }
                    } else if (o.y < 0.25f) {
                        // FLAT HARD VERTICAL SOLID WALL: Clear Coral/Mango Front Bumper Plate ("Press A to Jump!")
                        mesh3d::push_beveled_box(op_v, op_i, {o.x - 0.05f, o.y + o.h * 0.50f, 0.0f},
                                                 {0.07f, o.h * 0.44f, 0.92f}, 0.03f, {0,0,0}, coral_col, toon_mat);
                        mesh3d::push_beveled_box(op_v, op_i, {o.x - 0.10f, o.y + o.h * 0.32f, 0.0f},
                                                 {0.035f, 0.11f, 0.84f}, 0.015f, {0,0,0}, mango_col, gold_em);
                        mesh3d::push_beveled_box(op_v, op_i, {o.x - 0.10f, o.y + o.h * 0.68f, 0.0f},
                                                 {0.035f, 0.11f, 0.84f}, 0.015f, {0,0,0}, mango_col, gold_em);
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
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y, 0.0f}, {0.32f, 0.32f, 0.32f}, {0,0,0}, 14, 8, amber_col, amber_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.58f, 0.075f, {elapsed * 2.8f, elapsed * 3.4f, 0.0f}, 20, 8, snow_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.74f, 0.065f, {-elapsed * 2.2f, 1.1f, elapsed * 2.6f}, 22, 8, indigo_col, toon_mat);
            } else if (o.type == NpdObjType::Barrier || o.type == NpdObjType::BossNode) {
                Vec4f bem = (o.type == NpdObjType::BossNode) ? coral_em : orange_em;
                for (float pz : {-1.25f, 1.25f}) {
                    mesh3d::push_cylinder(op_v, op_i, {o.x, o.y + o.h * 0.5f, pz}, 0.20f, 0.20f, o.h * 0.5f, {0,0,0}, 12, cream_col, toon_mat);
                    mesh3d::push_torus(op_v, op_i, {o.x, o.y + o.h * 0.30f, pz}, 0.25f, 0.06f, {0,0,0}, 14, 6, peach_col, bem);
                    mesh3d::push_torus(op_v, op_i, {o.x, o.y + o.h * 0.70f, pz}, 0.25f, 0.06f, {0,0,0}, 14, 6, peach_col, bem);
                }
                if (!o.flag && !o.smashed) {
                    mesh3d::push_obox(fx_v, fx_i, {o.x, o.y + o.h * 0.5f, 0.0f}, {0.07f, o.h * 0.48f, 1.08f}, {0,0,0}, {1.0f, 0.62f, 0.18f, 0.48f}, {4.0f, 0.0f, 0.0f, 0.0f});
                }
            } else if (o.type == NpdObjType::Crystal && !o.flag) {
                // High-contrast Warm Honey-Gold Star-Gem + Tangerine-Amber Orbit Ring (POPS against blue sky, clouds, ice & galaxy!)
                float bob = std::sin(elapsed * 5.2f + o.phase) * 0.11f;
                static constexpr float cry_r[3] = {0.008f, 0.29f, 0.008f};
                static constexpr float cry_y[3] = {-0.38f, 0.00f, 0.38f};
                mesh3d::push_lathe(op_v, op_i, {o.x, o.y + bob, 0.0f}, cry_r, cry_y, 3,
                                   {0.0f, elapsed * 4.2f + o.phase, 0.0f}, 6, mango_col, gold_em, true);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.38f, 0.048f,
                                   {1.15f, elapsed * 3.4f + o.phase, 0.35f}, 16, 6, amber_col, toon_mat);
            } else if (o.type == NpdObjType::Shard && !o.flag) {
                // Grand Collectible Sun-Star: Fiery Amber-Gold Gem + Crimson-Berry Contrast Halo + Crisp White Ring!
                float bob = std::sin(elapsed * 5.0f + o.x) * 0.16f;
                static constexpr float gem_r[4] = {0.008f, 0.42f, 0.28f, 0.008f};
                static constexpr float gem_y[4] = {-0.54f, 0.02f, 0.26f, 0.54f};
                mesh3d::push_lathe(op_v, op_i, {o.x, o.y + bob, 0.0f}, gem_r, gem_y, 4,
                                   {0.25f, elapsed * 3.6f, 0.0f}, 6, amber_col, gold_em, true);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.62f, 0.068f, {1.2f, elapsed * 2.8f, 0.4f}, 20, 6, coral_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.48f, 0.046f, {-0.8f, -elapsed * 3.2f, 0.6f}, 18, 6, snow_col, toon_mat);
            } else if (o.type == NpdObjType::ShieldPickup && !o.flag) {
                // Bold Emerald-Jewel Bubble Shield + Deep Plum Contrast Ring + Crisp White Ring (NEVER blends into sky!)
                float bob = std::sin(elapsed * 4.6f + o.x) * 0.15f;
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y + bob, 0.0f}, {0.34f, 0.34f, 0.34f}, {0,0,0}, 14, 8, emerald_col, mint_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.54f, 0.064f, {elapsed * 3.2f, elapsed * 2.0f, 0.0f}, 20, 6, snow_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.66f, 0.058f, {-elapsed * 2.4f, 1.57f, elapsed * 2.8f}, 20, 6, indigo_col, toon_mat);
            } else if (o.type == NpdObjType::MagnetPickup && !o.flag) {
                // Vivid Ruby-Magenta Star Magnet + Honey-Gold & Deep Plum Rings!
                float bob = std::sin(elapsed * 5.2f + o.x) * 0.15f;
                static constexpr float mag_r[4] = {0.01f, 0.36f, 0.22f, 0.01f};
                static constexpr float mag_y[4] = {-0.46f, 0.00f, 0.26f, 0.46f};
                mesh3d::push_lathe(op_v, op_i, {o.x, o.y + bob, 0.0f}, mag_r, mag_y, 4, {0.3f, elapsed * 4.5f, 0.0f}, 5, ruby_col, berry_em, true);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.56f, 0.060f, {elapsed * 3.5f, 0.4f, elapsed * 2.1f}, 20, 6, mango_col, gold_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.68f, 0.052f, {-elapsed * 2.8f, 1.4f, 0.0f}, 20, 6, indigo_col, toon_mat);
            } else if (o.type == NpdObjType::Saw && !o.smashed) {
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
            } else if (o.type == NpdObjType::LaserGate && !o.smashed) {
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

        // 4. ADORABLE 3D MARIO-KART "MOCHI-KART" + 5 DRESS-UP SKINS + HANG-GLIDER WINGS + CONTACT SHADOW!
        if (!dead) {
            const Vec4f sakura_col = {1.00f, 0.56f, 0.76f, 0.16f};
            const Vec4f strawb_col = {0.98f, 0.24f, 0.52f, 0.14f}; // Richer juicy strawberry-rose hero body (pops against all skies!)
            const Vec4f lav_col    = {0.66f, 0.36f, 0.98f, 0.14f};

            // Dynamic 3D Ground Contact Drop Shadow (anchors hero kart & makes jump landing height crystal-clear!)
            if (grav > 0.0f) {
                float shadow_y = 0.0f;
                for (const auto& o : objects) {
                    if (o.type != NpdObjType::Block && o.type != NpdObjType::MovingBlock) continue;
                    if (px + 0.45f > o.x && px - 0.45f < o.x + o.w) {
                        float deck = o.y + o.h;
                        if (deck <= py - 0.32f && deck > shadow_y) shadow_y = deck;
                    }
                }
                float h_air = std::clamp(py - 0.55f - shadow_y, 0.0f, 4.5f);
                float sh_s = std::max(0.38f, 1.0f - h_air * 0.14f);
                // Soft plum-violet contact oval (matType=1.0: no road tile, no outline, crisp contact grounding!)
                mesh3d::push_cylinder(op_v, op_i, {px, shadow_y + 0.024f, 0.0f}, 0.78f * sh_s, 0.78f * sh_s, 0.014f,
                                      {0, 0, 0}, 16, {0.26f, 0.20f, 0.46f, 0.90f}, {0.0f, 0.0f, 0.0f, 1.0f});
            }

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
            float kart_pitch = grounded ? (std::sin(elapsed * 16.0f) * 0.022f + wheelie_rad + ramp_pitch) :
                               (djump_spin_timer > 0.0f ? -prot : std::clamp(pvy * 0.025f + wheelie_rad * 0.45f + ramp_pitch * 0.5f, -0.35f, 0.56f));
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
            float spin_t = elapsed * 8.5f + d.x * 1.3f;
            mesh3d::push_beveled_box(op_v, op_i, {d.x, d.y, d.z}, {d.size, d.size * 0.65f, d.size * 0.85f}, d.size * 0.25f,
                                     {spin_t, spin_t * 1.3f, spin_t * 0.7f}, {d.r, d.g, d.b, 0.18f}, toon_mat);
        }
        // Physically smashed 3D candy-obstacle chunks blasting forward, tumbling & bouncing off the track!
        for (const auto& sc : smash_chunks) {
            float al = std::clamp(sc.life / std::max(sc.max_life, 0.01f), 0.0f, 1.0f);
            float s = sc.size * (0.35f + 0.65f * std::min(1.0f, al * 2.5f));
            mesh3d::push_beveled_box(op_v, op_i, {sc.x, sc.y, sc.z}, {s, s * 0.72f, s * 0.85f}, s * 0.25f,
                                     {sc.rx, sc.ry, sc.rz}, {sc.r, sc.g, sc.b, 0.16f}, toon_mat);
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

        // 7. Smooth Nausea-Free Spherical Orbit Camera (Side <-> Elevated Centered Mario-Kart 3D Chase Cam)
        // Uses smoothstep azimuth rotation around the kart at constant comfortable orbit radius (zero diagonal track clipping, zero dizzy beat-zoom!)
        float blend = std::clamp(cam_chase_blend.value, 0.0f, 1.0f);
        float s = blend * blend * (3.0f - 2.0f * blend);
        float cy = cam_y_spring.value;
        float b_kick = std::clamp(boost_fov_spring.value, 0.0f, 1.0f);
        float sh_x = (shake > 0.005f) ? (std::sin(elapsed * 140.0f) * shake * 0.16f) : 0.0f;
        float sh_y = (shake > 0.005f) ? (std::cos(elapsed * 165.0f) * shake * 0.15f) : 0.0f;
        float turbo_rumble = (b_trail > 0.05f) ? (std::sin(elapsed * 88.0f) * 0.024f * b_trail) : 0.0f;

        float theta = s * 1.5707963f; // 0 deg (Side) -> 90 deg (Centered Rear Chase)
        // Subtle, silky speed pull-back (0.25m side / 0.45m chase) — ZERO jarring zoom-out pop!
        float orbit_r = 12.6f * (1.0f - s) + 8.2f * s + b_kick * (0.25f * (1.0f - s) + 0.45f * s);
        float anchor_x = px + (2.3f - b_kick * 0.30f) * (1.0f - s);

        out_eye = {
            anchor_x - std::sin(theta) * orbit_r + sh_x * (1.0f - s),
            (3.10f + cy * 0.24f) * (1.0f - s) + (4.55f + cy * 0.42f) * s + sh_y + turbo_rumble,
            std::cos(theta) * orbit_r + sh_x * 0.25f * s
        };
        Vec3f side_tgt{px + 3.1f + b_kick * 0.35f, 1.68f + cy * 0.24f + sh_y * 0.3f, 0.0f};
        Vec3f chase_tgt{px + 13.0f + b_kick * 0.65f, 1.55f + cy * 0.25f + sh_y * 0.2f, 0.0f};
        out_tgt = {
            side_tgt.x + (chase_tgt.x - side_tgt.x) * s,
            side_tgt.y + (chase_tgt.y - side_tgt.y) * s,
            0.0f
        };
    }
};

} // namespace adrenoforge
