#include "adrenoforge/adreno_vk_hw.hpp"

#ifndef ADRENOFORGE_HAS_VULKAN

namespace adrenoforge {
bool AdrenoRealVulkanRenderer::run_cartridge_on_hardware(
    const LoadedCartridge&, const std::string&, uint32_t, uint32_t, uint32_t,
    bool, bool, const std::string&, RealGpuBenchResult&, std::string& out_error
) {
    out_error = "Built without ADRENOFORGE_ENABLE_VULKAN=ON";
    return false;
}
bool AdrenoRealVulkanRenderer::run_live_console_server(
    const std::vector<LoadedCartridge>&, const std::string&, uint32_t, uint32_t,
    uint16_t, bool, std::string& out_error
) {
    out_error = "Built without ADRENOFORGE_ENABLE_VULKAN=ON";
    return false;
}
} // namespace adrenoforge

#else

#include <vulkan/vulkan.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

namespace adrenoforge {

namespace {

#define VK_CHECK(expr, msg)                                                         \
    do {                                                                            \
        VkResult _r = (expr);                                                       \
        if (_r != VK_SUCCESS) {                                                     \
            out_error = std::string(msg) + " (VkResult=" + std::to_string(_r) + ")";\
            return false;                                                           \
        }                                                                           \
    } while (0)

struct Vec3f { float x, y, z; };
struct Vec4f { float x, y, z, w; };

struct Mat4 {
    float m[16]{};
    static Mat4 identity() {
        Mat4 r{};
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }
    static Mat4 mul(const Mat4& a, const Mat4& b) {
        Mat4 r{};
        for (int c = 0; c < 4; ++c)
            for (int row = 0; row < 4; ++row)
                for (int k = 0; k < 4; ++k)
                    r.m[c * 4 + row] += a.m[k * 4 + row] * b.m[c * 4 + k];
        return r;
    }
    static Mat4 perspective(float fovy_rad, float aspect, float zn, float zf) {
        Mat4 r{};
        float f = 1.0f / std::tan(fovy_rad * 0.5f);
        r.m[0] = f / aspect;
        r.m[5] = -f;
        r.m[10] = zf / (zn - zf);
        r.m[11] = -1.0f;
        r.m[14] = (zf * zn) / (zn - zf);
        return r;
    }
    static Mat4 look_at(Vec3f eye, Vec3f center, Vec3f up) {
        auto sub = [](Vec3f a, Vec3f b) { return Vec3f{a.x - b.x, a.y - b.y, a.z - b.z}; };
        auto norm = [](Vec3f v) {
            float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
            return l > 1e-6f ? Vec3f{v.x / l, v.y / l, v.z / l} : Vec3f{0, 0, 1};
        };
        auto cross = [](Vec3f a, Vec3f b) {
            return Vec3f{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
        };
        auto dot = [](Vec3f a, Vec3f b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
        Vec3f f = norm(sub(center, eye));
        Vec3f s = norm(cross(f, up));
        Vec3f u = cross(s, f);
        Mat4 r = identity();
        r.m[0] = s.x;  r.m[4] = s.y;  r.m[8]  = s.z;  r.m[12] = -dot(s, eye);
        r.m[1] = u.x;  r.m[5] = u.y;  r.m[9]  = u.z;  r.m[13] = -dot(u, eye);
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; r.m[14] = dot(f, eye);
        return r;
    }
    static Mat4 inverse(const Mat4& a) {
        const float* m = a.m;
        float inv[16];
        inv[0]  =  m[5]*m[10]*m[15] - m[5]*m[11]*m[14] - m[9]*m[6]*m[15] + m[9]*m[7]*m[14] + m[13]*m[6]*m[11] - m[13]*m[7]*m[10];
        inv[4]  = -m[4]*m[10]*m[15] + m[4]*m[11]*m[14] + m[8]*m[6]*m[15] - m[8]*m[7]*m[14] - m[12]*m[6]*m[11] + m[12]*m[7]*m[10];
        inv[8]  =  m[4]*m[9]*m[15]  - m[4]*m[11]*m[13] - m[8]*m[5]*m[15] + m[8]*m[7]*m[13] + m[12]*m[5]*m[11] - m[12]*m[7]*m[9];
        inv[12] = -m[4]*m[9]*m[14]  + m[4]*m[10]*m[13] + m[8]*m[5]*m[14] - m[8]*m[6]*m[13] - m[12]*m[5]*m[10] + m[12]*m[6]*m[9];
        inv[1]  = -m[1]*m[10]*m[15] + m[1]*m[11]*m[14] + m[9]*m[2]*m[15] - m[9]*m[3]*m[14] - m[13]*m[2]*m[11] + m[13]*m[3]*m[10];
        inv[5]  =  m[0]*m[10]*m[15] - m[0]*m[11]*m[14] - m[8]*m[2]*m[15] + m[8]*m[3]*m[14] + m[12]*m[2]*m[11] - m[12]*m[3]*m[10];
        inv[9]  = -m[0]*m[9]*m[15]  + m[0]*m[11]*m[13] + m[8]*m[1]*m[15] - m[8]*m[3]*m[13] - m[12]*m[1]*m[11] + m[12]*m[3]*m[9];
        inv[13] =  m[0]*m[9]*m[14]  - m[0]*m[10]*m[13] - m[8]*m[1]*m[14] + m[8]*m[2]*m[13] + m[12]*m[1]*m[10] - m[12]*m[2]*m[9];
        inv[2]  =  m[1]*m[6]*m[15]  - m[1]*m[7]*m[14]  - m[5]*m[2]*m[15] + m[5]*m[3]*m[14] + m[13]*m[2]*m[7]  - m[13]*m[3]*m[6];
        inv[6]  = -m[0]*m[6]*m[15]  + m[0]*m[7]*m[14]  + m[4]*m[2]*m[15] - m[4]*m[3]*m[14] - m[12]*m[2]*m[7]  + m[12]*m[3]*m[6];
        inv[10] =  m[0]*m[5]*m[15]  - m[0]*m[7]*m[13]  - m[4]*m[1]*m[15] + m[4]*m[3]*m[13] + m[12]*m[1]*m[7]  - m[12]*m[3]*m[5];
        inv[14] = -m[0]*m[5]*m[14]  + m[0]*m[6]*m[13]  + m[4]*m[1]*m[14] - m[4]*m[2]*m[13] - m[12]*m[1]*m[6]  + m[12]*m[2]*m[5];
        inv[3]  = -m[1]*m[6]*m[11]  + m[1]*m[7]*m[10]  + m[5]*m[2]*m[11] - m[5]*m[3]*m[10] - m[9]*m[2]*m[7]   + m[9]*m[3]*m[6];
        inv[7]  =  m[0]*m[6]*m[11]  - m[0]*m[7]*m[10]  - m[4]*m[2]*m[11] + m[4]*m[3]*m[10] + m[8]*m[2]*m[7]   - m[8]*m[3]*m[6];
        inv[11] = -m[0]*m[5]*m[11]  + m[0]*m[7]*m[9]   + m[4]*m[1]*m[11] - m[4]*m[3]*m[9]  - m[8]*m[1]*m[7]   + m[8]*m[3]*m[5];
        inv[15] =  m[0]*m[5]*m[10]  - m[0]*m[6]*m[9]   - m[4]*m[1]*m[10] + m[4]*m[2]*m[9]  + m[8]*m[1]*m[6]   - m[8]*m[2]*m[5];
        float det = m[0]*inv[0] + m[1]*inv[4] + m[2]*inv[8] + m[3]*inv[12];
        Mat4 r{};
        if (std::fabs(det) < 1e-8f) return identity();
        float inv_det = 1.0f / det;
        for (int i = 0; i < 16; ++i) r.m[i] = inv[i] * inv_det;
        return r;
    }
};

struct Vertex {
    float pos[3];
    float normal[3];
    float uv[2];
    float color[4];
    float emission[4];
};

struct PointLightGPU {
    float pos_radius[4];
    float color_intensity[4];
};

struct SceneUBO {
    Mat4 viewProj;
    Mat4 invViewProj;
    float cameraPosAndTime[4];
    float ambientColor[4];
    float fogColorAndDensity[4];
    float dirLightDir[4];
    float dirLightColor[4];
    float themeParams[4];
    uint32_t lightCountAndPad[4]; // x=lightCount, y=tilesX, z=tilesY, w=screenWidth
    PointLightGPU lights[128];
};

struct ParticleGPU {
    float pos_life[4];
    float vel_scale[4];
    float color[4];
};

struct ParticlePush {
    float gravity_dt[4];
    float bounds_min[4];
    float bounds_max[4];
    uint32_t max_particles;
    float time_sec;
    uint32_t theme_id;
    uint32_t pad;
};

struct ParticleDrawPush {
    Mat4 viewProj;
    float right_vec[4];
    float up_vec[4];
};

struct TileLightListGPU {
    uint32_t count;
    uint32_t indices[31];
};

std::string read_sysfs_string(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return "";
    std::string s;
    std::getline(f, s);
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

int read_sysfs_int(const std::string& path) {
    std::string s = read_sysfs_string(path);
    if (s.empty()) return 0;
    try { return std::stoi(s); } catch (...) { return 0; }
}

bool load_spirv(const std::string& path, std::vector<uint32_t>& out, std::string& err) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f.is_open()) { err = "Missing SPIR-V shader: " + path; return false; }
    auto sz = f.tellg();
    if (sz <= 0 || (sz % 4) != 0) { err = "Invalid SPIR-V size: " + path; return false; }
    f.seekg(0);
    out.resize(static_cast<size_t>(sz) / 4);
    f.read(reinterpret_cast<char*>(out.data()), sz);
    return true;
}

uint32_t find_mem_type(VkPhysicalDevice phys, uint32_t type_bits, VkMemoryPropertyFlags preferred, VkMemoryPropertyFlags fallback) {
    VkPhysicalDeviceMemoryProperties mp{};
    vkGetPhysicalDeviceMemoryProperties(phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((type_bits & (1u << i)) && ((mp.memoryTypes[i].propertyFlags & preferred) == preferred)) return i;
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((type_bits & (1u << i)) && ((mp.memoryTypes[i].propertyFlags & fallback) == fallback)) return i;
    return 0;
}

struct ImageRes {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
};

bool create_image(
    VkPhysicalDevice phys, VkDevice dev, uint32_t w, uint32_t h,
    VkFormat fmt, VkImageUsageFlags usage, VkImageAspectFlags aspect,
    VkSampleCountFlagBits samples, bool transient, ImageRes& out, std::string& out_error
) {
    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = fmt;
    ci.extent = {w, h, 1};
    ci.mipLevels = 1;
    ci.arrayLayers = 1;
    ci.samples = samples;
    ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = usage;
    ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VK_CHECK(vkCreateImage(dev, &ci, nullptr, &out.image), "vkCreateImage failed");

    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(dev, out.image, &req);
    VkMemoryPropertyFlags pref = transient
        ? (VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT)
        : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = find_mem_type(phys, req.memoryTypeBits, pref, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VK_CHECK(vkAllocateMemory(dev, &ai, nullptr, &out.mem), "vkAllocateMemory image failed");
    VK_CHECK(vkBindImageMemory(dev, out.image, out.mem, 0), "vkBindImageMemory failed");

    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = out.image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = fmt;
    vi.subresourceRange = {aspect, 0, 1, 0, 1};
    VK_CHECK(vkCreateImageView(dev, &vi, nullptr, &out.view), "vkCreateImageView failed");
    return true;
}

struct BufferRes {
    VkBuffer buf = VK_NULL_HANDLE;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    void* mapped = nullptr;
};

bool create_buffer(
    VkPhysicalDevice phys, VkDevice dev, VkDeviceSize size,
    VkBufferUsageFlags usage, VkMemoryPropertyFlags props,
    BufferRes& out, std::string& out_error
) {
    VkBufferCreateInfo ci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    ci.size = size;
    ci.usage = usage;
    ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VK_CHECK(vkCreateBuffer(dev, &ci, nullptr, &out.buf), "vkCreateBuffer failed");

    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(dev, out.buf, &req);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = find_mem_type(phys, req.memoryTypeBits, props, props);
    VK_CHECK(vkAllocateMemory(dev, &ai, nullptr, &out.mem), "vkAllocateMemory buffer failed");
    VK_CHECK(vkBindBufferMemory(dev, out.buf, out.mem, 0), "vkBindBufferMemory failed");
    if (props & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) {
        VK_CHECK(vkMapMemory(dev, out.mem, 0, size, 0, &out.mapped), "vkMapMemory failed");
    }
    return true;
}

void push_box(std::vector<Vertex>& verts, std::vector<uint32_t>& idx, Vec3f c, Vec3f hs, Vec4f col, Vec4f em) {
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
        for (int i = 0; i < 4; ++i) {
            Vertex v{};
            v.pos[0] = c.x + f.v[i].x; v.pos[1] = c.y + f.v[i].y; v.pos[2] = c.z + f.v[i].z;
            v.normal[0] = f.n.x; v.normal[1] = f.n.y; v.normal[2] = f.n.z;
            v.uv[0] = uvs[i][0]; v.uv[1] = uvs[i][1];
            v.color[0] = col.x; v.color[1] = col.y; v.color[2] = col.z; v.color[3] = col.w;
            v.emission[0] = em.x; v.emission[1] = em.y; v.emission[2] = em.z; v.emission[3] = em.w;
            verts.push_back(v);
        }
        idx.insert(idx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
}

void push_sprite_quad(std::vector<Vertex>& verts, std::vector<uint32_t>& idx, Vec3f foot_pos, float width, float height, Vec4f tint, float mat_type, bool flip_x = false) {
    uint32_t base = static_cast<uint32_t>(verts.size());
    float hw = width * 0.5f;
    const float corners[4][3] = {
        {foot_pos.x - hw, foot_pos.y,          foot_pos.z},
        {foot_pos.x + hw, foot_pos.y,          foot_pos.z},
        {foot_pos.x + hw, foot_pos.y + height, foot_pos.z},
        {foot_pos.x - hw, foot_pos.y + height, foot_pos.z}
    };
    const float u0 = flip_x ? 1.0f : 0.0f;
    const float u1 = flip_x ? 0.0f : 1.0f;
    const float uvs[4][2] = {{u0, 1}, {u1, 1}, {u1, 0}, {u0, 0}};
    for (int i = 0; i < 4; ++i) {
        Vertex v{};
        v.pos[0] = corners[i][0]; v.pos[1] = corners[i][1]; v.pos[2] = corners[i][2];
        v.normal[0] = 0.0f; v.normal[1] = 0.25f; v.normal[2] = 0.968f;
        v.uv[0] = uvs[i][0]; v.uv[1] = uvs[i][1];
        v.color[0] = tint.x; v.color[1] = tint.y; v.color[2] = tint.z; v.color[3] = tint.w;
        v.emission[0] = 0.0f; v.emission[1] = 0.0f; v.emission[2] = 0.0f; v.emission[3] = mat_type;
        verts.push_back(v);
    }
    idx.insert(idx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
}

uint32_t theme_id_from_cart(const LoadedCartridge& cart) {
    if (cart.meta.theme.find("crypt") != std::string::npos || cart.meta.theme.find("fantasy") != std::string::npos) return 1;
    if (cart.meta.theme.find("lantern") != std::string::npos || cart.meta.theme.find("eastern") != std::string::npos) return 2;
    return 0;
}

void build_hd2d_scene_geometry(
    uint32_t theme_id,
    const LiveGameWorld& world,
    std::vector<Vertex>& verts,
    std::vector<uint32_t>& idx,
    SceneUBO& ubo,
    uint32_t requested_lights,
    uint32_t tilesX,
    uint32_t tilesY,
    uint32_t width
) {
    verts.clear();
    idx.clear();
    const uint32_t base_lights = std::min(std::max(requested_lights, 16u), 112u);
    ubo.themeParams[0] = static_cast<float>(theme_id);
    ubo.themeParams[1] = 14.0f;
    ubo.themeParams[3] = 1.15f;

    if (theme_id == 0) {
        ubo.ambientColor[0] = 0.04f; ubo.ambientColor[1] = 0.07f; ubo.ambientColor[2] = 0.13f; ubo.ambientColor[3] = 1.0f;
        ubo.fogColorAndDensity[0] = 0.03f; ubo.fogColorAndDensity[1] = 0.07f; ubo.fogColorAndDensity[2] = 0.15f; ubo.fogColorAndDensity[3] = 0.035f;
        ubo.dirLightDir[0] = -0.35f; ubo.dirLightDir[1] = -0.82f; ubo.dirLightDir[2] = -0.45f; ubo.dirLightDir[3] = 0.0f;
        ubo.dirLightColor[0] = 0.20f; ubo.dirLightColor[1] = 0.45f; ubo.dirLightColor[2] = 0.78f; ubo.dirLightColor[3] = 1.0f;
        ubo.themeParams[2] = 1.0f;

        for (int gx = -6; gx <= 6; ++gx)
            for (int gz = -4; gz <= 2; ++gz) {
                float shade = ((gx + gz) & 1) ? 0.13f : 0.10f;
                push_box(verts, idx, {gx * 2.0f, -0.25f, gz * 2.0f}, {0.98f, 0.25f, 0.98f},
                         {shade, shade * 1.15f, shade * 1.35f, 0.16f}, {0, 0, 0, 0.0f});
            }
        push_box(verts, idx, {0.0f, -0.36f, 7.2f}, {16.0f, 0.12f, 2.6f}, {0.03f, 0.09f, 0.16f, 0.05f}, {0.0f, 0.02f, 0.05f, 1.0f});
        push_box(verts, idx, {-7.8f, 1.4f, -3.5f}, {2.2f, 1.4f, 1.3f}, {0.12f, 0.22f, 0.30f, 0.45f}, {0, 0, 0, 4.0f});
        push_box(verts, idx, {-7.6f, 3.8f, -3.8f}, {1.8f, 1.1f, 1.1f}, {0.28f, 0.10f, 0.18f, 0.50f}, {0, 0, 0, 4.0f});
        push_box(verts, idx, {7.2f, 1.6f, -3.4f}, {2.4f, 1.6f, 1.4f}, {0.14f, 0.16f, 0.24f, 0.42f}, {0, 0, 0, 4.0f});
        for (int i = -4; i <= 4; ++i) {
            float h = 5.0f + ((i * 7 + 13) & 3) * 1.8f;
            push_box(verts, idx, {i * 3.4f, h * 0.5f, -9.5f}, {1.35f, h * 0.5f, 1.3f}, {0.07f, 0.09f, 0.15f, 0.55f}, {0, 0, 0, 4.0f});
        }
        push_box(verts, idx, {-4.8f, 3.6f, -2.1f}, {1.5f, 0.85f, 0.12f}, {0.1f, 0.9f, 1.0f, 0.1f}, {0.08f, 1.75f, 2.2f, 4.0f});
        push_box(verts, idx, {4.8f, 3.4f, -2.0f}, {1.6f, 0.95f, 0.12f}, {1.0f, 0.15f, 0.65f, 0.1f}, {2.2f, 0.18f, 1.15f, 4.0f});
        push_box(verts, idx, {0.2f, 4.8f, -6.2f}, {2.8f, 0.7f, 0.14f}, {0.1f, 1.0f, 0.85f, 0.1f}, {0.15f, 1.6f, 1.35f, 4.0f});
        for (int i = -3; i <= 3; ++i) {
            bool cyan = (i % 2 == 0);
            Vec4f em = cyan ? Vec4f{0.05f, 1.5f, 1.9f, 4.0f} : Vec4f{1.9f, 0.15f, 0.95f, 4.0f};
            push_box(verts, idx, {i * 3.2f, 0.55f, 3.6f}, {0.16f, 0.55f, 0.16f}, {0.18f, 0.2f, 0.24f, 0.3f}, em);
        }

        for (uint32_t i = 0; i < base_lights; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(base_lights);
            bool cyan = (i % 3 != 0);
            ubo.lights[i].pos_radius[0] = -12.0f + 24.0f * std::fmod(t * 5.73f, 1.0f);
            ubo.lights[i].pos_radius[1] = 0.9f + 2.8f * std::fmod(t * 3.17f, 1.0f);
            ubo.lights[i].pos_radius[2] = -6.5f + 12.0f * std::fmod(t * 2.31f + 0.17f, 1.0f);
            ubo.lights[i].pos_radius[3] = 4.2f + (i % 3) * 0.8f;
            ubo.lights[i].color_intensity[0] = cyan ? 0.06f : 1.0f;
            ubo.lights[i].color_intensity[1] = cyan ? 0.88f : 0.14f;
            ubo.lights[i].color_intensity[2] = cyan ? 1.0f  : 0.68f;
            ubo.lights[i].color_intensity[3] = (i < 10) ? 2.1f : 0.38f;
        }
    } else if (theme_id == 1) {
        ubo.ambientColor[0] = 0.06f; ubo.ambientColor[1] = 0.04f; ubo.ambientColor[2] = 0.08f; ubo.ambientColor[3] = 1.0f;
        ubo.fogColorAndDensity[0] = 0.09f; ubo.fogColorAndDensity[1] = 0.05f; ubo.fogColorAndDensity[2] = 0.09f; ubo.fogColorAndDensity[3] = 0.032f;
        ubo.dirLightDir[0] = 0.25f; ubo.dirLightDir[1] = -0.88f; ubo.dirLightDir[2] = -0.40f; ubo.dirLightDir[3] = 0.0f;
        ubo.dirLightColor[0] = 0.34f; ubo.dirLightColor[1] = 0.26f; ubo.dirLightColor[2] = 0.44f; ubo.dirLightColor[3] = 1.0f;
        ubo.themeParams[2] = 0.0f;

        for (int gx = -6; gx <= 6; ++gx)
            for (int gz = -4; gz <= 4; ++gz) {
                float s = ((gx * 3 + gz) & 1) ? 0.19f : 0.15f;
                push_box(verts, idx, {gx * 2.0f, -0.25f, gz * 2.0f}, {0.97f, 0.25f, 0.97f},
                         {s * 1.05f, s * 0.96f, s * 1.02f, 0.68f}, {0, 0, 0, 0.0f});
            }
        push_box(verts, idx, {2.8f, 0.18f, -0.8f}, {3.6f, 0.18f, 3.0f}, {0.22f, 0.19f, 0.24f, 0.65f}, {0, 0, 0, 0.0f});
        for (int i = -2; i <= 2; ++i) {
            float x = i * 4.4f;
            push_box(verts, idx, {x, 2.5f, -5.0f}, {0.65f, 2.5f, 0.65f}, {0.20f, 0.18f, 0.22f, 0.72f}, {0, 0, 0, 4.0f});
            if (i < 2) push_box(verts, idx, {x + 2.2f, 4.8f, -5.0f}, {2.2f, 0.45f, 0.7f}, {0.18f, 0.16f, 0.20f, 0.75f}, {0, 0, 0, 4.0f});
        }
        const float bx[4] = {-5.0f, -1.2f, 2.4f, 6.2f};
        for (int i = 0; i < 4; ++i) {
            push_box(verts, idx, {bx[i], 0.55f, -3.2f}, {0.42f, 0.55f, 0.42f}, {0.16f, 0.14f, 0.14f, 0.4f}, {0, 0, 0, 4.0f});
            push_box(verts, idx, {bx[i], 1.25f, -3.2f}, {0.32f, 0.28f, 0.32f}, {1.0f, 0.6f, 0.15f, 0.1f}, {2.4f, 0.95f, 0.18f, 4.0f});
        }
        push_box(verts, idx, {3.8f, 2.2f, -3.6f}, {0.45f, 1.35f, 0.45f}, {0.72f, 0.25f, 1.0f, 0.15f}, {1.5f, 0.35f, 2.3f, 4.0f});

        for (uint32_t i = 0; i < base_lights; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(base_lights);
            bool purple = (i % 5 == 0);
            ubo.lights[i].pos_radius[0] = -10.5f + 21.0f * std::fmod(t * 6.13f, 1.0f);
            ubo.lights[i].pos_radius[1] = 1.1f + 2.0f * std::fmod(t * 2.71f, 1.0f);
            ubo.lights[i].pos_radius[2] = -5.5f + 10.5f * std::fmod(t * 3.89f, 1.0f);
            ubo.lights[i].pos_radius[3] = 4.4f + (i % 3) * 0.8f;
            ubo.lights[i].color_intensity[0] = purple ? 0.68f : 1.0f;
            ubo.lights[i].color_intensity[1] = purple ? 0.22f : 0.46f;
            ubo.lights[i].color_intensity[2] = purple ? 1.0f  : 0.12f;
            ubo.lights[i].color_intensity[3] = (i < 10) ? 2.1f : 0.35f;
        }
    } else {
        ubo.ambientColor[0] = 0.05f; ubo.ambientColor[1] = 0.09f; ubo.ambientColor[2] = 0.11f; ubo.ambientColor[3] = 1.0f;
        ubo.fogColorAndDensity[0] = 0.11f; ubo.fogColorAndDensity[1] = 0.18f; ubo.fogColorAndDensity[2] = 0.20f; ubo.fogColorAndDensity[3] = 0.042f;
        ubo.dirLightDir[0] = -0.25f; ubo.dirLightDir[1] = -0.84f; ubo.dirLightDir[2] = -0.48f; ubo.dirLightDir[3] = 0.0f;
        ubo.dirLightColor[0] = 0.36f; ubo.dirLightColor[1] = 0.56f; ubo.dirLightColor[2] = 0.62f; ubo.dirLightColor[3] = 1.0f;
        ubo.themeParams[2] = 1.0f;

        for (int gx = -6; gx <= 6; ++gx)
            for (int gz = -3; gz <= 2; ++gz) {
                float s = ((gx + gz) & 1) ? 0.18f : 0.14f;
                push_box(verts, idx, {gx * 2.0f, -0.22f, gz * 2.0f}, {0.96f, 0.22f, 0.96f},
                         {s * 0.95f, s * 1.08f, s * 1.05f, 0.38f}, {0, 0, 0, 0.0f});
            }
        push_box(verts, idx, {0.0f, -0.34f, 7.0f}, {16.0f, 0.12f, 2.8f}, {0.04f, 0.12f, 0.14f, 0.04f}, {0.01f, 0.04f, 0.05f, 1.0f});
        push_box(verts, idx, {-2.6f, 2.7f, -4.6f}, {0.32f, 2.7f, 0.32f}, {0.65f, 0.10f, 0.08f, 0.45f}, {0.25f, 0.02f, 0.02f, 4.0f});
        push_box(verts, idx, { 2.6f, 2.7f, -4.6f}, {0.32f, 2.7f, 0.32f}, {0.65f, 0.10f, 0.08f, 0.45f}, {0.25f, 0.02f, 0.02f, 4.0f});
        push_box(verts, idx, { 0.0f, 5.2f, -4.6f}, {3.9f,  0.34f, 0.48f}, {0.72f, 0.11f, 0.09f, 0.40f}, {0.28f, 0.03f, 0.02f, 4.0f});
        push_box(verts, idx, { 0.0f, 4.2f, -4.6f}, {3.1f,  0.22f, 0.32f}, {0.60f, 0.10f, 0.08f, 0.45f}, {0.20f, 0.02f, 0.02f, 4.0f});
        for (int i = 0; i < 16; ++i) {
            float side = (i < 8) ? -1.0f : 1.0f;
            float bx = side * (4.8f + (i % 8) * 0.95f);
            float bz = -3.8f - (i % 4) * 1.4f;
            push_box(verts, idx, {bx, 3.6f, bz}, {0.14f, 3.6f, 0.14f}, {0.10f, 0.28f, 0.16f, 0.55f}, {0, 0, 0, 4.0f});
        }
        const float lx_arr[6] = {-6.5f, -3.4f, -1.5f, 1.5f, 3.4f, 6.5f};
        for (int i = 0; i < 6; ++i) {
            push_box(verts, idx, {lx_arr[i], 1.5f, -2.4f}, {0.10f, 1.5f, 0.10f}, {0.16f, 0.12f, 0.10f, 0.6f}, {0, 0, 0, 4.0f});
            push_box(verts, idx, {lx_arr[i], 2.85f, -2.4f}, {0.34f, 0.46f, 0.34f}, {1.0f, 0.2f, 0.12f, 0.15f}, {2.4f, 0.32f, 0.18f, 4.0f});
        }

        for (uint32_t i = 0; i < base_lights; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(base_lights);
            bool foxfire = (i % 3 == 0);
            ubo.lights[i].pos_radius[0] = -10.0f + 20.0f * std::fmod(t * 5.29f, 1.0f);
            ubo.lights[i].pos_radius[1] = 1.2f + 2.4f * std::fmod(t * 2.93f, 1.0f);
            ubo.lights[i].pos_radius[2] = -5.5f + 11.0f * std::fmod(t * 3.47f, 1.0f);
            ubo.lights[i].pos_radius[3] = 4.6f + (i % 3) * 0.8f;
            ubo.lights[i].color_intensity[0] = foxfire ? 0.18f : 1.0f;
            ubo.lights[i].color_intensity[1] = foxfire ? 0.96f : 0.20f;
            ubo.lights[i].color_intensity[2] = foxfire ? 0.85f : 0.14f;
            ubo.lights[i].color_intensity[3] = (i < 8) ? 2.2f : 0.40f;
        }
    }

    // Add live Luau-controlled pixel sprites!
    for (const auto& [id, ent] : world.entities) {
        const bool is_player = (id == "player");
        Vec4f tint = (theme_id == 0)
            ? (is_player ? Vec4f{0.25f, 0.92f, 1.0f, 0.3f} : Vec4f{1.0f, 0.22f, 0.55f, 0.3f})
            : (theme_id == 1)
                ? (is_player ? Vec4f{1.0f, 0.58f, 0.18f, 0.35f} : Vec4f{0.76f, 0.32f, 1.0f, 0.35f})
                : (is_player ? Vec4f{0.95f, 0.96f, 1.0f, 0.3f} : Vec4f{0.22f, 0.98f, 0.86f, 0.25f});
        float sw = is_player ? 2.1f : 2.8f;
        float sh = is_player ? 2.7f : 3.4f;
        push_sprite_quad(verts, idx, {ent.x, ent.y, ent.z}, sw, sh, tint, is_player ? 2.0f : 3.0f, ent.facing < 0.0f && is_player);
    }

    // Inject active Luau vfx.flashLight() dynamic flashes!
    uint32_t total_lights = base_lights;
    for (const auto& fl : world.flash_lights) {
        if (total_lights >= 128u) break;
        ubo.lights[total_lights].pos_radius[0] = fl.x;
        ubo.lights[total_lights].pos_radius[1] = fl.y;
        ubo.lights[total_lights].pos_radius[2] = fl.z;
        ubo.lights[total_lights].pos_radius[3] = 7.0f;
        ubo.lights[total_lights].color_intensity[0] = fl.r;
        ubo.lights[total_lights].color_intensity[1] = fl.g;
        ubo.lights[total_lights].color_intensity[2] = fl.b;
        ubo.lights[total_lights].color_intensity[3] = fl.intensity;
        ++total_lights;
    }

    ubo.lightCountAndPad[0] = total_lights;
    ubo.lightCountAndPad[1] = tilesX;
    ubo.lightCountAndPad[2] = tilesY;
    ubo.lightCountAndPad[3] = width;
}

void write_ppm(const std::string& path, uint32_t w, uint32_t h, const uint8_t* rgba) {
    std::ofstream ofs(path, std::ios::binary);
    ofs << "P6\n" << w << " " << h << "\n255\n";
    std::vector<uint8_t> rgb(static_cast<size_t>(w) * h * 3);
    for (size_t i = 0; i < static_cast<size_t>(w) * h; ++i) {
        rgb[i * 3 + 0] = rgba[i * 4 + 0];
        rgb[i * 3 + 1] = rgba[i * 4 + 1];
        rgb[i * 3 + 2] = rgba[i * 4 + 2];
    }
    ofs.write(reinterpret_cast<const char*>(rgb.data()), static_cast<std::streamsize>(rgb.size()));
}

void rgba_to_rgb565(const uint8_t* rgba, uint16_t* out565, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        uint16_t r = rgba[i * 4 + 0] >> 3;
        uint16_t g = rgba[i * 4 + 1] >> 2;
        uint16_t b = rgba[i * 4 + 2] >> 3;
        out565[i] = static_cast<uint16_t>((r << 11) | (g << 5) | b);
    }
}

bool send_all(int fd, const void* data, size_t len) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = ::send(fd, p + sent, len - sent, MSG_NOSIGNAL);
        if (n <= 0) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

std::string escape_json_str(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '"' || c == '\\') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}

} // namespace

bool AdrenoRealVulkanRenderer::run_cartridge_on_hardware(
    const LoadedCartridge& cart,
    const std::string& shader_dir,
    uint32_t width,
    uint32_t height,
    uint32_t frames,
    bool msaa4,
    bool run_naive_ab_bench,
    const std::string& dump_ppm_path,
    RealGpuBenchResult& out_result,
    std::string& out_error
) {
    out_result = {};
    out_result.width = width;
    out_result.height = height;
    out_result.frames = frames;
    out_result.msaa_samples = msaa4 ? 4 : 1;
    out_result.tiled_culling_enabled = true;
    out_result.dynamic_lights = std::min(std::max(cart.meta.dynamic_lights, 16u), 112u);
    out_result.gpu_particles = std::min(std::max(cart.meta.gpu_particles, 4096u), 65536u);

    const uint32_t theme_id = theme_id_from_cart(cart);
    const uint32_t tilesX = (width + 63u) / 64u;
    const uint32_t tilesY = (height + 63u) / 64u;
    const uint32_t totalTiles = tilesX * tilesY;

    // 0. Boot real Odin 2 Gamepad + Real Luau ARM64 Native Codegen VM!
    LinuxGamepadDriver hw_gamepad;
    hw_gamepad.initialize();
    out_result.gamepad_device = hw_gamepad.gamepad_device_name();
    out_result.haptics_device = hw_gamepad.haptics_device_name();

    LiveGameWorld world;
    world.hw_gamepad = &hw_gamepad;
    world.reset_for_theme(theme_id);

    LuauScriptEngine luau;
    if (!luau.load_and_init(cart.luau_code, &world, out_error)) {
        return false;
    }
    out_result.luau_native_codegen = luau.is_native_codegen_enabled();

    // 1. Vulkan 1.3 Instance & Adreno 740 Physical Device
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "AdrenoForge HD-2D Runtime";
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    VK_CHECK(vkCreateInstance(&ici, nullptr, &instance), "vkCreateInstance failed");

    uint32_t dev_count = 0;
    vkEnumeratePhysicalDevices(instance, &dev_count, nullptr);
    if (dev_count == 0) { out_error = "No Vulkan physical devices"; return false; }
    std::vector<VkPhysicalDevice> devs(dev_count);
    vkEnumeratePhysicalDevices(instance, &dev_count, devs.data());

    VkPhysicalDevice phys = devs[0];
    VkPhysicalDeviceProperties props{};
    for (auto d : devs) {
        VkPhysicalDeviceProperties p{};
        vkGetPhysicalDeviceProperties(d, &p);
        if (p.vendorID == 0x5143 || p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) { phys = d; break; }
    }
    vkGetPhysicalDeviceProperties(phys, &props);
    out_result.gpu_name = props.deviceName;
    out_result.driver_info = "API " + std::to_string(VK_API_VERSION_MAJOR(props.apiVersion)) + "." +
                             std::to_string(VK_API_VERSION_MINOR(props.apiVersion)) + "." +
                             std::to_string(VK_API_VERSION_PATCH(props.apiVersion));

    uint32_t ext_count = 0;
    vkEnumerateDeviceExtensionProperties(phys, nullptr, &ext_count, nullptr);
    std::vector<VkExtensionProperties> exts(ext_count);
    vkEnumerateDeviceExtensionProperties(phys, nullptr, &ext_count, exts.data());
    for (const auto& e : exts) {
        if (std::strcmp(e.extensionName, VK_KHR_SHADER_FLOAT16_INT8_EXTENSION_NAME) == 0) out_result.fp16_enabled = true;
        if (std::strcmp(e.extensionName, VK_KHR_FRAGMENT_SHADING_RATE_EXTENSION_NAME) == 0) out_result.vrs_supported = true;
        if (std::strcmp(e.extensionName, "VK_KHR_dynamic_rendering_local_read") == 0) out_result.dynamic_local_read_supported = true;
    }

    uint32_t qf_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(phys, &qf_count, nullptr);
    std::vector<VkQueueFamilyProperties> qfs(qf_count);
    vkGetPhysicalDeviceQueueFamilyProperties(phys, &qf_count, qfs.data());
    uint32_t qf_idx = 0;
    for (uint32_t i = 0; i < qf_count; ++i)
        if ((qfs[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) == (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) { qf_idx = i; break; }

    float qprio = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = qf_idx; qci.queueCount = 1; qci.pQueuePriorities = &qprio;
    VkPhysicalDeviceVulkan12Features feat12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    feat12.shaderFloat16 = out_result.fp16_enabled ? VK_TRUE : VK_FALSE;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.pNext = &feat12; dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    VkDevice dev = VK_NULL_HANDLE;
    VK_CHECK(vkCreateDevice(phys, &dci, nullptr, &dev), "vkCreateDevice failed");
    VkQueue queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(dev, qf_idx, 0, &queue);

    // 2. Load SPIR-V Shaders (Deferred GMEM + 64x64 Tiled Light Cull + Forward+ 4x MSAA GMEM)
    auto load_mod = [&](const std::string& name, VkShaderModule& mod) -> bool {
        std::vector<uint32_t> spv;
        if (!load_spirv(shader_dir + "/" + name, spv, out_error)) return false;
        VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        sm.codeSize = spv.size() * 4; sm.pCode = spv.data();
        VK_CHECK(vkCreateShaderModule(dev, &sm, nullptr, &mod), "vkCreateShaderModule failed: " + name);
        return true;
    };

    VkShaderModule sm_gb_vert{}, sm_gb_frag{}, sm_lit_vert{}, sm_lit_frag{}, sm_naive_frag{};
    VkShaderModule sm_part_comp{}, sm_part_vert{}, sm_part_frag{}, sm_cull_comp{};
    VkShaderModule sm_fwd_frag{}, sm_sky_frag{};
    if (!load_mod("hd2d_gbuffer.vert.spv", sm_gb_vert)) return false;
    if (!load_mod("hd2d_gbuffer.frag.spv", sm_gb_frag)) return false;
    if (!load_mod("hd2d_fullscreen.vert.spv", sm_lit_vert)) return false;
    if (!load_mod("hd2d_deferred_lighting.frag.spv", sm_lit_frag)) return false;
    if (!load_mod("hd2d_naive_lighting.frag.spv", sm_naive_frag)) return false;
    if (!load_mod("gpu_particles.comp.spv", sm_part_comp)) return false;
    if (!load_mod("hd2d_particles.vert.spv", sm_part_vert)) return false;
    if (!load_mod("hd2d_particles.frag.spv", sm_part_frag)) return false;
    if (!load_mod("tiled_light_cull.comp.spv", sm_cull_comp)) return false;
    if (!load_mod("hd2d_forward_plus.frag.spv", sm_fwd_frag)) return false;
    if (!load_mod("hd2d_sky.frag.spv", sm_sky_frag)) return false;

    // 3. GMEM Images:
    //    - 1x mode: 3-Subpass Transient G-Buffer in GMEM
    //    - 4x MSAA mode: Single-Pass Forward+ 4x MSAA Transient Color + 4x Depth -> On-Chip Hardware Resolve to 1x final_color!
    const VkSampleCountFlagBits gb_samples = msaa4 ? VK_SAMPLE_COUNT_4_BIT : VK_SAMPLE_COUNT_1_BIT;
    const VkImageUsageFlags trans_col = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
    const VkImageUsageFlags trans_ms  = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
    const VkImageUsageFlags trans_dep = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;

    ImageRes gmem_albedo{}, gmem_normal{}, gmem_emdepth{}, gmem_depth{}, final_color{}, ms_color{};
    if (!create_image(phys, dev, width, height, VK_FORMAT_D32_SFLOAT, trans_dep, VK_IMAGE_ASPECT_DEPTH_BIT, gb_samples, true, gmem_depth, out_error)) return false;
    if (!create_image(phys, dev, width, height, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, false, final_color, out_error)) return false;

    if (msaa4) {
        if (!create_image(phys, dev, width, height, VK_FORMAT_R8G8B8A8_UNORM, trans_ms, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_4_BIT, true, ms_color, out_error)) return false;
    } else {
        if (!create_image(phys, dev, width, height, VK_FORMAT_R8G8B8A8_UNORM, trans_col, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, true, gmem_albedo, out_error)) return false;
        if (!create_image(phys, dev, width, height, VK_FORMAT_R8G8B8A8_UNORM, trans_col, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, true, gmem_normal, out_error)) return false;
        if (!create_image(phys, dev, width, height, VK_FORMAT_R16G16B16A16_SFLOAT, trans_col, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, true, gmem_emdepth, out_error)) return false;
    }

    // 4. RenderPass & Framebuffer
    VkRenderPass gmem_rp = VK_NULL_HANDLE;
    VkFramebuffer gmem_fb = VK_NULL_HANDLE;
    std::vector<VkClearValue> clears;

    if (msaa4) {
        // Single-Pass Forward+ 4x MSAA On-Chip GMEM Resolve (3 attachments: 0=4x Color, 1=4x Depth, 2=1x Resolved Final Color)
        VkAttachmentDescription fatts[3]{};
        fatts[0].format = VK_FORMAT_R8G8B8A8_UNORM; fatts[0].samples = VK_SAMPLE_COUNT_4_BIT;
        fatts[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; fatts[0].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        fatts[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; fatts[0].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        fatts[1].format = VK_FORMAT_D32_SFLOAT; fatts[1].samples = VK_SAMPLE_COUNT_4_BIT;
        fatts[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; fatts[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        fatts[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; fatts[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        fatts[2].format = VK_FORMAT_R8G8B8A8_UNORM; fatts[2].samples = VK_SAMPLE_COUNT_1_BIT;
        fatts[2].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; fatts[2].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        fatts[2].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; fatts[2].finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;

        VkAttachmentReference c_ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkAttachmentReference d_ref{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        VkAttachmentReference r_ref{2, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription sp{};
        sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        sp.colorAttachmentCount = 1; sp.pColorAttachments = &c_ref;
        sp.pResolveAttachments = &r_ref; sp.pDepthStencilAttachment = &d_ref;

        VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        rpci.attachmentCount = 3; rpci.pAttachments = fatts; rpci.subpassCount = 1; rpci.pSubpasses = &sp;
        VK_CHECK(vkCreateRenderPass(dev, &rpci, nullptr, &gmem_rp), "vkCreateRenderPass Forward+ MSAA4 failed");

        VkImageView views[3] = {ms_color.view, gmem_depth.view, final_color.view};
        VkFramebufferCreateInfo fbci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fbci.renderPass = gmem_rp; fbci.attachmentCount = 3; fbci.pAttachments = views;
        fbci.width = width; fbci.height = height; fbci.layers = 1;
        VK_CHECK(vkCreateFramebuffer(dev, &fbci, nullptr, &gmem_fb), "vkCreateFramebuffer Forward+ MSAA4 failed");

        clears.resize(3);
        clears[1].depthStencil = {1.0f, 0};
    } else {
        VkAttachmentDescription atts[5]{};
        for (int i = 0; i < 3; ++i) {
            atts[i].format = (i == 2) ? VK_FORMAT_R16G16B16A16_SFLOAT : VK_FORMAT_R8G8B8A8_UNORM;
            atts[i].samples = VK_SAMPLE_COUNT_1_BIT;
            atts[i].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; atts[i].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            atts[i].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; atts[i].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        }
        atts[3].format = VK_FORMAT_D32_SFLOAT; atts[3].samples = VK_SAMPLE_COUNT_1_BIT;
        atts[3].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; atts[3].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        atts[3].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; atts[3].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        atts[4].format = VK_FORMAT_R8G8B8A8_UNORM; atts[4].samples = VK_SAMPLE_COUNT_1_BIT;
        atts[4].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; atts[4].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        atts[4].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; atts[4].finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;

        VkAttachmentReference sp0_col[3] = {{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}, {1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}, {2, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}};
        VkAttachmentReference sp0_dep{3, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        VkAttachmentReference sp1_in[3] = {{0, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {1, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {2, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
        VkAttachmentReference sp1_col{4, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription subpasses[3]{};
        subpasses[0].pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; subpasses[0].colorAttachmentCount = 3; subpasses[0].pColorAttachments = sp0_col; subpasses[0].pDepthStencilAttachment = &sp0_dep;
        subpasses[1].pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; subpasses[1].inputAttachmentCount = 3; subpasses[1].pInputAttachments = sp1_in; subpasses[1].colorAttachmentCount = 1; subpasses[1].pColorAttachments = &sp1_col;
        subpasses[2].pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; subpasses[2].colorAttachmentCount = 1; subpasses[2].pColorAttachments = &sp1_col;

        VkSubpassDependency deps[2]{};
        deps[0] = {0, 1, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_INPUT_ATTACHMENT_READ_BIT, VK_DEPENDENCY_BY_REGION_BIT};
        deps[1] = {1, 2, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_DEPENDENCY_BY_REGION_BIT};

        VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        rpci.attachmentCount = 5; rpci.pAttachments = atts; rpci.subpassCount = 3; rpci.pSubpasses = subpasses;
        rpci.dependencyCount = 2; rpci.pDependencies = deps;
        VK_CHECK(vkCreateRenderPass(dev, &rpci, nullptr, &gmem_rp), "vkCreateRenderPass GMEM 1x failed");

        VkImageView fb_views[5] = {gmem_albedo.view, gmem_normal.view, gmem_emdepth.view, gmem_depth.view, final_color.view};
        VkFramebufferCreateInfo fbci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fbci.renderPass = gmem_rp; fbci.attachmentCount = 5; fbci.pAttachments = fb_views;
        fbci.width = width; fbci.height = height; fbci.layers = 1;
        VK_CHECK(vkCreateFramebuffer(dev, &fbci, nullptr, &gmem_fb), "vkCreateFramebuffer GMEM 1x failed");

        clears.resize(5);
        clears[3].depthStencil = {1.0f, 0};
    }

    // 5. Buffers
    std::vector<Vertex> verts;
    std::vector<uint32_t> indices;
    SceneUBO ubo{};
    build_hd2d_scene_geometry(theme_id, world, verts, indices, ubo, out_result.dynamic_lights, tilesX, tilesY, width);

    BufferRes vb{}, ib{}, ubo_buf{}, part_ssbo{}, tile_ssbo{}, readback_buf{};
    const VkMemoryPropertyFlags host_coh = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    if (!create_buffer(phys, dev, (verts.size() + 256) * sizeof(Vertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, host_coh, vb, out_error)) return false;
    if (!create_buffer(phys, dev, (indices.size() + 512) * sizeof(uint32_t), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, host_coh, ib, out_error)) return false;
    if (!create_buffer(phys, dev, sizeof(SceneUBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, host_coh, ubo_buf, out_error)) return false;
    if (!create_buffer(phys, dev, totalTiles * sizeof(TileLightListGPU), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, tile_ssbo, out_error)) return false;

    std::vector<ParticleGPU> init_parts(out_result.gpu_particles);
    uint32_t rng = 0xCAFEBABEu ^ (theme_id * 9973u);
    auto rand01 = [&]() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return static_cast<float>(rng & 0xFFFFu) / 65535.0f; };
    for (uint32_t i = 0; i < out_result.gpu_particles; ++i) {
        auto& p = init_parts[i];
        p.pos_life[0] = -13.0f + rand01() * 26.0f; p.pos_life[1] = rand01() * 9.5f; p.pos_life[2] = -7.0f + rand01() * 14.5f; p.pos_life[3] = 0.2f + rand01() * 0.8f;
        if (theme_id == 0) {
            p.vel_scale[0] = -1.2f; p.vel_scale[1] = -14.0f - rand01() * 5.0f; p.vel_scale[2] = 0.0f; p.vel_scale[3] = 0.045f;
            bool c = (i & 1) == 0;
            p.color[0] = c ? 0.25f : 1.0f; p.color[1] = c ? 0.90f : 0.30f; p.color[2] = c ? 1.0f : 0.78f; p.color[3] = 0.55f;
        } else if (theme_id == 1) {
            p.vel_scale[0] = (rand01() - 0.5f) * 1.4f; p.vel_scale[1] = 1.2f + rand01() * 2.2f; p.vel_scale[2] = (rand01() - 0.5f) * 1.4f; p.vel_scale[3] = 0.052f;
            p.color[0] = 1.0f; p.color[1] = 0.45f + rand01() * 0.4f; p.color[2] = 0.12f; p.color[3] = 0.75f;
        } else {
            p.vel_scale[0] = (rand01() - 0.5f) * 1.1f; p.vel_scale[1] = 0.35f + rand01() * 0.9f; p.vel_scale[2] = (rand01() - 0.5f) * 1.1f; p.vel_scale[3] = 0.055f;
            bool fox = (i % 3 != 0);
            p.color[0] = fox ? 0.25f : 1.0f; p.color[1] = fox ? 1.0f : 0.24f; p.color[2] = fox ? 0.85f : 0.18f; p.color[3] = 0.72f;
        }
    }
    if (!create_buffer(phys, dev, init_parts.size() * sizeof(ParticleGPU), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, host_coh, part_ssbo, out_error)) return false;
    std::memcpy(part_ssbo.mapped, init_parts.data(), init_parts.size() * sizeof(ParticleGPU));
    if (!create_buffer(phys, dev, static_cast<VkDeviceSize>(width) * height * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, host_coh, readback_buf, out_error)) return false;

    // 6. Descriptor Layouts & Sets
    VkDescriptorSetLayoutBinding b_ubo{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo dsl_ubo_ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dsl_ubo_ci.bindingCount = 1; dsl_ubo_ci.pBindings = &b_ubo;
    VkDescriptorSetLayout dsl_ubo{}; VK_CHECK(vkCreateDescriptorSetLayout(dev, &dsl_ubo_ci, nullptr, &dsl_ubo), "dsl_ubo");

    VkDescriptorSetLayoutBinding b_cull[2] = {
        {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}
    };
    VkDescriptorSetLayoutCreateInfo dsl_cull_ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dsl_cull_ci.bindingCount = 2; dsl_cull_ci.pBindings = b_cull;
    VkDescriptorSetLayout dsl_cull{}; VK_CHECK(vkCreateDescriptorSetLayout(dev, &dsl_cull_ci, nullptr, &dsl_cull), "dsl_cull");

    VkDescriptorSetLayoutBinding b_gmem[5] = {
        {0, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {1, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {2, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {3, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}
    };
    VkDescriptorSetLayoutCreateInfo dsl_gmem_ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dsl_gmem_ci.bindingCount = 5; dsl_gmem_ci.pBindings = b_gmem;
    VkDescriptorSetLayout dsl_gmem{}; VK_CHECK(vkCreateDescriptorSetLayout(dev, &dsl_gmem_ci, nullptr, &dsl_gmem), "dsl_gmem");

    VkDescriptorSetLayoutBinding b_ssbo{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo dsl_ssbo_ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dsl_ssbo_ci.bindingCount = 1; dsl_ssbo_ci.pBindings = &b_ssbo;
    VkDescriptorSetLayout dsl_ssbo{}; VK_CHECK(vkCreateDescriptorSetLayout(dev, &dsl_ssbo_ci, nullptr, &dsl_ssbo), "dsl_ssbo");

    VkDescriptorPoolSize psizes[4] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 12}, {VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 8}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 12}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8}};
    VkDescriptorPoolCreateInfo dpci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dpci.maxSets = 12; dpci.poolSizeCount = 4; dpci.pPoolSizes = psizes;
    VkDescriptorPool dpool{}; VK_CHECK(vkCreateDescriptorPool(dev, &dpci, nullptr, &dpool), "dpool");

    auto alloc_set = [&](VkDescriptorSetLayout layout, VkDescriptorSet& set) -> bool {
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool = dpool; ai.descriptorSetCount = 1; ai.pSetLayouts = &layout;
        VK_CHECK(vkAllocateDescriptorSets(dev, &ai, &set), "alloc_set");
        return true;
    };

    VkDescriptorSet ds_ubo{}, ds_cull{}, ds_gmem{}, ds_ssbo{};
    if (!alloc_set(dsl_ubo, ds_ubo) || !alloc_set(dsl_cull, ds_cull) || !alloc_set(dsl_ssbo, ds_ssbo)) return false;

    VkDescriptorBufferInfo ubo_info{ubo_buf.buf, 0, sizeof(SceneUBO)};
    VkDescriptorBufferInfo ssbo_info{part_ssbo.buf, 0, init_parts.size() * sizeof(ParticleGPU)};
    VkDescriptorBufferInfo tile_info{tile_ssbo.buf, 0, totalTiles * sizeof(TileLightListGPU)};

    std::vector<VkWriteDescriptorSet> writes = {
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_ubo, 0, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &ubo_info, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_cull, 0, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &ubo_info, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_cull, 1, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &tile_info, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_ssbo, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &ssbo_info, nullptr}
    };
    VkDescriptorImageInfo in_infos[3]{};
    if (!msaa4) {
        if (!alloc_set(dsl_gmem, ds_gmem)) return false;
        in_infos[0] = {VK_NULL_HANDLE, gmem_albedo.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        in_infos[1] = {VK_NULL_HANDLE, gmem_normal.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        in_infos[2] = {VK_NULL_HANDLE, gmem_emdepth.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        for (int i = 0; i < 3; ++i)
            writes.push_back({VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_gmem, static_cast<uint32_t>(i), 0, 1, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, &in_infos[i], nullptr, nullptr});
        writes.push_back({VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_gmem, 3, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &ubo_info, nullptr});
        writes.push_back({VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_gmem, 4, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &tile_info, nullptr});
    }
    vkUpdateDescriptorSets(dev, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);

    // 7. Pipelines
    auto make_pl = [&](VkDescriptorSetLayout dsl, uint32_t pc_sz, VkShaderStageFlags pc_st, VkPipelineLayout& pl) -> bool {
        VkPushConstantRange pcr{pc_st, 0, pc_sz};
        VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        plci.setLayoutCount = 1; plci.pSetLayouts = &dsl;
        if (pc_sz > 0) { plci.pushConstantRangeCount = 1; plci.pPushConstantRanges = &pcr; }
        VK_CHECK(vkCreatePipelineLayout(dev, &plci, nullptr, &pl), "pl");
        return true;
    };

    VkPipelineLayout pl_gb{}, pl_lit{}, pl_comp{}, pl_part{}, pl_cull{};
    if (!make_pl(dsl_ubo, 0, 0, pl_gb) || !make_pl(dsl_gmem, 0, 0, pl_lit) ||
        !make_pl(dsl_ssbo, sizeof(ParticlePush), VK_SHADER_STAGE_COMPUTE_BIT, pl_comp) ||
        !make_pl(dsl_ssbo, sizeof(ParticleDrawPush), VK_SHADER_STAGE_VERTEX_BIT, pl_part) ||
        !make_pl(dsl_cull, 0, 0, pl_cull)) return false;

    VkComputePipelineCreateInfo cp_part{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cp_part.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm_part_comp, "main", nullptr};
    cp_part.layout = pl_comp;
    VkPipeline pipe_comp{}; VK_CHECK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cp_part, nullptr, &pipe_comp), "pipe_comp");

    VkComputePipelineCreateInfo cp_cull{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cp_cull.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm_cull_comp, "main", nullptr};
    cp_cull.layout = pl_cull;
    VkPipeline pipe_cull{}; VK_CHECK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cp_cull, nullptr, &pipe_cull), "pipe_cull");

    VkViewport vp{0, 0, static_cast<float>(width), static_cast<float>(height), 0.0f, 1.0f};
    VkRect2D scissor{{0, 0}, {width, height}};
    VkPipelineViewportStateCreateInfo vpci{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO}; vpci.viewportCount = 1; vpci.pViewports = &vp; vpci.scissorCount = 1; vpci.pScissors = &scissor;
    VkPipelineMultisampleStateCreateInfo ms_1x{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; ms_1x.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineMultisampleStateCreateInfo ms_gb{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; ms_gb.rasterizationSamples = gb_samples;
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO}; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO}; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; rs.lineWidth = 1.0f;

    VkVertexInputBindingDescription vbind{0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription vattrs[5] = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, pos)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)},
        {2, 0, VK_FORMAT_R32G32_SFLOAT,    offsetof(Vertex, uv)},
        {3, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(Vertex, color)},
        {4, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(Vertex, emission)}
    };
    VkPipelineVertexInputStateCreateInfo vi_gb{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vi_gb.vertexBindingDescriptionCount = 1; vi_gb.pVertexBindingDescriptions = &vbind;
    vi_gb.vertexAttributeDescriptionCount = 5; vi_gb.pVertexAttributeDescriptions = vattrs;
    VkPipelineVertexInputStateCreateInfo vi_empty{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineDepthStencilStateCreateInfo ds_gb{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds_gb.depthTestEnable = VK_TRUE; ds_gb.depthWriteEnable = VK_TRUE; ds_gb.depthCompareOp = VK_COMPARE_OP_LESS;
    VkPipelineDepthStencilStateCreateInfo ds_off{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};

    VkPipelineColorBlendAttachmentState cba_gb[3]{}; for (int i = 0; i < 3; ++i) cba_gb[i].colorWriteMask = 0xF;
    VkPipelineColorBlendStateCreateInfo cb_gb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb_gb.attachmentCount = 3; cb_gb.pAttachments = cba_gb;
    VkPipelineColorBlendAttachmentState cba_one{}; cba_one.colorWriteMask = 0xF;
    VkPipelineColorBlendStateCreateInfo cb_one{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb_one.attachmentCount = 1; cb_one.pAttachments = &cba_one;
    VkPipelineColorBlendAttachmentState cba_add{};
    cba_add.blendEnable = VK_TRUE; cba_add.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; cba_add.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
    cba_add.colorBlendOp = VK_BLEND_OP_ADD; cba_add.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; cba_add.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    cba_add.alphaBlendOp = VK_BLEND_OP_ADD; cba_add.colorWriteMask = 0xF;
    VkPipelineColorBlendStateCreateInfo cb_add{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb_add.attachmentCount = 1; cb_add.pAttachments = &cba_add;

    VkPipelineShaderStageCreateInfo st_gb[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, sm_gb_vert, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, sm_gb_frag, "main", nullptr}
    };
    VkGraphicsPipelineCreateInfo gp_gb{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gp_gb.stageCount = 2; gp_gb.pStages = st_gb; gp_gb.pVertexInputState = &vi_gb; gp_gb.pInputAssemblyState = &ia;
    gp_gb.pViewportState = &vpci; gp_gb.pRasterizationState = &rs; gp_gb.pMultisampleState = &ms_gb;
    gp_gb.pDepthStencilState = &ds_gb; gp_gb.pColorBlendState = &cb_gb; gp_gb.layout = pl_gb; gp_gb.renderPass = gmem_rp; gp_gb.subpass = 0;

    VkPipelineShaderStageCreateInfo st_lit[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, sm_lit_vert, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, sm_lit_frag, "main", nullptr}
    };
    VkGraphicsPipelineCreateInfo gp_lit{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gp_lit.stageCount = 2; gp_lit.pStages = st_lit; gp_lit.pVertexInputState = &vi_empty; gp_lit.pInputAssemblyState = &ia;
    gp_lit.pViewportState = &vpci; gp_lit.pRasterizationState = &rs; gp_lit.pMultisampleState = &ms_1x;
    gp_lit.pDepthStencilState = &ds_off; gp_lit.pColorBlendState = &cb_one; gp_lit.layout = pl_lit; gp_lit.renderPass = gmem_rp; gp_lit.subpass = 1;

    VkPipelineDepthStencilStateCreateInfo ds_part{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds_part.depthTestEnable = msaa4 ? VK_TRUE : VK_FALSE; ds_part.depthWriteEnable = VK_FALSE; ds_part.depthCompareOp = VK_COMPARE_OP_LESS;
    VkPipelineShaderStageCreateInfo st_part[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, sm_part_vert, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, sm_part_frag, "main", nullptr}
    };
    VkGraphicsPipelineCreateInfo gp_part{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gp_part.stageCount = 2; gp_part.pStages = st_part; gp_part.pVertexInputState = &vi_empty; gp_part.pInputAssemblyState = &ia;
    gp_part.pViewportState = &vpci; gp_part.pRasterizationState = &rs; gp_part.pMultisampleState = msaa4 ? &ms_gb : &ms_1x;
    gp_part.pDepthStencilState = &ds_part; gp_part.pColorBlendState = &cb_add; gp_part.layout = pl_part; gp_part.renderPass = gmem_rp; gp_part.subpass = msaa4 ? 0 : 2;

    VkPipeline pipe_gb{}, pipe_lit{}, pipe_part{}, pipe_sky{}, pipe_fwd{};
    if (msaa4) {
        VkPipelineShaderStageCreateInfo st_sky[2] = {
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, sm_lit_vert, "main", nullptr},
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, sm_sky_frag, "main", nullptr}
        };
        VkGraphicsPipelineCreateInfo gp_sky = gp_lit;
        gp_sky.pStages = st_sky; gp_sky.layout = pl_gb; gp_sky.pMultisampleState = &ms_gb; gp_sky.subpass = 0;
        VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_sky, nullptr, &pipe_sky), "pipe_sky");

        VkPipelineShaderStageCreateInfo st_fwd[2] = {
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, sm_gb_vert, "main", nullptr},
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, sm_fwd_frag, "main", nullptr}
        };
        VkGraphicsPipelineCreateInfo gp_fwd = gp_gb;
        gp_fwd.pStages = st_fwd; gp_fwd.pColorBlendState = &cb_one; gp_fwd.layout = pl_cull; gp_fwd.subpass = 0;
        VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_fwd, nullptr, &pipe_fwd), "pipe_fwd");
        VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_part, nullptr, &pipe_part), "pipe_part");
    } else {
        VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_gb, nullptr, &pipe_gb), "pipe_gb");
        VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_lit, nullptr, &pipe_lit), "pipe_lit");
        VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_part, nullptr, &pipe_part), "pipe_part");
    }

    VkCommandPoolCreateInfo cp_ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; cp_ci.queueFamilyIndex = qf_idx; cp_ci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VkCommandPool cmd_pool{}; VK_CHECK(vkCreateCommandPool(dev, &cp_ci, nullptr, &cmd_pool), "cmd_pool");
    VkCommandBufferAllocateInfo cb_ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; cb_ai.commandPool = cmd_pool; cb_ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cb_ai.commandBufferCount = 1;
    VkCommandBuffer cmd{}; VK_CHECK(vkAllocateCommandBuffers(dev, &cb_ai, &cmd), "cmd");
    VkQueryPoolCreateInfo qpci{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO}; qpci.queryType = VK_QUERY_TYPE_TIMESTAMP; qpci.queryCount = 4;
    VkQueryPool qpool{}; VK_CHECK(vkCreateQueryPool(dev, &qpci, nullptr, &qpool), "qpool");

    const double ns_per_tick = static_cast<double>(props.limits.timestampPeriod);
    const uint32_t warmup = 10;
    const uint32_t total_iters = warmup + frames;
    std::vector<double> gmem_times_ms, comp_times_ms;
    gmem_times_ms.reserve(frames); comp_times_ms.reserve(frames);

    const Mat4 proj = Mat4::perspective(36.0f * 3.14159265f / 180.0f, static_cast<float>(width) / static_cast<float>(height), 0.2f, 80.0f);

    // 8. Run GMEM + 64x64 Compute Tiled Culling + Real Luau ARM64 VM loop!
    for (uint32_t f = 0; f < total_iters; ++f) {
        const bool is_last = (f + 1 == total_iters);

        if (f < 25) hw_gamepad.inject_virtual_stick(0.45f, 0.0f);
        else hw_gamepad.inject_virtual_stick(0.0f, 0.0f);
        hw_gamepad.inject_virtual_button(Button::X, f == 26);
        hw_gamepad.inject_virtual_button(Button::Y, f == 26);
        hw_gamepad.inject_virtual_button(Button::L1, f == 26);
        world.gamepad = hw_gamepad.poll();
        if (!luau.tick_update(1.0f / 60.0f, out_error)) return false;

        build_hd2d_scene_geometry(theme_id, world, verts, indices, ubo, out_result.dynamic_lights, tilesX, tilesY, width);
        std::memcpy(vb.mapped, verts.data(), verts.size() * sizeof(Vertex));
        std::memcpy(ib.mapped, indices.data(), indices.size() * sizeof(uint32_t));

        const Vec3f eye{world.juice.camera().position.x * 0.25f + world.juice.camera().shake_offset.x,
                        6.2f + world.juice.camera().shake_offset.y, 13.8f};
        const Vec3f target{world.juice.camera().position.x * 0.25f, 1.3f, -1.0f};
        Mat4 view = Mat4::look_at(eye, target, {0.0f, 1.0f, 0.0f});
        ubo.viewProj = Mat4::mul(proj, view);
        ubo.invViewProj = Mat4::inverse(ubo.viewProj);
        ubo.cameraPosAndTime[0] = eye.x; ubo.cameraPosAndTime[1] = eye.y; ubo.cameraPosAndTime[2] = eye.z;
        ubo.cameraPosAndTime[3] = 1.0f + static_cast<float>(f) / 60.0f;
        std::memcpy(ubo_buf.mapped, &ubo, sizeof(SceneUBO));

        ParticleDrawPush draw_pc{ubo.viewProj, {1, 0, 0, 0}, {0, 1, 0, 0}};

        vkResetCommandBuffer(cmd, 0);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cmd, &bi);
        vkCmdResetQueryPool(cmd, qpool, 0, 4);
        vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, qpool, 0);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe_cull);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl_cull, 0, 1, &ds_cull, 0, nullptr);
        vkCmdDispatch(cmd, tilesX, tilesY, 1);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe_comp);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl_comp, 0, 1, &ds_ssbo, 0, nullptr);
        ParticlePush pc{};
        pc.gravity_dt[0] = (theme_id == 0) ? -0.5f : 0.0f;
        pc.gravity_dt[1] = (theme_id == 0) ? -6.0f : (theme_id == 1 ? 0.8f : 0.2f);
        pc.gravity_dt[3] = 1.0f / 60.0f;
        pc.bounds_min[0] = -13.0f; pc.bounds_min[1] = 0.0f; pc.bounds_min[2] = -7.0f;
        pc.bounds_max[0] =  13.0f; pc.bounds_max[1] = 9.5f; pc.bounds_max[2] =  7.5f;
        pc.max_particles = out_result.gpu_particles; pc.time_sec = ubo.cameraPosAndTime[3]; pc.theme_id = theme_id;
        vkCmdPushConstants(cmd, pl_comp, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
        vkCmdDispatch(cmd, (out_result.gpu_particles + 63u) / 64u, 1, 1);

        VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                             VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                             0, 1, &mb, 0, nullptr, 0, nullptr);
        vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, qpool, 1);

