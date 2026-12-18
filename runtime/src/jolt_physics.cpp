#include "adrenoforge/physics_3d.hpp"

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyActivationListener.h>

#include <chrono>
#include <mutex>

namespace adrenoforge {

namespace {

namespace Layers {
static constexpr JPH::ObjectLayer NON_MOVING = 0;
static constexpr JPH::ObjectLayer MOVING     = 1;
static constexpr JPH::ObjectLayer NUM_LAYERS = 2;
} // namespace Layers

namespace BroadPhaseLayers {
static constexpr JPH::BroadPhaseLayer NON_MOVING(0);
static constexpr JPH::BroadPhaseLayer MOVING(1);
static constexpr JPH::uint NUM_LAYERS = 2;
} // namespace BroadPhaseLayers

class AFObjectLayerPairFilter final : public JPH::ObjectLayerPairFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer a, JPH::ObjectLayer b) const override {
        switch (a) {
            case Layers::NON_MOVING: return b == Layers::MOVING;
            case Layers::MOVING:     return true;
            default:                 return false;
        }
    }
};

class AFBPLayerInterface final : public JPH::BroadPhaseLayerInterface {
public:
    AFBPLayerInterface() {
        map_[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
        map_[Layers::MOVING]     = BroadPhaseLayers::MOVING;
    }
    JPH::uint GetNumBroadPhaseLayers() const override { return BroadPhaseLayers::NUM_LAYERS; }
    JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer layer) const override { return map_[layer]; }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer layer) const override {
        return layer == BroadPhaseLayers::NON_MOVING ? "NON_MOVING" : "MOVING";
    }
#endif
private:
    JPH::BroadPhaseLayer map_[Layers::NUM_LAYERS];
};

class AFObjectVsBPLayerFilter final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer a, JPH::BroadPhaseLayer b) const override {
        switch (a) {
            case Layers::NON_MOVING: return b == BroadPhaseLayers::MOVING;
            case Layers::MOVING:     return true;
            default:                 return false;
        }
    }
};

void ensure_jolt_global_init() {
    static std::once_flag flag;
    std::call_once(flag, []() {
        JPH::RegisterDefaultAllocator();
        JPH::Factory::sInstance = new JPH::Factory();
        JPH::RegisterTypes();
    });
}

} // namespace

struct JoltInitGuard {
    JoltInitGuard() { ensure_jolt_global_init(); }
};

struct JoltWorldImpl {
    JoltInitGuard init_guard;
    JPH::TempAllocatorImpl temp_allocator{4 * 1024 * 1024};
    JPH::JobSystemThreadPool job_system{JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, 2};
    AFBPLayerInterface bp_layer_iface;
    AFObjectVsBPLayerFilter obj_vs_bp_filter;
    AFObjectLayerPairFilter obj_vs_obj_filter;
    JPH::PhysicsSystem system;
    std::vector<JPH::BodyID> static_bodies;
    int next_prop_id = 1;

    JoltWorldImpl() {
        constexpr JPH::uint cMaxBodies = 1024;
        constexpr JPH::uint cNumBodyMutexes = 0;
        constexpr JPH::uint cMaxBodyPairs = 2048;
        constexpr JPH::uint cMaxContactConstraints = 2048;
        system.Init(cMaxBodies, cNumBodyMutexes, cMaxBodyPairs, cMaxContactConstraints,
                    bp_layer_iface, obj_vs_bp_filter, obj_vs_obj_filter);
        system.SetGravity(JPH::Vec3(0.0f, -24.5f, 0.0f));
        build_static_harbor();
    }

    ~JoltWorldImpl() {
        clear_dynamic_bodies();
        auto& bi = system.GetBodyInterface();
        for (auto id : static_bodies) {
            if (!id.IsInvalid()) {
                bi.RemoveBody(id);
                bi.DestroyBody(id);
            }
        }
        static_bodies.clear();
    }

