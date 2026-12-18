#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
#include "meshoptimizer.h"

#include "ozz/animation/offline/animation_builder.h"
#include "ozz/animation/offline/raw_animation.h"
#include "ozz/animation/offline/raw_skeleton.h"
#include "ozz/animation/offline/skeleton_builder.h"
#include "ozz/animation/runtime/animation.h"
#include "ozz/animation/runtime/blending_job.h"
#include "ozz/animation/runtime/sampling_job.h"
#include "ozz/animation/runtime/skeleton.h"
#include "ozz/base/maths/simd_math.h"
#include "ozz/base/maths/soa_transform.h"
#include "ozz/base/memory/unique_ptr.h"

#include "adrenoforge/glb_loader.hpp"
#include "adrenoforge/mesh_3d.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <unordered_map>

namespace adrenoforge {

struct GlbModel::OzzRig {
    ozz::unique_ptr<ozz::animation::Skeleton> skeleton;
    std::vector<ozz::unique_ptr<ozz::animation::Animation>> animations;
    std::vector<int> ozz_to_node;
    std::vector<int> node_to_ozz;
    mutable ozz::animation::SamplingJob::Context ctx_a;
    mutable ozz::animation::SamplingJob::Context ctx_b;
    mutable std::vector<ozz::math::SoaTransform> locals_a;
    mutable std::vector<ozz::math::SoaTransform> locals_b;
    mutable std::vector<ozz::math::SoaTransform> blended;
};

GlbModel::GlbModel() : ozz_(new OzzRig()) {}
GlbModel::~GlbModel() { delete ozz_; }

namespace {

GlbMat4 mat4_ident() {
    GlbMat4 r{};
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

GlbMat4 mat4_mul(const GlbMat4& a, const GlbMat4& b) {
    GlbMat4 r{};
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            r.m[col * 4 + row] =
                a.m[0 * 4 + row] * b.m[col * 4 + 0] +
                a.m[1 * 4 + row] * b.m[col * 4 + 1] +
                a.m[2 * 4 + row] * b.m[col * 4 + 2] +
                a.m[3 * 4 + row] * b.m[col * 4 + 3];
        }
    }
    return r;
}

GlbMat4 mat4_from_trs(const float t[3], const float q[4], const float s[3]) {
    float x = q[0], y = q[1], z = q[2], w = q[3];
    float len = std::sqrt(x * x + y * y + z * z + w * w);
    if (len > 1e-6f) { x /= len; y /= len; z /= len; w /= len; }
    else { x = 0; y = 0; z = 0; w = 1; }

    float xx = x * x, yy = y * y, zz = z * z;
    float xy = x * y, xz = x * z, yz = y * z;
    float wx = w * x, wy = w * y, wz = w * z;

    GlbMat4 r{};
    r.m[0]  = (1.0f - 2.0f * (yy + zz)) * s[0];
    r.m[1]  = (2.0f * (xy + wz)) * s[0];
    r.m[2]  = (2.0f * (xz - wy)) * s[0];
    r.m[3]  = 0.0f;

    r.m[4]  = (2.0f * (xy - wz)) * s[1];
    r.m[5]  = (1.0f - 2.0f * (xx + zz)) * s[1];
    r.m[6]  = (2.0f * (yz + wx)) * s[1];
    r.m[7]  = 0.0f;

    r.m[8]  = (2.0f * (xz + wy)) * s[2];
    r.m[9]  = (2.0f * (yz - wx)) * s[2];
    r.m[10] = (1.0f - 2.0f * (xx + yy)) * s[2];
    r.m[11] = 0.0f;

    r.m[12] = t[0];
    r.m[13] = t[1];
    r.m[14] = t[2];
    r.m[15] = 1.0f;
    return r;
}

void quat_mul(const float a[4], const float b[4], float out[4]) {
    float x = a[3]*b[0] + a[0]*b[3] + a[1]*b[2] - a[2]*b[1];
    float y = a[3]*b[1] - a[0]*b[2] + a[1]*b[3] + a[2]*b[0];
    float z = a[3]*b[2] + a[0]*b[1] - a[1]*b[0] + a[2]*b[3];
    float w = a[3]*b[3] - a[0]*b[0] - a[1]*b[1] - a[2]*b[2];
    float l = std::sqrt(x*x + y*y + z*z + w*w);
    if (l > 1e-6f) { out[0]=x/l; out[1]=y/l; out[2]=z/l; out[3]=w/l; }
    else { out[0]=0; out[1]=0; out[2]=0; out[3]=1; }
}

void quat_from_euler(float rx, float ry, float rz, float q[4]) {
    float cx = std::cos(rx * 0.5f), sx = std::sin(rx * 0.5f);
    float cy = std::cos(ry * 0.5f), sy = std::sin(ry * 0.5f);
    float cz = std::cos(rz * 0.5f), sz = std::sin(rz * 0.5f);
    q[0] = sx * cy * cz - cx * sy * sz;
    q[1] = cx * sy * cz + sx * cy * sz;
    q[2] = cx * cy * sz - sx * sy * cz;
    q[3] = cx * cy * cz + sx * sy * sz;
}

inline Vec3f xform_point(const GlbMat4& M, Vec3f p) {
    return {
        M.m[0] * p.x + M.m[4] * p.y + M.m[8]  * p.z + M.m[12],
        M.m[1] * p.x + M.m[5] * p.y + M.m[9]  * p.z + M.m[13],
        M.m[2] * p.x + M.m[6] * p.y + M.m[10] * p.z + M.m[14]
    };
}

inline Vec3f xform_dir(const GlbMat4& M, Vec3f n) {
    Vec3f o{
        M.m[0] * n.x + M.m[4] * n.y + M.m[8]  * n.z,
        M.m[1] * n.x + M.m[5] * n.y + M.m[9]  * n.z,
        M.m[2] * n.x + M.m[6] * n.y + M.m[10] * n.z
    };
    float l = std::sqrt(o.x * o.x + o.y * o.y + o.z * o.z);
    if (l > 1e-6f) { o.x /= l; o.y /= l; o.z /= l; }
    else { o = {0, 1, 0}; }
    return o;
}

bool icontains(const std::string& hay, const char* needle) {
    if (!needle || !*needle) return false;
    std::string h = hay, n = needle;
    for (char& c : h) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (char& c : n) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return h.find(n) != std::string::npos;
}

bool iequals_suffix(const std::string& name, const char* suffix) {
    std::string h = name, s = suffix;
    for (char& c : h) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (h.size() < s.size()) return false;
    return h.compare(h.size() - s.size(), s.size(), s) == 0;
}

void slerp_quat(const float a[4], const float b[4], float t, float out[4]) {
    float bx = b[0], by = b[1], bz = b[2], bw = b[3];
    float dot = a[0] * bx + a[1] * by + a[2] * bz + a[3] * bw;
    if (dot < 0.0f) { dot = -dot; bx = -bx; by = -by; bz = -bz; bw = -bw; }
    if (dot > 0.9995f) {
        out[0] = a[0] + (bx - a[0]) * t;
        out[1] = a[1] + (by - a[1]) * t;
        out[2] = a[2] + (bz - a[2]) * t;
        out[3] = a[3] + (bw - a[3]) * t;
    } else {
        float th0 = std::acos(std::clamp(dot, -1.0f, 1.0f));
        float th = th0 * t;
        float s0 = std::sin(th0 - th) / std::sin(th0);
        float s1 = std::sin(th) / std::sin(th0);
        out[0] = a[0] * s0 + bx * s1;
        out[1] = a[1] * s0 + by * s1;
        out[2] = a[2] * s0 + bz * s1;
        out[3] = a[3] * s0 + bw * s1;
    }
    float len = std::sqrt(out[0]*out[0] + out[1]*out[1] + out[2]*out[2] + out[3]*out[3]);
    if (len > 1e-6f) { out[0]/=len; out[1]/=len; out[2]/=len; out[3]/=len; }
}

} // namespace

bool GlbModel::load_from_file(const std::string& path, std::string& out_error) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs) { out_error = "Failed to open GLB file: " + path; return false; }
    size_t sz = static_cast<size_t>(ifs.tellg());
    ifs.seekg(0, std::ios::beg);
    std::vector<uint8_t> buf(sz);
    if (!ifs.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(sz))) {
        out_error = "Failed to read GLB file: " + path;
        return false;
    }
    return load_from_memory(buf.data(), buf.size(), out_error);
}

