#ifdef ADRENOFORGE_ANDROID

#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>
#define VMA_IMPLEMENTATION
#define VMA_STATIC_VULKAN_FUNCTIONS 1
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 0
#include "vk_mem_alloc.h"
#include "imgui.h"
#include "imgui_impl_vulkan.h"

#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <jni.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "adrenoforge/adreno_audio.hpp"
#include "adrenoforge/cartridge.hpp"
#include "adrenoforge/glb_loader.hpp"
#include "adrenoforge/ktx2_astc.hpp"
#include "adrenoforge/luau_vm.hpp"
#include "adrenoforge/mesh_3d.hpp"
#include "adrenoforge/neon_pulse_dash.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "AdrenoForgeVK", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "AdrenoForgeVK", __VA_ARGS__)

namespace adrenoforge {

namespace {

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
    static Mat4 pre_rotate_z(float deg) {
        Mat4 r = identity();
        float rad = deg * 3.14159265f / 180.0f;
        float c = std::cos(rad), s = std::sin(rad);
        r.m[0] = c;  r.m[4] = -s;
        r.m[1] = s;  r.m[5] = c;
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
    static Mat4 ortho_vk(float l, float r, float b, float t, float zn, float zf) {
        Mat4 m{};
        m.m[0]  = 2.0f / (r - l);
        m.m[5]  = -2.0f / (t - b);
        m.m[10] = 1.0f / (zn - zf);
        m.m[12] = -(r + l) / (r - l);
        m.m[13] = (t + b) / (t - b);
        m.m[14] = zn / (zn - zf);
        m.m[15] = 1.0f;
        return m;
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
};

struct PointLightGPU {
    float pos_radius[4];
    float color_intensity[4];
};

struct SceneUBO {
    Mat4 viewProj;
    Mat4 lightViewProj;
    float cameraPosAndTime[4];
    float ambientColor[4];
    float fogColorAndDensity[4];
    float dirLightDir[4];
    float dirLightColor[4];
    float themeParams[4];
    uint32_t lightCountAndPad[4]; // x=lightCount, y=tilesX, z=tilesY, w=screenFlash(0..1000)
    PointLightGPU lights[128];
};

struct RippleUBO {
    uint32_t countAndPad[4];
    float ripples[16][4];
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

struct ImageRes {
    VkImage image = VK_NULL_HANDLE;
    VmaAllocation alloc = nullptr;
    VkImageView view = VK_NULL_HANDLE;
};

struct BufferRes {
    VkBuffer buf = VK_NULL_HANDLE;
    VmaAllocation alloc = nullptr;
    void* mapped = nullptr;
};

int read_sysfs_int(const char* path) {
    std::ifstream f(path);
    int v = 0;
    if (f.is_open()) f >> v;
    return v;
}

bool create_image_vma(VmaAllocator allocator, VkDevice dev, uint32_t w, uint32_t h, VkFormat fmt,
                      VkImageUsageFlags usage, VkImageAspectFlags aspect, VkSampleCountFlagBits samples,
                      bool transient, ImageRes& out) {
    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ci.imageType = VK_IMAGE_TYPE_2D; ci.format = fmt; ci.extent = {w, h, 1};
    ci.mipLevels = 1; ci.arrayLayers = 1; ci.samples = samples; ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = usage; ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VmaAllocationCreateInfo aci{};
    aci.usage = VMA_MEMORY_USAGE_AUTO;
    if (transient) {
        aci.preferredFlags = VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    }
    if (vmaCreateImage(allocator, &ci, &aci, &out.image, &out.alloc, nullptr) != VK_SUCCESS) return false;

    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = out.image; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = fmt;
    vi.subresourceRange = {aspect, 0, 1, 0, 1};
    return vkCreateImageView(dev, &vi, nullptr, &out.view) == VK_SUCCESS;
}

bool create_buffer_vma(VmaAllocator allocator, VkDeviceSize sz, VkBufferUsageFlags usage,
                       bool host_visible, BufferRes& out) {
    VkBufferCreateInfo ci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    ci.size = sz; ci.usage = usage; ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VmaAllocationCreateInfo aci{};
    aci.usage = VMA_MEMORY_USAGE_AUTO;
    if (host_visible) {
        aci.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    }
    VmaAllocationInfo info{};
    if (vmaCreateBuffer(allocator, &ci, &aci, &out.buf, &out.alloc, &info) != VK_SUCCESS) return false;
    out.mapped = host_visible ? info.pMappedData : nullptr;
    return true;
}

bool read_asset_bytes(AAssetManager* mgr, const char* rel_path, std::vector<uint8_t>& out) {
    AAsset* asset = AAssetManager_open(mgr, rel_path, AASSET_MODE_BUFFER);
    if (!asset) return false;
    off_t len = AAsset_getLength(asset);
    out.resize(static_cast<size_t>(len));
    AAsset_read(asset, out.data(), out.size());
    AAsset_close(asset);
    return true;
}

// Loads 6 ARM astcenc-baked 512x512 ASTC 4x4 PBR maps directly into an Adreno 740 Hardware ASTC 2D Array!
bool load_astc_pbr_atlas_vma(AAssetManager* mgr, VmaAllocator allocator, VkDevice dev,
                             VkCommandPool cmd_pool, VkQueue queue,
                             ImageRes& out_atlas, VkSampler& out_sampler,
                             size_t& out_astc_bytes, size_t& out_uncomp_bytes) {
    static const char* kLayers[6] = {
        "textures/concrete_albedo.astc",
        "textures/concrete_normal.astc",
        "textures/crate_albedo.astc",
        "textures/crate_normal.astc",
        "textures/armor_albedo.astc",
        "textures/armor_normal.astc"
    };
    std::vector<std::vector<uint8_t>> raw(6);
    AstcTextureData parsed[6]{};
    uint32_t w = 512, h = 512;
    size_t layer_bytes = 0;
    for (int i = 0; i < 6; ++i) {
        if (!read_asset_bytes(mgr, kLayers[i], raw[i]) || !parse_astc_memory(raw[i].data(), raw[i].size(), parsed[i])) {
            LOGE("Failed to load ASTC 4x4 PBR layer: %s", kLayers[i]);
            return false;
        }
        w = parsed[i].width;
        h = parsed[i].height;
        layer_bytes = parsed[i].payload_bytes;
    }
    out_astc_bytes = layer_bytes * 6u;
    out_uncomp_bytes = static_cast<size_t>(w) * static_cast<size_t>(h) * 4u * 6u;

    BufferRes staging{};
    if (!create_buffer_vma(allocator, out_astc_bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true, staging)) return false;
    for (int i = 0; i < 6; ++i) {
        std::memcpy(static_cast<uint8_t*>(staging.mapped) + i * layer_bytes, parsed[i].payload, layer_bytes);
    }

    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = VK_FORMAT_ASTC_4x4_UNORM_BLOCK;
    ci.extent = {w, h, 1};
    ci.mipLevels = 1;
    ci.arrayLayers = 6;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VmaAllocationCreateInfo aci{};
    aci.usage = VMA_MEMORY_USAGE_AUTO;
    if (vmaCreateImage(allocator, &ci, &aci, &out_atlas.image, &out_atlas.alloc, nullptr) != VK_SUCCESS) {
        vmaDestroyBuffer(allocator, staging.buf, staging.alloc);
        return false;
    }

    VkCommandBuffer cmd{};
    VkCommandBufferAllocateInfo cbai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cbai.commandPool = cmd_pool; cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cbai.commandBufferCount = 1;
    vkAllocateCommandBuffers(dev, &cbai, &cmd);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &bi);

    VkImageMemoryBarrier b1{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b1.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; b1.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    b1.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b1.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b1.image = out_atlas.image; b1.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 6};
    b1.srcAccessMask = 0; b1.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b1);

    VkBufferImageCopy regions[6]{};
    for (uint32_t i = 0; i < 6; ++i) {
        regions[i].bufferOffset = i * layer_bytes;
        regions[i].imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, i, 1};
        regions[i].imageExtent = {w, h, 1};
    }
    vkCmdCopyBufferToImage(cmd, staging.buf, out_atlas.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 6, regions);

    VkImageMemoryBarrier b2 = b1;
    b2.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b2.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    b2.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; b2.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b2);

    vkEndCommandBuffer(cmd);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount = 1; si.pCommandBuffers = &cmd;
    vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE);
    vkQueueWaitIdle(queue);
    vkFreeCommandBuffers(dev, cmd_pool, 1, &cmd);
    vmaDestroyBuffer(allocator, staging.buf, staging.alloc);

    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = out_atlas.image; vi.viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY; vi.format = VK_FORMAT_ASTC_4x4_UNORM_BLOCK;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 6};
    if (vkCreateImageView(dev, &vi, nullptr, &out_atlas.view) != VK_SUCCESS) return false;

    VkSamplerCreateInfo sci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    sci.magFilter = VK_FILTER_LINEAR; sci.minFilter = VK_FILTER_LINEAR;
    sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.maxLod = 1.0f;
    return vkCreateSampler(dev, &sci, nullptr, &out_sampler) == VK_SUCCESS;
}

// Pre-rotates Dear ImGui vertices & clip rects so the overlay renders crisp landscape upright on Odin 2's pre-rotated OLED!
void prerotate_imgui_draw_data(ImDrawData* dd, VkSurfaceTransformFlagBitsKHR pre_tf,
                               float disp_w, float disp_h, float fb_w, float fb_h) {
    if (!dd || (pre_tf != VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR && pre_tf != VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR)) return;
    auto xform = [&](float x, float y) -> ImVec2 {
        float nx = (x / disp_w) * 2.0f - 1.0f;
        float ny = (y / disp_h) * 2.0f - 1.0f;
        float rx = (pre_tf == VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR) ? -ny : ny;
        float ry = (pre_tf == VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR) ? nx : -nx;
        return ImVec2((rx * 0.5f + 0.5f) * fb_w, (ry * 0.5f + 0.5f) * fb_h);
    };
    for (int n = 0; n < dd->CmdListsCount; ++n) {
        ImDrawList* dl = dd->CmdLists[n];
        for (int i = 0; i < dl->VtxBuffer.Size; ++i) {
            dl->VtxBuffer[i].pos = xform(dl->VtxBuffer[i].pos.x, dl->VtxBuffer[i].pos.y);
        }
        for (int i = 0; i < dl->CmdBuffer.Size; ++i) {
            ImVec4& cr = dl->CmdBuffer[i].ClipRect;
            ImVec2 a = xform(cr.x, cr.y);
            ImVec2 b = xform(cr.z, cr.w);
            cr.x = std::min(a.x, b.x);
            cr.y = std::min(a.y, b.y);
            cr.z = std::max(a.x, b.x);
            cr.w = std::max(a.y, b.y);
        }
    }
    dd->DisplaySize = ImVec2(fb_w, fb_h);
}

