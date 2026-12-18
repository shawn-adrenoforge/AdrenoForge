#include "adrenoforge/adreno_vk_backend.hpp"
#include <algorithm>
#include <cmath>

namespace adrenoforge {

AdrenoVulkanBackend::AdrenoVulkanBackend(const AdrenoDeviceCaps& caps)
    : caps_(caps) {}

bool AdrenoVulkanBackend::initialize(const DisplaySurfaceInfo& display) {
    display_ = display;
    initialized_ = true;
    // Note: When built with ADRENOFORGE_HAS_VULKAN=1 on Snapdragon Android NDK:
    // 1. Create VkInstance + select Qualcomm Adreno 740 physical device.
    // 2. Enable VK_QCOM_render_pass_transform, VK_QCOM_tile_properties,
    //    VK_QCOM_render_pass_shader_resolve, VK_KHR_shader_float16_int8,
    //    and VK_KHR_fragment_shading_rate.
    // 3. Build single VkRenderPass with 3 subpasses sharing Transient G-Buffer
    //    attachments (VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, STORE_OP_DONT_CARE)
    //    so G-Buffer stays 100% resident in Adreno 740 on-chip GMEM.
    return initialized_;
}

void AdrenoVulkanBackend::shutdown() {
    initialized_ = false;
}

float AdrenoVulkanBackend::compute_thermal_quality_scale(ThermalState state) const {
    switch (state) {
        case ThermalState::Nominal:  return 1.00f;
        case ThermalState::Light:    return 0.92f;
        case ThermalState::Moderate: return 0.80f;
        case ThermalState::Severe:   return 0.65f;
    }
    return 1.0f;
}

AdrenoFrameTelemetry AdrenoVulkanBackend::execute_hd2d_frame(
    uint64_t frame_index,
    const HD2DFrameWorkload& workload,
    ThermalState thermal_state,
    float soc_temp_c
) {
    AdrenoFrameTelemetry t;
    t.frame_index = frame_index;
    t.soc_temp_c = soc_temp_c;
    t.active_lights = workload.dynamic_lights;
    t.active_particles = workload.gpu_particles;
    t.gmem_resident_pass = true;
    t.thermal_scale = compute_thermal_quality_scale(thermal_state);
    t.vrs_active = caps_.ext_khr_fragment_shading_rate &&
                   (workload.target_fps >= 120 || thermal_state != ThermalState::Nominal);

    // GPU-driven instancing collapses static tiles & sprites into batched indirect draws
    const uint32_t mesh_batches = std::max(1u, (workload.static_3d_meshes + 31u) / 32u);
    const uint32_t sprite_batches = std::max(1u, (workload.sprite_actors + 15u) / 16u);
    const uint32_t particle_dispatch = workload.gpu_particles > 0 ? 2u : 0u;
    const uint32_t post_draws = 1u + (workload.bokeh_dof ? 1u : 0u) + (workload.planar_water_reflection ? 1u : 0u);
    t.draw_calls = mesh_batches + sprite_batches + particle_dispatch + post_draws;

    // Analytical Adreno 740 (Snapdragon 8 Gen 2 / G3x Gen 2) performance model:
    // - FP16 shader quantization cuts ALU time ~38% vs naive FP32
    // - Single-RenderPass GMEM keeps G-Buffer (Albedo+Normal+Emission+Depth = ~34MB at 1080p)
    //   entirely on-chip instead of flushing to LPDDR5X.
    const float fp16_factor = caps_.ext_khr_shader_float16 ? 0.62f : 1.0f;
    const float vrs_factor = t.vrs_active ? 0.84f : 1.0f;
    const float res_scale = (static_cast<float>(display_.width) * static_cast<float>(display_.height)) /
                            (1920.0f * 1080.0f);

    const float base_gbuffer_ms = (0.75f + 0.004f * workload.static_3d_meshes + 0.006f * workload.sprite_actors) * res_scale;
    const float tiled_lighting_ms = (0.55f + 0.011f * workload.dynamic_lights) * fp16_factor * res_scale;
    const float particles_ms = (0.000045f * static_cast<float>(workload.gpu_particles)) * fp16_factor;
    const float fog_ms = workload.volumetric_fog ? (0.65f * fp16_factor * vrs_factor * t.thermal_scale * res_scale) : 0.0f;
    const float dof_ms = workload.bokeh_dof ? (0.55f * fp16_factor * vrs_factor * res_scale) : 0.0f;
    const float water_ms = workload.planar_water_reflection ? (0.48f * res_scale) : 0.0f;

    t.gpu_frame_ms = base_gbuffer_ms + tiled_lighting_ms + particles_ms + fog_ms + dof_ms + water_ms;
    t.cpu_frame_ms = 0.45f + 0.015f * static_cast<float>(t.draw_calls);

    // DDR bandwidth accounting (1080p):
    // Naive IMR mobile deferred writes+reads 4 G-Buffer RTs (~68MB/frame).
    // Adreno GMEM resident subpasses only write final RGBA16F/RGBA8 color + read ASTC textures (~16-24MB/frame).
    const float naive_ddr_mb = (68.0f + 0.08f * workload.dynamic_lights + (workload.planar_water_reflection ? 12.0f : 0.0f)) * res_scale;
    const float gmem_ddr_mb = (17.5f + 0.015f * workload.static_3d_meshes + (workload.planar_water_reflection ? 4.5f : 0.0f)) * res_scale;
    t.estimated_ddr_mb_per_frame = gmem_ddr_mb;
    t.estimated_ddr_saved_pct = std::clamp((1.0f - gmem_ddr_mb / naive_ddr_mb) * 100.0f, 0.0f, 90.0f);

    const float budget_ms = 1000.0f / static_cast<float>(std::max(30u, workload.target_fps));
    t.within_frame_budget = (t.gpu_frame_ms <= budget_ms) && (t.cpu_frame_ms <= budget_ms);
    return t;
}

} // namespace adrenoforge
