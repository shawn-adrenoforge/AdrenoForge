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
    BossNode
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

    // Player deterministic 120Hz kinematics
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
    float dash_timer = 0.0f;
    float dash_cd = 0.0f;
    bool slamming = false;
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
    std::vector<NpdSfxEvent> sfx_queue;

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
        dash_timer = 0.0f;
        dash_cd = 0.0f;
        slamming = false;
        dead = false;
        dead_timer = 0.0f;
        cleared = false;
        hitstop_timer = 0.0f;
        shake = 0.0f;
        wing_flare_spring.reset(0.0f);
        cam_y_spring.reset(py);
        cam_chase_blend.reset(chase_camera ? 1.0f : 0.0f);
        trail.clear();
        if (!use_cp) {
            score = 0;
            combo = 1;
            shards_collected = 0;
            boss_hp = boss_max_hp;
            for (auto& o : objects) {
                if (o.type == NpdObjType::Barrier || o.type == NpdObjType::Shard ||
                    o.type == NpdObjType::Orb || o.type == NpdObjType::BossNode) {
                    o.flag = false;
                }
            }
        }
        if (phys) {
            phys->reset_harbor_props();
            jolt_piston_body = phys->create_hydraulic_piston(0.0f, 0.35f, 0.0f, -0.22f, 0.38f, 5.0f, 0.72f);
        }
    }

    // Deterministic 5-Act Full ~3-Minute Level Generator synced strictly to each stage's BPM!
    void build_5act_course(const NpdLevelMeta& m) {
        objects.clear();
        uint32_t seed = 0x51A7E001u ^ static_cast<uint32_t>(m.id * 2654435761u);
        auto next_r = [&]() -> float {
            seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
            return static_cast<float>(seed & 0xFFFFu) / 65535.0f;
        };

        const float beat_dx = speed * (60.0f / m.bpm); // World meters per single musical beat
        const float act2_x = course_len * 0.20f;
        const float act3_x = course_len * 0.42f;
        const float act4_x = course_len * 0.62f;
        const float act5_x = course_len * 0.80f;

        // Place 2 Auto Relay Checkpoints at 42% (Act 3) & 80% (Act 5) for zero-frustration 3-minute pacing!
        objects.push_back({NpdObjType::RelayGate, act3_x - beat_dx * 2.0f, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false});
        objects.push_back({NpdObjType::RelayGate, act5_x - beat_dx * 2.0f, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false});

        // Place 3 High-Risk Gold Beat Shards across Act 2, Act 4, Act 5
        const float shard_xs[3] = { course_len * 0.31f, course_len * 0.71f, course_len * 0.90f };
        for (int s = 0; s < 3; ++s) {
            objects.push_back({NpdObjType::Shard, shard_xs[s], 3.35f, 0.8f, 0.8f, 3.35f, 0.0f, 0.0f, false});
        }

        // Act 3 Form-Shift Portals (Valkyrie Ship or Anti-Grav Reactor)
        bool in_ship_zone = false;
        bool in_grav_zone = false;
        if (m.has_ship) {
            objects.push_back({NpdObjType::PortalShip, act3_x, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false});
            objects.push_back({NpdObjType::PortalCube, act4_x, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false});
        } else if (m.has_grav) {
            objects.push_back({NpdObjType::PortalGrav, act3_x, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false});
            objects.push_back({NpdObjType::PortalGravNorm, act4_x, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false});
        }
        if (m.has_grav && m.has_ship) {
            // Dual-mechanic stages (Lv.12/14/15/16/18): add Anti-Grav section in Act 4!
            objects.push_back({NpdObjType::PortalGrav, act4_x + beat_dx * 6.0f, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false});
            objects.push_back({NpdObjType::PortalGravNorm, act5_x - beat_dx * 4.0f, 2.2f, 1.0f, 4.4f, 2.2f, 0.0f, 0.0f, false});
        }

        // Populate every 2-4 beats along the full 3-minute course with authentic set-pieces!
        float x = 18.0f;
        int boss_nodes_placed = 0;
        while (x < course_len - 16.0f) {
            // Keep portal/relay approach lanes clean for 3 beats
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
            float spacing_beats = (x > act4_x) ? 2.5f : (x > act2_x ? 3.0f : 3.6f);
            if (m.stars >= 5) spacing_beats *= 0.86f;

            if (in_ship_zone) {
                // Valkyrie Jet Tunnel: Static/Moving Gantry Ion Saws + Mid-Air Breakable Shield Barriers!
                bool ceil_mount = (r > 0.5f);
                float sy = ceil_mount ? 3.55f : 1.40f;
                float amp = m.has_moving_saw ? 0.85f : 0.0f;
                objects.push_back({NpdObjType::Saw, x, sy, 2.0f, 2.0f, sy, amp, 2.2f + m.stars * 0.15f, ceil_mount});
                if (m.has_barrier && r > 0.72f) {
                    objects.push_back({NpdObjType::Barrier, x + beat_dx * 1.4f, 1.15f, 0.6f, 2.6f, 1.15f, 0.0f, 0.0f, false});
                }
            } else if (in_grav_zone) {
                // Inverted Ceiling Reactor: Top Plasma Pylons + Inverted Super Pads
                objects.push_back({NpdObjType::SpikeTop, x, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false});
                if (r > 0.65f) {
                    objects.push_back({NpdObjType::SpikeTop, x + 1.25f, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false});
                }
            } else {
                // Ground Cyber-Core Action-Rhythm Set-Pieces!
                if (m.has_boss && boss_nodes_placed < boss_max_hp && x > act2_x + boss_nodes_placed * (course_len * 0.11f)) {
                    // Boss Counter-Strike Resonance Node (Phase Dash through to damage Boss!)
                    objects.push_back({NpdObjType::BossNode, x, 1.2f, 0.8f, 2.6f, 1.2f, 0.0f, 0.0f, false});
                    boss_nodes_placed++;
                } else if (m.has_barrier && r < 0.22f) {
                    // Breakable Orange Laser Shield Barrier (Phase Dash Smash!)
                    objects.push_back({NpdObjType::Barrier, x, 0.0f, 0.6f, 2.8f, 0.0f, 0.0f, 0.0f, false});
                } else if (m.has_orb && r < 0.40f) {
                    // Dual-Gimbal Golden Gyro Ring over twin plasma pylons
                    objects.push_back({NpdObjType::Orb, x + 0.6f, 3.05f, 1.4f, 1.4f, 3.05f, 0.0f, 0.0f, false});
                    objects.push_back({NpdObjType::Spike, x, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false});
                    objects.push_back({NpdObjType::Spike, x + 1.25f, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false});
                } else if (r < 0.58f) {
                    // Hydraulic Golden Catapult (or Super Slam Pad) over triple pylons!
                    NpdObjType ptype = (m.has_slam_pad && r > 0.49f) ? NpdObjType::SuperPad : NpdObjType::Pad;
                    objects.push_back({ptype, x, 0.0f, 1.5f, 0.35f, 0.0f, 0.0f, 0.0f, false});
                    objects.push_back({NpdObjType::Spike, x + 3.0f, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false});
                    objects.push_back({NpdObjType::Spike, x + 4.25f, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false});
                    x += beat_dx * 1.4f;
                } else if (r < 0.78f) {
                    // High Maglev Deck (requires Long-Hold Ion Boost Jump!)
                    float h = (m.id == 1 && x < act2_x) ? 1.35f : 2.05f;
                    objects.push_back({NpdObjType::Block, x, 0.0f, 4.8f, h, 0.0f, 0.0f, 0.0f, false});
                    x += 4.2f;
                } else if (m.has_laser_gate && r > 0.90f) {
                    // Rhythmic BPM Pulsing Laser Gate
                    objects.push_back({NpdObjType::LaserGate, x, 0.0f, 0.6f, 2.8f, 0.0f, 0.0f, m.bpm / 60.0f, false});
                } else {
                    // Crisp Short-Hop Single or Double Plasma Pylon
                    objects.push_back({NpdObjType::Spike, x, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false});
                    if (m.stars >= 2 && r > 0.84f) {
                        objects.push_back({NpdObjType::Spike, x + 1.25f, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false});
                    }
                }
            }
            x += beat_dx * spacing_beats;
        }
    }

    void trigger_dash(Physics3DWorld* phys) {
        if (dead || dash_cd > 0.0f || dash_timer > 0.0f) return;
        dash_timer = 0.19f;
        dash_cd = 1.15f;
        pvy = 0.0f;
        slamming = false;
        sfx_queue.push_back({"sfx_dash", 0.85f, 1.25f});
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
        sfx_queue.push_back({"sfx_ground_slam", 0.78f, 1.15f});
    }

    void kill_player(Physics3DWorld* phys) {
        if (dead) return;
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

        // Update moving saws
        for (auto& o : objects) {
            if (o.type == NpdObjType::Saw && o.amp > 0.01f) {
                o.y = o.base_y + std::sin(elapsed * o.freq + o.x * 0.25f) * o.amp;
            }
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

        // Critically damped mechanical wing petal flare
        float tgt_flare = (dash_timer > 0.0f) ? 1.7f : (grounded ? 0.0f : (is_high_jumping ? 1.35f : 0.45f));
        wing_flare_spring.update(tgt_flare, dt, 7.5f, 0.72f);

        // Continuous plasma exhaust particles
        float pr = (dash_timer > 0.0f) ? 1.0f : (is_high_jumping ? 1.0f : (grav > 0.0f ? 0.0f : 1.0f));
        float pg = (dash_timer > 0.0f) ? 0.45f : (is_high_jumping ? 0.82f : (grav > 0.0f ? 0.95f : 0.14f));
        float pb = (dash_timer > 0.0f) ? 0.05f : (is_high_jumping ? 0.08f : (grav > 0.0f ? 1.0f : 0.56f));
        emit_particle(px - 0.5f, py + (rand01() - 0.5f) * 0.2f, (rand01() - 0.5f) * 0.3f,
                      -cur_spd * 0.3f, (rand01() - 0.5f) * 1.8f, (rand01() - 0.5f) * 1.4f,
                      pr, pg, pb, is_high_jumping ? 0.14f : 0.10f, 0.26f, -3.0f);

        if (dash_timer <= 0.0f) {
            if (!ship_mode) {
                if (grounded) coyote_timer = 0.085f;
                else if (coyote_timer > 0.0f) coyote_timer = std::max(0.0f, coyote_timer - dt);

                // Strictly edge-triggered takeoff via jump_buffer (holding [A] after landing NEVER auto-hops!)
                if (jump_buffer > 0.0f && (grounded || coyote_timer > 0.0f)) {
                    // Snappy Short-Hop takeoff velocity!
                    pvy = 11.4f * grav;
                    grounded = false;
                    coyote_timer = 0.0f;
                    jump_hold_timer = 0.20f;
                    jump_holding_active = in.jump_down;
                    is_high_jumping = false;
                    slamming = false;
                    jump_buffer = 0.0f;
                    sfx_queue.push_back({"sfx_slash", 0.55f, 1.35f});
                    emit_burst(px, py - 0.35f * grav, 0.0f, 0.0f, 0.96f, 1.0f, 14, 5.2f, 0.11f, 0.32f, -14.0f);
                }
                // Long-Hold Ion Boosted High Jump (active ONLY for the current jump, cleared on release or landing!)
                if (jump_holding_active && in.jump_down && jump_hold_timer > 0.0f && !grounded && !slamming) {
                    jump_hold_timer -= dt;
                    pvy += 32.0f * grav * dt;
                    if (jump_hold_timer < 0.13f && !is_high_jumping) {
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
                    prot += (is_high_jumping ? 7.8f : 5.2f) * grav * dt;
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
                    emit_burst(px, 0.12f, 0.0f, 0.0f, 0.96f, 1.0f, 28, 8.5f, 0.13f, 0.38f, -8.0f);
                }
                pvy = 0.0f; grounded = true; slamming = false; is_high_jumping = false;
                jump_hold_timer = 0.0f; jump_holding_active = false;
            } else if (ship_mode) {
                pvy = std::max(0.0f, pvy);
            }
        }
        if (py >= kTrackH) {
            py = kTrackH;
            if (grav < 0.0f) {
                pvy = 0.0f; grounded = true; slamming = false; is_high_jumping = false;
                jump_hold_timer = 0.0f; jump_holding_active = false;
            } else if (ship_mode) {
                pvy = std::min(0.0f, pvy);
            }
        }

        // Collisions against active window of objects
        for (auto& o : objects) {
            if (o.x < px - 6.0f || o.x > px + 8.0f) continue;

            if (o.type == NpdObjType::RelayGate && !o.flag && px >= o.x) {
                o.flag = true;
                checkpoints.push_back({o.x, 0.55f, ship_mode, grav, true});
                sfx_queue.push_back({"sfx_pickup", 0.85f, 1.15f});
                emit_burst(o.x, py, 0.0f, 0.1f, 0.96f, 0.6f, 34, 8.0f, 0.14f, 0.5f, -4.0f);
                banner = "RELAY CHECKPOINT REACHED!";
                banner_timer = 1.6f;
            } else if (o.type == NpdObjType::Shard && !o.flag && std::hypot(px - o.x, py - o.y) < 1.2f) {
                o.flag = true;
                shards_collected++;
                combo = std::min(8, combo + 1);
                score += 250 * combo;
                sfx_queue.push_back({"sfx_pickup", 0.85f, 1.4f});
                emit_burst(o.x, o.y, 0.0f, 1.0f, 0.82f, 0.08f, 26, 7.0f, 0.14f, 0.45f, -4.0f);
            } else if ((o.type == NpdObjType::Barrier || o.type == NpdObjType::BossNode) && !o.flag &&
                       std::fabs(px - o.x) < 0.78f && py > o.y && py < o.y + o.h) {
                if (dash_timer > 0.0f) {
                    o.flag = true;
                    dash_cd = 0.0f; // Instant Dash Reset!
                    hitstop_timer = 0.038f;
                    shake = 0.28f;
                    combo = std::min(8, combo + 1);
                    score += 500 * combo;
                    if (o.type == NpdObjType::BossNode && boss_hp > 0) boss_hp--;
                    sfx_queue.push_back({"sfx_hit_heavy", 0.95f, 1.15f});
                    emit_burst(o.x, py, 0.0f, 1.0f, 0.45f, 0.04f, 52, 11.5f, 0.15f, 0.55f, -14.0f);
                    if (phys) phys->spawn_debris_burst(o.x, py, 0.0f, 10, 1.0f, 0.48f, 0.06f, 2.6f, 10.5f, 0.14f);
                    banner = (o.type == NpdObjType::BossNode) ? "BOSS CORE COUNTER-STRIKE!" : "SHIELD BREAK · DASH RESET!";
                    banner_timer = 1.4f;
                } else {
                    kill_player(phys);
                }
            } else if (o.type == NpdObjType::Block) {
                if (px + 0.42f > o.x && px - 0.42f < o.x + o.w) {
                    float top = o.y + o.h + 0.52f;
                    if (pvy <= 0.0f && py >= top - 0.65f && py <= top + 0.35f) {
                        py = top; pvy = 0.0f; grounded = true; is_high_jumping = false; slamming = false;
                        jump_hold_timer = 0.0f; jump_holding_active = false;
                    } else if (py < top - 0.65f && py + 0.4f > o.y && dash_timer <= 0.0f) {
                        kill_player(phys);
                    }
                }
            } else if ((o.type == NpdObjType::Pad || o.type == NpdObjType::SuperPad) &&
                       std::fabs(px - o.x) < 0.95f && py < 1.0f) {
                float boost = (o.type == NpdObjType::SuperPad && slamming) ? 24.5f : 19.5f;
                pvy = boost * grav;
                grounded = false;
                is_high_jumping = true;
                slamming = false;
                sfx_queue.push_back({"sfx_overdrive", 0.72f, 1.35f});
                emit_burst(o.x, 0.35f, 0.0f, 1.0f, 0.80f, 0.05f, 32, 8.5f, 0.14f, 0.48f, -12.0f);
                if (phys && jolt_piston_body != 0xFFFFFFFFu) {
                    phys->impulse_body(jolt_piston_body, {0.0f, 360.0f, 0.0f});
                }
            } else if (o.type == NpdObjType::Orb && !o.flag &&
                       std::hypot(px - o.x, py - o.y) < 1.42f && jump_buffer > 0.0f) {
                o.flag = true;
                pvy = 15.8f * grav;
                grounded = false;
                is_high_jumping = true;
                jump_buffer = 0.0f;
                jump_hold_timer = 0.10f;
                jump_holding_active = in.jump_down;
                sfx_queue.push_back({"sfx_pickup", 0.8f, 1.5f});
                emit_burst(o.x, o.y, 0.0f, 1.0f, 0.82f, 0.05f, 36, 8.5f, 0.14f, 0.46f, -6.0f);
            } else if (o.type == NpdObjType::Spike && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < 0.50f && py < 1.30f) {
                kill_player(phys);
            } else if (o.type == NpdObjType::SpikeTop && dash_timer <= 0.0f &&
                       std::fabs(px - o.x) < 0.50f && py > kTrackH - 0.85f) {
                kill_player(phys);
            } else if (o.type == NpdObjType::Saw && dash_timer <= 0.0f &&
                       std::hypot(px - o.x, py - o.y) < 1.22f) {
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
                ship_mode = false; grav = 1.0f;
                sfx_queue.push_back({"sfx_pickup", 0.78f, 1.0f});
                emit_burst(o.x, py, 0.0f, 0.0f, 0.96f, 1.0f, 32, 8.0f, 0.14f, 0.46f, -2.0f);
            } else if (o.type == NpdObjType::PortalGrav && std::fabs(px - o.x) < 0.9f && grav > 0.0f) {
                grav = -1.0f; pvy = 5.0f; grounded = false;
                sfx_queue.push_back({"sfx_overdrive", 0.85f, 1.3f});
                emit_burst(o.x, py, 0.0f, 1.0f, 0.14f, 0.56f, 44, 9.5f, 0.15f, 0.52f, 0.0f);
                banner = "ANTI-GRAV REACTOR · GRAVITY FLIP!";
                banner_timer = 1.8f;
            } else if (o.type == NpdObjType::PortalGravNorm && std::fabs(px - o.x) < 0.9f && grav < 0.0f) {
                grav = 1.0f; pvy = -5.0f; grounded = false;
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
        if (in.jump_released && !ship_mode && !grounded && pvy * grav > 3.2f && dash_timer <= 0.0f) {
            pvy *= 0.48f; // Crisp Variable Short-Hop cutoff!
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

    // Build High-Poly CAD-Grade Cook-Torrance PBR 3D Cyber-Mecha Scene & Particles into Vulkan Buffers!
    void build_3d_scene(std::vector<Vertex3D>& op_v, std::vector<uint32_t>& op_i,
                        std::vector<Vertex3D>& fx_v, std::vector<uint32_t>& fx_i,
                        const Physics3DWorld& phys, Vec3f& out_eye, Vec3f& out_tgt) const {
        op_v.clear(); op_i.clear();
        fx_v.clear(); fx_i.clear();

        const auto& m = current_meta();
        const float beat_f = elapsed * (bpm / 60.0f);
        const float beat_pulse = std::exp(-(beat_f - std::floor(beat_f)) * 6.5f);

        // Biome accent colors (crisp saturated OLED neon!)
        Vec4f accent_em = {0.0f, 2.3f, 2.8f, 4.0f};
        if (m.biome == 1) accent_em = {2.5f, 1.9f, 0.1f, 4.0f};
        else if (m.biome == 3) accent_em = {2.7f, 0.22f, 1.5f, 4.0f};
        else if (m.biome == 5) accent_em = {2.7f, 2.1f, 0.15f, 4.0f};

        const Vec4f titan_col  = {0.22f, 0.29f, 0.42f, 0.16f};
        const Vec4f pearl_col  = {0.42f, 0.50f, 0.64f, 0.14f};
        const Vec4f chrome_col = {0.78f, 0.86f, 0.96f, 0.08f};
        const Vec4f carbon_col = {0.07f, 0.09f, 0.15f, 0.34f};
        const Vec4f gunmet_col = {0.13f, 0.16f, 0.23f, 0.24f};
        const Vec4f metal_mat  = {0.0f, 0.0f, 0.0f, 2.0f};
        const Vec4f city_mat   = {0.0f, 0.0f, 0.0f, 4.0f};
        const Vec4f cyan_em    = {0.0f, 2.5f, 3.0f, 4.0f};
        const Vec4f crim_em    = {3.8f, 0.04f, 0.16f, 4.0f};
        const Vec4f gold_em    = {2.9f, 2.1f, 0.04f, 4.0f};
        const Vec4f orange_em  = {3.4f, 0.98f, 0.03f, 4.0f};
        const Vec4f mag_em     = {3.1f, 0.12f, 1.5f, 4.0f};
        const Vec4f emer_em    = {0.08f, 2.9f, 1.4f, 4.0f};

        // 1. Sculpted Maglev Viaduct Highway Deck + Beveled Guardrails + Magnetic Induction Coils + Bridge Piers
        mesh3d::push_obox(op_v, op_i, {px + 18.0f, -0.25f, 0.0f}, {56.0f, 0.25f, 3.25f}, {0,0,0},
                          {0.03f, 0.05f, 0.10f, 0.10f}, {0,0,0, 0.0f});
        // Chamfered steel-carbon side curbs & under-viaduct girder spine
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f, -0.05f,  2.78f}, {56.0f, 0.19f, 0.34f}, 0.06f, {0,0,0}, gunmet_col, metal_mat);
        mesh3d::push_beveled_box(op_v, op_i, {px + 18.0f, -0.05f, -2.78f}, {56.0f, 0.19f, 0.34f}, 0.06f, {0,0,0}, gunmet_col, metal_mat);
        mesh3d::push_obox(op_v, op_i, {px + 18.0f, -0.78f,  0.0f}, {56.0f, 0.28f, 1.65f}, {0,0,0}, carbon_col, metal_mat);
        // Glowing neon maglev guide strips inset on curbs
        mesh3d::push_obox(op_v, op_i, {px + 18.0f, 0.07f,  2.42f}, {56.0f, 0.055f, 0.09f}, {0,0,0}, {0.1f,0.92f,1.0f,0.1f}, accent_em);
        mesh3d::push_obox(op_v, op_i, {px + 18.0f, 0.07f, -2.42f}, {56.0f, 0.055f, 0.09f}, {0,0,0}, {0.1f,0.92f,1.0f,0.1f}, accent_em);
        // Periodic center-track magnetic induction plates & structural viaduct piers
        float coil0 = std::floor(px / 4.0f) * 4.0f;
        for (float kx = coil0 - 12.0f; kx <= coil0 + 52.0f; kx += 4.0f) {
            mesh3d::push_beveled_box(op_v, op_i, {kx, 0.02f, 0.0f}, {0.55f, 0.03f, 0.65f}, 0.015f, {0,0,0}, gunmet_col, metal_mat);
            mesh3d::push_obox(op_v, op_i, {kx, 0.052f, 0.0f}, {0.18f, 0.01f, 0.42f}, {0,0,0}, {0.1f,0.9f,1.0f,0.1f},
                              {accent_em.x * 0.55f, accent_em.y * 0.55f, accent_em.z * 0.55f, 4.0f});
        }

        // 2. Sculpted Cyber-Truss Overhead Gantries + Viaduct Bridge Piers + Glowing-Window Stepped Megacity
        float arch0 = std::floor(px / 15.0f) * 15.0f;
        for (float ax = arch0 - 15.0f; ax <= arch0 + 60.0f; ax += 15.0f) {
            // Deep bridge support piers reaching down into the abyss
            mesh3d::push_beveled_box(op_v, op_i, {ax, -9.5f, -2.1f}, {0.48f, 8.8f, 0.48f}, 0.10f, {0,0,0}, carbon_col, metal_mat);
            mesh3d::push_beveled_box(op_v, op_i, {ax, -9.5f,  2.1f}, {0.48f, 8.8f, 0.48f}, 0.10f, {0,0,0}, carbon_col, metal_mat);
            // Sculpted chamfered overhead gantry columns + chrome hydraulic conduits + angled corner gussets
            mesh3d::push_beveled_box(op_v, op_i, {ax, 3.05f, -3.15f}, {0.26f, 3.15f, 0.26f}, 0.06f, {0,0,0}, gunmet_col, metal_mat);
            mesh3d::push_beveled_box(op_v, op_i, {ax, 3.05f,  3.15f}, {0.26f, 3.15f, 0.26f}, 0.06f, {0,0,0}, gunmet_col, metal_mat);
            mesh3d::push_cylinder(op_v, op_i, {ax - 0.28f, 3.0f, -2.92f}, 0.06f, 0.06f, 3.0f, {0,0,0}, 8, chrome_col, metal_mat);
            mesh3d::push_cylinder(op_v, op_i, {ax - 0.28f, 3.0f,  2.92f}, 0.06f, 0.06f, 3.0f, {0,0,0}, 8, chrome_col, metal_mat);
            mesh3d::push_beveled_box(op_v, op_i, {ax, 5.45f, -2.55f}, {0.20f, 0.65f, 0.18f}, 0.04f, {-0.75f, 0, 0}, titan_col, metal_mat);
            mesh3d::push_beveled_box(op_v, op_i, {ax, 5.45f,  2.55f}, {0.20f, 0.65f, 0.18f}, 0.04f, { 0.75f, 0, 0}, titan_col, metal_mat);
            mesh3d::push_beveled_box(op_v, op_i, {ax, 6.18f,  0.0f}, {0.34f, 0.24f, 3.55f}, 0.06f, {0,0,0}, titan_col, metal_mat);
            mesh3d::push_obox(op_v, op_i, {ax, 5.88f, 0.0f}, {0.09f, 0.055f, 2.85f}, {0,0,0}, {0.1f,0.95f,1.0f,0.1f}, accent_em);
        }
        // Multi-tiered stepped cyberpunk megatowers placed at z < -16.5 with matType=4 -> AUTO GLOWING WINDOWS in PBR shader!
        float city0 = std::floor(px / 7.5f) * 7.5f;
        for (float cx = city0 - 15.0f; cx <= city0 + 68.0f; cx += 7.5f) {
            int idx = std::abs(static_cast<int>(std::round(cx / 7.5f)));
            float top_y = (5.8f + 7.2f * std::fabs(std::sin(idx * 1.43f + 0.5f))) * (0.94f + beat_pulse * 0.08f);
            float bot_y = -20.0f;
            float hh = (top_y - bot_y) * 0.5f;
            float zpos = -17.5f - static_cast<float>(idx % 3) * 3.2f;
            float w = 1.65f + static_cast<float>(idx % 2) * 0.45f;
            // Main tower shaft (matType=4 triggers procedural neon skyscraper windows!)
            mesh3d::push_obox(op_v, op_i, {cx, bot_y + hh, zpos}, {w, hh, w}, {0,0,0},
                              {0.05f, 0.07f, 0.14f, 0.32f}, city_mat);
            // Stepped upper crown setback + glowing cornice + communications spire
            float crown_h = 1.4f + static_cast<float>(idx % 3) * 0.65f;
            mesh3d::push_beveled_box(op_v, op_i, {cx, top_y + crown_h * 0.5f, zpos}, {w * 0.66f, crown_h * 0.5f, w * 0.66f},
                                     0.12f, {0,0,0}, gunmet_col, metal_mat);
            mesh3d::push_obox(op_v, op_i, {cx, top_y + 0.06f, zpos}, {w + 0.06f, 0.10f, w + 0.06f}, {0,0,0}, {0.15f,0.9f,1.0f,0.1f}, accent_em);
            mesh3d::push_cylinder(op_v, op_i, {cx, top_y + crown_h + 1.3f, zpos}, 0.11f, 0.03f, 1.3f, {0,0,0}, 6, chrome_col, metal_mat);
            if ((idx % 2) == 0) {
                mesh3d::push_ellipsoid(op_v, op_i, {cx, top_y + crown_h + 2.65f, zpos}, {0.16f, 0.16f, 0.16f}, {0,0,0}, 8, 5,
                                       {1.0f, 0.1f, 0.2f, 0.1f}, crim_em);
            }
        }

        // 3. High-Poly CAD-Grade 3D Cyber-Mecha Obstacles, Turrets, Portals & Cut-Gem Shards
        for (const auto& o : objects) {
            if (o.x < px - 14.0f || o.x > px + 52.0f) continue;
            if (o.type == NpdObjType::Spike || o.type == NpdObjType::SpikeTop) {
                // Sculpted Plasma Laser Emitter Turret: beveled plinth + 3-fin ribbed chrome heatsink + gold torus collar + faceted crystal lance!
                bool top = (o.type == NpdObjType::SpikeTop);
                float base_y = top ? (kTrackH + 0.45f) : 0.0f;
                Vec3f flip_rot = top ? Vec3f{3.14159f, 0.0f, 0.0f} : Vec3f{0.0f, 0.0f, 0.0f};
                float dir = top ? -1.0f : 1.0f;
                // Armored hex-beveled mounting socket + ribbed cooling fins (lathed profile)
                static constexpr float base_r[8] = {0.56f, 0.52f, 0.42f, 0.48f, 0.36f, 0.43f, 0.30f, 0.26f};
                static constexpr float base_y_p[8] = {0.00f, 0.10f, 0.14f, 0.20f, 0.24f, 0.30f, 0.34f, 0.40f};
                mesh3d::push_lathe(op_v, op_i, {o.x, base_y, 0.0f}, base_r, base_y_p, 8, flip_rot, 12, gunmet_col, metal_mat);
                // 4 angled armor clamp brackets around plinth
                for (int c = 0; c < 4; ++c) {
                    float ca = static_cast<float>(c) * 1.5708f + 0.7854f;
                    mesh3d::push_beveled_box(op_v, op_i, {o.x + std::cos(ca) * 0.42f, base_y + dir * 0.16f, std::sin(ca) * 0.42f},
                                             {0.10f, 0.15f, 0.08f}, 0.025f, {0.0f, -ca, dir * 0.32f}, chrome_col, metal_mat);
                }
                // Glowing hazard containment torus ring
                mesh3d::push_torus(op_v, op_i, {o.x, base_y + dir * 0.41f, 0.0f}, 0.31f, 0.055f, flip_rot, 18, 8,
                                   {0.98f, 0.76f, 0.05f, 0.14f}, gold_em);
                // Faceted crystalline crimson plasma spire (6-sided flat-faceted cut crystal!)
                static constexpr float lance_r[5] = {0.16f, 0.27f, 0.21f, 0.10f, 0.006f};
                static constexpr float lance_y[5] = {0.38f, 0.52f, 0.80f, 1.18f, 1.48f};
                mesh3d::push_lathe(op_v, op_i, {o.x, base_y, 0.0f}, lance_r, lance_y, 5,
                                   {flip_rot.x, elapsed * 1.8f, 0.0f}, 6, {0.92f, 0.02f, 0.10f, 0.08f}, crim_em, true);
                // Subtle translucent outer crimson energy aura cone
                mesh3d::push_cylinder(fx_v, fx_i, {o.x, base_y + dir * 0.94f, 0.0f}, top ? 0.03f : 0.31f, top ? 0.31f : 0.03f, 0.50f,
                                      {0, -elapsed * 2.2f, 0}, 8, {1.0f, 0.06f, 0.16f, 0.24f}, crim_em);
            } else if (o.type == NpdObjType::Block) {
                // Sculpted Industrial Maglev Elevated Deck with chamfered armor + structural ribs + chrome trim
                float cx = o.x + o.w * 0.5f;
                mesh3d::push_beveled_box(op_v, op_i, {cx, o.y + o.h * 0.5f, 0.0f}, {o.w * 0.5f, o.h * 0.5f, 0.94f}, 0.09f, {0,0,0}, carbon_col, metal_mat);
                mesh3d::push_beveled_box(op_v, op_i, {cx, o.y + o.h - 0.07f, 0.0f}, {o.w * 0.51f, 0.08f, 1.02f}, 0.03f, {0,0,0}, pearl_col, metal_mat);
                mesh3d::push_obox(op_v, op_i, {cx, o.y + o.h - 0.04f,  1.03f}, {o.w * 0.49f, 0.035f, 0.03f}, {0,0,0}, {0,0.96f,1,0.08f}, cyan_em);
                mesh3d::push_obox(op_v, op_i, {cx, o.y + o.h - 0.04f, -1.03f}, {o.w * 0.49f, 0.035f, 0.03f}, {0,0,0}, {0,0.96f,1,0.08f}, cyan_em);
                // Structural external chrome support ribs along the deck flank
                int ribs = std::max(2, static_cast<int>(o.w / 1.4f));
                for (int r = 0; r <= ribs; ++r) {
                    float rx = o.x + 0.35f + (o.w - 0.70f) * (static_cast<float>(r) / static_cast<float>(ribs));
                    mesh3d::push_beveled_box(op_v, op_i, {rx, o.y + o.h * 0.48f,  0.96f}, {0.09f, o.h * 0.42f, 0.07f}, 0.02f, {0,0,0}, titan_col, metal_mat);
                    mesh3d::push_beveled_box(op_v, op_i, {rx, o.y + o.h * 0.48f, -0.96f}, {0.09f, o.h * 0.42f, 0.07f}, 0.02f, {0,0,0}, titan_col, metal_mat);
                }
            } else if (o.type == NpdObjType::Pad || o.type == NpdObjType::SuperPad) {
                // Sculpted Jolt-Driven Hydraulic Catapult with 4 chrome shock pistons + glowing emitter torus!
                float piston_y = 0.26f + beat_pulse * 0.10f;
                if (jolt_piston_body != 0xFFFFFFFFu) {
                    piston_y += std::clamp(phys.get_body_position(jolt_piston_body).y - 0.35f, -0.14f, 0.26f);
                }
                Vec4f pem = (o.type == NpdObjType::SuperPad) ? cyan_em : gold_em;
                mesh3d::push_beveled_box(op_v, op_i, {o.x, 0.09f, 0.0f}, {0.82f, 0.09f, 0.76f}, 0.04f, {0,0,0}, gunmet_col, metal_mat);
                // 4 corner hydraulic shock absorber struts connecting base to moving launch plate
                const float sx[4] = {-0.52f, 0.52f, -0.52f, 0.52f};
                const float sz[4] = {-0.46f, -0.46f, 0.46f, 0.46f};
                for (int k = 0; k < 4; ++k) {
                    mesh3d::push_cylinder(op_v, op_i, {o.x + sx[k], piston_y * 0.5f, sz[k]}, 0.055f, 0.055f, piston_y * 0.5f,
                                          {0,0,0}, 8, chrome_col, metal_mat);
                }
                mesh3d::push_beveled_box(op_v, op_i, {o.x, piston_y, 0.0f}, {0.66f, 0.065f, 0.60f}, 0.025f, {0,0,0}, titan_col, metal_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, piston_y + 0.075f, 0.0f}, 0.44f, 0.055f, {0,0,0}, 20, 8, {1.0f, 0.85f, 0.12f, 0.10f}, pem);
            } else if (o.type == NpdObjType::Orb && !o.flag) {
                // Dual-Gimbal Sculpted Golden Gyro Orb (2 counter-rotating smooth toruses + glowing core sphere!)
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y, 0.0f}, {0.26f, 0.26f, 0.26f}, {0,0,0}, 14, 8, {1.0f, 0.90f, 0.25f, 0.06f}, gold_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.52f, 0.055f, {elapsed * 2.8f, elapsed * 3.4f, 0.0f}, 22, 8, chrome_col, metal_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.68f, 0.050f, {-elapsed * 2.2f, 1.1f, elapsed * 2.6f}, 24, 8, {1.0f, 0.82f, 0.1f, 0.10f}, gold_em);
            } else if (o.type == NpdObjType::Barrier || o.type == NpdObjType::BossNode) {
                // Armored Emitter Pylons with chrome capacitor rings + holographic hexagonal shield wall
                Vec4f bem = (o.type == NpdObjType::BossNode) ? crim_em : orange_em;
                for (float pz : {-1.25f, 1.25f}) {
                    mesh3d::push_beveled_box(op_v, op_i, {o.x, o.y + o.h * 0.5f, pz}, {0.20f, o.h * 0.5f, 0.20f}, 0.05f, {0,0,0}, gunmet_col, metal_mat);
                    mesh3d::push_torus(op_v, op_i, {o.x, o.y + o.h * 0.25f, pz}, 0.26f, 0.045f, {0,0,0}, 14, 6, chrome_col, bem);
                    mesh3d::push_torus(op_v, op_i, {o.x, o.y + o.h * 0.75f, pz}, 0.26f, 0.045f, {0,0,0}, 14, 6, chrome_col, bem);
                }
                if (!o.flag) {
                    mesh3d::push_obox(fx_v, fx_i, {o.x, o.y + o.h * 0.5f, 0.0f}, {0.06f, o.h * 0.48f, 1.08f}, {0,0,0}, {1.0f, 0.48f, 0.06f, 0.48f}, bem);
                    // Glowing horizontal scan-bars across shield face
                    for (int sb = 0; sb < 3; ++sb) {
                        float sy = o.y + o.h * (0.22f + sb * 0.28f);
                        mesh3d::push_cylinder(op_v, op_i, {o.x, sy, 0.0f}, 0.04f, 0.04f, 1.08f, {1.5708f, 0, 0}, 8, {1.0f, 0.7f, 0.1f, 0.1f}, bem);
                    }
                }
            } else if (o.type == NpdObjType::Shard && !o.flag) {
                // Faceted Cut-Diamond Gold Beat Shard + Spinning Orbit Halo!
                float bob = std::sin(elapsed * 5.0f + o.x) * 0.16f;
                static constexpr float gem_r[4] = {0.005f, 0.32f, 0.22f, 0.005f};
                static constexpr float gem_y[4] = {-0.46f, 0.02f, 0.22f, 0.46f};
                mesh3d::push_lathe(op_v, op_i, {o.x, o.y + bob, 0.0f}, gem_r, gem_y, 4,
                                   {0.25f, elapsed * 3.6f, 0.0f}, 6, {1.0f, 0.88f, 0.18f, 0.06f}, gold_em, true);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y + bob, 0.0f}, 0.50f, 0.032f, {1.2f, elapsed * 2.8f, 0.4f}, 20, 6, chrome_col, gold_em);
            } else if (o.type == NpdObjType::Saw) {
                // Heavy Industrial Rotary Ion Sawblade: hydraulic arm + lathed bearing hub + chrome rotor torus + 12 swept plasma blades!
                float anchor_y = o.flag ? (kTrackH + 0.5f) : 0.0f;
                mesh3d::push_cylinder(op_v, op_i, {o.x, (anchor_y + o.y) * 0.5f, -0.34f}, 0.11f, 0.11f, std::fabs(o.y - anchor_y) * 0.5f,
                                      {0,0,0}, 10, chrome_col, metal_mat);
                mesh3d::push_beveled_box(op_v, op_i, {o.x, anchor_y, -0.34f}, {0.36f, 0.14f, 0.30f}, 0.04f, {0,0,0}, gunmet_col, metal_mat);
                // Lathed hub + spinning titanium torus rim
                mesh3d::push_cylinder(op_v, op_i, {o.x, o.y, 0.0f}, 0.46f, 0.46f, 0.16f, {1.5708f, 0.0f, -elapsed * 8.5f}, 16, gunmet_col, metal_mat);
                mesh3d::push_ellipsoid(op_v, op_i, {o.x, o.y, 0.0f}, {0.22f, 0.22f, 0.22f}, {0,0,0}, 12, 6, {1.0f, 0.1f, 0.2f, 0.1f}, crim_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 0.66f, 0.095f, {1.5708f, 0.0f, 0.0f}, 22, 8, pearl_col, metal_mat);
                for (int t = 0; t < 12; ++t) {
                    float a = static_cast<float>(t) * (6.28318f / 12.0f) - elapsed * 8.5f;
                    mesh3d::push_beveled_box(op_v, op_i, {o.x + std::cos(a) * 0.86f, o.y + std::sin(a) * 0.86f, 0.0f},
                                             {0.23f, 0.075f, 0.055f}, 0.02f, {0, 0, a + 0.34f}, {0.92f, 0.04f, 0.12f, 0.10f}, crim_em);
                }
            } else if (o.type == NpdObjType::LaserGate) {
                bool on = (std::sin(elapsed * o.freq * 3.14159f) > 0.15f);
                mesh3d::push_beveled_box(op_v, op_i, {o.x, 0.14f, 0.0f}, {0.38f, 0.14f, 0.95f}, 0.04f, {0,0,0}, gunmet_col, metal_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, 0.28f, 0.0f}, 0.28f, 0.05f, {0,0,0}, 16, 6, chrome_col, on ? crim_em : metal_mat);
                if (on) {
                    mesh3d::push_obox(fx_v, fx_i, {o.x, 1.48f, 0.0f}, {0.09f, 1.32f, 0.88f}, {0,0,0}, {1.0f, 0.05f, 0.16f, 0.65f}, crim_em);
                }
            } else if (o.type == NpdObjType::PortalShip || o.type == NpdObjType::PortalCube ||
                       o.type == NpdObjType::PortalGrav || o.type == NpdObjType::PortalGravNorm ||
                       o.type == NpdObjType::RelayGate) {
                // Monumental 3D Stargate Ring: heavy smooth titanium torus + 8 armored radial clamps + spinning plasma torus!
                Vec4f pem = (o.type == NpdObjType::RelayGate) ? emer_em :
                            ((o.type == NpdObjType::PortalGrav || o.type == NpdObjType::PortalGravNorm) ? mag_em : cyan_em);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 2.18f, 0.20f, {0.0f, 0.0f, 1.5708f}, 28, 10, titan_col, metal_mat);
                mesh3d::push_torus(op_v, op_i, {o.x, o.y, 0.0f}, 1.94f, 0.075f, {elapsed * 1.4f, 0.0f, 1.5708f}, 24, 8, chrome_col, pem);
                for (int s = 0; s < 8; ++s) {
                    float a = static_cast<float>(s) * (6.28318f / 8.0f) + elapsed * 0.45f;
                    mesh3d::push_beveled_box(op_v, op_i, {o.x, o.y + std::cos(a) * 2.25f, std::sin(a) * 2.25f},
                                             {0.28f, 0.24f, 0.24f}, 0.05f, {a, 0, 0}, gunmet_col, metal_mat);
                }
                mesh3d::push_cylinder(fx_v, fx_i, {o.x, o.y, 0.0f}, 1.86f, 1.86f, 0.04f, {0.0f, 0.0f, 1.5708f}, 20, {0.2f, 0.9f, 1.0f, 0.28f}, pem);
            }
        }

        // 4. Sculpted CAD-Grade Hero: "AEGIS-IX" Gyro-Armored Cyber-Mecha Core OR "VALKYRIE-X" Aerospace Fighter Jet!
        if (!dead) {
            Vec4f core_em = (dash_timer > 0.0f) ? orange_em : (is_high_jumping ? gold_em : (grav > 0.0f ? cyan_em : mag_em));
            if (!ship_mode) {
                // Smooth quantum energy sphere core + dual counter-rotating orthogonal chrome gyro-torus rings!
                mesh3d::push_ellipsoid(op_v, op_i, {px, py, 0.0f}, {0.23f, 0.23f, 0.23f}, {0,0,0}, 16, 10,
                                       {0.85f, 0.98f, 1.0f, 0.05f}, core_em);
                mesh3d::push_torus(op_v, op_i, {px, py, 0.0f}, 0.34f, 0.036f, {elapsed * 3.8f, elapsed * 2.5f, -prot}, 22, 8, chrome_col, metal_mat);
                mesh3d::push_torus(op_v, op_i, {px, py, 0.0f}, 0.40f, 0.028f, {-elapsed * 2.9f, 1.5708f, elapsed * 3.2f}, 22, 8, pearl_col, core_em);

                // 4 Articulated Multi-Piece Sculpted Aerospace Armor Petals (driven by Jolt spring!)
                float gap = 0.35f + wing_flare_spring.value * 0.20f;
                for (int i = 0; i < 4; ++i) {
                    float ang = static_cast<float>(i) * 1.5707963f + 0.785398f - prot;
                    float ca = std::cos(ang), sa = std::sin(ang);
                    Vec3f ppos{px + ca * gap, py + sa * gap, 0.0f};
                    // Beveled primary titanium-carbon armor plate
                    mesh3d::push_beveled_box(op_v, op_i, ppos, {0.145f, 0.27f, 0.26f}, 0.045f, {0, 0, ang}, pearl_col, metal_mat);
                    // Outer dark-carbon chamfered ridge plate
                    mesh3d::push_beveled_box(op_v, op_i, {px + ca * (gap + 0.09f), py + sa * (gap + 0.09f), 0.0f},
                                             {0.06f, 0.21f, 0.16f}, 0.02f, {0, 0, ang}, gunmet_col, metal_mat);
                    // Cylindrical chrome hinge actuator linking petal to inner gyro core
                    mesh3d::push_cylinder(op_v, op_i, {px + ca * (gap * 0.62f), py + sa * (gap * 0.62f), 0.0f},
                                          0.05f, 0.05f, 0.22f, {1.5708f, 0, 0}, 10, chrome_col, metal_mat);
                    // Glowing energy channel recessed on BOTH Z-flanks of each petal
                    mesh3d::push_obox(op_v, op_i, {ppos.x, ppos.y,  0.265f}, {0.09f, 0.04f, 0.018f}, {0, 0, ang}, {0.8f,0.98f,1.0f,0.08f}, core_em);
                    mesh3d::push_obox(op_v, op_i, {ppos.x, ppos.y, -0.265f}, {0.09f, 0.04f, 0.018f}, {0, 0, ang}, {0.8f,0.98f,1.0f,0.08f}, core_em);
                    // Swept aerodynamic chrome micro-stabilizer fin on outer flank
                    mesh3d::push_wing_foil(op_v, op_i, {px + ca * (gap + 0.10f), py + sa * (gap + 0.10f), 0.16f},
                                           0.22f, 0.08f, 0.18f, -0.06f, 0.04f, {0, 0, ang}, chrome_col, metal_mat);
                    mesh3d::push_wing_foil(op_v, op_i, {px + ca * (gap + 0.10f), py + sa * (gap + 0.10f), -0.16f},
                                           0.22f, 0.08f, -0.18f, -0.06f, 0.04f, {0, 0, ang}, chrome_col, metal_mat);
                }
                // Phase Dash aerodynamic energy shock-cone wrapping front nose!
                if (dash_timer > 0.0f) {
                    static constexpr float cone_r[4] = {0.72f, 0.52f, 0.24f, 0.01f};
                    static constexpr float cone_y[4] = {-0.25f, 0.22f, 0.65f, 0.98f};
                    mesh3d::push_lathe(fx_v, fx_i, {px + 0.35f, py, 0.0f}, cone_r, cone_y, 4,
                                       {0.0f, 0.0f, -1.5708f}, 14, {1.0f, 0.58f, 0.08f, 0.42f}, orange_em);
                }
            } else {
                // Sculpted "VALKYRIE-X" Aerospace Twin-Wing Cyber Fighter Jet!
                // Lathed streamlined fuselage (pointed nose -> cockpit -> engine bay) rotated along +X
                static constexpr float jet_r[7] = {0.14f, 0.22f, 0.25f, 0.23f, 0.17f, 0.08f, 0.01f};
                static constexpr float jet_y[7] = {-0.72f, -0.45f, -0.10f, 0.25f, 0.52f, 0.76f, 0.96f};
                mesh3d::push_lathe(op_v, op_i, {px, py, 0.0f}, jet_r, jet_y, 7, {0, 0, prot - 1.5708f}, 14, pearl_col, metal_mat);
                // Smooth curved cyan glass canopy dome
                mesh3d::push_ellipsoid(op_v, op_i, {px + 0.18f, py + 0.16f, 0.0f}, {0.34f, 0.12f, 0.15f}, {0, 0, prot}, 14, 7,
                                       {0.15f, 0.96f, 1.0f, 0.05f}, cyan_em);
                // Swept aerodynamic delta main wings + wingtip plasma rails
                mesh3d::push_wing_foil(op_v, op_i, {px - 0.05f, py - 0.02f,  0.18f}, 0.78f, 0.24f,  0.86f, -0.34f, 0.08f, {0, 0, prot}, titan_col, metal_mat);
                mesh3d::push_wing_foil(op_v, op_i, {px - 0.05f, py - 0.02f, -0.18f}, 0.78f, 0.24f, -0.86f, -0.34f, 0.08f, {0, 0, prot}, titan_col, metal_mat);
                // Canted twin V-tail vertical stabilizers
                mesh3d::push_wing_foil(op_v, op_i, {px - 0.42f, py + 0.08f,  0.14f}, 0.34f, 0.12f,  0.34f, -0.16f, 0.05f, { 0.85f, 0, prot}, chrome_col, metal_mat);
                mesh3d::push_wing_foil(op_v, op_i, {px - 0.42f, py + 0.08f, -0.14f}, 0.34f, 0.12f, -0.34f, -0.16f, 0.05f, {-0.85f, 0, prot}, chrome_col, metal_mat);
                // Twin lathed afterburner exhaust bells + glowing plasma thruster rings
                for (float tz : {-0.18f, 0.18f}) {
                    static constexpr float noz_r[4] = {0.10f, 0.13f, 0.11f, 0.08f};
                    static constexpr float noz_y[4] = {-0.16f, -0.05f, 0.08f, 0.14f};
                    mesh3d::push_lathe(op_v, op_i, {px - 0.72f, py - 0.02f, tz}, noz_r, noz_y, 4, {0, 0, prot - 1.5708f}, 12, gunmet_col, metal_mat);
                    mesh3d::push_torus(op_v, op_i, {px - 0.84f, py - 0.02f, tz}, 0.09f, 0.028f, {0, 0, prot - 1.5708f}, 14, 6, {1,0.9,0.2,0.08f}, gold_em);
                }
            }
        }

        // 5. Giant Sculpted 3D Mechanical Guardian Boss — "ARCHON-OMEGA" (Lv.17 & Lv.18!)
        if (m.has_boss && boss_hp > 0) {
            float bx = px + 14.2f;
            float by = 2.75f + std::sin(elapsed * 2.1f) * 0.72f;
            // Lathed armored spherical war-chassis with recessed equatorial armor trench
            static constexpr float boss_r[9] = {0.02f, 0.72f, 1.18f, 1.32f, 1.12f, 1.32f, 1.18f, 0.72f, 0.02f};
            static constexpr float boss_y[9] = {-1.38f, -1.16f, -0.68f, -0.18f, 0.00f, 0.18f, 0.68f, 1.16f, 1.38f};
            mesh3d::push_lathe(op_v, op_i, {bx, by, 0.0f}, boss_r, boss_y, 9, {0.0f, elapsed * 0.55f, 0.0f}, 22, gunmet_col, metal_mat);
            // 6 Sculpted beveled radial armor petals framing the war-core
            for (int p = 0; p < 6; ++p) {
                float a = static_cast<float>(p) * (6.28318f / 6.0f) + elapsed * 0.55f;
                mesh3d::push_beveled_box(op_v, op_i, {bx + std::cos(a) * 1.32f, by + std::sin(a) * 0.15f, std::sin(a) * 1.32f},
                                         {0.26f, 0.92f, 0.48f}, 0.07f, {0.0f, -a, 0.18f}, pearl_col, metal_mat);
            }
            // Concentric Multi-Stage Crimson Optic Iris Eye facing the player (-X)!
            mesh3d::push_torus(op_v, op_i, {bx - 1.24f, by, 0.0f}, 0.74f, 0.12f, {0.0f, 0.0f, 1.5708f}, 24, 8, chrome_col, metal_mat);
            mesh3d::push_torus(op_v, op_i, {bx - 1.32f, by, 0.0f}, 0.54f, 0.055f, {0.0f, 0.0f, 1.5708f}, 20, 8, {1,0.1,0.2,0.1f}, crim_em);
            mesh3d::push_ellipsoid(op_v, op_i, {bx - 1.16f, by, 0.0f}, {0.34f, 0.48f, 0.48f}, {0,0,0}, 16, 10,
                                   {0.96f, 0.03f, 0.12f, 0.04f}, crim_em);
            // 8 Rotating mechanical iris shutter fins around the crimson eye
            for (int f = 0; f < 8; ++f) {
                float fa = static_cast<float>(f) * 0.7854f - elapsed * 1.8f;
                mesh3d::push_beveled_box(op_v, op_i, {bx - 1.28f, by + std::cos(fa) * 0.86f, std::sin(fa) * 0.86f},
                                         {0.10f, 0.22f, 0.10f}, 0.025f, {fa + 0.35f, 0.0f, 0.0f}, titan_col, metal_mat);
            }
            // Dual Counter-Rotating Giant Gyroscopic Halo Rings studded with glowing energy capacitors!
            mesh3d::push_torus(op_v, op_i, {bx, by, 0.0f}, 2.15f, 0.14f, {elapsed * 1.1f, 0.25f, 1.5708f}, 32, 10, titan_col, metal_mat);
            mesh3d::push_torus(op_v, op_i, {bx, by, 0.0f}, 2.52f, 0.08f, {-elapsed * 0.85f, -0.35f, 1.5708f}, 32, 8, chrome_col, gold_em);
            for (int n = 0; n < 6; ++n) {
                float na = static_cast<float>(n) * (6.28318f / 6.0f) + elapsed * 1.1f;
                mesh3d::push_ellipsoid(op_v, op_i, {bx, by + std::cos(na) * 2.15f, std::sin(na) * 2.15f},
                                       {0.20f, 0.20f, 0.20f}, {0,0,0}, 10, 6, {1.0f, 0.1f, 0.2f, 0.08f}, crim_em);
            }
            // Twin Articulated Floating Wing-Cannon Pods (z = +/- 2.65) aiming forward!
            for (float side : {-1.0f, 1.0f}) {
                float py_pod = by + std::cos(elapsed * 2.6f + side) * 0.32f;
                float pz_pod = side * 2.65f;
                mesh3d::push_beveled_box(op_v, op_i, {bx - 0.35f, py_pod, pz_pod}, {0.72f, 0.38f, 0.36f}, 0.08f, {0,0,0}, pearl_col, metal_mat);
                mesh3d::push_wing_foil(op_v, op_i, {bx - 0.15f, py_pod, pz_pod + side * 0.30f}, 1.15f, 0.35f, side * 0.95f, -0.30f, 0.12f,
                                       {side * 0.28f, 0, 0}, gunmet_col, metal_mat);
                // Lathed plasma cannon barrel + glowing crimson muzzle halo
                static constexpr float gun_r[5] = {0.16f, 0.20f, 0.14f, 0.17f, 0.12f};
                static constexpr float gun_y[5] = {-0.65f, -0.25f, 0.20f, 0.55f, 0.82f};
                mesh3d::push_lathe(op_v, op_i, {bx - 1.35f, py_pod, pz_pod}, gun_r, gun_y, 5, {0, 0, 1.5708f}, 12, chrome_col, metal_mat);
                mesh3d::push_torus(op_v, op_i, {bx - 2.18f, py_pod, pz_pod}, 0.17f, 0.042f, {0, 0, 1.5708f}, 14, 6, {1,0.1,0.2,0.1f}, crim_em);
            }
        }

        // 6. Jolt 3D Shatter Armor Debris + Volumetric Trail + 3D Soft Particles
        for (const auto& d : phys.debris) {
            mesh3d::push_beveled_box(op_v, op_i, {d.x, d.y, d.z}, {d.size, d.size * 0.55f, d.size * 0.85f}, d.size * 0.18f, {0.4f, 0.7f, 0.2f},
                                     {d.r, d.g, d.b, 0.18f}, {d.r * d.emissive, d.g * d.emissive, d.b * d.emissive, 4.0f});
        }
        for (size_t i = 1; i < trail.size(); ++i) {
            float u = static_cast<float>(i) / static_cast<float>(trail.size());
            Vec4f tem = (dash_timer > 0.0f) ? orange_em : (is_high_jumping ? gold_em : (grav > 0.0f ? cyan_em : mag_em));
            mesh3d::push_obox(fx_v, fx_i, trail[i], {0.22f, 0.14f * u, 0.08f * u}, {0,0,0}, {0.2f, 0.9f, 1.0f, u * 0.55f}, tem);
        }
        for (const auto& pt : particles) {
            float al = std::clamp(pt.life / std::max(pt.max_life, 0.01f), 0.0f, 1.0f);
            float sz = pt.size * (0.45f + 0.55f * al);
            mesh3d::push_obox(fx_v, fx_i, {pt.x, pt.y, pt.z}, {sz, sz, sz}, {0.5f, 0.5f, 0.5f},
                              {pt.r, pt.g, pt.b, al * 0.85f}, {pt.r * 2.4f, pt.g * 2.4f, pt.b * 2.4f, 5.0f});
        }

        // 7. Smooth Spring-Blended Dual 3D Cinema Camera (Closer hero framing showcasing CAD armor bevels & Boss!)
        float blend = std::clamp(cam_chase_blend.value, 0.0f, 1.0f);
        float cy = cam_y_spring.value;
        Vec3f side_eye{px + 2.3f, 3.10f + cy * 0.24f, 12.6f};
        Vec3f side_tgt{px + 3.1f, 1.68f + cy * 0.24f, 0.0f};
        Vec3f chase_eye{px - 6.8f, 2.95f + cy * 0.42f, 0.95f};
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