    void add_static_box(JPH::Vec3 pos, JPH::Vec3 half_ext, float friction = 0.65f, float restitution = 0.15f) {
        auto& bi = system.GetBodyInterface();
        JPH::BodyCreationSettings bcs(new JPH::BoxShape(half_ext), pos, JPH::Quat::sIdentity(),
                                      JPH::EMotionType::Static, Layers::NON_MOVING);
        bcs.mFriction = friction;
        bcs.mRestitution = restitution;
        JPH::BodyID id = bi.CreateAndAddBody(bcs, JPH::EActivation::DontActivate);
        static_bodies.push_back(id);
    }

    void build_static_harbor() {
        // 1. Wide wet pier deck (exact top surface y = 0.0)
        add_static_box(JPH::Vec3(0.0f, -0.5f, -0.2f), JPH::Vec3(20.0f, 0.5f, 6.2f), 0.72f, 0.22f);
        // 2. Raised foreground pier curb
        add_static_box(JPH::Vec3(0.0f, 0.10f, 4.65f), JPH::Vec3(20.0f, 0.20f, 0.45f), 0.70f, 0.20f);
        // 3. Back container barrier (keeps tumbling crates/barrels on the pier in camera view!)
        add_static_box(JPH::Vec3(0.0f, 3.0f, -3.35f), JPH::Vec3(20.0f, 3.5f, 0.45f), 0.60f, 0.30f);
        // 4. Left & right arena bounds
        add_static_box(JPH::Vec3(-10.8f, 3.0f, 0.0f), JPH::Vec3(0.5f, 4.0f, 6.0f), 0.50f, 0.30f);
        add_static_box(JPH::Vec3( 10.8f, 3.0f, 0.0f), JPH::Vec3(0.5f, 4.0f, 6.0f), 0.50f, 0.30f);
    }

    void clear_dynamic_bodies() {
        auto& bi = system.GetBodyInterface();
        JPH::BodyIDVector all;
        system.GetBodies(all);
        for (JPH::BodyID id : all) {
            if (bi.GetMotionType(id) != JPH::EMotionType::Static) {
                bi.RemoveBody(id);
                bi.DestroyBody(id);
            }
        }
    }
};

Physics3DWorld::Physics3DWorld() : jolt(std::make_shared<JoltWorldImpl>()) {}
Physics3DWorld::~Physics3DWorld() = default;
Physics3DWorld::Physics3DWorld(Physics3DWorld&&) noexcept = default;
Physics3DWorld& Physics3DWorld::operator=(Physics3DWorld&&) noexcept = default;

int Physics3DWorld::spawn_rigid_box(float x, float y, float z, float hx, float hy, float hz, float mass) {
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();
    auto& bi = jolt->system.GetBodyInterface();
    JPH::BodyCreationSettings bcs(new JPH::BoxShape(JPH::Vec3(hx, hy, hz)),
                                  JPH::Vec3(x, y, z), JPH::Quat::sIdentity(),
                                  JPH::EMotionType::Dynamic, Layers::MOVING);
    bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
    bcs.mMassPropertiesOverride.mMass = mass;
    bcs.mFriction = 0.62f;
    bcs.mRestitution = 0.24f;
    bcs.mLinearDamping = 0.08f;
    bcs.mAngularDamping = 0.12f;
    JPH::BodyID bid = bi.CreateAndAddBody(bcs, JPH::EActivation::Activate);

    PhysProp p{};
    p.id = jolt->next_prop_id++;
    p.kind = 0;
    p.jolt_body_id = bid.GetIndexAndSequenceNumber();
    p.x = x; p.y = y; p.z = z;
    p.half_w = hx; p.half_h = hy; p.half_d = hz;
    p.hp = 26.0f;
    p.alive = true;
    props.push_back(p);
    return p.id;
}