void push_beam_quad_3d(std::vector<Vertex3D>& verts, std::vector<uint32_t>& idx,
                       float x0, float y0, float x1, float y1, float half_w, float z,
                       Vec4f col, float shape) {
    float dx = x1 - x0, dy = y1 - y0;
    float len = std::hypot(dx, dy);
    if (len < 0.01f) { dx = 1.0f; dy = 0.0f; len = 1.0f; }
    float nx = -dy / len * half_w;
    float ny =  dx / len * half_w;
    uint32_t base = static_cast<uint32_t>(verts.size());
    const float pts[4][3] = {
        {x0 - nx, y0 - ny, z}, {x1 - nx, y1 - ny, z},
        {x1 + nx, y1 + ny, z}, {x0 + nx, y0 + ny, z}
    };
    const float uvs[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    for (int i = 0; i < 4; ++i) {
        Vertex3D v{};
        v.pos[0] = pts[i][0]; v.pos[1] = pts[i][1]; v.pos[2] = pts[i][2];
        v.normal[2] = 1.0f;
        v.uv[0] = uvs[i][0]; v.uv[1] = uvs[i][1];
        v.color[0] = col.x; v.color[1] = col.y; v.color[2] = col.z; v.color[3] = col.w;
        v.emission[0] = shape;
        verts.push_back(v);
    }
    idx.insert(idx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
}

uint32_t theme_id_from_cart(const LoadedCartridge& c) {
    if (c.meta.theme.find("crypt") != std::string::npos || c.meta.theme.find("fantasy") != std::string::npos) return 1;
    if (c.meta.theme.find("lantern") != std::string::npos || c.meta.theme.find("eastern") != std::string::npos) return 2;
    return 0;
}

struct GlbAssets {
    GlbModel hero_soldier;
    GlbModel robot_mech;
    int hero_idle = -1, hero_run = -1;
    int mech_idle = -1, mech_walk = -1, mech_run = -1, mech_punch = -1;
};

struct EntityAnimState {
    int cur_clip = -1;
    float cur_time = 0.0f;
    int prev_clip = -1;
    float prev_time = 0.0f;
    float blend_t = 1.0f;
    float blend_dur = 0.10f;
};

struct SceneAnimBank {
    std::unordered_map<std::string, EntityAnimState> states;
    void clear() { states.clear(); }
    void eval_blend(const std::string& id, int target_clip, float target_time, float dt,
                    bool fast_snap, int& out_blend_clip, float& out_blend_time, float& out_blend_w) {
        auto& st = states[id];
        if (st.cur_clip < 0) {
            st.cur_clip = target_clip;
            st.cur_time = target_time;
            st.prev_clip = -1;
            st.blend_t = 1.0f;
        } else if (st.cur_clip != target_clip) {
            st.prev_clip = st.cur_clip;
            st.prev_time = st.cur_time;
            st.cur_clip = target_clip;
            st.cur_time = target_time;
            st.blend_t = 0.0f;
            st.blend_dur = fast_snap ? 0.065f : 0.135f;
        } else {
            st.cur_time = target_time;
        }
        if (st.prev_clip >= 0 && st.blend_t < 1.0f) {
            if (dt > 0.0f) st.blend_t = std::min(1.0f, st.blend_t + dt / std::max(st.blend_dur, 0.02f));
            out_blend_clip = st.prev_clip;
            out_blend_time = st.prev_time;
            float u = 1.0f - st.blend_t;
            out_blend_w = u * u * (3.0f - 2.0f * u);
            if (st.blend_t >= 1.0f) st.prev_clip = -1;
        } else {
            out_blend_clip = -1;
            out_blend_time = 0.0f;
            out_blend_w = 0.0f;
        }
    }
};

void build_full_3d_pbr_scene(
    uint32_t theme_id, const LiveGameWorld& world, const GlbAssets& glbs, SceneAnimBank& anim_bank,
    float elapsed, float anim_dt,
    std::vector<Vertex3D>& op_v, std::vector<uint32_t>& op_i,
    std::vector<Vertex3D>& fx_v, std::vector<uint32_t>& fx_i,
    SceneUBO& ubo, RippleUBO& rip_ubo, uint32_t req_lights, uint32_t tilesX, uint32_t tilesY
) {
    op_v.clear(); op_i.clear();
    fx_v.clear(); fx_i.clear();

    const uint32_t base_lights = std::min(std::max(req_lights, 24u), 96u);
    ubo.themeParams[0] = static_cast<float>(theme_id);
    ubo.themeParams[1] = 14.0f;
    ubo.themeParams[2] = 1.0f;
    ubo.themeParams[3] = 1.15f;

    if (theme_id == 0) {
        // === TRUE 3D PBR CYBERPUNK RAINY HARBOR + JOLT PHYSICS v5.2 + 12-CLIP OZZ MARTIAL-ARTS ANIMATION ===
        ubo.ambientColor[0]=0.018f; ubo.ambientColor[1]=0.032f; ubo.ambientColor[2]=0.062f; ubo.ambientColor[3]=1;
        ubo.fogColorAndDensity[0]=0.012f; ubo.fogColorAndDensity[1]=0.024f; ubo.fogColorAndDensity[2]=0.052f; ubo.fogColorAndDensity[3]=0.028f;
        ubo.dirLightDir[0]=-0.46f; ubo.dirLightDir[1]=-0.72f; ubo.dirLightDir[2]=-0.51f;
        ubo.dirLightColor[0]=0.56f; ubo.dirLightColor[1]=0.80f; ubo.dirLightColor[2]=1.12f; ubo.dirLightColor[3]=1;

        mesh3d::push_harbor_3d_world(op_v, op_i, fx_v, fx_i, world.physics);

        // 1. REAL glTF 2.0 68-Joint Skinned Hero KAI-09 driven by 12 Full-Body Martial-Arts ozz::animation SIMD Clips + BlendingJob!
        auto pit = world.entities.find("player");
        if (pit != world.entities.end()) {
            const auto& p = pit->second;
            if (glbs.hero_soldier.loaded()) {
                const auto& hero = glbs.hero_soldier;
                float speed = std::fabs(world.physics.hero_vx);
                float run_blend = std::clamp((speed - 0.35f) / 4.8f, 0.0f, 1.0f);
                if (p.combat_action == 0 && (p.sprite_frame == 2 || p.sprite_frame == 3)) run_blend = std::max(run_blend, 0.72f);

                int clip_idle = hero.combat_clip_index(CombatClip::CombatIdle);
                if (clip_idle < 0) clip_idle = glbs.hero_idle;

                int primary_clip = clip_idle;
                float primary_time = elapsed;
                bool clamp_primary = false;
                bool fast_snap = false;
                int extra_blend_clip = -1;
                float extra_blend_time = elapsed;
                float extra_blend_w = 0.0f;

                if (p.hitstun > 0.02f) {
                    primary_clip = hero.combat_clip_index(CombatClip::Recoil_Gut);
                    float prog = 1.0f - std::clamp(p.hitstun / 0.28f, 0.0f, 1.0f);
                    primary_time = prog * hero.clip_duration(primary_clip);
                    clamp_primary = true;
                    fast_snap = true;
                } else if (p.combat_action >= 1 && p.combat_action <= 7) {
                    static constexpr CombatClip kHeroMap[7] = {
                        CombatClip::Hit1_CrossSlash,
                        CombatClip::Hit2_ReverseBackhand,
                        CombatClip::Hit3_ShoryukenUppercut,
                        CombatClip::Hit4_EarthBreakerSlam,
                        CombatClip::AirJuggleSlash,
                        CombatClip::ParryBrace,
                        CombatClip::DashBurst
                    };
                    primary_clip = hero.combat_clip_index(kHeroMap[p.combat_action - 1]);
                    primary_time = std::clamp(p.combat_progress, 0.0f, 1.0f) * hero.clip_duration(primary_clip);
                    clamp_primary = true;
                    fast_snap = true;
                } else if (run_blend > 0.15f && glbs.hero_run >= 0) {
                    primary_clip = glbs.hero_run;
                    primary_time = elapsed * (1.05f + run_blend * 0.35f);
                }

                int b_clip = -1; float b_time = -1.0f; float b_w = 0.0f;
                anim_bank.eval_blend("player", primary_clip, primary_time, anim_dt, fast_snap, b_clip, b_time, b_w);
                if (b_clip < 0 && !clamp_primary && p.combat_action == 0 && p.hitstun <= 0.02f &&
                    run_blend > 0.05f && run_blend < 0.95f && glbs.hero_run >= 0) {
                    // Silky continuous speed-proportional blend between CombatIdle and Sprint Run!
                    b_clip = (primary_clip == glbs.hero_run) ? clip_idle : glbs.hero_run;
                    b_time = elapsed * 1.15f;
                    b_w = (primary_clip == glbs.hero_run) ? (1.0f - run_blend) : run_blend;
                }

                float yaw = (p.facing >= 0.0f) ? -1.570796f : 1.570796f;
                GlbStyleOverride st{};
                st.enabled = true;
                st.tint_r = 0.24f; st.tint_g = 0.30f; st.tint_b = 0.40f;
                st.accent_r = 0.25f; st.accent_g = 0.96f; st.accent_b = 1.0f;
                st.visor_em_r = 0.35f; st.visor_em_g = 2.8f; st.visor_em_b = 3.8f;
                st.metallic_floor = 0.80f; st.roughness_cap = 0.26f;
                st.hit_flash = p.hit_flash; st.telegraph = 0.0f;

                GlbCombatPose cpose{};
                cpose.action = p.combat_action;
                cpose.progress = p.combat_progress;
                cpose.body_pitch = !world.physics.hero_grounded ? std::clamp(-world.physics.hero_vy * 0.025f, -0.32f, 0.32f) : 0.0f;
                cpose.hit_shake_x = (p.hit_shake > 0.02f) ? std::sin(world.hitstop_clock * 310.0f + elapsed * 240.0f) * 0.075f * p.hit_shake : 0.0f;
                cpose.facing = p.facing;

                GlbSocketOut sock{};
                hero.emit_animated(op_v, op_i, primary_clip, primary_time,
                                   {p.x, p.y, p.z}, 2.15f, yaw, world.physics.hero_squash, st, &cpose, &sock,
                                   b_clip, b_w, b_time, clamp_primary);
                mesh3d::push_hero_glb_addons(op_v, op_i, fx_v, fx_i, {p.x, p.y, p.z}, p.facing,
                                             cpose.action, cpose.progress, sock.valid, sock.hand_pos, sock.blade_dir,
                                             world.physics, elapsed);
            } else {
                mesh3d::push_hero_kai09_3d(op_v, op_i, fx_v, fx_i, {p.x, p.y, p.z}, p.facing,
                                           p.sprite_frame, p.hit_flash, world.physics, elapsed);
            }
        }

        // 2. REAL glTF 2.0 68-Joint & 74-Joint Enemies with Directional ozz Recoil Clips, Impact Squash & 50Hz Vibration!
        for (const auto& [id, ent] : world.entities) {
            if (id == "player") continue;
            if (ent.asset_id.find("pickup") != std::string::npos) {
                bool is_med = ent.asset_id.find("med") != std::string::npos;
                float bob = std::sin(elapsed * 5.0f + ent.x) * 0.16f;
                Vec4f col = is_med ? Vec4f{0.15f, 1.0f, 0.55f, 0.95f} : Vec4f{0.18f, 0.92f, 1.0f, 0.95f};
                push_beam_quad_3d(fx_v, fx_i, ent.x - 0.5f, 0.9f + bob, ent.x + 0.5f, 0.9f + bob, 0.5f, ent.z, col, 2.0f);
                continue;
            }
            int etype = std::clamp(ent.sprite_frame, 0, 3);
            GlbCombatPose epose{};
            epose.facing = ent.facing;
            epose.body_pitch = ent.launch_pitch;
            epose.hit_shake_x = (ent.hit_shake > 0.02f) ? std::sin(world.hitstop_clock * 320.0f + elapsed * 250.0f) * 0.098f * ent.hit_shake : 0.0f;

            auto pick_recoil_clip = [&](const GlbModel& mdl) -> int {
                if (ent.recoil_type == 1) return mdl.combat_clip_index(CombatClip::Recoil_Uppercut);
                if (ent.recoil_type == 2) return mdl.combat_clip_index(CombatClip::Recoil_SlamBounce);
                return mdl.combat_clip_index(CombatClip::Recoil_Gut);
            };
            float recoil_prog = std::clamp(1.0f - ent.hitstun / std::max(ent.hitstun_dur, 0.22f), 0.0f, 1.0f);

            if (etype == 1 && glbs.robot_mech.loaded()) {
                const auto& mech = glbs.robot_mech;
                int clip = glbs.mech_walk;
                float ctime = elapsed * 1.15f;
                bool clamp_c = false, snap_c = false;
                if (ent.hitstun > 0.02f) {
                    clip = pick_recoil_clip(mech);
                    if (clip < 0) clip = glbs.mech_idle;
                    ctime = recoil_prog * mech.clip_duration(clip);
                    clamp_c = true; snap_c = true;
                } else if (ent.telegraph > 0.05f) {
                    clip = (glbs.mech_punch >= 0) ? glbs.mech_punch : mech.combat_clip_index(CombatClip::EnemyHeavyStrike);
                    ctime = elapsed * 1.4f;
                    snap_c = true;
                }
                int b_clip = -1; float b_time = -1.0f; float b_w = 0.0f;
                anim_bank.eval_blend(id, clip, ctime, anim_dt, snap_c, b_clip, b_time, b_w);

                float yaw = (ent.facing >= 0.0f) ? 1.570796f : -1.570796f;
                GlbStyleOverride st{};
                st.enabled = true;
                st.tint_r = 0.42f; st.tint_g = 0.48f; st.tint_b = 0.62f;
                st.accent_r = 0.95f; st.accent_g = 0.46f; st.accent_b = 0.12f;
                st.visor_em_r = 2.8f; st.visor_em_g = 1.4f; st.visor_em_b = 0.18f;
                st.metallic_floor = 0.78f; st.roughness_cap = 0.28f;
                st.hit_flash = ent.hit_flash; st.telegraph = ent.telegraph;
                mech.emit_animated(op_v, op_i, clip, ctime,
                                   {ent.x, ent.y, ent.z}, 2.45f, yaw, ent.impact_squash, st, &epose, nullptr,
                                   b_clip, b_w, b_time, clamp_c);
                // Upright holographic riot shield when standing & NOT stunned/juggled!
                if (ent.hitstun <= 0.02f && ent.y < 0.15f && ent.knockdown <= 0.02f) {
                    float f = ent.facing;
                    mesh3d::push_cylinder(op_v, op_i, {ent.x + f * 0.78f, ent.y + 2.16f, ent.z + 0.12f}, 0.055f, 0.055f, 0.48f, {1.57f, 0, 0}, 8, {0.88f, 0.44f, 0.12f, 0.22f}, {0.6f, 0.3f, 0.05f, 2.0f});
                    mesh3d::push_cylinder(op_v, op_i, {ent.x + f * 0.78f, ent.y + 0.38f, ent.z + 0.12f}, 0.055f, 0.055f, 0.48f, {1.57f, 0, 0}, 8, {0.88f, 0.44f, 0.12f, 0.22f}, {0.6f, 0.3f, 0.05f, 2.0f});
                    mesh3d::push_obox(fx_v, fx_i, {ent.x + f * 0.78f, ent.y + 1.27f, ent.z + 0.12f}, {0.05f, 0.89f, 0.50f}, {0, 0, -f * 0.06f},
                                      {1.0f, 0.62f, 0.12f, 0.56f}, {4.0f, 0, 0, 0});
                }
            } else if (etype == 2 && glbs.hero_soldier.loaded()) {
                const auto& ninja = glbs.hero_soldier;
                int clip = ninja.combat_clip_index(CombatClip::CombatIdle);
                if (clip < 0) clip = glbs.hero_idle;
                float ctime = elapsed * 1.18f;
                bool clamp_c = false, snap_c = false;
                if (ent.hitstun > 0.02f) {
                    clip = pick_recoil_clip(ninja);
                    ctime = recoil_prog * ninja.clip_duration(clip);
                    clamp_c = true; snap_c = true;
                } else if (ent.telegraph > 0.05f) {
                    clip = ninja.combat_clip_index(CombatClip::EnemyHeavyStrike);
                    ctime = (1.0f - std::clamp(ent.telegraph, 0.0f, 1.0f)) * 0.55f * ninja.clip_duration(clip);
                    clamp_c = true; snap_c = true;
                } else if (pit != world.entities.end() && std::fabs(pit->second.x - ent.x) > 2.2f && glbs.hero_run >= 0) {
                    clip = glbs.hero_run;
                    ctime = elapsed * 1.45f;
                }
                int b_clip = -1; float b_time = -1.0f; float b_w = 0.0f;
                anim_bank.eval_blend(id, clip, ctime, anim_dt, snap_c, b_clip, b_time, b_w);

                float yaw = (ent.facing >= 0.0f) ? -1.570796f : 1.570796f;
                GlbStyleOverride st{};
                st.enabled = true;
                st.tint_r = 0.22f; st.tint_g = 0.14f; st.tint_b = 0.36f;
                st.accent_r = 0.85f; st.accent_g = 0.25f; st.accent_b = 1.0f;
                st.visor_em_r = 2.2f; st.visor_em_g = 0.35f; st.visor_em_b = 3.2f;
                st.metallic_floor = 0.78f; st.roughness_cap = 0.25f;
                st.hit_flash = ent.hit_flash; st.telegraph = ent.telegraph;
                GlbSocketOut esock{};
                ninja.emit_animated(op_v, op_i, clip, ctime,
                                    {ent.x, ent.y, ent.z}, 2.02f, yaw, ent.impact_squash, st, &epose, &esock,
                                    b_clip, b_w, b_time, clamp_c);
                float f = ent.facing;
                Vec4f purp = {2.2f + ent.telegraph * 2.0f, 0.25f, 3.2f, 2.0f};
                Vec3f eh = esock.valid ? esock.hand_pos : Vec3f{ent.x + f * 0.25f, ent.y + 1.15f, ent.z + 0.28f};
                Vec3f ed = esock.valid ? esock.blade_dir : Vec3f{f, -0.2f, 0.0f};
                mesh3d::push_limb(op_v, op_i, eh, {eh.x + ed.x * 1.15f, eh.y + ed.y * 1.15f, eh.z + ed.z * 1.15f},
                                  0.042f, 0.012f, {0.90f, 0.55f, 1.0f, 0.06f}, purp);
            } else if (etype == 3 && glbs.robot_mech.loaded()) {
                const auto& mech = glbs.robot_mech;
                bool p2 = (world.boss_phase >= 2);
                int clip = glbs.mech_run;
                float ctime = elapsed * (p2 ? 1.55f : 1.15f);
                bool clamp_c = false, snap_c = false;
                if (ent.hitstun > 0.02f) {
                    clip = pick_recoil_clip(mech);
                    if (clip < 0) clip = glbs.mech_idle;
                    ctime = recoil_prog * mech.clip_duration(clip);
                    clamp_c = true; snap_c = true;
                } else if (ent.telegraph > 0.05f) {
                    clip = (glbs.mech_punch >= 0) ? glbs.mech_punch : mech.combat_clip_index(CombatClip::EnemyHeavyStrike);
                    ctime = elapsed * (p2 ? 1.65f : 1.35f);
                    snap_c = true;
                }
                int b_clip = -1; float b_time = -1.0f; float b_w = 0.0f;
                anim_bank.eval_blend(id, clip, ctime, anim_dt, snap_c, b_clip, b_time, b_w);

                float yaw = (ent.facing >= 0.0f) ? 1.570796f : -1.570796f;
                GlbStyleOverride st{};
                st.enabled = true;
                st.tint_r = p2 ? 0.85f : 0.62f; st.tint_g = p2 ? 0.22f : 0.14f; st.tint_b = p2 ? 0.15f : 0.32f;
                st.accent_r = p2 ? 1.0f : 0.92f; st.accent_g = p2 ? 0.48f : 0.16f; st.accent_b = p2 ? 0.12f : 0.52f;
                st.visor_em_r = 3.8f; st.visor_em_g = p2 ? 1.5f : 0.3f; st.visor_em_b = p2 ? 0.2f : 1.8f;
                st.metallic_floor = 0.84f; st.roughness_cap = 0.22f;
                st.hit_flash = ent.hit_flash; st.telegraph = ent.telegraph;
                mech.emit_animated(op_v, op_i, clip, ctime,
                                   {ent.x, ent.y, ent.z}, 3.45f, yaw, ent.impact_squash, st, &epose, nullptr,
                                   b_clip, b_w, b_time, clamp_c);
                if (world.physics.boss_cape.initialized) {
                    for (int ci = 0; ci < ClothChain::kNodes - 1; ++ci) {
                        mesh3d::push_limb(op_v, op_i, world.physics.boss_cape.pos[ci], world.physics.boss_cape.pos[ci + 1],
                                          0.16f - ci * 0.02f, 0.14f - ci * 0.02f,
                                          {0.34f, 0.08f, 0.16f, 0.48f}, {p2 ? 0.65f : 0.18f, 0.05f, 0.10f, 2.0f});
                    }
                }
                float f = ent.facing;
                Vec3f hand{ent.x + f * 0.72f, ent.y + (ent.telegraph > 0.05f ? 2.55f : 1.75f), ent.z + 0.42f};
                Vec3f tip{hand.x + f * (ent.telegraph > 0.05f ? 0.55f : 2.35f), hand.y + (ent.telegraph > 0.05f ? 1.95f : 0.85f), hand.z + 0.14f};
                mesh3d::push_limb(op_v, op_i, hand, tip, 0.072f, 0.020f, {1.0f, 0.78f, 0.92f, 0.05f},
                                  p2 ? Vec4f{3.8f, 1.3f, 0.18f, 2.0f} : Vec4f{3.2f, 0.25f, 1.9f, 2.0f});
            } else {
                mesh3d::push_enemy_3d(op_v, op_i, fx_v, fx_i, etype, {ent.x + epose.hit_shake_x, ent.y, ent.z}, ent.facing,
                                      ent.hit_flash, ent.telegraph, (world.boss_phase >= 2), &world.physics.boss_cape, elapsed);
            }
        }

        // 3D Contact KOF Cross-Star Impact Flashes + Radial Impact Spikes + Golden Shockwave Rings!
        for (const auto& st : world.impact_stars) {
            float u = st.age / std::max(st.duration, 0.05f);
            mesh3d::push_impact_star_3d(fx_v, fx_i, {st.x, st.y, st.z}, st.dir_x, st.dir_y, u, st.scale, st.heavy != 0);
        }

        // 3D Parry Golden Shockwave Ring & Laser/Lightning Beams
        if (world.parry_ring_timer > 0.01f) {
            float u = 1.0f - (world.parry_ring_timer / 0.36f);
            float rad = 0.65f + u * 2.4f;
            push_beam_quad_3d(fx_v, fx_i, world.parry_ring_x - rad, world.parry_ring_y,
                              world.parry_ring_x + rad, world.parry_ring_y, rad, 0.45f,
                              {1.0f, 0.86f, 0.28f, (1.0f - u) * 1.15f}, 1.0f);
        }
        for (const auto& bm : world.beams) {
            float alpha = std::clamp(bm.ttl * 5.0f, 0.25f, 1.0f);
            push_beam_quad_3d(fx_v, fx_i, bm.x0, bm.y0, bm.x1, bm.y1, 0.26f, 0.35f, {bm.r, bm.g, bm.b, alpha}, 0.0f);
        }

        // Physically Placed Purposeful Neon Lights (NO washout noise -> crisp 2K PCF shadows + blazing wet puddle reflections + ~2x faster GPU!)
        uint32_t li = 0;
        auto add_light = [&](float x, float y, float z, float rad, float r, float g, float b, float inten) {
            if (li >= 64u) return;
            ubo.lights[li].pos_radius[0] = x; ubo.lights[li].pos_radius[1] = y;
            ubo.lights[li].pos_radius[2] = z; ubo.lights[li].pos_radius[3] = rad;
            ubo.lights[li].color_intensity[0] = r; ubo.lights[li].color_intensity[1] = g;
            ubo.lights[li].color_intensity[2] = b; ubo.lights[li].color_intensity[3] = inten;
            ++li;
        };
        // 3 overhead harbor streetlamps aligned with volumetric light cones
        add_light(-7.5f, 5.4f, -1.6f, 8.2f, 0.85f, 0.90f, 1.00f, 1.65f);
        add_light( 0.0f, 5.4f, -1.6f, 8.2f, 0.14f, 0.92f, 1.00f, 1.95f);
        add_light( 7.5f, 5.4f, -1.6f, 8.2f, 0.92f, 0.84f, 0.95f, 1.65f);
        // Noodle kiosk warm amber lanterns + magenta neon sign
        add_light( 4.1f, 2.0f, -2.1f, 6.2f, 1.00f, 0.54f, 0.14f, 2.35f);
        add_light( 2.8f, 1.9f, -2.2f, 5.5f, 1.00f, 0.16f, 0.72f, 2.15f);
        // 9 foreground pier mooring bollard neon pools reflecting on wet dock puddles!
        for (int b = -4; b <= 4; ++b) {
            float bx = b * 4.4f;
            if (b & 1) add_light(bx, 0.85f, 3.65f, 3.6f, 1.00f, 0.14f, 0.65f, 1.35f);
            else       add_light(bx, 0.85f, 3.65f, 3.6f, 0.08f, 0.92f, 1.00f, 1.35f);
        }
        // Dynamic character weapon & shield lights illuminating wet floor + nearby crates/barrels!
        if (pit != world.entities.end()) {
            add_light(pit->second.x + pit->second.facing * 0.65f, pit->second.y + 1.25f, pit->second.z + 0.35f, 4.6f, 0.12f, 0.94f, 1.0f, 1.95f);
        }
        for (const auto& [id, ent] : world.entities) {
            if (id == "player") continue;
            int et = std::clamp(ent.sprite_frame, 0, 3);
            if (et == 0)      add_light(ent.x, ent.y + 0.35f, ent.z + 0.2f, 4.2f, 1.0f, 0.18f, 0.68f, 1.45f);
            else if (et == 1) add_light(ent.x + ent.facing * 0.7f, ent.y + 1.25f, ent.z + 0.2f, 4.4f, 1.0f, 0.58f, 0.10f, 1.75f);
            else if (et == 2) add_light(ent.x, ent.y + 1.2f, ent.z + 0.2f, 4.2f, 0.78f, 0.18f, 1.0f, 1.55f);
            else {
                bool p2 = (world.boss_phase >= 2);
                add_light(ent.x, ent.y + 2.0f, ent.z + 0.5f, 7.0f, 1.0f, p2 ? 0.35f : 0.14f, p2 ? 0.08f : 0.65f, p2 ? 3.2f : 2.3f);
            }
        }
        for (const auto& fl : world.flash_lights) {
            add_light(fl.x, fl.y, fl.z, 7.2f, fl.r, fl.g, fl.b, fl.intensity);
        }
        ubo.lightCountAndPad[0] = li;
    } else {
        // Cartridges 1 & 2 (Ember Crypt & Lantern Shrine) upgraded to full 3D shadowed PBR!
        ubo.ambientColor[0]=0.06f; ubo.ambientColor[1]=0.06f; ubo.ambientColor[2]=0.10f; ubo.ambientColor[3]=1;
        ubo.fogColorAndDensity[0]=(theme_id == 1 ? 0.09f : 0.10f);
        ubo.fogColorAndDensity[1]=(theme_id == 1 ? 0.05f : 0.17f);
        ubo.fogColorAndDensity[2]=(theme_id == 1 ? 0.09f : 0.19f);
        ubo.fogColorAndDensity[3]=0.032f;
        ubo.dirLightDir[0]=-0.30f; ubo.dirLightDir[1]=-0.86f; ubo.dirLightDir[2]=-0.40f;
        ubo.dirLightColor[0]=(theme_id == 1 ? 0.85f : 0.62f);
        ubo.dirLightColor[1]=(theme_id == 1 ? 0.56f : 0.86f);
        ubo.dirLightColor[2]=(theme_id == 1 ? 0.45f : 0.92f);
        ubo.dirLightColor[3]=1;
        for (int gx = -6; gx <= 6; ++gx)
            for (int gz = -4; gz <= 3; ++gz) {
                float s = ((gx + gz) & 1) ? 0.18f : 0.14f;
                mesh3d::push_obox(op_v, op_i, {gx*2.0f, -0.25f, gz*2.0f}, {0.97f, 0.25f, 0.97f}, {0,0,0}, {s, s, s*1.05f, 0.42f}, {0,0,0,0});
            }
        auto pit = world.entities.find("player");
        if (pit != world.entities.end()) {
            mesh3d::push_hero_kai09_3d(op_v, op_i, fx_v, fx_i, {pit->second.x, pit->second.y, pit->second.z}, pit->second.facing, 0, 0, world.physics, elapsed);
        }
        for (const auto& [id, ent] : world.entities) {
            if (id == "player") continue;
            mesh3d::push_enemy_3d(op_v, op_i, fx_v, fx_i, 3, {ent.x, ent.y, ent.z}, ent.facing, ent.hit_flash, 0, theme_id == 1, nullptr, elapsed);
        }
        uint32_t li = 0;
        for (uint32_t i = 0; i < 24u; ++i) {
            ubo.lights[li].pos_radius[0] = -9.0f + i * 0.8f; ubo.lights[li].pos_radius[1] = 2.0f;
            ubo.lights[li].pos_radius[2] = -2.0f + (i % 3) * 1.5f; ubo.lights[li].pos_radius[3] = 5.5f;
            ubo.lights[li].color_intensity[0] = theme_id == 1 ? 1.0f : 0.22f;
            ubo.lights[li].color_intensity[1] = theme_id == 1 ? 0.48f : 0.95f;
            ubo.lights[li].color_intensity[2] = theme_id == 1 ? 0.14f : 0.82f;
            ubo.lights[li].color_intensity[3] = 1.6f;
            ++li;
        }
        ubo.lightCountAndPad[0] = li;
    }

    ubo.lightCountAndPad[1] = tilesX;
    ubo.lightCountAndPad[2] = tilesY;
    ubo.lightCountAndPad[3] = static_cast<uint32_t>(std::clamp(world.screen_flash * 1000.0f, 0.0f, 600.0f));

    // Populate Live Water Ripples UBO!
    uint32_t rcnt = std::min(static_cast<uint32_t>(world.physics.ripples.size()), 16u);
    rip_ubo.countAndPad[0] = rcnt;
    for (uint32_t i = 0; i < rcnt; ++i) {
        rip_ubo.ripples[i][0] = world.physics.ripples[i].x;
        rip_ubo.ripples[i][1] = world.physics.ripples[i].z;
        rip_ubo.ripples[i][2] = world.physics.ripples[i].age;
        rip_ubo.ripples[i][3] = world.physics.ripples[i].strength;
    }
}

std::string esc_json(const std::string& s) {
    std::string o; o.reserve(s.size());
    for (char c : s) { if (c == '"' || c == '\\') o.push_back('\\'); o.push_back(c); }
    return o;
}

struct ZeroCopyConsoleEngine {
    ANativeWindow* window = nullptr;
    AAssetManager* asset_mgr = nullptr;
    AdrenoAudioEngine audio;
    std::thread render_thread;
    std::thread reload_thread;

    std::atomic<bool> running{false};
    std::atomic<bool> paused{false};
    std::atomic<bool> start_game_req{false};
    std::atomic<bool> restart_req{false};
    std::atomic<bool> switch_requested{false};
    std::atomic<bool> cycle_skin_req{false};
    std::atomic<bool> toggle_kids_req{false};
    std::atomic<bool> next_level_req{false};
    std::atomic<int>  target_fps{120};
    std::atomic<uint32_t> buttons_mask{0};
    std::atomic<uint32_t> buttons_latched{0};
    std::atomic<float> stick_x{0.0f};
    std::atomic<float> stick_y{0.0f};
    std::atomic<uint32_t> pending_haptics_ms{0};
    std::atomic<uint32_t> hot_reload_count{0};

    std::mutex reload_mtx;
    std::vector<uint8_t> staged_agpak;
    std::atomic<bool> has_staged_agpak{false};

    std::mutex stats_mtx;
    std::string stats_json = "{\"mode\":\"TITLE\",\"title\":\"NEON RAIN HARBOR\"}";

    void hot_reload_server_loop() {
        int srv = ::socket(AF_INET, SOCK_STREAM, 0);
        if (srv < 0) return;
        int opt = 1;
        ::setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_addr.s_addr = INADDR_ANY; addr.sin_port = htons(19877);
        if (::bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 || ::listen(srv, 4) != 0) {
            ::close(srv); return;
        }
        struct timeval tv{0, 250000};
        ::setsockopt(srv, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        LOGI("Wi-Fi Hot-Reload Live-Link listening on TCP :19877");

        while (running.load(std::memory_order_relaxed)) {
            sockaddr_in cli{}; socklen_t clen = sizeof(cli);
            int fd = ::accept(srv, reinterpret_cast<sockaddr*>(&cli), &clen);
            if (fd < 0) continue;
            struct timeval ctv{2, 0}; ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &ctv, sizeof(ctv));
            std::vector<uint8_t> buf; uint8_t tmp[4096]; ssize_t n = 0;
            while ((n = ::recv(fd, tmp, sizeof(tmp), 0)) > 0 && buf.size() < 2 * 1024 * 1024)
                buf.insert(buf.end(), tmp, tmp + n);
            size_t pos = std::string::npos;
            for (size_t i = 0; i + 4 <= buf.size(); ++i)
                if (buf[i]=='A' && buf[i+1]=='G' && buf[i+2]=='P' && buf[i+3]=='K') { pos = i; break; }
            const char* resp = "HTTP/1.1 400 Bad Request\r\nContent-Length: 12\r\n\r\nINVALID_AGPK";
            if (pos != std::string::npos) {
                std::lock_guard<std::mutex> lk(reload_mtx);
                staged_agpak.assign(buf.begin() + static_cast<ptrdiff_t>(pos), buf.end());
                has_staged_agpak.store(true);
                resp = "HTTP/1.1 200 OK\r\nContent-Length: 14\r\n\r\nHOT_RELOAD_OK\n";
            }
            ::send(fd, resp, std::strlen(resp), 0);
            ::close(fd);
        }
        ::close(srv);
    }

    void run_loop() {
        audio.start();
        audio.set_bgm_intensity(0);

        std::vector<LoadedCartridge> carts;
        const char* names[4] = {
            "cartridges/neon-pulse-dash.agpak",
            "cartridges/neon-rain-harbor.agpak",
            "cartridges/ember-crypt-rogue.agpak",
            "cartridges/lantern-mist-shrine.agpak"
        };
        for (const char* n : names) {
            std::vector<uint8_t> raw; LoadedCartridge c; std::string err;
            if (read_asset_bytes(asset_mgr, n, raw) && CartridgeLoader::parse_bytes(raw, c, err))
                carts.push_back(std::move(c));
        }
        if (carts.empty()) { LOGE("No .agpak cartridges!"); return; }

        // 1. Vulkan 1.3 Instance & Adreno 740 Physical Device
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.pApplicationName = "AdrenoForge 3D PBR Physics Engine";
        app.apiVersion = VK_API_VERSION_1_3;
        const char* inst_exts[2] = {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_ANDROID_SURFACE_EXTENSION_NAME};
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = inst_exts;
        VkInstance instance{};
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) return;

        VkAndroidSurfaceCreateInfoKHR asci{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
        asci.window = window;
        VkSurfaceKHR surface{};
        if (vkCreateAndroidSurfaceKHR(instance, &asci, nullptr, &surface) != VK_SUCCESS) return;

        uint32_t dc = 0; vkEnumeratePhysicalDevices(instance, &dc, nullptr);
        std::vector<VkPhysicalDevice> devs(dc); vkEnumeratePhysicalDevices(instance, &dc, devs.data());
        VkPhysicalDevice phys = devs[0];
        VkPhysicalDeviceProperties props{}; vkGetPhysicalDeviceProperties(phys, &props);
        LOGI("3D PBR Physics GPU: %s (API %u.%u.%u)", props.deviceName,
             VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion), VK_API_VERSION_PATCH(props.apiVersion));

        uint32_t qfc = 0; vkGetPhysicalDeviceQueueFamilyProperties(phys, &qfc, nullptr);
        std::vector<VkQueueFamilyProperties> qfs(qfc); vkGetPhysicalDeviceQueueFamilyProperties(phys, &qfc, qfs.data());
        uint32_t qfi = 0;
        for (uint32_t i = 0; i < qfc; ++i) {
            VkBool32 sup = VK_FALSE; vkGetPhysicalDeviceSurfaceSupportKHR(phys, i, surface, &sup);
            if (sup && (qfs[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) == (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) { qfi = i; break; }
        }

        float qprio = 1.0f;
        VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qci.queueFamilyIndex = qfi; qci.queueCount = 1; qci.pQueuePriorities = &qprio;
        const char* dev_exts[1] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
        VkPhysicalDeviceVulkan12Features avail12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceFeatures2 avail2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2}; avail2.pNext = &avail12;
        vkGetPhysicalDeviceFeatures2(phys, &avail2);
        VkPhysicalDeviceVulkan12Features feat12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        feat12.shaderFloat16 = avail12.shaderFloat16;
        VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        dci.pNext = &feat12; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
        dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = dev_exts;
        VkDevice dev{}; if (vkCreateDevice(phys, &dci, nullptr, &dev) != VK_SUCCESS) return;
        VkQueue queue{}; vkGetDeviceQueue(dev, qfi, 0, &queue);

        // 1b. Official VulkanMemoryAllocator (VMA v3.2.1, MIT) + Command Pool
        VmaAllocatorCreateInfo vma_ci{};
        vma_ci.vulkanApiVersion = VK_API_VERSION_1_3;
        vma_ci.physicalDevice = phys;
        vma_ci.device = dev;
        vma_ci.instance = instance;
        VmaAllocator vma_alloc = nullptr;
        if (vmaCreateAllocator(&vma_ci, &vma_alloc) != VK_SUCCESS) { LOGE("VMA init failed!"); return; }

        VkCommandPoolCreateInfo cpci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; cpci.queueFamilyIndex = qfi; cpci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        VkCommandPool cmd_pool{}; vkCreateCommandPool(dev, &cpci, nullptr, &cmd_pool);

        // 2. Zero-Copy Swapchain + Android Hardware Pre-Rotation + FIFO Hardware VSync
        VkSurfaceCapabilitiesKHR caps{}; vkGetPhysicalDeviceSurfaceCapabilitiesKHR(phys, surface, &caps);
        VkExtent2D extent = caps.currentExtent;
        if (extent.width == 0xFFFFFFFFu) {
            extent.width = static_cast<uint32_t>(ANativeWindow_getWidth(window));
            extent.height = static_cast<uint32_t>(ANativeWindow_getHeight(window));
        }
        const VkSurfaceTransformFlagBitsKHR pre_tf = caps.currentTransform;
        float pre_rot_deg = 0.0f, pre_rot_code = 0.0f;
        std::string tf_label = "IDENTITY";
        if (pre_tf == VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR)  { pre_rot_deg = 90.0f;  pre_rot_code = 1.0f; tf_label = "PRE_ROT_90"; }
        if (pre_tf == VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR) { pre_rot_deg = 180.0f; pre_rot_code = 2.0f; tf_label = "PRE_ROT_180"; }
        if (pre_tf == VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR) { pre_rot_deg = -90.0f; pre_rot_code = 3.0f; tf_label = "PRE_ROT_270"; }
        const bool swapped_wh = (pre_tf == VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR || pre_tf == VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR);
        if (swapped_wh && extent.width > extent.height) std::swap(extent.width, extent.height);
        const float aspect = swapped_wh ? (static_cast<float>(extent.height) / static_cast<float>(extent.width))
                                        : (static_cast<float>(extent.width) / static_cast<float>(extent.height));
        const Mat4 pre_rot_mat = Mat4::pre_rotate_z(pre_rot_deg);

        uint32_t fmt_c = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(phys, surface, &fmt_c, nullptr);
        std::vector<VkSurfaceFormatKHR> fmts(fmt_c); vkGetPhysicalDeviceSurfaceFormatsKHR(phys, surface, &fmt_c, fmts.data());
        VkSurfaceFormatKHR sfmt = fmts[0];
        for (auto& f : fmts) if (f.format == VK_FORMAT_R8G8B8A8_UNORM) { sfmt = f; break; }

        uint32_t img_count = std::max(caps.minImageCount + 1u, 3u);
        if (caps.maxImageCount > 0 && img_count > caps.maxImageCount) img_count = caps.maxImageCount;

        VkSwapchainCreateInfoKHR sci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        sci.surface = surface; sci.minImageCount = img_count;
        sci.imageFormat = sfmt.format; sci.imageColorSpace = sfmt.colorSpace;
        sci.imageExtent = extent; sci.imageArrayLayers = 1;
        sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        sci.preTransform = pre_tf;
        sci.compositeAlpha = (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)
            ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
        sci.presentMode = VK_PRESENT_MODE_FIFO_KHR; sci.clipped = VK_TRUE;
        VkSwapchainKHR swapchain{}; if (vkCreateSwapchainKHR(dev, &sci, nullptr, &swapchain) != VK_SUCCESS) return;

        uint32_t sc_cnt = 0; vkGetSwapchainImagesKHR(dev, swapchain, &sc_cnt, nullptr);
        std::vector<VkImage> sc_imgs(sc_cnt); vkGetSwapchainImagesKHR(dev, swapchain, &sc_cnt, sc_imgs.data());
        std::vector<VkImageView> sc_views(sc_cnt);
        for (uint32_t i = 0; i < sc_cnt; ++i) {
            VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
            vi.image = sc_imgs[i]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = sfmt.format;
            vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
            vkCreateImageView(dev, &vi, nullptr, &sc_views[i]);
        }

        // 3. Pass 1: 2048x2048 Real-Time Directional Shadow Map (VMA-allocated)!
        constexpr uint32_t kShadowRes = 2048;
        ImageRes shadow_img{};
        create_image_vma(vma_alloc, dev, kShadowRes, kShadowRes, VK_FORMAT_D32_SFLOAT,
                         VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                         VK_IMAGE_ASPECT_DEPTH_BIT, VK_SAMPLE_COUNT_1_BIT, false, shadow_img);

        // 3b. Load 6-Layer 512x512 Hardware ASTC 4x4 PBR Texture Atlas (Concrete, Crates, Cyber-Armor Albedo+Normal)!
        ImageRes pbr_atlas{};
        VkSampler pbr_sampler{};
        size_t astc_bytes = 0, uncomp_bytes = 0;
        if (!load_astc_pbr_atlas_vma(asset_mgr, vma_alloc, dev, cmd_pool, queue, pbr_atlas, pbr_sampler, astc_bytes, uncomp_bytes)) {
            LOGE("ASTC 4x4 PBR Atlas upload failed!"); return;
        }
        LOGI("Loaded Hardware ASTC 4x4 PBR Atlas: 6x 512x512 = %.2f MB (saved %.1f%% vs %.2f MB RGBA8)",
             astc_bytes / (1024.0 * 1024.0), 100.0 * (1.0 - double(astc_bytes) / double(uncomp_bytes)),
             uncomp_bytes / (1024.0 * 1024.0));

        VkSamplerCreateInfo ssamp_ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        ssamp_ci.magFilter = VK_FILTER_NEAREST; ssamp_ci.minFilter = VK_FILTER_NEAREST;
        ssamp_ci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        ssamp_ci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        ssamp_ci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        VkSampler shadow_sampler{}; vkCreateSampler(dev, &ssamp_ci, nullptr, &shadow_sampler);

        VkAttachmentDescription sh_att{0, VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_1_BIT,
            VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE,
            VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE,
            VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
        VkAttachmentReference sh_ref{0, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        VkSubpassDescription sh_sp{}; sh_sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sh_sp.pDepthStencilAttachment = &sh_ref;
        VkSubpassDependency sh_deps[2]{};
        sh_deps[0] = {VK_SUBPASS_EXTERNAL, 0, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_DEPENDENCY_BY_REGION_BIT};
        sh_deps[1] = {0, VK_SUBPASS_EXTERNAL, VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_DEPENDENCY_BY_REGION_BIT};
        VkRenderPassCreateInfo sh_rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        sh_rpci.attachmentCount = 1; sh_rpci.pAttachments = &sh_att; sh_rpci.subpassCount = 1; sh_rpci.pSubpasses = &sh_sp;
        sh_rpci.dependencyCount = 2; sh_rpci.pDependencies = sh_deps;
        VkRenderPass rp_shadow{}; vkCreateRenderPass(dev, &sh_rpci, nullptr, &rp_shadow);

        VkFramebufferCreateInfo sh_fbci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        sh_fbci.renderPass = rp_shadow; sh_fbci.attachmentCount = 1; sh_fbci.pAttachments = &shadow_img.view;
        sh_fbci.width = kShadowRes; sh_fbci.height = kShadowRes; sh_fbci.layers = 1;
        VkFramebuffer fb_shadow{}; vkCreateFramebuffer(dev, &sh_fbci, nullptr, &fb_shadow);

        // 4. Pass 2: Single-Pass 4x MSAA Transient On-Chip GMEM Resolving Directly to Swapchain (VMA-allocated)!
        ImageRes ms_color{}, ms_depth{};
        create_image_vma(vma_alloc, dev, extent.width, extent.height, sfmt.format,
                         VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,
                         VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_4_BIT, true, ms_color);
        create_image_vma(vma_alloc, dev, extent.width, extent.height, VK_FORMAT_D32_SFLOAT,
                         VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,
                         VK_IMAGE_ASPECT_DEPTH_BIT, VK_SAMPLE_COUNT_4_BIT, true, ms_depth);

        VkAttachmentDescription fatts[3]{};
        fatts[0] = {0, sfmt.format, VK_SAMPLE_COUNT_4_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        fatts[1] = {0, VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_4_BIT, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        fatts[2] = {0, sfmt.format, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};
        VkAttachmentReference c_ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}, d_ref{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL}, r_ref{2, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription sp{}; sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        sp.colorAttachmentCount = 1; sp.pColorAttachments = &c_ref; sp.pResolveAttachments = &r_ref; sp.pDepthStencilAttachment = &d_ref;
        VkSubpassDependency dep{VK_SUBPASS_EXTERNAL, 0, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0};
        VkRenderPassCreateInfo rpci{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        rpci.attachmentCount = 3; rpci.pAttachments = fatts; rpci.subpassCount = 1; rpci.pSubpasses = &sp; rpci.dependencyCount = 1; rpci.pDependencies = &dep;
        VkRenderPass rp_main{}; vkCreateRenderPass(dev, &rpci, nullptr, &rp_main);

        std::vector<VkFramebuffer> fbs(sc_cnt);
        for (uint32_t i = 0; i < sc_cnt; ++i) {
            VkImageView vs[3] = {ms_color.view, ms_depth.view, sc_views[i]};
            VkFramebufferCreateInfo fbci{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
            fbci.renderPass = rp_main; fbci.attachmentCount = 3; fbci.pAttachments = vs;
            fbci.width = extent.width; fbci.height = extent.height; fbci.layers = 1;
            vkCreateFramebuffer(dev, &fbci, nullptr, &fbs[i]);
        }

        // 5. Load SPIR-V Shaders
        auto load_spv = [&](const char* rel, VkShaderModule& mod) -> bool {
            std::vector<uint8_t> bytes;
            if (!read_asset_bytes(asset_mgr, rel, bytes)) { LOGE("Missing shader: %s", rel); return false; }
            VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
            sm.codeSize = bytes.size(); sm.pCode = reinterpret_cast<const uint32_t*>(bytes.data());
            return vkCreateShaderModule(dev, &sm, nullptr, &mod) == VK_SUCCESS;
        };
        VkShaderModule sm_gb_vert{}, sm_sh_vert{}, sm_lit_vert{}, sm_sky_frag{};
        VkShaderModule sm_pbr_frag{}, sm_vol_frag{}, sm_cull_comp{}, sm_part_comp{}, sm_part_vert{}, sm_part_frag{};
        if (!load_spv("shaders/hd2d_gbuffer.vert.spv", sm_gb_vert) ||
            !load_spv("shaders/shadow_depth.vert.spv", sm_sh_vert) ||
            !load_spv("shaders/hd2d_fullscreen.vert.spv", sm_lit_vert) ||
            !load_spv("shaders/hd2d_sky.frag.spv", sm_sky_frag) ||
            !load_spv("shaders/pbr_3d_lrz.frag.spv", sm_pbr_frag) ||
            !load_spv("shaders/volumetric_fx.frag.spv", sm_vol_frag) ||
            !load_spv("shaders/tiled_light_cull.comp.spv", sm_cull_comp) ||
            !load_spv("shaders/gpu_particles.comp.spv", sm_part_comp) ||
            !load_spv("shaders/hd2d_particles.vert.spv", sm_part_vert) ||
            !load_spv("shaders/hd2d_particles.frag.spv", sm_part_frag)) return;

        // 6. Double-Buffered Per-FIF Buffers (VMA-allocated!)
        constexpr uint32_t kFIF = 2;
        const uint32_t tilesX = (extent.width + 63u) / 64u;
        const uint32_t tilesY = (extent.height + 63u) / 64u;
        const uint32_t totalTiles = tilesX * tilesY;
        const uint32_t max_particles = 16000u;

        BufferRes op_vb[kFIF]{}, op_ib[kFIF]{}, fx_vb[kFIF]{}, fx_ib[kFIF]{}, ubo_buf[kFIF]{}, rip_buf[kFIF]{};
        BufferRes part_ssbo{}, tile_ssbo{};
        for (uint32_t i = 0; i < kFIF; ++i) {
            create_buffer_vma(vma_alloc, 131072 * sizeof(Vertex3D), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true, op_vb[i]);
            create_buffer_vma(vma_alloc, 262144 * sizeof(uint32_t), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, true, op_ib[i]);
            create_buffer_vma(vma_alloc, 32768 * sizeof(Vertex3D),  VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true, fx_vb[i]);
            create_buffer_vma(vma_alloc, 65536 * sizeof(uint32_t),  VK_BUFFER_USAGE_INDEX_BUFFER_BIT, true, fx_ib[i]);
            create_buffer_vma(vma_alloc, sizeof(SceneUBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true, ubo_buf[i]);
            create_buffer_vma(vma_alloc, sizeof(RippleUBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true, rip_buf[i]);
        }
        create_buffer_vma(vma_alloc, totalTiles * sizeof(TileLightListGPU), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false, tile_ssbo);
        create_buffer_vma(vma_alloc, max_particles * sizeof(ParticleGPU), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true, part_ssbo);

        // 7. Descriptor Sets (with Hardware ASTC 4x4 PBR Atlas at binding = 4!)
        VkDescriptorSetLayoutBinding b_ubo{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo dsl_ubo_ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dsl_ubo_ci.bindingCount = 1; dsl_ubo_ci.pBindings = &b_ubo;
        VkDescriptorSetLayout dsl_ubo{}; vkCreateDescriptorSetLayout(dev, &dsl_ubo_ci, nullptr, &dsl_ubo);

        VkDescriptorSetLayoutBinding b_pbr[5] = {
            {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
            {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
            {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
            {3, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
            {4, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}
        };
        VkDescriptorSetLayoutCreateInfo dsl_pbr_ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dsl_pbr_ci.bindingCount = 5; dsl_pbr_ci.pBindings = b_pbr;
        VkDescriptorSetLayout dsl_pbr{}; vkCreateDescriptorSetLayout(dev, &dsl_pbr_ci, nullptr, &dsl_pbr);

        VkDescriptorSetLayoutBinding b_ssbo{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo dsl_ssbo_ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dsl_ssbo_ci.bindingCount = 1; dsl_ssbo_ci.pBindings = &b_ssbo;
        VkDescriptorSetLayout dsl_ssbo{}; vkCreateDescriptorSetLayout(dev, &dsl_ssbo_ci, nullptr, &dsl_ssbo);

        VkDescriptorPoolSize psizes[3] = {
            {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 16},
            {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 8},
            {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 16}
        };
        VkDescriptorPoolCreateInfo dpci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dpci.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        dpci.maxSets = 24; dpci.poolSizeCount = 3; dpci.pPoolSizes = psizes;
        VkDescriptorPool dpool{}; vkCreateDescriptorPool(dev, &dpci, nullptr, &dpool);
        auto alloc_ds = [&](VkDescriptorSetLayout l, VkDescriptorSet& s) {
            VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; ai.descriptorPool = dpool; ai.descriptorSetCount = 1; ai.pSetLayouts = &l;
            vkAllocateDescriptorSets(dev, &ai, &s);
        };
        VkDescriptorSet ds_ubo[kFIF]{}, ds_pbr[kFIF]{}, ds_ssbo{};
        alloc_ds(dsl_ssbo, ds_ssbo);
        VkDescriptorBufferInfo tile_i{tile_ssbo.buf, 0, totalTiles * sizeof(TileLightListGPU)};
        VkDescriptorBufferInfo ssbo_i{part_ssbo.buf, 0, max_particles * sizeof(ParticleGPU)};
        VkDescriptorImageInfo sh_img_i{shadow_sampler, shadow_img.view, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
        VkDescriptorImageInfo pbr_img_i{pbr_sampler, pbr_atlas.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet w_ssbo{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_ssbo, 0, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &ssbo_i, nullptr};
        vkUpdateDescriptorSets(dev, 1, &w_ssbo, 0, nullptr);
        for (uint32_t i = 0; i < kFIF; ++i) {
            alloc_ds(dsl_ubo, ds_ubo[i]); alloc_ds(dsl_pbr, ds_pbr[i]);
            VkDescriptorBufferInfo ubo_i{ubo_buf[i].buf, 0, sizeof(SceneUBO)};
            VkDescriptorBufferInfo rip_i{rip_buf[i].buf, 0, sizeof(RippleUBO)};
            VkWriteDescriptorSet ws[6] = {
                {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_ubo[i], 0, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &ubo_i, nullptr},
                {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_pbr[i], 0, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &ubo_i, nullptr},
                {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_pbr[i], 1, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nullptr, &tile_i, nullptr},
                {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_pbr[i], 2, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &sh_img_i, nullptr, nullptr},
                {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_pbr[i], 3, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &rip_i, nullptr},
                {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, ds_pbr[i], 4, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &pbr_img_i, nullptr, nullptr}
            };
            vkUpdateDescriptorSets(dev, 6, ws, 0, nullptr);
        }

        // 8. Pipelines
        auto mk_pl = [&](VkDescriptorSetLayout l, uint32_t pcsz, VkShaderStageFlags pcst, VkPipelineLayout& pl) {
            VkPushConstantRange pcr{pcst, 0, pcsz};
            VkPipelineLayoutCreateInfo ci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; ci.setLayoutCount = 1; ci.pSetLayouts = &l;
            if (pcsz > 0) { ci.pushConstantRangeCount = 1; ci.pPushConstantRanges = &pcr; }
            vkCreatePipelineLayout(dev, &ci, nullptr, &pl);
        };
        VkPipelineLayout pl_ubo{}, pl_pbr{}, pl_comp{}, pl_part{};
        mk_pl(dsl_ubo, 0, 0, pl_ubo); mk_pl(dsl_pbr, 0, 0, pl_pbr);
        mk_pl(dsl_ssbo, sizeof(ParticlePush), VK_SHADER_STAGE_COMPUTE_BIT, pl_comp);
        mk_pl(dsl_ssbo, sizeof(ParticleDrawPush), VK_SHADER_STAGE_VERTEX_BIT, pl_part);

        VkComputePipelineCreateInfo cpc{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpc.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm_cull_comp, "main", nullptr}; cpc.layout = pl_pbr;
        VkPipeline pipe_cull{}; VkResult r_cull = vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cpc, nullptr, &pipe_cull);

        VkComputePipelineCreateInfo cpp{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpp.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm_part_comp, "main", nullptr}; cpp.layout = pl_comp;
        VkPipeline pipe_comp{}; VkResult r_comp = vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cpp, nullptr, &pipe_comp);

        VkVertexInputBindingDescription vbind{0, sizeof(Vertex3D), VK_VERTEX_INPUT_RATE_VERTEX};
        VkVertexInputAttributeDescription vattrs[5] = {
            {0,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex3D,pos)},
            {1,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex3D,normal)},
            {2,0,VK_FORMAT_R32G32_SFLOAT,offsetof(Vertex3D,uv)},
            {3,0,VK_FORMAT_R32G32B32A32_SFLOAT,offsetof(Vertex3D,color)},
            {4,0,VK_FORMAT_R32G32B32A32_SFLOAT,offsetof(Vertex3D,emission)}
        };
        VkPipelineVertexInputStateCreateInfo vi_geo{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        vi_geo.vertexBindingDescriptionCount = 1; vi_geo.pVertexBindingDescriptions = &vbind;
        vi_geo.vertexAttributeDescriptionCount = 5; vi_geo.pVertexAttributeDescriptions = vattrs;
        VkPipelineVertexInputStateCreateInfo vi_empty{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO}; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        // Pass 1 Pipeline: 2048x2048 Depth-Only Shadow Map!
        VkViewport sh_vp{0, 0, static_cast<float>(kShadowRes), static_cast<float>(kShadowRes), 0.0f, 1.0f};
        VkRect2D sh_sc{{0, 0}, {kShadowRes, kShadowRes}};
        VkPipelineViewportStateCreateInfo sh_vpci{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO}; sh_vpci.viewportCount = 1; sh_vpci.pViewports = &sh_vp; sh_vpci.scissorCount = 1; sh_vpci.pScissors = &sh_sc;
        VkPipelineRasterizationStateCreateInfo rs_sh{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs_sh.polygonMode = VK_POLYGON_MODE_FILL; rs_sh.cullMode = VK_CULL_MODE_BACK_BIT; rs_sh.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rs_sh.depthBiasEnable = VK_TRUE; rs_sh.depthBiasConstantFactor = 1.6f; rs_sh.depthBiasSlopeFactor = 1.85f; rs_sh.lineWidth = 1.0f;
        VkPipelineMultisampleStateCreateInfo ms1{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; ms1.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds_on{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        ds_on.depthTestEnable = VK_TRUE; ds_on.depthWriteEnable = VK_TRUE; ds_on.depthCompareOp = VK_COMPARE_OP_LESS;
        VkPipelineColorBlendStateCreateInfo cb_none{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        VkPipelineShaderStageCreateInfo st_sh{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, sm_sh_vert, "main", nullptr};
        VkGraphicsPipelineCreateInfo gp_sh{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        gp_sh.stageCount = 1; gp_sh.pStages = &st_sh; gp_sh.pVertexInputState = &vi_geo; gp_sh.pInputAssemblyState = &ia;
        gp_sh.pViewportState = &sh_vpci; gp_sh.pRasterizationState = &rs_sh; gp_sh.pMultisampleState = &ms1;
        gp_sh.pDepthStencilState = &ds_on; gp_sh.pColorBlendState = &cb_none; gp_sh.layout = pl_ubo; gp_sh.renderPass = rp_shadow;
        VkPipeline pipe_shadow{}; VkResult r_sh = vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp_sh, nullptr, &pipe_shadow);

        // Pass 2 Pipelines (4x MSAA GMEM)
        VkViewport vp{0, 0, static_cast<float>(extent.width), static_cast<float>(extent.height), 0.0f, 1.0f};
        VkRect2D sc{{0, 0}, extent};
        VkPipelineViewportStateCreateInfo vpci{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO}; vpci.viewportCount = 1; vpci.pViewports = &vp; vpci.scissorCount = 1; vpci.pScissors = &sc;
        VkPipelineMultisampleStateCreateInfo ms4{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; ms4.rasterizationSamples = VK_SAMPLE_COUNT_4_BIT;
        VkPipelineRasterizationStateCreateInfo rs_back{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs_back.polygonMode = VK_POLYGON_MODE_FILL; rs_back.cullMode = VK_CULL_MODE_BACK_BIT; rs_back.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; rs_back.lineWidth = 1.0f;
        VkPipelineRasterizationStateCreateInfo rs_none = rs_back; rs_none.cullMode = VK_CULL_MODE_NONE;
        VkPipelineDepthStencilStateCreateInfo ds_off{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        VkPipelineDepthStencilStateCreateInfo ds_ro{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        ds_ro.depthTestEnable = VK_TRUE; ds_ro.depthWriteEnable = VK_FALSE; ds_ro.depthCompareOp = VK_COMPARE_OP_LESS;

        VkPipelineColorBlendAttachmentState cba_one{}; cba_one.colorWriteMask = 0xF;
        VkPipelineColorBlendStateCreateInfo cb_one{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb_one.attachmentCount = 1; cb_one.pAttachments = &cba_one;
        VkPipelineColorBlendAttachmentState cba_add{};
        cba_add.blendEnable = VK_TRUE; cba_add.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; cba_add.dstColorBlendFactor = VK_BLEND_FACTOR_ONE; cba_add.colorBlendOp = VK_BLEND_OP_ADD;
        cba_add.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; cba_add.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; cba_add.alphaBlendOp = VK_BLEND_OP_ADD; cba_add.colorWriteMask = 0xF;
        VkPipelineColorBlendStateCreateInfo cb_add{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb_add.attachmentCount = 1; cb_add.pAttachments = &cba_add;

        VkPipelineColorBlendAttachmentState cba_alpha{};
        cba_alpha.blendEnable = VK_TRUE; cba_alpha.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; cba_alpha.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; cba_alpha.colorBlendOp = VK_BLEND_OP_ADD;
        cba_alpha.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; cba_alpha.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; cba_alpha.alphaBlendOp = VK_BLEND_OP_ADD; cba_alpha.colorWriteMask = 0xF;
        VkPipelineColorBlendStateCreateInfo cb_alpha{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb_alpha.attachmentCount = 1; cb_alpha.pAttachments = &cba_alpha;

        VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        gp.stageCount = 2; gp.pInputAssemblyState = &ia; gp.pViewportState = &vpci; gp.pMultisampleState = &ms4; gp.renderPass = rp_main;

        VkPipelineShaderStageCreateInfo st_sky[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_VERTEX_BIT,sm_lit_vert,"main",nullptr},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_FRAGMENT_BIT,sm_sky_frag,"main",nullptr}};
        gp.pStages = st_sky; gp.pVertexInputState = &vi_empty; gp.pRasterizationState = &rs_none; gp.pDepthStencilState = &ds_off; gp.pColorBlendState = &cb_one; gp.layout = pl_ubo;
        VkPipeline pipe_sky{}; VkResult r_sky = vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp, nullptr, &pipe_sky);

        VkPipelineShaderStageCreateInfo st_pbr[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_VERTEX_BIT,sm_gb_vert,"main",nullptr},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_FRAGMENT_BIT,sm_pbr_frag,"main",nullptr}};
        gp.pStages = st_pbr; gp.pVertexInputState = &vi_geo; gp.pRasterizationState = &rs_back; gp.pDepthStencilState = &ds_on; gp.pColorBlendState = &cb_one; gp.layout = pl_pbr;
        VkPipeline pipe_pbr{}; VkResult r_pbr = vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp, nullptr, &pipe_pbr);

        VkPipelineShaderStageCreateInfo st_vol[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_VERTEX_BIT,sm_gb_vert,"main",nullptr},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_FRAGMENT_BIT,sm_vol_frag,"main",nullptr}};
        gp.pStages = st_vol; gp.pVertexInputState = &vi_geo; gp.pRasterizationState = &rs_none; gp.pDepthStencilState = &ds_ro; gp.pColorBlendState = &cb_add; gp.layout = pl_ubo;
        VkPipeline pipe_vol{}; VkResult r_vol = vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp, nullptr, &pipe_vol);
        gp.pColorBlendState = &cb_alpha;
        VkPipeline pipe_vol_alpha{}; VkResult r_vol_a = vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp, nullptr, &pipe_vol_alpha);

        VkPipelineShaderStageCreateInfo st_pt[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_VERTEX_BIT,sm_part_vert,"main",nullptr},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_FRAGMENT_BIT,sm_part_frag,"main",nullptr}};
        gp.pStages = st_pt; gp.pVertexInputState = &vi_empty; gp.pRasterizationState = &rs_none; gp.pDepthStencilState = &ds_ro; gp.pColorBlendState = &cb_add; gp.layout = pl_part;
        VkPipeline pipe_part{}; VkResult r_pt = vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp, nullptr, &pipe_part);

        LOGI("3D PBR Pipelines: cull=%d comp=%d shadow=%d sky=%d pbr=%d vol=%d volA=%d part=%d",
             r_cull, r_comp, r_sh, r_sky, r_pbr, r_vol, r_vol_a, r_pt);
        if (r_cull || r_comp || r_sh || r_sky || r_pbr || r_vol || r_vol_a || r_pt) { LOGE("Pipeline creation failed!"); return; }

        // 8b. Official Dear ImGui v1.91.8 (MIT) Vulkan 1.3 On-Device Engine Inspector (toggle via [Select])
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.FontGlobalScale = 1.65f;
        ImGui::StyleColorsDark();
        ImGuiStyle& istyle = ImGui::GetStyle();
        istyle.WindowRounding = 8.0f;
        istyle.FrameRounding = 4.0f;
        istyle.Colors[ImGuiCol_WindowBg] = ImVec4(0.04f, 0.07f, 0.13f, 0.86f);
        istyle.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.06f, 0.34f, 0.46f, 0.95f);
        istyle.Colors[ImGuiCol_Border] = ImVec4(0.14f, 0.88f, 1.00f, 0.65f);

        ImGui_ImplVulkan_InitInfo ig_info{};
        ig_info.Instance = instance;
        ig_info.PhysicalDevice = phys;
        ig_info.Device = dev;
        ig_info.QueueFamily = qfi;
        ig_info.Queue = queue;
        ig_info.DescriptorPool = dpool;
        ig_info.RenderPass = rp_main;
        ig_info.Subpass = 0;
        ig_info.MinImageCount = img_count;
        ig_info.ImageCount = sc_cnt;
        ig_info.MSAASamples = VK_SAMPLE_COUNT_4_BIT;
        bool imgui_ready = ImGui_ImplVulkan_Init(&ig_info);
        if (imgui_ready) {
            imgui_ready = ImGui_ImplVulkan_CreateFontsTexture();
        }
        LOGI("Dear ImGui v1.91.8 Vulkan 1.3 Overlay: %s", imgui_ready ? "READY (press [Select] to toggle)" : "FAILED");

        // 9. Command Buffers, Sync & Boot Luau ARM64-JIT
        VkCommandBuffer cmds[kFIF]{};
        VkCommandBufferAllocateInfo cbai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; cbai.commandPool = cmd_pool; cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cbai.commandBufferCount = kFIF;
        vkAllocateCommandBuffers(dev, &cbai, cmds);

        VkSemaphore img_avail[kFIF]{}, ren_done[kFIF]{};
        VkFence fences[kFIF]{}; VkQueryPool qpools[kFIF]{};
        for (uint32_t i = 0; i < kFIF; ++i) {
            VkSemaphoreCreateInfo smi{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
            vkCreateSemaphore(dev, &smi, nullptr, &img_avail[i]); vkCreateSemaphore(dev, &smi, nullptr, &ren_done[i]);
            VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
            vkCreateFence(dev, &fci, nullptr, &fences[i]);
            VkQueryPoolCreateInfo qpi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO}; qpi.queryType = VK_QUERY_TYPE_TIMESTAMP; qpi.queryCount = 2;
            vkCreateQueryPool(dev, &qpi, nullptr, &qpools[i]);
        }

        size_t active_idx = 0; uint32_t theme_id = theme_id_from_cart(carts[0]);
        LiveGameWorld world; LuauScriptEngine luau; std::string luau_err;
        SceneAnimBank anim_bank;
        NeonPulseDashEngine npd;
        bool prev_npd_jump_down = false;
        bool npd_wait_jump_release = false;
        float victory_lock_timer = 0.0f;
        auto boot_cartridge = [&](size_t idx, bool start_in_title) {
            theme_id = theme_id_from_cart(carts[idx]);
            world.reset_for_theme(theme_id);
            anim_bank.clear();
            world.hud_mode = (theme_id == 0 && start_in_title) ? "TITLE" : "PLAYING";
            if (!luau.load_and_init(carts[idx].luau_code, &world, luau_err)) LOGE("Luau init error: %s", luau_err.c_str());
            if (carts[idx].meta.id == "neon-pulse-dash") {
                npd.load_level(npd.level_index, &world.physics);
                audio.set_rhythm_bpm(npd.bpm);
            } else {
                audio.set_rhythm_bpm(0.0f);
            }
            if (theme_id == 0 && start_in_title) world.hud_mode = "TITLE";
        };
        boot_cartridge(0, true);

        auto seed_particles = [&](uint32_t tid) {
            std::vector<ParticleGPU> pts(max_particles);
            uint32_t rng = 0xCAFEBABEu ^ (tid * 9973u);
            auto r01 = [&]() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return static_cast<float>(rng & 0xFFFFu) / 65535.0f; };
            for (uint32_t i = 0; i < max_particles; ++i) {
                auto& p = pts[i];
                p.pos_life[0] = -14.0f + r01() * 28.0f; p.pos_life[1] = r01() * 10.5f; p.pos_life[2] = -7.0f + r01() * 12.5f; p.pos_life[3] = 0.2f + r01() * 0.8f;
                if (tid == 0) {
                    p.vel_scale[0] = -1.6f; p.vel_scale[1] = -15.5f - r01() * 5.0f; p.vel_scale[2] = 0.0f; p.vel_scale[3] = 0.036f;
                    bool c = (i % 3 != 0); p.color[0] = c ? 0.22f : 1.0f; p.color[1] = c ? 0.90f : 0.32f; p.color[2] = c ? 1.0f : 0.78f; p.color[3] = 0.42f;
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

        // Load real glTF 2.0 .glb skeletal 3D models via cgltf + meshoptimizer v0.22 + ozz-animation NEON SIMD!
        GlbAssets glbs{};
        auto load_glb_asset = [&](const char* path, GlbModel& dst) {
            AAsset* a = AAssetManager_open(asset_mgr, path, AASSET_MODE_BUFFER);
            if (!a) { LOGE("GLB asset not found: %s", path); return; }
            const auto* bytes = static_cast<const uint8_t*>(AAsset_getBuffer(a));
            size_t len = static_cast<size_t>(AAsset_getLength(a));
            std::string gerr;
            if (dst.load_from_memory(bytes, len, gerr)) {
                LOGI("Loaded GLB [%s]: verts=%zu tris=%zu joints=%zu | ozz=%d joints/%d anims | meshopt ACMR %.2f->%.2f",
                     path, dst.vertex_count(), dst.triangle_count(), dst.joint_count(),
                     dst.ozz_joint_count(), dst.ozz_anim_count(), dst.meshopt_acmr_before(), dst.meshopt_acmr_after());
            } else {
                LOGE("Failed GLB [%s]: %s", path, gerr.c_str());
            }
            AAsset_close(a);
        };
        load_glb_asset("models/hero_soldier.glb", glbs.hero_soldier);
        load_glb_asset("models/robot_mech.glb", glbs.robot_mech);
        if (glbs.hero_soldier.loaded()) {
            glbs.hero_idle = glbs.hero_soldier.find_animation("idle");
            glbs.hero_run  = glbs.hero_soldier.find_animation("run");
        }
        if (glbs.robot_mech.loaded()) {
            glbs.mech_idle  = glbs.robot_mech.find_animation("idle");
            glbs.mech_walk  = glbs.robot_mech.find_animation("walking");
            glbs.mech_run   = glbs.robot_mech.find_animation("running");
            glbs.mech_punch = glbs.robot_mech.find_animation("punch");
        }
        LOGI("Engine Stack Ready: Recast+Detour NavMesh=%d polys (%.2f ms) | EnTT ECS=%zu entities | miniaudio=%s",
             world.navmesh.poly_count(), world.navmesh.build_time_ms(), world.ecs_entity_count(), audio.backend_name());

        const Mat4 proj_3d = Mat4::mul(pre_rot_mat, Mat4::perspective(38.0f * 3.14159265f / 180.0f, aspect, 0.2f, 95.0f));
        const double ns_per_tick = static_cast<double>(props.limits.timestampPeriod);
        std::vector<Vertex3D> op_v, fx_v; std::vector<uint32_t> op_i, fx_i;
        SceneUBO ubo{}; RippleUBO rip_ubo{};
        VkClearValue sh_clear{}; sh_clear.depthStencil = {1.0f, 0};
        VkClearValue clears[3]{}; clears[1].depthStencil = {1.0f, 0};

        uint32_t prev_btn = 0, prev_haptics = 0;
        uint64_t frame_num = 0;
        auto last_t = std::chrono::steady_clock::now();
        float elapsed = 0.0f;
        double smooth_fps = 120.0, smooth_gpu_ms = 3.5;
        int kgsl_mhz = 0; float kgsl_temp = 0.0f;
        float smooth_cam_x = -1.5f, smooth_cam_y = 0.0f;
        bool show_imgui = false;
        double vma_alloc_mb = 0.0;
        uint32_t vma_alloc_cnt = 0;

        // 10. TRUE 3D PBR + 2K SHADOW MAP + JOLT PHYSICS v5.2 + glTF .GLB SKELETAL RENDER LOOP
        while (running.load(std::memory_order_relaxed)) {
            auto frame_start = std::chrono::steady_clock::now();
            uint32_t fi = static_cast<uint32_t>(frame_num % kFIF);
            vkWaitForFences(dev, 1, &fences[fi], VK_TRUE, UINT64_MAX);

            if (frame_num >= kFIF) {
                uint64_t ts[2]{};
                if (vkGetQueryPoolResults(dev, qpools[fi], 0, 2, sizeof(ts), ts, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
                    double gms = static_cast<double>(ts[1] - ts[0]) * ns_per_tick / 1e6;
                    if (gms > 0.05 && gms < 100.0) smooth_gpu_ms = smooth_gpu_ms * 0.9 + gms * 0.1;
                }
            }

            uint32_t img_idx = 0;
            VkResult acq = vkAcquireNextImageKHR(dev, swapchain, UINT64_MAX, img_avail[fi], VK_NULL_HANDLE, &img_idx);
            if (acq == VK_ERROR_OUT_OF_DATE_KHR) break;
            vkResetFences(dev, 1, &fences[fi]);

            auto now = std::chrono::steady_clock::now();
            float dt = std::clamp(std::chrono::duration<float>(now - last_t).count(), 0.0001f, 0.05f);
            last_t = now;
            if (!world.hitstop_active) elapsed += dt;
            smooth_fps = smooth_fps * 0.92 + (1.0 / std::max(dt, 0.001f)) * 0.08;

            if (has_staged_agpak.exchange(false)) {
                std::vector<uint8_t> raw;
                { std::lock_guard<std::mutex> lk(reload_mtx); raw.swap(staged_agpak); }
                LoadedCartridge reloaded; std::string perr;
                if (CartridgeLoader::parse_bytes(raw, reloaded, perr)) {
                    vkDeviceWaitIdle(dev);
                    carts[0] = std::move(reloaded); active_idx = 0;
                    boot_cartridge(0, false); seed_particles(theme_id);
                    world.hud_banner = "WI-FI HOT-RELOAD OK!"; world.hud_banner_timer = 2.5f;
                    hot_reload_count.fetch_add(1);
                    audio.trigger_sfx("sfx_pickup", 0.9f, 1.15f);
                    pending_haptics_ms.store(60);
                }
            }
            if (switch_requested.exchange(false)) {
                vkDeviceWaitIdle(dev);
                active_idx = (active_idx + 1) % carts.size(); paused.store(false);
                boot_cartridge(active_idx, false); seed_particles(theme_id);
                pending_haptics_ms.store(50);
            }
            if (victory_lock_timer > 0.0f) victory_lock_timer = std::max(0.0f, victory_lock_timer - dt);
            if (start_game_req.exchange(false)) {
                paused.store(false);
                if (world.hud_mode != "PLAYING" && !(world.hud_mode == "VICTORY" && victory_lock_timer > 0.0f)) {
                    if (world.hud_mode == "VICTORY" && carts[active_idx].meta.id == "neon-pulse-dash") {
                        npd.level_index = (npd.level_index + 1) % 18;
                    }
                    boot_cartridge(active_idx, false);
                    npd_wait_jump_release = true;
                    audio.trigger_sfx("sfx_pickup", 0.85f, 1.0f);
                }
            }
            if (next_level_req.exchange(false)) {
                if (!(world.hud_mode == "VICTORY" && victory_lock_timer > 0.0f)) {
                    paused.store(false);
                    if (carts[active_idx].meta.id == "neon-pulse-dash") {
                        npd.level_index = (npd.level_index + 1) % 18;
                    }
                    boot_cartridge(active_idx, false);
                    npd_wait_jump_release = true;
                    audio.trigger_sfx("sfx_pickup", 0.9f, 1.15f);
                }
            }
            if (restart_req.exchange(false)) {
                if (!(world.hud_mode == "VICTORY" && victory_lock_timer > 0.0f)) {
                    paused.store(false);
                    boot_cartridge(active_idx, false);
                    npd_wait_jump_release = true;
                    audio.trigger_sfx("sfx_dash", 0.8f, 1.1f);
                }
            }

            uint32_t latched = buttons_latched.exchange(0, std::memory_order_relaxed);
            uint32_t held_btn = buttons_mask.load(std::memory_order_relaxed);
            uint32_t cur_btn = held_btn | latched;
            world.gamepad.buttons_down = cur_btn;
            world.gamepad.buttons_pressed = (held_btn & (~prev_btn)) | latched;
            prev_btn = held_btn;
            world.gamepad.left_stick_x = stick_x.load(std::memory_order_relaxed);
            world.gamepad.left_stick_y = stick_y.load(std::memory_order_relaxed);

            bool is_paused = paused.load(std::memory_order_relaxed);
            const auto& cart = carts[active_idx];
            const bool is_npd = (cart.meta.id == "neon-pulse-dash");

            if ((world.hud_mode == "TITLE" || (world.hud_mode == "VICTORY" && victory_lock_timer <= 0.0f) || world.hud_mode == "DEFEAT") &&
                world.gamepad.was_pressed(Button::A)) {
                paused.store(false);
                if (is_npd && world.hud_mode == "VICTORY") {
                    npd.level_index = (npd.level_index + 1) % 18;
                }
                boot_cartridge(active_idx, false);
                npd_wait_jump_release = true;
                audio.trigger_sfx("sfx_pickup", 0.9f, 1.05f);
            } else if (is_npd && ((world.hud_mode == "VICTORY" && victory_lock_timer <= 0.0f) || world.hud_mode == "DEFEAT") &&
                       world.gamepad.was_pressed(Button::B)) {
                paused.store(false);
                boot_cartridge(active_idx, false);
                npd_wait_jump_release = true;
                audio.trigger_sfx("sfx_dash", 0.8f, 1.1f);
            }
            if (world.gamepad.was_pressed(Button::Select)) {
                show_imgui = !show_imgui;
                audio.trigger_sfx("sfx_pickup", 0.45f, show_imgui ? 1.4f : 0.9f);
            }

            if (is_npd && (cycle_skin_req.exchange(false) ||
                (world.hud_mode == "TITLE" && world.gamepad.was_pressed(Button::Y)))) {
                npd.cycle_skin();
                world.hud_banner = npd.banner;
                world.hud_banner_timer = npd.banner_timer;
                for (const auto& s : npd.sfx_queue) audio.trigger_sfx(s.id, s.vol, s.pitch, 0.0f);
                npd.sfx_queue.clear();
            }
            if (is_npd && (toggle_kids_req.exchange(false) ||
                (world.hud_mode == "TITLE" && world.gamepad.was_pressed(Button::X)))) {
                npd.toggle_kids_mode(&world.physics);
                world.hud_banner = npd.banner;
                world.hud_banner_timer = npd.banner_timer;
                for (const auto& s : npd.sfx_queue) audio.trigger_sfx(s.id, s.vol, s.pitch, 0.0f);
                npd.sfx_queue.clear();
            }
            if (is_npd && world.hud_mode == "TITLE") {
                if (world.gamepad.was_pressed(Button::DpadLeft)) {
                    npd.load_level(npd.level_index - 1, &world.physics);
                    world.hud_wave = npd.level_index + 1;
                    audio.trigger_sfx("sfx_crystal", 0.6f, 1.15f);
                } else if (world.gamepad.was_pressed(Button::DpadRight)) {
                    npd.load_level(npd.level_index + 1, &world.physics);
                    world.hud_wave = npd.level_index + 1;
                    audio.trigger_sfx("sfx_crystal", 0.6f, 1.35f);
                }
            }

            if (!is_paused && world.hud_mode == "PLAYING") {
                if (is_npd) {
                    bool raw_a_down = world.gamepad.is_down(Button::A);
                    bool raw_a_pressed = world.gamepad.was_pressed(Button::A);
                    if (npd_wait_jump_release) {
                        if (!raw_a_down) npd_wait_jump_release = false;
                        raw_a_down = false;
                        raw_a_pressed = false;
                        prev_npd_jump_down = false;
                    }
                    NpdInput nin{};
                    nin.jump_down = raw_a_down;
                    nin.jump_pressed = raw_a_pressed;
                    nin.jump_released = (!nin.jump_down && prev_npd_jump_down);
                    prev_npd_jump_down = nin.jump_down;
                    nin.dash_pressed = world.gamepad.was_pressed(Button::R2) || world.gamepad.was_pressed(Button::Y);
                    nin.slam_pressed = world.gamepad.was_pressed(Button::B);
                    nin.cam_toggle_pressed = world.gamepad.was_pressed(Button::L1);
                    nin.practice_pressed = world.gamepad.was_pressed(Button::X);
                    nin.prev_level_pressed = world.gamepad.was_pressed(Button::DpadLeft);
                    nin.next_level_pressed = world.gamepad.was_pressed(Button::DpadRight);
                    npd.synced_beat_phase = audio.beat_phase();
                    npd.update(dt, nin, &world.physics);
                    world.physics.step(dt);
                    audio.set_rhythm_bpm(npd.bpm);
                    audio.set_music_theme(npd.current_meta().biome);
                    world.bgm_intensity = (npd.current_act() >= 4) ? 2 : 1;
                    world.hud_hp = static_cast<int>(npd.progress_pct());
                    world.hud_max_hp = 100;
                    world.hud_energy = npd.shards_collected;
                    world.hud_max_energy = 3;
                    world.hud_wave = npd.level_index + 1;
                    world.hud_total_waves = 18;
                    world.hud_combo = npd.combo;
                    world.hud_max_combo = npd.max_combo;
                    world.hud_clear_time = npd.elapsed;
                    world.hud_banner = npd.banner;
                    world.hud_banner_timer = npd.banner_timer;
                    if (npd.current_meta().has_boss && npd.boss_hp > 0) {
                        world.boss_name = "糖果大王 · 皇冠战车";
                        world.boss_hp = static_cast<float>(npd.boss_hp);
                        world.boss_max_hp = static_cast<float>(npd.boss_max_hp);
                    } else {
                        world.boss_name.clear();
                        world.boss_max_hp = 0.0f;
                    }
                    auto push_packed_haptic = [&](uint32_t pat_id, uint32_t fallback_ms) {
                        uint32_t packed = (pat_id << 16) | (fallback_ms & 0xFFFFu);
                        uint32_t cur = pending_haptics_ms.load(std::memory_order_relaxed);
                        while ((cur >> 16) < pat_id || cur == 0u) {
                            if (pending_haptics_ms.compare_exchange_weak(cur, packed, std::memory_order_relaxed)) break;
                        }
                    };
                    for (const auto& s : npd.sfx_queue) {
                        audio.trigger_sfx(s.id, s.vol, s.pitch, 0.0f);
                    }
                    npd.sfx_queue.clear();
                    uint8_t best_h = 0;
                    for (uint8_t h : npd.haptic_queue) {
                        if (h > best_h) best_h = h;
                    }
                    npd.haptic_queue.clear();
                    if (best_h > 0) {
                        static constexpr uint32_t kFallbackMs[10] = {0, 26, 48, 48, 85, 75, 220, 180, 190, 260};
                        push_packed_haptic(static_cast<uint32_t>(best_h), kFallbackMs[std::min<uint8_t>(best_h, 9)]);
                    }
                    if (npd.cleared) {
                        world.hud_hp = 100;
                        world.hud_mode = "VICTORY";
                        victory_lock_timer = 1.25f;
                        world.hud_clear_time = npd.elapsed;
                        world.hud_max_combo = npd.max_combo;
                        push_packed_haptic(9u, 260u);
                    }
                }
                if (!luau.tick_update(dt, luau_err)) LOGE("Luau tick error: %s", luau_err.c_str());
            } else {
                world.tick_transients(dt * 0.4f);
            }

            audio.set_bgm_intensity((is_paused || world.hud_mode != "PLAYING") ? 0 : world.bgm_intensity);
            for (const auto& sfx : world.pending_sfx) audio.trigger_sfx(sfx.id, sfx.volume, sfx.pitch, sfx.pan);
            world.pending_sfx.clear();
            if (world.haptics_trigger_count != prev_haptics) { prev_haptics = world.haptics_trigger_count; pending_haptics_ms.store(world.last_haptics_ms); }

            // Build True 3D World (18-Level Neon Pulse Dash 3D Cyber-Mecha OR Flagship HD-3D Action World!)
            const uint32_t active_parts = std::min(std::max(cart.meta.gpu_particles, 4096u), max_particles);
            const float anim_dt = (is_paused || world.hitstop_active) ? 0.0f : dt;
            Vec3f eye{}, tgt{};
            if (is_npd) {
                build_full_3d_pbr_scene(theme_id, world, glbs, anim_bank, elapsed, 0.0f, op_v, op_i, fx_v, fx_i, ubo, rip_ubo, cart.meta.dynamic_lights, tilesX, tilesY);
                npd.build_3d_scene(op_v, op_i, fx_v, fx_i, world.physics, eye, tgt);
                smooth_cam_x = npd.px;
                smooth_cam_y = npd.py;
                // Gentle, silky Mario-Kart speed FOV glide (+2.2 deg Side / +4.5 deg Chase over ~0.38s — ZERO sudden fish-eye pop!)
                float fov_span = 2.2f + 2.3f * std::clamp(npd.cam_chase_blend.value, 0.0f, 1.0f);
                float fov_deg = 40.0f + std::clamp(npd.boost_fov_spring.value, 0.0f, 1.0f) * fov_span;
                Mat4 npd_proj = Mat4::mul(pre_rot_mat, Mat4::perspective(fov_deg * 3.14159265f / 180.0f, aspect, 0.2f, 95.0f));
                ubo.viewProj = Mat4::mul(npd_proj, Mat4::look_at(eye, tgt, {0, 1, 0}));
                // Activate Nintendo Candy-Toon 3-Band Cel-Shading & Sunny Cumulus Sky + GPU Boost Overdrive!
                float bp_t = std::exp(-npd.current_beat_phase() * 5.8f);
                float b_int = npd.boost_intensity();
                int b_idx = npd.current_meta().biome;
                ubo.themeParams[0] = 3.0f;
                ubo.themeParams[1] = static_cast<float>(b_idx);
                ubo.themeParams[2] = bp_t;
                ubo.themeParams[3] = b_int;
                static constexpr float kBiomeFog[6][3] = {
                    {0.76f, 0.92f, 1.00f}, // 0: Candy Kingdom sunny sky
                    {1.00f, 0.84f, 0.74f}, // 1: Sunset Harbor golden peach
                    {0.96f, 0.84f, 0.98f}, // 2: Cloudtop cotton-candy pink
                    {0.76f, 0.98f, 0.94f}, // 3: Mint Crystal glacier mist
                    {0.62f, 0.50f, 0.90f}, // 4: Starlight Galaxy twilight lavender
                    {0.92f, 0.90f, 1.00f}  // 5: Rainbow Castle pearlescent sky
                };
                int bi = std::clamp(b_idx, 0, 5);
                ubo.fogColorAndDensity[0] = kBiomeFog[bi][0];
                ubo.fogColorAndDensity[1] = kBiomeFog[bi][1];
                ubo.fogColorAndDensity[2] = kBiomeFog[bi][2];
                ubo.fogColorAndDensity[3] = 0.012f;

                // Dynamic moving 64x64 tiled 3D point lights tracking hero core, gantries, moving hazards, rewards & Boss!
                uint32_t li = 0;
                auto add_light = [&](float lx, float ly, float lz, float rad, float r, float g, float b, float inten) {
                    if (li >= 64u) return;
                    ubo.lights[li].pos_radius[0] = lx; ubo.lights[li].pos_radius[1] = ly;
                    ubo.lights[li].pos_radius[2] = lz; ubo.lights[li].pos_radius[3] = rad;
                    ubo.lights[li].color_intensity[0] = r; ubo.lights[li].color_intensity[1] = g;
                    ubo.lights[li].color_intensity[2] = b; ubo.lights[li].color_intensity[3] = inten;
                    ++li;
                };
                float bp_glow = 1.0f + 0.45f * std::exp(-npd.current_beat_phase() * 5.8f);
                float hr = (b_int > 0.05f) ? 1.0f : ((npd.double_jumped || npd.is_high_jumping) ? 1.0f : 0.08f);
                float hg = (b_int > 0.05f) ? (0.65f + 0.30f * std::sin(elapsed * 24.0f)) : ((npd.double_jumped || npd.is_high_jumping) ? 0.82f : 0.94f);
                float hb = (b_int > 0.05f) ? (0.20f + 0.65f * std::cos(elapsed * 20.0f)) : ((npd.double_jumped || npd.is_high_jumping) ? 0.10f : 1.0f);
                add_light(npd.px + 0.2f, npd.py + 0.5f, 1.8f, 9.5f + b_int * 7.5f, hr, hg, hb, (3.2f + b_int * 3.8f) * bp_glow);
                if (b_int > 0.05f) {
                    add_light(npd.px - 2.2f, npd.py + 0.2f, 0.8f, 12.5f, 1.0f, 0.72f, 0.15f, 4.8f * b_int);
                }
                add_light(npd.px + 2.5f, 4.2f, 5.2f, 16.0f, 0.72f, 0.84f, 1.0f, 2.2f);
                float a0 = std::floor(npd.px / 15.0f) * 15.0f;
                for (float ax = a0; ax <= a0 + 45.0f; ax += 15.0f) {
                    add_light(ax, 5.2f, 0.0f, 12.5f, 0.12f, 0.88f, 1.0f, 2.5f * bp_glow);
                }
                if (npd.current_meta().has_boss && npd.boss_hp > 0) {
                    float by = 2.75f + std::sin(elapsed * 2.1f) * 0.72f;
                    add_light(npd.px + 12.6f, by, 0.8f, 14.0f, 1.0f, 0.12f, 0.24f, 4.2f * bp_glow);
                    add_light(npd.px + 11.2f, by + 1.8f, 4.2f, 15.0f, 0.92f, 0.86f, 0.95f, 2.0f);
                }
                for (const auto& o : npd.objects) {
                    if (o.x < npd.px - 6.0f || o.x > npd.px + 34.0f || li >= 36u) continue;
                    if (o.type == NpdObjType::Spike || o.type == NpdObjType::SpikeTop || o.type == NpdObjType::HoverSpike) {
                        add_light(o.x, o.type == NpdObjType::SpikeTop ? 4.3f : 1.1f, 0.6f, 6.0f, 1.0f, 0.08f, 0.22f, 2.0f);
                    } else if (o.type == NpdObjType::Pendulum || o.type == NpdObjType::PatrolDrone || o.type == NpdObjType::Crusher) {
                        add_light(o.x, std::max(o.y, 0.8f), 0.7f, 7.0f, 1.0f, 0.10f, 0.24f, 2.4f);
                    } else if (o.type == NpdObjType::ShieldPickup && !o.flag) {
                        add_light(o.x, o.y, 0.6f, 7.5f, 0.10f, 0.98f, 0.58f, 2.8f);
                    } else if (o.type == NpdObjType::MagnetPickup && !o.flag) {
                        add_light(o.x, o.y, 0.6f, 7.5f, 0.88f, 0.25f, 1.0f, 2.8f);
                    } else if (o.type == NpdObjType::Pad || o.type == NpdObjType::SuperPad || o.type == NpdObjType::Orb) {
                        add_light(o.x, std::max(o.y, 0.7f), 0.6f, 7.5f, 1.0f, 0.80f, 0.12f, 2.6f);
                    } else if (o.type == NpdObjType::Barrier || o.type == NpdObjType::BossNode) {
                        if (!o.flag) add_light(o.x, o.y + 1.5f, 0.6f, 8.0f, 1.0f, 0.42f, 0.06f, 2.8f);
                    }
                }
                ubo.lightCountAndPad[0] = li;
            } else {
                build_full_3d_pbr_scene(theme_id, world, glbs, anim_bank, elapsed, anim_dt, op_v, op_i, fx_v, fx_i, ubo, rip_ubo, cart.meta.dynamic_lights, tilesX, tilesY);
                // Spring-damped 3D side-perspective camera with velocity lead + vertical jump follow + KOF impact zoom-punch & directional kick!
                float tgt_x = 0.0f, tgt_y = 0.0f;
                auto pit = world.entities.find("player");
                if (pit != world.entities.end()) {
                    tgt_x = pit->second.x * 0.62f + world.physics.hero_vx * 0.14f;
                    tgt_y = pit->second.y * 0.35f;
                }
                smooth_cam_x += (tgt_x - smooth_cam_x) * std::min(1.0f, dt * 6.5f);
                smooth_cam_y += (tgt_y - smooth_cam_y) * std::min(1.0f, dt * 6.5f);
                float parry_zoom = world.parry_ring_timer > 0.0f ? (world.parry_ring_timer * 2.6f) : 0.0f;
                float zoom_punch = parry_zoom + world.camera_zoom_punch;

                eye = {smooth_cam_x + world.juice.camera().shake_offset.x + world.camera_kick_x,
                       3.55f + smooth_cam_y + world.juice.camera().shake_offset.y + world.camera_kick_y,
                       11.6f - zoom_punch};
                tgt = {smooth_cam_x + world.camera_kick_x * 0.45f,
                       1.45f + smooth_cam_y * 0.65f + world.camera_kick_y * 0.35f,
                       -1.2f};
                ubo.viewProj = Mat4::mul(proj_3d, Mat4::look_at(eye, tgt, {0, 1, 0}));
            }

            // Dynamic Directional Shadow Map Light-Space Matrix centered on the active arena!
            Vec3f light_eye{smooth_cam_x + 11.5f, 18.0f, 12.0f};
            Vec3f light_tgt{smooth_cam_x, 0.0f, -1.0f};
            ubo.lightViewProj = Mat4::mul(Mat4::ortho_vk(-15.0f, 15.0f, -10.5f, 10.5f, 2.0f, 46.0f),
                                          Mat4::look_at(light_eye, light_tgt, {0, 1, 0}));

            ubo.cameraPosAndTime[0] = eye.x; ubo.cameraPosAndTime[1] = eye.y; ubo.cameraPosAndTime[2] = eye.z; ubo.cameraPosAndTime[3] = elapsed;
            ubo.dirLightDir[3] = pre_rot_code;

            uint32_t op_ic = static_cast<uint32_t>(std::min<size_t>(op_i.size(), 262144u));
            uint32_t fx_ic = static_cast<uint32_t>(std::min<size_t>(fx_i.size(), 65536u));
            if (!op_v.empty()) {
                size_t vc = std::min<size_t>(op_v.size(), 131072u);
                std::memcpy(op_vb[fi].mapped, op_v.data(), vc * sizeof(Vertex3D));
                std::memcpy(op_ib[fi].mapped, op_i.data(), op_ic * sizeof(uint32_t));
            }
            if (!fx_v.empty()) {
                size_t vc = std::min<size_t>(fx_v.size(), 32768u);
                std::memcpy(fx_vb[fi].mapped, fx_v.data(), vc * sizeof(Vertex3D));
                std::memcpy(fx_ib[fi].mapped, fx_i.data(), fx_ic * sizeof(uint32_t));
            }
            std::memcpy(ubo_buf[fi].mapped, &ubo, sizeof(SceneUBO));
            std::memcpy(rip_buf[fi].mapped, &rip_ubo, sizeof(RippleUBO));

            ParticleDrawPush draw_pc{ubo.viewProj, {1, 0, 0, 0}, {0, 1, 0, 0}};
            VkCommandBuffer cmd = cmds[fi];
            vkResetCommandBuffer(cmd, 0);
            VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            vkBeginCommandBuffer(cmd, &bi);
            vkCmdResetQueryPool(cmd, qpools[fi], 0, 2);
            vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, qpools[fi], 0);

            // Compute: 64x64 Tiled Light Culling + 16k Compute Rain/Embers
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe_cull);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl_pbr, 0, 1, &ds_pbr[fi], 0, nullptr);
            vkCmdDispatch(cmd, tilesX, tilesY, 1);

            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe_comp);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl_comp, 0, 1, &ds_ssbo, 0, nullptr);
            ParticlePush pc{};
            pc.gravity_dt[0] = (theme_id == 0) ? -0.6f : 0.0f;
            pc.gravity_dt[1] = (theme_id == 0) ? -6.5f : (theme_id == 1 ? 0.8f : 0.2f);
            pc.gravity_dt[3] = is_paused ? 0.0f : dt;
            pc.bounds_min[0] = -14.0f; pc.bounds_min[1] = -0.5f; pc.bounds_min[2] = -7.0f;
            pc.bounds_max[0] = 14.0f;  pc.bounds_max[1] = 10.5f; pc.bounds_max[2] = 5.5f;
            pc.max_particles = active_parts; pc.time_sec = elapsed; pc.theme_id = theme_id;
            vkCmdPushConstants(cmd, pl_comp, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
            vkCmdDispatch(cmd, (active_parts + 63u) / 64u, 1, 1);

            VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
            mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                 VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                 0, 1, &mb, 0, nullptr, 0, nullptr);

            VkDeviceSize voff = 0;

            // === PASS 1: 2048x2048 REAL-TIME DIRECTIONAL SHADOW MAP ===
            VkRenderPassBeginInfo sh_rpbi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
            sh_rpbi.renderPass = rp_shadow; sh_rpbi.framebuffer = fb_shadow; sh_rpbi.renderArea = {{0, 0}, {kShadowRes, kShadowRes}};
            sh_rpbi.clearValueCount = 1; sh_rpbi.pClearValues = &sh_clear;
            vkCmdBeginRenderPass(cmd, &sh_rpbi, VK_SUBPASS_CONTENTS_INLINE);
            if (op_ic > 0) {
                vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_shadow);
                vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_ubo, 0, 1, &ds_ubo[fi], 0, nullptr);
                vkCmdBindVertexBuffers(cmd, 0, 1, &op_vb[fi].buf, &voff);
                vkCmdBindIndexBuffer(cmd, op_ib[fi].buf, 0, VK_INDEX_TYPE_UINT32);
                vkCmdDrawIndexed(cmd, op_ic, 1, 0, 0, 0);
            }
            vkCmdEndRenderPass(cmd);

            // === PASS 2: 4x MSAA ON-CHIP GMEM PBR + PCF SHADOWS + RIPPLES + VOLUMETRIC LIGHTS ===
            VkRenderPassBeginInfo rpbi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
            rpbi.renderPass = rp_main; rpbi.framebuffer = fbs[img_idx]; rpbi.renderArea = {{0, 0}, extent};
            rpbi.clearValueCount = 3; rpbi.pClearValues = clears;
            vkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

            // 1. Stormy Night Sky + Moon
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_sky);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_ubo, 0, 1, &ds_ubo[fi], 0, nullptr);
            vkCmdDraw(cmd, 3, 1, 0, 0);

            // 2. True 3D Cook-Torrance GGX PBR World + Skinned GLB Characters + Jolt Crates/Barrels/Debris!
            if (op_ic > 0) {
                vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_pbr);
                vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_pbr, 0, 1, &ds_pbr[fi], 0, nullptr);
                vkCmdBindVertexBuffers(cmd, 0, 1, &op_vb[fi].buf, &voff);
                vkCmdBindIndexBuffer(cmd, op_ib[fi].buf, 0, VK_INDEX_TYPE_UINT32);
                vkCmdDrawIndexed(cmd, op_ic, 1, 0, 0, 0);
            }

            // 3. Depth-Tested 3D Volumetric VFX (Alpha-blended procedural fire/ribbons/vapor for NPD, additive for cyberpunk!)
            if (fx_ic > 0) {
                vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, is_npd ? pipe_vol_alpha : pipe_vol);
                vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_ubo, 0, 1, &ds_ubo[fi], 0, nullptr);
                vkCmdBindVertexBuffers(cmd, 0, 1, &fx_vb[fi].buf, &voff);
                vkCmdBindIndexBuffer(cmd, fx_ib[fi].buf, 0, VK_INDEX_TYPE_UINT32);
                vkCmdDrawIndexed(cmd, fx_ic, 1, 0, 0, 0);
            }

            // 4. Depth-Tested 16k Compute Slanted Neon Rain Streaks (disabled in sunny Candy-Toon sky mode!)
            if (!is_npd) {
                vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe_part);
                vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pl_part, 0, 1, &ds_ssbo, 0, nullptr);
                vkCmdPushConstants(cmd, pl_part, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(draw_pc), &draw_pc);
                vkCmdDraw(cmd, 6, active_parts, 0, 0);
            }

            // 5. Official Dear ImGui v1.91.8 Live Vulkan 1.3 12-Engine Telemetry Overlay (toggle via [Select])
            if (imgui_ready && show_imgui) {
                const float disp_w = swapped_wh ? static_cast<float>(extent.height) : static_cast<float>(extent.width);
                const float disp_h = swapped_wh ? static_cast<float>(extent.width) : static_cast<float>(extent.height);
                ImGuiIO& cur_io = ImGui::GetIO();
                cur_io.DisplaySize = ImVec2(disp_w, disp_h);
                cur_io.DeltaTime = std::max(dt, 0.001f);
                ImGui_ImplVulkan_NewFrame();
                ImGui::NewFrame();

                ImGui::SetNextWindowPos(ImVec2(disp_w - 780.0f, 165.0f), ImGuiCond_Always);
                ImGui::SetNextWindowSize(ImVec2(760.0f, 0.0f), ImGuiCond_Always);
                if (ImGui::Begin("ADRENOFORGE // 12-ENGINE TELEMETRY [Select]", nullptr,
                                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse)) {
                    ImGui::TextColored(ImVec4(0.18f, 0.96f, 1.0f, 1.0f), "GPU: %s | %.1f FPS | %.2f ms (4x MSAA GMEM)",
                                       props.deviceName, smooth_fps, smooth_gpu_ms);
                    ImGui::Separator();
                    if (is_npd) {
                        ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.15f, 1.0f),
                                           "STAGE: %s | Act %d/5 | %.0f BPM | %.1f%% | Shards %d/3 | %s",
                                           npd.current_meta().name, npd.current_act(), npd.bpm, npd.progress_pct(),
                                           npd.shards_collected, npd.chase_camera ? "3D CHASE [L1]" : "3D SIDE [L1]");
                    }
                    ImGui::Text("1. Jolt 120Hz CCD  : %.0f us | %u bodies | %u limits | %u CCD",
                                world.physics.jolt_step_us, world.physics.jolt_active_bodies,
                                world.physics.jolt_constraint_count, world.physics.jolt_ccd_bodies);
                    ImGui::Text("2. ozz-animation NEON  : %d+%d joints | %d+%d SIMD clips",
                                glbs.hero_soldier.ozz_joint_count(), glbs.robot_mech.ozz_joint_count(),
                                glbs.hero_soldier.ozz_anim_count(), glbs.robot_mech.ozz_anim_count());
                    ImGui::Text("3. meshoptimizer v0.22 : ACMR %.2f -> %.2f (Adreno Cache)",
                                glbs.hero_soldier.meshopt_acmr_before(), glbs.hero_soldier.meshopt_acmr_after());
                    ImGui::Text("4. ASTC 4x4 PBR + IBL  : 6x512px = %.2f MB (75%% VRAM saved)", astc_bytes / (1024.0 * 1024.0));
                    ImGui::Text("5. VMA v3.2.1 Allocator: %.2f MB across %u GPU allocations", vma_alloc_mb, vma_alloc_cnt);
                    ImGui::Text("6. EnTT v3.14.0 ECS    : %zu active ECS entities", world.ecs_entity_count());
                    ImGui::Text("7. Recast & Detour 1.6 : %d NavMesh polys | %llu queries",
                                world.navmesh.poly_count(), static_cast<unsigned long long>(world.navmesh.queries_executed()));
                    ImGui::Text("8. miniaudio v0.11.21  : %s | %d active stereo voices", audio.backend_name(), audio.active_voice_count());
                    ImGui::Text("9. Luau ARM64-JIT      : %s | %llu script ticks",
                                luau.is_native_codegen_enabled() ? "ACTIVE" : "VM",
                                static_cast<unsigned long long>(luau.ticks_executed()));
                    ImGui::Text("10. cgltf 2.0 + ImGui  : %zu verts / %u tris (2K PCF Shadow)", op_v.size(), op_ic / 3u);
                }
                ImGui::End();
                ImGui::Render();
                ImDrawData* dd = ImGui::GetDrawData();
                prerotate_imgui_draw_data(dd, pre_tf, disp_w, disp_h,
                                          static_cast<float>(extent.width), static_cast<float>(extent.height));
                ImGui_ImplVulkan_RenderDrawData(dd, cmd);
            }

            vkCmdEndRenderPass(cmd);
            vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, qpools[fi], 1);
            vkEndCommandBuffer(cmd);

            VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
            VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
            si.waitSemaphoreCount = 1; si.pWaitSemaphores = &img_avail[fi]; si.pWaitDstStageMask = &wait_stage;
            si.commandBufferCount = 1; si.pCommandBuffers = &cmd;
            si.signalSemaphoreCount = 1; si.pSignalSemaphores = &ren_done[fi];
            vkQueueSubmit(queue, 1, &si, fences[fi]);

            VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
            pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &ren_done[fi];
            pi.swapchainCount = 1; pi.pSwapchains = &swapchain; pi.pImageIndices = &img_idx;
            if (vkQueuePresentKHR(queue, &pi) == VK_ERROR_OUT_OF_DATE_KHR) break;

            int tfps = target_fps.load(std::memory_order_relaxed);
            if (tfps == 60) {
                auto spent = std::chrono::steady_clock::now() - frame_start;
                auto budget = std::chrono::microseconds(16500);
                if (spent < budget) std::this_thread::sleep_for(budget - spent);
            }

            if ((frame_num++ % 2) == 0) {
                if ((frame_num % 16) == 2) {
                    int m = read_sysfs_int("/sys/class/kgsl/kgsl-3d0/clock_mhz");
                    int t = read_sysfs_int("/sys/class/kgsl/kgsl-3d0/temp");
                    if (m > 0) kgsl_mhz = m;
                    if (t > 0) kgsl_temp = static_cast<float>(t) / 1000.0f;

                    VmaTotalStatistics vstats{};
                    vmaCalculateStatistics(vma_alloc, &vstats);
                    vma_alloc_mb = static_cast<double>(vstats.total.statistics.allocationBytes) / (1024.0 * 1024.0);
                    vma_alloc_cnt = vstats.total.statistics.allocationCount;
                }

                if ((frame_num % 120) == 2) {
                    LOGI("ALL-12 [%s | %s]: %.1f FPS | GPU %.2f ms | Jolt %.0f us (%u bodies) | VMA %.1f MB (%u) | EnTT=%zu | Nav=%d | ozz=%d | miniaudio=%s | verts=%zu tris=%u",
                         cart.meta.title.c_str(), world.hud_mode.c_str(), smooth_fps, smooth_gpu_ms,
                         world.physics.jolt_step_us, world.physics.jolt_active_bodies,
                         vma_alloc_mb, vma_alloc_cnt, world.ecs_entity_count(), world.navmesh.poly_count(),
                         glbs.hero_soldier.ozz_joint_count(), audio.backend_name(), op_v.size(), op_ic / 3u);
                }
                std::string eff_mode = is_paused ? "PAUSED" : world.hud_mode;
                std::ostringstream js;
                js << std::fixed << std::setprecision(2)
                   << "{\"title\":\"" << esc_json(cart.meta.title) << "\""
                   << ",\"theme\":" << theme_id
                   << ",\"mode\":\"" << esc_json(eff_mode) << "\""
                   << ",\"gpu\":\"" << esc_json(props.deviceName) << "\""
                   << ",\"tf\":\"" << tf_label << " + V6 12-ENGINE STACK\""
                   << ",\"res\":\"" << extent.width << "x" << extent.height << "\""
                   << ",\"fps\":" << smooth_fps << ",\"target_fps\":" << tfps << ",\"gpu_ms\":" << smooth_gpu_ms
                   << ",\"hp\":" << world.hud_hp << ",\"max_hp\":" << world.hud_max_hp
                   << ",\"energy\":" << world.hud_energy << ",\"max_energy\":" << world.hud_max_energy
                   << ",\"combo\":" << world.hud_combo << ",\"max_combo\":" << world.hud_max_combo
                   << ",\"parries\":" << world.hud_parry_count
                   << ",\"wave\":" << world.hud_wave << ",\"total_waves\":" << world.hud_total_waves
                   << ",\"clear_time\":" << world.hud_clear_time
                   << ",\"boss_name\":\"" << esc_json(world.boss_name) << "\""
                   << ",\"boss_hp\":" << world.boss_hp << ",\"boss_max_hp\":" << world.boss_max_hp
                   << ",\"boss_posture\":" << world.boss_posture << ",\"boss_max_posture\":" << world.boss_max_posture
                   << ",\"boss_phase\":" << world.boss_phase
                   << ",\"beat_phase\":" << npd.current_beat_phase()
                   << ",\"beat_flash\":" << npd.beat_flash_timer
                   << ",\"crystals\":" << npd.crystals_collected
                   << ",\"air_jumps\":" << npd.air_jumps_left
                   << ",\"has_shield\":" << (npd.has_shield ? 1 : 0)
                   << ",\"magnet_sec\":" << npd.magnet_timer
                   << ",\"hearts\":" << npd.hearts
                   << ",\"max_hearts\":" << npd.max_hearts
                   << ",\"kids_mode\":" << (npd.kids_mode ? 1 : 0)
                   << ",\"skin_id\":" << npd.skin_id
                   << ",\"skin_name\":\"" << esc_json(NeonPulseDashEngine::skin_name(npd.skin_id)) << "\""
                   << ",\"stage_name\":\"" << esc_json(npd.current_meta().name) << "\""
                   << ",\"dash_pct\":" << npd.boost_intensity()
                   << ",\"dash_ready\":" << npd.dash_charge_pct()
                   << ",\"speed_kmh\":" << npd.display_speed_kmh()
                   << ",\"boost_flash\":" << npd.boost_flash
                   << ",\"banner\":\"" << esc_json(world.hud_banner_timer > 0.0f ? world.hud_banner : "") << "\""
                   << ",\"reloads\":" << hot_reload_count.load()
                   << ",\"luau\":\"" << (luau.is_native_codegen_enabled() ? "ARM64-JIT" : "VM") << "\"}";
                std::lock_guard<std::mutex> lk(stats_mtx);
                stats_json = js.str();
            }
        }

        audio.stop();
        vkDeviceWaitIdle(dev);
        if (imgui_ready) {
            ImGui_ImplVulkan_Shutdown();
        }
        ImGui::DestroyContext();
        vmaDestroyAllocator(vma_alloc);
        vkDestroySwapchainKHR(dev, swapchain, nullptr);
        vkDestroyDevice(dev, nullptr);
        vkDestroySurfaceKHR(instance, surface, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
};