        VkRenderPassBeginInfo rpbi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        rpbi.renderPass = gmem_rp; rpbi.framebuffer = gmem_fb; rpbi.renderArea = {{0, 0}, {width, height}};
        rpbi.clearValueCount = static_cast<uint32_t>(clears.size()); rpbi.pClearValues = clears.data();
        vkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

        VkDeviceSize voff = 0;
        if (msaa4) {
            // Single-Pass 4x MSAA Forward+ GMEM: Sky -> 3D Diorama+Sprites (Tiled FP16 Lights) -> Particles -> On-Chip Hardware Resolve!
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_sky);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_gb, 0, 1, &ds_ubo, 0, nullptr);
            vkCmdDraw(cmd, 3, 1, 0, 0);

            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_fwd);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_cull, 0, 1, &ds_cull, 0, nullptr);
            vkCmdBindVertexBuffers(cmd, 0, 1, &vb.buf, &voff);
            vkCmdBindIndexBuffer(cmd, ib.buf, 0, VK_INDEX_TYPE_UINT32);
            vkCmdDrawIndexed(cmd, static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);

            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_part);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_part, 0, 1, &ds_ssbo, 0, nullptr);
            vkCmdPushConstants(cmd, pl_part, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(draw_pc), &draw_pc);
            vkCmdDraw(cmd, 6, out_result.gpu_particles, 0, 0);
        } else {
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_gb);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_gb, 0, 1, &ds_ubo, 0, nullptr);
            vkCmdBindVertexBuffers(cmd, 0, 1, &vb.buf, &voff);
            vkCmdBindIndexBuffer(cmd, ib.buf, 0, VK_INDEX_TYPE_UINT32);
            vkCmdDrawIndexed(cmd, static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);

            vkCmdNextSubpass(cmd, VK_SUBPASS_CONTENTS_INLINE);
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_lit);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_lit, 0, 1, &ds_gmem, 0, nullptr);
            vkCmdDraw(cmd, 3, 1, 0, 0);

            vkCmdNextSubpass(cmd, VK_SUBPASS_CONTENTS_INLINE);
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_part);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_part, 0, 1, &ds_ssbo, 0, nullptr);
            vkCmdPushConstants(cmd, pl_part, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(draw_pc), &draw_pc);
            vkCmdDraw(cmd, 6, out_result.gpu_particles, 0, 0);
        }

        vkCmdEndRenderPass(cmd);
        vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, qpool, 2);

        if (is_last && !dump_ppm_path.empty()) {
            VkBufferImageCopy region{};
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            region.imageExtent = {width, height, 1};
            vkCmdCopyImageToBuffer(cmd, final_color.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback_buf.buf, 1, &region);
        }

        vkEndCommandBuffer(cmd);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount = 1; si.pCommandBuffers = &cmd;
        VK_CHECK(vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE), "vkQueueSubmit GMEM");
        VK_CHECK(vkQueueWaitIdle(queue), "vkQueueWaitIdle GMEM");

        uint64_t ts[3]{};
        vkGetQueryPoolResults(dev, qpool, 0, 3, sizeof(ts), ts, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
        if (f >= warmup) {
            comp_times_ms.push_back(static_cast<double>(ts[1] - ts[0]) * ns_per_tick / 1e6);
            gmem_times_ms.push_back(static_cast<double>(ts[2] - ts[0]) * ns_per_tick / 1e6);
        }
    }

    if (!dump_ppm_path.empty()) {
        write_ppm(dump_ppm_path, width, height, reinterpret_cast<const uint8_t*>(readback_buf.mapped));
        out_result.dumped_image_path = dump_ppm_path;
    }

    // 9. Optional Naive IMR Multi-Pass A/B Benchmark (1x Deferred flushing G-Buffer to LPDDR5X for 100% fair visual & silicon comparison!)
    if (run_naive_ab_bench) {
        ImageRes n_albedo{}, n_normal{}, n_emdepth{}, n_depth{};
        const VkImageUsageFlags samp_col = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        if (!create_image(phys, dev, width, height, VK_FORMAT_R8G8B8A8_UNORM, samp_col, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, false, n_albedo, out_error)) return false;
        if (!create_image(phys, dev, width, height, VK_FORMAT_R8G8B8A8_UNORM, samp_col, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, false, n_normal, out_error)) return false;
        if (!create_image(phys, dev, width, height, VK_FORMAT_R16G16B16A16_SFLOAT, samp_col, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, false, n_emdepth, out_error)) return false;
        if (!create_image(phys, dev, width, height, VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, VK_SAMPLE_COUNT_1_BIT, false, n_depth, out_error)) return false;

        VkSamplerCreateInfo sci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO}; sci.magFilter = VK_FILTER_NEAREST; sci.minFilter = VK_FILTER_NEAREST;
        VkSampler sampler{}; VK_CHECK(vkCreateSampler(dev, &sci, nullptr, &sampler), "sampler");

        VkAttachmentDescription na1[4]{};
        for (int i = 0; i < 3; ++i) {
            na1[i].format = (i == 2) ? VK_FORMAT_R16G16B16A16_SFLOAT : VK_FORMAT_R8G8B8A8_UNORM;
            na1[i].samples = VK_SAMPLE_COUNT_1_BIT; na1[i].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; na1[i].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            na1[i].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; na1[i].finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        }
        na1[3].format = VK_FORMAT_D32_SFLOAT; na1[3].samples = VK_SAMPLE_COUNT_1_BIT; na1[3].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; na1[3].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        na1[3].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; na1[3].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        VkAttachmentReference nsp1_c[3] = {{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}, {1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}, {2, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}};
        VkAttachmentReference nsp1_d{3, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        VkSubpassDescription nsp1{}; nsp1.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; nsp1.colorAttachmentCount = 3; nsp1.pColorAttachments = nsp1_c; nsp1.pDepthStencilAttachment = &nsp1_d;
        VkRenderPassCreateInfo nrp1_ci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO}; nrp1_ci.attachmentCount = 4; nrp1_ci.pAttachments = na1; nrp1_ci.subpassCount = 1; nrp1_ci.pSubpasses = &nsp1;
        VkRenderPass nrp1{}; VK_CHECK(vkCreateRenderPass(dev, &nrp1_ci, nullptr, &nrp1), "nrp1");

        VkImageView nfb1_v[4] = {n_albedo.view, n_normal.view, n_emdepth.view, n_depth.view};
        VkFramebufferCreateInfo nfb1_ci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO}; nfb1_ci.renderPass = nrp1; nfb1_ci.attachmentCount = 4; nfb1_ci.pAttachments = nfb1_v; nfb1_ci.width = width; nfb1_ci.height = height; nfb1_ci.layers = 1;
        VkFramebuffer nfb1{}; VK_CHECK(vkCreateFramebuffer(dev, &nfb1_ci, nullptr, &nfb1), "nfb1");

        VkAttachmentDescription na2{}; na2.format = VK_FORMAT_R8G8B8A8_UNORM; na2.samples = VK_SAMPLE_COUNT_1_BIT; na2.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; na2.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        na2.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; na2.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        VkAttachmentReference n2c{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription nsp2{}; nsp2.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; nsp2.colorAttachmentCount = 1; nsp2.pColorAttachments = &n2c;
        VkRenderPassCreateInfo nrp2_ci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO}; nrp2_ci.attachmentCount = 1; nrp2_ci.pAttachments = &na2; nrp2_ci.subpassCount = 1; nrp2_ci.pSubpasses = &nsp2;
        VkRenderPass nrp2{}; VK_CHECK(vkCreateRenderPass(dev, &nrp2_ci, nullptr, &nrp2), "nrp2");

        VkFramebufferCreateInfo nfb2_ci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO}; nfb2_ci.renderPass = nrp2; nfb2_ci.attachmentCount = 1; nfb2_ci.pAttachments = &final_color.view; nfb2_ci.width = width; nfb2_ci.height = height; nfb2_ci.layers = 1;
        VkFramebuffer nfb2{}; VK_CHECK(vkCreateFramebuffer(dev, &nfb2_ci, nullptr, &nfb2), "nfb2");

        VkDescriptorSetLayoutBinding b_naive[5] = {
            {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
            {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
            {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
            {3, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
            {4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}
        };
        VkDescriptorSetLayoutCreateInfo dsl_n_ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dsl_n_ci.bindingCount = 5; dsl_n_ci.pBindings = b_naive;
        VkDescriptorSetLayout dsl_naive{}; VK_CHECK(vkCreateDescriptorSetLayout(dev, &dsl_n_ci, nullptr, &dsl_naive), "dsl_naive");
        VkDescriptorSet ds_naive{}; if (!alloc_set(dsl_naive, ds_naive)) return false;

        VkDescriptorImageInfo ni[3] = {{sampler, n_albedo.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {sampler, n_normal.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {sampler, n_emdepth.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
        VkWriteDescriptorSet nw[5]{};
        for (int i = 0; i < 3; ++i) nw[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_naive, static_cast<uint32_t>(i), 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &ni[i], nullptr, nullptr};
        nw[3] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_naive, 3, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &ubo_info, nullptr};
        nw[4] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_naive, 4, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &tile_info, nullptr};
        vkUpdateDescriptorSets(dev, 5, nw, 0, nullptr);

        VkPipelineLayout pl_nlit{}; if (!make_pl(dsl_naive, 0, 0, pl_nlit)) return false;

        VkGraphicsPipelineCreateInfo gp_ngb = gp_gb; gp_ngb.pMultisampleState = &ms_1x; gp_ngb.renderPass = nrp1; gp_ngb.subpass = 0;
        VkPipeline pipe_ngb{}; VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_ngb, nullptr, &pipe_ngb), "pipe_ngb");
        VkPipelineShaderStageCreateInfo st_nlit[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, sm_lit_vert, "main", nullptr}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, sm_naive_frag, "main", nullptr}};
        VkGraphicsPipelineCreateInfo gp_nlit = gp_lit; gp_nlit.pStages = st_nlit; gp_nlit.layout = pl_nlit; gp_nlit.renderPass = nrp2; gp_nlit.subpass = 0;
        VkPipeline pipe_nlit{}; VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_nlit, nullptr, &pipe_nlit), "pipe_nlit");
        VkPipelineDepthStencilStateCreateInfo ds_npart{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        VkGraphicsPipelineCreateInfo gp_npart = gp_part; gp_npart.pMultisampleState = &ms_1x; gp_npart.pDepthStencilState = &ds_npart; gp_npart.renderPass = nrp2; gp_npart.subpass = 0;
        VkPipeline pipe_npart{}; VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_npart, nullptr, &pipe_npart), "pipe_npart");

        ParticleDrawPush draw_pc{ubo.viewProj, {1, 0, 0, 0}, {0, 1, 0, 0}};
        VkClearValue nclears[4]{}; nclears[3].depthStencil = {1.0f, 0};
        std::vector<double> naive_times_ms; naive_times_ms.reserve(frames);

        for (uint32_t f = 0; f < total_iters; ++f) {
            vkResetCommandBuffer(cmd, 0);
            VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; vkBeginCommandBuffer(cmd, &bi);
            vkCmdResetQueryPool(cmd, qpool, 0, 4);
            vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, qpool, 0);

            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe_cull);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl_cull, 0, 1, &ds_cull, 0, nullptr);
            vkCmdDispatch(cmd, tilesX, tilesY, 1);

            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe_comp);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl_comp, 0, 1, &ds_ssbo, 0, nullptr);
            ParticlePush pc{}; pc.gravity_dt[1] = -6.0f; pc.gravity_dt[3] = 1.0f / 60.0f;
            pc.bounds_min[0] = -13.0f; pc.bounds_min[2] = -7.0f; pc.bounds_max[0] = 13.0f; pc.bounds_max[1] = 9.5f; pc.bounds_max[2] = 7.5f;
            pc.max_particles = out_result.gpu_particles; pc.theme_id = theme_id;
            vkCmdPushConstants(cmd, pl_comp, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
            vkCmdDispatch(cmd, (out_result.gpu_particles + 63u) / 64u, 1, 1);

            VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER}; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
            vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, qpool, 1);

            VkRenderPassBeginInfo r1{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO}; r1.renderPass = nrp1; r1.framebuffer = nfb1; r1.renderArea = {{0, 0}, {width, height}}; r1.clearValueCount = 4; r1.pClearValues = nclears;
            vkCmdBeginRenderPass(cmd, &r1, VK_SUBPASS_CONTENTS_INLINE);
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_ngb);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_gb, 0, 1, &ds_ubo, 0, nullptr);
            VkDeviceSize voff = 0; vkCmdBindVertexBuffers(cmd, 0, 1, &vb.buf, &voff); vkCmdBindIndexBuffer(cmd, ib.buf, 0, VK_INDEX_TYPE_UINT32);
            vkCmdDrawIndexed(cmd, static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);
            vkCmdEndRenderPass(cmd);

            VkRenderPassBeginInfo r2{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO}; r2.renderPass = nrp2; r2.framebuffer = nfb2; r2.renderArea = {{0, 0}, {width, height}}; r2.clearValueCount = 1; r2.pClearValues = &nclears[0];
            vkCmdBeginRenderPass(cmd, &r2, VK_SUBPASS_CONTENTS_INLINE);
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_nlit);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_nlit, 0, 1, &ds_naive, 0, nullptr);
            vkCmdDraw(cmd, 3, 1, 0, 0);
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_npart);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_part, 0, 1, &ds_ssbo, 0, nullptr);
            vkCmdPushConstants(cmd, pl_part, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(draw_pc), &draw_pc);
            vkCmdDraw(cmd, 6, out_result.gpu_particles, 0, 0);
            vkCmdEndRenderPass(cmd);

            vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, qpool, 2);
            vkEndCommandBuffer(cmd);
            VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount = 1; si.pCommandBuffers = &cmd;
            VK_CHECK(vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE), "vkQueueSubmit Naive");
            VK_CHECK(vkQueueWaitIdle(queue), "vkQueueWaitIdle Naive");

            uint64_t ts[3]{}; vkGetQueryPoolResults(dev, qpool, 0, 3, sizeof(ts), ts, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
            if (f >= warmup) naive_times_ms.push_back(static_cast<double>(ts[2] - ts[0]) * ns_per_tick / 1e6);
        }
        double sum = 0.0; for (double v : naive_times_ms) sum += v;
        out_result.naive_imr_avg_ms = naive_times_ms.empty() ? 0.0 : (sum / naive_times_ms.size());
    }

    // Aggregate timestamps & Luau state
    double g_sum = 0.0, c_sum = 0.0;
    for (double v : gmem_times_ms) g_sum += v;
    for (double v : comp_times_ms) c_sum += v;
    out_result.gmem_avg_ms = gmem_times_ms.empty() ? 0.0 : (g_sum / gmem_times_ms.size());
    out_result.gmem_compute_ms = comp_times_ms.empty() ? 0.0 : (c_sum / comp_times_ms.size());
    std::sort(gmem_times_ms.begin(), gmem_times_ms.end());
    out_result.gmem_p95_ms = gmem_times_ms.empty() ? 0.0 : gmem_times_ms[static_cast<size_t>(gmem_times_ms.size() * 0.95)];
    if (out_result.naive_imr_avg_ms > 0.0 && out_result.gmem_avg_ms > 0.0)
        out_result.speedup_pct = ((out_result.naive_imr_avg_ms - out_result.gmem_avg_ms) / out_result.naive_imr_avg_ms) * 100.0;

    out_result.kgsl_model = read_sysfs_string("/sys/class/kgsl/kgsl-3d0/gpu_model");
    out_result.kgsl_clock_mhz = read_sysfs_int("/sys/class/kgsl/kgsl-3d0/clock_mhz");
    out_result.kgsl_max_clock_mhz = read_sysfs_int("/sys/class/kgsl/kgsl-3d0/max_clock_mhz");
    out_result.kgsl_temp_c = static_cast<float>(read_sysfs_int("/sys/class/kgsl/kgsl-3d0/temp")) / 1000.0f;

    out_result.luau_ticks = luau.ticks_executed();
    out_result.luau_banner = world.hud_banner;
    out_result.luau_combo = world.hud_combo;
    if (auto it = world.entities.find("player"); it != world.entities.end()) {
        out_result.player_x = it->second.x;
        out_result.player_z = it->second.z;
    }

    const double budget_ms = 1000.0 / static_cast<double>(cart.meta.target_fps > 0 ? cart.meta.target_fps : 60);
    out_result.within_budget = out_result.gmem_avg_ms <= budget_ms;

    vkDeviceWaitIdle(dev);
    vkDestroyDevice(dev, nullptr);
    vkDestroyInstance(instance, nullptr);
    return true;
}