int Physics3DWorld::spawn_fuel_barrel(float x, float y, float z) {
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();
    auto& bi = jolt->system.GetBodyInterface();
    constexpr float r = 0.37f;
    constexpr float hh = 0.56f;
    // REAL Jolt CylinderShape so fuel barrels roll smoothly on their sides and stand stably upright!
    JPH::BodyCreationSettings bcs(new JPH::CylinderShape(hh, r),
                                  JPH::Vec3(x, y, z), JPH::Quat::sIdentity(),
                                  JPH::EMotionType::Dynamic, Layers::MOVING);
    bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
    bcs.mMassPropertiesOverride.mMass = 30.0f;
    bcs.mFriction = 0.52f;
    bcs.mRestitution = 0.28f;
    bcs.mLinearDamping = 0.08f;
    bcs.mAngularDamping = 0.14f;
    JPH::BodyID bid = bi.CreateAndAddBody(bcs, JPH::EActivation::Activate);

    PhysProp p{};
    p.id = jolt->next_prop_id++;
    p.kind = 1;
    p.jolt_body_id = bid.GetIndexAndSequenceNumber();
    p.x = x; p.y = y; p.z = z;
    p.half_w = r; p.half_h = hh; p.half_d = r;
    p.hp = 22.0f;
    p.alive = true;
    props.push_back(p);
    return p.id;
}

void Physics3DWorld::reset_harbor_props() {
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();
    jolt->clear_dynamic_bodies();
    jolt->next_prop_id = 1;

    hero_vx = 0.0f; hero_vy = 0.0f;
    hero_grounded = true; hero_jumps_left = 2;
    hero_squash = 1.0f; hero_step_accum = 0.0f; hero_run_phase = 0.0f; hero_air_cleave = 0.0f;
    hero_scarf.initialized = false;
    boss_cape.initialized = false;
    props.clear();
    debris.clear();
    ragdolls.clear();
    ripples.clear();

    // REAL JOLT PHYSICS STACKED PYRAMIDS & EXPLOSIVE FUEL BARRELS!
    // Left 3-crate stacked pyramid (proves real box-on-box Jolt stacking!)
    spawn_rigid_box(-6.1f, 0.45f, -0.55f, 0.45f, 0.45f, 0.45f, 22.0f);
    spawn_rigid_box(-5.1f, 0.45f, -0.55f, 0.45f, 0.45f, 0.45f, 22.0f);
    spawn_rigid_box(-5.6f, 1.36f, -0.55f, 0.44f, 0.44f, 0.44f, 18.0f); // stacked ON TOP!

    // Front-Left explosive red cylindrical fuel barrel (right beside KAI-09's spawn!)
    spawn_fuel_barrel(-1.45f, 0.56f, 0.50f);

    // Center-Right Cargo Stack with a RED FUEL BARREL balanced ON TOP of stacked wooden crates!
    spawn_rigid_box(1.15f, 0.45f, -0.35f, 0.46f, 0.45f, 0.46f, 24.0f);
    spawn_rigid_box(2.15f, 0.45f, -0.35f, 0.46f, 0.45f, 0.46f, 24.0f);
    spawn_fuel_barrel(1.65f, 1.47f, -0.35f); // cylindrical barrel resting on crates -> topples & explodes!

    // Mid-Right standalone explosive red barrel & stacked crate tower
    spawn_fuel_barrel(4.15f, 0.56f, 0.65f);
    spawn_rigid_box(6.10f, 0.45f, -0.50f, 0.45f, 0.45f, 0.45f, 22.0f);
    spawn_rigid_box(7.10f, 0.45f, -0.50f, 0.45f, 0.45f, 0.45f, 22.0f);
    spawn_rigid_box(6.60f, 1.36f, -0.50f, 0.44f, 0.44f, 0.44f, 18.0f);
    spawn_fuel_barrel(8.15f, 0.56f, 0.40f);

    jolt->system.OptimizeBroadPhase();
}

float Physics3DWorld::raycast_ground(float x, float y_from, float z) const {
    if (!jolt) return 0.0f;
    // Cast a ray straight downward from slightly above hero's feet through Jolt NarrowPhaseQuery
    const float cast_len = 3.5f;
    JPH::RRayCast ray(JPH::RVec3(x, y_from + 0.35f, z), JPH::Vec3(0.0f, -cast_len, 0.0f));
    JPH::RayCastResult hit;
    if (jolt->system.GetNarrowPhaseQuery().CastRay(ray, hit)) {
        float hit_y = (y_from + 0.35f) - hit.mFraction * cast_len;
        return std::max(0.0f, hit_y);
    }
    return 0.0f;
}

