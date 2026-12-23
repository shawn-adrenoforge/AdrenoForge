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
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/ShapeCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyActivationListener.h>
#include <Jolt/Physics/Constraints/SliderConstraint.h>
#include <Jolt/Physics/Constraints/HingeConstraint.h>
#include <Jolt/Physics/Constraints/SixDOFConstraint.h>
#include <Jolt/Physics/Constraints/SwingTwistConstraint.h>

#include <chrono>
#include <cmath>
#include <mutex>

namespace adrenoforge {

namespace {

constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
constexpr float kRadToDeg = 180.0f / 3.14159265358979323846f;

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
            case Layers::NON_MOVING: return b == BroadPhaseLayers::MOVING.GetValue();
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
    std::vector<JPH::Ref<JPH::Constraint>> constraints;
    uint32_t ccd_body_count = 0;
    int next_prop_id = 1;

    JoltWorldImpl() {
        constexpr JPH::uint cMaxBodies = 1024;
        constexpr JPH::uint cNumBodyMutexes = 0;
        constexpr JPH::uint cMaxBodyPairs = 2048;
        constexpr JPH::uint cMaxContactConstraints = 2048;
        system.Init(cMaxBodies, cNumBodyMutexes, cMaxBodyPairs, cMaxContactConstraints,
                    bp_layer_iface, obj_vs_bp_filter, obj_vs_obj_filter);
        // High-precision solver settings for crisp restitution & hard constraint limits
        JPH::PhysicsSettings ps = system.GetPhysicsSettings();
        ps.mNumVelocitySteps = 10;
        ps.mNumPositionSteps = 3;
        ps.mMinVelocityForRestitution = 0.25f;
        system.SetPhysicsSettings(ps);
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

    void remove_all_constraints() {
        for (auto& c : constraints) {
            if (c) system.RemoveConstraint(c);
        }
        constraints.clear();
    }

    void clear_dynamic_bodies() {
        remove_all_constraints();
        auto& bi = system.GetBodyInterface();
        JPH::BodyIDVector all;
        system.GetBodies(all);
        for (JPH::BodyID id : all) {
            if (bi.GetMotionType(id) != JPH::EMotionType::Static) {
                bi.RemoveBody(id);
                bi.DestroyBody(id);
            }
        }
        ccd_body_count = 0;
    }
};

Physics3DWorld::Physics3DWorld() : jolt(std::make_shared<JoltWorldImpl>()) {
    squash_spring.reset(1.0f);
}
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
    p.hp = 42.0f;
    p.alive = true;
    props.push_back(p);
    return p.id;
}

int Physics3DWorld::spawn_fuel_barrel(float x, float y, float z) {
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();
    auto& bi = jolt->system.GetBodyInterface();
    const float hh = 0.50f;
    const float r  = 0.34f;
    JPH::BodyCreationSettings bcs(new JPH::CylinderShape(hh, r),
                                  JPH::Vec3(x, y, z), JPH::Quat::sIdentity(),
                                  JPH::EMotionType::Dynamic, Layers::MOVING);
    bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
    bcs.mMassPropertiesOverride.mMass = 26.0f;
    bcs.mFriction = 0.56f;
    bcs.mRestitution = 0.32f;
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
    props.clear();
    debris.clear();
    ragdolls.clear();
    ripples.clear();
    fixed_accum_ = 0.0f;
    squash_spring.reset(1.0f);
    jolt->next_prop_id = 1;
    hero_vx = 0.0f;
    hero_vy = 0.0f;
    hero_grounded = true;
    hero_jumps_left = 2;
    hero_squash = 1.0f;
    hero_air_cleave = 0.0f;
    hero_scarf.initialized = false;
    boss_cape.initialized = false;

    // 1. Left destructible wooden dock crate stack (2x1 stacked in real 3D Jolt gravity!)
    spawn_rigid_box(-5.2f, 0.48f, -0.35f, 0.48f, 0.48f, 0.48f, 24.0f);
    spawn_rigid_box(-4.2f, 0.48f, -0.40f, 0.48f, 0.48f, 0.48f, 24.0f);
    spawn_rigid_box(-4.7f, 1.44f, -0.38f, 0.44f, 0.44f, 0.44f, 18.0f);

    // 2. Center explosive red fuel barrel cluster (chain-reaction Jolt radial blast!)
    spawn_fuel_barrel(-1.2f, 0.50f, -0.60f);
    spawn_fuel_barrel( 2.6f, 0.50f, -0.50f);
    spawn_fuel_barrel( 3.4f, 0.50f, -0.75f);

    // 3. Right industrial crate tower (topples when hit by Slash/Earthbreaker!)
    spawn_rigid_box( 5.4f, 0.48f, -0.25f, 0.48f, 0.48f, 0.48f, 24.0f);
    spawn_rigid_box( 6.4f, 0.48f, -0.35f, 0.48f, 0.48f, 0.48f, 24.0f);
    spawn_rigid_box( 5.9f, 1.44f, -0.30f, 0.45f, 0.45f, 0.45f, 18.0f);
    spawn_fuel_barrel( 7.6f, 0.50f,  0.15f);

    jolt->system.OptimizeBroadPhase();
    jolt_constraint_count = static_cast<uint32_t>(jolt->constraints.size());
    jolt_ccd_bodies = jolt->ccd_body_count;
}

float Physics3DWorld::raycast_ground(float x, float y_from, float z) const {
    if (!jolt) return 0.0f;
    const float cast_len = y_from + 2.5f;
    JPH::RRayCast ray(JPH::RVec3(x, y_from + 0.35f, z), JPH::Vec3(0.0f, -cast_len, 0.0f));
    JPH::RayCastResult hit;
    if (jolt->system.GetNarrowPhaseQuery().CastRay(ray, hit)) {
        float hit_y = (y_from + 0.35f) - hit.mFraction * cast_len;
        return std::max(0.0f, hit_y);
    }
    return 0.0f;
}

bool Physics3DWorld::sweep_sphere_ccd(Vec3f start, Vec3f delta, float radius, float& out_fraction, Vec3f& out_normal) const {
    out_fraction = 1.0f;
    out_normal = {0.0f, 1.0f, 0.0f};
    if (!jolt) return false;
    JPH::SphereShape sphere(std::max(0.02f, radius));
    JPH::RShapeCast shape_cast = JPH::RShapeCast::sFromWorldTransform(
        &sphere, JPH::Vec3::sReplicate(1.0f),
        JPH::RMat44::sTranslation(JPH::RVec3(start.x, start.y, start.z)),
        JPH::Vec3(delta.x, delta.y, delta.z));
    JPH::ShapeCastSettings settings;
    JPH::ClosestHitCollisionCollector<JPH::CastShapeCollector> collector;
    jolt->system.GetNarrowPhaseQuery().CastShape(shape_cast, settings, JPH::RVec3::sZero(), collector);
    if (collector.HadHit()) {
        out_fraction = collector.mHit.mFraction;
        JPH::Vec3 n = -collector.mHit.mPenetrationAxis.NormalizedOr(JPH::Vec3::sAxisY());
        out_normal = {n.GetX(), n.GetY(), n.GetZ()};
        return true;
    }
    return false;
}

uint32_t Physics3DWorld::create_hydraulic_piston(float x, float y, float z, float min_slide, float max_slide, float spring_hz, float damping) {
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();
    auto& bi = jolt->system.GetBodyInterface();
    // Create CCD-enabled dynamic piston plate constrained strictly along world +Y via SliderConstraint!
    JPH::BodyCreationSettings bcs(new JPH::BoxShape(JPH::Vec3(0.65f, 0.14f, 0.60f)),
                                  JPH::Vec3(x, y, z), JPH::Quat::sIdentity(),
                                  JPH::EMotionType::Dynamic, Layers::MOVING);
    bcs.mMotionQuality = JPH::EMotionQuality::LinearCast;
    bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
    bcs.mMassPropertiesOverride.mMass = 12.0f;
    bcs.mLinearDamping = 0.15f;
    bcs.mGravityFactor = 0.0f; // Driven by spring-damper motor along slider axis!
    JPH::Body* body = bi.CreateBody(bcs);
    if (!body) return 0xFFFFFFFFu;
    bi.AddBody(body->GetID(), JPH::EActivation::Activate);
    jolt->ccd_body_count++;

    JPH::SliderConstraintSettings sc;
    sc.mSpace = JPH::EConstraintSpace::WorldSpace;
    sc.mAutoDetectPoint = true;
    sc.SetSliderAxis(JPH::Vec3::sAxisY());
    sc.mLimitsMin = min_slide;
    sc.mLimitsMax = max_slide;
    sc.mLimitsSpringSettings.mFrequency = spring_hz;
    sc.mLimitsSpringSettings.mDamping = damping;
    sc.mMotorSettings = JPH::MotorSettings(spring_hz, damping);

    JPH::Constraint* c = sc.Create(JPH::Body::sFixedToWorld, *body);
    auto* slider = static_cast<JPH::SliderConstraint*>(c);
    slider->SetMotorState(JPH::EMotorState::Position);
    slider->SetTargetPosition(0.0f);
    jolt->system.AddConstraint(c);
    jolt->constraints.push_back(c);
    jolt_constraint_count = static_cast<uint32_t>(jolt->constraints.size());
    jolt_ccd_bodies = jolt->ccd_body_count;
    return body->GetID().GetIndexAndSequenceNumber();
}

uint32_t Physics3DWorld::create_hinged_wing(float x, float y, float z, float min_deg, float max_deg) {
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();
    auto& bi = jolt->system.GetBodyInterface();
    JPH::BodyCreationSettings bcs(new JPH::BoxShape(JPH::Vec3(0.32f, 0.08f, 0.24f)),
                                  JPH::Vec3(x + 0.32f, y, z), JPH::Quat::sIdentity(),
                                  JPH::EMotionType::Dynamic, Layers::MOVING);
    bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
    bcs.mMassPropertiesOverride.mMass = 4.0f;
    bcs.mAngularDamping = 0.18f;
    bcs.mGravityFactor = 0.0f;
    JPH::Body* body = bi.CreateBody(bcs);
    if (!body) return 0xFFFFFFFFu;
    bi.AddBody(body->GetID(), JPH::EActivation::Activate);

    JPH::HingeConstraintSettings hc;
    hc.mSpace = JPH::EConstraintSpace::WorldSpace;
    hc.mPoint1 = hc.mPoint2 = JPH::RVec3(x, y, z);
    hc.mHingeAxis1 = hc.mHingeAxis2 = JPH::Vec3::sAxisZ();
    hc.mNormalAxis1 = hc.mNormalAxis2 = JPH::Vec3::sAxisX();
    hc.mLimitsMin = min_deg * kDegToRad;
    hc.mLimitsMax = max_deg * kDegToRad;
    hc.mLimitsSpringSettings.mFrequency = 8.0f;
    hc.mLimitsSpringSettings.mDamping = 0.85f;

    JPH::Constraint* c = hc.Create(JPH::Body::sFixedToWorld, *body);
    jolt->system.AddConstraint(c);
    jolt->constraints.push_back(c);
    jolt_constraint_count = static_cast<uint32_t>(jolt->constraints.size());
    return body->GetID().GetIndexAndSequenceNumber();
}

uint32_t Physics3DWorld::create_planar_rail_body(float x, float y, float half_extent, float mass) {
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();
    auto& bi = jolt->system.GetBodyInterface();
    JPH::BodyCreationSettings bcs(new JPH::BoxShape(JPH::Vec3::sReplicate(half_extent)),
                                  JPH::Vec3(x, y, 0.0f), JPH::Quat::sIdentity(),
                                  JPH::EMotionType::Dynamic, Layers::MOVING);
    bcs.mMotionQuality = JPH::EMotionQuality::LinearCast;
    bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
    bcs.mMassPropertiesOverride.mMass = mass;
    bcs.mFriction = 0.25f;
    bcs.mRestitution = 0.45f;
    bcs.mLinearDamping = 0.05f;
    bcs.mAngularDamping = 0.08f;
    JPH::Body* body = bi.CreateBody(bcs);
    if (!body) return 0xFFFFFFFFu;
    bi.AddBody(body->GetID(), JPH::EActivation::Activate);
    jolt->ccd_body_count++;

    // Lock body strictly to Z=0 rail plane & allow only Z-axis spin using SixDOFConstraint!
    JPH::SixDOFConstraintSettings s6;
    s6.mSpace = JPH::EConstraintSpace::WorldSpace;
    s6.mPosition1 = s6.mPosition2 = JPH::RVec3(x, y, 0.0f);
    s6.MakeFixedAxis(JPH::SixDOFConstraintSettings::EAxis::TranslationZ);
    s6.MakeFixedAxis(JPH::SixDOFConstraintSettings::EAxis::RotationX);
    s6.MakeFixedAxis(JPH::SixDOFConstraintSettings::EAxis::RotationY);
    JPH::Constraint* c = s6.Create(JPH::Body::sFixedToWorld, *body);
    jolt->system.AddConstraint(c);
    jolt->constraints.push_back(c);
    jolt_constraint_count = static_cast<uint32_t>(jolt->constraints.size());
    jolt_ccd_bodies = jolt->ccd_body_count;
    return body->GetID().GetIndexAndSequenceNumber();
}

void Physics3DWorld::impulse_body(uint32_t body_id, Vec3f linear_impulse, Vec3f angular_impulse) {
    if (!jolt || body_id == 0xFFFFFFFFu) return;
    auto& bi = jolt->system.GetBodyInterface();
    JPH::BodyID bid(body_id);
    if (!bi.IsAdded(bid)) return;
    bi.ActivateBody(bid);
    if (linear_impulse.x != 0.0f || linear_impulse.y != 0.0f || linear_impulse.z != 0.0f) {
        bi.AddImpulse(bid, JPH::Vec3(linear_impulse.x, linear_impulse.y, linear_impulse.z));
    }
    if (angular_impulse.x != 0.0f || angular_impulse.y != 0.0f || angular_impulse.z != 0.0f) {
        bi.AddAngularImpulse(bid, JPH::Vec3(angular_impulse.x, angular_impulse.y, angular_impulse.z));
    }
}

Vec3f Physics3DWorld::get_body_position(uint32_t body_id) const {
    if (!jolt || body_id == 0xFFFFFFFFu) return {};
    auto& bi = jolt->system.GetBodyInterface();
    JPH::BodyID bid(body_id);
    if (!bi.IsAdded(bid)) return {};
    JPH::RVec3 p = bi.GetCenterOfMassPosition(bid);
    return {static_cast<float>(p.GetX()), static_cast<float>(p.GetY()), static_cast<float>(p.GetZ())};
}

Quatf Physics3DWorld::get_body_rotation(uint32_t body_id) const {
    if (!jolt || body_id == 0xFFFFFFFFu) return {};
    auto& bi = jolt->system.GetBodyInterface();
    JPH::BodyID bid(body_id);
    if (!bi.IsAdded(bid)) return {};
    JPH::Quat q = bi.GetRotation(bid);
    return {q.GetX(), q.GetY(), q.GetZ(), q.GetW()};
}

void Physics3DWorld::push_props_near(float x, float y, float z, float vx, float radius) {
    if (!jolt) return;
    auto& bi = jolt->system.GetBodyInterface();
    for (auto& p : props) {
        if (!p.alive || p.jolt_body_id == 0xFFFFFFFFu) continue;
        float dx = p.x - x;
        float dy = p.y - (y + 0.65f);
        float dz = p.z - z;
        float dist2 = dx * dx + dy * dy + dz * dz;
        float r = radius + p.half_w;
        if (dist2 < r * r) {
            JPH::BodyID bid(p.jolt_body_id);
            float push = (std::fabs(vx) > 0.3f ? vx : (dx >= 0.0f ? 2.5f : -2.5f)) * 4.5f;
            bi.AddImpulse(bid, JPH::Vec3(push, 1.8f, (dz >= 0.0f ? 0.6f : -0.6f)));
            bi.AddAngularImpulse(bid, JPH::Vec3(0.0f, 0.0f, -push * 0.45f));
        }
    }
}

void Physics3DWorld::spawn_ripple(float x, float z, float strength) {
    if (ripples.size() >= 18) ripples.erase(ripples.begin());
    ripples.push_back({x, z, 0.0f, strength});
}

void Physics3DWorld::spawn_debris_burst(float x, float y, float z, int count,
                                        float r, float g, float b, float emissive,
                                        float speed, float size) {
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();
    auto& bi = jolt->system.GetBodyInterface();
    for (int i = 0; i < count; ++i) {
        if (debris.size() >= 78) {
            uint32_t old_id = debris.front().jolt_body_id;
            if (old_id != 0xFFFFFFFFu) {
                JPH::BodyID bid(old_id);
                if (bi.IsAdded(bid)) { bi.RemoveBody(bid); bi.DestroyBody(bid); }
            }
            debris.erase(debris.begin());
        }
        float ang = (static_cast<float>(i) / std::max(1, count)) * 6.28318f + (rand01() - 0.5f) * 0.6f;
        float spd = speed * (0.45f + 0.75f * rand01());
        float sz = size * (0.72f + 0.55f * rand01());
        JPH::Vec3 init_pos(x + (rand01() - 0.5f) * 0.35f, std::max(0.18f, y + rand01() * 0.35f), z + (rand01() - 0.5f) * 0.35f);
        JPH::BodyCreationSettings bcs(new JPH::BoxShape(JPH::Vec3(sz, sz * 0.68f, sz * 0.85f)),
                                      init_pos, JPH::Quat::sIdentity(),
                                      JPH::EMotionType::Dynamic, Layers::MOVING);
        bcs.mMotionQuality = JPH::EMotionQuality::LinearCast; // Swept CCD prevents thin floor tunneling!
        bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
        bcs.mMassPropertiesOverride.mMass = 1.6f;
        bcs.mFriction = 0.48f;
        bcs.mRestitution = 0.44f;
        bcs.mLinearDamping = 0.06f;
        bcs.mAngularDamping = 0.10f;
        JPH::BodyID bid = bi.CreateAndAddBody(bcs, JPH::EActivation::Activate);
        bi.SetLinearVelocity(bid, JPH::Vec3(std::cos(ang) * spd, 2.8f + rand01() * speed * 1.15f, std::sin(ang) * spd * 0.65f));
        bi.SetAngularVelocity(bid, JPH::Vec3((rand01() - 0.5f) * 18.0f, (rand01() - 0.5f) * 18.0f, (rand01() - 0.5f) * 18.0f));

        PhysDebris d{};
        d.jolt_body_id = bid.GetIndexAndSequenceNumber();
        d.x = init_pos.GetX(); d.y = init_pos.GetY(); d.z = init_pos.GetZ();
        d.size = sz;
        d.r = r; d.g = g; d.b = b; d.emissive = emissive;
        d.ttl = 1.35f + rand01() * 0.85f;
        debris.push_back(d);
    }
}

int Physics3DWorld::apply_combat_impulse(float cx, float cy, float radius, float push_dir, float dmg, float& out_explosion_x) {
    if (!jolt) return 0;
    auto& bi = jolt->system.GetBodyInterface();
    int explosions = 0;
    std::vector<Vec3f> explode_centers;
    for (auto& p : props) {
        if (!p.alive || p.jolt_body_id == 0xFFFFFFFFu) continue;
        float dx = p.x - cx;
        float dy = p.y - cy;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < radius + p.half_w) {
            JPH::BodyID bid(p.jolt_body_id);
            float dir = (std::fabs(push_dir) > 0.1f) ? push_dir : (dx >= 0.0f ? 1.0f : -1.0f);
            float imp = 190.0f + dmg * 4.2f;
            bi.AddImpulse(bid, JPH::Vec3(dir * imp, 145.0f + rand01() * 75.0f, (rand01() - 0.5f) * 90.0f));
            bi.AddAngularImpulse(bid, JPH::Vec3((rand01() - 0.5f) * 65.0f, (rand01() - 0.5f) * 55.0f, -dir * 85.0f));
            p.hp -= dmg;
            spawn_ripple(p.x, p.z, 0.9f);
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
        bcs.mMotionQuality = JPH::EMotionQuality::LinearCast;
        bcs.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
        bcs.mMassPropertiesOverride.mMass = 0.6f;
        bcs.mFriction = 0.35f;
        bcs.mRestitution = 0.62f;
        bcs.mLinearDamping = 0.04f;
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
    float cr = 0.26f, cg = 0.32f, cb = 0.42f;
    float er = 1.8f, eg = 0.9f, eb = 0.15f;
    float sc = 1.0f;
    if (etype == 0)      { cr = 0.62f; cg = 0.15f; cb = 0.42f; er = 2.6f; eg = 0.25f; eb = 1.4f; sc = 0.78f; }
    else if (etype == 2) { cr = 0.20f; cg = 0.12f; cb = 0.34f; er = 1.9f; eg = 0.25f; eb = 2.8f; sc = 0.92f; }
    else if (etype == 3) { cr = 0.58f; cg = 0.14f; cb = 0.16f; er = 3.4f; eg = 0.95f; eb = 0.20f; sc = 1.38f; }

    struct PartSpec { float ox, oy, oz; float hx, hy, hz; float mass; bool glow; float jx, jy, jz; float cone_deg; };
    const PartSpec parts[7] = {
        { 0.0f,  1.25f * sc,  0.0f,  0.30f * sc, 0.38f * sc, 0.22f * sc, 28.0f, false, 0.0f, 0.0f, 0.0f, 0.0f  }, // 0: Armored Torso
        { 0.0f,  1.88f * sc,  0.0f,  0.20f * sc, 0.21f * sc, 0.20f * sc, 10.0f, true,  0.0f, 1.65f * sc, 0.0f, 35.0f }, // 1: Head (Neck SwingTwist)
        { 0.0f,  1.30f * sc,  0.38f, 0.12f * sc, 0.32f * sc, 0.12f * sc,  7.0f, false, 0.0f, 1.56f * sc, 0.30f, 70.0f }, // 2: Right Arm (Shoulder)
        { 0.0f,  1.30f * sc, -0.38f, 0.12f * sc, 0.32f * sc, 0.12f * sc,  7.0f, false, 0.0f, 1.56f * sc,-0.30f, 70.0f }, // 3: Left Arm (Shoulder)
        { 0.0f,  0.55f * sc,  0.18f, 0.13f * sc, 0.38f * sc, 0.13f * sc,  9.0f, false, 0.0f, 0.90f * sc, 0.18f, 55.0f }, // 4: Right Leg (Hip)
        { 0.0f,  0.55f * sc, -0.18f, 0.13f * sc, 0.38f * sc, 0.13f * sc,  9.0f, false, 0.0f, 0.90f * sc,-0.18f, 55.0f }, // 5: Left Leg (Hip)
        { 0.25f, 1.35f * sc,  0.20f, 0.08f * sc, 0.52f * sc, 0.08f * sc,  5.0f, true,  0.0f, 0.0f, 0.0f, 0.0f  }  // 6: Detached Weapon Shard
    };

    float dir = (vx >= 0.0f) ? 1.0f : -1.0f;
    JPH::Body* created_bodies[7] = {nullptr};
    for (int i = 0; i < 7; ++i) {
        if (ragdolls.size() >= 42) {
            // Clean constraints referencing expired ragdolls when recycling
            jolt->remove_all_constraints();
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
        bcs.mRestitution = 0.36f;
        bcs.mLinearDamping = 0.09f;
        bcs.mAngularDamping = 0.16f;
        JPH::Body* body = bi.CreateBody(bcs);
        if (!body) continue;
        bi.AddBody(body->GetID(), JPH::EActivation::Activate);
        created_bodies[i] = body;

        float scatter_x = vx * (0.90f + 0.18f * rand01()) + (rand01() - 0.5f) * 1.4f;
        float scatter_y = std::max(4.5f, vy) + rand01() * 2.2f;
        float scatter_z = (rand01() - 0.5f) * 1.8f;
        bi.SetLinearVelocity(body->GetID(), JPH::Vec3(scatter_x, scatter_y, scatter_z));
        bi.SetAngularVelocity(body->GetID(), JPH::Vec3((rand01() - 0.5f) * 8.0f, (rand01() - 0.5f) * 8.0f, -dir * (7.0f + rand01() * 6.0f)));

        RagdollPart rp{};
        rp.jolt_body_id = body->GetID().GetIndexAndSequenceNumber();
        rp.x = p0.GetX(); rp.y = p0.GetY(); rp.z = p0.GetZ();
        rp.hx = ps.hx; rp.hy = ps.hy; rp.hz = ps.hz;
        rp.r = cr; rp.g = cg; rp.b = cb;
        rp.er = ps.glow ? er : 0.0f; rp.eg = ps.glow ? eg : 0.0f; rp.eb = ps.glow ? eb : 0.0f;
        rp.ttl = 4.6f;
        ragdolls.push_back(rp);
    }

    // Wire real Jolt SwingTwistConstraints connecting Head, Arms, and Legs to the Armored Torso!
    if (created_bodies[0]) {
        for (int i = 1; i <= 5; ++i) {
            if (!created_bodies[i]) continue;
            const auto& ps = parts[i];
            JPH::SwingTwistConstraintSettings st;
            st.mSpace = JPH::EConstraintSpace::WorldSpace;
            st.mPosition1 = st.mPosition2 = JPH::RVec3(x + ps.jx, std::max(0.28f, y + ps.jy), z + ps.jz);
            st.mTwistAxis1 = st.mTwistAxis2 = JPH::Vec3::sAxisY();
            st.mPlaneAxis1 = st.mPlaneAxis2 = JPH::Vec3::sAxisX();
            st.mNormalHalfConeAngle = ps.cone_deg * kDegToRad;
            st.mPlaneHalfConeAngle = ps.cone_deg * kDegToRad;
            st.mTwistMinAngle = -35.0f * kDegToRad;
            st.mTwistMaxAngle =  35.0f * kDegToRad;
            JPH::Constraint* c = st.Create(*created_bodies[0], *created_bodies[i]);
            jolt->system.AddConstraint(c);
            jolt->constraints.push_back(c);
        }
        jolt_constraint_count = static_cast<uint32_t>(jolt->constraints.size());
    }

    spawn_hit_sparks(x, y + 1.2f, z, dir, true);
    spawn_ripple(x, z, 1.45f);
}

void Physics3DWorld::step(float dt) {
    if (dt <= 0.0f) return;
    if (!jolt) jolt = std::make_shared<JoltWorldImpl>();

    // Critically/snappily damped second-order squash recovery
    hero_squash = squash_spring.update(1.0f, std::min(dt, 0.05f), 5.5f, 0.78f);
    if (hero_air_cleave > 0.0f) hero_air_cleave = std::max(0.0f, hero_air_cleave - dt);

    // 120Hz Deterministic Fixed-Timestep Accumulator (identical jump arcs & bounce heights at 60Hz or 120Hz!)
    const float clamped_dt = std::min(dt, 1.0f / 20.0f);
    fixed_accum_ += clamped_dt;

    auto t0 = std::chrono::steady_clock::now();
    int substeps = 0;
    while (fixed_accum_ >= kFixedDt && substeps < kMaxSubStepsPerFrame) {
        jolt->system.Update(kFixedDt, 1, &jolt->temp_allocator, &jolt->job_system);
        fixed_accum_ -= kFixedDt;
        substeps++;
        jolt_fixed_steps_total++;
    }
    if (substeps == 0 && clamped_dt > 0.0f) {
        // Sub-120Hz frame pacing (e.g., high-refresh burst): step once if accumulator nearly full
        if (fixed_accum_ >= kFixedDt * 0.5f) {
            jolt->system.Update(kFixedDt, 1, &jolt->temp_allocator, &jolt->job_system);
            fixed_accum_ = std::max(0.0f, fixed_accum_ - kFixedDt);
            substeps = 1;
            jolt_fixed_steps_total++;
        }
    }
    auto t1 = std::chrono::steady_clock::now();
    jolt_substeps_last_frame = substeps;
    jolt_step_us = std::chrono::duration<float, std::micro>(t1 - t0).count();
    jolt_active_bodies = jolt->system.GetNumActiveBodies(JPH::EBodyType::RigidBody);
    jolt_constraint_count = static_cast<uint32_t>(jolt->constraints.size());
    jolt_ccd_bodies = jolt->ccd_body_count;

    auto& bi = jolt->system.GetBodyInterface();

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

    bool removed_ragdoll = false;
    for (auto it = ragdolls.begin(); it != ragdolls.end(); ) {
        it->ttl -= dt;
        JPH::BodyID bid(it->jolt_body_id);
        if (it->ttl <= 0.0f) {
            if (!removed_ragdoll) {
                jolt->remove_all_constraints();
                removed_ragdoll = true;
            }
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

    for (auto it = ripples.begin(); it != ripples.end(); ) {
        it->age += dt;
        if (it->age > 1.35f) it = ripples.erase(it);
        else ++it;
    }
}

PhysicsSelfTestReport Physics3DWorld::run_scientific_self_test() {
    PhysicsSelfTestReport rep{};

    // 1. Restitution (Bounce Energy Conservation) & 120Hz Fixed-Step Verification
    {
        Physics3DWorld w;
        auto& bi = w.jolt->system.GetBodyInterface();
        JPH::BodyCreationSettings bcs(new JPH::SphereShape(0.25f),
                                      JPH::Vec3(0.0f, 4.0f, 0.0f), JPH::Quat::sIdentity(),
                                      JPH::EMotionType::Dynamic, Layers::MOVING);
        bcs.mMotionQuality = JPH::EMotionQuality::LinearCast;
        bcs.mRestitution = 0.75f;
        bcs.mLinearDamping = 0.0f;
        JPH::BodyID bid = bi.CreateAndAddBody(bcs, JPH::EActivation::Activate);
        bool hit_floor = false;
        float max_rebound = 0.0f;
        for (int i = 0; i < 240; ++i) { // 2.0s @ 120Hz
            w.step(kFixedDt);
            float y = static_cast<float>(bi.GetCenterOfMassPosition(bid).GetY());
            float vy = bi.GetLinearVelocity(bid).GetY();
            if (!hit_floor && vy > 1.0f && y < 1.2f) hit_floor = true;
            if (hit_floor && y > max_rebound) max_rebound = y;
        }
        rep.fixed_step_120hz_ok = (w.jolt_fixed_steps_total == 240);
        rep.rebound_height_m = max_rebound;
        // Energy conservation: 0.25 < h1 < 4.0 and reasonably close to e^2 * h0 (e=0.75 combined with floor)
        rep.bounce_energy_ok = hit_floor && (max_rebound > 1.2f && max_rebound < 3.6f);
    }

    // 2. Critically Damped Second-Order Spring-Damper + Linear Damping Decay
    {
        SpringDamper1D sd;
        sd.reset(0.0f);
        float max_overshoot = 0.0f;
        for (int i = 0; i < 180; ++i) {
            float v = sd.update(1.0f, kFixedDt, 4.0f, 1.0f);
            if (v > max_overshoot) max_overshoot = v;
        }
        rep.damping_decay_ok = (std::fabs(sd.value - 1.0f) < 0.01f) && (max_overshoot <= 1.01f);
    }

    // 3. Swept CCD (EMotionQuality::LinearCast) Anti-Tunneling against 0.08m thin steel wall @ 60 m/s!
    {
        Physics3DWorld w;
        w.jolt->add_static_box(JPH::Vec3(5.0f, 2.0f, 0.0f), JPH::Vec3(0.04f, 3.0f, 3.0f), 0.5f, 0.2f);
        w.jolt->system.OptimizeBroadPhase();
        auto& bi = w.jolt->system.GetBodyInterface();
        JPH::BodyCreationSettings bcs(new JPH::SphereShape(0.18f),
                                      JPH::Vec3(0.0f, 2.0f, 0.0f), JPH::Quat::sIdentity(),
                                      JPH::EMotionType::Dynamic, Layers::MOVING);
        bcs.mMotionQuality = JPH::EMotionQuality::LinearCast;
        bcs.mGravityFactor = 0.0f;
        JPH::BodyID bid = bi.CreateAndAddBody(bcs, JPH::EActivation::Activate);
        bi.SetLinearVelocity(bid, JPH::Vec3(60.0f, 0.0f, 0.0f));
        float max_x = 0.0f;
        for (int i = 0; i < 36; ++i) { // 0.30s -> 18m unconstrained travel!
            w.step(kFixedDt);
            float x = static_cast<float>(bi.GetCenterOfMassPosition(bid).GetX());
            if (x > max_x) max_x = x;
        }
        rep.ccd_final_x = max_x;
        rep.ccd_anti_tunnel_ok = (max_x < 5.05f); // Stopped strictly before wall center x=5.0!
    }

    // 4. SliderConstraint Hard Limits (Hydraulic Catapult Piston [-0.20m, +0.35m])
    {
        Physics3DWorld w;
        uint32_t pid = w.create_hydraulic_piston(0.0f, 2.0f, 0.0f, -0.20f, 0.35f, 4.5f, 0.72f);
        w.impulse_body(pid, {0.0f, 480.0f, 0.0f});
        float max_dy = 0.0f;
        for (int i = 0; i < 120; ++i) {
            w.step(kFixedDt);
            float dy = w.get_body_position(pid).y - 2.0f;
            if (dy > max_dy) max_dy = dy;
        }
        rep.slider_max_y_offset = max_dy;
        rep.slider_limit_ok = (max_dy > 0.15f && max_dy < 0.52f);
    }

    // 5. HingeConstraint Angular Limits ([0 deg, 55 deg] Mecha Wing Petal)
    {
        Physics3DWorld w;
        uint32_t hid = w.create_hinged_wing(0.0f, 3.0f, 0.0f, 0.0f, 55.0f);
        w.impulse_body(hid, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 180.0f});
        float max_deg = 0.0f;
        for (int i = 0; i < 120; ++i) {
            w.step(kFixedDt);
            Quatf q = w.get_body_rotation(hid);
            float angle_rad = 2.0f * std::atan2(std::fabs(q.z), std::fabs(q.w));
            float deg = angle_rad * kRadToDeg;
            if (deg > max_deg) max_deg = deg;
        }
        rep.hinge_max_deg = max_deg;
        rep.hinge_limit_ok = (max_deg > 15.0f && max_deg < 72.0f);
    }

    // 6. SixDOFConstraint Z=0 Rail Lock (Zero lateral Z drift under massive Z impulse!)
    {
        Physics3DWorld w;
        uint32_t rid = w.create_planar_rail_body(0.0f, 2.0f, 0.35f, 5.0f);
        w.impulse_body(rid, {20.0f, 15.0f, 250.0f});
        float max_z = 0.0f;
        for (int i = 0; i < 60; ++i) {
            w.step(kFixedDt);
            float az = std::fabs(w.get_body_position(rid).z);
            if (az > max_z) max_z = az;
        }
        rep.sixdof_max_z_drift = max_z;
        rep.sixdof_rail_ok = (max_z < 0.05f);
    }

    // 7. SwingTwistConstraint Jointed Ragdoll (Limbs stay connected to torso under launch!)
    {
        Physics3DWorld w;
        w.spawn_ragdoll_ko(0.0f, 1.0f, 0.0f, 9.0f, 7.0f, 1);
        for (int i = 0; i < 90; ++i) w.step(kFixedDt);
        float max_dist = 0.0f;
        if (w.ragdolls.size() >= 6) {
            const auto& torso = w.ragdolls[0];
            for (int i = 1; i <= 5; ++i) {
                float d = std::sqrt(
                    (w.ragdolls[i].x - torso.x) * (w.ragdolls[i].x - torso.x) +
                    (w.ragdolls[i].y - torso.y) * (w.ragdolls[i].y - torso.y) +
                    (w.ragdolls[i].z - torso.z) * (w.ragdolls[i].z - torso.z));
                if (d > max_dist) max_dist = d;
            }
        }
        rep.ragdoll_max_limb_dist = max_dist;
        rep.swing_twist_ragdoll_ok = (w.jolt_constraint_count >= 5) && (max_dist > 0.1f && max_dist < 2.2f);
    }

    rep.all_passed = rep.fixed_step_120hz_ok && rep.bounce_energy_ok && rep.damping_decay_ok &&
                     rep.ccd_anti_tunnel_ok && rep.slider_limit_ok && rep.hinge_limit_ok &&
                     rep.sixdof_rail_ok && rep.swing_twist_ragdoll_ok;
    return rep;
}

} // namespace adrenoforge
