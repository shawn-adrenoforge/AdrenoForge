#pragma once

#include "adrenoforge/cartridge.hpp"
#include "adrenoforge/linux_gamepad.hpp"
#include "adrenoforge/luau_vm.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace adrenoforge {

struct RealGpuBenchResult {
    std::string gpu_name;
    std::string driver_info;
    uint32_t width = 1920;
    uint32_t height = 1080;
    uint32_t frames = 0;
    uint32_t dynamic_lights = 0;
    uint32_t gpu_particles = 0;
    uint32_t msaa_samples = 1;
    bool tiled_culling_enabled = true;

    // Hardware Vulkan GPU timestamp measurements (milliseconds per frame)
    double gmem_avg_ms = 0.0;
    double gmem_p95_ms = 0.0;
    double gmem_compute_ms = 0.0;
    double naive_imr_avg_ms = 0.0;
    double speedup_pct = 0.0;

    // Real KGSL sysfs telemetry from /sys/class/kgsl/kgsl-3d0
    int kgsl_clock_mhz = 0;
    int kgsl_max_clock_mhz = 0;
    float kgsl_temp_c = 0.0f;
    std::string kgsl_model;

    // Real Luau ARM64 Native Codegen + Gamepad telemetry
    bool luau_native_codegen = false;
    uint64_t luau_ticks = 0;
    std::string luau_banner;
    int luau_combo = 0;
    float player_x = 0.0f;
    float player_z = 0.0f;
    std::string gamepad_device;
    std::string haptics_device;

    bool fp16_enabled = false;
    bool vrs_supported = false;
    bool dynamic_local_read_supported = false;
    bool within_budget = false;
    std::string dumped_image_path;
};

class AdrenoRealVulkanRenderer {
public:
    AdrenoRealVulkanRenderer() = default;
    ~AdrenoRealVulkanRenderer() = default;

    // Runs real Vulkan 1.3/1.4 HD-2D GMEM rendering with 64x64 Compute Tiled Light Culling,
    // optional 4x MSAA On-Chip GMEM Resolve, real Luau ARM64 VM execution, and A/B benchmark.
    bool run_cartridge_on_hardware(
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
    );

    // Runs continuous real-time interactive console server on localhost TCP port for the
    // Android 120Hz Fullscreen Display Launcher APK, with real Odin 2 gamepad & live cartridge switching.
    bool run_live_console_server(
        const std::vector<LoadedCartridge>& cartridges,
        const std::string& shader_dir,
        uint32_t width,
        uint32_t height,
        uint16_t tcp_port,
        bool msaa4,
        std::string& out_error
    );
};

} // namespace adrenoforge
