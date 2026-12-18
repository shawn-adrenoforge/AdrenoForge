#pragma once

#include "adrenoforge/juice_api.hpp"
#include "adrenoforge/linux_gamepad.hpp"
#include "adrenoforge/navmesh_3d.hpp"
#include "adrenoforge/physics_3d.hpp"
#include "entt.hpp"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace adrenoforge {

// Official EnTT v3.14.0 (MIT) ECS Components
struct EcsTag {
    std::string id;
};
struct EcsTransform {
    float x = 0.0f, y = 0.0f, z = 0.0f, facing = 1.0f;
};
struct EcsCombat {
    float hp = 100.0f, max_hp = 100.0f, vx = 0.0f, vy = 0.0f, hitstun = 0.0f;
    int action = 0;
};

struct LiveEntity {
    std::string id;
    std::string asset_id;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float hp = 100.0f;
    float max_hp = 100.0f;
    float facing = 1.0f;
    std::string state = "idle";
    int sprite_frame = 0;
    float hit_flash = 0.0f;
    float telegraph = 0.0f;
    float scale = 1.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float hitstun = 0.0f;
    float hit_shake = 0.0f;
    float launch_pitch = 0.0f;
    float knockdown = 0.0f;
    bool ground_bounce = false;
    int combat_action = 0;
    float combat_progress = 0.0f;
    int recoil_type = 0;       // 0 = Gut Jackknife, 1 = Shoryuken Uppercut, 2 = Slam Bounce
    float impact_squash = 1.0f;
    float hitstun_dur = 0.48f;
};

struct ImpactStar3D {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float dir_x = 1.0f, dir_y = 0.0f;
    float age = 0.0f;
    float duration = 0.22f;
    float scale = 1.0f;
    int heavy = 0;
};

struct TransientFlashLight {
    float x, y, z;
    float r, g, b;
    float intensity;
    float remaining_sec;
};

struct HazardBeam {
    float x0, y0;
    float x1, y1;
    float r, g, b;
    float ttl;
};

struct PendingSfx {
    std::string id;
    float volume = 0.8f;
    float pitch = 1.0f;
    float pan = 0.0f;
};

struct LiveGameWorld {
    entt::registry ecs;
    std::unordered_map<std::string, entt::entity> ecs_index;
    std::unordered_map<std::string, LiveEntity> entities;
    std::vector<TransientFlashLight> flash_lights;
    std::vector<HazardBeam> beams;
    std::vector<ImpactStar3D> impact_stars;
    std::vector<PendingSfx> pending_sfx;
    GamepadState gamepad{};
    JuiceSystem juice;
    Physics3DWorld physics;
    NavMesh3D navmesh;
    LinuxGamepadDriver* hw_gamepad = nullptr;

    // HUD & combat telemetry driven directly by Luau scripts
    int hud_hp = 100;
    int hud_max_hp = 100;
    int hud_energy = 1;
    int hud_max_energy = 3;
    int hud_combo = 0;
    int hud_max_combo = 0;
    int hud_parry_count = 0;
    int hud_wave = 1;
    int hud_total_waves = 4;
    float hud_clear_time = 0.0f;
    std::string hud_mode = "PLAYING"; // TITLE, PLAYING, VICTORY, DEFEAT
    std::string hud_banner;
    float hud_banner_timer = 0.0f;

    // Boss bar state
    std::string boss_name;
    float boss_hp = 0.0f;
    float boss_max_hp = 0.0f;
    float boss_posture = 0.0f;
    float boss_max_posture = 100.0f;
    int boss_phase = 1;

    // Real-time combat VFX, KOF Hitstop & Directional Camera Punch
    bool hitstop_active = false;
    float hitstop_clock = 0.0f;
    float parry_ring_timer = 0.0f;
    float parry_ring_x = 0.0f;
    float parry_ring_y = 0.0f;
    float dash_ghost_timer = 0.0f;
    float dash_ghost_x = 0.0f;
    float screen_flash = 0.0f;
    float camera_zoom_punch = 0.0f;
    float camera_kick_x = 0.0f;
    float camera_kick_y = 0.0f;
    std::string active_weather;
    std::string active_bgm;
    int bgm_intensity = 1;

    uint32_t vfx_burst_count = 0;
    uint32_t sfx_trigger_count = 0;
    uint32_t haptics_trigger_count = 0;
    uint32_t last_haptics_ms = 45;

    void reset_for_theme(uint32_t theme_id);
    void sync_ecs();
    size_t ecs_entity_count() const { return ecs_index.size(); }
    void tick_transients(float dt);
};

class LuauScriptEngine {
public:
    LuauScriptEngine() = default;
    ~LuauScriptEngine();

    bool load_and_init(const std::string& luau_source, LiveGameWorld* world, std::string& out_error);
    bool tick_update(float dt, std::string& out_error);
    void shutdown();

    bool is_native_codegen_enabled() const { return native_codegen_active_; }
    uint64_t ticks_executed() const { return ticks_executed_; }

private:
    void* lua_state_ = nullptr; // lua_State*
    LiveGameWorld* world_ = nullptr;
    bool native_codegen_active_ = false;
    uint64_t ticks_executed_ = 0;
};

} // namespace adrenoforge
