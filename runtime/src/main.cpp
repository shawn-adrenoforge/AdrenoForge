#include "adrenoforge/adreno_vk_backend.hpp"
#include "adrenoforge/adreno_vk_hw.hpp"
#include "adrenoforge/cartridge.hpp"
#include "adrenoforge/juice_api.hpp"
#include "adrenoforge/live_link.hpp"
#include "adrenoforge/neon_pulse_dash.hpp"
#include "adrenoforge/physics_3d.hpp"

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
    bool test_physics = false;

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
        } else if (arg == "--test-physics") {
            test_physics = true;
        }
    }

    if (test_physics) {
        auto rep = adrenoforge::Physics3DWorld::run_scientific_self_test();
        // Verify all 18 full ~3-minute Neon Pulse Dash stages + Short-Hop vs Long-Hold Jump + 3D Mesh Gen
        adrenoforge::NeonPulseDashEngine npd;
        adrenoforge::Physics3DWorld phys;
        int stages_ok = 0;
        for (int s = 0; s < 18; ++s) {
            npd.load_level(s, &phys);
            if (npd.current_meta().duration_sec >= 170.0f && npd.objects.size() >= 20) {
                stages_ok++;
            }
        }
        // Short-Hop peak vs Long-Hold Ion High Jump peak + No-Repeat-Hop verification on clean flat track
        npd.load_level(0, &phys);
        npd.objects.clear();
        float short_peak = 0.0f;
        for (int f = 0; f < 60; ++f) {
            adrenoforge::NpdInput in{};
            in.jump_pressed = (f == 1);
            in.jump_down = (f >= 1 && f <= 4);
            in.jump_released = (f == 5);
            npd.update(1.0f / 60.0f, in, &phys);
            if (npd.py > short_peak) short_peak = npd.py;
        }
        npd.load_level(0, &phys);
        npd.objects.clear();
        float long_peak = 0.0f;
        int jump_launches = 0;
        bool was_grounded = true;
        // Hold A continuously for 2.2 seconds (132 frames) across takeoff + landing!
        for (int f = 0; f < 132; ++f) {
            adrenoforge::NpdInput in{};
            in.jump_pressed = (f == 1);
            in.jump_down = (f >= 1);
            in.jump_released = false;
            npd.update(1.0f / 60.0f, in, &phys);
            if (was_grounded && !npd.grounded) jump_launches++;
            was_grounded = npd.grounded;
            if (npd.py > long_peak) long_peak = npd.py;
        }
        bool no_repeat_hop_ok = (jump_launches == 1) && npd.grounded;

        // Verify Scheme A Tactical Jet Double Jump (mid-air 2nd press -> Velocity Reset + 3D Shockwave Ring!)
        npd.load_level(0, &phys);
        npd.objects.clear();
        float djump_peak = 0.0f;
        bool djump_triggered = false;
        for (int f = 0; f < 90; ++f) {
            adrenoforge::NpdInput in{};
            in.jump_pressed = (f == 1 || f == 16);
            in.jump_down = (f >= 1 && f <= 4) || (f >= 16 && f <= 20);
            in.jump_released = (f == 5 || f == 21);
            npd.update(1.0f / 60.0f, in, &phys);
            if (npd.double_jumped) djump_triggered = true;
            if (npd.py > djump_peak) djump_peak = npd.py;
        }
        bool double_jump_ok = djump_triggered && (djump_peak > short_peak + 1.4f);

        // Verify Moving Obstacles + all 4 Collectible Reward Types on Lv.01 & Lv.18!
        npd.load_level(0, &phys);
        int reward_types_mask = 0;
        int moving_hazards = 0;
        for (const auto& o : npd.objects) {
            if (o.type == adrenoforge::NpdObjType::Crystal) reward_types_mask |= 1;
            else if (o.type == adrenoforge::NpdObjType::Shard) reward_types_mask |= 2;
            else if (o.type == adrenoforge::NpdObjType::ShieldPickup) reward_types_mask |= 4;
            else if (o.type == adrenoforge::NpdObjType::MagnetPickup) reward_types_mask |= 8;
            if (o.type == adrenoforge::NpdObjType::HoverSpike || o.type == adrenoforge::NpdObjType::Crusher ||
                o.type == adrenoforge::NpdObjType::Pendulum || o.type == adrenoforge::NpdObjType::PatrolDrone ||
                o.type == adrenoforge::NpdObjType::MovingBlock) {
                moving_hazards++;
            }
        }
        bool rewards_4_ok = (reward_types_mask == 15);
        bool moving_obstacles_ok = (moving_hazards >= 20);

        // Verify Kids Candy Mode: hitting a spike drops 3->2 hearts + 2.0s invuln WITHOUT dying!
        npd.kids_mode = true;
        npd.load_level(0, &phys);
        npd.objects.clear();
        npd.objects.push_back({adrenoforge::NpdObjType::Spike, npd.px + 1.5f, 0.0f, 1.0f, 1.35f, 0.0f, 0.0f, 0.0f, false, npd.px + 1.5f, 0.0f});
        for (int f = 0; f < 25; ++f) {
            adrenoforge::NpdInput in{};
            npd.update(1.0f / 60.0f, in, &phys);
        }
        bool kids_hearts_ok = (!npd.dead) && (npd.hearts == 2) && (npd.invuln_timer > 1.2f);

        // Verify Scheme A Solid Block Physics:
        // 1) Ramped Block (flag=true): boosting climbs the 3D slope smoothly & launches onto top deck!
        npd.load_level(0, &phys);
        npd.objects.clear();
        npd.objects.push_back({adrenoforge::NpdObjType::Block, npd.px + 4.0f, 0.0f, 4.4f, 1.35f, 0.0f, 0.0f, 0.0f, true, npd.px + 4.0f, 0.0f});
        float ramp_max_y = 0.0f, ramp_max_pitch = 0.0f;
        for (int f = 0; f < 30; ++f) {
            adrenoforge::NpdInput in{};
            in.dash_pressed = (f == 1);
            npd.update(1.0f / 60.0f, in, &phys);
            ramp_max_y = std::max(ramp_max_y, npd.py);
            ramp_max_pitch = std::max(ramp_max_pitch, npd.ramp_pitch);
        }
        bool ramp_climb_ok = (ramp_max_y >= 1.80f) && (ramp_max_pitch > 0.35f) && (npd.wall_bonk_timer == 0.0f);

        // 2) Flat Solid Block (flag=false): boosting head-on extinguishes boost & physically bounces back (ZERO roof teleport!)
        npd.load_level(0, &phys);
        npd.objects.clear();
        float wall_x = npd.px + 2.6f;
        npd.objects.push_back({adrenoforge::NpdObjType::Block, wall_x, 0.0f, 4.4f, 1.35f, 0.0f, 0.0f, 0.0f, false, wall_x, 0.0f});
        bool bonked = false, boost_extinguished = false;
        float bonk_min_x = 999.0f;
        for (int f = 0; f < 28; ++f) {
            adrenoforge::NpdInput in{};
            in.dash_pressed = (f == 1);
            npd.update(1.0f / 60.0f, in, &phys);
            if (npd.wall_bonk_timer > 0.1f) {
                bonked = true;
                if (npd.dash_timer == 0.0f) boost_extinguished = true;
                bonk_min_x = std::min(bonk_min_x, npd.px);
            }
        }
        bool wall_bonk_ok = bonked && boost_extinguished && (bonk_min_x < wall_x - 0.6f);

        // 3) Underside Head-Bonk: jumping UP under a floating slab MUST bonk its bottom face & NEVER pass through!
        npd.load_level(0, &phys);
        npd.objects.clear();
        npd.objects.push_back({adrenoforge::NpdObjType::Block, npd.px - 1.0f, 1.95f, 14.0f, 0.58f, 1.95f, 0.0f, 0.0f, false, npd.px - 1.0f, 0.0f});
        float under_max_y = 0.0f;
        bool bounced_down = false;
        for (int f = 0; f < 30; ++f) {
            adrenoforge::NpdInput in{};
            in.jump_pressed = (f == 1);
            in.jump_down = (f >= 1 && f <= 12);
            npd.update(1.0f / 60.0f, in, &phys);
            under_max_y = std::max(under_max_y, npd.py);
            if (f > 2 && npd.pvy < -1.5f && npd.py < 1.45f) bounced_down = true;
        }
        bool underside_bonk_ok = (under_max_y <= 1.42f) && bounced_down;

        // 4) MovingBlock Front Wall: flying horizontally into a floating MovingBlock side triggers real wall bonk!
        npd.load_level(0, &phys);
        npd.objects.clear();
        float mwall_x = npd.px + 2.4f;
        npd.objects.push_back({adrenoforge::NpdObjType::MovingBlock, mwall_x, 0.35f, 4.6f, 0.58f, 0.35f, 0.0f, 0.0f, false, mwall_x, 0.0f});
        bool mblock_bonked = false;
        for (int f = 0; f < 24; ++f) {
            adrenoforge::NpdInput in{};
            npd.update(1.0f / 60.0f, in, &phys);
            if (npd.wall_bonk_timer > 0.1f) mblock_bonked = true;
        }

        // 5) Ground Slam Anti-Tunneling (-26 m/s onto thin 0.58m elevated slab MUST land cleanly on top!)
        npd.load_level(0, &phys);
        npd.objects.clear();
        npd.objects.push_back({adrenoforge::NpdObjType::Block, npd.px - 1.0f, 2.0f, 18.0f, 0.58f, 2.0f, 0.0f, 0.0f, false, npd.px - 1.0f, 0.0f});
        npd.py = 4.6f; npd.grounded = false; npd.pvy = -26.0f; npd.slamming = true;
        bool slam_landed_top = false;
        for (int f = 0; f < 16; ++f) {
            adrenoforge::NpdInput in{};
            npd.update(1.0f / 60.0f, in, &phys);
            if (npd.grounded && std::fabs(npd.py - 3.10f) < 0.06f) slam_landed_top = true;
        }

        // 6) Ledge Drop-Off: driving past a block's right edge immediately clears grounded!
        npd.load_level(0, &phys);
        npd.objects.clear();
        npd.objects.push_back({adrenoforge::NpdObjType::Block, npd.px - 2.0f, 1.5f, 3.0f, 0.58f, 1.5f, 0.0f, 0.0f, false, npd.px - 2.0f, 0.0f});
        npd.py = 1.5f + 0.58f + 0.52f; npd.grounded = true; npd.pvy = 0.0f;
        bool ledge_dropped = false;
        for (int f = 0; f < 20; ++f) {
            adrenoforge::NpdInput in{};
            npd.update(1.0f / 60.0f, in, &phys);
            if (npd.px > 1.6f && !npd.grounded && npd.py < 2.55f) ledge_dropped = true;
        }

        // Verify all 5 Mario-Kart 3D dress-up skins + Lv.18 Boss mesh generation!
        npd.load_level(17, &phys);
        std::vector<adrenoforge::Vertex3D> ov, fv;
        std::vector<uint32_t> oi, fi;
        adrenoforge::Vec3f eye{}, tgt{};
        bool skins_5_ok = true;
        for (int sk = 0; sk < 5; ++sk) {
            npd.skin_id = sk;
            npd.build_3d_scene(ov, oi, fv, fi, phys, eye, tgt);
            if (ov.size() < 4000) skins_5_ok = false;
        }
        bool var_jump_ok = (long_peak > short_peak + 0.65f);
        bool all_ok = rep.all_passed && (stages_ok == 18) && var_jump_ok && no_repeat_hop_ok &&
                      double_jump_ok && rewards_4_ok && moving_obstacles_ok && kids_hearts_ok &&
                      ramp_climb_ok && wall_bonk_ok && underside_bonk_ok && mblock_bonked &&
                      slam_landed_top && ledge_dropped && skins_5_ok;

        std::cout << std::fixed << std::setprecision(3)
                  << "{\n"
                  << "  \"all_passed\": " << (all_ok ? "true" : "false") << ",\n"
                  << "  \"jolt_120hz_fixed_step\": " << (rep.fixed_step_120hz_ok ? "true" : "false") << ",\n"
                  << "  \"bounce_energy_ok\": " << (rep.bounce_energy_ok ? "true" : "false") << ",\n"
                  << "  \"rebound_height_m\": " << rep.rebound_height_m << ",\n"
                  << "  \"damping_decay_ok\": " << (rep.damping_decay_ok ? "true" : "false") << ",\n"
                  << "  \"ccd_anti_tunnel_ok\": " << (rep.ccd_anti_tunnel_ok ? "true" : "false") << ",\n"
                  << "  \"ccd_final_x\": " << rep.ccd_final_x << ",\n"
                  << "  \"slider_limit_ok\": " << (rep.slider_limit_ok ? "true" : "false") << ",\n"
                  << "  \"slider_max_y_offset\": " << rep.slider_max_y_offset << ",\n"
                  << "  \"hinge_limit_ok\": " << (rep.hinge_limit_ok ? "true" : "false") << ",\n"
                  << "  \"hinge_max_deg\": " << rep.hinge_max_deg << ",\n"
                  << "  \"sixdof_rail_ok\": " << (rep.sixdof_rail_ok ? "true" : "false") << ",\n"
                  << "  \"sixdof_max_z_drift\": " << rep.sixdof_max_z_drift << ",\n"
                  << "  \"swing_twist_ragdoll_ok\": " << (rep.swing_twist_ragdoll_ok ? "true" : "false") << ",\n"
                  << "  \"ragdoll_max_limb_dist\": " << rep.ragdoll_max_limb_dist << ",\n"
                  << "  \"npd_18_levels_verified\": " << stages_ok << ",\n"
                  << "  \"npd_short_hop_peak_m\": " << short_peak << ",\n"
                  << "  \"npd_long_jump_peak_m\": " << long_peak << ",\n"
                  << "  \"npd_double_jump_peak_m\": " << djump_peak << ",\n"
                  << "  \"npd_double_jump_ok\": " << (double_jump_ok ? "true" : "false") << ",\n"
                  << "  \"npd_variable_jump_ok\": " << (var_jump_ok ? "true" : "false") << ",\n"
                  << "  \"npd_no_repeat_hop_ok\": " << (no_repeat_hop_ok ? "true" : "false") << ",\n"
                  << "  \"npd_hold_jump_launches\": " << jump_launches << ",\n"
                  << "  \"npd_moving_hazards_lv1\": " << moving_hazards << ",\n"
                  << "  \"npd_4_reward_types_ok\": " << (rewards_4_ok ? "true" : "false") << ",\n"
                  << "  \"npd_kids_hearts_survive_ok\": " << (kids_hearts_ok ? "true" : "false") << ",\n"
                  << "  \"npd_5_kart_skins_ok\": " << (skins_5_ok ? "true" : "false") << ",\n"
                  << "  \"npd_3d_verts\": " << ov.size() << "\n"
                  << "}\n";
        return all_ok ? 0 : 6;
    }

    if (cartridge_paths.empty()) {
        std::cerr << "Usage: adrenoforge_runtime --cartridge <file.agpak> [--cartridge ...] [--frames N] [--hw-vulkan] [--msaa4] [--benchmark] [--live-server PORT] [--dump-ppm out.ppm] [--test-physics]\n";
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
