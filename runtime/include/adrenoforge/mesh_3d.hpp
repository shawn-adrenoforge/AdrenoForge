#pragma once

#include "adrenoforge/physics_3d.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace adrenoforge {

struct Vertex3D {
    float pos[3];
    float normal[3];
    float uv[2];
    float color[4];    // rgb = albedo, a = roughness
    float emission[4]; // rgb = emissive HDR, a = matType (0=wet dock, 1=water, 2=metallic armor, 3=wood/crate, 4=arch/neon, 5=volumetric)
};

namespace mesh3d {

inline Vec3f rot_xyz(Vec3f v, float rx, float ry, float rz) {
    if (rx != 0.0f) {
        float c = std::cos(rx), s = std::sin(rx);
        v = {v.x, v.y * c - v.z * s, v.y * s + v.z * c};
    }
    if (rz != 0.0f) {
        float c = std::cos(rz), s = std::sin(rz);
        v = {v.x * c - v.y * s, v.x * s + v.y * c, v.z};
    }
    if (ry != 0.0f) {
        float c = std::cos(ry), s = std::sin(ry);
        v = {v.x * c + v.z * s, v.y, -v.x * s + v.z * c};
    }
    return v;
}

inline void push_obox(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                      Vec3f center, Vec3f hs, Vec3f rot, Vec4f col_rough, Vec4f em_mat) {
    struct Face { Vec3f n; Vec3f v[4]; };
    const Face faces[6] = {
        {{0, 1, 0},  {{-hs.x, hs.y, hs.z}, {hs.x, hs.y, hs.z}, {hs.x, hs.y, -hs.z}, {-hs.x, hs.y, -hs.z}}},
        {{0, 0, 1},  {{-hs.x, -hs.y, hs.z}, {hs.x, -hs.y, hs.z}, {hs.x, hs.y, hs.z}, {-hs.x, hs.y, hs.z}}},
        {{0, 0, -1}, {{hs.x, -hs.y, -hs.z}, {-hs.x, -hs.y, -hs.z}, {-hs.x, hs.y, -hs.z}, {hs.x, hs.y, -hs.z}}},
        {{-1, 0, 0}, {{-hs.x, -hs.y, -hs.z}, {-hs.x, -hs.y, hs.z}, {-hs.x, hs.y, hs.z}, {-hs.x, hs.y, -hs.z}}},
        {{1, 0, 0},  {{hs.x, -hs.y, hs.z}, {hs.x, -hs.y, -hs.z}, {hs.x, hs.y, -hs.z}, {hs.x, hs.y, hs.z}}},
        {{0, -1, 0}, {{-hs.x, -hs.y, -hs.z}, {hs.x, -hs.y, -hs.z}, {hs.x, -hs.y, hs.z}, {-hs.x, -hs.y, hs.z}}}
    };
    const float uvs[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
    for (const auto& f : faces) {
        uint32_t base = static_cast<uint32_t>(verts.size());
        Vec3f n = rot_xyz(f.n, rot.x, rot.y, rot.z);
        for (int i = 0; i < 4; ++i) {
            Vec3f p = rot_xyz(f.v[i], rot.x, rot.y, rot.z);
            Vertex3D v{};
            v.pos[0] = center.x + p.x; v.pos[1] = center.y + p.y; v.pos[2] = center.z + p.z;
            v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
            v.uv[0] = uvs[i][0]; v.uv[1] = uvs[i][1];
            v.color[0] = col_rough.x; v.color[1] = col_rough.y; v.color[2] = col_rough.z; v.color[3] = col_rough.w;
            v.emission[0] = em_mat.x; v.emission[1] = em_mat.y; v.emission[2] = em_mat.z; v.emission[3] = em_mat.w;
            verts.push_back(v);
        }
        idx.insert(idx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
}

// Smooth-normal N-sided tapered cylinder (for fuel barrels, bollards, limbs, poles, armor rings!)
inline void push_cylinder(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                          Vec3f center, float r_bot, float r_top, float half_h,
                          Vec3f rot, int segs, Vec4f col_rough, Vec4f em_mat) {
    const float kTwoPi = 6.2831853f;
    // Side walls with smooth radial normals for realistic GGX metallic specular streaks
    for (int i = 0; i < segs; ++i) {
        float u0 = static_cast<float>(i) / static_cast<float>(segs);
        float u1 = static_cast<float>(i + 1) / static_cast<float>(segs);
        float a0 = u0 * kTwoPi, a1 = u1 * kTwoPi;
        float c0 = std::cos(a0), s0 = std::sin(a0);
        float c1 = std::cos(a1), s1 = std::sin(a1);
        float slope = (r_bot - r_top) / std::max(half_h * 2.0f, 0.01f);
        float ny = slope / std::sqrt(1.0f + slope * slope);
        float nr = 1.0f / std::sqrt(1.0f + slope * slope);

        Vec3f lp[4] = {
            {c0 * r_bot, -half_h, s0 * r_bot},
            {c1 * r_bot, -half_h, s1 * r_bot},
            {c1 * r_top,  half_h, s1 * r_top},
            {c0 * r_top,  half_h, s0 * r_top}
        };
        Vec3f ln[4] = {
            {c0 * nr, ny, s0 * nr},
            {c1 * nr, ny, s1 * nr},
            {c1 * nr, ny, s1 * nr},
            {c0 * nr, ny, s0 * nr}
        };
        float uv[4][2] = {{u0, 1.0f}, {u1, 1.0f}, {u1, 0.0f}, {u0, 0.0f}};
        uint32_t base = static_cast<uint32_t>(verts.size());
        for (int k = 0; k < 4; ++k) {
            Vec3f p = rot_xyz(lp[k], rot.x, rot.y, rot.z);
            Vec3f n = rot_xyz(ln[k], rot.x, rot.y, rot.z);
            Vertex3D v{};
            v.pos[0] = center.x + p.x; v.pos[1] = center.y + p.y; v.pos[2] = center.z + p.z;
            v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
            v.uv[0] = uv[k][0]; v.uv[1] = uv[k][1];
            v.color[0] = col_rough.x; v.color[1] = col_rough.y; v.color[2] = col_rough.z; v.color[3] = col_rough.w;
            v.emission[0] = em_mat.x; v.emission[1] = em_mat.y; v.emission[2] = em_mat.z; v.emission[3] = em_mat.w;
            verts.push_back(v);
        }
        // CCW outward winding for cylinder side (c0->c1 goes clockwise in XZ looking from +Y, so reverse order!)
        idx.insert(idx.end(), {base, base + 2, base + 1, base, base + 3, base + 2});
    }
    // Top & Bottom caps
    auto push_cap = [&](float y, float r, bool top) {
        if (r < 1e-4f) return;
        Vec3f n = rot_xyz({0.0f, top ? 1.0f : -1.0f, 0.0f}, rot.x, rot.y, rot.z);
        uint32_t c_idx = static_cast<uint32_t>(verts.size());
        Vec3f cp = rot_xyz({0.0f, y, 0.0f}, rot.x, rot.y, rot.z);
        Vertex3D cv{};
        cv.pos[0] = center.x + cp.x; cv.pos[1] = center.y + cp.y; cv.pos[2] = center.z + cp.z;
        cv.normal[0] = n.x; cv.normal[1] = n.y; cv.normal[2] = n.z;
        cv.uv[0] = 0.5f; cv.uv[1] = 0.5f;
        cv.color[0] = col_rough.x; cv.color[1] = col_rough.y; cv.color[2] = col_rough.z; cv.color[3] = col_rough.w;
        cv.emission[0] = em_mat.x; cv.emission[1] = em_mat.y; cv.emission[2] = em_mat.z; cv.emission[3] = em_mat.w;
        verts.push_back(cv);
        for (int i = 0; i <= segs; ++i) {
            float a = (static_cast<float>(i) / static_cast<float>(segs)) * kTwoPi;
            Vec3f p = rot_xyz({std::cos(a) * r, y, std::sin(a) * r}, rot.x, rot.y, rot.z);
            Vertex3D v = cv;
            v.pos[0] = center.x + p.x; v.pos[1] = center.y + p.y; v.pos[2] = center.z + p.z;
            v.uv[0] = 0.5f + 0.5f * std::cos(a); v.uv[1] = 0.5f + 0.5f * std::sin(a);
            verts.push_back(v);
        }
        for (int i = 0; i < segs; ++i) {
            if (top) idx.insert(idx.end(), {c_idx, c_idx + 1u + static_cast<uint32_t>(i + 1), c_idx + 1u + static_cast<uint32_t>(i)});
            else     idx.insert(idx.end(), {c_idx, c_idx + 1u + static_cast<uint32_t>(i), c_idx + 1u + static_cast<uint32_t>(i + 1)});
        }
    };
    push_cap( half_h, r_top, true);
    push_cap(-half_h, r_bot, false);
}

// Smooth UV-Ellipsoid / Dome (for helmets, reactor cores, optic eyes, shoulder pauldrons, lanterns!)
inline void push_ellipsoid(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                           Vec3f center, Vec3f rad, Vec3f rot, int segs, int rings,
                           Vec4f col_rough, Vec4f em_mat) {
    const float kPi = 3.14159265f;
    uint32_t base = static_cast<uint32_t>(verts.size());
    for (int r = 0; r <= rings; ++r) {
        float v_t = static_cast<float>(r) / static_cast<float>(rings);
        float phi = v_t * kPi; // 0 = +Y pole, pi = -Y pole
        float sp = std::sin(phi), cp = std::cos(phi);
        for (int s = 0; s <= segs; ++s) {
            float u_t = static_cast<float>(s) / static_cast<float>(segs);
            float th = u_t * 2.0f * kPi;
            Vec3f lp{sp * std::cos(th) * rad.x, cp * rad.y, sp * std::sin(th) * rad.z};
            Vec3f ln{sp * std::cos(th) / std::max(rad.x, 0.01f), cp / std::max(rad.y, 0.01f), sp * std::sin(th) / std::max(rad.z, 0.01f)};
            float nlen = std::sqrt(ln.x * ln.x + ln.y * ln.y + ln.z * ln.z);
            if (nlen > 1e-5f) { ln.x /= nlen; ln.y /= nlen; ln.z /= nlen; }
            Vec3f p = rot_xyz(lp, rot.x, rot.y, rot.z);
            Vec3f n = rot_xyz(ln, rot.x, rot.y, rot.z);
            Vertex3D v{};
            v.pos[0] = center.x + p.x; v.pos[1] = center.y + p.y; v.pos[2] = center.z + p.z;
            v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
            v.uv[0] = u_t; v.uv[1] = v_t;
            v.color[0] = col_rough.x; v.color[1] = col_rough.y; v.color[2] = col_rough.z; v.color[3] = col_rough.w;
            v.emission[0] = em_mat.x; v.emission[1] = em_mat.y; v.emission[2] = em_mat.z; v.emission[3] = em_mat.w;
            verts.push_back(v);
        }
    }
    const uint32_t row = static_cast<uint32_t>(segs + 1);
    for (int r = 0; r < rings; ++r) {
        for (int s = 0; s < segs; ++s) {
            uint32_t a = base + static_cast<uint32_t>(r) * row + static_cast<uint32_t>(s);
            uint32_t b = a + 1u;
            uint32_t c = a + row;
            uint32_t d = c + 1u;
            idx.insert(idx.end(), {a, b, c, b, d, c});
        }
    }
}

// Smooth 8-sided tapered cylindrical limb (eliminates Minecraft stick look!)
inline void push_limb(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                      Vec3f a, Vec3f b, float r_a, float r_b, Vec4f col_rough, Vec4f em_mat) {
    Vec3f d{b.x - a.x, b.y - a.y, b.z - a.z};
    float len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    if (len < 1e-4f) return;
    Vec3f mid{(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, (a.z + b.z) * 0.5f};
    float rz = std::atan2(-d.x, d.y);
    float rx = std::atan2(d.z, std::hypot(d.x, d.y));
    push_cylinder(verts, idx, mid, r_a, r_b, len * 0.5f + std::max(r_a, r_b) * 0.12f, {rx, 0.0f, rz}, 8, col_rough, em_mat);
}

inline void push_limb(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                      Vec3f a, Vec3f b, float radius, Vec4f col_rough, Vec4f em_mat) {
    push_limb(verts, idx, a, b, radius, radius * 0.88f, col_rough, em_mat);
}

// Smooth 3D Torus / Ring in the XZ plane (major axis around Y) with analytical outward normals
inline void push_torus(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                       Vec3f center, float major_r, float minor_r, Vec3f rot,
                       int major_segs, int minor_segs, Vec4f col_rough, Vec4f em_mat) {
    const float kTwoPi = 6.2831853f;
    uint32_t base = static_cast<uint32_t>(verts.size());
    for (int i = 0; i <= major_segs; ++i) {
        float u = static_cast<float>(i) / static_cast<float>(major_segs);
        float th = u * kTwoPi;
        float ct = std::cos(th), st = std::sin(th);
        for (int j = 0; j <= minor_segs; ++j) {
            float v = static_cast<float>(j) / static_cast<float>(minor_segs);
            float ph = v * kTwoPi;
            float cp = std::cos(ph), sp = std::sin(ph);
            float rr = major_r + minor_r * cp;
            Vec3f lp{rr * ct, minor_r * sp, rr * st};
            Vec3f ln{cp * ct, sp, cp * st};
            Vec3f p = rot_xyz(lp, rot.x, rot.y, rot.z);
            Vec3f n = rot_xyz(ln, rot.x, rot.y, rot.z);
            Vertex3D vx{};
            vx.pos[0] = center.x + p.x; vx.pos[1] = center.y + p.y; vx.pos[2] = center.z + p.z;
            vx.normal[0] = n.x; vx.normal[1] = n.y; vx.normal[2] = n.z;
            vx.uv[0] = u * 2.0f; vx.uv[1] = v;
            vx.color[0] = col_rough.x; vx.color[1] = col_rough.y; vx.color[2] = col_rough.z; vx.color[3] = col_rough.w;
            vx.emission[0] = em_mat.x; vx.emission[1] = em_mat.y; vx.emission[2] = em_mat.z; vx.emission[3] = em_mat.w;
            verts.push_back(vx);
        }
    }
    const uint32_t row = static_cast<uint32_t>(minor_segs + 1);
    for (int i = 0; i < major_segs; ++i) {
        for (int j = 0; j < minor_segs; ++j) {
            uint32_t a = base + static_cast<uint32_t>(i) * row + static_cast<uint32_t>(j);
            uint32_t b = a + 1u;
            uint32_t c = a + row;
            uint32_t d = c + 1u;
            // Verified outward CCW winding around Y-axis torus
            idx.insert(idx.end(), {a, b, c, b, d, c});
        }
    }
}

// General CAD Surface-of-Revolution (Lathe) around local Y axis from profile points (r[k], y[k]) bottom->top
inline void push_lathe(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                       Vec3f center, const float* prof_r, const float* prof_y, int count,
                       Vec3f rot, int segs, Vec4f col_rough, Vec4f em_mat, bool flat_facets = false) {
    if (count < 2 || segs < 3) return;
    const float kTwoPi = 6.2831853f;
    for (int k = 0; k < count - 1; ++k) {
        float r0 = prof_r[k], y0 = prof_y[k];
        float r1 = prof_r[k + 1], y1 = prof_y[k + 1];
        float dr = r1 - r0;
        float dy = y1 - y0;
        float sl = std::hypot(dr, dy);
        if (sl < 1e-5f) continue;
        // Outward normal in (r, y) plane for upward profile (dy > 0): (+dy, -dr)
        float nr = dy / sl;
        float ny = -dr / sl;
        float v0 = static_cast<float>(k) / static_cast<float>(count - 1);
        float v1 = static_cast<float>(k + 1) / static_cast<float>(count - 1);
        for (int i = 0; i < segs; ++i) {
            float u0 = static_cast<float>(i) / static_cast<float>(segs);
            float u1 = static_cast<float>(i + 1) / static_cast<float>(segs);
            float a0 = u0 * kTwoPi, a1 = u1 * kTwoPi;
            float am = (a0 + a1) * 0.5f;
            float c0 = std::cos(a0), s0 = std::sin(a0);
            float c1 = std::cos(a1), s1 = std::sin(a1);
            float cm = std::cos(am), sm = std::sin(am);
            Vec3f lp[4] = {
                {c0 * r0, y0, s0 * r0},
                {c1 * r0, y0, s1 * r0},
                {c1 * r1, y1, s1 * r1},
                {c0 * r1, y1, s0 * r1}
            };
            Vec3f ln[4] = {
                { (flat_facets ? cm : c0) * nr, ny, (flat_facets ? sm : s0) * nr },
                { (flat_facets ? cm : c1) * nr, ny, (flat_facets ? sm : s1) * nr },
                { (flat_facets ? cm : c1) * nr, ny, (flat_facets ? sm : s1) * nr },
                { (flat_facets ? cm : c0) * nr, ny, (flat_facets ? sm : s0) * nr }
            };
            float uv[4][2] = {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}};
            uint32_t base = static_cast<uint32_t>(verts.size());
            for (int m = 0; m < 4; ++m) {
                Vec3f p = rot_xyz(lp[m], rot.x, rot.y, rot.z);
                Vec3f n = rot_xyz(ln[m], rot.x, rot.y, rot.z);
                Vertex3D vx{};
                vx.pos[0] = center.x + p.x; vx.pos[1] = center.y + p.y; vx.pos[2] = center.z + p.z;
                vx.normal[0] = n.x; vx.normal[1] = n.y; vx.normal[2] = n.z;
                vx.uv[0] = uv[m][0]; vx.uv[1] = uv[m][1];
                vx.color[0] = col_rough.x; vx.color[1] = col_rough.y; vx.color[2] = col_rough.z; vx.color[3] = col_rough.w;
                vx.emission[0] = em_mat.x; vx.emission[1] = em_mat.y; vx.emission[2] = em_mat.z; vx.emission[3] = em_mat.w;
                verts.push_back(vx);
            }
            idx.insert(idx.end(), {base, base + 2, base + 1, base, base + 3, base + 2});
        }
    }
}

// Chamfered / Beveled Mechanical Armor Block (catches crisp GGX metallic specular highlights on every edge!)
inline void push_beveled_box(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                             Vec3f center, Vec3f hs, float bevel, Vec3f rot,
                             Vec4f col_rough, Vec4f em_mat) {
    float b = std::min({bevel, hs.x * 0.42f, hs.y * 0.42f, hs.z * 0.42f});
    if (b < 0.004f) {
        push_obox(verts, idx, center, hs, rot, col_rough, em_mat);
        return;
    }
    float ix = hs.x - b, iy = hs.y - b, iz = hs.z - b;
    auto emit_quad = [&](Vec3f p0, Vec3f p1, Vec3f p2, Vec3f p3, Vec3f ln) {
        float nl = std::sqrt(ln.x * ln.x + ln.y * ln.y + ln.z * ln.z);
        if (nl > 1e-5f) { ln.x /= nl; ln.y /= nl; ln.z /= nl; }
        Vec3f n = rot_xyz(ln, rot.x, rot.y, rot.z);
        const Vec3f pts[4] = {p0, p1, p2, p3};
        const float uvs[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
        uint32_t base = static_cast<uint32_t>(verts.size());
        for (int k = 0; k < 4; ++k) {
            Vec3f p = rot_xyz(pts[k], rot.x, rot.y, rot.z);
            Vertex3D vx{};
            vx.pos[0] = center.x + p.x; vx.pos[1] = center.y + p.y; vx.pos[2] = center.z + p.z;
            vx.normal[0] = n.x; vx.normal[1] = n.y; vx.normal[2] = n.z;
            vx.uv[0] = uvs[k][0]; vx.uv[1] = uvs[k][1];
            vx.color[0] = col_rough.x; vx.color[1] = col_rough.y; vx.color[2] = col_rough.z; vx.color[3] = col_rough.w;
            vx.emission[0] = em_mat.x; vx.emission[1] = em_mat.y; vx.emission[2] = em_mat.z; vx.emission[3] = em_mat.w;
            verts.push_back(vx);
        }
        idx.insert(idx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    };
    // 6 main recessed flat faces
    emit_quad({-ix,  hs.y,  iz}, { ix,  hs.y,  iz}, { ix,  hs.y, -iz}, {-ix,  hs.y, -iz}, {0,  1, 0});
    emit_quad({-ix, -hs.y, -iz}, { ix, -hs.y, -iz}, { ix, -hs.y,  iz}, {-ix, -hs.y,  iz}, {0, -1, 0});
    emit_quad({-ix, -iy,  hs.z}, { ix, -iy,  hs.z}, { ix,  iy,  hs.z}, {-ix,  iy,  hs.z}, {0, 0,  1});
    emit_quad({ ix, -iy, -hs.z}, {-ix, -iy, -hs.z}, {-ix,  iy, -hs.z}, { ix,  iy, -hs.z}, {0, 0, -1});
    emit_quad({ hs.x, -iy,  iz}, { hs.x, -iy, -iz}, { hs.x,  iy, -iz}, { hs.x,  iy,  iz}, { 1, 0, 0});
    emit_quad({-hs.x, -iy, -iz}, {-hs.x, -iy,  iz}, {-hs.x,  iy,  iz}, {-hs.x,  iy, -iz}, {-1, 0, 0});
    // 12 45-degree specular bevel strips
    emit_quad({-ix,  iy,  hs.z}, { ix,  iy,  hs.z}, { ix,  hs.y,  iz}, {-ix,  hs.y,  iz}, {0,  1,  1});
    emit_quad({ ix,  iy, -hs.z}, {-ix,  iy, -hs.z}, {-ix,  hs.y, -iz}, { ix,  hs.y, -iz}, {0,  1, -1});
    emit_quad({ hs.x,  iy,  iz}, { hs.x,  iy, -iz}, { ix,  hs.y, -iz}, { ix,  hs.y,  iz}, { 1,  1, 0});
    emit_quad({-hs.x,  iy, -iz}, {-hs.x,  iy,  iz}, {-ix,  hs.y,  iz}, {-ix,  hs.y, -iz}, {-1,  1, 0});
    emit_quad({-ix, -hs.y,  iz}, { ix, -hs.y,  iz}, { ix, -iy,  hs.z}, {-ix, -iy,  hs.z}, {0, -1,  1});
    emit_quad({ ix, -hs.y, -iz}, {-ix, -hs.y, -iz}, {-ix, -iy, -hs.z}, { ix, -iy, -hs.z}, {0, -1, -1});
    emit_quad({ ix, -hs.y,  iz}, { ix, -hs.y, -iz}, { hs.x, -iy, -iz}, { hs.x, -iy,  iz}, { 1, -1, 0});
    emit_quad({-ix, -hs.y, -iz}, {-ix, -hs.y,  iz}, {-hs.x, -iy,  iz}, {-hs.x, -iy, -iz}, {-1, -1, 0});
    emit_quad({ ix, -iy,  hs.z}, { hs.x, -iy,  iz}, { hs.x,  iy,  iz}, { ix,  iy,  hs.z}, { 1, 0,  1});
    emit_quad({-hs.x, -iy,  iz}, {-ix, -iy,  hs.z}, {-ix,  iy,  hs.z}, {-hs.x,  iy,  iz}, {-1, 0,  1});
    emit_quad({ hs.x, -iy, -iz}, { ix, -iy, -hs.z}, { ix,  iy, -hs.z}, { hs.x,  iy, -iz}, { 1, 0, -1});
    emit_quad({-ix, -iy, -hs.z}, {-hs.x, -iy, -iz}, {-hs.x,  iy, -iz}, {-ix,  iy, -hs.z}, {-1, 0, -1});
}

// Swept Aerodynamic Delta Wing Foil (symmetric around center, extends along +Z or -Z via signed span)
inline void push_wing_foil(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                           Vec3f root, float root_chord, float tip_chord, float span,
                           float sweep_x, float thickness, Vec3f rot,
                           Vec4f col_rough, Vec4f em_mat) {
    float rc = root_chord * 0.5f, tc = tip_chord * 0.5f;
    float th_r = thickness * 0.5f, th_t = thickness * 0.25f;
    // Root airfoil diamond cross-section (lead, top, trail, bot)
    Vec3f r_lead{ rc, 0.0f, 0.0f}, r_top{ 0.12f * rc,  th_r, 0.0f}, r_trail{-rc, 0.0f, 0.0f}, r_bot{ 0.12f * rc, -th_r, 0.0f};
    Vec3f t_lead{ sweep_x + tc, 0.0f, span}, t_top{ sweep_x + 0.12f * tc,  th_t, span}, t_trail{ sweep_x - tc, 0.0f, span}, t_bot{ sweep_x + 0.12f * tc, -th_t, span};
    auto emit_q = [&](Vec3f a, Vec3f b, Vec3f c, Vec3f d) {
        Vec3f e1{b.x - a.x, b.y - a.y, b.z - a.z};
        Vec3f e2{c.x - a.x, c.y - a.y, c.z - a.z};
        Vec3f ln{e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x};
        if (span < 0.0f) { std::swap(b, d); ln = {-ln.x, -ln.y, -ln.z}; }
        float nl = std::sqrt(ln.x * ln.x + ln.y * ln.y + ln.z * ln.z);
        if (nl > 1e-5f) { ln.x /= nl; ln.y /= nl; ln.z /= nl; }
        Vec3f n = rot_xyz(ln, rot.x, rot.y, rot.z);
        const Vec3f pts[4] = {a, b, c, d};
        const float uvs[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        uint32_t base = static_cast<uint32_t>(verts.size());
        for (int k = 0; k < 4; ++k) {
            Vec3f p = rot_xyz(pts[k], rot.x, rot.y, rot.z);
            Vertex3D vx{};
            vx.pos[0] = root.x + p.x; vx.pos[1] = root.y + p.y; vx.pos[2] = root.z + p.z;
            vx.normal[0] = n.x; vx.normal[1] = n.y; vx.normal[2] = n.z;
            vx.uv[0] = uvs[k][0]; vx.uv[1] = uvs[k][1];
            vx.color[0] = col_rough.x; vx.color[1] = col_rough.y; vx.color[2] = col_rough.z; vx.color[3] = col_rough.w;
            vx.emission[0] = em_mat.x; vx.emission[1] = em_mat.y; vx.emission[2] = em_mat.z; vx.emission[3] = em_mat.w;
            verts.push_back(vx);
        }
        idx.insert(idx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    };
    // Upper-lead, Upper-trail, Lower-trail, Lower-lead surfaces + wingtip cap
    emit_q(r_lead, t_lead, t_top, r_top);
    emit_q(r_top, t_top, t_trail, r_trail);
    emit_q(r_trail, t_trail, t_bot, r_bot);
    emit_q(r_bot, t_bot, t_lead, r_lead);
    emit_q(t_lead, t_bot, t_trail, t_top);
}

inline void push_volumetric_cone(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                                 Vec3f top, float height, float r_top, float r_bot, Vec4f col) {
    const int segs = 12;
    for (int i = 0; i < segs; ++i) {
        float a0 = (i / static_cast<float>(segs)) * 6.283185f;
        float a1 = ((i + 1) / static_cast<float>(segs)) * 6.283185f;
        uint32_t base = static_cast<uint32_t>(verts.size());
        Vec3f p0{top.x + std::cos(a0) * r_top, top.y,          top.z + std::sin(a0) * r_top};
        Vec3f p1{top.x + std::cos(a1) * r_top, top.y,          top.z + std::sin(a1) * r_top};
        Vec3f p2{top.x + std::cos(a1) * r_bot, top.y - height, top.z + std::sin(a1) * r_bot};
        Vec3f p3{top.x + std::cos(a0) * r_bot, top.y - height, top.z + std::sin(a0) * r_bot};
        const Vec3f pts[4] = {p0, p1, p2, p3};
        const float uvs[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        for (int k = 0; k < 4; ++k) {
            Vertex3D v{};
            v.pos[0] = pts[k].x; v.pos[1] = pts[k].y; v.pos[2] = pts[k].z;
            v.normal[1] = 1.0f;
            v.uv[0] = uvs[k][0]; v.uv[1] = uvs[k][1];
            v.color[0] = col.x; v.color[1] = col.y; v.color[2] = col.z; v.color[3] = col.w;
            v.emission[0] = 3.0f;
            verts.push_back(v);
        }
        idx.insert(idx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
}

inline void push_slash_arc_3d(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                              Vec3f origin, float facing, float radius, float arc_start, float arc_end, Vec4f col) {
    const int segs = 14;
    for (int i = 0; i < segs; ++i) {
        float u0 = i / static_cast<float>(segs);
        float u1 = (i + 1) / static_cast<float>(segs);
        float a0 = arc_start + (arc_end - arc_start) * u0;
        float a1 = arc_start + (arc_end - arc_start) * u1;
        float r_in = radius * 0.58f;
        uint32_t base = static_cast<uint32_t>(verts.size());
        Vec3f pts[4] = {
            {origin.x + facing * std::cos(a0) * r_in,   origin.y + std::sin(a0) * r_in,   origin.z + 0.14f},
            {origin.x + facing * std::cos(a1) * r_in,   origin.y + std::sin(a1) * r_in,   origin.z + 0.14f},
            {origin.x + facing * std::cos(a1) * radius, origin.y + std::sin(a1) * radius, origin.z + 0.28f},
            {origin.x + facing * std::cos(a0) * radius, origin.y + std::sin(a0) * radius, origin.z + 0.28f}
        };
        float uvs[4][2] = {{u0, 0.0f}, {u1, 0.0f}, {u1, 1.0f}, {u0, 1.0f}};
        for (int k = 0; k < 4; ++k) {
            Vertex3D v{};
            v.pos[0] = pts[k].x; v.pos[1] = pts[k].y; v.pos[2] = pts[k].z;
            v.normal[2] = 1.0f;
            v.uv[0] = uvs[k][0]; v.uv[1] = uvs[k][1];
            v.color[0] = col.x; v.color[1] = col.y; v.color[2] = col.z; v.color[3] = col.w;
            v.emission[0] = 0.0f;
            verts.push_back(v);
        }
        idx.insert(idx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
}

// === SCULPTED ARTICULATED 3D CYBER-RONIN HERO: KAI-09 ===
inline void push_hero_kai09_3d(std::vector<Vertex3D>& op_v, std::vector<uint32_t>& op_i,
                               std::vector<Vertex3D>& fx_v, std::vector<uint32_t>& fx_i,
                               Vec3f pos, float facing, int frame, float hit_flash,
                               const Physics3DWorld& phys, float elapsed) {
    const float sq_y = phys.hero_squash;
    const float sq_x = 1.0f / std::sqrt(std::max(sq_y, 0.65f));
    const float lean = std::clamp(-phys.hero_vx * 0.045f, -0.34f, 0.34f);
    const float f = facing;
    const bool airborne = !phys.hero_grounded;
    const bool slashing = (frame == 4 || frame == 5);
    const bool dashing  = (frame == 6);
    const bool parrying = (frame == 7);

    auto col_mix = [&](Vec4f c) -> Vec4f {
        if (hit_flash > 0.05f) {
            float h = std::min(1.0f, hit_flash);
            return {c.x + (1.0f - c.x) * h, c.y + (1.0f - c.y) * h, c.z + (1.0f - c.z) * h, c.w};
        }
        return c;
    };
    const Vec4f armor_dark  = col_mix({0.14f, 0.18f, 0.25f, 0.28f});
    const Vec4f armor_plate = col_mix({0.30f, 0.38f, 0.48f, 0.18f});
    const Vec4f coat_col    = col_mix({0.09f, 0.13f, 0.20f, 0.52f});
    const Vec4f cyan_em     = {0.18f, 2.15f, 2.75f, 2.0f};
    const Vec4f armor_em    = {hit_flash * 0.8f, hit_flash * 0.8f, hit_flash * 0.8f, 2.0f};

    float run_s = std::sin(phys.hero_run_phase);
    float run_c = std::cos(phys.hero_run_phase);
    float spd_ratio = std::clamp(std::fabs(phys.hero_vx) / 7.5f, 0.0f, 1.0f);
    float hip_y = pos.y + (0.96f + (airborne ? 0.12f : std::fabs(run_c) * 0.06f * spd_ratio)) * sq_y;

    // Articulated Smooth Cylindrical Legs + Armored Knee Guards + Sculpted Boots
    float l_stride = airborne ? 0.34f : (dashing ? -0.46f : (slashing ? 0.44f : run_s * 0.52f * spd_ratio + 0.14f));
    float r_stride = airborne ? -0.22f : (dashing ? 0.48f : (slashing ? -0.38f : -run_s * 0.52f * spd_ratio - 0.14f));
    float l_lift   = airborne ? 0.32f : std::max(0.0f, run_c) * 0.26f * spd_ratio;
    float r_lift   = airborne ? 0.12f : std::max(0.0f, -run_c) * 0.26f * spd_ratio;

    Vec3f l_hip{pos.x, hip_y, pos.z + 0.16f};
    Vec3f r_hip{pos.x, hip_y, pos.z - 0.16f};
    Vec3f l_knee{pos.x + f * (l_stride * 0.6f + 0.13f), hip_y - 0.44f * sq_y + l_lift * 0.7f, pos.z + 0.17f};
    Vec3f r_knee{pos.x + f * (r_stride * 0.6f + 0.11f), hip_y - 0.44f * sq_y + r_lift * 0.7f, pos.z - 0.17f};
    Vec3f l_foot{pos.x + f * l_stride, pos.y + 0.09f + l_lift, pos.z + 0.16f};
    Vec3f r_foot{pos.x + f * r_stride, pos.y + 0.09f + r_lift, pos.z - 0.16f};

    push_limb(op_v, op_i, l_hip, l_knee, 0.135f * sq_x, 0.105f * sq_x, armor_dark, armor_em);
    push_limb(op_v, op_i, l_knee, l_foot, 0.115f * sq_x, 0.085f * sq_x, armor_plate, armor_em);
    push_limb(op_v, op_i, r_hip, r_knee, 0.135f * sq_x, 0.105f * sq_x, armor_dark, armor_em);
    push_limb(op_v, op_i, r_knee, r_foot, 0.115f * sq_x, 0.085f * sq_x, armor_plate, armor_em);
    // Knee armor spheres + tapered cyber boots with cyan heel glow
    push_ellipsoid(op_v, op_i, {l_knee.x + f * 0.05f, l_knee.y, l_knee.z}, {0.09f, 0.09f, 0.09f}, {0,0,0}, 8, 4, armor_plate, armor_em);
    push_ellipsoid(op_v, op_i, {r_knee.x + f * 0.05f, r_knee.y, r_knee.z}, {0.09f, 0.09f, 0.09f}, {0,0,0}, 8, 4, armor_plate, armor_em);
    push_ellipsoid(op_v, op_i, {l_foot.x + f * 0.08f, l_foot.y, l_foot.z}, {0.20f, 0.09f, 0.11f}, {0,0,0}, 8, 4, armor_plate, armor_em);
    push_ellipsoid(op_v, op_i, {r_foot.x + f * 0.08f, r_foot.y, r_foot.z}, {0.20f, 0.09f, 0.11f}, {0,0,0}, 8, 4, armor_plate, armor_em);

    // Tapered Sculpted Torso (V-taper athletic cyber-ninja chest!)
    Vec3f torso{pos.x - lean * 0.35f, hip_y + 0.46f * sq_y, pos.z};
    float torso_rz = dashing ? (-f * 0.48f) : (slashing ? (-f * 0.25f) : lean);
    push_cylinder(op_v, op_i, torso, 0.20f * sq_x, 0.30f * sq_x, 0.38f * sq_y, {0, 0, torso_rz}, 10, armor_dark, armor_em);
    // Sculpted chest cuirass + glowing cyan energy core
    push_ellipsoid(op_v, op_i, {torso.x + f * 0.12f, torso.y + 0.12f, torso.z}, {0.20f, 0.24f, 0.28f}, {0, 0, torso_rz}, 10, 5, armor_plate, armor_em);
    push_ellipsoid(op_v, op_i, {torso.x + f * 0.27f, torso.y + 0.12f, torso.z}, {0.05f, 0.11f, 0.08f}, {0, 0, torso_rz}, 8, 4, {0.3f, 0.98f, 1.0f, 0.08f}, cyan_em);
    // Split Techwear Trenchcoat Tails with cyan edge trim
    float coat_sway = -f * (0.30f + spd_ratio * 0.38f + (dashing ? 0.38f : 0.0f));
    push_obox(op_v, op_i, {pos.x + coat_sway * 0.7f, hip_y - 0.14f, pos.z + 0.15f}, {0.11f, 0.38f, 0.13f}, {0, 0, -coat_sway * 0.8f}, coat_col, armor_em);
    push_obox(op_v, op_i, {pos.x + coat_sway * 0.7f, hip_y - 0.14f, pos.z - 0.15f}, {0.11f, 0.38f, 0.13f}, {0, 0, -coat_sway * 0.8f}, coat_col, armor_em);

    // Rounded Armored Shoulder Pauldrons
    push_ellipsoid(op_v, op_i, {torso.x, torso.y + 0.30f, torso.z + 0.31f}, {0.18f, 0.14f, 0.16f}, {0.2f, 0, torso_rz}, 10, 5, armor_plate, armor_em);
    push_ellipsoid(op_v, op_i, {torso.x, torso.y + 0.30f, torso.z - 0.31f}, {0.18f, 0.14f, 0.16f}, {-0.2f, 0, torso_rz}, 10, 5, armor_plate, armor_em);

    // Sleek Contoured Rounded Cyber-Ninja Helmet + Glowing Wraparound Cyan Visor!
    Vec3f head{torso.x + f * 0.05f - torso_rz * 0.3f, torso.y + 0.56f * sq_y, torso.z};
    push_ellipsoid(op_v, op_i, head, {0.23f, 0.24f, 0.21f}, {0, 0, torso_rz * 0.5f}, 12, 6, armor_dark, armor_em);
    // Metallic helmet crest
    push_obox(op_v, op_i, {head.x - f * 0.02f, head.y + 0.19f, head.z}, {0.16f, 0.06f, 0.05f}, {0, 0, torso_rz * 0.5f}, armor_plate, armor_em);
    // Glowing Curved Cyan Tactical Visor Band
    push_ellipsoid(op_v, op_i, {head.x + f * 0.14f, head.y + 0.02f, head.z}, {0.12f, 0.065f, 0.19f}, {0, 0, torso_rz * 0.5f},
                   10, 4, {0.35f, 0.98f, 1.0f, 0.06f}, {0.30f, 2.5f, 3.2f, 2.0f});

    // 5-Segment Real Verlet Physics-Simulated Flowing Tapered Scarf!
    for (int i = 0; i < ClothChain::kNodes - 1; ++i) {
        float r0 = 0.095f - i * 0.015f;
        float r1 = 0.095f - (i + 1) * 0.015f;
        push_limb(op_v, op_i, phys.hero_scarf.pos[i], phys.hero_scarf.pos[i + 1], r0, r1,
                  {0.10f, 0.45f, 0.68f, 0.40f}, {0.03f, 0.35f, 0.55f, 2.0f});
    }

    // Articulated Sword Arm + Forged 3D Plasma Katana with Crossguard!
    Vec3f sh_r{torso.x, torso.y + 0.26f, torso.z + 0.28f};
    Vec3f hand_r{torso.x + f * 0.52f, torso.y - 0.06f, torso.z + 0.26f};
    Vec3f blade_tip{hand_r.x + f * 1.18f, hand_r.y - 0.42f, hand_r.z + 0.05f};
    if (slashing) {
        bool heavy = (frame == 5);
        hand_r    = {torso.x + f * 0.62f, torso.y + (heavy ? 0.38f : 0.10f), torso.z + 0.18f};
        blade_tip = {hand_r.x + f * (heavy ? 1.50f : 1.60f), hand_r.y + (heavy ? -0.95f : 0.18f), hand_r.z + 0.15f};
        push_slash_arc_3d(fx_v, fx_i, {torso.x + f * 0.35f, torso.y + 0.15f, torso.z}, f,
                          heavy ? 2.25f : 1.85f, heavy ? -0.95f : -0.65f, heavy ? 1.45f : 0.85f,
                          {0.18f, 0.96f, 1.0f, 0.94f});
    } else if (parrying) {
        hand_r    = {torso.x + f * 0.58f, torso.y + 0.16f, torso.z + 0.10f};
        blade_tip = {hand_r.x + f * 0.25f, hand_r.y + 1.32f, hand_r.z + 0.06f};
    } else if (dashing) {
        hand_r    = {torso.x + f * 0.45f, torso.y + 0.02f, torso.z + 0.24f};
        blade_tip = {hand_r.x + f * 1.50f, hand_r.y + 0.02f, hand_r.z + 0.05f};
    } else {
        float breath = std::sin(elapsed * 3.5f) * 0.05f;
        hand_r    = {torso.x - f * 0.18f, torso.y - 0.16f + breath, torso.z + 0.28f};
        blade_tip = {hand_r.x - f * 0.96f, hand_r.y - 0.54f + breath, hand_r.z + 0.12f};
    }
    push_limb(op_v, op_i, sh_r, hand_r, 0.095f, 0.075f, armor_plate, armor_em);
    // Tsuba crossguard + tapered blazing cyan plasma katana
    push_ellipsoid(op_v, op_i, hand_r, {0.09f, 0.09f, 0.09f}, {0,0,0}, 8, 4, armor_plate, armor_em);
    push_limb(op_v, op_i, hand_r, blade_tip, 0.044f, 0.014f, {0.78f, 0.98f, 1.0f, 0.06f}, {0.35f, 2.8f, 3.6f, 2.0f});
    Vec3f sh_l{torso.x, torso.y + 0.24f, torso.z - 0.28f};
    Vec3f hand_l{torso.x + f * (slashing ? 0.35f : 0.28f), torso.y - 0.05f + run_s * 0.18f * spd_ratio, torso.z - 0.26f};
    push_limb(op_v, op_i, sh_l, hand_l, 0.09f, 0.072f, armor_dark, armor_em);
}

// === SCULPTED ARTICULATED 3D ENEMIES & BOSS SHOGUN-MK4 ===
inline void push_enemy_3d(std::vector<Vertex3D>& op_v, std::vector<uint32_t>& op_i,
                          std::vector<Vertex3D>& fx_v, std::vector<uint32_t>& fx_i,
                          int etype, Vec3f pos, float facing, float hit_flash, float telegraph,
                          bool boss_phase2, const ClothChain* boss_cape, float elapsed) {
    const float f = facing;
    auto flash_c = [&](Vec4f c) -> Vec4f {
        if (hit_flash > 0.05f) {
            float h = std::min(1.0f, hit_flash);
            return {c.x + (1.0f - c.x) * h, c.y + (1.0f - c.y) * h, c.z + (1.0f - c.z) * h, c.w};
        }
        return c;
    };
    const Vec4f tele_em = {telegraph * 2.2f + hit_flash * 0.9f, telegraph * 0.25f + hit_flash * 0.9f, telegraph * 0.65f + hit_flash * 0.9f, 2.0f};

    if (etype == 0) {
        // 3D DRONE-X: Sleek aerodynamic armored VTOL hover-drone with spherical glowing eye & twin cylindrical jet thrusters
        float bob = std::sin(elapsed * 5.0f + pos.x) * 0.16f;
        Vec3f c{pos.x, pos.y + 0.35f + bob, pos.z};
        float tilt = -f * 0.20f;
        push_ellipsoid(op_v, op_i, c, {0.56f, 0.27f, 0.40f}, {0, 0, tilt}, 12, 6, flash_c({0.64f, 0.14f, 0.42f, 0.22f}), tele_em);
        // Side cylindrical VTOL turbine pods with glowing exhausts
        push_cylinder(op_v, op_i, {c.x - f * 0.18f, c.y + 0.12f, c.z + 0.44f}, 0.13f, 0.16f, 0.36f, {0, 0, 1.57f + tilt}, 10, flash_c({0.26f, 0.12f, 0.28f, 0.24f}), tele_em);
        push_cylinder(op_v, op_i, {c.x - f * 0.18f, c.y + 0.12f, c.z - 0.44f}, 0.13f, 0.16f, 0.36f, {0, 0, 1.57f + tilt}, 10, flash_c({0.26f, 0.12f, 0.28f, 0.24f}), tele_em);
        // Blazing spherical magenta optic lens
        push_ellipsoid(op_v, op_i, {c.x + f * 0.48f, c.y - 0.02f, c.z}, {0.14f, 0.14f, 0.15f}, {0,0,0}, 10, 5, {1.0f, 0.25f, 0.72f, 0.06f}, {3.2f + telegraph * 2.2f, 0.35f, 1.6f, 2.0f});
        // Dual cylindrical underside rotary cannons + glowing thruster nozzles
        push_limb(op_v, op_i, {c.x, c.y - 0.25f, c.z + 0.18f}, {c.x + f * 0.65f, c.y - 0.32f, c.z + 0.18f}, 0.055f, 0.042f, {0.24f, 0.26f, 0.32f, 0.22f}, tele_em);
        push_limb(op_v, op_i, {c.x, c.y - 0.25f, c.z - 0.18f}, {c.x + f * 0.65f, c.y - 0.32f, c.z - 0.18f}, 0.055f, 0.042f, {0.24f, 0.26f, 0.32f, 0.22f}, tele_em);
        push_ellipsoid(op_v, op_i, {c.x - f * 0.55f, c.y + 0.12f, c.z + 0.44f}, {0.10f, 0.11f, 0.11f}, {0,0,0}, 8, 4, {1.0f, 0.45f, 0.85f, 0.08f}, {2.8f, 0.6f, 1.9f, 2.0f});
        push_ellipsoid(op_v, op_i, {c.x - f * 0.55f, c.y + 0.12f, c.z - 0.44f}, {0.10f, 0.11f, 0.11f}, {0,0,0}, 8, 4, {1.0f, 0.45f, 0.85f, 0.08f}, {2.8f, 0.6f, 1.9f, 2.0f});
    } else if (etype == 1) {
        // 3D RIOT ENFORCER: Sculpted Heavy Cyber-Trooper + Domed Helmet + Rounded Pauldrons + Translucent Holographic Amber Shield
        float w = std::sin(elapsed * 5.0f + pos.x) * 0.14f;
        Vec4f arm = flash_c({0.20f, 0.25f, 0.35f, 0.26f});
        Vec4f trim = flash_c({0.88f, 0.44f, 0.12f, 0.22f});
        push_limb(op_v, op_i, {pos.x, pos.y + 0.96f, pos.z + 0.22f}, {pos.x + w, pos.y + 0.08f, pos.z + 0.22f}, 0.17f, 0.135f, arm, tele_em);
        push_limb(op_v, op_i, {pos.x, pos.y + 0.96f, pos.z - 0.22f}, {pos.x - w, pos.y + 0.08f, pos.z - 0.22f}, 0.17f, 0.135f, arm, tele_em);
        // Heavy tapered armored torso + chest plate
        push_cylinder(op_v, op_i, {pos.x, pos.y + 1.48f, pos.z}, 0.30f, 0.42f, 0.48f, {0,0,0}, 10, arm, tele_em);
        push_ellipsoid(op_v, op_i, {pos.x + f * 0.14f, pos.y + 1.56f, pos.z}, {0.30f, 0.32f, 0.38f}, {0,0,0}, 10, 5, arm, tele_em);
        // Heavy rounded orange tactical pauldrons
        push_ellipsoid(op_v, op_i, {pos.x, pos.y + 1.88f, pos.z + 0.44f}, {0.24f, 0.21f, 0.22f}, {0,0,0}, 10, 5, trim, tele_em);
        push_ellipsoid(op_v, op_i, {pos.x, pos.y + 1.88f, pos.z - 0.44f}, {0.24f, 0.21f, 0.22f}, {0,0,0}, 10, 5, trim, tele_em);
        // Domed ballistic riot helmet + curved glowing amber visor
        push_ellipsoid(op_v, op_i, {pos.x + f * 0.05f, pos.y + 2.18f, pos.z}, {0.25f, 0.26f, 0.25f}, {0,0,0}, 12, 6, arm, tele_em);
        push_ellipsoid(op_v, op_i, {pos.x + f * 0.20f, pos.y + 2.18f, pos.z}, {0.13f, 0.085f, 0.21f}, {0,0,0}, 10, 4, {1.0f, 0.65f, 0.1f, 0.08f}, {2.8f, 1.4f, 0.18f, 2.0f});
        // Electrified stun baton in back hand
        Vec3f bh{pos.x - f * 0.34f, pos.y + 1.55f + telegraph * 0.45f, pos.z - 0.42f};
        push_limb(op_v, op_i, {pos.x, pos.y + 1.82f, pos.z - 0.42f}, bh, 0.12f, 0.095f, arm, tele_em);
        push_limb(op_v, op_i, bh, {bh.x + f * 0.35f, bh.y + 0.88f, bh.z}, 0.068f, 0.055f, {0.95f, 0.78f, 0.2f, 0.12f}, {2.8f, 1.8f, 0.25f, 2.0f});
        // Shield metallic frame top/bottom emitters + Translucent 3D Holographic Amber Riot Shield!
        push_cylinder(op_v, op_i, {pos.x + f * 0.68f, pos.y + 2.14f, pos.z + 0.12f}, 0.06f, 0.06f, 0.48f, {1.57f, 0, 0}, 8, trim, {0.6f, 0.3f, 0.05f, 2.0f});
        push_cylinder(op_v, op_i, {pos.x + f * 0.68f, pos.y + 0.38f, pos.z + 0.12f}, 0.06f, 0.06f, 0.48f, {1.57f, 0, 0}, 8, trim, {0.6f, 0.3f, 0.05f, 2.0f});
        push_obox(fx_v, fx_i, {pos.x + f * 0.68f, pos.y + 1.26f, pos.z + 0.12f}, {0.05f, 0.88f, 0.50f}, {0, 0, -f * 0.06f},
                  {1.0f, 0.62f, 0.12f, 0.56f}, {4.0f, 0, 0, 0});
    } else if (etype == 2) {
        // 3D BLINK ASSASSIN: Agile sculpted cyber-kunoichi with domed visor mask & twin curved violet daggers
        Vec4f suit = flash_c({0.14f, 0.10f, 0.24f, 0.22f});
        Vec4f purp = {1.8f + telegraph * 1.8f, 0.25f, 2.9f, 2.0f};
        push_limb(op_v, op_i, {pos.x, pos.y + 0.86f, pos.z + 0.16f}, {pos.x + f * 0.38f, pos.y + 0.08f, pos.z + 0.18f}, 0.105f, 0.075f, suit, tele_em);
        push_limb(op_v, op_i, {pos.x, pos.y + 0.86f, pos.z - 0.16f}, {pos.x - f * 0.42f, pos.y + 0.08f, pos.z - 0.18f}, 0.105f, 0.075f, suit, tele_em);
        push_cylinder(op_v, op_i, {pos.x + f * 0.10f, pos.y + 1.28f, pos.z}, 0.17f, 0.24f, 0.34f, {0, 0, -f * 0.32f}, 10, suit, tele_em);
        push_ellipsoid(op_v, op_i, {pos.x + f * 0.24f, pos.y + 1.72f, pos.z}, {0.20f, 0.21f, 0.19f}, {0,0,0}, 10, 5, suit, tele_em);
        push_ellipsoid(op_v, op_i, {pos.x + f * 0.37f, pos.y + 1.72f, pos.z}, {0.10f, 0.06f, 0.17f}, {0,0,0}, 8, 4, {0.85f, 0.3f, 1.0f, 0.08f}, purp);
        push_limb(op_v, op_i, {pos.x + f * 0.30f, pos.y + 1.20f, pos.z + 0.26f}, {pos.x + f * 1.12f, pos.y + 0.94f, pos.z + 0.32f}, 0.045f, 0.014f, {0.85f, 0.45f, 1.0f, 0.08f}, purp);
        push_limb(op_v, op_i, {pos.x + f * 0.15f, pos.y + 1.18f, pos.z - 0.26f}, {pos.x + f * 0.98f, pos.y + 1.04f, pos.z - 0.30f}, 0.045f, 0.014f, {0.85f, 0.45f, 1.0f, 0.08f}, purp);
    } else {
        // 3D BOSS: SHOGUN-MK4 — Towering 1.5x Sculpted Mecha-Samurai with Glowing Spherical Reactor Core, Horned Kabuto & Plasma Odachi!
        const float sc = 1.48f;
        const float breath = std::sin(elapsed * 3.8f) * 0.06f;
        Vec4f plate = flash_c(boss_phase2 ? Vec4f{0.52f, 0.15f, 0.12f, 0.20f} : Vec4f{0.38f, 0.10f, 0.22f, 0.20f});
        Vec4f dark  = flash_c({0.14f, 0.12f, 0.18f, 0.28f});
        Vec4f core_em = boss_phase2 ? Vec4f{3.8f, 1.5f, 0.2f, 2.0f} : Vec4f{3.2f + telegraph * 1.8f, 0.25f, 1.5f, 2.0f};
        Vec4f blade_em = boss_phase2 ? Vec4f{3.6f, 1.2f, 0.15f, 2.0f} : Vec4f{3.1f, 0.22f, 1.8f, 2.0f};

        push_limb(op_v, op_i, {pos.x, pos.y + 1.0f * sc, pos.z + 0.28f}, {pos.x + f * 0.42f, pos.y + 0.12f, pos.z + 0.30f}, 0.21f, 0.16f, dark, tele_em);
        push_limb(op_v, op_i, {pos.x, pos.y + 1.0f * sc, pos.z - 0.28f}, {pos.x - f * 0.44f, pos.y + 0.12f, pos.z - 0.30f}, 0.21f, 0.16f, dark, tele_em);
        Vec3f torso{pos.x, pos.y + 1.56f * sc + breath, pos.z};
        push_cylinder(op_v, op_i, torso, 0.36f, 0.50f, 0.58f, {0, 0, -f * 0.10f}, 12, plate, tele_em);
        // Blazing Spherical Chest Reactor Core!
        push_ellipsoid(op_v, op_i, {torso.x + f * 0.42f, torso.y + 0.10f, torso.z}, {0.16f, 0.19f, 0.19f}, {0,0,0}, 10, 5, {1.0f, 0.65f, 0.45f, 0.05f}, core_em);
        // Layered Samurai Shoulder Sode Armor Plates
        push_ellipsoid(op_v, op_i, {torso.x, torso.y + 0.46f, torso.z + 0.58f}, {0.32f, 0.36f, 0.20f}, {0.22f, 0, 0}, 10, 5, plate, tele_em);
        push_ellipsoid(op_v, op_i, {torso.x, torso.y + 0.46f, torso.z - 0.58f}, {0.32f, 0.36f, 0.20f}, {-0.22f, 0, 0}, 10, 5, plate, tele_em);
        // Domed Horned Samurai Kabuto Helmet + Glowing Eyes
        Vec3f head{torso.x + f * 0.08f, torso.y + 0.80f, torso.z};
        push_ellipsoid(op_v, op_i, head, {0.30f, 0.30f, 0.29f}, {0,0,0}, 12, 6, dark, tele_em);
        push_ellipsoid(op_v, op_i, {head.x + f * 0.22f, head.y + 0.02f, head.z}, {0.12f, 0.075f, 0.22f}, {0,0,0}, 8, 4, {1,0.3f,0.7f,0.08f}, core_em);
        push_limb(op_v, op_i, {head.x + f * 0.12f, head.y + 0.22f, head.z + 0.14f}, {head.x + f * 0.30f, head.y + 0.78f, head.z + 0.34f}, 0.065f, 0.018f, {1,0.2f,0.6f,0.08f}, core_em);
        push_limb(op_v, op_i, {head.x + f * 0.12f, head.y + 0.22f, head.z - 0.14f}, {head.x + f * 0.30f, head.y + 0.78f, head.z - 0.34f}, 0.065f, 0.018f, {1,0.2f,0.6f,0.08f}, core_em);

        if (boss_cape && boss_cape->initialized) {
            for (int i = 0; i < ClothChain::kNodes - 1; ++i) {
                push_limb(op_v, op_i, boss_cape->pos[i], boss_cape->pos[i + 1], 0.15f - i * 0.018f, 0.13f - i * 0.018f,
                          {0.34f, 0.08f, 0.16f, 0.50f}, {boss_phase2 ? 0.6f : 0.15f, 0.05f, 0.10f, 2.0f});
            }
        }
        Vec3f hand{torso.x + f * 0.58f, torso.y + (telegraph > 0.05f ? 0.58f : -0.10f), torso.z + 0.32f};
        Vec3f tip{hand.x + f * (telegraph > 0.05f ? 0.45f : 2.25f), hand.y + (telegraph > 0.05f ? 1.90f : 0.78f), hand.z + 0.12f};
        push_limb(op_v, op_i, {torso.x, torso.y + 0.35f, torso.z + 0.52f}, hand, 0.14f, 0.11f, plate, tele_em);
        push_limb(op_v, op_i, hand, tip, 0.068f, 0.020f, {1.0f, 0.78f, 0.92f, 0.05f}, blade_em);
    }
}

// === TRUE 3D CYBERPUNK RAINY HARBOR ENVIRONMENT + SCULPTED RIGID-BODY CRATES/BARRELS/DEBRIS ===
inline void push_harbor_3d_world(std::vector<Vertex3D>& op_v, std::vector<uint32_t>& op_i,
                                 std::vector<Vertex3D>& fx_v, std::vector<uint32_t>& fx_i,
                                 const Physics3DWorld& phys) {
    // 1. Wide Wet Concrete & Iron-Grate 3D Pier Deck (matType 0 = wet dock with dynamic ripples!)
    for (int gx = -9; gx <= 9; ++gx) {
        for (int gz = -3; gz <= 2; ++gz) {
            bool grate = (gz == 0 && (gx & 1) == 0);
            float s = grate ? 0.08f : (((gx + gz) & 1) ? 0.13f : 0.10f);
            float rough = grate ? 0.26f : 0.10f;
            push_obox(op_v, op_i, {gx * 2.0f, -0.25f, gz * 2.0f}, {0.992f, 0.25f, 0.992f}, {0,0,0},
                      {s * 0.92f, s * 1.02f, s * 1.18f, rough}, {0, 0, 0, 0.0f});
        }
    }
    // Foreground raised pier concrete curb & yellow hazard stripes
    push_obox(op_v, op_i, {0.0f, 0.04f, 4.6f}, {20.0f, 0.16f, 0.42f}, {0,0,0}, {0.14f, 0.16f, 0.20f, 0.45f}, {0,0,0,4});
    for (int i = -6; i <= 6; ++i) {
        push_obox(op_v, op_i, {i * 2.8f, 0.21f, 4.42f}, {0.65f, 0.02f, 0.10f}, {0,0,0}, {0.82f, 0.62f, 0.12f, 0.38f}, {0.10f, 0.08f, 0.01f, 4});
    }
    // Real 10-Sided Cylindrical Cast-Iron Mooring Bollards with Glowing Neon Caps!
    for (int i = -4; i <= 4; ++i) {
        float x = i * 4.4f;
        push_cylinder(op_v, op_i, {x, 0.06f, 3.85f}, 0.28f, 0.25f, 0.06f, {0,0,0}, 10, {0.12f, 0.14f, 0.18f, 0.34f}, {0,0,0,2});
        push_cylinder(op_v, op_i, {x, 0.36f, 3.85f}, 0.18f, 0.16f, 0.32f, {0,0,0}, 10, {0.16f, 0.18f, 0.23f, 0.28f}, {0,0,0,2});
        push_cylinder(op_v, op_i, {x, 0.70f, 3.85f}, 0.23f, 0.21f, 0.06f, {0,0,0}, 10, {0.20f, 0.22f, 0.26f, 0.22f},
                      (i & 1) ? Vec4f{1.5f, 0.14f, 0.78f, 2} : Vec4f{0.10f, 1.6f, 2.0f, 2});
    }

    // 2. Reflective Harbor Bay Water Plane behind the pier
    push_obox(op_v, op_i, {0.0f, -0.65f, -15.5f}, {32.0f, 0.15f, 11.0f}, {0,0,0}, {0.02f, 0.06f, 0.11f, 0.04f}, {0.0, 0.015f, 0.03f, 1.0f});

    // 3. Midground 3D Stacked Shipping Containers & Glowing Ramen Kiosk!
    auto add_container = [&](Vec3f c, Vec3f hs, Vec4f col) {
        push_obox(op_v, op_i, c, hs, {0,0,0}, col, {0,0,0,4});
        for (float rx = -hs.x + 0.45f; rx < hs.x - 0.3f; rx += 0.65f) {
            push_obox(op_v, op_i, {c.x + rx, c.y, c.z + hs.z + 0.04f}, {0.08f, hs.y * 0.92f, 0.05f}, {0,0,0}, {col.x*0.82f, col.y*0.82f, col.z*0.82f, col.w}, {0,0,0,4});
        }
    };
    add_container({-8.2f, 1.35f, -4.6f}, {2.6f, 1.35f, 1.25f}, {0.09f, 0.22f, 0.32f, 0.44f});
    add_container({-8.0f, 4.05f, -4.8f}, {2.4f, 1.35f, 1.20f}, {0.32f, 0.11f, 0.19f, 0.48f});
    add_container({ 1.2f, 1.35f, -5.2f}, {2.8f, 1.35f, 1.25f}, {0.12f, 0.20f, 0.26f, 0.46f});
    add_container({ 1.2f, 4.05f, -5.2f}, {2.8f, 1.35f, 1.25f}, {0.09f, 0.26f, 0.34f, 0.44f});
    add_container({ 9.2f, 1.35f, -4.6f}, {2.6f, 1.35f, 1.25f}, {0.24f, 0.15f, 0.13f, 0.50f});
    // Cyber Noodle Kiosk with rounded glowing Japanese Chochin Lanterns & Neon Sign!
    push_obox(op_v, op_i, {3.8f, 0.95f, -3.6f}, {1.6f, 0.95f, 0.9f}, {0,0,0}, {0.15f, 0.14f, 0.18f, 0.48f}, {0,0,0,4});
    push_obox(op_v, op_i, {3.8f, 2.25f, -3.2f}, {1.85f, 0.14f, 1.15f}, {0.22f, 0, 0}, {0.13f, 0.22f, 0.28f, 0.42f}, {0,0,0,4});
    push_obox(op_v, op_i, {2.8f, 1.85f, -2.5f}, {0.55f, 0.24f, 0.06f}, {0,0,0}, {1.0f, 0.2f, 0.8f, 0.1f}, {2.8f, 0.30f, 2.0f, 4});
    for (int i = 0; i < 3; ++i) {
        push_ellipsoid(op_v, op_i, {3.5f + i * 0.65f, 1.82f, -2.45f}, {0.15f, 0.22f, 0.15f}, {0,0,0}, 10, 5,
                       {1.0f, 0.68f, 0.22f, 0.12f}, {3.0f, 1.35f, 0.28f, 4});
    }

    // 4. Cylindrical Steel Harbor Streetlamps + Volumetric Rain-Cone Light Beams!
    const float lamp_x[3] = {-7.5f, 0.0f, 7.5f};
    for (int i = 0; i < 3; ++i) {
        float lx = lamp_x[i];
        push_cylinder(op_v, op_i, {lx, 3.2f, -3.2f}, 0.13f, 0.09f, 3.2f, {0,0,0}, 10, {0.18f, 0.20f, 0.24f, 0.26f}, {0,0,0,2});
        push_cylinder(op_v, op_i, {lx, 6.3f, -2.35f}, 0.08f, 0.07f, 0.95f, {1.57f, 0, 0}, 8, {0.18f, 0.20f, 0.24f, 0.26f}, {0,0,0,2});
        Vec4f lem = (i == 1) ? Vec4f{0.25f, 2.4f, 3.0f, 4} : Vec4f{2.6f, 2.0f, 1.25f, 4};
        push_obox(op_v, op_i, {lx, 6.18f, -1.6f}, {0.34f, 0.08f, 0.24f}, {0,0,0}, {1,1,1,0.1f}, lem);
        Vec4f cone_col = (i == 1) ? Vec4f{0.16f, 0.85f, 1.0f, 0.12f} : Vec4f{0.85f, 0.90f, 1.0f, 0.10f};
        push_volumetric_cone(fx_v, fx_i, {lx, 6.15f, -1.6f}, 6.15f, 0.22f, 2.90f, cone_col);
    }

    // 5. Distant 3D Harbor Gantry Cranes & Cyberpunk Megacity Skyline
    push_obox(op_v, op_i, {-10.5f, 5.5f, -13.5f}, {0.42f, 5.5f, 0.42f}, {0,0,-0.08f}, {0.26f, 0.15f, 0.13f, 0.52f}, {0,0,0,4});
    push_obox(op_v, op_i, {-7.2f,  5.5f, -13.5f}, {0.42f, 5.5f, 0.42f}, {0,0, 0.08f}, {0.26f, 0.15f, 0.13f, 0.52f}, {0,0,0,4});
    push_obox(op_v, op_i, {-8.2f, 10.6f, -13.5f}, {6.8f,  0.48f, 0.55f}, {0,0, 0.05f}, {0.30f, 0.17f, 0.14f, 0.50f}, {0,0,0,4});
    for (int i = -6; i <= 6; ++i) {
        float h = 9.0f + ((i * 7 + 19) & 3) * 3.8f;
        float z = -22.0f - (std::abs(i) % 3) * 4.5f;
        push_obox(op_v, op_i, {i * 4.2f, h * 0.5f - 1.0f, z}, {1.65f, h * 0.5f, 1.6f}, {0,0,0}, {0.05f, 0.07f, 0.12f, 0.55f}, {0,0,0,4});
        if ((i & 1) == 0) {
            Vec4f neon = (i % 4 == 0) ? Vec4f{0.12f, 2.0f, 2.6f, 4} : Vec4f{2.5f, 0.22f, 1.35f, 4};
            push_obox(op_v, op_i, {i * 4.2f, h * 0.62f, z + 1.65f}, {1.15f, 0.42f, 0.08f}, {0,0,0}, {1,1,1,0.1f}, neon);
        }
    }

    // Quaternion-oriented rigid-body helpers (exact Jolt Physics 3D quaternion rotation!)
    auto push_obox_q = [&](Vec3f center, Vec3f hs, Quatf q, Vec4f col_rough, Vec4f em_mat) {
        struct Face { Vec3f n; Vec3f v[4]; };
        const Face faces[6] = {
            {{0, 1, 0},  {{-hs.x, hs.y, hs.z}, {hs.x, hs.y, hs.z}, {hs.x, hs.y, -hs.z}, {-hs.x, hs.y, -hs.z}}},
            {{0, 0, 1},  {{-hs.x, -hs.y, hs.z}, {hs.x, -hs.y, hs.z}, {hs.x, hs.y, hs.z}, {-hs.x, hs.y, hs.z}}},
            {{0, 0, -1}, {{hs.x, -hs.y, -hs.z}, {-hs.x, -hs.y, -hs.z}, {-hs.x, hs.y, -hs.z}, {hs.x, hs.y, -hs.z}}},
            {{-1, 0, 0}, {{-hs.x, -hs.y, -hs.z}, {-hs.x, -hs.y, hs.z}, {-hs.x, hs.y, hs.z}, {-hs.x, hs.y, -hs.z}}},
            {{1, 0, 0},  {{hs.x, -hs.y, hs.z}, {hs.x, -hs.y, -hs.z}, {hs.x, hs.y, -hs.z}, {hs.x, hs.y, hs.z}}},
            {{0, -1, 0}, {{-hs.x, -hs.y, -hs.z}, {hs.x, -hs.y, -hs.z}, {hs.x, -hs.y, hs.z}, {-hs.x, -hs.y, hs.z}}}
        };
        const float uvs[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
        for (const auto& f : faces) {
            uint32_t base = static_cast<uint32_t>(op_v.size());
            Vec3f n = quat_rotate(q, f.n);
            for (int i = 0; i < 4; ++i) {
                Vec3f p = quat_rotate(q, f.v[i]);
                Vertex3D v{};
                v.pos[0] = center.x + p.x; v.pos[1] = center.y + p.y; v.pos[2] = center.z + p.z;
                v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
                v.uv[0] = uvs[i][0]; v.uv[1] = uvs[i][1];
                v.color[0] = col_rough.x; v.color[1] = col_rough.y; v.color[2] = col_rough.z; v.color[3] = col_rough.w;
                v.emission[0] = em_mat.x; v.emission[1] = em_mat.y; v.emission[2] = em_mat.z; v.emission[3] = em_mat.w;
                op_v.push_back(v);
            }
            op_i.insert(op_i.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
        }
    };

    auto push_cyl_q = [&](Vec3f center, float rad, float hh, Quatf q, int segs, Vec4f col_rough, Vec4f em_mat) {
        const float kTwoPi = 6.2831853f;
        for (int i = 0; i < segs; ++i) {
            float u0 = static_cast<float>(i) / static_cast<float>(segs);
            float u1 = static_cast<float>(i + 1) / static_cast<float>(segs);
            float a0 = u0 * kTwoPi, a1 = u1 * kTwoPi;
            float c0 = std::cos(a0), s0 = std::sin(a0), c1 = std::cos(a1), s1 = std::sin(a1);
            Vec3f lp[4] = {{c0*rad, -hh, s0*rad}, {c1*rad, -hh, s1*rad}, {c1*rad, hh, s1*rad}, {c0*rad, hh, s0*rad}};
            Vec3f ln[4] = {{c0, 0, s0}, {c1, 0, s1}, {c1, 0, s1}, {c0, 0, s0}};
            float uv[4][2] = {{u0, 1}, {u1, 1}, {u1, 0}, {u0, 0}};
            uint32_t base = static_cast<uint32_t>(op_v.size());
            for (int k = 0; k < 4; ++k) {
                Vec3f p = quat_rotate(q, lp[k]);
                Vec3f n = quat_rotate(q, ln[k]);
                Vertex3D v{};
                v.pos[0] = center.x + p.x; v.pos[1] = center.y + p.y; v.pos[2] = center.z + p.z;
                v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
                v.uv[0] = uv[k][0]; v.uv[1] = uv[k][1];
                v.color[0] = col_rough.x; v.color[1] = col_rough.y; v.color[2] = col_rough.z; v.color[3] = col_rough.w;
                v.emission[0] = em_mat.x; v.emission[1] = em_mat.y; v.emission[2] = em_mat.z; v.emission[3] = em_mat.w;
                op_v.push_back(v);
            }
            op_i.insert(op_i.end(), {base, base + 2, base + 1, base, base + 3, base + 2});
        }
        auto cap = [&](float y, bool top) {
            Vec3f n = quat_rotate(q, {0, top ? 1.0f : -1.0f, 0});
            uint32_t ci = static_cast<uint32_t>(op_v.size());
            Vec3f cp = quat_rotate(q, {0, y, 0});
            Vertex3D cv{};
            cv.pos[0] = center.x + cp.x; cv.pos[1] = center.y + cp.y; cv.pos[2] = center.z + cp.z;
            cv.normal[0] = n.x; cv.normal[1] = n.y; cv.normal[2] = n.z;
            cv.uv[0] = 0.5f; cv.uv[1] = 0.5f;
            cv.color[0] = col_rough.x; cv.color[1] = col_rough.y; cv.color[2] = col_rough.z; cv.color[3] = col_rough.w;
            cv.emission[0] = em_mat.x; cv.emission[1] = em_mat.y; cv.emission[2] = em_mat.z; cv.emission[3] = em_mat.w;
            op_v.push_back(cv);
            for (int i = 0; i <= segs; ++i) {
                float a = (static_cast<float>(i) / static_cast<float>(segs)) * kTwoPi;
                Vec3f p = quat_rotate(q, {std::cos(a) * rad, y, std::sin(a) * rad});
                Vertex3D v = cv;
                v.pos[0] = center.x + p.x; v.pos[1] = center.y + p.y; v.pos[2] = center.z + p.z;
                op_v.push_back(v);
            }
            for (int i = 0; i < segs; ++i) {
                if (top) op_i.insert(op_i.end(), {ci, ci + 1u + static_cast<uint32_t>(i + 1), ci + 1u + static_cast<uint32_t>(i)});
                else     op_i.insert(op_i.end(), {ci, ci + 1u + static_cast<uint32_t>(i), ci + 1u + static_cast<uint32_t>(i + 1)});
            }
        };
        cap( hh, true);
        cap(-hh, false);
    };

    // 6. REAL JOLT PHYSICS v5.2.0 Stacked 3D Rigid-Body Wooden Crates & Cylindrical Steel Fuel Barrels!
    for (const auto& p : phys.props) {
        if (!p.alive) continue;
        if (p.kind == 0) {
            push_obox_q({p.x, p.y, p.z}, {p.half_w * 0.96f, p.half_h * 0.96f, p.half_d * 0.96f}, p.rot,
                        {0.44f, 0.27f, 0.14f, 0.66f}, {0, 0, 0, 3.0f});
            push_obox_q({p.x, p.y, p.z}, {p.half_w * 1.02f, p.half_h * 0.18f, p.half_d * 1.02f}, p.rot,
                        {0.20f, 0.22f, 0.26f, 0.30f}, {0, 0, 0, 2.0f});
        } else {
            float rad = p.half_w;
            push_cyl_q({p.x, p.y, p.z}, rad, p.half_h, p.rot, 12,
                       {0.78f, 0.12f, 0.09f, 0.24f}, {0.16f, 0.02f, 0.01f, 2.0f});
            push_cyl_q({p.x, p.y, p.z}, rad * 1.05f, p.half_h * 0.18f, p.rot, 12,
                       {1.0f, 0.70f, 0.10f, 0.18f}, {1.6f, 0.72f, 0.08f, 2.0f});
            Vec3f off_top = quat_rotate(p.rot, {0.0f,  p.half_h * 0.90f, 0.0f});
            Vec3f off_bot = quat_rotate(p.rot, {0.0f, -p.half_h * 0.90f, 0.0f});
            push_cyl_q({p.x + off_top.x, p.y + off_top.y, p.z + off_top.z}, rad * 1.06f, 0.045f, p.rot, 12,
                       {0.22f, 0.24f, 0.28f, 0.22f}, {0, 0, 0, 2.0f});
            push_cyl_q({p.x + off_bot.x, p.y + off_bot.y, p.z + off_bot.z}, rad * 1.06f, 0.045f, p.rot, 12,
                       {0.22f, 0.24f, 0.28f, 0.22f}, {0, 0, 0, 2.0f});
        }
    }

    // 7. REAL JOLT PHYSICS Ragdoll KO Corpses (armored torso, glowing visor helmet, cylindrical cyber-limbs bouncing off wet concrete!)
    for (const auto& rg : phys.ragdolls) {
        if (rg.hy > rg.hx * 1.75f && rg.hx <= 0.14f) {
            push_cyl_q({rg.x, rg.y, rg.z}, rg.hx * 1.05f, rg.hy, rg.rot, 8,
                       {rg.r, rg.g, rg.b, 0.24f}, {rg.er, rg.eg, rg.eb, 2.0f});
        } else if (rg.hx > 0.24f && rg.hy > 0.26f) {
            // Armored chestplate + glowing reactor strip
            push_obox_q({rg.x, rg.y, rg.z}, {rg.hx, rg.hy, rg.hz}, rg.rot,
                        {rg.r, rg.g, rg.b, 0.26f}, {rg.er * 0.4f, rg.eg * 0.4f, rg.eb * 0.4f, 2.0f});
            push_obox_q({rg.x, rg.y, rg.z}, {rg.hx * 1.06f, rg.hy * 0.22f, rg.hz * 1.06f}, rg.rot,
                        {0.92f, 0.85f, 1.0f, 0.10f}, {rg.er * 1.6f + 0.5f, rg.eg * 1.6f + 0.15f, rg.eb * 1.6f + 0.8f, 2.0f});
        } else {
            // Helmet / core sphere-cylinder
            push_cyl_q({rg.x, rg.y, rg.z}, rg.hx * 1.08f, rg.hy * 0.92f, rg.rot, 10,
                       {rg.r, rg.g, rg.b, 0.20f}, {rg.er, rg.eg, rg.eb, 2.0f});
        }
    }

    // 8. REAL JOLT PHYSICS Tumbling Dynamic 3D Debris & Directional Hit Sparks!
    for (const auto& d : phys.debris) {
        push_obox_q({d.x, d.y, d.z}, {d.size, d.size * 0.65f, d.size * 0.85f}, d.rot,
                    {d.r, d.g, d.b, 0.40f}, {d.r * d.emissive, d.g * d.emissive, d.b * d.emissive, 2.0f});
    }
}

// Razor-Sharp 3D KOF Contact Impact Cross-Star Flash + Radial Impact Spikes + Golden Shockwave Ring!
inline void push_impact_star_3d(std::vector<Vertex3D>& fx_v, std::vector<uint32_t>& fx_i,
                                Vec3f c, float dir_x, float dir_y, float u, float scale, bool heavy) {
    u = std::clamp(u, 0.0f, 1.0f);
    float fade = (1.0f - u) * (1.0f - u * 0.35f);
    if (fade <= 0.02f) return;

    auto push_quad = [&](Vec3f a, Vec3f b, float hw, Vec4f col, float shape) {
        Vec3f d{b.x - a.x, b.y - a.y, 0.0f};
        float len = std::hypot(d.x, d.y);
        if (len < 1e-4f) return;
        float nx = -d.y / len * hw;
        float ny =  d.x / len * hw;
        uint32_t base = static_cast<uint32_t>(fx_v.size());
        const Vec3f pts[4] = {
            {a.x - nx, a.y - ny, c.z}, {b.x - nx, b.y - ny, c.z},
            {b.x + nx, b.y + ny, c.z}, {a.x + nx, a.y + ny, c.z}
        };
        const float uvs[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        for (int k = 0; k < 4; ++k) {
            Vertex3D v{};
            v.pos[0] = pts[k].x; v.pos[1] = pts[k].y; v.pos[2] = pts[k].z;
            v.normal[2] = 1.0f;
            v.uv[0] = uvs[k][0]; v.uv[1] = uvs[k][1];
            v.color[0] = col.x; v.color[1] = col.y; v.color[2] = col.z; v.color[3] = col.w;
            v.emission[0] = shape;
            fx_v.push_back(v);
        }
        fx_i.insert(fx_i.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    };

    // 1. Expanding golden-white or electric-cyan contact shockwave ring (shape = 1)
    float ring_r = (0.38f + u * (heavy ? 1.85f : 1.15f)) * scale;
    Vec4f ring_col = heavy ? Vec4f{1.0f, 0.88f, 0.34f, fade * 1.15f}
                           : Vec4f{0.35f, 0.96f, 1.0f, fade * 1.05f};
    push_quad({c.x - ring_r, c.y, c.z}, {c.x + ring_r, c.y, c.z}, ring_r, ring_col, 1.0f);

    // 2. Razor-sharp 4-point KOF Cross-Star Flash aligned to impact direction (shape = 0)
    float base_ang = std::atan2(dir_y, (std::fabs(dir_x) > 0.05f ? dir_x : 1.0f));
    float main_len = (0.85f + u * (heavy ? 1.55f : 0.95f)) * scale;
    float cross_len = main_len * 0.72f;
    float w_main = (heavy ? 0.24f : 0.16f) * (1.0f - u * 0.55f) * scale;
    Vec4f star_col = heavy ? Vec4f{1.0f, 0.95f, 0.58f, fade * 1.35f}
                           : Vec4f{0.78f, 0.98f, 1.0f, fade * 1.25f};

    auto add_ray = [&](float ang, float half_len, float hw, Vec4f col) {
        float ca = std::cos(ang), sa = std::sin(ang);
        push_quad({c.x - ca * half_len, c.y - sa * half_len, c.z + 0.04f},
                  {c.x + ca * half_len, c.y + sa * half_len, c.z + 0.04f}, hw, col, 0.0f);
    };
    add_ray(base_ang, main_len, w_main, star_col);
    add_ray(base_ang + 1.5708f, cross_len, w_main * 0.82f, star_col);

    // 3. Directional high-velocity radial impact spikes bursting forward from contact point!
    const int n_spikes = heavy ? 5 : 3;
    for (int s = 0; s < n_spikes; ++s) {
        float frac = (static_cast<float>(s) - (n_spikes - 1) * 0.5f) / std::max(1.0f, (n_spikes - 1) * 0.5f);
        float ang = base_ang + frac * 1.05f;
        float r0 = (0.18f + u * 0.55f) * scale;
        float r1 = (0.65f + u * (heavy ? 2.15f : 1.35f)) * scale;
        Vec4f spk_col = heavy ? Vec4f{1.0f, 0.62f, 0.18f, fade * 1.1f}
                              : Vec4f{0.22f, 0.94f, 1.0f, fade * 1.05f};
        push_quad({c.x + std::cos(ang) * r0, c.y + std::sin(ang) * r0, c.z + 0.06f},
                  {c.x + std::cos(ang) * r1, c.y + std::sin(ang) * r1, c.z + 0.06f},
                  0.10f * (1.0f - u * 0.6f) * scale, spk_col, 0.0f);
    }
}

// Attaches KAI-09's Verlet Physics Scarf + Bone-Locked 3D Plasma Katana + 4-Hit Martial-Arts 3D Slash Ribbons!
inline void push_hero_glb_addons(std::vector<Vertex3D>& op_v, std::vector<uint32_t>& op_i,
                                 std::vector<Vertex3D>& fx_v, std::vector<uint32_t>& fx_i,
                                 Vec3f pos, float facing, int combat_action, float combat_progress,
                                 bool socket_valid, Vec3f hand_pos, Vec3f blade_dir,
                                 const Physics3DWorld& phys, float elapsed) {
    const float f = facing;

    // 5-Node Verlet Physics Scarf anchored to GLB hero's neck/collar
    for (int i = 0; i < ClothChain::kNodes - 1; ++i) {
        float r0 = 0.088f - i * 0.014f;
        float r1 = 0.088f - (i + 1) * 0.014f;
        push_limb(op_v, op_i, phys.hero_scarf.pos[i], phys.hero_scarf.pos[i + 1], r0, r1,
                  {0.10f, 0.52f, 0.78f, 0.36f}, {0.06f, 0.55f, 0.82f, 2.0f});
    }

    // Bone-Locked 3D Plasma Katana gripped directly in mixamorig:RightHand!
    Vec3f hpos = socket_valid ? hand_pos : Vec3f{pos.x + f * 0.35f, pos.y + 1.25f, pos.z + 0.25f};
    Vec3f bdir = socket_valid ? blade_dir : Vec3f{f, 0.1f, 0.0f};
    if (combat_action == 0) {
        // Low-guard KOF Iaido ready angle!
        float breath = std::sin(elapsed * 4.2f) * 0.06f;
        bdir = {f * 0.86f, -0.42f + breath, 0.24f};
    } else if (combat_action == 6) {
        // Vertical parry brace guard blade locked diagonally across chest!
        bdir = {f * 0.24f, 0.94f, 0.16f};
    } else if (combat_action == 7) {
        // Aerodynamic sprint dash — blade trailed sleekly behind!
        bdir = {-f * 0.88f, -0.35f, 0.22f};
    } else {
        // Blend real ozz-animated forearm direction with crisp side-view blade silhouette for all 5 strikes!
        float y_bias = 0.06f;
        if (combat_action == 2) y_bias = 0.28f;       // Reverse rising diagonal
        else if (combat_action == 3) y_bias = 0.82f;  // Shoryuken Dragon Uppercut skyward!
        else if (combat_action == 4) y_bias = (combat_progress < 0.25f) ? 0.72f : -0.68f; // Earth Breaker overhead->crater!
        bdir.x = bdir.x * 0.72f + f * 0.58f;
        bdir.y = bdir.y * 0.75f + y_bias;
        float bl = std::sqrt(bdir.x*bdir.x + bdir.y*bdir.y + bdir.z*bdir.z);
        if (bl > 1e-4f) { bdir.x /= bl; bdir.y /= bl; bdir.z /= bl; }
    }
    const float blade_len = (combat_action == 4) ? 1.82f : ((combat_action == 3) ? 1.66f : 1.50f);
    Vec3f tip{hpos.x + bdir.x * blade_len, hpos.y + bdir.y * blade_len, hpos.z + bdir.z * blade_len};

    // Metallic tsuba crossguard + blazing plasma katana blade!
    push_ellipsoid(op_v, op_i, hpos, {0.088f, 0.088f, 0.088f}, {0,0,0}, 8, 4, {0.32f, 0.40f, 0.52f, 0.18f}, {0,0,0,2});
    Vec4f blade_em = (combat_action == 3) ? Vec4f{0.35f, 2.8f, 4.4f, 2.0f} :
                     (combat_action == 4) ? Vec4f{2.8f, 2.2f, 4.2f, 2.0f} :
                     (combat_action == 6) ? Vec4f{2.6f, 2.2f, 0.65f, 2.0f} : Vec4f{0.38f, 2.9f, 3.8f, 2.0f};
    push_limb(op_v, op_i, hpos, tip, 0.048f, 0.014f, {0.84f, 0.98f, 1.0f, 0.05f}, blade_em);

    // Volumetric 3D Slash Ribbons synced STRICTLY to Active Strike frames for all 5 attacks!
    if (combat_action >= 1 && combat_action <= 5 &&
        combat_progress >= 0.15f && combat_progress <= 0.78f) {
        float fade = 1.0f - std::fabs((combat_progress - 0.42f) / 0.38f);
        fade = std::clamp(fade, 0.25f, 1.0f);
        if (combat_action == 1) {
            // Hit 1 (Iaido Cross-Slash): Razor horizontal cyan-white arc
            push_slash_arc_3d(fx_v, fx_i, {pos.x + f * 0.36f, pos.y + 1.24f, pos.z}, f, 2.15f, -0.48f, 0.58f, {0.18f, 0.96f, 1.0f, 0.95f * fade});
        } else if (combat_action == 2) {
            // Hit 2 (Reverse Diagonal Backhand): Rising electric-cyan crescent
            push_slash_arc_3d(fx_v, fx_i, {pos.x + f * 0.38f, pos.y + 1.28f, pos.z}, f, 2.28f, -0.78f, 1.10f, {0.26f, 0.92f, 1.0f, 0.98f * fade});
        } else if (combat_action == 3) {
            // Hit 3 (Shoryuken Dragon Uppercut): Soaring vertical cyan-violet dragon spiral + twin rising arc!
            push_slash_arc_3d(fx_v, fx_i, {pos.x + f * 0.36f, pos.y + 1.22f, pos.z}, f, 2.55f, -0.72f, 1.78f, {0.35f, 0.82f, 1.0f, 1.0f * fade});
            push_slash_arc_3d(fx_v, fx_i, {pos.x + f * 0.52f, pos.y + 1.48f, pos.z + 0.12f}, f, 1.85f, 0.10f, 1.85f, {0.72f, 0.48f, 1.0f, 0.88f * fade});
        } else if (combat_action == 4) {
            // Hit 4 (Earth-Breaker Overhead Slam): Massive golden-cyan earth-splitting overhead crescent!
            push_slash_arc_3d(fx_v, fx_i, {pos.x + f * 0.45f, pos.y + 1.38f, pos.z}, f, 2.85f, -1.25f, 1.75f, {1.0f, 0.86f, 0.38f, 1.0f * fade});
            push_slash_arc_3d(fx_v, fx_i, {pos.x + f * 0.40f, pos.y + 1.32f, pos.z + 0.10f}, f, 2.35f, -1.10f, 1.55f, {0.25f, 0.96f, 1.0f, 0.92f * fade});
        } else {
            // Hit 5 (Air Juggle Spin Slash): Crisp mid-air horizontal ring arc!
            push_slash_arc_3d(fx_v, fx_i, {pos.x + f * 0.30f, pos.y + 1.25f, pos.z}, f, 2.25f, -0.95f, 0.95f, {0.22f, 0.98f, 1.0f, 0.96f * fade});
        }
    }
}

} // namespace mesh3d

} // namespace adrenoforge