bool GlbModel::load_from_memory(const uint8_t* data, size_t size, std::string& out_error) {
    loaded_ = false;
    nodes_.clear(); topo_order_.clear(); meshes_.clear(); skins_.clear(); animations_.clear();
    total_verts_ = 0; total_tris_ = 0;
    b_hips_ = b_spine_ = b_spine1_ = b_spine2_ = b_neck_ = b_head_ = -1;
    b_rshoulder_ = b_rarm_ = b_rforearm_ = b_rhand_ = -1;
    b_lshoulder_ = b_larm_ = b_lforearm_ = b_lhand_ = -1;
    b_lupleg_ = b_lleg_ = b_lfoot_ = b_rupleg_ = b_rleg_ = b_rfoot_ = -1;
    is_mixamo_ = false;
    combat_clip_base_ = -1;

    cgltf_options opts{};
    cgltf_data* gltf = nullptr;
    cgltf_result res = cgltf_parse(&opts, data, size, &gltf);
    if (res != cgltf_result_success || !gltf) { out_error = "cgltf_parse failed"; return false; }
    res = cgltf_load_buffers(&opts, gltf, nullptr);
    if (res != cgltf_result_success) { cgltf_free(gltf); out_error = "cgltf_load_buffers failed"; return false; }

    auto node_idx_of = [&](const cgltf_node* n) -> int { return n ? static_cast<int>(n - gltf->nodes) : -1; };
    auto mesh_idx_of = [&](const cgltf_mesh* m) -> int { return m ? static_cast<int>(m - gltf->meshes) : -1; };
    auto skin_idx_of = [&](const cgltf_skin* s) -> int { return s ? static_cast<int>(s - gltf->skins) : -1; };

    nodes_.resize(gltf->nodes_count);
    for (cgltf_size i = 0; i < gltf->nodes_count; ++i) {
        const cgltf_node& sn = gltf->nodes[i];
        GlbNode& dn = nodes_[i];
        dn.name = sn.name ? sn.name : "";
        dn.parent = node_idx_of(sn.parent);
        dn.mesh_index = mesh_idx_of(sn.mesh);
        dn.skin_index = skin_idx_of(sn.skin);
        if (sn.has_matrix) {
            dn.has_matrix = true;
            std::memcpy(dn.rest_matrix.m, sn.matrix, sizeof(float) * 16);
        } else {
            if (sn.has_translation) std::memcpy(dn.t, sn.translation, sizeof(float) * 3);
            if (sn.has_rotation)    std::memcpy(dn.r, sn.rotation, sizeof(float) * 4);
            if (sn.has_scale)       std::memcpy(dn.s, sn.scale, sizeof(float) * 3);
            dn.rest_matrix = mat4_from_trs(dn.t, dn.r, dn.s);
        }
        int ii = static_cast<int>(i);
        // Full 20-bone semantic skeleton matching (Mixamo AND Blender RobotExpressive rigs!)
        if (b_hips_ < 0 && iequals_suffix(dn.name, "hips")) {
            b_hips_ = ii;
            if (icontains(dn.name, "mixamorig")) is_mixamo_ = true;
        }
        if (b_spine_ < 0 && (iequals_suffix(dn.name, ":spine") || iequals_suffix(dn.name, "abdomen"))) b_spine_ = ii;
        if (b_spine1_ < 0 && (iequals_suffix(dn.name, "spine1") || iequals_suffix(dn.name, "torso"))) b_spine1_ = ii;
        if (b_spine2_ < 0 && iequals_suffix(dn.name, "spine2")) b_spine2_ = ii;
        if (b_neck_ < 0 && iequals_suffix(dn.name, "neck")) b_neck_ = ii;
        if (b_head_ < 0 && (iequals_suffix(dn.name, ":head") || dn.name == "Head")) b_head_ = ii;

        if (b_rshoulder_ < 0 && (iequals_suffix(dn.name, "rightshoulder") || iequals_suffix(dn.name, "shoulder.r"))) b_rshoulder_ = ii;
        if (b_rarm_ < 0 && (iequals_suffix(dn.name, "rightarm") || iequals_suffix(dn.name, "upperarm.r"))) b_rarm_ = ii;
        if (b_rforearm_ < 0 && (iequals_suffix(dn.name, "rightforearm") || iequals_suffix(dn.name, "lowerarm.r"))) b_rforearm_ = ii;
        if (b_rhand_ < 0 && (iequals_suffix(dn.name, "righthand") || iequals_suffix(dn.name, "palm2.r"))) b_rhand_ = ii;

        if (b_lshoulder_ < 0 && (iequals_suffix(dn.name, "leftshoulder") || iequals_suffix(dn.name, "shoulder.l"))) b_lshoulder_ = ii;
        if (b_larm_ < 0 && (iequals_suffix(dn.name, "leftarm") || iequals_suffix(dn.name, "upperarm.l"))) b_larm_ = ii;
        if (b_lforearm_ < 0 && (iequals_suffix(dn.name, "leftforearm") || iequals_suffix(dn.name, "lowerarm.l"))) b_lforearm_ = ii;
        if (b_lhand_ < 0 && (iequals_suffix(dn.name, "lefthand") || iequals_suffix(dn.name, "palm2.l"))) b_lhand_ = ii;

        if (b_lupleg_ < 0 && (iequals_suffix(dn.name, "leftupleg") || iequals_suffix(dn.name, "upperleg.l"))) b_lupleg_ = ii;
        if (b_lleg_ < 0 && (iequals_suffix(dn.name, ":leftleg") || iequals_suffix(dn.name, "lowerleg.l"))) b_lleg_ = ii;
        if (b_lfoot_ < 0 && (iequals_suffix(dn.name, "leftfoot") || iequals_suffix(dn.name, "foot.l"))) b_lfoot_ = ii;
        if (b_rupleg_ < 0 && (iequals_suffix(dn.name, "rightupleg") || iequals_suffix(dn.name, "upperleg.r"))) b_rupleg_ = ii;
        if (b_rleg_ < 0 && (iequals_suffix(dn.name, ":rightleg") || iequals_suffix(dn.name, "lowerleg.r"))) b_rleg_ = ii;
        if (b_rfoot_ < 0 && (iequals_suffix(dn.name, "rightfoot") || iequals_suffix(dn.name, "foot.r"))) b_rfoot_ = ii;
    }

    std::vector<uint8_t> visited(nodes_.size(), 0);
    auto visit_node = [&](auto&& self, int idx) -> void {
        if (idx < 0 || visited[idx]) return;
        if (nodes_[idx].parent >= 0) self(self, nodes_[idx].parent);
        visited[idx] = 1;
        topo_order_.push_back(idx);
    };
    for (size_t i = 0; i < nodes_.size(); ++i) visit_node(visit_node, static_cast<int>(i));

    skins_.resize(gltf->skins_count);
    for (cgltf_size si = 0; si < gltf->skins_count; ++si) {
        const cgltf_skin& ss = gltf->skins[si];
        GlbSkin& ds = skins_[si];
        ds.joints.resize(ss.joints_count);
        ds.inv_bind.resize(ss.joints_count, mat4_ident());
        for (cgltf_size j = 0; j < ss.joints_count; ++j) {
            ds.joints[j] = node_idx_of(ss.joints[j]);
            if (ss.inverse_bind_matrices && j < ss.inverse_bind_matrices->count) {
                cgltf_accessor_read_float(ss.inverse_bind_matrices, j, ds.inv_bind[j].m, 16);
            }
        }
    }

    meshes_.resize(gltf->meshes_count);
    for (cgltf_size mi = 0; mi < gltf->meshes_count; ++mi) {
        const cgltf_mesh& sm = gltf->meshes[mi];
        GlbMesh& dm = meshes_[mi];
        dm.name = sm.name ? sm.name : "";
        for (cgltf_size pi = 0; pi < sm.primitives_count; ++pi) {
            const cgltf_primitive& sp = sm.primitives[pi];
            if (sp.type != cgltf_primitive_type_triangles) continue;
            const cgltf_accessor *acc_pos = nullptr, *acc_nrm = nullptr, *acc_uv = nullptr, *acc_jnt = nullptr, *acc_wgt = nullptr;
            for (cgltf_size ai = 0; ai < sp.attributes_count; ++ai) {
                const cgltf_attribute& a = sp.attributes[ai];
                if (a.type == cgltf_attribute_type_position) acc_pos = a.data;
                else if (a.type == cgltf_attribute_type_normal) acc_nrm = a.data;
                else if (a.type == cgltf_attribute_type_texcoord && a.index == 0) acc_uv = a.data;
                else if (a.type == cgltf_attribute_type_joints && a.index == 0) acc_jnt = a.data;
                else if (a.type == cgltf_attribute_type_weights && a.index == 0) acc_wgt = a.data;
            }
            if (!acc_pos || acc_pos->count == 0) continue;

            GlbPrimitive dp{};
            dp.mesh_name = dm.name;
            if (sp.material) {
                dp.mat_name = sp.material->name ? sp.material->name : "";
                if (sp.material->has_pbr_metallic_roughness) {
                    const auto& pbr = sp.material->pbr_metallic_roughness;
                    std::memcpy(dp.base_color, pbr.base_color_factor, sizeof(float) * 4);
                    dp.metallic = pbr.metallic_factor;
                    dp.roughness = pbr.roughness_factor;
                }
                std::memcpy(dp.emissive, sp.material->emissive_factor, sizeof(float) * 3);
            }
            dp.is_visor = icontains(dp.mesh_name, "visor") || icontains(dp.mat_name, "visor") ||
                          icontains(dp.mesh_name, "eye") || icontains(dp.mat_name, "black");
            dp.is_accent = icontains(dp.mat_name, "main") || icontains(dp.mat_name, "trim") ||
                           icontains(dp.mat_name, "accent");

            const size_t vc = static_cast<size_t>(acc_pos->count);
            dp.positions.resize(vc);
            dp.normals.resize(vc, {0, 1, 0});
            dp.uvs.resize(vc * 2, 0.0f);
            for (size_t v = 0; v < vc; ++v) {
                float p[3] = {0, 0, 0};
                cgltf_accessor_read_float(acc_pos, v, p, 3);
                dp.positions[v] = {p[0], p[1], p[2]};
                if (acc_nrm && v < acc_nrm->count) {
                    float n[3] = {0, 1, 0};
                    cgltf_accessor_read_float(acc_nrm, v, n, 3);
                    dp.normals[v] = {n[0], n[1], n[2]};
                }
                if (acc_uv && v < acc_uv->count) {
                    float uv[2] = {0, 0};
                    cgltf_accessor_read_float(acc_uv, v, uv, 2);
                    dp.uvs[v * 2 + 0] = uv[0]; dp.uvs[v * 2 + 1] = uv[1];
                }
            }
            if (acc_jnt && acc_wgt) {
                dp.joints.resize(vc * 4, 0);
                dp.weights.resize(vc * 4, 0.0f);
                for (size_t v = 0; v < vc; ++v) {
                    cgltf_uint jv[4] = {0, 0, 0, 0};
                    float wv[4] = {1, 0, 0, 0};
                    cgltf_accessor_read_uint(acc_jnt, v, jv, 4);
                    cgltf_accessor_read_float(acc_wgt, v, wv, 4);
                    float wsum = wv[0] + wv[1] + wv[2] + wv[3];
                    float invw = (wsum > 1e-5f) ? (1.0f / wsum) : 1.0f;
                    for (int k = 0; k < 4; ++k) {
                        dp.joints[v * 4 + k] = static_cast<uint16_t>(jv[k]);
                        dp.weights[v * 4 + k] = wv[k] * invw;
                    }
                }
            }
            if (sp.indices) {
                dp.indices.resize(static_cast<size_t>(sp.indices->count));
                for (size_t k = 0; k < dp.indices.size(); ++k)
                    dp.indices[k] = static_cast<uint32_t>(cgltf_accessor_read_index(sp.indices, k));
            } else {
                dp.indices.resize(vc);
                for (size_t k = 0; k < vc; ++k) dp.indices[k] = static_cast<uint32_t>(k);
            }

            // === Official meshoptimizer v0.22 (MIT): Vertex Cache + Overdraw + Fetch Optimization for Adreno 740 ===
            if (dp.indices.size() >= 3 && vc > 0) {
                auto st_before = meshopt_analyzeVertexCache(dp.indices.data(), dp.indices.size(), vc, 32, 0, 0);
                meshopt_optimizeVertexCache(dp.indices.data(), dp.indices.data(), dp.indices.size(), vc);
                meshopt_optimizeOverdraw(dp.indices.data(), dp.indices.data(), dp.indices.size(),
                                         &dp.positions[0].x, vc, sizeof(Vec3f), 1.05f);
                std::vector<uint32_t> remap(vc);
                size_t opt_vc = meshopt_optimizeVertexFetchRemap(remap.data(), dp.indices.data(), dp.indices.size(), vc);
                meshopt_remapIndexBuffer(dp.indices.data(), dp.indices.data(), dp.indices.size(), remap.data());
                auto remap_vec = [&](auto& vec, size_t elem_stride) {
                    if (vec.empty()) return;
                    std::remove_reference_t<decltype(vec)> tmp(opt_vc * elem_stride);
                    meshopt_remapVertexBuffer(tmp.data(), vec.data(), vc, elem_stride * sizeof(vec[0]), remap.data());
                    vec.swap(tmp);
                };
                remap_vec(dp.positions, 1);
                remap_vec(dp.normals, 1);
                remap_vec(dp.uvs, 2);
                if (!dp.joints.empty()) { remap_vec(dp.joints, 4); remap_vec(dp.weights, 4); }
                auto st_after = meshopt_analyzeVertexCache(dp.indices.data(), dp.indices.size(), opt_vc, 32, 0, 0);
                if (acmr_before_ <= 0.0f) { acmr_before_ = st_before.acmr; acmr_after_ = st_after.acmr; }
                else { acmr_before_ = (acmr_before_ + st_before.acmr) * 0.5f; acmr_after_ = (acmr_after_ + st_after.acmr) * 0.5f; }
            }

            total_verts_ += dp.positions.size();
            total_tris_ += dp.indices.size() / 3;
            dm.primitives.push_back(std::move(dp));
        }
    }

    animations_.resize(gltf->animations_count);
    for (cgltf_size ai = 0; ai < gltf->animations_count; ++ai) {
        const cgltf_animation& sa = gltf->animations[ai];
        GlbAnimation& da = animations_[ai];
        da.name = sa.name ? sa.name : ("clip_" + std::to_string(ai));
        da.duration = 0.01f;
        for (cgltf_size ci = 0; ci < sa.channels_count; ++ci) {
            const cgltf_animation_channel& ch = sa.channels[ci];
            if (!ch.target_node || !ch.sampler || !ch.sampler->input || !ch.sampler->output) continue;
            int path = -1, comps = 3;
            if (ch.target_path == cgltf_animation_path_type_translation) { path = 0; comps = 3; }
            else if (ch.target_path == cgltf_animation_path_type_rotation) { path = 1; comps = 4; }
            else if (ch.target_path == cgltf_animation_path_type_scale) { path = 2; comps = 3; }
            else continue;
            const size_t kc = static_cast<size_t>(ch.sampler->input->count);
            if (kc == 0) continue;
            GlbAnimChannel dch{};
            dch.target_node = node_idx_of(ch.target_node);
            dch.path = path;
            dch.times.resize(kc);
            dch.values.resize(kc * comps);
            for (size_t k = 0; k < kc; ++k) {
                float tm = 0.0f;
                cgltf_accessor_read_float(ch.sampler->input, k, &tm, 1);
                dch.times[k] = tm;
                da.duration = std::max(da.duration, tm);
                size_t out_k = (ch.sampler->interpolation == cgltf_interpolation_type_cubic_spline) ? (k * 3 + 1) : k;
                if (out_k < ch.sampler->output->count) {
                    cgltf_accessor_read_float(ch.sampler->output, out_k, &dch.values[k * comps], comps);
                }
            }
            da.channels.push_back(std::move(dch));
        }
    }

    cgltf_free(gltf);
    build_ozz_rig();

    std::vector<GlbMat4> wm;
    eval_pose(find_animation("idle"), 0.0f, -1, 0.0f, -1.0f, false, nullptr, wm);

    Vec3f bmin{1e9f, 1e9f, 1e9f}, bmax{-1e9f, -1e9f, -1e9f};
    for (size_t ni = 0; ni < nodes_.size(); ++ni) {
        int mi = nodes_[ni].mesh_index;
        if (mi < 0 || mi >= static_cast<int>(meshes_.size())) continue;
        int si = nodes_[ni].skin_index;
        std::vector<GlbMat4> smats;
        if (si >= 0 && si < static_cast<int>(skins_.size())) {
            const auto& sk = skins_[si];
            smats.resize(sk.joints.size());
            for (size_t j = 0; j < sk.joints.size(); ++j) {
                int jn = sk.joints[j];
                smats[j] = (jn >= 0 && jn < static_cast<int>(wm.size())) ? mat4_mul(wm[jn], sk.inv_bind[j]) : mat4_ident();
            }
        }
        for (const auto& pr : meshes_[mi].primitives) {
            bool skinned = (!smats.empty() && !pr.joints.empty());
            for (size_t v = 0; v < pr.positions.size(); ++v) {
                Vec3f p{};
                if (skinned) {
                    for (int k = 0; k < 4; ++k) {
                        float w = pr.weights[v * 4 + k];
                        if (w <= 1e-5f) continue;
                        uint16_t j = pr.joints[v * 4 + k];
                        if (j < smats.size()) {
                            Vec3f tp = xform_point(smats[j], pr.positions[v]);
                            p.x += tp.x * w; p.y += tp.y * w; p.z += tp.z * w;
                        }
                    }
                } else {
                    p = xform_point(wm[ni], pr.positions[v]);
                }
                bmin.x = std::min(bmin.x, p.x); bmin.y = std::min(bmin.y, p.y); bmin.z = std::min(bmin.z, p.z);
                bmax.x = std::max(bmax.x, p.x); bmax.y = std::max(bmax.y, p.y); bmax.z = std::max(bmax.z, p.z);
            }
        }
    }
    norm_scale_ = 1.0f / std::max(bmax.y - bmin.y, 1e-4f);
    base_offset_ = {-(bmin.x + bmax.x) * 0.5f, -bmin.y, -(bmin.z + bmax.z) * 0.5f};
    loaded_ = (total_verts_ > 0);
    return loaded_;
}