void Physics3DWorld::push_props_near(float x, float y, float z, float vx, float radius) {
    if (!jolt || std::fabs(vx) < 0.6f) return;
    auto& bi = jolt->system.GetBodyInterface();
    for (auto& p : props) {
        if (!p.alive || p.jolt_body_id == 0xFFFFFFFFu) continue;
        float dx = p.x - x;
        float dy = p.y - (y + 0.6f);
        float dz = p.z - z;
        float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (dist < radius && dx * vx > 0.0f) {
            JPH::BodyID bid(p.jolt_body_id);
            float push = vx * 2.4f;
            bi.AddImpulse(bid, JPH::Vec3(push, 1.8f, (dz >= 0.0f ? 0.6f : -0.6f)));
            bi.AddAngularImpulse(bid, JPH::Vec3(0.0f, 0.0f, -push * 0.45f));
        }
    }
}

void Physics3DWorld::spawn_ripple(float x, float z, float strength) {
    if (ripples.size() >= 16) ripples.erase(ripples.begin());
    ripples.push_back({x, z, 0.0f, strength});
}

void Physics3DWorld::spawn_debris_burst(float x, float y, float z, int count,
                                        float r, float g, float b, float emissive,
                                        float speed, float size) {
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();
    auto& bi = jolt->system.GetBodyInterface();
    for (int i = 0; i < count; ++i) {
        if (debris.size() >= 72) {
            uint32_t old_id = debris.front().jolt_body_id;
            if (old_id != 0xFFFFFFFFu) {
                JPH::BodyID bid(old_id);
                if (bi.IsAdded(bid)) { bi.RemoveBody(bid); bi.DestroyBody(bid); }
            }
            debris.erase(debris.begin());
        }
        float ang = rand01() * 6.283185f;
        float spd = speed * (0.45f + 0.85f * rand01());
        float sz = size * (0.75f + 0.65f * rand01());
        JPH::Vec3 init_pos(x + (rand01() - 0.5f) * 0.35f, std::max(0.18f, y + rand01() * 0.35f), z + (rand01() - 0.5f) * 0.35f);
        JPH::BodyCreationSettings bcs(new JPH::BoxShape(JPH::Vec3(sz, sz * 0.68f, sz * 0.85f)),
                                      init_pos, JPH::Quat::sIdentity(),
                                      JPH::EMotionType::Dynamic, Layers::MOVING);
        bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
        bcs.mMassPropertiesOverride.mMass = 1.5f;
        bcs.mFriction = 0.50f;
        bcs.mRestitution = 0.46f;
        JPH::BodyID bid = bi.CreateAndAddBody(bcs, JPH::EActivation::Activate);
        bi.SetLinearVelocity(bid, JPH::Vec3(std::cos(ang) * spd, 2.8f + rand01() * speed * 1.15f, std::sin(ang) * spd * 0.65f));
        bi.SetAngularVelocity(bid, JPH::Vec3((rand01() - 0.5f) * 18.0f, (rand01() - 0.5f) * 18.0f, (rand01() - 0.5f) * 18.0f));

        PhysDebris d{};
        d.jolt_body_id = bid.GetIndexAndSequenceNumber();
        d.x = init_pos.GetX(); d.y = init_pos.GetY(); d.z = init_pos.GetZ();
        d.size = sz;
        d.r = r; d.g = g; d.b = b; d.emissive = emissive;
        d.ttl = 1.25f + rand01() * 0.95f;
        debris.push_back(d);
    }
}

