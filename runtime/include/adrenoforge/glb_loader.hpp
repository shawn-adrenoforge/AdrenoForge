#pragma once

#include "adrenoforge/physics_3d.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace adrenoforge {

struct Vertex3D;

struct GlbStyleOverride {
    bool enabled = false;
    float tint_r = 1.0f, tint_g = 1.0f, tint_b = 1.0f;
    float accent_r = 0.2f, accent_g = 0.95f, accent_b = 1.0f;
    float visor_em_r = 0.25f, visor_em_g = 2.6f, visor_em_b = 3.4f;
    float metallic_floor = 0.72f;
    float roughness_cap = 0.34f;
    float hit_flash = 0.0f;
    float telegraph = 0.0f;
};

struct GlbCombatPose {
    // 0=CombatIdle, 1=Hit1_CrossSlash, 2=Hit2_ReverseBackhand, 3=Hit3_ShoryukenUppercut,
    // 4=Hit4_EarthBreakerSlam, 5=AirJuggleSlash, 6=ParryBrace, 7=DashBurst,
    // 8=Recoil_Gut, 9=Recoil_Uppercut, 10=Recoil_SlamBounce, 11=EnemyHeavyStrike
    int action = 0;
    float progress = 0.0f;     // 0..1 normalized through the attack or recoil
    float body_pitch = 0.0f;   // full-body pitch rotation (rad) for air launch tumble & knockdown!
    float hit_shake_x = 0.0f;  // 55Hz KOF hit-vibration lateral jitter during hitstop
    float facing = 1.0f;
};

struct GlbSocketOut {
    bool valid = false;
    Vec3f hand_pos{0, 0, 0};
    Vec3f lhand_pos{0, 0, 0};
    Vec3f blade_dir{1, 0, 0};
    Vec3f neck_pos{0, 0, 0};
    Vec3f chest_pos{0, 0, 0};
};

struct GlbMat4 {
    float m[16];
};

struct GlbNode {
    std::string name;
    int parent = -1;
    int mesh_index = -1;
    int skin_index = -1;
    bool has_matrix = false;
    GlbMat4 rest_matrix{};
    float t[3] = {0, 0, 0};
    float r[4] = {0, 0, 0, 1};
    float s[3] = {1, 1, 1};
};

struct GlbSkin {
    std::vector<int> joints;
    std::vector<GlbMat4> inv_bind;
};

struct GlbAnimChannel {
    int target_node = -1;
    int path = 0; // 0=translation, 1=rotation, 2=scale
    std::vector<float> times;
    std::vector<float> values;
};

struct GlbAnimation {
    std::string name;
    float duration = 1.0f;
    std::vector<GlbAnimChannel> channels;
};

struct GlbPrimitive {
    std::string mesh_name;
    std::string mat_name;
    float base_color[4] = {0.7f, 0.7f, 0.7f, 1.0f};
    float emissive[3] = {0.0f, 0.0f, 0.0f};
    float metallic = 0.35f;
    float roughness = 0.45f;
    bool is_visor = false;
    bool is_accent = false;

    std::vector<Vec3f> positions;
    std::vector<Vec3f> normals;
    std::vector<float> uvs;
    std::vector<uint16_t> joints;
    std::vector<float> weights;
    std::vector<uint32_t> indices;
};

struct GlbMesh {
    std::string name;
    std::vector<GlbPrimitive> primitives;
};

enum class CombatClip : int {
    CombatIdle = 0,
    Hit1_CrossSlash = 1,
    Hit2_ReverseBackhand = 2,
    Hit3_ShoryukenUppercut = 3,
    Hit4_EarthBreakerSlam = 4,
    AirJuggleSlash = 5,
    ParryBrace = 6,
    DashBurst = 7,
    Recoil_Gut = 8,
    Recoil_Uppercut = 9,
    Recoil_SlamBounce = 10,
    EnemyHeavyStrike = 11,
    Count = 12
};

class GlbModel {
public:
    GlbModel();
    ~GlbModel();
    GlbModel(const GlbModel&) = delete;
    GlbModel& operator=(const GlbModel&) = delete;

    bool load_from_memory(const uint8_t* data, size_t size, std::string& out_error);
    bool load_from_file(const std::string& path, std::string& out_error);

    bool loaded() const { return loaded_; }
    size_t vertex_count() const { return total_verts_; }
    size_t triangle_count() const { return total_tris_; }
    size_t joint_count() const { return skins_.empty() ? 0 : skins_[0].joints.size(); }
    size_t animation_count() const { return animations_.size(); }
    bool ozz_active() const { return ozz_joints_ > 0; }
    int ozz_joint_count() const { return ozz_joints_; }
    int ozz_anim_count() const { return ozz_anims_; }
    float meshopt_acmr_before() const { return acmr_before_; }
    float meshopt_acmr_after() const { return acmr_after_; }

    int find_animation(const char* name_substr) const;
    int combat_clip_index(CombatClip clip) const;
    float clip_duration(int anim_idx) const;

    // Evaluates ozz-animation ARM64 NEON SIMD SamplingJob + BlendingJob across ANY two clips with independent ratios!
    void emit_animated(std::vector<Vertex3D>& out_v, std::vector<uint32_t>& out_i,
                       int anim_idx, float time_sec,
                       Vec3f world_pos, float target_height, float yaw_rad,
                       float squash_y, const GlbStyleOverride& style,
                       const GlbCombatPose* combat_pose = nullptr,
                       GlbSocketOut* out_socket = nullptr,
                       int blend_anim_idx = -1, float blend_weight = 0.0f,
                       float blend_time_sec = -1.0f, bool clamp_primary = false) const;

    void emit_rigid_quat(std::vector<Vertex3D>& out_v, std::vector<uint32_t>& out_i,
                         Vec3f world_pos, Quatf rot, Vec3f scale,
                         const GlbStyleOverride& style) const;

private:
    struct OzzRig;
    void build_ozz_rig();
    void synthesize_martial_arts_ozz_clips();
    void eval_pose(int anim_idx, float time_sec, int blend_anim_idx, float blend_weight,
                   float blend_time_sec, bool clamp_primary,
                   const GlbCombatPose* combat_pose,
                   std::vector<GlbMat4>& world_mats) const;

    bool loaded_ = false;
    bool is_mixamo_ = false;
    OzzRig* ozz_ = nullptr;
    int ozz_joints_ = 0;
    int ozz_anims_ = 0;
    int combat_clip_base_ = -1;
    float acmr_before_ = 0.0f;
    float acmr_after_ = 0.0f;
    std::vector<GlbNode> nodes_;
    std::vector<int> topo_order_;
    std::vector<GlbMesh> meshes_;
    std::vector<GlbSkin> skins_;
    std::vector<GlbAnimation> animations_;

    // Full 22-bone semantic skeleton cache (Mixamo + Blender Robot rigs)
    int b_hips_ = -1, b_spine_ = -1, b_spine1_ = -1, b_spine2_ = -1, b_neck_ = -1, b_head_ = -1;
    int b_rshoulder_ = -1, b_rarm_ = -1, b_rforearm_ = -1, b_rhand_ = -1;
    int b_lshoulder_ = -1, b_larm_ = -1, b_lforearm_ = -1, b_lhand_ = -1;
    int b_lupleg_ = -1, b_lleg_ = -1, b_lfoot_ = -1;
    int b_rupleg_ = -1, b_rleg_ = -1, b_rfoot_ = -1;

    float norm_scale_ = 1.0f;
    Vec3f base_offset_{0, 0, 0};
    size_t total_verts_ = 0;
    size_t total_tris_ = 0;
};

} // namespace adrenoforge