void GlbModel::build_ozz_rig() {
    ozz_joints_ = 0;
    ozz_anims_ = 0;
    if (!ozz_ || nodes_.empty()) return;
    ozz_->skeleton.reset();
    ozz_->animations.clear();
    ozz_->ozz_to_node.clear();
    ozz_->node_to_ozz.assign(nodes_.size(), -1);

    // Build children adjacency list for node hierarchy -> ozz::animation::offline::RawSkeleton
    std::vector<std::vector<int>> children(nodes_.size());
    std::vector<int> roots;
    for (size_t i = 0; i < nodes_.size(); ++i) {
        if (nodes_[i].parent >= 0 && nodes_[i].parent < static_cast<int>(nodes_.size())) {
            children[nodes_[i].parent].push_back(static_cast<int>(i));
        } else {
            roots.push_back(static_cast<int>(i));
        }
    }

    ozz::animation::offline::RawSkeleton raw_skel;
    auto fill_joint = [&](auto&& self, int nidx, ozz::animation::offline::RawSkeleton::Joint& j) -> void {
        // Unique stable name tagging node index so joint lookup is O(1) and collision-free
        j.name = ("n" + std::to_string(nidx)).c_str();
        const auto& nd = nodes_[nidx];
        j.transform.translation = ozz::math::Float3(nd.t[0], nd.t[1], nd.t[2]);
        j.transform.rotation = ozz::math::NormalizeSafe(ozz::math::Quaternion(nd.r[0], nd.r[1], nd.r[2], nd.r[3]),
                                                        ozz::math::Quaternion::identity());
        j.transform.scale = ozz::math::Float3(nd.s[0], nd.s[1], nd.s[2]);
        j.children.resize(children[nidx].size());
        for (size_t c = 0; c < children[nidx].size(); ++c) {
            self(self, children[nidx][c], j.children[c]);
        }
    };
    raw_skel.roots.resize(roots.size());
    for (size_t r = 0; r < roots.size(); ++r) {
        fill_joint(fill_joint, roots[r], raw_skel.roots[r]);
    }
    if (!raw_skel.Validate()) return;

    ozz::animation::offline::SkeletonBuilder skel_builder;
    ozz_->skeleton = skel_builder(raw_skel);
    if (!ozz_->skeleton) return;

    const int num_joints = ozz_->skeleton->num_joints();
    const int num_soa = ozz_->skeleton->num_soa_joints();
    ozz_->ozz_to_node.assign(num_joints, -1);
    const auto joint_names = ozz_->skeleton->joint_names();
    for (int oj = 0; oj < num_joints; ++oj) {
        const char* nm = joint_names[oj];
        if (nm && nm[0] == 'n') {
            int nidx = std::atoi(nm + 1);
            if (nidx >= 0 && nidx < static_cast<int>(nodes_.size())) {
                ozz_->ozz_to_node[oj] = nidx;
                ozz_->node_to_ozz[nidx] = oj;
            }
        }
    }
    ozz_->ctx_a.Resize(num_joints);
    ozz_->ctx_b.Resize(num_joints);
    ozz_->locals_a.resize(num_soa);
    ozz_->locals_b.resize(num_soa);
    ozz_->blended.resize(num_soa);
    ozz_joints_ = num_joints;

    // Compile every glTF animation clip into compressed ARM64 NEON SIMD ozz::animation::Animation!
    ozz::animation::offline::AnimationBuilder anim_builder;
    ozz_->animations.resize(animations_.size());
    for (size_t ai = 0; ai < animations_.size(); ++ai) {
        const auto& ga = animations_[ai];
        ozz::animation::offline::RawAnimation raw_anim;
        raw_anim.name = ga.name.c_str();
        raw_anim.duration = std::max(ga.duration, 0.01f);
        raw_anim.tracks.resize(num_joints);
        for (const auto& ch : ga.channels) {
            if (ch.target_node < 0 || ch.target_node >= static_cast<int>(nodes_.size())) continue;
            int oj = ozz_->node_to_ozz[ch.target_node];
            if (oj < 0 || oj >= num_joints) continue;
            auto& trk = raw_anim.tracks[oj];
            for (size_t k = 0; k < ch.times.size(); ++k) {
                float tm = std::clamp(ch.times[k], 0.0f, raw_anim.duration);
                if (ch.path == 0) {
                    trk.translations.push_back({tm, ozz::math::Float3(ch.values[k*3], ch.values[k*3+1], ch.values[k*3+2])});
                } else if (ch.path == 1) {
                    auto q = ozz::math::NormalizeSafe(
                        ozz::math::Quaternion(ch.values[k*4], ch.values[k*4+1], ch.values[k*4+2], ch.values[k*4+3]),
                        ozz::math::Quaternion::identity());
                    trk.rotations.push_back({tm, q});
                } else {
                    trk.scales.push_back({tm, ozz::math::Float3(ch.values[k*3], ch.values[k*3+1], ch.values[k*3+2])});
                }
            }
        }
        // Ensure every track has valid rest-pose fallback keyframes when empty
        for (int oj = 0; oj < num_joints; ++oj) {
            int nidx = ozz_->ozz_to_node[oj];
            if (nidx < 0) continue;
            const auto& nd = nodes_[nidx];
            auto& trk = raw_anim.tracks[oj];
            if (trk.translations.empty()) trk.translations.push_back({0.0f, ozz::math::Float3(nd.t[0], nd.t[1], nd.t[2])});
            if (trk.rotations.empty()) {
                trk.rotations.push_back({0.0f, ozz::math::NormalizeSafe(
                    ozz::math::Quaternion(nd.r[0], nd.r[1], nd.r[2], nd.r[3]), ozz::math::Quaternion::identity())});
            }
            if (trk.scales.empty()) trk.scales.push_back({0.0f, ozz::math::Float3(nd.s[0], nd.s[1], nd.s[2])});
        }
        if (raw_anim.Validate()) {
            ozz_->animations[ai] = anim_builder(raw_anim);
            if (ozz_->animations[ai]) ozz_anims_++;
        }
    }
    synthesize_martial_arts_ozz_clips();
}

