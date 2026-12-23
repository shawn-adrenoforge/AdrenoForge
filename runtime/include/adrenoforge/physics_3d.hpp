#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace adrenoforge {

struct Vec3f {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

struct Vec4f {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;
};

struct Quatf {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
};

inline Vec3f quat_rotate(Quatf q, Vec3f v) {
    // v' = v + 2 * cross(q.xyz, cross(q.xyz, v) + q.w * v)
    float tx = 2.0f * (q.y * v.z - q.z * v.y);
    float ty = 2.0f * (q.z * v.x - q.x * v.z);
    float tz = 2.0f * (q.x * v.y - q.y * v.x);
    return {
        v.x + q.w * tx + (q.y * tz - q.z * ty),
        v.y + q.w * ty + (q.z * tx - q.x * tz),
        v.z + q.w * tz + (q.x * ty - q.y * tx)
    };
}

// Second-Order Spring-Damper (a = w^2 * (target - x) - 2 * zeta * w * v)
// zeta = 1.0 -> critically damped (fastest settle without overshoot); zeta < 1.0 -> snappy mechanical rebound
struct SpringDamper1D {
    float value = 0.0f;
    float velocity = 0.0f;

    void reset(float v = 0.0f) {
        value = v;
        velocity = 0.0f;
    }

    float update(float target, float dt, float freq_hz = 6.0f, float damping_ratio = 0.85f) {
        if (dt <= 0.0f) return value;
        const float omega = 2.0f * 3.14159265f * std::max(0.5f, freq_hz);
        const float zeta = std::max(0.05f, damping_ratio);
        // Semi-implicit Euler sub-stepped to stay unconditionally stable even at high frequencies
        const int sub = dt > 0.01f ? 2 : 1;
        const float h = dt / static_cast<float>(sub);
        for (int i = 0; i < sub; ++i) {
            float acc = (omega * omega) * (target - value) - (2.0f * zeta * omega) * velocity;
            velocity += acc * h;
            value += velocity * h;
        }
        return value;
    }
};

struct WaterRipple {
    float x = 0.0f;
    float z = 0.0f;
    float age = 0.0f;
    float strength = 0.0f;
};

struct PhysProp {
    int id = 0;
    int kind = 0; // 0 = wooden dock crate (BoxShape), 1 = explosive red fuel barrel (CylinderShape)
    uint32_t jolt_body_id = 0xFFFFFFFFu;
    float x = 0.0f, y = 0.45f, z = 0.2f;
    float vx = 0.0f, vy = 0.0f, vz = 0.0f;
    Quatf rot{0.0f, 0.0f, 0.0f, 1.0f};
    float half_w = 0.48f, half_h = 0.48f, half_d = 0.48f;
    float hp = 30.0f;
    bool alive = true;
    bool was_airborne = false;
};

struct PhysDebris {
    uint32_t jolt_body_id = 0xFFFFFFFFu;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    Quatf rot{0.0f, 0.0f, 0.0f, 1.0f};
    float size = 0.12f;
    float r = 1.0f, g = 0.6f, b = 0.2f;
    float emissive = 0.0f;
    float ttl = 1.5f;
};

struct RagdollPart {
    uint32_t jolt_body_id = 0xFFFFFFFFu;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    Quatf rot{0.0f, 0.0f, 0.0f, 1.0f};
    float hx = 0.2f, hy = 0.2f, hz = 0.2f;
    float r = 0.25f, g = 0.3f, b = 0.4f;
    float er = 0.0f, eg = 0.0f, eb = 0.0f;
    float ttl = 4.5f;
    bool was_air = true;
};

struct PhysicsSelfTestReport {
    bool all_passed = false;
    bool fixed_step_120hz_ok = false;
    bool bounce_energy_ok = false;
    bool damping_decay_ok = false;
    bool ccd_anti_tunnel_ok = false;
    bool slider_limit_ok = false;
    bool hinge_limit_ok = false;
    bool sixdof_rail_ok = false;
    bool swing_twist_ragdoll_ok = false;
    float drop_height_m = 4.0f;
    float rebound_height_m = 0.0f;
    float ccd_final_x = 0.0f;
    float slider_max_y_offset = 0.0f;
    float hinge_max_deg = 0.0f;
    float sixdof_max_z_drift = 0.0f;
    float ragdoll_max_limb_dist = 0.0f;
};

struct ClothChain {
    static constexpr int kNodes = 5;
    std::array<Vec3f, kNodes> pos{};
    std::array<Vec3f, kNodes> prev{};
    bool initialized = false;

    void reset(Vec3f anchor, float facing) {
        for (int i = 0; i < kNodes; ++i) {
            pos[i]  = {anchor.x - facing * (i * 0.22f), anchor.y - i * 0.06f, anchor.z - 0.12f};
            prev[i] = pos[i];
        }
        initialized = true;
    }

