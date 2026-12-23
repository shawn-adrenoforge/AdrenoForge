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
    { 1, 1, "01 NEON AWAKENING",      1, 110.0f, 170.0f, 0.96f, 0, false, false, false, false, false, false, false, false, false},
    { 2, 1, "02 MAGLEV LEAP",         1, 118.0f, 175.0f, 1.00f, 0, false, false, false, false, false, false, false, false, false},
    { 3, 1, "03 SHIELD BREAKER",      2, 124.0f, 180.0f, 1.03f, 0, false, false, false, true,  false, false, false, false, false},
    { 4, 2, "04 GOLDEN GYRO",         2, 126.0f, 180.0f, 1.06f, 1, false, false, false, true,  true,  false, false, false, false},
    { 5, 2, "05 SKYFALL SLAM",        3, 130.0f, 184.0f, 1.08f, 1, false, false, false, true,  true,  true,  false, false, false},
    { 6, 2, "06 HARBOR OVERCLOCK",    3, 134.0f, 188.0f, 1.11f, 1, false, false, false, true,  true,  true,  false, false, false},
    { 7, 3, "07 STARGATE LAUNCH",     3, 132.0f, 185.0f, 1.12f, 2, false, true,  false, false, true,  false, false, false, false},
    { 8, 3, "08 SAWBLADE SYMPHONY",   4, 138.0f, 190.0f, 1.15f, 2, false, true,  false, true,  false, false, true,  false, false},
    { 9, 3, "09 DUAL-FORM BLITZ",     4, 142.0f, 195.0f, 1.18f, 2, false, true,  false, true,  true,  true,  true,  false, false},
    {10, 4, "10 INVERTED HORIZON",    4, 144.0f, 190.0f, 1.20f, 3, false, false, true,  false, true,  false, false, false, false},
    {11, 4, "11 MIRROR CORRIDOR",     5, 148.0f, 195.0f, 1.23f, 3, false, false, true,  true,  true,  true,  false, false, false},
    {12, 4, "12 REACTOR MELTDOWN",    5, 152.0f, 200.0f, 1.26f, 3, true,  true,  true,  true,  true,  true,  true,  true,  false},
    {13, 5, "13 CHAIN SHATTER",       5, 155.0f, 195.0f, 1.28f, 4, false, false, false, true,  true,  true,  false, false, false},
    {14, 5, "14 PHANTOM SPLIT",       5, 160.0f, 200.0f, 1.31f, 4, false, true,  true,  true,  true,  false, true,  false, false},
    {15, 5, "15 EMP TEMPEST",         5, 166.0f, 205.0f, 1.34f, 4, true,  true,  true,  true,  true,  true,  true,  true,  false},
    {16, 6, "16 SUB-ZERO OVERCLOCK",  6, 168.0f, 205.0f, 1.36f, 5, false, true,  true,  true,  true,  true,  true,  true,  false},
    {17, 6, "17 NEON RHAPSODY BOSS",  6, 172.0f, 215.0f, 1.38f, 5, true,  true,  false, true,  true,  true,  true,  true,  true },
    {18, 6, "18 PULSE OMEGA",         6, 176.0f, 225.0f, 1.42f, 5, true,  true,  true,  true,  true,  true,  true,  true,  true }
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
    MagnetPickup  // Violet-Gold Hyper-Magnet Core (6.5s crystal magnet + instant dash reset + 2x combo)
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
    float dash_cd = 0.0f;
    bool slamming = false;
    bool has_shield = false;      // Emerald Aegis Shield Core (absorbs 1 fatal impact!)
    float invuln_timer = 0.0f;
    float magnet_timer = 0.0f;    // Hyper-Magnet Pulse Field (pulls nearby Pulse Crystals!)
    int crystals_collected = 0;
    int perfect_beats = 0;
    float beat_flash_timer = 0.0f;
    float synced_beat_phase = -1.0f; // >=0 when driven sample-accurately by AAudio PCM clock!
    bool dead = false;
    float dead_timer = 0.0f;
    bool cleared = false;

    // 3-Minute Campaign Progression, Checkpoints & Boss
    bool practice_mode = false;
    bool iron_pulse_1cc = true; // True until player hits a relay/dies
    bool chase_camera = false;
    int attempt = 1;
    int score = 0;
    int combo = 1;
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

    // Real Jolt SliderConstraint piston for tactile mechanical recoil
    uint32_t jolt_piston_body = 0xFFFFFFFFu;

    std::string banner = "LV.01 NEON AWAKENING";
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

    void emit_shock_ring(float x, float y, float z, float max_r, float cr, float cg, float cb, float life = 0.38f) {
        if (shock_rings.size() >= 14) shock_rings.erase(shock_rings.begin());
        shock_rings.push_back({x, y, z, 0.25f, max_r, life, life, cr, cg, cb});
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
        if (particles.size() >= 420) particles.erase(particles.begin());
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
        speed = kBaseSpeed * m.speed_scale;
        course_len = speed * m.duration_sec; // Exact 2:50 - 3:45 full-length 5-Act course!
        chase_camera = m.default_chase_cam;
        attempt = 1;
        iron_pulse_1cc = true;
        checkpoints.clear();
        build_5act_course(m);
        reset_to_checkpoint(false, phys);
        banner = std::string(m.name) + " · " + std::to_string(static_cast<int>(m.bpm)) + " BPM";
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
        coyote_timer = grounded ? 0.085f : 0.0f;
        jump_hold_timer = 0.0f;
        jump_buffer = 0.0f;
        jump_holding_active = false;
        is_high_jumping = false;
        air_jumps_left = 1;
        djump_spin_timer = 0.0f;
        double_jumped = false;
        dash_timer = 0.0f;
        dash_cd = 0.0f;
        slamming = false;
        invuln_timer = 0.0f;
        magnet_timer = 0.0f;
        beat_flash_timer = 0.0f;
        dead = false;
        dead_timer = 0.0f;
        cleared = false;
        hitstop_timer = 0.0f;
        shake = 0.0f;
        wing_flare_spring.reset(0.0f);
        cam_y_spring.reset(py);
        cam_chase_blend.reset(chase_camera ? 1.0f : 0.0f);
        trail.clear();
        shock_rings.clear();
        if (!use_cp) {
            score = 0;
            combo = 1;
            shards_collected = 0;
            crystals_collected = 0;
            perfect_beats = 0;
            has_shield = false;
            boss_hp = boss_max_hp;
            for (auto& o : objects) {
                if (o.type == NpdObjType::Barrier || o.type == NpdObjType::Shard ||
                    o.type == NpdObjType::Orb || o.type == NpdObjType::BossNode ||
                    o.type == NpdObjType::Crystal || o.type == NpdObjType::ShieldPickup ||
                    o.type == NpdObjType::MagnetPickup) {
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

    // Deterministic 5-Act Full ~3-Minute Level Generator with Moving 3D Obstacles & 4 Distinct Reward Items!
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

        const float beat_dx = speed * (60.0f / m.bpm); // World meters per single musical beat
        const float act2_x = course_len * 0.20f;
        const float act3_x = course_len * 0.42f;
        const float act4_x = course_len * 0.62f;
        const float act5_x = course_len * 0.80f;

        // Place 2 Auto Relay Checkpoints at 42% (Act 3) & 80% (Act 5) for zero-frustration 3-minute pacing!
        objects.push_back({NpdObjType::RelayGate, act3_x - beat_dx * 2.0f, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, act3_x - beat_dx * 2.0f, 0.0f});
        objects.push_back({NpdObjType::RelayGate, act5_x - beat_dx * 2.0f, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false, act5_x - beat_dx * 2.0f, 0.0f});

        // Place 3 High-Risk Gold Beat Shards across Act 2, Act 4, Act 5 (Double-Jump high-arc rewards!)
        const float shard_xs[3] = { course_len * 0.31f, course_len * 0.71f, course_len * 0.90f };
        for (int s = 0; s < 3; ++s) {
            objects.push_back({NpdObjType::Shard, shard_xs[s], 4.10f, 0.8f, 0.8f, 4.10f, 0.0f, 0.0f, false, shard_xs[s], static_cast<float>(s)});
        }

        // Act 3 Form-Shift Portals (Valkyrie Ship or Anti-Grav Reactor)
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

        // Opening Showcase Set-Pieces (x = 16 .. 68m): immediately show moving obstacles + rich 3D shapes + all 4 rewards!
        add_crystal_arc(14.5f, 1.3f, 2.85f, 4, 1.35f);
        objects.push_back({NpdObjType::HoverSpike, 18.0f, 0.0f, 1.0f, 1.35f, 0.0f, 1.85f, 2.2f, false, 18.0f, 0.0f});
        objects.push_back({NpdObjType::MovingBlock, 27.0f, 1.45f, 4.6f, 0.55f, 1.45f, 0.65f, 2.1f, false, 27.0f, 0.5f});
        objects.push_back({NpdObjType::ShieldPickup, 31.5f, 3.65f, 0.85f, 0.85f, 3.65f, 0.0f, 0.0f, false, 31.5f, 0.0f});
        objects.push_back({NpdObjType::Pendulum, 42.0f, 2.2f, 1.2f, 1.2f, 5.85f, 0.68f, 2.4f, false, 42.0f, 0.0f});
        add_crystal_arc(40.0f, 1.15f, 1.85f, 4, 1.25f);
        objects.push_back({NpdObjType::MagnetPickup, 51.0f, 3.80f, 0.85f, 0.85f, 3.80f, 0.0f, 0.0f, false, 51.0f, 0.0f});
        objects.push_back({NpdObjType::PatrolDrone, 54.5f, 2.15f, 1.2f, 0.8f, 2.15f, 1.05f, 2.8f, false, 54.5f, 1.2f});
        objects.push_back({NpdObjType::Crusher, 66.0f, 2.6f, 1.6f, 2.8f, 5.75f, 2.75f, m.bpm / 60.0f, false, 66.0f, 0.0f});
        add_crystal_arc(63.5f, 1.10f, 2.40f, 5, 1.30f);

        // Populate every 2.5-3.6 beats along the full ~3-minute course with dynamic moving obstacles & reward ribbons!
        float x = 76.0f;
        int boss_nodes_placed = 0;
        int setpiece_idx = 0;
        while (x < course_len - 16.0f) {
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
            float spacing_beats = (x > act4_x) ? 2.5f : (x > act2_x ? 3.0f : 3.5f);
            if (m.stars >= 5) spacing_beats *= 0.88f;
            setpiece_idx++;

            // Periodic Emerald Shield & Violet-Gold Hyper-Magnet powerups along the 3-minute journey!
            if ((setpiece_idx % 9) == 0) {
                objects.push_back({NpdObjType::ShieldPickup, x - beat_dx * 0.8f, 3.70f, 0.85f, 0.85f, 3.70f, 0.0f, 0.0f, false, x - beat_dx * 0.8f, 0.0f});
            } else if ((setpiece_idx % 11) == 0) {
                objects.push_back({NpdObjType::MagnetPickup, x - beat_dx * 0.8f, 3.85f, 0.85f, 0.85f, 3.85f, 0.0f, 0.0f, false, x - beat_dx * 0.8f, 0.0f});
            }

            if (in_ship_zone) {
                bool ceil_mount = (r > 0.5f);
                float sy = ceil_mount ? 3.55f : 1.40f;
                float amp = m.has_moving_saw ? 0.90f : 0.45f;
                objects.push_back({NpdObjType::Saw, x, sy, 2.0f, 2.0f, sy, amp, 2.4f + m.stars * 0.15f, ceil_mount, x, r * 6.28f});
                add_crystal_arc(x - 1.5f, ceil_mount ? 1.4f : 3.5f, ceil_mount ? 1.7f : 3.8f, 3, 1.4f);
                if (m.has_barrier && r > 0.72f) {
                    objects.push_back({NpdObjType::Barrier, x + beat_dx * 1.4f, 1.15f, 0.6f, 2.6f, 1.15f, 0.0f, 0.0f, false, x + beat_dx * 1.4f, 0.0f});
                }
            } else if (in_grav_zone) {
                objects.push_back({NpdObjType::SpikeTop, x, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false, x, 0.0f});
                add_crystal_arc(x - 1.5f, 2.8f, 1.9f, 3, 1.4f);
                if (r > 0.62f) {
                    objects.push_back({NpdObjType::PatrolDrone, x + beat_dx * 1.1f, 2.4f, 1.2f, 0.8f, 2.4f, 1.1f, 2.8f, false, x + beat_dx * 1.1f, r * 6.28f});
                }
            } else {
                if (m.has_boss && boss_nodes_placed < boss_max_hp && x > act2_x + boss_nodes_placed * (course_len * 0.11f)) {
                    objects.push_back({NpdObjType::BossNode, x, 1.2f, 0.8f, 2.6f, 1.2f, 0.0f, 0.0f, false, x, 0.0f});
                    boss_nodes_placed++;
                } else if (m.has_barrier && r < 0.14f) {
                    // Breakable Laser Shield + Double-Jump bonus crystal ribbon behind it!
                    objects.push_back({NpdObjType::Barrier, x, 0.0f, 0.6f, 2.8f, 0.0f, 0.0f, 0.0f, false, x, 0.0f});
                    add_crystal_arc(x + 1.5f, 1.5f, 3.4f, 4, 1.2f);
                } else if (r < 0.27f) {
                    // Swinging Plasma Mace Pendulum + low/high crystal decision!
                    objects.push_back({NpdObjType::Pendulum, x, 2.2f, 1.2f, 1.2f, 5.85f, 0.65f + m.stars * 0.03f, 2.3f + m.stars * 0.18f, false, x, r * 6.28f});
                    add_crystal_arc(x - 1.8f, 1.2f, 2.6f, 4, 1.2f);
                } else if (r < 0.39f) {
                    // Beat-Synced Hydraulic Crusher Pillar descending from overhead gantry!
                    objects.push_back({NpdObjType::Crusher, x, 2.6f, 1.6f, 2.8f, 5.75f, 2.75f, m.bpm / 60.0f, false, x, (setpiece_idx & 1) ? 3.14159f : 0.0f});
                    add_crystal_arc(x - 1.8f, 1.1f, 2.2f, 4, 1.2f);
                } else if (r < 0.51f) {
                    // Rail-Sliding Patrol Laser Turret (moves horizontally along glowing rail!)
                    objects.push_back({NpdObjType::HoverSpike, x, 0.0f, 1.0f, 1.35f, 0.0f, 1.95f, 2.1f + m.stars * 0.16f, false, x, r * 6.28f});
                    add_crystal_arc(x - 2.0f, 1.5f, 3.3f, 4, 1.35f);
                } else if (r < 0.63f) {
                    // Hovering Winged Patrol Drone + optional Golden Gyro Orb above!
                    objects.push_back({NpdObjType::PatrolDrone, x, 2.25f, 1.2f, 0.8f, 2.25f, 1.10f, 2.6f + m.stars * 0.15f, false, x, r * 6.28f});
                    if (m.has_orb) {
                        objects.push_back({NpdObjType::Orb, x + 0.5f, 3.85f, 1.4f, 1.4f, 3.85f, 0.0f, 0.0f, false, x + 0.5f, 0.0f});
                    }
                    add_crystal_arc(x - 1.5f, 1.0f, 1.4f, 3, 1.4f);
                } else if (r < 0.75f) {
                    // Gliding Maglev Sky-Platform (Vertical Moving Elevator Deck!) + crystal trail
                    objects.push_back({NpdObjType::MovingBlock, x, 1.75f, 4.8f, 0.58f, 1.75f, 0.82f, 2.0f + m.stars * 0.12f, false, x, r * 6.28f});
                    add_crystal_arc(x + 0.6f, 2.8f, 4.1f, 4, 1.15f);
                    x += 4.2f;
                } else if (r < 0.86f) {
                    // Hydraulic Golden Catapult over twin plasma turrets + soaring double-jump crystal arc!
                    NpdObjType ptype = (m.has_slam_pad && r > 0.80f) ? NpdObjType::SuperPad : NpdObjType::Pad;
                    objects.push_back({ptype, x, 0.0f, 1.5f, 0.35f, 0.0f, 0.0f, 0.0f, false, x, 0.0f});
                    objects.push_back({NpdObjType::Spike, x + 3.0f, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false, x + 3.0f, 0.0f});
                    objects.push_back({NpdObjType::Spike, x + 4.35f, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false, x + 4.35f, 0.0f});
                    add_crystal_arc(x + 1.4f, 2.4f, 4.3f, 5, 1.25f);
                    x += beat_dx * 1.4f;
                } else if (m.has_laser_gate && r > 0.93f) {
                    objects.push_back({NpdObjType::LaserGate, x, 0.0f, 0.6f, 2.8f, 0.0f, 0.0f, m.bpm / 60.0f, false, x, 0.0f});
                } else {
                    // Classic High Maglev Deck + static plasma turret guard
                    float h = (m.id == 1 && x < act2_x) ? 1.45f : 2.10f;
                    objects.push_back({NpdObjType::Block, x, 0.0f, 4.8f, h, 0.0f, 0.0f, 0.0f, false, x, 0.0f});
                    add_crystal_arc(x + 0.6f, h + 0.85f, h + 1.65f, 4, 1.1f);
                    x += 4.2f;
                }
            }
            x += beat_dx * spacing_beats;
        }
    }

    void trigger_dash(Physics3DWorld* phys) {
        if (dead || dash_cd > 0.0f || dash_timer > 0.0f) return;
        bool on_beat = is_on_beat();
        dash_timer = on_beat ? 0.22f : 0.19f;
        dash_cd = 1.15f;
        pvy = 0.0f;
        slamming = false;
        sfx_queue.push_back({"sfx_dash", 0.85f, on_beat ? 1.38f : 1.25f});
        if (on_beat) {
            perfect_beats++;
            combo = std::min(8, combo + 1);
            score += 120 * combo;
            beat_flash_timer = 0.32f;
            sfx_queue.push_back({"sfx_beat_perfect", 0.68f, 1.0f});
            emit_shock_ring(px, py, 0.0f, 1.95f, 1.0f, 0.82f, 0.08f, 0.34f);
            banner = "PERFECT BEAT DASH! x" + std::to_string(combo);
            banner_timer = 0.95f;
        }
        emit_burst(px, py, 0.0f, 1.0f, 0.65f, 0.05f, 24, 9.0f, 0.14f, 0.42f, -2.0f);
        if (phys && jolt_piston_body != 0xFFFFFFFFu) {
            phys->impulse_body(jolt_piston_body, {0.0f, 220.0f, 0.0f});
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

    void kill_player(Physics3DWorld* phys) {
        if (dead || invuln_timer > 0.0f) return;
        // Emerald Aegis Shield absorbs 1 fatal crash with dramatic hitstop + invulnerability!
        if (has_shield) {
            has_shield = false;
            invuln_timer = 1.15f;
            hitstop_timer = 0.045f;
            shake = 0.30f;
            air_jumps_left = 1; // Bonus recovery air jump!
            sfx_queue.push_back({"sfx_shield_break", 0.95f, 1.0f});
            emit_shock_ring(px, py, 0.0f, 2.65f, 0.10f, 0.98f, 0.58f, 0.45f);
            emit_burst(px, py, 0.0f, 0.10f, 0.98f, 0.58f, 44, 10.5f, 0.15f, 0.52f, -8.0f);
            banner = "AEGIS SHIELD ABSORBED HIT! (+AIR JUMP)";
            banner_timer = 1.4f;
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

        if (shake > 0.0f) shake = std::max(0.0f, shake - dt * 1.5f);
        if (jump_buffer > 0.0f) jump_buffer = std::max(0.0f, jump_buffer - dt);
        if (dash_cd > 0.0f) dash_cd = std::max(0.0f, dash_cd - dt);
        if (banner_timer > 0.0f) banner_timer = std::max(0.0f, banner_timer - dt);
        if (djump_spin_timer > 0.0f) djump_spin_timer = std::max(0.0f, djump_spin_timer - dt);
        if (invuln_timer > 0.0f) invuln_timer = std::max(0.0f, invuln_timer - dt);
        if (magnet_timer > 0.0f) magnet_timer = std::max(0.0f, magnet_timer - dt);
        if (beat_flash_timer > 0.0f) beat_flash_timer = std::max(0.0f, beat_flash_timer - dt);

        // Animate ALL dynamic moving 3D obstacles + Hyper-Magnet crystal attraction!
        const float bp = current_beat_phase();
        for (auto& o : objects) {
            if (o.x < px - 18.0f || o.x > px + 62.0f) continue;
            if (o.type == NpdObjType::Saw && o.amp > 0.01f) {
                o.y = o.base_y + std::sin(elapsed * o.freq + o.phase) * o.amp;
            } else if (o.type == NpdObjType::HoverSpike) {
                // Smooth rail-sliding patrol laser turret!
                o.x = o.base_x + std::sin(elapsed * o.freq + o.phase) * o.amp;
            } else if (o.type == NpdObjType::PatrolDrone) {
                // Hovering winged security interceptor drone bobbing in patrol altitude + micro-sway
                o.y = o.base_y + std::sin(elapsed * o.freq + o.phase) * o.amp;
                o.x = o.base_x + std::cos(elapsed * o.freq * 0.7f + o.phase) * 0.75f;
            } else if (o.type == NpdObjType::MovingBlock) {
                // Smoothly gliding vertical maglev sky-platform
                o.y = o.base_y + std::sin(elapsed * o.freq + o.phase) * o.amp;
            } else if (o.type == NpdObjType::Crusher) {
                // Beat-synced hydraulic crusher: slams down sharply on strong beat, retracts cleanly on offbeat!
                float cyc = std::sin(elapsed * o.freq * 3.14159f + o.phase);
                float slam_u = std::clamp((cyc + 0.15f) * 1.45f, 0.0f, 1.0f);
                o.y = o.base_y - slam_u * o.amp; // Bottom face of crusher head!
            } else if (o.type == NpdObjType::Pendulum) {
                // Swinging plasma mace pendulum hanging from gantry pivot (base_x, base_y=5.85) with L=3.65m!
                float th = std::sin(elapsed * o.freq + o.phase) * o.amp;
                const float L = 3.65f;
                o.x = o.base_x + std::sin(th) * L;
                o.y = o.base_y - std::cos(th) * L;
            } else if (o.type == NpdObjType::Crystal && !o.flag && magnet_timer > 0.0f) {
                // Hyper-Magnet pulls all nearby Pulse Crystals directly into Aegis-IX!
                float dx = px - o.x;
                float dy = py - o.y;
                float dist = std::hypot(dx, dy);
                if (dist < 7.8f && dist > 0.05f) {
                    float pull = 28.0f * dt;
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

        // Update 3D particles with wet highway bounce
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
        float cur_spd = (dash_timer > 0.0f) ? (speed * 2.15f) : speed;
        px += cur_spd * dt;
        if (dash_timer > 0.0f) dash_timer -= dt;

        // Critically damped mechanical wing petal flare (pops wide on double jump & dash!)
        float tgt_flare = (dash_timer > 0.0f) ? 1.8f :
                          (djump_spin_timer > 0.0f ? 1.65f :
                          (grounded ? 0.0f : (is_high_jumping ? 1.35f : 0.45f)));
        wing_flare_spring.update(tgt_flare, dt, 7.8f, 0.70f);

        // Continuous plasma exhaust particles
        float pr = (dash_timer > 0.0f) ? 1.0f : (double_jumped ? 1.0f : (is_high_jumping ? 1.0f : (grav > 0.0f ? 0.0f : 1.0f)));
        float pg = (dash_timer > 0.0f) ? 0.45f : (double_jumped ? 0.85f : (is_high_jumping ? 0.82f : (grav > 0.0f ? 0.95f : 0.14f)));
        float pb = (dash_timer > 0.0f) ? 0.05f : (double_jumped ? 0.12f : (is_high_jumping ? 0.08f : (grav > 0.0f ? 1.0f : 0.56f)));
        emit_particle(px - 0.5f, py + (rand01() - 0.5f) * 0.2f, (rand01() - 0.5f) * 0.3f,
                      -cur_spd * 0.3f, (rand01() - 0.5f) * 1.8f, (rand01() - 0.5f) * 1.4f,
                      pr, pg, pb, (is_high_jumping || double_jumped) ? 0.14f : 0.10f, 0.26f, -3.0f);

        if (dash_timer <= 0.0f) {
            if (!ship_mode) {
                if (grounded) coyote_timer = 0.085f;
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
                    sfx_queue.push_back({"sfx_slash", 0.55f, on_beat ? 1.48f : 1.35f});
                    if (on_beat) {
                        perfect_beats++;
                        score += 80 * combo;
                        beat_flash_timer = 0.24f;
                        sfx_queue.push_back({"sfx_beat_perfect", 0.52f, 1.0f});
                        emit_shock_ring(px, py - 0.32f * grav, 0.0f, 1.35f, 1.0f, 0.84f, 0.10f, 0.30f);
                    }
                    emit_burst(px, py - 0.35f * grav, 0.0f, 0.0f, 0.96f, 1.0f, 14, 5.2f, 0.11f, 0.32f, -14.0f);
                } else if (jump_buffer > 0.0f && !grounded && coyote_timer <= 0.0f && air_jumps_left > 0) {
                    // SCHEME A: TACTICAL JET DOUBLE JUMP (Velocity Reset + 360 Spin + 3D Shockwave Ring + Beat Sync!)
                    bool on_beat = is_on_beat();
                    air_jumps_left--;
                    pvy = (on_beat ? 15.2f : 13.8f) * grav; // Clean Velocity Reset (consistent arc from rise OR fall!)
                    jump_hold_timer = 0.09f;                // Slight hold control on 2nd jump apex
                    jump_holding_active = in.jump_down;
                    is_high_jumping = on_beat;
                    double_jumped = true;
                    djump_spin_timer = 0.30f;               // Flashy 360-deg aerial spin!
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
                        emit_burst(px, py - 0.25f * grav, 0.0f, 1.0f, 0.84f, 0.08f, 30, 8.2f, 0.14f, 0.42f, -8.0f);
                        banner = "PERFECT BEAT DOUBLE JUMP! x" + std::to_string(combo);
                        banner_timer = 1.0f;
                    } else {
                        emit_shock_ring(px, py - 0.25f * grav, 0.0f, 1.75f, 0.08f, 0.96f, 1.0f, 0.34f);
                        emit_burst(px, py - 0.25f * grav, 0.0f, 0.08f, 0.96f, 1.0f, 22, 6.8f, 0.13f, 0.38f, -10.0f);
                    }
                }

                // Long-Hold Ion Boosted High Jump (active ONLY for the current jump, cleared on release or landing!)
                if (jump_holding_active && in.jump_down && jump_hold_timer > 0.0f && !grounded && !slamming) {
                    jump_hold_timer -= dt;
                    pvy += (double_jumped ? 14.0f : 32.0f) * grav * dt;
                    if (!double_jumped && jump_hold_timer < 0.13f && !is_high_jumping) {
                        is_high_jumping = true;
                        sfx_queue.push_back({"sfx_pickup", 0.65f, 1.3f});
                        emit_burst(px, py - 0.3f * grav, 0.0f, 1.0f, 0.80f, 0.05f, 18, 6.0f, 0.13f, 0.36f, -8.0f);
                    }
                } else if (!in.jump_down) {
                    jump_hold_timer = 0.0f;
                    jump_holding_active = false;
                }
                pvy -= 48.0f * grav * dt;
                py += pvy * dt;
                if (!grounded) {
                    float spin_v = (djump_spin_timer > 0.0f) ? 21.0f : (is_high_jumping ? 7.8f : 5.2f);
                    prot += spin_v * grav * dt;
                } else {
                    float snap = std::round(prot / 1.5707963f) * 1.5707963f;
                    prot += (snap - prot) * std::min(1.0f, dt * 24.0f);
                }
            } else {
                float acc = in.jump_down ? 30.0f : -26.0f;
                pvy = std::clamp(pvy + acc * grav * dt, -9.2f, 9.2f);
                py += pvy * dt;
                prot = std::atan2(pvy, speed) * 0.85f;
                grounded = false;
                jump_holding_active = false;
            }
        }

        // Floor & Ceiling bounds
        if (py <= 0.55f) {
            py = 0.55f;
            if (grav > 0.0f) {
                if (!prev_grounded && slamming) {
                    shake = 0.22f;
                    emit_shock_ring(px, 0.14f, 0.0f, 2.2f, 0.0f, 0.96f, 1.0f, 0.36f);
                    emit_burst(px, 0.12f, 0.0f, 0.0f, 0.96f, 1.0f, 28, 8.5f, 0.13f, 0.38f, -8.0f);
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

        // Collisions against active window of objects, moving hazards & 4 collectible rewards!
        for (auto& o : objects) {
            if (o.x < px - 7.0f || o.x > px + 9.0f) continue;

            if (o.type == NpdObjType::RelayGate && !o.flag && px >= o.x) {
                o.flag = true;
                checkpoints.push_back({o.x, 0.55f, ship_mode, grav, true});
                sfx_queue.push_back({"sfx_pickup", 0.85f, 1.15f});
                emit_burst(o.x, py, 0.0f, 0.1f, 0.96f, 0.6f, 34, 8.0f, 0.14f, 0.5f, -4.0f);
                banner = "RELAY CHECKPOINT REACHED!";
                banner_timer = 1.6f;
            } else if (o.type == NpdObjType::Crystal && !o.flag && std::hypot(px - o.x, py - o.y) < 1.15f) {
                // Reward 1: Pulse Crystal (rising pentatonic chime + score + combo!)
                o.flag = true;
                crystals_collected++;
                score += 60 * combo;
                if ((crystals_collected % 6) == 0) combo = std::min(8, combo + 1);
                float scale_pitch = 0.95f + static_cast<float>(crystals_collected % 5) * 0.12f;
                sfx_queue.push_back({"sfx_crystal", 0.58f, scale_pitch});
                emit_burst(o.x, o.y, 0.0f, 0.08f, 0.96f, 1.0f, 12, 5.2f, 0.11f, 0.32f, -4.0f);
            } else if (o.type == NpdObjType::Shard && !o.flag && std::hypot(px - o.x, py - o.y) < 1.25f) {
                // Reward 2: Gold Beat Shard (3 per stage mastery reward!)
                o.flag = true;
                shards_collected++;
                combo = std::min(8, combo + 1);
                score += 250 * combo;
                sfx_queue.push_back({"sfx_beat_perfect", 0.90f, 1.2f});
                emit_shock_ring(o.x, o.y, 0.0f, 2.0f, 1.0f, 0.84f, 0.10f, 0.38f);
                emit_burst(o.x, o.y, 0.0f, 1.0f, 0.82f, 0.08f, 26, 7.0f, 0.14f, 0.45f, -4.0f);
                banner = "GOLD BEAT SHARD " + std::to_string(shards_collected) + " / 3!";
                banner_timer = 1.3f;
            } else if (o.type == NpdObjType::ShieldPickup && !o.flag && std::hypot(px - o.x, py - o.y) < 1.30f) {
                // Reward 3: Emerald Aegis Shield Core (absorbs 1 fatal impact!)
                o.flag = true;
                has_shield = true;
                score += 200 * combo;
                sfx_queue.push_back({"sfx_overdrive", 0.80f, 1.35f});
                emit_shock_ring(o.x, o.y, 0.0f, 2.1f, 0.10f, 0.98f, 0.58f, 0.42f);
                emit_burst(o.x, o.y, 0.0f, 0.10f, 0.98f, 0.58f, 28, 7.5f, 0.14f, 0.45f, -3.0f);
                banner = "AEGIS QUANTUM SHIELD ONLINE!";
                banner_timer = 1.4f;
            } else if (o.type == NpdObjType::MagnetPickup && !o.flag && std::hypot(px - o.x, py - o.y) < 1.30f) {
                // Reward 4: Violet-Gold Hyper-Magnet Core (6.5s crystal pull + instant Dash reset + 2x Overdrive!)
                o.flag = true;
                magnet_timer = 6.5f;
                dash_cd = 0.0f;
                air_jumps_left = 1;
                combo = std::min(8, combo + 2);
                score += 300 * combo;
                sfx_queue.push_back({"sfx_beat_perfect", 0.88f, 1.05f});
                emit_shock_ring(o.x, o.y, 0.0f, 2.3f, 0.92f, 0.25f, 1.0f, 0.42f);
                emit_burst(o.x, o.y, 0.0f, 0.92f, 0.25f, 1.0f, 32, 8.2f, 0.14f, 0.48f, -3.0f);
                banner = "HYPER-MAGNET OVERDRIVE + DASH RESET!";
                banner_timer = 1.5f;
            } else if ((o.type == NpdObjType::Barrier || o.type == NpdObjType::BossNode) && !o.flag &&
                       std::fabs(px - o.x) < 0.78f && py > o.y && py < o.y + o.h) {
                if (dash_timer > 0.0f) {
                    o.flag = true;
                    dash_cd = 0.0f;      // Instant Dash Reset!
                    air_jumps_left = 1;  // Scheme A: Instant Double-Jump Refresh on Shield Break!
                    hitstop_timer = 0.038f;
                    shake = 0.28f;
                    combo = std::min(8, combo + 1);
                    score += 500 * combo;
                    if (o.type == NpdObjType::BossNode && boss_hp > 0) boss_hp--;
                    sfx_queue.push_back({"sfx_hit_heavy", 0.95f, 1.15f});
                    emit_shock_ring(o.x, py, 0.0f, 2.5f, 1.0f, 0.52f, 0.05f, 0.40f);
                    emit_burst(o.x, py, 0.0f, 1.0f, 0.45f, 0.04f, 52, 11.5f, 0.15f, 0.55f, -14.0f);
                    if (phys) phys->spawn_debris_burst(o.x, py, 0.0f, 10, 1.0f, 0.48f, 0.06f, 2.6f, 10.5f, 0.14f);
                    banner = (o.type == NpdObjType::BossNode) ? "BOSS CORE STRIKE · AIR JUMP RESET!" : "SHIELD BREAK · DASH & AIR JUMP RESET!";
                    banner_timer = 1.4f;
                } else {
                    kill_player(phys);
                }
            } else if (o.type == NpdObjType::Block || o.type == NpdObjType::MovingBlock) {
                if (px + 0.42f > o.x && px - 0.42f < o.x + o.w) {
                    float top = o.y + o.h + 0.52f;
                    if (pvy <= 0.0f && py >= top - 0.72f && py <= top + 0.40f) {
                        py = top; pvy = 0.0f; grounded = true; is_high_jumping = false; slamming = false;
                        double_jumped = false; air_jumps_left = 1;
                        jump_hold_timer = 0.0f; jump_holding_active = false;
                    } else if (o.type == NpdObjType::Block && py < top - 0.72f && py + 0.4f > o.y && dash_timer <= 0.0f) {
                        kill_player(phys);
                    }
                }
            } else if ((o.type == NpdObjType::Pad || o.type == NpdObjType::SuperPad) &&
                       std::fabs(px - o.x) < 0.95f && py < 1.0f) {
                float boost = (o.type == NpdObjType::SuperPad && slamming) ? 24.5f : 19.5f;
                pvy = boost * grav;
                grounded = false;
                is_high_jumping = true;
                double_jumped = false;
                air_jumps_left = 1; // Scheme A: Boost pad refreshes Double Jump!
                slamming = false;
                sfx_queue.push_back({"sfx_overdrive", 0.72f, 1.35f});
                emit_shock_ring(o.x, 0.35f, 0.0f, 1.85f, 1.0f, 0.82f, 0.08f, 0.35f);
                emit_burst(o.x, 0.35f, 0.0f, 1.0f, 0.80f, 0.05f, 32, 8.5f, 0.14f, 0.48f, -12.0f);
                if (phys && jolt_piston_body != 0xFFFFFFFFu) {
                    phys->impulse_body(jolt_piston_body, {0.0f, 360.0f, 0.0f});
                }
            } else if (o.type == NpdObjType::Orb && !o.flag &&
                       std::hypot(px - o.x, py - o.y) < 1.48f && jump_buffer > 0.0f) {
                o.flag = true;
                pvy = 15.8f * grav;
                grounded = false;
                is_high_jumping = true;
                double_jumped = false;
                air_jumps_left = 1; // Scheme A: Golden Gyro Orb refreshes Double Jump!
                jump_buffer = 0.0f;
                jump_hold_timer = 0.10f;
                jump_holding_active = in.jump_down;
                sfx_queue.push_back({"sfx_pickup", 0.8f, 1.5f});
                emit_shock_ring(o.x, o.y, 0.0f, 1.9f, 1.0f, 0.84f, 0.08f, 0.34f);
                emit_burst(o.x, o.y, 0.0f, 1.0f, 0.82f, 0.05f, 36, 8.5f, 0.14f, 0.46f, -6.0f);
            } else if ((o.type == NpdObjType::Spike || o.type == NpdObjType::HoverSpike) && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < 0.50f && py < 1.30f) {
                kill_player(phys);
            } else if (o.type == NpdObjType::SpikeTop && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < 0.50f && py > kTrackH - 0.85f) {
                kill_player(phys);
            } else if (o.type == NpdObjType::Saw && dash_timer <= 0.0f &&
                       std::hypot(px - o.x, py - o.y) < 1.22f) {
                kill_player(phys);
            } else if (o.type == NpdObjType::Pendulum && dash_timer <= 0.0f &&
                       std::hypot(px - o.x, py - o.y) < 0.92f) {
                kill_player(phys);
            } else if (o.type == NpdObjType::PatrolDrone && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < 0.82f && std::fabs(py - o.y) < 0.62f) {
                kill_player(phys);
            } else if (o.type == NpdObjType::Crusher && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < (o.w * 0.46f + 0.35f) && py > (o.y - 0.38f)) {
                kill_player(phys);
            } else if (o.type == NpdObjType::LaserGate && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < 0.45f) {
                bool laser_on = (std::sin(elapsed * o.freq * 3.14159f) > 0.15f);
                if (laser_on && py < 2.8f) kill_player(phys);
            } else if (o.type == NpdObjType::PortalShip && std::fabs(px - o.x) < 0.9f && !ship_mode) {
                ship_mode = true; grav = 1.0f; pvy = 2.0f;
                sfx_queue.push_back({"sfx_overdrive", 0.85f, 1.15f});
                emit_burst(o.x, py, 0.0f, 0.0f, 0.96f, 1.0f, 44, 9.5f, 0.15f, 0.52f, -2.0f);
                banner = "STARGATE · VALKYRIE TWIN-WING JET!";
                banner_timer = 1.8f;
            } else if (o.type == NpdObjType::PortalCube && std::fabs(px - o.x) < 0.9f && ship_mode) {
                ship_mode = false; grav = 1.0f; air_jumps_left = 1;
                sfx_queue.push_back({"sfx_pickup", 0.78f, 1.0f});
                emit_burst(o.x, py, 0.0f, 0.0f, 0.96f, 1.0f, 32, 8.0f, 0.14f, 0.46f, -2.0f);
            } else if (o.type == NpdObjType::PortalGrav && std::fabs(px - o.x) < 0.9f && grav > 0.0f) {
                grav = -1.0f; pvy = 5.0f; grounded = false; air_jumps_left = 1;
                sfx_queue.push_back({"sfx_overdrive", 0.85f, 1.3f});
                emit_burst(o.x, py, 0.0f, 1.0f, 0.14f, 0.56f, 44, 9.5f, 0.15f, 0.52f, 0.0f);
                banner = "ANTI-GRAV REACTOR · GRAVITY FLIP!";
                banner_timer = 1.8f;
            } else if (o.type == NpdObjType::PortalGravNorm && std::fabs(px - o.x) < 0.9f && grav < 0.0f) {
                grav = 1.0f; pvy = -5.0f; grounded = false; air_jumps_left = 1;
                sfx_queue.push_back({"sfx_pickup", 0.8f, 1.1f});
                emit_burst(o.x, py, 0.0f, 1.0f, 0.80f, 0.06f, 36, 8.5f, 0.14f, 0.46f, 0.0f);
            }
        }

        trail.push_back({px, py, 0.0f});
        if (trail.size() > 28) trail.erase(trail.begin());

        if (px >= course_len) {
            cleared = true;
            sfx_queue.push_back({"sfx_victory", 0.95f, 1.0f});
            banner = iron_pulse_1cc ? "100% STAGE CLEAR · 1CC PULSE CROWN!" : "100% STAGE CLEAR!";
            banner_timer = 4.0f;
        }
    }

    void update(float dt, const NpdInput& in, Physics3DWorld* phys = nullptr) {
        if (in.prev_level_pressed) { load_level(level_index - 1, phys); return; }
        if (in.next_level_pressed) { load_level(level_index + 1, phys); return; }
        if (in.cam_toggle_pressed) {
            chase_camera = !chase_camera;
            banner = chase_camera ? "CAMERA: 3D OVER-THE-SHOULDER CHASE" : "CAMERA: 3D CINEMATIC SIDE";
            banner_timer = 1.4f;
        }
        if (in.practice_pressed) {
            practice_mode = !practice_mode;
            banner = practice_mode ? "PRACTICE DRONE: ON (AUTO EVERY 8 BEATS)" : "PRACTICE DRONE: OFF";
            banner_timer = 1.6f;
        }
        if (in.jump_pressed) jump_buffer = 0.14f;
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

        // === MACARON CANDY-TOON PALETTE (Clean Glossy Toy-Plastic & Satin Vinyl!) ===
        const Vec4f cream_col  = {0.98f, 0.97f, 0.94f, 0.22f};
        const Vec4f snow_col   = {1.00f, 1.00f, 1.00f, 0.30f};
        const Vec4f sky_col    = {0.22f, 0.74f, 0.99f, 0.18f};
        const Vec4f mint_col   = {0.20f, 0.90f, 0.72f, 0.18f};
        const Vec4f mango_col  = {1.00f, 0.82f, 0.18f, 0.16f};
        const Vec4f coral_col  = {1.00f, 0.34f, 0.48f, 0.18f};
        const Vec4f peach_col  = {1.00f, 0.62f, 0.44f, 0.20f};
        const Vec4f berry_col  = {0.68f, 0.42f, 0.99f, 0.18f};
        const Vec4f indigo_col = {0.24f, 0.22f, 0.48f, 0.22f};
        const Vec4f ink_col    = {0.10f, 0.10f, 0.22f, 0.14f};

        // matType: 0=checkerboard skyway road, 2=candy toy with clean cartoon ink rim, 4=pastel background toy-town
        const Vec4f toon_mat   = {0.0f, 0.0f, 0.0f, 2.0f};
        const Vec4f town_mat   = {0.0f, 0.0f, 0.0f, 4.0f};
        const Vec4f sky_em     = {0.15f * bp_glow, 0.85f * bp_glow, 1.20f * bp_glow, 2.0f};
        const Vec4f gold_em    = {1.25f * bp_glow, 0.95f * bp_glow, 0.12f, 2.0f};
        const Vec4f coral_em   = {1.35f * bp_glow, 0.22f, 0.38f, 2.0f};
        const Vec4f mint_em    = {0.15f, 1.25f * bp_glow, 0.78f * bp_glow, 2.0f};
        const Vec4f berry_em   = {0.95f * bp_glow, 0.35f, 1.35f * bp_glow, 2.0f};
        const Vec4f orange_em  = {1.35f, 0.58f, 0.10f, 2.0f};

        // Biome accent bumper color (varies cheerfully across the 6 chapters!)
        Vec4f rail_col = coral_col;
        Vec4f arch_col = sky_col;
        if (m.biome == 1)      { rail_col = mango_col; arch_col = peach_col; }
        else if (m.biome == 2) { rail_col = berry_col; arch_col = coral_col; }
        else if (m.biome == 3) { rail_col = mint_col;  arch_col = sky_col; }
        else if (m.biome == 4) { rail_col = coral_col; arch_col = berry_col; }
        else if (m.biome == 5) { rail_col = mango_col; arch_col = berry_col; }

        // 1. Glossy Cream-White Checkerboard Candy Skyway Deck + Rounded Coral/Mango Bumper Rails!
        mesh3d::push_obox(op_v, op_i, {px + 18.0f, -0.26f, 0.0f}, {56.0f, 0.26f, 3.20f}, {0,0,0},
                          {0.96f, 0.97f, 1.00f, 0.18f}, {0,0,0, 0.0f});
        // Chunky rounded candy-colored side bumper rails + cream-white under-bridge fascia
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f, -0.02f,  2.76f}, {56.0f, 0.22f, 0.34f}, 0.09f, {0,0,0}, rail_col, toon_mat);
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f, -0.02f, -2.76f}, {56.0f, 0.22f, 0.34f}, 0.09f, {0,0,0}, rail_col, toon_mat);
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f,  0.14f,  2.46f}, {56.0f, 0.06f + beat_pulse * 0.015f, 0.10f}, 0.025f, {0,0,0}, mango_col, gold_em);
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f,  0.14f, -2.46f}, {56.0f, 0.06f + beat_pulse * 0.015f, 0.10f}, 0.025f, {0,0,0}, mango_col, gold_em);
        mesh3d::push_obox(op_v, op_i, {px + 18.0f, -0.82f, 0.0f}, {56.0f, 0.32f, 2.15f}, {0,0,0}, sky_col, toon_mat);
        // Cheerful mint-candy center track markers pulsing on every beat!
        float coil0 = std::floor(px / 4.0f) * 4.0f;
        for (float kx = coil0 - 12.0f; kx <= coil0 + 52.0f; kx += 4.0f) {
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

        // Background Pastel Toy-Town Macaron Towers + 3D Floating Fluffy Cumulus Cloud Puffs!
        const Vec4f town_cols[5] = {mint_col, peach_col, berry_col, sky_col, mango_col};
        float city0 = std::floor(px / 9.0f) * 9.0f;
        for (float cx = city0 - 18.0f; cx <= city0 + 72.0f; cx += 9.0f) {
            int idx = std::abs(static_cast<int>(std::round(cx / 9.0f)));
            float top_y = (4.8f + 5.8f * std::fabs(std::sin(idx * 1.43f + 0.6f))) * (0.94f + beat_pulse * 0.08f);
            float bot_y = -18.0f;
            float hh = (top_y - bot_y) * 0.5f;
            float zpos = -16.5f - static_cast<float>(idx % 3) * 3.8f;
            float w = 1.85f + static_cast<float>(idx % 2) * 0.45f;
            Vec4f bcol = town_cols[idx % 5];
            // Pastel toy-town tower shaft (matType=4 paints warm cream & sky cartoon windows!)
            mesh3d::push_obox(op_v, op_i, {cx, bot_y + hh, zpos}, {w, hh, w}, {0,0,0}, bcol, town_mat);
            // Cute rounded cream-white cupcake/dome roof + lollipop finial!
            mesh3d::push_ellipsoid(op_v, op_i, {cx, top_y, zpos}, {w * 1.04f, 1.15f, w * 1.04f}, {0,0,0}, 14, 7, cream_col, town_mat);
            mesh3d::push_ellipsoid(op_v, op_i, {cx, top_y + 1.45f, zpos}, {0.42f, 0.42f, 0.42f}, {0,0,0}, 10, 6,
                                   town_cols[(idx + 2) % 5], town_mat);

            // Chunky 3D Floating Fluffy White Cumulus Cloud Clusters bobbing happily in the sky!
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

            if (o.type == NpdObjType::Spike || o.type == NpdObjType::SpikeTop || o.type == NpdObjType::HoverSpike) {
                // Mario Bowser-Style Glossy Coral-Red Toy Spike on Sunny-Yellow & Indigo Striped Plinth!
                bool top = (o.type == NpdObjType::SpikeTop);
                float base_y = top ? (kTrackH + 0.45f) : 0.0f;
                Vec3f flip_rot = top ? Vec3f{3.14159f, 0.0f, 0.0f} : Vec3f{0.0f, 0.0f, 0.0f};
                float dir = top ? -1.0f : 1.0f;
                if (o.type == NpdObjType::HoverSpike) {
                    // Crisp cream-and-tangerine cartoon toy slider rail!
                    mesh3d::push_beveled_box(op_v, op_i, {o.base_x, 0.05f, 0.0f}, {o.amp + 0.74f, 0.05f, 0.54f}, 0.025f, {0,0,0}, cream_col, toon_mat);
                    mesh3d::push_beveled_box(op_v, op_i, {o.base_x, 0.10f,  0.42f}, {o.amp + 0.66f, 0.03f, 0.06f}, 0.015f, {0,0,0}, peach_col, orange_em);
                    mesh3d::push_beveled_box(op_v, op_i, {o.base_x, 0.10f, -0.42f}, {o.amp + 0.66f, 0.03f, 0.06f}, 0.015f, {0,0,0}, peach_col, orange_em);
                }
                static constexpr float base_r[5] = {0.56f, 0.54f, 0.45f, 0.44f, 0.34f};
                static constexpr float base_y_p[5] = {0.00f, 0.14f, 0.22f, 0.34f, 0.40f};
                mesh3d::push_lathe(op_v, op_i, {o.x, base_y, 0.0f}, base_r, base_y_p, 5, flip_rot, 14, indigo_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, base_y + dir * 0.38f, 0.0f}, 0.38f, 0.09f, flip_rot, 18, 8, mango_col, toon_mat);
                // Glossy rounded-tip candy-coral cartoon spike cone!
                static constexpr float lance_r[5] = {0.32f, 0.29f, 0.20f, 0.09f, 0.012f};
                static constexpr float lance_y[5] = {0.38f, 0.56f, 0.90f, 1.24f, 1.46f};
                mesh3d::push_lathe(op_v, op_i, {o.x, base_y, 0.0f}, lance_r, lance_y, 5,
                                   {flip_rot.x, elapsed * 1.4f, 0.0f}, 14, coral_col, coral_em);
            } else if (o.type == NpdObjType::Crusher) {
                // Cute Mario Thwomp-Style Beat-Synced Candy Stamper with Angry Cartoon Eyes!
                float head_bot = o.y;
                float head_h = 0.96f;
                float shaft_top = 6.10f;
                float shaft_mid = (head_bot + head_h + shaft_top) * 0.5f;
                float shaft_hh = std::max(0.15f, (shaft_top - (head_bot + head_h)) * 0.5f);
                mesh3d::push_cylinder(op_v, op_i, {o.x, shaft_mid, 0.0f}, 0.22f, 0.22f, shaft_hh, {0,0,0}, 12, cream_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, head_bot + head_h + 0.08f, 0.0f}, 0.32f, 0.08f, {0,0,0}, 14, 6, mango_col, toon_mat);
                // Chunky lavender-indigo rounded stamper block + coral impact plate + cute angry cartoon eyes!
                mesh3d::push_beveled_box(op_v, op_i, {o.x, head_bot + head_h * 0.5f, 0.0f}, {o.w * 0.5f, head_h * 0.5f, 1.02f}, 0.16f, {0,0,0}, indigo_col, toon_mat);
                mesh3d::push_beveled_box(op_v, op_i, {o.x, head_bot + 0.08f, 0.0f}, {o.w * 0.46f, 0.08f, 0.94f}, 0.04f, {0,0,0}, coral_col, coral_em);
                // Angry glowing yellow cartoon eyes on both front (+Z side cam) and left (-X chase cam) faces!
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - 0.28f, head_bot + 0.54f, 1.02f}, {0.16f, 0.18f, 0.06f}, {0,0,0}, 10, 6, mango_col, gold_em);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x + 0.28f, head_bot + 0.54f, 1.02f}, {0.16f, 0.18f, 0.06f}, {0,0,0}, 10, 6, mango_col, gold_em);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - o.w * 0.5f, head_bot + 0.54f, -0.28f}, {0.06f, 0.18f, 0.16f}, {0,0,0}, 10, 6, mango_col, gold_em);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - o.w * 0.5f, head_bot + 0.54f,  0.28f}, {0.06f, 0.18f, 0.16f}, {0,0,0}, 10, 6, mango_col, gold_em);
                // Cute coral floor landing shadow pad
                mesh3d::push_obox(fx_v, fx_i, {o.x, 0.04f, 0.0f}, {o.w * 0.50f, 0.02f, 1.0f}, {0,0,0}, {1.0f, 0.34f, 0.48f, 0.36f + beat_pulse * 0.20f}, coral_em);
            } else if (o.type == NpdObjType::Pendulum) {
                // Kirby/Mario Gordo-Style Swinging Toy Spike-Ball Pendulum!
                float dx = o.x - o.base_x;
                float dy = o.base_y - o.y;
                float ang = std::atan2(dx, dy);
                float len = std::hypot(dx, dy);
                mesh3d::push_ellipsoid(op_v, op_i, {o.base_x, o.base_y, 0.0f}, {0.38f, 0.32f, 0.38f}, {0,0,0}, 12, 7, mango_col, toon_mat);
                mesh3d::push_cylinder(op_v, op_i, {o.base_x + dx * 0.5f, o.base_y - dy * 0.5f, 0.0f}, 0.09f, 0.11f, len * 0.5f,
                                      {0, 0, ang}, 10, cream_col, toon_mat);
                // Plump dark-indigo Gordo ball with glossy sunny-yellow & coral cartoon spikes + big eyes!
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y, 0.0f}, {0.60f, 0.60f, 0.60f}, {0,0,0}, 16, 10, indigo_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - 0.16f, o.y + 0.10f, 0.56f}, {0.11f, 0.15f, 0.07f}, {0,0,0}, 10, 6, snow_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x + 0.16f, o.y + 0.10f, 0.56f}, {0.11f, 0.15f, 0.07f}, {0,0,0}, 10, 6, snow_col, toon_mat);
                for (int sp = 0; sp < 6; ++sp) {
                    float sa = static_cast<float>(sp) * 1.0472f + elapsed * 2.2f;
                    mesh3d::push_cylinder(op_v, op_i, {o.x + std::cos(sa) * 0.68f, o.y + std::sin(sa) * 0.68f, 0.0f},
                                          0.16f, 0.015f, 0.28f, {0, 0, sa - 1.5708f}, 8, (sp & 1) ? mango_col : coral_col, toon_mat);
                }
            } else if (o.type == NpdObjType::PatrolDrone) {
                // Cute Chubby Bumble-Bot Toy Drone with flapping cream candy wings & big expressive eyes!
                float flap = std::sin(elapsed * 18.0f + o.phase) * 0.42f;
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y, 0.0f}, {0.62f, 0.42f, 0.46f}, {0,0,0}, 16, 10, mango_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.44f, 0.09f, {0, 0, 1.5708f}, 18, 8, indigo_col, toon_mat);
                // Flapping white candy wings
                mesh3d::push_wing_foil(op_v, op_i, {o.x, o.y + 0.22f,  0.32f}, 0.52f, 0.22f,  0.72f, 0.15f, 0.07f, { flap, 0, 0}, snow_col, toon_mat);
                mesh3d::push_wing_foil(op_v, op_i, {o.x, o.y + 0.22f, -0.32f}, 0.52f, 0.22f, -0.72f, 0.15f, 0.07f, {-flap, 0, 0}, snow_col, toon_mat);
                // Big glossy cartoon eyes facing left toward the player
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - 0.52f, o.y + 0.06f,  0.18f}, {0.14f, 0.15f, 0.12f}, {0,0,0}, 10, 6, coral_col, coral_em);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x - 0.52f, o.y + 0.06f, -0.18f}, {0.14f, 0.15f, 0.12f}, {0,0,0}, 10, 6, coral_col, coral_em);
            } else if (o.type == NpdObjType::Block || o.type == NpdObjType::MovingBlock) {
                // Chunky Marshmallow & Mint-Candy Elevated Platform (Mario Wonder floating block!)
                float cx = o.x + o.w * 0.5f;
                bool moving = (o.type == NpdObjType::MovingBlock);
                mesh3d::push_beveled_box(op_v, op_i, {cx, o.y + o.h * 0.5f, 0.0f}, {o.w * 0.5f, o.h * 0.5f, 0.96f}, 0.14f, {0,0,0},
                                         moving ? peach_col : sky_col, toon_mat);
                // Cream-white frosting top slab with mint/yellow trim!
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
                // Mario/Sonic Springboard Mushroom-Bumper Catapult with 4 glossy springs!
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
                // Glossy Sunny-Gold Toy Bounce Ring!
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y, 0.0f}, {0.28f, 0.28f, 0.28f}, {0,0,0}, 14, 8, mango_col, gold_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.56f, 0.065f, {elapsed * 2.8f, elapsed * 3.4f, 0.0f}, 20, 8, snow_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.70f, 0.055f, {-elapsed * 2.2f, 1.1f, elapsed * 2.6f}, 22, 8, mango_col, gold_em);
            } else if (o.type == NpdObjType::Barrier || o.type == NpdObjType::BossNode) {
                // Breakable Candy-Glass Wafer Shield Wall between striped toy pillars!
                Vec4f bem = (o.type == NpdObjType::BossNode) ? coral_em : orange_em;
                for (float pz : {-1.25f, 1.25f}) {
                    mesh3d::push_cylinder(op_v, op_i, {o.x, o.y + o.h * 0.5f, pz}, 0.20f, 0.20f, o.h * 0.5f, {0,0,0}, 12, cream_col, toon_mat);
                    mesh3d::push_torus(op_v, op_i, {o.x, o.y + o.h * 0.30f, pz}, 0.25f, 0.06f, {0,0,0}, 14, 6, peach_col, bem);
                    mesh3d::push_torus(op_v, op_i, {o.x, o.y + o.h * 0.70f, pz}, 0.25f, 0.06f, {0,0,0}, 14, 6, peach_col, bem);
                }
                if (!o.flag) {
                    mesh3d::push_obox(fx_v, fx_i, {o.x, o.y + o.h * 0.5f, 0.0f}, {0.07f, o.h * 0.48f, 1.08f}, {0,0,0}, {1.0f, 0.62f, 0.18f, 0.52f}, bem);
                }
            } else if (o.type == NpdObjType::Crystal && !o.flag) {
                // Reward 1: Sparkling Glossy Sky-Mint Candy Gem!
                float bob = std::sin(elapsed * 5.2f + o.phase) * 0.11f;
                static constexpr float cry_r[3] = {0.005f, 0.23f, 0.005f};
                static constexpr float cry_y[3] = {-0.32f, 0.00f, 0.32f};
                mesh3d::push_lathe(op_v, op_i, {o.x, o.y + bob, 0.0f}, cry_r, cry_y, 3,
                                   {0.0f, elapsed * 4.2f + o.phase, 0.0f}, 6, sky_col, sky_em, true);
            } else if (o.type == NpdObjType::Shard && !o.flag) {
                // Reward 2: Giant Glossy Mario-Gold Star Coin Shard + White-Gold Halo!
                float bob = std::sin(elapsed * 5.0f + o.x) * 0.16f;
                static constexpr float gem_r[4] = {0.005f, 0.36f, 0.24f, 0.005f};
                static constexpr float gem_y[4] = {-0.48f, 0.02f, 0.24f, 0.48f};
                mesh3d::push_lathe(op_v, op_i, {o.x, o.y + bob, 0.0f}, gem_r, gem_y, 4,
                                   {0.25f, elapsed * 3.6f, 0.0f}, 6, mango_col, gold_em, true);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.54f, 0.042f, {1.2f, elapsed * 2.8f, 0.4f}, 20, 6, snow_col, gold_em);
            } else if (o.type == NpdObjType::ShieldPickup && !o.flag) {
                // Reward 3: Fresh Mint Candy Bubble Shield Core!
                float bob = std::sin(elapsed * 4.6f + o.x) * 0.15f;
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y + bob, 0.0f}, {0.28f, 0.28f, 0.28f}, {0,0,0}, 14, 8, mint_col, mint_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.48f, 0.052f, {elapsed * 3.2f, elapsed * 2.0f, 0.0f}, 20, 6, snow_col, mint_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.58f, 0.036f, {-elapsed * 2.4f, 1.57f, elapsed * 2.8f}, 20, 6, mint_col, toon_mat);
            } else if (o.type == NpdObjType::MagnetPickup && !o.flag) {
                // Reward 4: Berry-Gold Star Magnet Core!
                float bob = std::sin(elapsed * 5.2f + o.x) * 0.15f;
                static constexpr float mag_r[4] = {0.01f, 0.32f, 0.19f, 0.01f};
                static constexpr float mag_y[4] = {-0.40f, 0.00f, 0.24f, 0.40f};
                mesh3d::push_lathe(op_v, op_i, {o.x, o.y + bob, 0.0f}, mag_r, mag_y, 4, {0.3f, elapsed * 4.5f, 0.0f}, 5, berry_col, berry_em, true);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.50f, 0.048f, {elapsed * 3.5f, 0.4f, elapsed * 2.1f}, 20, 6, mango_col, gold_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.60f, 0.036f, {-elapsed * 2.8f, 1.4f, 0.0f}, 20, 6, coral_col, coral_em);
            } else if (o.type == NpdObjType::Saw) {
                // Chunky Cartoon Pinwheel Buzz-Saw (Cream + Coral + Mango!)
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
                    mesh3d::push_obox(fx_v, fx_i, {o.x, 1.48f, 0.0f}, {0.10f, 1.32f, 0.88f}, {0,0,0}, {1.0f, 0.25f, 0.42f, 0.65f}, coral_em);
                }
            } else if (o.type == NpdObjType::PortalShip || o.type == NpdObjType::PortalCube ||
                       o.type == NpdObjType::PortalGrav || o.type == NpdObjType::PortalGravNorm ||
                       o.type == NpdObjType::RelayGate) {
                // Giant Cheerful Candy Donut Stargate Ring!
                Vec4f pcol = (o.type == NpdObjType::RelayGate) ? mint_col :
                             ((o.type == NpdObjType::PortalGrav || o.type == NpdObjType::PortalGravNorm) ? berry_col : sky_col);
                Vec4f pem = (o.type == NpdObjType::RelayGate) ? mint_em :
                            ((o.type == NpdObjType::PortalGrav || o.type == NpdObjType::PortalGravNorm) ? berry_em : sky_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 2.18f, 0.24f, {0.0f, 0.0f, 1.5708f}, 28, 10, cream_col, toon_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 1.92f, 0.09f, {elapsed * 1.4f, 0.0f, 1.5708f}, 24, 8, pcol, pem);
                for (int s = 0; s < 8; ++s) {
                    float a = static_cast<float>(s) * (6.28318f / 8.0f) + elapsed * 0.45f;
                    mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y + std::cos(a) * 2.24f, std::sin(a) * 2.24f},
                                           {0.24f, 0.24f, 0.24f}, {0,0,0}, 10, 6, (s & 1) ? mango_col : pcol, toon_mat);
                }
                mesh3d::push_cylinder(fx_v, fx_i, {o.x, o.y, 0.0f}, 1.84f, 1.84f, 0.04f, {0.0f, 0.0f, 1.5708f}, 20, {0.35f, 0.92f, 1.0f, 0.26f}, pem);
            }
        }

        // 4. Adorable Glossy Toy-Bot Hero "MOCHI-BOT" (Expressive Cartoon Eyes + Bouncy Candy Petals!)
        if (!dead) {
            Vec4f core_em = (dash_timer > 0.0f) ? orange_em :
                            ((double_jumped || is_high_jumping) ? gold_em : (grav > 0.0f ? sky_em : berry_em));
            Vec4f accent_c = (dash_timer > 0.0f) ? coral_col :
                             ((double_jumped || is_high_jumping) ? mango_col : (grav > 0.0f ? sky_col : berry_col));
            if (!ship_mode) {
                // Plump glossy cream-white character body sphere + cute dark-indigo visor face + rosy coral cheeks!
                mesh3d::push_ellipsoid(op_v, op_i, {px, py, 0.0f}, {0.34f, 0.34f, 0.34f}, {0,0,0}, 18, 12, cream_col, toon_mat);
                // Expressive big glossy eyes on front (+X) AND side (+Z) so hero looks adorable in BOTH 3D Side & Chase cams!
                mesh3d::push_ellipsoid(op_v, op_i, {px + 0.26f, py + 0.06f,  0.14f}, {0.10f, 0.13f, 0.09f}, {0,0,0}, 10, 6, ink_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {px + 0.26f, py + 0.06f, -0.14f}, {0.10f, 0.13f, 0.09f}, {0,0,0}, 10, 6, ink_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {px + 0.12f, py + 0.07f,  0.30f}, {0.09f, 0.12f, 0.07f}, {0,0,0}, 10, 6, ink_col, toon_mat);
                // Glossy white eye-sparkles + rosy coral cheek blush!
                mesh3d::push_ellipsoid(op_v, op_i, {px + 0.16f, py + 0.11f,  0.35f}, {0.038f, 0.042f, 0.03f}, {0,0,0}, 8, 5, snow_col, gold_em);
                mesh3d::push_ellipsoid(op_v, op_i, {px + 0.04f, py - 0.07f,  0.31f}, {0.07f, 0.045f, 0.04f}, {0,0,0}, 8, 5, coral_col, toon_mat);
                // Spinning candy halo ring around Mochi-Bot!
                mesh3d::push_torus(op_v, op_i, {px, py, 0.0f}, 0.44f, 0.045f, {elapsed * 3.4f, elapsed * 2.2f, -prot}, 22, 8, mango_col, core_em);

                // 4 Chunky Rounded Candy Bumper Petals (Cream & Sky-Blue with glossy coral tips!)
                float gap = 0.42f + wing_flare_spring.value * 0.22f;
                for (int i = 0; i < 4; ++i) {
                    float ang = static_cast<float>(i) * 1.5707963f + 0.785398f - prot;
                    float ca = std::cos(ang), sa = std::sin(ang);
                    Vec3f ppos{px + ca * gap, py + sa * gap, 0.0f};
                    mesh3d::push_beveled_box(op_v, op_i, ppos, {0.15f, 0.24f, 0.24f}, 0.07f, {0, 0, ang}, accent_c, toon_mat);
                    mesh3d::push_beveled_box(op_v, op_i, {px + ca * (gap + 0.09f), py + sa * (gap + 0.09f), 0.0f},
                                             {0.06f, 0.17f, 0.15f}, 0.03f, {0, 0, ang}, cream_col, toon_mat);
                    mesh3d::push_ellipsoid(op_v, op_i, {ppos.x, ppos.y,  0.24f}, {0.07f, 0.07f, 0.04f}, {0,0,0}, 8, 5, mango_col, core_em);
                    mesh3d::push_ellipsoid(op_v, op_i, {ppos.x, ppos.y, -0.24f}, {0.07f, 0.07f, 0.04f}, {0,0,0}, 8, 5, mango_col, core_em);
                }
                if (dash_timer > 0.0f) {
                    static constexpr float cone_r[4] = {0.75f, 0.54f, 0.26f, 0.01f};
                    static constexpr float cone_y[4] = {-0.25f, 0.22f, 0.65f, 0.98f};
                    mesh3d::push_lathe(fx_v, fx_i, {px + 0.35f, py, 0.0f}, cone_r, cone_y, 4,
                                       {0.0f, 0.0f, -1.5708f}, 14, {1.0f, 0.72f, 0.18f, 0.45f}, orange_em);
                }
            } else {
                // Cute Chubby Nintendo "STAR-JET" Toy Airplane (Cream + Coral Nose + Sunny-Yellow Wings!)
                static constexpr float jet_r[7] = {0.18f, 0.28f, 0.32f, 0.30f, 0.22f, 0.11f, 0.015f};
                static constexpr float jet_y[7] = {-0.70f, -0.42f, -0.08f, 0.26f, 0.54f, 0.78f, 0.96f};
                mesh3d::push_lathe(op_v, op_i, {px, py, 0.0f}, jet_r, jet_y, 7, {0, 0, prot - 1.5708f}, 16, cream_col, toon_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {px + 0.16f, py + 0.22f, 0.0f}, {0.32f, 0.16f, 0.18f}, {0, 0, prot}, 14, 7, sky_col, sky_em);
                mesh3d::push_wing_foil(op_v, op_i, {px - 0.05f, py - 0.02f,  0.22f}, 0.78f, 0.28f,  0.88f, -0.28f, 0.10f, {0, 0, prot}, mango_col, toon_mat);
                mesh3d::push_wing_foil(op_v, op_i, {px - 0.05f, py - 0.02f, -0.22f}, 0.78f, 0.28f, -0.88f, -0.28f, 0.10f, {0, 0, prot}, mango_col, toon_mat);
                mesh3d::push_wing_foil(op_v, op_i, {px - 0.44f, py + 0.12f,  0.14f}, 0.34f, 0.14f,  0.36f, -0.14f, 0.06f, { 0.85f, 0, prot}, coral_col, toon_mat);
                mesh3d::push_wing_foil(op_v, op_i, {px - 0.44f, py + 0.12f, -0.14f}, 0.34f, 0.14f, -0.36f, -0.14f, 0.06f, {-0.85f, 0, prot}, coral_col, toon_mat);
                for (float tz : {-0.18f, 0.18f}) {
                    mesh3d::push_torus(op_v, op_i, {px - 0.78f, py - 0.02f, tz}, 0.10f, 0.036f, {0, 0, prot - 1.5708f}, 14, 6, coral_col, gold_em);
                }
            }
            // Mint Candy Soap-Bubble Shield around Hero!
            if (has_shield) {
                mesh3d::push_torus(fx_v, fx_i, {px, py, 0.0f}, 0.96f, 0.055f, {elapsed * 3.0f, elapsed * 2.2f, 0.0f}, 22, 6, {0.2f, 0.96f, 0.74f, 0.55f}, mint_em);
                mesh3d::push_torus(fx_v, fx_i, {px, py, 0.0f}, 1.00f, 0.042f, {-elapsed * 2.5f, 1.57f, elapsed * 2.8f}, 22, 6, {0.2f, 0.96f, 0.74f, 0.45f}, mint_em);
            }
            if (magnet_timer > 0.0f) {
                float mr = 1.08f + std::sin(elapsed * 12.0f) * 0.12f;
                mesh3d::push_torus(fx_v, fx_i, {px, py, 0.0f}, mr, 0.048f, {1.5708f, elapsed * 5.0f, 0.0f}, 22, 6, {0.82f, 0.38f, 1.0f, 0.50f}, berry_em);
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

        // 6. Expanding 3D Candy Shockwave Rings + Jolt Toy Confetti Debris + Rainbow Trail + Particles
        for (const auto& sr : shock_rings) {
            float al = std::clamp(sr.life / std::max(sr.max_life, 0.01f), 0.0f, 1.0f);
            mesh3d::push_torus(fx_v, fx_i, {sr.x, sr.y, sr.z}, sr.r, 0.065f * al + 0.02f, {0,0,0}, 20, 6,
                               {sr.cr, sr.cg, sr.cb, al * 0.85f}, {sr.cr * 2.0f, sr.cg * 2.0f, sr.cb * 2.0f, 5.0f});
        }
        for (const auto& d : phys.debris) {
            mesh3d::push_beveled_box(op_v, op_i, {d.x, d.y, d.z}, {d.size, d.size * 0.65f, d.size * 0.85f}, d.size * 0.25f, {0.4f, 0.7f, 0.2f},
                                     {d.r, d.g, d.b, 0.18f}, toon_mat);
        }
        for (size_t i = 1; i < trail.size(); ++i) {
            float u = static_cast<float>(i) / static_cast<float>(trail.size());
            Vec4f tcol = (dash_timer > 0.0f) ? Vec4f{1.0f, 0.55f, 0.18f, u * 0.65f} :
                         ((double_jumped || is_high_jumping) ? Vec4f{1.0f, 0.86f, 0.22f, u * 0.65f} : Vec4f{0.25f, 0.84f, 1.0f, u * 0.60f});
            mesh3d::push_ellipsoid(fx_v, fx_i, trail[i], {0.20f * u, 0.16f * u, 0.12f * u}, {0,0,0}, 8, 5, tcol, {tcol.x * 1.4f, tcol.y * 1.4f, tcol.z * 1.4f, 5.0f});
        }
        for (const auto& pt : particles) {
            float al = std::clamp(pt.life / std::max(pt.max_life, 0.01f), 0.0f, 1.0f);
            float sz = pt.size * (0.50f + 0.60f * al);
            mesh3d::push_obox(fx_v, fx_i, {pt.x, pt.y, pt.z}, {sz, sz, sz}, {0.5f, 0.5f, 0.5f},
                              {pt.r, pt.g, pt.b, al * 0.90f}, {pt.r * 1.6f, pt.g * 1.6f, pt.b * 1.6f, 5.0f});
        }

        // 7. Smooth Spring-Blended Dual 3D Cinema Camera + Playful Kick-Drum Bounce!
        float blend = std::clamp(cam_chase_blend.value, 0.0f, 1.0f);
        float cy = cam_y_spring.value;
        float beat_zoom = beat_pulse * 0.26f;
        Vec3f side_eye{px + 2.3f, 3.10f + cy * 0.24f, 12.6f - beat_zoom};
        Vec3f side_tgt{px + 3.1f, 1.68f + cy * 0.24f, 0.0f};
        Vec3f chase_eye{px - 6.8f + beat_zoom * 0.6f, 2.95f + cy * 0.42f, 0.95f};
        Vec3f chase_tgt{px + 10.5f, 1.75f + cy * 0.30f, 0.0f};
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