int Physics3DWorld::apply_combat_impulse(float cx, float cy, float radius, float push_dir, float dmg, float& out_explosion_x) {
    if (!jolt) return 0;
    auto& bi = jolt->system.GetBodyInterface();
    int explosions = 0;
    out_explosion_x = cx;
    std::vector<Vec3f> explode_centers;

    for (auto& p : props) {
        if (!p.alive || p.jolt_body_id == 0xFFFFFFFFu) continue;
        float dx = p.x - cx;
        float dy = p.y - cy;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist <= radius) {
            float dir = (std::fabs(dx) > 0.05f) ? (dx > 0.0f ? 1.0f : -1.0f) : push_dir;
            JPH::BodyID bid(p.jolt_body_id);
            float imp = (p.kind == 1) ? 260.0f : 210.0f;
            bi.AddImpulse(bid, JPH::Vec3(dir * imp, 145.0f + rand01() * 75.0f, (rand01() - 0.5f) * 90.0f));
            bi.AddAngularImpulse(bid, JPH::Vec3((rand01() - 0.5f) * 65.0f, (rand01() - 0.5f) * 55.0f, -dir * 85.0f));
            p.hp -= dmg;
            spawn_ripple(p.x, p.z, 0.85f);
            if (p.hp <= 0.0f) {
                p.alive = false;
                if (bi.IsAdded(bid)) { bi.RemoveBody(bid); bi.DestroyBody(bid); }
                p.jolt_body_id = 0xFFFFFFFFu;
                if (p.kind == 0) {
                    spawn_debris_burst(p.x, p.y, p.z, 12, 0.52f, 0.34f, 0.16f, 0.0f, 6.2f, 0.13f);
                } else {
                    explosions++;
                    out_explosion_x = p.x;
                    explode_centers.push_back({p.x, p.y, p.z});
                }
            }
        }
    }

    // Real 3D Radial Jolt Shockwave for every detonated Red Fuel Barrel (triggers chain reactions & flying crate stacks!)
    for (size_t ei = 0; ei < explode_centers.size(); ++ei) {
        Vec3f ec = explode_centers[ei];
        spawn_debris_burst(ec.x, ec.y + 0.3f, ec.z, 22, 1.0f, 0.55f, 0.14f, 3.4f, 11.5f, 0.12f);
        spawn_ripple(ec.x, ec.z, 2.0f);
        for (auto& q : props) {
            if (!q.alive || q.jolt_body_id == 0xFFFFFFFFu) continue;
            float qdx = q.x - ec.x;
            float qdy = q.y - ec.y;
            float qdz = q.z - ec.z;
            float qd = std::sqrt(qdx * qdx + qdy * qdy + qdz * qdz);
            if (qd < 5.6f) {
                float falloff = 1.0f - (qd / 5.6f);
                float inv = 1.0f / std::max(qd, 0.15f);
                JPH::BodyID qbid(q.jolt_body_id);
                bi.AddImpulse(qbid, JPH::Vec3(qdx * inv * 420.0f * falloff, (260.0f + 180.0f * falloff), qdz * inv * 180.0f * falloff));
                bi.AddAngularImpulse(qbid, JPH::Vec3(90.0f * falloff, 70.0f * falloff, -qdx * inv * 140.0f * falloff));
                // Chain-reaction explosion if another fuel barrel is within 3.2m!
                if (q.kind == 1 && qd < 3.2f) {
                    q.hp -= 30.0f;
                    if (q.hp <= 0.0f) {
                        q.alive = false;
                        if (bi.IsAdded(qbid)) { bi.RemoveBody(qbid); bi.DestroyBody(qbid); }
                        q.jolt_body_id = 0xFFFFFFFFu;
                        explosions++;
                        explode_centers.push_back({q.x, q.y, q.z});
                    }
                }
            }
        }
    }
    return explosions;
}

