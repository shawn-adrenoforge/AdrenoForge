#pragma once

#include "adrenoforge/pal.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace adrenoforge {

// Hardware profile baseline: Qualcomm Snapdragon 8 Gen 2 / G3x Gen 2 (Adreno 740)
struct AdrenoDeviceCaps {
    std::string gpu_name = "Qualcomm Adreno 740 (Snapdragon 8 Gen 2 / G3x Gen 2)";
    uint32_t gmem_size_kb = 4096;          // On-chip high-bandwidth GMEM
    uint32_t tile_width = 64;              // Aligned via VK_QCOM_tile_properties
    uint32_t tile_height = 64;
    bool ext_qcom_render_pass_transform = true;
    bool ext_qcom_tile_properties = true;
    bool ext_qcom_render_pass_shader_resolve = true;
    bool ext_khr_shader_float16 = true;    // 2x FP16 ALU throughput & half register pressure
    bool ext_khr_fragment_shading_rate = true; // VRS for thermal-aware background fog/DoF scaling
    bool astc_ldr_supported = true;
};

enum class RenderSubpass : uint8_t {
    GBufferGeometryAndSprites = 0, // Writes Transient G-Buffer (Albedo/Normal+Roughness/Emission/Depth) in GMEM
    DeferredTiledLighting = 1,     // subpassLoad() from GMEM: zero DDR read bandwidth for up to 128 dynamic lights
    TranslucentFogAndBloom = 2     // On-tile volumetric fog composite + bloom threshold before single final store
};

struct HD2DFrameWorkload {
    uint32_t static_3d_meshes = 0;
    uint32_t sprite_actors = 0;
    uint32_t dynamic_lights = 0;
    uint32_t gpu_particles = 0;
    bool volumetric_fog = true;
    bool bokeh_dof = true;
    bool planar_water_reflection = false;
    uint32_t target_fps = 60;
};

struct AdrenoFrameTelemetry {
    uint64_t frame_index = 0;
    float gpu_frame_ms = 0.0f;
    float cpu_frame_ms = 0.0f;
    float estimated_ddr_mb_per_frame = 0.0f;
    float estimated_ddr_saved_pct = 0.0f;
    uint32_t draw_calls = 0;
    uint32_t active_lights = 0;
    uint32_t active_particles = 0;
    bool gmem_resident_pass = true;
    bool vrs_active = false;
    float thermal_scale = 1.0f;
    float soc_temp_c = 38.5f;
    bool within_frame_budget = true;
};

class AdrenoVulkanBackend {
public:
    explicit AdrenoVulkanBackend(const AdrenoDeviceCaps& caps = {});

    bool initialize(const DisplaySurfaceInfo& display);
    void shutdown();

    // Evaluates thermal headroom and adjusts VRS / fog raymarch density before SoC throttles.
    float compute_thermal_quality_scale(ThermalState state) const;

    // Executes (or host-simulates when ADRENOFORGE_HAS_VULKAN is not enabled) one HD-2D GMEM frame.
    AdrenoFrameTelemetry execute_hd2d_frame(
        uint64_t frame_index,
        const HD2DFrameWorkload& workload,
        ThermalState thermal_state,
        float soc_temp_c
    );

    const AdrenoDeviceCaps& caps() const { return caps_; }
    const DisplaySurfaceInfo& display() const { return display_; }

private:
    AdrenoDeviceCaps caps_;
    DisplaySurfaceInfo display_;
    bool initialized_ = false;
};

} // namespace adrenoforge