static ZeroCopyConsoleEngine* g_engine = nullptr;

} // namespace

} // namespace adrenoforge

extern "C" {

JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeStart(
    JNIEnv* env, jobject, jobject surface, jobject asset_mgr
) {
    if (adrenoforge::g_engine) {
        adrenoforge::g_engine->running.store(false);
        if (adrenoforge::g_engine->render_thread.joinable()) adrenoforge::g_engine->render_thread.join();
        if (adrenoforge::g_engine->reload_thread.joinable()) adrenoforge::g_engine->reload_thread.join();
        if (adrenoforge::g_engine->window) ANativeWindow_release(adrenoforge::g_engine->window);
        delete adrenoforge::g_engine;
        adrenoforge::g_engine = nullptr;
    }
    auto* eng = new adrenoforge::ZeroCopyConsoleEngine();
    eng->window = ANativeWindow_fromSurface(env, surface);
    eng->asset_mgr = AAssetManager_fromJava(env, asset_mgr);
    eng->running.store(true);
    adrenoforge::g_engine = eng;
    eng->reload_thread = std::thread([eng]() { eng->hot_reload_server_loop(); });
    eng->render_thread = std::thread([eng]() { eng->run_loop(); });
}

JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeStop(JNIEnv*, jobject) {
    if (!adrenoforge::g_engine) return;
    adrenoforge::g_engine->running.store(false);
    if (adrenoforge::g_engine->render_thread.joinable()) adrenoforge::g_engine->render_thread.join();
    if (adrenoforge::g_engine->reload_thread.joinable()) adrenoforge::g_engine->reload_thread.join();
    if (adrenoforge::g_engine->window) ANativeWindow_release(adrenoforge::g_engine->window);
    delete adrenoforge::g_engine;
    adrenoforge::g_engine = nullptr;
}

JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeStartGame(JNIEnv*, jobject) {
    if (adrenoforge::g_engine) adrenoforge::g_engine->start_game_req.store(true);
}
JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeRestartGame(JNIEnv*, jobject) {
    if (adrenoforge::g_engine) adrenoforge::g_engine->restart_req.store(true);
}
JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeSetPaused(JNIEnv*, jobject, jboolean p) {
    if (adrenoforge::g_engine) adrenoforge::g_engine->paused.store(p == JNI_TRUE);
}
JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeSetTargetFps(JNIEnv*, jobject, jint fps) {
    if (adrenoforge::g_engine) adrenoforge::g_engine->target_fps.store(fps == 60 ? 60 : 120);
}
JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeSetMuted(JNIEnv*, jobject, jboolean m) {
    if (adrenoforge::g_engine) adrenoforge::g_engine->audio.set_muted(m == JNI_TRUE);
}
JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeSwitchCartridge(JNIEnv*, jobject) {
    if (adrenoforge::g_engine) adrenoforge::g_engine->switch_requested.store(true);
}
JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeCycleSkin(JNIEnv*, jobject) {
    if (adrenoforge::g_engine) adrenoforge::g_engine->cycle_skin_req.store(true);
}
JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeToggleKidsMode(JNIEnv*, jobject) {
    if (adrenoforge::g_engine) adrenoforge::g_engine->toggle_kids_req.store(true);
}
JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeNextLevel(JNIEnv*, jobject) {
    if (adrenoforge::g_engine) adrenoforge::g_engine->next_level_req.store(true);
}
JNIEXPORT void JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeSetInput(
    JNIEnv*, jobject, jint buttons_mask, jfloat stick_x, jfloat stick_y
) {
    if (!adrenoforge::g_engine) return;
    uint32_t next_m = static_cast<uint32_t>(buttons_mask);
    uint32_t prev_m = adrenoforge::g_engine->buttons_mask.exchange(next_m, std::memory_order_relaxed);
    uint32_t rising = next_m & (~prev_m);
    if (rising) adrenoforge::g_engine->buttons_latched.fetch_or(rising, std::memory_order_relaxed);
    adrenoforge::g_engine->stick_x.store(stick_x, std::memory_order_relaxed);
    adrenoforge::g_engine->stick_y.store(stick_y, std::memory_order_relaxed);
}
JNIEXPORT jint JNICALL Java_com_adrenoforge_launcher_MainActivity_nativePollHapticsMs(JNIEnv*, jobject) {
    if (!adrenoforge::g_engine) return 0;
    return static_cast<jint>(adrenoforge::g_engine->pending_haptics_ms.exchange(0));
}
JNIEXPORT jstring JNICALL Java_com_adrenoforge_launcher_MainActivity_nativeGetStatsJson(JNIEnv* env, jobject) {
    if (!adrenoforge::g_engine) return env->NewStringUTF("{}");
    std::lock_guard<std::mutex> lk(adrenoforge::g_engine->stats_mtx);
    return env->NewStringUTF(adrenoforge::g_engine->stats_json.c_str());
}

} // extern "C"

#endif