void GlbModel::synthesize_martial_arts_ozz_clips() {
    if (!ozz_ || !ozz_->skeleton || ozz_->ozz_to_node.empty()) return;
    const int num_j = ozz_->skeleton->num_joints();
    const int num_soa = ozz_->skeleton->num_soa_joints();

    // 1. Sample Idle frame-0 as the 100% anatomically valid standing reference pose for ALL 68/74 joints!
    std::vector<ozz::math::Float3> base_t(num_j);
    std::vector<ozz::math::Quaternion> base_r(num_j);
    std::vector<ozz::math::Float3> base_s(num_j);
    for (int oj = 0; oj < num_j; ++oj) {
        int nidx = ozz_->ozz_to_node[oj];
        if (nidx >= 0) {
            const auto& nd = nodes_[nidx];
            base_t[oj] = ozz::math::Float3(nd.t[0], nd.t[1], nd.t[2]);
            base_r[oj] = ozz::math::NormalizeSafe(ozz::math::Quaternion(nd.r[0], nd.r[1], nd.r[2], nd.r[3]), ozz::math::Quaternion::identity());
            base_s[oj] = ozz::math::Float3(nd.s[0], nd.s[1], nd.s[2]);
        } else {
            base_t[oj] = ozz::math::Float3::zero();
            base_r[oj] = ozz::math::Quaternion::identity();
            base_s[oj] = ozz::math::Float3::one();
        }
    }
    int idle_idx = find_animation("idle");
    if (idle_idx >= 0 && idle_idx < static_cast<int>(ozz_->animations.size()) && ozz_->animations[idle_idx]) {
        ozz::animation::SamplingJob sj;
        sj.animation = ozz_->animations[idle_idx].get();
        sj.context = &ozz_->ctx_a;
        sj.ratio = 0.0f;
        sj.output = ozz::make_span(ozz_->locals_a);
        if (sj.Run()) {
            for (int si = 0; si < num_soa; ++si) {
                const auto& st = ozz_->locals_a[si];
                float tx[4], ty[4], tz[4], rx[4], ry[4], rz[4], rw[4], sx[4], sy[4], sz[4];
                ozz::math::StorePtrU(st.translation.x, tx); ozz::math::StorePtrU(st.translation.y, ty); ozz::math::StorePtrU(st.translation.z, tz);
                ozz::math::StorePtrU(st.rotation.x, rx);    ozz::math::StorePtrU(st.rotation.y, ry);    ozz::math::StorePtrU(st.rotation.z, rz); ozz::math::StorePtrU(st.rotation.w, rw);
                ozz::math::StorePtrU(st.scale.x, sx);       ozz::math::StorePtrU(st.scale.y, sy);       ozz::math::StorePtrU(st.scale.z, sz);
                for (int lane = 0; lane < 4; ++lane) {
                    int oj = si * 4 + lane;
                    if (oj >= num_j) break;
                    base_t[oj] = ozz::math::Float3(tx[lane], ty[lane], tz[lane]);
                    base_r[oj] = ozz::math::NormalizeSafe(ozz::math::Quaternion(rx[lane], ry[lane], rz[lane], rw[lane]), ozz::math::Quaternion::identity());
                    base_s[oj] = ozz::math::Float3(sx[lane], sy[lane], sz[lane]);
                }
            }
        }
    }

    // Verified Mixamo / Blender full-body martial-arts keyframe descriptor (all angles in degrees!)
    struct MartialKey {
        float u;            // 0..1 normalized timestamp
        float hip_dy;       // vertical pelvis delta (cm on Mixamo: -24 crouch, +40 Shoryuken leap!)
        float hip_dfwd;     // forward pelvis thrust (cm)
        float hip_rx, hip_ry, hip_rz;
        float sp_rx, sp_ry, sp_rz;      // distributed S-curve across Spine/Spine1/Spine2
        float head_rx, head_ry;         // counter-rotation to keep eyes locked on enemy or whiplash recoil
        float rarm_rx, rarm_ry, rarm_rz; // +rx fwd, +ry across chest, -rz raise overhead
        float rfarm_rx, rhand_rx;        // +rfarm_rx bends right elbow inward
        float larm_rx, larm_ry, larm_rz; // -rz raises left arm overhead
        float lfarm_rx;                  // -lfarm_rx bends left elbow inward
        float lhip_rx, lknee_rx;         // -lhip_rx lifts thigh forward, +lknee_rx bends knee back!
        float rhip_rx, rknee_rx;         // -rhip_rx lifts thigh forward, +rknee_rx bends knee back!
    };

    constexpr float kD2R = 3.14159265f / 180.0f;
    const float pos_scale = is_mixamo_ ? 1.0f : 0.0045f; // Mixamo is cm (~100), Blender Robot is tiny (~0.01)
    auto mul_delta = [&](const ozz::math::Quaternion& q0, float rx_deg, float ry_deg, float rz_deg) -> ozz::math::Quaternion {
        float q[4], dq[4], res[4];
        q[0] = q0.x; q[1] = q0.y; q[2] = q0.z; q[3] = q0.w;
        quat_from_euler(rx_deg * kD2R, ry_deg * kD2R, rz_deg * kD2R, dq);
        quat_mul(q, dq, res);
        return ozz::math::NormalizeSafe(ozz::math::Quaternion(res[0], res[1], res[2], res[3]), ozz::math::Quaternion::identity());
    };

    combat_clip_base_ = static_cast<int>(ozz_->animations.size());
    ozz::animation::offline::AnimationBuilder anim_builder;

    auto compile_clip = [&](const char* name, float duration, const std::vector<MartialKey>& keys) {
        ozz::animation::offline::RawAnimation raw;
        raw.name = name;
        raw.duration = duration;
        raw.tracks.resize(num_j);
        for (int oj = 0; oj < num_j; ++oj) {
            raw.tracks[oj].translations.push_back({0.0f, base_t[oj]});
            raw.tracks[oj].rotations.push_back({0.0f, base_r[oj]});
            raw.tracks[oj].scales.push_back({0.0f, base_s[oj]});
        }
        auto clear_rot = [&](int b_node) {
            if (b_node < 0 || b_node >= static_cast<int>(ozz_->node_to_ozz.size())) return;
            int oj = ozz_->node_to_ozz[b_node];
            if (oj >= 0) raw.tracks[oj].rotations.clear();
        };
        auto clear_tr = [&](int b_node) {
            if (b_node < 0 || b_node >= static_cast<int>(ozz_->node_to_ozz.size())) return;
            int oj = ozz_->node_to_ozz[b_node];
            if (oj >= 0) raw.tracks[oj].translations.clear();
        };
        auto push_rot = [&](int b_node, float tm, float rx, float ry, float rz) {
            if (b_node < 0 || b_node >= static_cast<int>(ozz_->node_to_ozz.size())) return;
            int oj = ozz_->node_to_ozz[b_node];
            if (oj >= 0) raw.tracks[oj].rotations.push_back({tm, mul_delta(base_r[oj], rx, ry, rz)});
        };

        clear_tr(b_hips_);
        int active_bones[] = {b_hips_, b_spine_, b_spine1_, b_spine2_, b_neck_, b_head_,
                              b_rshoulder_, b_rarm_, b_rforearm_, b_rhand_,
                              b_lshoulder_, b_larm_, b_lforearm_,
                              b_lupleg_, b_lleg_, b_lfoot_, b_rupleg_, b_rleg_, b_rfoot_};
        for (int b : active_bones) clear_rot(b);

        for (const auto& k : keys) {
            float tm = std::clamp(k.u, 0.0f, 1.0f) * duration;
            if (b_hips_ >= 0) {
                int oj = ozz_->node_to_ozz[b_hips_];
                if (oj >= 0) {
                    ozz::math::Float3 pt = base_t[oj];
                    if (is_mixamo_) {
                        pt.z += k.hip_dy * pos_scale;
                        pt.y += k.hip_dfwd * pos_scale;
                    } else {
                        pt.y += k.hip_dy * pos_scale;
                        pt.z += k.hip_dfwd * pos_scale;
                    }
                    raw.tracks[oj].translations.push_back({tm, pt});
                }
            }
            push_rot(b_hips_,      tm, k.hip_rx, k.hip_ry, k.hip_rz);
            push_rot(b_spine_,     tm, k.sp_rx * 0.34f, k.sp_ry * 0.34f, k.sp_rz * 0.34f);
            push_rot(b_spine1_,    tm, k.sp_rx * 0.36f, k.sp_ry * 0.36f, k.sp_rz * 0.36f);
            push_rot(b_spine2_,    tm, k.sp_rx * 0.30f, k.sp_ry * 0.30f, k.sp_rz * 0.30f);
            push_rot(b_neck_,      tm, k.head_rx * 0.45f, k.head_ry * 0.45f, 0.0f);
            push_rot(b_head_,      tm, k.head_rx * 0.55f, k.head_ry * 0.55f, 0.0f);

            push_rot(b_rshoulder_, tm, k.rarm_rx * 0.14f, k.rarm_ry * 0.22f, k.rarm_rz * 0.16f);
            push_rot(b_rarm_,      tm, k.rarm_rx, k.rarm_ry, k.rarm_rz);
            push_rot(b_rforearm_,  tm, k.rfarm_rx, 0.0f, 0.0f);
            push_rot(b_rhand_,     tm, k.rhand_rx, 0.0f, 0.0f);

            push_rot(b_lshoulder_, tm, k.larm_rx * 0.14f, k.larm_ry * 0.22f, k.larm_rz * 0.16f);
            push_rot(b_larm_,      tm, k.larm_rx, k.larm_ry, k.larm_rz);
            push_rot(b_lforearm_,  tm, k.lfarm_rx, 0.0f, 0.0f);

            push_rot(b_lupleg_,    tm, k.lhip_rx, 0.0f, 4.0f);
            push_rot(b_lleg_,      tm, k.lknee_rx, 0.0f, 0.0f);
            push_rot(b_lfoot_,     tm, -(k.lhip_rx + k.lknee_rx) * 0.35f, 0.0f, 0.0f);
            push_rot(b_rupleg_,    tm, k.rhip_rx, 0.0f, -4.0f);
            push_rot(b_rleg_,      tm, k.rknee_rx, 0.0f, 0.0f);
            push_rot(b_rfoot_,     tm, -(k.rhip_rx + k.rknee_rx) * 0.35f, 0.0f, 0.0f);
        }

        auto built = raw.Validate() ? anim_builder(raw) : ozz::unique_ptr<ozz::animation::Animation>();
        if (built) ozz_anims_++;
        ozz_->animations.push_back(std::move(built));
    };

    // === 0. CombatIdle (1.15s looping) — Low KOF athletic fighting stance with boxer bounce & guard! ===
    compile_clip("CombatIdle", 1.15f, {
        // u,   hY,  hF, hRx, hRy, hRz, spRx, spRy, spRz, hdRx, hdRy,  rAx,  rAy,  rAz, rFAx, rHx,  lAx,  lAy,  lAz, lFAx, lHip, lKne, rHip, rKne
        {0.00f, -11,  2,  6, -18,  0,   14,  -14,  0,   -12,  26,    22,   12,  -12,  32,  -10,  -28,   12,  -24, -58,  -24,   34,   12,   24},
        {0.25f, -14,  3,  8, -16,  0,   17,  -12,  0,   -14,  24,    25,   16,  -15,  38,  -12,  -32,   16,  -28, -64,  -28,   40,   14,   28},
        {0.50f, -10,  2,  5, -19,  0,   12,  -16,  0,   -10,  28,    20,   10,  -10,  28,   -8,  -25,   10,  -20, -54,  -22,   30,   10,   20},
        {0.75f, -13,  3,  7, -17,  0,   16,  -13,  0,   -13,  25,    24,   14,  -14,  35,  -11,  -30,   14,  -26, -62,  -26,   38,   13,   26},
        {1.00f, -11,  2,  6, -18,  0,   14,  -14,  0,   -12,  26,    22,   12,  -12,  32,  -10,  -28,   12,  -24, -58,  -24,   34,   12,   24}
    });

    // === 1. Hit1_CrossSlash (0.34s) — Iaido hip-coil -> explosive waist whip -> overshoot follow-through! ===
    compile_clip("Hit1_CrossSlash", 0.34f, {
        {0.00f, -11,  2,  6, -18,  0,   14,  -14,  0,   -12,  26,    22,   12,  -12,  32,  -10,  -28,   12,  -24, -58,  -24,   34,   12,   24},
        {0.16f, -18, -6, 14, -42, -6,   22,  -36, -6,   -14,  62,   -28,  -42,  -18,  65,  -25,  -45,   22,  -36, -75,  -36,   52,   22,   34},
        {0.26f, -13, 18, 12,  26,  8,   20,   42,  8,   -16, -54,    58,   48,  -48,  18,   28,   24,  -24,  -14, -35,  -42,   48,   34,   18},
        {0.38f, -12, 24, 10,  46, 10,   18,   64, 10,   -15, -82,    68,   74,  -42,  12,   38,   42,  -36,  -10, -28,  -44,   46,   38,   16},
        {0.58f, -14, 20, 12,  52,  8,   22,   70,  8,   -16, -86,    62,   80,  -35,  22,   32,   48,  -40,  -12, -32,  -40,   44,   34,   20},
        {0.82f, -12,  8,  8,   6,  2,   16,   10,  2,   -13, -10,    34,   28,  -20,  34,    4,   -8,   -4,  -20, -48,  -30,   38,   20,   24},
        {1.00f, -11,  2,  6, -18,  0,   14,  -14,  0,   -12,  26,    22,   12,  -12,  32,  -10,  -28,   12,  -24, -58,  -24,   34,   12,   24}
    });

    // === 2. Hit2_ReverseBackhand (0.36s) — Deep diagonal lunge -> violent reverse upward cleave! ===
    compile_clip("Hit2_ReverseBackhand", 0.36f, {
        {0.00f, -14, 12, 10,  38,  6,   18,   48,  6,   -14, -68,    52,   64,  -32,  28,   24,   32,  -28,  -16, -38,  -38,   46,   30,   20},
        {0.18f, -22,  8, 18,  52, 10,   28,   62, 12,   -20, -82,    42,   78,   12,  55,   15,   38,  -32,  -12, -45,  -46,   62,   28,   36},
        {0.28f, -10, 24,  6, -18, -8,    6,  -34, -8,    -6,  42,    26,  -38,  -95,  14,  -32,  -34,   24,  -32, -62,  -20,   24,  -38,   42},
        {0.42f,  -6, 26,  2, -44,-12,   -8,  -56,-12,     6,  72,   -18,  -62, -124,  10,  -40,  -48,   34,  -38, -70,   18,   18,  -46,   46},
        {0.64f,  -9, 20,  4, -48,-10,   -4,  -58,-10,     4,  74,   -22,  -66, -118,  18,  -34,  -44,   30,  -34, -66,   16,   22,  -42,   44},
        {0.84f, -12,  8,  6, -26, -3,   10,  -26, -3,    -8,  40,     8,  -14,  -48,  28,  -16,  -34,   18,  -28, -60,  -10,   30,  -10,   32},
        {1.00f, -11,  2,  6, -18,  0,   14,  -14,  0,   -12,  26,    22,   12,  -12,  32,  -10,  -28,   12,  -24, -58,  -24,   34,   12,   24}
    });

    // === 3. Hit3_ShoryukenUppercut (0.44s) — ICONIC KOF/SF DRAGON UPPERCUT LAUNCHER! (Deep crouch -> +40cm knee-drive skyward punch!) ===
    compile_clip("Hit3_ShoryukenUppercut", 0.44f, {
        {0.00f, -12,  4,  8, -18,  0,   16,  -16,  0,   -12,  28,    22,   14,  -12,  36,  -10,  -28,   12,  -24, -58,  -26,   36,   14,   26},
        {0.16f, -27, -4, 24, -46, -8,   36,  -44, -8,   -28,  68,    48,   28,   18,  72,   15,  -42,   26,  -22, -88,  -52,   78,  -24,   64},
        {0.26f,  16, 16, -6,  14,  4,  -12,   28,  6,    10, -30,    56,   12, -118,  28,  -22,   24,  -18,  -18, -72,   14,   12,  -68,   92},
        {0.40f,  38, 22,-14,  38,  8,  -22,   54, 10,    18, -62,    24,  -12, -152,  12,  -36,   36,  -28,  -12, -64,   20,   10,  -78,  104},
        {0.60f,  34, 20,-12,  42,  6,  -18,   58,  8,    14, -66,    18,  -14, -148,  18,  -32,   32,  -24,  -14, -62,   16,   14,  -72,   96},
        {0.80f, -16, 10, 14,  12,  2,   20,   14,  2,   -16, -18,    22,   12,  -48,  42,  -12,  -18,    4,  -22, -62,  -34,   54,  -26,   52},
        {1.00f, -11,  2,  6, -18,  0,   14,  -14,  0,   -12,  26,    22,   12,  -12,  32,  -10,  -28,   12,  -24, -58,  -24,   34,   12,   24}
    });

    // === 4. Hit4_EarthBreakerSlam (0.50s) — Vault hop (+44cm) with BOTH ARMS OVERHEAD -> Violent knee-drop concrete smash! ===
    compile_clip("Hit4_EarthBreakerSlam", 0.50f, {
        {0.00f, -12,  2,  8, -16,  0,   14,  -14,  0,   -12,  24,    20,   12,  -14,  32,  -10,  -26,   12,  -24, -56,  -24,   34,   12,   24},
        {0.14f,  26,  6,-12,  -6,  0,  -22,  -10,  0,    16,  12,    18,   12, -126,  42,  -28,  -18,   -8, -118, -48,  -48,   74,  -44,   72},
        {0.24f,  44, 14,-18,   0,  0,  -32,   -4,  0,    24,   4,   -14,    8, -158,  34,  -40,   12,   -6, -148, -42,  -58,   88,  -52,   84},
        {0.33f, -24, 28, 28,  18,  4,   48,   28,  4,   -32, -32,    68,   26,  -14,  18,   46,  -48,   18,  -18, -28,  -56,   78,   38,   68},
        {0.46f, -27, 30, 32,  22,  5,   54,   32,  5,   -36, -36,    74,   30,    2,  22,   52,  -54,   20,  -14, -24,  -58,   84,   42,   74},
        {0.68f, -24, 26, 28,  18,  4,   46,   26,  4,   -32, -30,    66,   24,   -6,  28,   42,  -48,   16,  -18, -32,  -52,   76,   36,   66},
        {0.86f, -15, 10, 12,  -4,  0,   22,   -2,  0,   -18,   6,    36,   16,  -14,  34,    6,  -34,   14,  -22, -48,  -32,   48,   20,   38},
        {1.00f, -11,  2,  6, -18,  0,   14,  -14,  0,   -12,  26,    22,   12,  -12,  32,  -10,  -28,   12,  -24, -58,  -24,   34,   12,   24}
    });

    // === 5. AirJuggleSlash (0.28s) — Mid-air tucked-knee whip slash! ===
    compile_clip("AirJuggleSlash", 0.28f, {
        {0.00f,   8,  0, 10, -45,  0,   14,  -36,  0,   -10,  62,   -24,  -42,  -46,  52,  -20,  -38,   20,  -42, -72,  -56,   82,  -42,   74},
        {0.30f,  14, 12, 12,  38,  8,   18,   54,  8,   -12, -68,    64,   68,  -56,  14,   34,   36,  -28,  -26, -34,  -48,   72,  -54,   84},
        {0.65f,  10,  8, 10,  50,  6,   16,   62,  6,   -12, -74,    58,   74,  -44,  22,   28,   42,  -32,  -24, -38,  -46,   70,  -50,   78},
        {1.00f,   4,  0,  8, -14,  0,   12,  -12,  0,   -10,  20,    20,   12,  -22,  36,   -8,  -26,   12,  -28, -58,  -40,   64,  -34,   58}
    });

    // === 6. ParryBrace (0.28s) — Wide braced deflection stance, blade vertical across chest! ===
    compile_clip("ParryBrace", 0.28f, {
        {0.00f, -15, -2, 10, -28,  0,   16,  -24,  0,   -14,  42,    42,   42,  -64,  78,  -35,  -42,   34,  -46, -86,  -36,   52,   22,   36},
        {0.25f, -19, -8, 14, -38, -4,   20,  -34, -4,   -16,  56,    54,   56,  -78,  92,  -42,  -52,   44,  -58, -98,  -42,   60,   28,   44},
        {0.65f, -17, -5, 12, -32, -2,   18,  -28, -2,   -15,  48,    48,   48,  -70,  84,  -38,  -46,   38,  -52, -90,  -38,   56,   25,   40},
        {1.00f, -11,  2,  6, -18,  0,   14,  -14,  0,   -12,  26,    22,   12,  -12,  32,  -10,  -28,   12,  -24, -58,  -24,   34,   12,   24}
    });

    // === 7. DashBurst (0.24s) — Low aerodynamic cyber-ninja lunge! ===
    compile_clip("DashBurst", 0.24f, {
        {0.00f, -18, 16, 26,  10,  0,   38,   14,  0,   -34, -18,   -42,  -18,  -14,  28,  -20,   42,   14,  -18, -32,  -54,   64,   44,   36},
        {0.50f, -20, 22, 30,  14,  0,   42,   18,  0,   -38, -22,   -52,  -22,  -10,  22,  -24,   48,   18,  -14, -26,  -58,   70,   48,   40},
        {1.00f, -14,  8, 14,  -6,  0,   22,   -4,  0,   -20,   8,    -8,    0,  -14,  30,  -12,    4,   12,  -22, -46,  -34,   44,   24,   28}
    });

    // === 8. Recoil_Gut (0.42s) — VICTIM VISCERAL CHEST/GUT JACKKNIFE IMPACT! ===
    compile_clip("Recoil_Gut", 0.42f, {
        {0.00f, -12,-14, 16, -24, -6,   46,  -28, -8,    28,  20,   -34,  -26,  -52,  32,   10,   32,   24,  -56, -34,  -28,   52,   18,   46},
        {0.18f, -18,-22, 22, -32,-10,   58,  -36,-10,   -38,  28,   -48,  -38,  -68,  22,   18,   44,   36,  -72, -26,  -36,   64,   24,   58},
        {0.46f, -16,-16, 16, -24, -6,   42,  -26, -6,   -26,  22,   -32,  -24,  -46,  34,   12,   28,   22,  -48, -38,  -30,   52,   20,   46},
        {0.78f, -13, -6, 10, -14, -2,   24,  -14, -2,   -14,  14,     4,    2,  -22,  36,   -4,   -8,   12,  -28, -50,  -24,   38,   14,   30},
        {1.00f, -11,  0,  6, -16,  0,   14,  -14,  0,   -12,  22,    20,   10,  -12,  32,  -10,  -26,   12,  -24, -56,  -22,   32,   12,   24}
    });

    // === 9. Recoil_Uppercut (0.55s) — VICTIM CHIN-SNAPPED SKYWARD + ARMS FLUNG WIDE IN MID-AIR! ===
    compile_clip("Recoil_Uppercut", 0.55f, {
        {0.00f,   4,-12,-16,  14,  6,  -36,   20,  6,   -58, -18,   -48,  -34, -108,  18,  -20,   44,   32, -112, -22,  -38,   58,  -22,   48},
        {0.22f,  12,-18,-24,  22, 10,  -48,   28, 10,   -72, -26,   -62,  -42, -128,  14,  -28,   58,   40, -132, -18,  -52,   82,  -36,   72},
        {0.60f,  10,-14,-20,  18,  8,  -42,   22,  8,   -64, -20,   -54,  -36, -118,  20,  -24,   50,   34, -122, -24,  -46,   74,  -32,   66},
        {1.00f,   2, -6,-10,  10,  4,  -22,   12,  4,   -34, -10,   -24,  -16,  -72,  28,  -12,   22,   16,  -74, -36,  -34,   56,  -20,   46}
    });

    // === 10. Recoil_SlamBounce (0.60s) — VICTIM SLAMMED FLAT INTO CONCRETE + BOUNCED BACK UP! ===
    compile_clip("Recoil_SlamBounce", 0.60f, {
        {0.00f, -26, -8,-28,   0,  0,  -44,    0,  0,   -48,   0,   -52,  -48,  -95,  14,   -8,   52,   48,  -95, -14,   12,   22,   14,   24},
        {0.26f,  -8,-14,-18,  14,  6,  -26,   16,  6,   -38, -12,   -42,  -36, -112,  24,  -14,   42,   36, -112, -24,  -44,   72,  -36,   64},
        {0.62f, -18, -6, 18,  -8,  0,   32,   -8,  0,   -24,  10,    12,    6,  -32,  46,    6,  -16,    8,  -36, -48,  -42,   68,   22,   54},
        {1.00f, -11,  0,  6, -16,  0,   14,  -14,  0,   -12,  22,    20,   10,  -12,  32,  -10,  -26,   12,  -24, -56,  -22,   32,   12,   24}
    });

    // === 11. EnemyHeavyStrike (0.58s) — Clear telegraphed windup -> stepping heavy cleave! ===
    compile_clip("EnemyHeavyStrike", 0.58f, {
        {0.00f, -10,  0,  6, -16,  0,   12,  -14,  0,   -10,  22,    18,   10,  -16,  34,  -10,  -24,   12,  -24, -54,  -22,   32,   12,   22},
        {0.35f, -16, -8, -8, -42, -6,  -18,  -46, -6,    16,  62,   -26,  -24, -138,  46,  -34,  -36,   24,  -48, -74,  -34,   48,   22,   34},
        {0.58f, -18, -6,-10, -48, -8,  -22,  -52, -8,    18,  68,   -32,  -28, -148,  42,  -38,  -40,   28,  -52, -78,  -38,   54,   24,   38},
        {0.72f, -16, 22, 22,  44,  8,   38,   54,  8,   -24, -68,    72,   54,  -16,  14,   44,   38,  -32,  -14, -32,  -48,   58,   36,   28},
        {1.00f, -11,  2,  6, -18,  0,   14,  -14,  0,   -12,  26,    22,   12,  -12,  32,  -10,  -28,   12,  -24, -58,  -24,   34,   12,   24}
    });
}