void Physics3DWorld::spawn_hit_sparks(float x, float y, float z, float dir, bool heavy) {
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();
    auto& bi = jolt->system.GetBodyInterface();
    int count = heavy ? 16 : 9;
    float base_spd = heavy ? 11.5f : 7.5f;
    for (int i = 0; i < count; ++i) {
        if (debris.size() >= 78) {
            uint32_t old_id = debris.front().jolt_body_id;
            if (old_id != 0xFFFFFFFFu) {
                JPH::BodyID bid(old_id);
                if (bi.IsAdded(bid)) { bi.RemoveBody(bid); bi.DestroyBody(bid); }
            }
            debris.erase(debris.begin());
        }
        float sz = heavy ? 0.075f : 0.055f;
        JPH::Vec3 init_pos(x, std::max(0.20f, y), z + (rand01() - 0.5f) * 0.25f);
        JPH::BodyCreationSettings bcs(new JPH::BoxShape(JPH::Vec3(sz * 1.6f, sz * 0.55f, sz * 0.55f)),
                                      init_pos, JPH::Quat::sIdentity(),
                                      JPH::EMotionType::Dynamic, Layers::MOVING);
        bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
        bcs.mMassPropertiesOverride.mMass = 0.6f;
        bcs.mFriction = 0.35f;
        bcs.mRestitution = 0.62f;
        JPH::BodyID bid = bi.CreateAndAddBody(bcs, JPH::EActivation::Activate);
        float vx = dir * (base_spd * (0.55f + 0.85f * rand01()));
        float vy = (heavy ? 5.5f : 3.2f) + (rand01() - 0.25f) * base_spd * 0.85f;
        float vz = (rand01() - 0.5f) * base_spd * 0.75f;
        bi.SetLinearVelocity(bid, JPH::Vec3(vx, vy, vz));
        bi.SetAngularVelocity(bid, JPH::Vec3((rand01() - 0.5f) * 24.0f, (rand01() - 0.5f) * 24.0f, -dir * 20.0f));

        PhysDebris d{};
        d.jolt_body_id = bid.GetIndexAndSequenceNumber();
        d.x = init_pos.GetX(); d.y = init_pos.GetY(); d.z = init_pos.GetZ();
        d.size = sz;
        bool cyan = (i % 3 == 0);
        d.r = cyan ? 0.25f : 1.0f;
        d.g = cyan ? 0.96f : (heavy ? 0.65f : 0.82f);
        d.b = cyan ? 1.0f : 0.22f;
        d.emissive = 3.8f;
        d.ttl = 0.65f + rand01() * 0.55f;
        debris.push_back(d);
    }
}