    void update(Vec3f anchor, float facing, float wind_t, float dt) {
        if (!initialized) reset(anchor, facing);
        const float dt2 = dt * dt;
        pos[0] = anchor;
        prev[0] = anchor;
        for (int i = 1; i < kNodes; ++i) {
            Vec3f cur = pos[i];
            float vx = (cur.x - prev[i].x) * 0.90f;
            float vy = (cur.y - prev[i].y) * 0.90f;
            float vz = (cur.z - prev[i].z) * 0.90f;
            prev[i] = cur;
            float wind_x = -facing * 7.5f + std::sin(wind_t * 6.5f + i * 1.1f) * 3.8f;
            float wind_y = -6.5f + std::cos(wind_t * 5.2f + i * 0.9f) * 2.2f;
            float wind_z = std::sin(wind_t * 4.3f + i * 1.4f) * 2.4f;
            pos[i].x += vx + wind_x * dt2;
            pos[i].y = std::max(0.08f, pos[i].y + vy + wind_y * dt2);
            pos[i].z += vz + wind_z * dt2;
        }
        const float seg_len = 0.24f;
        for (int iter = 0; iter < 3; ++iter) {
            pos[0] = anchor;
            for (int i = 1; i < kNodes; ++i) {
                float dx = pos[i].x - pos[i - 1].x;
                float dy = pos[i].y - pos[i - 1].y;
                float dz = pos[i].z - pos[i - 1].z;
                float d = std::sqrt(dx * dx + dy * dy + dz * dz);
                if (d > 1e-4f) {
                    float diff = (d - seg_len) / d;
                    pos[i].x -= dx * diff;
                    pos[i].y -= dy * diff;
                    pos[i].z -= dz * diff;
                }
            }
        }
    }
};

struct JoltWorldImpl;

struct Physics3DWorld {
    // 120Hz Deterministic Fixed-Timestep Simulation Constants
    static constexpr float kFixedDt = 1.0f / 120.0f;
    static constexpr int   kMaxSubStepsPerFrame = 4;

    // Hero physical kinematics (backed by Jolt NarrowPhase raycast/CCD + rigid-body pushing!)
    float hero_vx = 0.0f;
    float hero_vy = 0.0f;
    bool hero_grounded = true;
    int hero_jumps_left = 2;
    float hero_squash = 1.0f;
    float hero_step_accum = 0.0f;
    float hero_run_phase = 0.0f;
    float hero_air_cleave = 0.0f;

    // Fixed-step accumulator & spring dampers
    float fixed_accum_ = 0.0f;
    SpringDamper1D squash_spring;

    ClothChain hero_scarf;
    ClothChain boss_cape;

    std::vector<PhysProp> props;
    std::vector<PhysDebris> debris;
    std::vector<RagdollPart> ragdolls;
    std::vector<WaterRipple> ripples;
    uint32_t rng_ = 0x9E3779B9u;

    // Live Jolt Physics v5.2.0 telemetry
    uint32_t jolt_active_bodies = 0;
    uint32_t jolt_constraint_count = 0;
    uint32_t jolt_ccd_bodies = 0;
    uint64_t jolt_fixed_steps_total = 0;
    int jolt_substeps_last_frame = 0;
    float jolt_step_us = 0.0f;
    std::shared_ptr<JoltWorldImpl> jolt;

    Physics3DWorld();
    ~Physics3DWorld();
    Physics3DWorld(const Physics3DWorld&) = delete;
    Physics3DWorld& operator=(const Physics3DWorld&) = delete;
    Physics3DWorld(Physics3DWorld&&) noexcept;
    Physics3DWorld& operator=(Physics3DWorld&&) noexcept;

    float rand01() {
        rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
        return static_cast<float>(rng_ & 0xFFFFu) / 65535.0f;
    }

    void reset_harbor_props();
    int spawn_rigid_box(float x, float y, float z, float hx, float hy, float hz, float mass = 22.0f);
    int spawn_fuel_barrel(float x, float y, float z);

    // Real Jolt NarrowPhaseQuery::CastRay downward to detect pier floor OR stacked crates/barrels!
    float raycast_ground(float x, float y_from, float z) const;

    // Real Jolt NarrowPhaseQuery::CastShape (Swept Sphere CCD) preventing tunneling at 120Hz high speeds!
    bool sweep_sphere_ccd(Vec3f start, Vec3f delta, float radius, float& out_fraction, Vec3f& out_normal) const;

    // Real Jolt Mechanical Constraints & Hard Limits (Slider / Hinge / SixDOF)
    uint32_t create_hydraulic_piston(float x, float y, float z, float min_slide, float max_slide, float spring_hz = 4.5f, float damping = 0.72f);
    uint32_t create_hinged_wing(float x, float y, float z, float min_deg, float max_deg);
    uint32_t create_planar_rail_body(float x, float y, float half_extent, float mass = 5.0f);
    void impulse_body(uint32_t body_id, Vec3f linear_impulse, Vec3f angular_impulse = {0.0f, 0.0f, 0.0f});
    Vec3f get_body_position(uint32_t body_id) const;
    Quatf get_body_rotation(uint32_t body_id) const;

    // Real Jolt body interaction when KAI-09 or flying enemies crash into crates & rolling barrels
    void push_props_near(float x, float y, float z, float vx, float radius);

    void spawn_ripple(float x, float z, float strength = 1.0f);
    void spawn_debris_burst(float x, float y, float z, int count,
                            float r, float g, float b, float emissive,
                            float speed, float size = 0.11f);
    void spawn_hit_sparks(float x, float y, float z, float dir, bool heavy);
    void spawn_ragdoll_ko(float x, float y, float z, float vx, float vy, int etype);
    int apply_combat_impulse(float cx, float cy, float radius, float push_dir, float dmg, float& out_explosion_x);
    void step(float dt);

    // Deterministic Scientific Physics Verification Suite (Restitution, Damping, CCD, Slider/Hinge/SixDOF/SwingTwist)
    static PhysicsSelfTestReport run_scientific_self_test();
};

} // namespace adrenoforge