int GlbModel::find_animation(const char* name_substr) const {
    for (size_t i = 0; i < animations_.size(); ++i) {
        if (icontains(animations_[i].name, name_substr)) return static_cast<int>(i);
    }
    return animations_.empty() ? -1 : 0;
}

int GlbModel::combat_clip_index(CombatClip clip) const {
    if (combat_clip_base_ < 0 || !ozz_) return find_animation("idle");
    int idx = combat_clip_base_ + static_cast<int>(clip);
    if (idx >= 0 && idx < static_cast<int>(ozz_->animations.size()) && ozz_->animations[idx]) return idx;
    return find_animation("idle");
}

float GlbModel::clip_duration(int anim_idx) const {
    if (ozz_ && anim_idx >= 0 && anim_idx < static_cast<int>(ozz_->animations.size()) && ozz_->animations[anim_idx]) {
        return std::max(ozz_->animations[anim_idx]->duration(), 0.01f);
    }
    if (anim_idx >= 0 && anim_idx < static_cast<int>(animations_.size())) {
        return std::max(animations_[anim_idx].duration, 0.01f);
    }
    return 1.0f;
}

void GlbModel::eval_pose(int anim_idx, float time_sec, int blend_anim_idx, float blend_weight,
                         float blend_time_sec, bool clamp_primary,
                         const GlbCombatPose* combat_pose,
                         std::vector<GlbMat4>& world_mats) const {
    (void)combat_pose;
    const size_t n = nodes_.size();
    struct TRS { float t[3]; float r[4]; float s[3]; bool animated; };
    std::vector<TRS> trs(n);
    for (size_t i = 0; i < n; ++i) {
        std::memcpy(trs[i].t, nodes_[i].t, sizeof(float) * 3);
        std::memcpy(trs[i].r, nodes_[i].r, sizeof(float) * 4);
        std::memcpy(trs[i].s, nodes_[i].s, sizeof(float) * 3);
        trs[i].animated = false;
    }

    // === Official ozz-animation (ARM64 NEON SIMD) SamplingJob + BlendingJob ===
    bool evaluated_ozz = false;
    if (ozz_ && ozz_->skeleton && anim_idx >= 0 && anim_idx < static_cast<int>(ozz_->animations.size()) && ozz_->animations[anim_idx]) {
        const auto* anim_a = ozz_->animations[anim_idx].get();
        float dur_a = std::max(anim_a->duration(), 1e-4f);
        float ratio_a = clamp_primary
            ? std::clamp(time_sec / dur_a, 0.0f, 1.0f)
            : (std::fmod(std::max(0.0f, time_sec), dur_a) / dur_a);

        ozz::animation::SamplingJob job_a;
        job_a.animation = anim_a;
        job_a.context = &ozz_->ctx_a;
        job_a.ratio = ratio_a;
        job_a.output = ozz::make_span(ozz_->locals_a);
        if (job_a.Run()) {
            const std::vector<ozz::math::SoaTransform>* final_locals = &ozz_->locals_a;

            // Smooth cross-fade blend via ozz::animation::BlendingJob between ANY two clips (Idle<->Run, Strike<->Idle, Recoil<->Stance)!
            if (blend_weight > 0.01f && blend_anim_idx >= 0 && blend_anim_idx != anim_idx &&
                blend_anim_idx < static_cast<int>(ozz_->animations.size()) && ozz_->animations[blend_anim_idx]) {
                const auto* anim_b = ozz_->animations[blend_anim_idx].get();
                float dur_b = std::max(anim_b->duration(), 1e-4f);
                float tb = (blend_time_sec >= 0.0f) ? blend_time_sec : time_sec;
                float ratio_b = (blend_anim_idx >= combat_clip_base_ && blend_anim_idx != combat_clip_base_)
                    ? std::clamp(tb / dur_b, 0.0f, 1.0f)
                    : (std::fmod(std::max(0.0f, tb), dur_b) / dur_b);

                ozz::animation::SamplingJob job_b;
                job_b.animation = anim_b;
                job_b.context = &ozz_->ctx_b;
                job_b.ratio = ratio_b;
                job_b.output = ozz::make_span(ozz_->locals_b);
                if (job_b.Run()) {
                    float wb = std::clamp(blend_weight, 0.0f, 1.0f);
                    ozz::animation::BlendingJob::Layer layers[2];
                    layers[0].transform = ozz::make_span(ozz_->locals_a);
                    layers[0].weight = 1.0f - wb;
                    layers[1].transform = ozz::make_span(ozz_->locals_b);
                    layers[1].weight = wb;

                    ozz::animation::BlendingJob blend_job;
                    blend_job.threshold = 0.05f;
                    blend_job.layers = ozz::make_span(layers);
                    blend_job.rest_pose = ozz_->skeleton->joint_rest_poses();
                    blend_job.output = ozz::make_span(ozz_->blended);
                    if (blend_job.Run()) {
                        final_locals = &ozz_->blended;
                    }
                }
            }

            // Unpack SIMD SoA transforms into node TRS array
            const int num_j = ozz_->skeleton->num_joints();
            const int num_soa = static_cast<int>(final_locals->size());
            for (int si = 0; si < num_soa; ++si) {
                const auto& st = (*final_locals)[si];
                float tx[4], ty[4], tz[4], rx[4], ry[4], rz[4], rw[4], sx[4], sy[4], sz[4];
                ozz::math::StorePtrU(st.translation.x, tx);
                ozz::math::StorePtrU(st.translation.y, ty);
                ozz::math::StorePtrU(st.translation.z, tz);
                ozz::math::StorePtrU(st.rotation.x, rx);
                ozz::math::StorePtrU(st.rotation.y, ry);
                ozz::math::StorePtrU(st.rotation.z, rz);
                ozz::math::StorePtrU(st.rotation.w, rw);
                ozz::math::StorePtrU(st.scale.x, sx);
                ozz::math::StorePtrU(st.scale.y, sy);
                ozz::math::StorePtrU(st.scale.z, sz);
                for (int lane = 0; lane < 4; ++lane) {
                    int oj = si * 4 + lane;
                    if (oj >= num_j) break;
                    int nidx = ozz_->ozz_to_node[oj];
                    if (nidx < 0 || nidx >= static_cast<int>(n)) continue;
                    trs[nidx].t[0] = tx[lane]; trs[nidx].t[1] = ty[lane]; trs[nidx].t[2] = tz[lane];
                    trs[nidx].r[0] = rx[lane]; trs[nidx].r[1] = ry[lane]; trs[nidx].r[2] = rz[lane]; trs[nidx].r[3] = rw[lane];
                    trs[nidx].s[0] = sx[lane]; trs[nidx].s[1] = sy[lane]; trs[nidx].s[2] = sz[lane];
                    trs[nidx].animated = true;
                }
            }
            evaluated_ozz = true;
        }
    }

    if (!evaluated_ozz && anim_idx >= 0 && anim_idx < static_cast<int>(animations_.size())) {
        const auto& anim = animations_[anim_idx];
        float t = (anim.duration > 1e-4f) ? std::fmod(std::max(0.0f, time_sec), anim.duration) : 0.0f;
        for (const auto& ch : anim.channels) {
            if (ch.target_node < 0 || ch.target_node >= static_cast<int>(n) || ch.times.empty()) continue;
            auto& dst = trs[ch.target_node];
            dst.animated = true;
            size_t kc = ch.times.size();
            size_t k0 = 0, k1 = 0;
            float alpha = 0.0f;
            if (kc == 1 || t <= ch.times[0]) {
                k0 = k1 = 0;
            } else if (t >= ch.times[kc - 1]) {
                k0 = k1 = kc - 1;
            } else {
                auto it = std::upper_bound(ch.times.begin(), ch.times.end(), t);
                k1 = static_cast<size_t>(it - ch.times.begin());
                k0 = k1 - 1;
                float span = std::max(ch.times[k1] - ch.times[k0], 1e-6f);
                alpha = std::clamp((t - ch.times[k0]) / span, 0.0f, 1.0f);
            }
            if (ch.path == 0) {
                for (int c = 0; c < 3; ++c)
                    dst.t[c] = ch.values[k0 * 3 + c] + (ch.values[k1 * 3 + c] - ch.values[k0 * 3 + c]) * alpha;
            } else if (ch.path == 1) {
                slerp_quat(&ch.values[k0 * 4], &ch.values[k1 * 4], alpha, dst.r);
            } else {
                for (int c = 0; c < 3; ++c)
                    dst.s[c] = ch.values[k0 * 3 + c] + (ch.values[k1 * 3 + c] - ch.values[k0 * 3 + c]) * alpha;
            }
        }
    }

    world_mats.resize(n);
    for (int idx : topo_order_) {
        GlbMat4 loc = (nodes_[idx].has_matrix && !trs[idx].animated)
            ? nodes_[idx].rest_matrix
            : mat4_from_trs(trs[idx].t, trs[idx].r, trs[idx].s);
        int par = nodes_[idx].parent;
        world_mats[idx] = (par >= 0) ? mat4_mul(world_mats[par], loc) : loc;
    }
}