void Physics3DWorld::spawn_ragdoll_ko(float x, float y, float z, float vx, float vy, int etype) {
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();
    auto& bi = jolt->system.GetBodyInterface();
    // Color palette per archetype (0=Drone magenta, 1=Riot Enforcer steel/amber, 2=Assassin violet, 3=Boss crimson/gold)
    float cr = 0.26f, cg = 0.32f, cb = 0.42f;
    float er = 1.8f, eg = 0.9f, eb = 0.15f;
    float sc = 1.0f;
    if (etype == 0)      { cr = 0.62f; cg = 0.15f; cb = 0.42f; er = 2.6f; eg = 0.25f; eb = 1.4f; sc = 0.78f; }
    else if (etype == 2) { cr = 0.20f; cg = 0.12f; cb = 0.34f; er = 1.9f; eg = 0.25f; eb = 2.8f; sc = 0.92f; }
    else if (etype == 3) { cr = 0.58f; cg = 0.14f; cb = 0.16f; er = 3.4f; eg = 0.95f; eb = 0.20f; sc = 1.38f; }

    struct PartSpec { float ox, oy, oz; float hx, hy, hz; float mass; bool glow; };
    const PartSpec parts[7] = {
        { 0.0f,  1.25f * sc,  0.0f,  0.30f * sc, 0.38f * sc, 0.22f * sc, 28.0f, false }, // Armored Torso
        { 0.0f,  1.88f * sc,  0.0f,  0.20f * sc, 0.21f * sc, 0.20f * sc, 10.0f, true  }, // Helmet / Glowing Visor
        { 0.0f,  1.30f * sc,  0.38f, 0.12f * sc, 0.32f * sc, 0.12f * sc,  7.0f, false }, // Right Arm
        { 0.0f,  1.30f * sc, -0.38f, 0.12f * sc, 0.32f * sc, 0.12f * sc,  7.0f, false }, // Left Arm
        { 0.0f,  0.55f * sc,  0.18f, 0.13f * sc, 0.38f * sc, 0.13f * sc,  9.0f, false }, // Right Leg
        { 0.0f,  0.55f * sc, -0.18f, 0.13f * sc, 0.38f * sc, 0.13f * sc,  9.0f, false }, // Left Leg
        { 0.25f, 1.35f * sc,  0.20f, 0.08f * sc, 0.52f * sc, 0.08f * sc,  5.0f, true  }  // Weapon / Core Shard
    };

    float dir = (vx >= 0.0f) ? 1.0f : -1.0f;
    for (int i = 0; i < 7; ++i) {
        if (ragdolls.size() >= 42) {
            uint32_t old_id = ragdolls.front().jolt_body_id;
            if (old_id != 0xFFFFFFFFu) {
                JPH::BodyID bid(old_id);
                if (bi.IsAdded(bid)) { bi.RemoveBody(bid); bi.DestroyBody(bid); }
            }
            ragdolls.erase(ragdolls.begin());
        }
        const auto& ps = parts[i];
        JPH::Vec3 p0(x + ps.ox, std::max(0.28f, y + ps.oy), z + ps.oz);
        JPH::BodyCreationSettings bcs(new JPH::BoxShape(JPH::Vec3(ps.hx, ps.hy, ps.hz)),
                                      p0, JPH::Quat::sIdentity(),
                                      JPH::EMotionType::Dynamic, Layers::MOVING);
        bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
        bcs.mMassPropertiesOverride.mMass = ps.mass;
        bcs.mFriction = 0.55f;
        bcs.mRestitution = 0.38f;
        bcs.mLinearDamping = 0.08f;
        bcs.mAngularDamping = 0.12f;
        JPH::BodyID bid = bi.CreateAndAddBody(bcs, JPH::EActivation::Activate);
        // Launch with killing-blow momentum + natural limb scatter so ragdoll parts crash through stacked crates!
        float scatter_x = vx * (0.80f + 0.45f * rand01()) + (rand01() - 0.5f) * 3.5f;
        float scatter_y = std::max(4.5f, vy) + rand01() * 5.2f;
        float scatter_z = (rand01() - 0.5f) * 4.5f;
        bi.SetLinearVelocity(bid, JPH::Vec3(scatter_x, scatter_y, scatter_z));
        bi.SetAngularVelocity(bid, JPH::Vec3((rand01() - 0.5f) * 14.0f, (rand01() - 0.5f) * 14.0f, -dir * (10.0f + rand01() * 12.0f)));

        RagdollPart rp{};
        rp.jolt_body_id = bid.GetIndexAndSequenceNumber();
        rp.x = p0.GetX(); rp.y = p0.GetY(); rp.z = p0.GetZ();
        rp.hx = ps.hx; rp.hy = ps.hy; rp.hz = ps.hz;
        rp.r = cr; rp.g = cg; rp.b = cb;
        rp.er = ps.glow ? er : 0.0f; rp.eg = ps.glow ? eg : 0.0f; rp.eb = ps.glow ? eb : 0.0f;
        rp.ttl = 4.6f;
        ragdolls.push_back(rp);
    }
    spawn_hit_sparks(x, y + 1.2f, z, dir, true);
    spawn_ripple(x, z, 1.45f);
}

