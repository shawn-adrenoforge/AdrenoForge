#include "adrenoforge/adreno_vk_backend.hpp"
#include "adrenoforge/adreno_vk_hw.hpp"
#include "adrenoforge/cartridge.hpp"
#include "adrenoforge/juice_api.hpp"
#include "adrenoforge/live_link.hpp"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    std::vector<std::string> cartridge_paths;
    std::string shader_dir = "build/shaders";
    std::string dump_ppm;
    uint32_t frames = 60;
    uint32_t width = 1920;
    uint32_t height = 1080;
    uint16_t live_port = 0;
    bool trigger_combat_test = false;
    bool hw_vulkan = false;
    bool run_ab_bench = false;
    bool msaa4 = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--cartridge" && i + 1 < argc) {
            cartridge_paths.push_back(argv[++i]);
        } else if (arg == "--frames" && i + 1 < argc) {
            frames = static_cast<uint32_t>(std::atoi(argv[++i]));
        } else if (arg == "--width" && i + 1 < argc) {
            width = static_cast<uint32_t>(std::atoi(argv[++i]));
        } else if (arg == "--height" && i + 1 < argc) {
            height = static_cast<uint32_t>(std::atoi(argv[++i]));
        } else if (arg == "--shader-dir" && i + 1 < argc) {
            shader_dir = argv[++i];
        } else if (arg == "--dump-ppm" && i + 1 < argc) {
            dump_ppm = argv[++i];
        } else if (arg == "--live-server" && i + 1 < argc) {
            live_port = static_cast<uint16_t>(std::atoi(argv[++i]));
            hw_vulkan = true;
        } else if (arg == "--simulate-combat") {
            trigger_combat_test = true;
        } else if (arg == "--hw-vulkan") {
            hw_vulkan = true;
        } else if (arg == "--msaa4") {
            msaa4 = true;
        } else if (arg == "--benchmark") {
            hw_vulkan = true;
            run_ab_bench = true;
        }
    }

    if (cartridge_paths.empty()) {
        std::cerr << "Usage: adrenoforge_runtime --cartridge <file.agpak> [--cartridge ...] [--frames N] [--hw-vulkan] [--msaa4] [--benchmark] [--live-server PORT] [--dump-ppm out.ppm]\n";
        return 2;
    }

    std::vector<adrenoforge::LoadedCartridge> carts;
    std::string err;
    for (const auto& p : cartridge_paths) {
        adrenoforge::LoadedCartridge c;
        if (!adrenoforge::CartridgeLoader::load_from_file(p, c, err)) {
            std::cerr << "ERROR: " << err << "\n";
            return 1;
        }
        carts.push_back(std::move(c));
    }

    if (live_port > 0) {
        adrenoforge::AdrenoRealVulkanRenderer hw;
        if (!hw.run_live_console_server(carts, shader_dir, width, height, live_port, msaa4, err)) {
            std::cerr << "LIVE_SERVER_ERROR: " << err << "\n";
            return 5;
        }
        return 0;
    }

    const auto& cart = carts[0];

    if (hw_vulkan) {
        adrenoforge::AdrenoRealVulkanRenderer hw;
        adrenoforge::RealGpuBenchResult res;
        if (!hw.run_cartridge_on_hardware(cart, shader_dir, width, height, frames, msaa4, run_ab_bench, dump_ppm, res, err)) {
            std::cerr << "VULKAN_ERROR: " << err << "\n";
            return 4;
        }
        std::cout << std::fixed << std::setprecision(3)
                  << "{\n"
                  << "  \"mode\": \"real_adreno_vulkan_hardware\",\n"
                  << "  \"cartridge_id\": \"" << cart.meta.id << "\",\n"
                  << "  \"title\": \"" << cart.meta.title << "\",\n"
                  << "  \"gpu_name\": \"" << res.gpu_name << "\",\n"
                  << "  \"driver_info\": \"" << res.driver_info << "\",\n"
                  << "  \"resolution\": \"" << res.width << "x" << res.height << "\",\n"
                  << "  \"msaa_samples\": " << res.msaa_samples << ",\n"
                  << "  \"tiled_light_culling\": " << (res.tiled_culling_enabled ? "true" : "false") << ",\n"
                  << "  \"frames_measured\": " << res.frames << ",\n"
                  << "  \"target_fps\": " << cart.meta.target_fps << ",\n"
                  << "  \"dynamic_lights\": " << res.dynamic_lights << ",\n"
                  << "  \"gpu_particles\": " << res.gpu_particles << ",\n"
                  << "  \"luau_runtime\": {\n"
                  << "    \"arm64_native_codegen\": " << (res.luau_native_codegen ? "true" : "false") << ",\n"
                  << "    \"ticks_executed\": " << res.luau_ticks << ",\n"
                  << "    \"hud_banner\": \"" << res.luau_banner << "\",\n"
                  << "    \"hud_combo\": " << res.luau_combo << ",\n"
                  << "    \"player_pos\": [" << res.player_x << ", " << res.player_z << "]\n"
                  << "  },\n"
                  << "  \"hardware_io\": {\n"
                  << "    \"gamepad\": \"" << res.gamepad_device << "\",\n"
                  << "    \"haptics\": \"" << res.haptics_device << "\"\n"
                  << "  },\n"
                  << "  \"gpu_timestamps_ms\": {\n"
                  << "    \"gmem_single_pass_avg_ms\": " << res.gmem_avg_ms << ",\n"
                  << "    \"gmem_single_pass_p95_ms\": " << res.gmem_p95_ms << ",\n"
                  << "    \"compute_cull_and_particles_ms\": " << res.gmem_compute_ms << ",\n"
                  << "    \"naive_imr_multipass_avg_ms\": " << res.naive_imr_avg_ms << ",\n"
                  << "    \"gmem_speedup_pct\": " << res.speedup_pct << ",\n"
                  << "    \"effective_fps\": " << (res.gmem_avg_ms > 0.0 ? 1000.0 / res.gmem_avg_ms : 0.0) << "\n"
                  << "  },\n"
                  << "  \"kgsl_sysfs\": {\n"
                  << "    \"gpu_model\": \"" << res.kgsl_model << "\",\n"
                  << "    \"clock_mhz\": " << res.kgsl_clock_mhz << ",\n"
                  << "    \"max_clock_mhz\": " << res.kgsl_max_clock_mhz << ",\n"
                  << "    \"temp_c\": " << res.kgsl_temp_c << "\n"
                  << "  },\n"
                  << "  \"within_frame_budget\": " << (res.within_budget ? "true" : "false") << ",\n"
                  << "  \"dumped_ppm\": \"" << res.dumped_image_path << "\"\n"
                  << "}\n";
        return 0;
    }

    adrenoforge::AdrenoVulkanBackend backend;
    adrenoforge::DisplaySurfaceInfo display{width, height, cart.meta.target_fps, 0};
    backend.initialize(display);

    adrenoforge::HD2DFrameWorkload workload;
    workload.static_3d_meshes = cart.meta.static_meshes;
    workload.sprite_actors = cart.meta.sprite_actors;
    workload.dynamic_lights = cart.meta.dynamic_lights;
    workload.gpu_particles = cart.meta.gpu_particles;
    workload.volumetric_fog = cart.meta.volumetric_fog;
    workload.bokeh_dof = cart.meta.bokeh_dof;
    workload.planar_water_reflection = cart.meta.planar_water;
    workload.target_fps = cart.meta.target_fps;

    adrenoforge::JuiceSystem juice;
    juice.set_camera_target(12.0f, 4.5f);
    const float raw_dt = 1.0f / static_cast<float>(cart.meta.target_fps > 0 ? cart.meta.target_fps : 60);
    adrenoforge::AdrenoFrameTelemetry last_telemetry;

    for (uint32_t f = 0; f < frames; ++f) {
        if (trigger_combat_test && f == 10) {
            juice.buffer_action("heavy_slash", 0.15f);
            if (juice.consume_buffered_action("heavy_slash")) {
                juice.trigger_hitstop(0.06f);
                juice.trigger_camera_shake(0.35f, 10.0f);
            }
        }
        juice.update(raw_dt);
        last_telemetry = backend.execute_hd2d_frame(f, workload, adrenoforge::ThermalState::Nominal, 39.2f);
    }

    std::cout << adrenoforge::LiveLinkTelemetry::serialize_frame_report(cart, last_telemetry, juice, frames) << "\n";
    backend.shutdown();
    return last_telemetry.within_frame_budget ? 0 : 3;
}