void GlbModel::emit_animated(std::vector<Vertex3D>& out_v, std::vector<uint32_t>& out_i,
                             int anim_idx, float time_sec,
                             Vec3f world_pos, float target_height, float yaw_rad,
                             float squash_y, const GlbStyleOverride& style,
                             const GlbCombatPose* combat_pose,
                             GlbSocketOut* out_socket,
                             int blend_anim_idx, float blend_weight,
                             float blend_time_sec, bool clamp_primary) const {
    if (!loaded_) return;
    std::vector<GlbMat4> wm;
    eval_pose(anim_idx, time_sec, blend_anim_idx, blend_weight, blend_time_sec, clamp_primary, combat_pose, wm);

    const float sc = norm_scale_ * target_height;
    const float sc_y = sc * squash_y;
    const float sc_xz = sc / std::sqrt(std::max(squash_y, 0.65f));
    const float cy = std::cos(yaw_rad), sy = std::sin(yaw_rad);
    const float shake_x = combat_pose ? combat_pose->hit_shake_x : 0.0f;
    const float bpitch = combat_pose ? combat_pose->body_pitch : 0.0f;
    const float facing = combat_pose ? combat_pose->facing : 1.0f;
    const bool has_pitch = (std::fabs(bpitch) > 0.005f);
    const float cp = has_pitch ? std::cos(bpitch) : 1.0f;
    const float sp = has_pitch ? std::sin(bpitch) : 0.0f;
    const float pivot_y = target_height * 0.46f;

    auto to_world_pt = [&](Vec3f lp) -> Vec3f {
        float nx = (lp.x + base_offset_.x) * sc_xz;
        float ny = (lp.y + base_offset_.y) * sc_y;
        float nz = (lp.z + base_offset_.z) * sc_xz;
        float wx = nx * cy + nz * sy;
        float wy = ny;
        float wz = -nx * sy + nz * cy;
        if (has_pitch) {
            // Pitch backward/forward in side-view XY plane (for air juggle tumble & knockdown!)
            float rx = wx * facing;
            float ry = wy - pivot_y;
            float prx = rx * cp - ry * sp;
            float pry = rx * sp + ry * cp;
            wx = prx * facing;
            wy = std::max(0.06f, pry + pivot_y);
        }
        return {world_pos.x + shake_x + wx, world_pos.y + wy, world_pos.z + wz};
    };

    auto to_world_dir = [&](Vec3f ln) -> Vec3f {
        float wx = ln.x * cy + ln.z * sy;
        float wy = ln.y;
        float wz = -ln.x * sy + ln.z * cy;
        if (has_pitch) {
            float rx = wx * facing;
            float ry = wy;
            wx = (rx * cp - ry * sp) * facing;
            wy = rx * sp + ry * cp;
        }
        return {wx, wy, wz};
    };

    // Export exact world-space right/left hand sockets, chest impact center, & neck scarf anchor!
    if (out_socket) {
        out_socket->valid = false;
        if (b_rhand_ >= 0 && b_rhand_ < static_cast<int>(wm.size())) {
            Vec3f hp = to_world_pt(xform_point(wm[b_rhand_], {0, 0, 0}));
            out_socket->hand_pos = hp;
            Vec3f dir{facing, 0.15f, 0.0f};
            if (b_rforearm_ >= 0 && b_rforearm_ < static_cast<int>(wm.size())) {
                Vec3f ep = to_world_pt(xform_point(wm[b_rforearm_], {0, 0, 0}));
                Vec3f fa{hp.x - ep.x, hp.y - ep.y, hp.z - ep.z};
                float fl = std::sqrt(fa.x*fa.x + fa.y*fa.y + fa.z*fa.z);
                if (fl > 1e-4f) dir = {fa.x / fl, fa.y / fl, fa.z / fl};
            }
            out_socket->blade_dir = dir;
            out_socket->valid = true;
        }
        if (b_lhand_ >= 0 && b_lhand_ < static_cast<int>(wm.size())) {
            out_socket->lhand_pos = to_world_pt(xform_point(wm[b_lhand_], {0, 0, 0}));
        } else {
            out_socket->lhand_pos = {world_pos.x - facing * 0.2f, world_pos.y + target_height * 0.58f, world_pos.z};
        }
        if (b_neck_ >= 0 && b_neck_ < static_cast<int>(wm.size())) {
            out_socket->neck_pos = to_world_pt(xform_point(wm[b_neck_], {0, 0, 0}));
        } else {
            out_socket->neck_pos = {world_pos.x, world_pos.y + target_height * 0.78f, world_pos.z};
        }
        int cb = (b_spine2_ >= 0) ? b_spine2_ : b_spine1_;
        if (cb >= 0 && cb < static_cast<int>(wm.size())) {
            out_socket->chest_pos = to_world_pt(xform_point(wm[cb], {0, 0, 0}));
        } else {
            out_socket->chest_pos = {world_pos.x, world_pos.y + target_height * 0.56f, world_pos.z};
        }
    }

    for (size_t ni = 0; ni < nodes_.size(); ++ni) {
        int mi = nodes_[ni].mesh_index;
        if (mi < 0 || mi >= static_cast<int>(meshes_.size())) continue;
        int si = nodes_[ni].skin_index;
        std::vector<GlbMat4> smats;
        if (si >= 0 && si < static_cast<int>(skins_.size())) {
            const auto& sk = skins_[si];
            smats.resize(sk.joints.size());
            for (size_t j = 0; j < sk.joints.size(); ++j) {
                int jn = sk.joints[j];
                smats[j] = (jn >= 0 && jn < static_cast<int>(wm.size())) ? mat4_mul(wm[jn], sk.inv_bind[j]) : mat4_ident();
            }
        }

        for (const auto& pr : meshes_[mi].primitives) {
            bool skinned = (!smats.empty() && !pr.joints.empty());
            float cr = pr.base_color[0], cg = pr.base_color[1], cb = pr.base_color[2];
            float rough = pr.roughness;
            float er = pr.emissive[0], eg = pr.emissive[1], eb = pr.emissive[2];
            if (style.enabled) {
                if (pr.is_visor) {
                    cr = style.accent_r; cg = style.accent_g; cb = style.accent_b;
                    rough = 0.08f;
                    er = style.visor_em_r; eg = style.visor_em_g; eb = style.visor_em_b;
                } else if (pr.is_accent) {
                    cr = style.accent_r * 0.75f; cg = style.accent_g * 0.75f; cb = style.accent_b * 0.75f;
                    rough = std::min(rough, style.roughness_cap);
                } else {
                    cr = cr * style.tint_r; cg = cg * style.tint_g; cb = cb * style.tint_b;
                    rough = std::min(rough, style.roughness_cap);
                }
                if (style.hit_flash > 0.05f) {
                    float h = std::min(1.0f, style.hit_flash);
                    cr += (1.0f - cr) * h; cg += (1.0f - cg) * h; cb += (1.0f - cb) * h;
                    er += h * 1.15f; eg += h * 1.15f; eb += h * 1.15f;
                }
                if (style.telegraph > 0.05f) {
                    er += style.telegraph * 2.1f;
                    eg += style.telegraph * 0.25f;
                    eb += style.telegraph * 0.65f;
                }
            }
            const float mat_type = (style.enabled && style.metallic_floor > 0.5f) ? 2.0f : 4.0f;

            uint32_t base_v = static_cast<uint32_t>(out_v.size());
            const size_t vc = pr.positions.size();
            out_v.resize(base_v + vc);

            for (size_t v = 0; v < vc; ++v) {
                Vec3f lp{}, ln{};
                if (skinned) {
                    for (int k = 0; k < 4; ++k) {
                        float w = pr.weights[v * 4 + k];
                        if (w <= 1e-5f) continue;
                        uint16_t j = pr.joints[v * 4 + k];
                        if (j < smats.size()) {
                            const auto& M = smats[j];
                            Vec3f tp = xform_point(M, pr.positions[v]);
                            Vec3f tn = xform_dir(M, pr.normals[v]);
                            lp.x += tp.x * w; lp.y += tp.y * w; lp.z += tp.z * w;
                            ln.x += tn.x * w; ln.y += tn.y * w; ln.z += tn.z * w;
                        }
                    }
                    float nl = std::sqrt(ln.x * ln.x + ln.y * ln.y + ln.z * ln.z);
                    if (nl > 1e-5f) { ln.x /= nl; ln.y /= nl; ln.z /= nl; } else ln = {0, 1, 0};
                } else {
                    lp = xform_point(wm[ni], pr.positions[v]);
                    ln = xform_dir(wm[ni], pr.normals[v]);
                }

                Vec3f wp = to_world_pt(lp);
                Vec3f wn = to_world_dir(ln);
                Vertex3D& ov = out_v[base_v + v];
                ov.pos[0] = wp.x; ov.pos[1] = wp.y; ov.pos[2] = wp.z;
                ov.normal[0] = wn.x; ov.normal[1] = wn.y; ov.normal[2] = wn.z;
                ov.uv[0] = pr.uvs[v * 2 + 0]; ov.uv[1] = pr.uvs[v * 2 + 1];
                ov.color[0] = cr; ov.color[1] = cg; ov.color[2] = cb; ov.color[3] = rough;
                ov.emission[0] = er; ov.emission[1] = eg; ov.emission[2] = eb; ov.emission[3] = mat_type;
            }

            size_t base_i = out_i.size();
            out_i.resize(base_i + pr.indices.size());
            for (size_t k = 0; k < pr.indices.size(); ++k) out_i[base_i + k] = base_v + pr.indices[k];
        }
    }
}