void Physics3DWorld::step(float dt) {
    if (dt <= 0.0f) return;
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();

    hero_squash += (1.0f - hero_squash) * std::min(1.0f, dt * 13.0f);
    if (hero_air_cleave > 0.0f) hero_air_cleave = std::max(0.0f, hero_air_cleave - dt);

    // Step Official Jolt Physics v5.2.0 (ARM64 NEON / x86_64 multi-threaded solver!)
    const float sim_dt = std::min(dt, 1.0f / 30.0f);
    auto t0 = std::chrono::steady_clock::now();
    jolt->system.Update(sim_dt, 1, &jolt->temp_allocator, &jolt->job_system);
    auto t1 = std::chrono::steady_clock::now();
    jolt_step_us = std::chrono::duration<float, std::micro>(t1 - t0).count();
    jolt_active_bodies = jolt->system.GetNumActiveBodies(JPH::EBodyType::RigidBody);

    auto& bi = jolt->system.GetBodyInterface();

    // Sync Jolt Rigid-Body Props -> Render Transforms (Full 3D Position + Unit Quaternion!)
    for (auto& p : props) {
        if (!p.alive || p.jolt_body_id == 0xFFFFFFFFu) continue;
        JPH::BodyID bid(p.jolt_body_id);
        JPH::RVec3 pos = bi.GetCenterOfMassPosition(bid);
        JPH::Quat  rot = bi.GetRotation(bid);
        JPH::Vec3  vel = bi.GetLinearVelocity(bid);
        p.x = pos.GetX(); p.y = pos.GetY(); p.z = pos.GetZ();
        p.vx = vel.GetX(); p.vy = vel.GetY(); p.vz = vel.GetZ();
        p.rot = {rot.GetX(), rot.GetY(), rot.GetZ(), rot.GetW()};

        bool now_air = (p.y > p.half_h + 0.14f);
        if (p.was_airborne && !now_air && std::fabs(p.vy) < 2.5f) {
            spawn_ripple(p.x, p.z, 0.72f);
        }
        p.was_airborne = now_air;
    }

    // Sync Jolt Ragdoll KO Corpse Parts (bounce on concrete with water ripples!)
    for (auto it = ragdolls.begin(); it != ragdolls.end(); ) {
        it->ttl -= dt;
        JPH::BodyID bid(it->jolt_body_id);
        if (it->ttl <= 0.0f) {
            if (it->jolt_body_id != 0xFFFFFFFFu && bi.IsAdded(bid)) {
                bi.RemoveBody(bid); bi.DestroyBody(bid);
            }
            it = ragdolls.erase(it);
        } else {
            if (it->jolt_body_id != 0xFFFFFFFFu && bi.IsAdded(bid)) {
                JPH::RVec3 pos = bi.GetCenterOfMassPosition(bid);
                JPH::Quat  rot = bi.GetRotation(bid);
                it->x = pos.GetX(); it->y = pos.GetY(); it->z = pos.GetZ();
                it->rot = {rot.GetX(), rot.GetY(), rot.GetZ(), rot.GetW()};
                bool air = (it->y > it->hy + 0.18f);
                if (it->was_air && !air) spawn_ripple(it->x, it->z, 0.65f);
                it->was_air = air;
            }
            ++it;
        }
    }

    // Sync Jolt Dynamic Debris Bodies & Expire Old Shards
    for (auto it = debris.begin(); it != debris.end(); ) {
        it->ttl -= dt;
        JPH::BodyID bid(it->jolt_body_id);
        if (it->ttl <= 0.0f) {
            if (it->jolt_body_id != 0xFFFFFFFFu && bi.IsAdded(bid)) {
                bi.RemoveBody(bid);
                bi.DestroyBody(bid);
            }
            it = debris.erase(it);
        } else {
            if (it->jolt_body_id != 0xFFFFFFFFu && bi.IsAdded(bid)) {
                JPH::RVec3 pos = bi.GetCenterOfMassPosition(bid);
                JPH::Quat  rot = bi.GetRotation(bid);
                it->x = pos.GetX(); it->y = pos.GetY(); it->z = pos.GetZ();
                it->rot = {rot.GetX(), rot.GetY(), rot.GetZ(), rot.GetW()};
            }
            ++it;
        }
    }

    // Expand & fade wet-dock water ripples
    for (auto it = ripples.begin(); it != ripples.end(); ) {
        it->age += dt;
        if (it->age > 1.35f) it = ripples.erase(it);
        else ++it;
    }
}

} // namespace adrenoforge