bool AdrenoRealVulkanRenderer::run_live_console_server(
    const std::vector<LoadedCartridge>& cartridges,
    const std::string& shader_dir,
    uint32_t width,
    uint32_t height,
    uint16_t tcp_port,
    bool msaa4,
    std::string& out_error
) {
    if (cartridges.empty()) { out_error = "No cartridges supplied"; return false; }

    const uint32_t tilesX = (width + 63u) / 64u;
    const uint32_t tilesY = (height + 63u) / 64u;
    const uint32_t totalTiles = tilesX * tilesY;
    const uint32_t max_particles = 16000u;

    LinuxGamepadDriver hw_gamepad;
    hw_gamepad.initialize();

    size_t active_idx = 0;
    uint32_t theme_id = theme_id_from_cart(cartridges[0]);
    LiveGameWorld world;
    world.hw_gamepad = &hw_gamepad;
    world.reset_for_theme(theme_id);

    LuauScriptEngine luau;
    if (!luau.load_and_init(cartridges[0].luau_code, &world, out_error)) return false;

    // Vulkan 1.3 Setup (same Adreno 740 GMEM + 64x64 Tiled Light Culling + Compute Particles!)
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "AdrenoForge Live Console";
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance instance{}; VK_CHECK(vkCreateInstance(&ici, nullptr, &instance), "vkCreateInstance");

    uint32_t dev_count = 0; vkEnumeratePhysicalDevices(instance, &dev_count, nullptr);
    std::vector<VkPhysicalDevice> devs(dev_count); vkEnumeratePhysicalDevices(instance, &dev_count, devs.data());
    VkPhysicalDevice phys = devs[0];
    for (auto d : devs) { VkPhysicalDeviceProperties p{}; vkGetPhysicalDeviceProperties(d, &p); if (p.vendorID == 0x5143) { phys = d; break; } }
    VkPhysicalDeviceProperties props{}; vkGetPhysicalDeviceProperties(phys, &props);

    uint32_t qf_count = 0; vkGetPhysicalDeviceQueueFamilyProperties(phys, &qf_count, nullptr);
    std::vector<VkQueueFamilyProperties> qfs(qf_count); vkGetPhysicalDeviceQueueFamilyProperties(phys, &qf_count, qfs.data());
    uint32_t qf_idx = 0;
    for (uint32_t i = 0; i < qf_count; ++i)
        if ((qfs[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) == (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) { qf_idx = i; break; }

    float qprio = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; qci.queueFamilyIndex = qf_idx; qci.queueCount = 1; qci.pQueuePriorities = &qprio;
    VkPhysicalDeviceVulkan12Features feat12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES}; feat12.shaderFloat16 = VK_TRUE;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.pNext = &feat12; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
    VkDevice dev{}; VK_CHECK(vkCreateDevice(phys, &dci, nullptr, &dev), "vkCreateDevice");
    VkQueue queue{}; vkGetDeviceQueue(dev, qf_idx, 0, &queue);

    auto load_mod = [&](const std::string& name, VkShaderModule& mod) -> bool {
        std::vector<uint32_t> spv;
        if (!load_spirv(shader_dir + "/" + name, spv, out_error)) return false;
        VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        sm.codeSize = spv.size() * 4; sm.pCode = spv.data();
        VK_CHECK(vkCreateShaderModule(dev, &sm, nullptr, &mod), "load_mod " + name);
        return true;
    };
    VkShaderModule sm_gb_vert{}, sm_lit_vert{}, sm_fwd_frag{}, sm_sky_frag{}, sm_part_comp{}, sm_part_vert{}, sm_part_frag{}, sm_cull_comp{};
    if (!load_mod("hd2d_gbuffer.vert.spv", sm_gb_vert) || !load_mod("hd2d_fullscreen.vert.spv", sm_lit_vert) ||
        !load_mod("hd2d_forward_plus.frag.spv", sm_fwd_frag) || !load_mod("hd2d_sky.frag.spv", sm_sky_frag) ||
        !load_mod("gpu_particles.comp.spv", sm_part_comp) || !load_mod("hd2d_particles.vert.spv", sm_part_vert) ||
        !load_mod("hd2d_particles.frag.spv", sm_part_frag) || !load_mod("tiled_light_cull.comp.spv", sm_cull_comp)) return false;

    const VkSampleCountFlagBits samples = msaa4 ? VK_SAMPLE_COUNT_4_BIT : VK_SAMPLE_COUNT_1_BIT;
    const VkImageUsageFlags trans_ms  = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
    const VkImageUsageFlags trans_dep = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;

    ImageRes ms_color{}, gmem_depth{}, final_color{};
    if (!create_image(phys, dev, width, height, VK_FORMAT_D32_SFLOAT, trans_dep, VK_IMAGE_ASPECT_DEPTH_BIT, samples, true, gmem_depth, out_error) ||
        !create_image(phys, dev, width, height, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, false, final_color, out_error)) return false;
    if (msaa4) {
        if (!create_image(phys, dev, width, height, VK_FORMAT_R8G8B8A8_UNORM, trans_ms, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_4_BIT, true, ms_color, out_error)) return false;
    }

    VkRenderPass gmem_rp{};
    VkFramebuffer gmem_fb{};
    std::vector<VkClearValue> clears;
    if (msaa4) {
        VkAttachmentDescription fatts[3]{};
        fatts[0] = {0, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_4_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        fatts[1] = {0, VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_4_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        fatts[2] = {0, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
        VkAttachmentReference c_ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}, d_ref{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL}, r_ref{2, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription sp{}; sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sp.colorAttachmentCount = 1; sp.pColorAttachments = &c_ref; sp.pResolveAttachments = &r_ref; sp.pDepthStencilAttachment = &d_ref;
        VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO}; rpci.attachmentCount = 3; rpci.pAttachments = fatts; rpci.subpassCount = 1; rpci.pSubpasses = &sp;
        VK_CHECK(vkCreateRenderPass(dev, &rpci, nullptr, &gmem_rp), "rp");
        VkImageView views[3] = {ms_color.view, gmem_depth.view, final_color.view};
        VkFramebufferCreateInfo fbci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO}; fbci.renderPass = gmem_rp; fbci.attachmentCount = 3; fbci.pAttachments = views; fbci.width = width; fbci.height = height; fbci.layers = 1;
        VK_CHECK(vkCreateFramebuffer(dev, &fbci, nullptr, &gmem_fb), "fb");
        clears.resize(3); clears[1].depthStencil = {1.0f, 0};
    } else {
        VkAttachmentDescription fatts[2]{};
        fatts[0] = {0, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
        fatts[1] = {0, VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        VkAttachmentReference c_ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}, d_ref{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        VkSubpassDescription sp{}; sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sp.colorAttachmentCount = 1; sp.pColorAttachments = &c_ref; sp.pDepthStencilAttachment = &d_ref;
        VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO}; rpci.attachmentCount = 2; rpci.pAttachments = fatts; rpci.subpassCount = 1; rpci.pSubpasses = &sp;
        VK_CHECK(vkCreateRenderPass(dev, &rpci, nullptr, &gmem_rp), "rp1x");
        VkImageView views[2] = {final_color.view, gmem_depth.view};
        VkFramebufferCreateInfo fbci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO}; fbci.renderPass = gmem_rp; fbci.attachmentCount = 2; fbci.pAttachments = views; fbci.width = width; fbci.height = height; fbci.layers = 1;
        VK_CHECK(vkCreateFramebuffer(dev, &fbci, nullptr, &gmem_fb), "fb1x");
        clears.resize(2); clears[1].depthStencil = {1.0f, 0};
    }

    BufferRes vb{}, ib{}, ubo_buf{}, part_ssbo{}, tile_ssbo{}, readback_buf{};
    const VkMemoryPropertyFlags host_coh = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    if (!create_buffer(phys, dev, 16384 * sizeof(Vertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, host_coh, vb, out_error) ||
        !create_buffer(phys, dev, 32768 * sizeof(uint32_t), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, host_coh, ib, out_error) ||
        !create_buffer(phys, dev, sizeof(SceneUBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, host_coh, ubo_buf, out_error) ||
        !create_buffer(phys, dev, totalTiles * sizeof(TileLightListGPU), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, tile_ssbo, out_error) ||
        !create_buffer(phys, dev, max_particles * sizeof(ParticleGPU), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, host_coh, part_ssbo, out_error) ||
        !create_buffer(phys, dev, static_cast<VkDeviceSize>(width) * height * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, host_coh, readback_buf, out_error)) return false;

    auto seed_particles = [&](uint32_t tid) {
        std::vector<ParticleGPU> pts(max_particles);
        uint32_t rng = 0xCAFEBABEu ^ (tid * 9973u);
        auto r01 = [&]() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return static_cast<float>(rng & 0xFFFFu) / 65535.0f; };
        for (uint32_t i = 0; i < max_particles; ++i) {
            auto& p = pts[i];
            p.pos_life[0] = -13.0f + r01() * 26.0f; p.pos_life[1] = r01() * 9.5f; p.pos_life[2] = -7.0f + r01() * 14.5f; p.pos_life[3] = 0.2f + r01() * 0.8f;
            if (tid == 0) {
                p.vel_scale[0] = -1.2f; p.vel_scale[1] = -14.0f - r01() * 5.0f; p.vel_scale[2] = 0.0f; p.vel_scale[3] = 0.045f;
                bool c = (i & 1) == 0; p.color[0] = c ? 0.25f : 1.0f; p.color[1] = c ? 0.90f : 0.30f; p.color[2] = c ? 1.0f : 0.78f; p.color[3] = 0.55f;
            } else if (tid == 1) {
                p.vel_scale[0] = (r01() - 0.5f) * 1.4f; p.vel_scale[1] = 1.2f + r01() * 2.2f; p.vel_scale[2] = (r01() - 0.5f) * 1.4f; p.vel_scale[3] = 0.052f;
                p.color[0] = 1.0f; p.color[1] = 0.45f + r01() * 0.4f; p.color[2] = 0.12f; p.color[3] = 0.75f;
            } else {
                p.vel_scale[0] = (r01() - 0.5f) * 1.1f; p.vel_scale[1] = 0.35f + r01() * 0.9f; p.vel_scale[2] = (r01() - 0.5f) * 1.1f; p.vel_scale[3] = 0.055f;
                bool fox = (i % 3 != 0); p.color[0] = fox ? 0.25f : 1.0f; p.color[1] = fox ? 1.0f : 0.24f; p.color[2] = fox ? 0.85f : 0.18f; p.color[3] = 0.72f;
            }
        }
        std::memcpy(part_ssbo.mapped, pts.data(), pts.size() * sizeof(ParticleGPU));
    };
    seed_particles(theme_id);

    VkDescriptorSetLayoutBinding b_ubo{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo dsl_ubo_ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dsl_ubo_ci.bindingCount = 1; dsl_ubo_ci.pBindings = &b_ubo;
    VkDescriptorSetLayout dsl_ubo{}; VK_CHECK(vkCreateDescriptorSetLayout(dev, &dsl_ubo_ci, nullptr, &dsl_ubo), "dsl_ubo");
    VkDescriptorSetLayoutBinding b_cull[2] = {
        {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}
    };
    VkDescriptorSetLayoutCreateInfo dsl_cull_ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dsl_cull_ci.bindingCount = 2; dsl_cull_ci.pBindings = b_cull;
    VkDescriptorSetLayout dsl_cull{}; VK_CHECK(vkCreateDescriptorSetLayout(dev, &dsl_cull_ci, nullptr, &dsl_cull), "dsl_cull");
    VkDescriptorSetLayoutBinding b_ssbo{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo dsl_ssbo_ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dsl_ssbo_ci.bindingCount = 1; dsl_ssbo_ci.pBindings = &b_ssbo;
    VkDescriptorSetLayout dsl_ssbo{}; VK_CHECK(vkCreateDescriptorSetLayout(dev, &dsl_ssbo_ci, nullptr, &dsl_ssbo), "dsl_ssbo");

    VkDescriptorPoolSize psizes[2] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 6}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 6}};
    VkDescriptorPoolCreateInfo dpci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dpci.maxSets = 6; dpci.poolSizeCount = 2; dpci.pPoolSizes = psizes;
    VkDescriptorPool dpool{}; VK_CHECK(vkCreateDescriptorPool(dev, &dpci, nullptr, &dpool), "dpool");
    auto alloc_set = [&](VkDescriptorSetLayout l, VkDescriptorSet& s) {
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; ai.descriptorPool = dpool; ai.descriptorSetCount = 1; ai.pSetLayouts = &l;
        return vkAllocateDescriptorSets(dev, &ai, &s) == VK_SUCCESS;
    };
    VkDescriptorSet ds_ubo{}, ds_cull{}, ds_ssbo{};
    if (!alloc_set(dsl_ubo, ds_ubo) || !alloc_set(dsl_cull, ds_cull) || !alloc_set(dsl_ssbo, ds_ssbo)) return false;

    VkDescriptorBufferInfo ubo_info{ubo_buf.buf, 0, sizeof(SceneUBO)}, ssbo_info{part_ssbo.buf, 0, max_particles * sizeof(ParticleGPU)}, tile_info{tile_ssbo.buf, 0, totalTiles * sizeof(TileLightListGPU)};
    VkWriteDescriptorSet writes[4] = {
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_ubo, 0, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &ubo_info, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_cull, 0, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &ubo_info, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_cull, 1, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &tile_info, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_ssbo, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &ssbo_info, nullptr}
    };
    vkUpdateDescriptorSets(dev, 4, writes, 0, nullptr);

    auto make_pl = [&](VkDescriptorSetLayout dsl, uint32_t pc_sz, VkShaderStageFlags pc_st, VkPipelineLayout& pl) {
        VkPushConstantRange pcr{pc_st, 0, pc_sz};
        VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; plci.setLayoutCount = 1; plci.pSetLayouts = &dsl;
        if (pc_sz > 0) { plci.pushConstantRangeCount = 1; plci.pPushConstantRanges = &pcr; }
        return vkCreatePipelineLayout(dev, &plci, nullptr, &pl) == VK_SUCCESS;
    };
    VkPipelineLayout pl_sky{}, pl_fwd{}, pl_comp{}, pl_part{};
    if (!make_pl(dsl_ubo, 0, 0, pl_sky) || !make_pl(dsl_cull, 0, 0, pl_fwd) ||
        !make_pl(dsl_ssbo, sizeof(ParticlePush), VK_SHADER_STAGE_COMPUTE_BIT, pl_comp) ||
        !make_pl(dsl_ssbo, sizeof(ParticleDrawPush), VK_SHADER_STAGE_VERTEX_BIT, pl_part)) return false;

    VkComputePipelineCreateInfo cp_part{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; cp_part.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm_part_comp, "main", nullptr}; cp_part.layout = pl_comp;
    VkPipeline pipe_comp{}; VK_CHECK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cp_part, nullptr, &pipe_comp), "pipe_comp");
    VkComputePipelineCreateInfo cp_cull{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; cp_cull.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm_cull_comp, "main", nullptr}; cp_cull.layout = pl_fwd;
    VkPipeline pipe_cull{}; VK_CHECK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cp_cull, nullptr, &pipe_cull), "pipe_cull");

    VkViewport vp{0, 0, static_cast<float>(width), static_cast<float>(height), 0.0f, 1.0f};
    VkRect2D scissor{{0, 0}, {width, height}};
    VkPipelineViewportStateCreateInfo vpci{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO}; vpci.viewportCount = 1; vpci.pViewports = &vp; vpci.scissorCount = 1; vpci.pScissors = &scissor;
    VkPipelineMultisampleStateCreateInfo ms_st{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; ms_st.rasterizationSamples = samples;
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO}; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO}; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; rs.lineWidth = 1.0f;
    VkVertexInputBindingDescription vbind{0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription vattrs[5] = {{0,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,pos)}, {1,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,normal)}, {2,0,VK_FORMAT_R32G32_SFLOAT,offsetof(Vertex,uv)}, {3,0,VK_FORMAT_R32G32B32A32_SFLOAT,offsetof(Vertex,color)}, {4,0,VK_FORMAT_R32G32B32A32_SFLOAT,offsetof(Vertex,emission)}};
    VkPipelineVertexInputStateCreateInfo vi_gb{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO}; vi_gb.vertexBindingDescriptionCount = 1; vi_gb.pVertexBindingDescriptions = &vbind; vi_gb.vertexAttributeDescriptionCount = 5; vi_gb.pVertexAttributeDescriptions = vattrs;
    VkPipelineVertexInputStateCreateInfo vi_empty{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineDepthStencilStateCreateInfo ds_gb{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO}; ds_gb.depthTestEnable = VK_TRUE; ds_gb.depthWriteEnable = VK_TRUE; ds_gb.depthCompareOp = VK_COMPARE_OP_LESS;
    VkPipelineDepthStencilStateCreateInfo ds_off{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    VkPipelineDepthStencilStateCreateInfo ds_part{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO}; ds_part.depthTestEnable = VK_TRUE; ds_part.depthWriteEnable = VK_FALSE; ds_part.depthCompareOp = VK_COMPARE_OP_LESS;

    VkPipelineColorBlendAttachmentState cba_one{}; cba_one.colorWriteMask = 0xF;
    VkPipelineColorBlendStateCreateInfo cb_one{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb_one.attachmentCount = 1; cb_one.pAttachments = &cba_one;
    VkPipelineColorBlendAttachmentState cba_add{}; cba_add.blendEnable = VK_TRUE; cba_add.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; cba_add.dstColorBlendFactor = VK_BLEND_FACTOR_ONE; cba_add.colorBlendOp = VK_BLEND_OP_ADD; cba_add.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; cba_add.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; cba_add.alphaBlendOp = VK_BLEND_OP_ADD; cba_add.colorWriteMask = 0xF;
    VkPipelineColorBlendStateCreateInfo cb_add{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb_add.attachmentCount = 1; cb_add.pAttachments = &cba_add;

    VkPipelineShaderStageCreateInfo st_sky[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_VERTEX_BIT,sm_lit_vert,"main",nullptr},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_FRAGMENT_BIT,sm_sky_frag,"main",nullptr}};
    VkGraphicsPipelineCreateInfo gp_sky{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO}; gp_sky.stageCount = 2; gp_sky.pStages = st_sky; gp_sky.pVertexInputState = &vi_empty; gp_sky.pInputAssemblyState = &ia; gp_sky.pViewportState = &vpci; gp_sky.pRasterizationState = &rs; gp_sky.pMultisampleState = &ms_st; gp_sky.pDepthStencilState = &ds_off; gp_sky.pColorBlendState = &cb_one; gp_sky.layout = pl_sky; gp_sky.renderPass = gmem_rp; gp_sky.subpass = 0;
    VkPipeline pipe_sky{}; VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_sky, nullptr, &pipe_sky), "pipe_sky");

    VkPipelineShaderStageCreateInfo st_fwd[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_VERTEX_BIT,sm_gb_vert,"main",nullptr},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_FRAGMENT_BIT,sm_fwd_frag,"main",nullptr}};
    VkGraphicsPipelineCreateInfo gp_fwd{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO}; gp_fwd.stageCount = 2; gp_fwd.pStages = st_fwd; gp_fwd.pVertexInputState = &vi_gb; gp_fwd.pInputAssemblyState = &ia; gp_fwd.pViewportState = &vpci; gp_fwd.pRasterizationState = &rs; gp_fwd.pMultisampleState = &ms_st; gp_fwd.pDepthStencilState = &ds_gb; gp_fwd.pColorBlendState = &cb_one; gp_fwd.layout = pl_fwd; gp_fwd.renderPass = gmem_rp; gp_fwd.subpass = 0;
    VkPipeline pipe_fwd{}; VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_fwd, nullptr, &pipe_fwd), "pipe_fwd");

    VkPipelineShaderStageCreateInfo st_part[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_VERTEX_BIT,sm_part_vert,"main",nullptr},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_FRAGMENT_BIT,sm_part_frag,"main",nullptr}};
    VkGraphicsPipelineCreateInfo gp_part{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO}; gp_part.stageCount = 2; gp_part.pStages = st_part; gp_part.pVertexInputState = &vi_empty; gp_part.pInputAssemblyState = &ia; gp_part.pViewportState = &vpci; gp_part.pRasterizationState = &rs; gp_part.pMultisampleState = &ms_st; gp_part.pDepthStencilState = &ds_part; gp_part.pColorBlendState = &cb_add; gp_part.layout = pl_part; gp_part.renderPass = gmem_rp; gp_part.subpass = 0;
    VkPipeline pipe_part{}; VK_CHECK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_part, nullptr, &pipe_part), "pipe_part");

    VkCommandPoolCreateInfo cp_ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; cp_ci.queueFamilyIndex = qf_idx; cp_ci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VkCommandPool cmd_pool{}; VK_CHECK(vkCreateCommandPool(dev, &cp_ci, nullptr, &cmd_pool), "cmd_pool");
    VkCommandBufferAllocateInfo cb_ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; cb_ai.commandPool = cmd_pool; cb_ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cb_ai.commandBufferCount = 1;
    VkCommandBuffer cmd{}; VK_CHECK(vkAllocateCommandBuffers(dev, &cb_ai, &cmd), "cmd");
    VkQueryPoolCreateInfo qpci{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO}; qpci.queryType = VK_QUERY_TYPE_TIMESTAMP; qpci.queryCount = 2;
    VkQueryPool qpool{}; VK_CHECK(vkCreateQueryPool(dev, &qpci, nullptr, &qpool), "qpool");

    int srv_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    ::setsockopt(srv_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_addr.s_addr = INADDR_ANY; addr.sin_port = htons(tcp_port);
    if (::bind(srv_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0 || ::listen(srv_fd, 4) < 0) {
        out_error = "Failed to bind TCP live server on port " + std::to_string(tcp_port);
        return false;
    }
    ::fcntl(srv_fd, F_SETFL, O_NONBLOCK);

    std::cerr << "[AdrenoForge Live Console] Ready on :" << tcp_port
              << " | GPU=" << props.deviceName
              << " | Forward+MSAA=" << (msaa4 ? "4x" : "1x")
              << " | LuauARM64=" << (luau.is_native_codegen_enabled() ? "ON" : "OFF")
              << " | Gamepad=" << hw_gamepad.gamepad_device_name()
              << " | Haptics=" << hw_gamepad.haptics_device_name()
              << " | Cartridges=" << cartridges.size() << "\n" << std::flush;

    int client_fd = -1;
    std::vector<uint16_t> rgb565_buf(static_cast<size_t>(width) * height);
    std::vector<Vertex> verts;
    std::vector<uint32_t> indices;
    SceneUBO ubo{};

    const Mat4 proj = Mat4::perspective(36.0f * 3.14159265f / 180.0f, static_cast<float>(width) / static_cast<float>(height), 0.2f, 80.0f);
    const double ns_per_tick = static_cast<double>(props.limits.timestampPeriod);

    auto last_t = std::chrono::steady_clock::now();
    float elapsed = 0.0f;
    uint64_t frame_num = 0;
    int kgsl_mhz = 680;
    float kgsl_temp = 35.0f;
    double smooth_fps = 60.0;

    auto switch_cartridge = [&](size_t next_idx) {
        active_idx = next_idx % cartridges.size();
        theme_id = theme_id_from_cart(cartridges[active_idx]);
        world.reset_for_theme(theme_id);
        seed_particles(theme_id);
        std::string luau_err;
        luau.load_and_init(cartridges[active_idx].luau_code, &world, luau_err);
        hw_gamepad.trigger_haptics(0.6f, 0.07f);
    };

    while (true) {
        if (client_fd < 0) {
            int cfd = ::accept(srv_fd, nullptr, nullptr);
            if (cfd >= 0) {
                int nodelay = 1;
                ::setsockopt(cfd, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof(nodelay));
                ::fcntl(cfd, F_SETFL, O_NONBLOCK);
                client_fd = cfd;
                std::cerr << "[AdrenoForge Live Console] Display client connected!\n" << std::flush;
            } else {
                usleep(16000);
                continue;
            }
        }

        char cmd_buf[256];
        ssize_t nread = ::recv(client_fd, cmd_buf, sizeof(cmd_buf) - 1, 0);
        if (nread == 0) { ::close(client_fd); client_fd = -1; continue; }
        else if (nread > 0) {
            for (ssize_t i = 0; i < nread; ++i) {
                if (cmd_buf[i] == 'S') switch_cartridge(active_idx + 1);
                if (cmd_buf[i] == 'X') hw_gamepad.inject_virtual_button(Button::X, true);
                if (cmd_buf[i] == 'Y') hw_gamepad.inject_virtual_button(Button::Y, true);
                if (cmd_buf[i] == 'B') hw_gamepad.inject_virtual_button(Button::B, true);
                if (cmd_buf[i] == 'L') hw_gamepad.inject_virtual_button(Button::L1, true);
                if (cmd_buf[i] == 'x') hw_gamepad.inject_virtual_button(Button::X, false);
                if (cmd_buf[i] == 'y') hw_gamepad.inject_virtual_button(Button::Y, false);
                if (cmd_buf[i] == 'b') hw_gamepad.inject_virtual_button(Button::B, false);
                if (cmd_buf[i] == 'l') hw_gamepad.inject_virtual_button(Button::L1, false);
                if (cmd_buf[i] == 'D') hw_gamepad.inject_virtual_stick(0.8f, 0.0f);
                if (cmd_buf[i] == 'A') hw_gamepad.inject_virtual_stick(-0.8f, 0.0f);
                if (cmd_buf[i] == '0') hw_gamepad.inject_virtual_stick(0.0f, 0.0f);
            }
        }

        auto now = std::chrono::steady_clock::now();
        float dt = std::clamp(std::chrono::duration<float>(now - last_t).count(), 0.004f, 0.05f);
        last_t = now;
        elapsed += dt;
        smooth_fps = smooth_fps * 0.9 + (1.0 / std::max(dt, 0.001f)) * 0.1;

        world.gamepad = hw_gamepad.poll();
        if (world.gamepad.was_pressed(Button::R1) || world.gamepad.was_pressed(Button::Select)) {
            switch_cartridge(active_idx + 1);
        }

        std::string tick_err;
        luau.tick_update(dt, tick_err);

        const auto& active_cart = cartridges[active_idx];
        const uint32_t active_parts = std::min(std::max(active_cart.meta.gpu_particles, 4096u), max_particles);
        build_hd2d_scene_geometry(theme_id, world, verts, indices, ubo, active_cart.meta.dynamic_lights, tilesX, tilesY, width);
        std::memcpy(vb.mapped, verts.data(), verts.size() * sizeof(Vertex));
        std::memcpy(ib.mapped, indices.data(), indices.size() * sizeof(uint32_t));

        const Vec3f eye{world.juice.camera().position.x * 0.25f + std::sin(elapsed * 0.45f) * 0.4f + world.juice.camera().shake_offset.x,
                        6.2f + world.juice.camera().shake_offset.y, 13.8f};
        const Vec3f target{world.juice.camera().position.x * 0.25f, 1.3f, -1.0f};
        Mat4 view = Mat4::look_at(eye, target, {0.0f, 1.0f, 0.0f});
        ubo.viewProj = Mat4::mul(proj, view);
        ubo.invViewProj = Mat4::inverse(ubo.viewProj);
        ubo.cameraPosAndTime[0] = eye.x; ubo.cameraPosAndTime[1] = eye.y; ubo.cameraPosAndTime[2] = eye.z; ubo.cameraPosAndTime[3] = elapsed;
        std::memcpy(ubo_buf.mapped, &ubo, sizeof(SceneUBO));

        ParticleDrawPush draw_pc{ubo.viewProj, {1, 0, 0, 0}, {0, 1, 0, 0}};

        vkResetCommandBuffer(cmd, 0);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; vkBeginCommandBuffer(cmd, &bi);
        vkCmdResetQueryPool(cmd, qpool, 0, 2);
        vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, qpool, 0);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe_cull);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl_fwd, 0, 1, &ds_cull, 0, nullptr);
        vkCmdDispatch(cmd, tilesX, tilesY, 1);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe_comp);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl_comp, 0, 1, &ds_ssbo, 0, nullptr);
        ParticlePush pc{};
        pc.gravity_dt[0] = (theme_id == 0) ? -0.5f : 0.0f;
        pc.gravity_dt[1] = (theme_id == 0) ? -6.0f : (theme_id == 1 ? 0.8f : 0.2f);
        pc.gravity_dt[3] = dt;
        pc.bounds_min[0] = -13.0f; pc.bounds_min[2] = -7.0f; pc.bounds_max[0] = 13.0f; pc.bounds_max[1] = 9.5f; pc.bounds_max[2] = 7.5f;
        pc.max_particles = active_parts; pc.time_sec = elapsed; pc.theme_id = theme_id;
        vkCmdPushConstants(cmd, pl_comp, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
        vkCmdDispatch(cmd, (active_parts + 63u) / 64u, 1, 1);

        VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER}; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);

        VkRenderPassBeginInfo rpbi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        rpbi.renderPass = gmem_rp; rpbi.framebuffer = gmem_fb; rpbi.renderArea = {{0, 0}, {width, height}};
        rpbi.clearValueCount = static_cast<uint32_t>(clears.size()); rpbi.pClearValues = clears.data();
        vkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_sky);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_sky, 0, 1, &ds_ubo, 0, nullptr);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_fwd);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_fwd, 0, 1, &ds_cull, 0, nullptr);
        VkDeviceSize voff = 0;
        vkCmdBindVertexBuffers(cmd, 0, 1, &vb.buf, &voff);
        vkCmdBindIndexBuffer(cmd, ib.buf, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd, static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_part);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_part, 0, 1, &ds_ssbo, 0, nullptr);
        vkCmdPushConstants(cmd, pl_part, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(draw_pc), &draw_pc);
        vkCmdDraw(cmd, 6, active_parts, 0, 0);
        vkCmdEndRenderPass(cmd);
        vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, qpool, 1);

        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        region.imageExtent = {width, height, 1};
        vkCmdCopyImageToBuffer(cmd, final_color.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback_buf.buf, 1, &region);

        vkEndCommandBuffer(cmd);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount = 1; si.pCommandBuffers = &cmd;
        vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(queue);

        uint64_t ts[2]{};
        vkGetQueryPoolResults(dev, qpool, 0, 2, sizeof(ts), ts, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
        double gpu_ms = static_cast<double>(ts[1] - ts[0]) * ns_per_tick / 1e6;

        if ((frame_num++ % 30) == 0) {
            kgsl_mhz = read_sysfs_int("/sys/class/kgsl/kgsl-3d0/clock_mhz");
            kgsl_temp = static_cast<float>(read_sysfs_int("/sys/class/kgsl/kgsl-3d0/temp")) / 1000.0f;
        }

        rgba_to_rgb565(reinterpret_cast<const uint8_t*>(readback_buf.mapped), rgb565_buf.data(), static_cast<size_t>(width) * height);

        std::ostringstream hud_json;
        hud_json << std::fixed << std::setprecision(2)
                 << "{\"title\":\"" << escape_json_str(active_cart.meta.title) << "\""
                 << ",\"fps\":" << smooth_fps
                 << ",\"gpu_ms\":" << gpu_ms
                 << ",\"mhz\":" << kgsl_mhz
                 << ",\"temp\":" << kgsl_temp
                 << ",\"lights\":" << ubo.lightCountAndPad[0]
                 << ",\"particles\":" << active_parts
                 << ",\"hp\":" << world.hud_hp
                 << ",\"combo\":" << world.hud_combo
                 << ",\"msaa\":" << (msaa4 ? 4 : 1)
                 << ",\"luau\":\"" << (luau.is_native_codegen_enabled() ? "ARM64-JIT" : "VM") << "\""
                 << ",\"banner\":\"" << escape_json_str(world.hud_banner) << "\"}";
        std::string hstr = hud_json.str();

        uint8_t hdr[16];
        std::memcpy(hdr, "AFRA", 4);
        uint16_t w16 = static_cast<uint16_t>(width), h16 = static_cast<uint16_t>(height), hlen = static_cast<uint16_t>(hstr.size()), flags = msaa4 ? 4 : 1;
        uint32_t pbytes = static_cast<uint32_t>(rgb565_buf.size() * 2);
        std::memcpy(hdr + 4, &w16, 2); std::memcpy(hdr + 6, &h16, 2); std::memcpy(hdr + 8, &hlen, 2); std::memcpy(hdr + 10, &flags, 2); std::memcpy(hdr + 12, &pbytes, 4);

        ::fcntl(client_fd, F_SETFL, 0);
        bool ok = send_all(client_fd, hdr, sizeof(hdr)) &&
                  send_all(client_fd, hstr.data(), hstr.size()) &&
                  send_all(client_fd, rgb565_buf.data(), pbytes);
        ::fcntl(client_fd, F_SETFL, O_NONBLOCK);
        if (!ok) { ::close(client_fd); client_fd = -1; }
    }
    return true;
}

} // namespace adrenoforge

#endif