void GlbModel::emit_rigid_quat(std::vector<Vertex3D>& out_v, std::vector<uint32_t>& out_i,
                               Vec3f world_pos, Quatf rot, Vec3f scale,
                               const GlbStyleOverride& style) const {
    if (!loaded_) return;
    std::vector<GlbMat4> wm;
    eval_pose(-1, 0.0f, -1, 0.0f, -1.0f, false, nullptr, wm);

    for (size_t ni = 0; ni < nodes_.size(); ++ni) {
        int mi = nodes_[ni].mesh_index;
        if (mi < 0 || mi >= static_cast<int>(meshes_.size())) continue;
        for (const auto& pr : meshes_[mi].primitives) {
            uint32_t base_v = static_cast<uint32_t>(out_v.size());
            const size_t vc = pr.positions.size();
            out_v.resize(base_v + vc);
            for (size_t v = 0; v < vc; ++v) {
                Vec3f lp = xform_point(wm[ni], pr.positions[v]);
                Vec3f ln = xform_dir(wm[ni], pr.normals[v]);
                Vec3f sp{lp.x * scale.x, lp.y * scale.y, lp.z * scale.z};
                Vec3f rp = quat_rotate(rot, sp);
                Vec3f rn = quat_rotate(rot, ln);
                Vertex3D& ov = out_v[base_v + v];
                ov.pos[0] = world_pos.x + rp.x; ov.pos[1] = world_pos.y + rp.y; ov.pos[2] = world_pos.z + rp.z;
                ov.normal[0] = rn.x; ov.normal[1] = rn.y; ov.normal[2] = rn.z;
                ov.uv[0] = pr.uvs[v * 2 + 0]; ov.uv[1] = pr.uvs[v * 2 + 1];
                ov.color[0] = pr.base_color[0] * (style.enabled ? style.tint_r : 1.0f);
                ov.color[1] = pr.base_color[1] * (style.enabled ? style.tint_g : 1.0f);
                ov.color[2] = pr.base_color[2] * (style.enabled ? style.tint_b : 1.0f);
                ov.color[3] = pr.roughness;
                ov.emission[0] = pr.emissive[0]; ov.emission[1] = pr.emissive[1]; ov.emission[2] = pr.emissive[2];
                ov.emission[3] = (pr.metallic > 0.5f) ? 2.0f : 3.0f;
            }
            size_t base_i = out_i.size();
            out_i.resize(base_i + pr.indices.size());
            for (size_t k = 0; k < pr.indices.size(); ++k) out_i[base_i + k] = base_v + pr.indices[k];
        }
    }
}

} // namespace adrenoforge
