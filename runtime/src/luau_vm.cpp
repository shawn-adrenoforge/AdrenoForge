#include "adrenoforge/luau_vm.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace adrenoforge {

void LiveGameWorld::reset_for_theme(uint32_t theme_id) {
    ecs.clear();
    ecs_index.clear();
    entities.clear();
    flash_lights.clear();
    beams.clear();
    impact_stars.clear();
    pending_sfx.clear();
    hud_hp = 100;
    hud_max_hp = 100;
    hud_energy = 1;
    hud_max_energy = 3;
    hud_combo = 0;
    hud_max_combo = 0;
    hud_parry_count = 0;
    hud_wave = 1;
    hud_total_waves = 4;
    hud_clear_time = 0.0f;
    hud_mode = "PLAYING";
    hud_banner.clear();
    hud_banner_timer = 0.0f;
    boss_name.clear();
    boss_hp = 0.0f;
    boss_max_hp = 0.0f;
    boss_posture = 0.0f;
    boss_max_posture = 100.0f;
    boss_phase = 1;
    parry_ring_timer = 0.0f;
    dash_ghost_timer = 0.0f;
    screen_flash = 0.0f;
    camera_zoom_punch = 0.0f;
    camera_kick_x = 0.0f;
    camera_kick_y = 0.0f;
    bgm_intensity = 1;
    vfx_burst_count = 0;
    sfx_trigger_count = 0;
    haptics_trigger_count = 0;
    last_haptics_ms = 45;

    if (!navmesh.ready()) {
        navmesh.build_harbor_navmesh();
    }

    if (theme_id == 0) {
        physics.reset_harbor_props();
        entities["player"]     = {"player",     "sprite_blade_runner",  -2.4f, 0.0f,  0.2f, 100.0f, 100.0f,  1.0f, "idle", 0, 0.0f, 0.0f, 1.0f, 0.0f};
        entities["enforcer_1"] = {"enforcer_1", "sprite_mech_enforcer",  3.2f, 0.0f,  0.2f, 120.0f, 120.0f, -1.0f, "patrol", 1, 0.0f, 0.0f, 1.0f, 0.0f};
    } else if (theme_id == 1) {
        entities["player"]      = {"player",      "sprite_ember_knight",     -3.0f, 0.0f,  0.8f, 120.0f, 120.0f,  1.0f, "idle", 0, 0.0f, 0.0f, 1.0f, 0.0f};
        entities["boss_warden"] = {"boss_warden", "sprite_bone_warden_boss",  3.2f, 0.36f, -0.4f, 400.0f, 400.0f, -1.0f, "idle", 3, 0.0f, 0.0f, 1.0f, 0.0f};
    } else {
        entities["player"]       = {"player",       "sprite_spirit_swordsman", -2.6f, 0.0f, 0.7f, 100.0f, 100.0f,  1.0f, "idle", 0, 0.0f, 0.0f, 1.0f, 0.0f};
        entities["phantom_boss"] = {"phantom_boss", "sprite_nine_tail_phantom", 3.0f, 0.2f, 0.2f, 350.0f, 350.0f, -1.0f, "idle", 3, 0.0f, 0.0f, 1.0f, 0.0f};
    }
    sync_ecs();
}

void LiveGameWorld::sync_ecs() {
    // Destroy removed entities from EnTT registry
    for (auto it = ecs_index.begin(); it != ecs_index.end(); ) {
        if (entities.find(it->first) == entities.end()) {
            if (ecs.valid(it->second)) ecs.destroy(it->second);
            it = ecs_index.erase(it);
        } else {
            ++it;
        }
    }
    // Upsert live entity components into EnTT cache-contiguous pools
    for (const auto& [id, ent] : entities) {
        auto it = ecs_index.find(id);
        entt::entity e = (it != ecs_index.end() && ecs.valid(it->second)) ? it->second : ecs.create();
        if (it == ecs_index.end()) {
            ecs_index[id] = e;
            ecs.emplace<EcsTag>(e, EcsTag{id});
            ecs.emplace<EcsTransform>(e, EcsTransform{ent.x, ent.y, ent.z, ent.facing});
            ecs.emplace<EcsCombat>(e, EcsCombat{ent.hp, ent.max_hp, ent.vx, ent.vy, ent.hitstun, ent.combat_action});
        } else {
            auto& tr = ecs.get<EcsTransform>(e);
            tr.x = ent.x; tr.y = ent.y; tr.z = ent.z; tr.facing = ent.facing;
            auto& cb = ecs.get<EcsCombat>(e);
            cb.hp = ent.hp; cb.max_hp = ent.max_hp; cb.vx = ent.vx; cb.vy = ent.vy;
            cb.hitstun = ent.hitstun; cb.action = ent.combat_action;
        }
    }
}

void LiveGameWorld::tick_transients(float dt) {
    static float cloth_t = 0.0f;
    cloth_t += dt;
    if (hud_banner_timer > 0.0f) hud_banner_timer = std::max(0.0f, hud_banner_timer - dt);
    if (parry_ring_timer > 0.0f) parry_ring_timer = std::max(0.0f, parry_ring_timer - dt);
    if (dash_ghost_timer > 0.0f) dash_ghost_timer = std::max(0.0f, dash_ghost_timer - dt);
    if (screen_flash > 0.0f)     screen_flash     = std::max(0.0f, screen_flash - dt * 2.5f);

    // Smooth elastic spring decay for directional impact camera kick & micro zoom-punch
    float cam_decay = std::exp(-11.5f * dt);
    camera_zoom_punch *= cam_decay;
    camera_kick_x *= cam_decay;
    camera_kick_y *= cam_decay;
    if (std::fabs(camera_zoom_punch) < 0.004f) camera_zoom_punch = 0.0f;
    if (std::fabs(camera_kick_x) < 0.004f) camera_kick_x = 0.0f;
    if (std::fabs(camera_kick_y) < 0.004f) camera_kick_y = 0.0f;

    // Step Jolt Physics rigid bodies, ragdolls, debris, and water ripples
    physics.step(dt);
    sync_ecs();

    // Real KOF Character Hit-Stun, Air Launch Juggle, Ground Bounce & Crate Collision Physics!
    for (auto& [id, ent] : entities) {
        if (ent.hit_flash > 0.0f) ent.hit_flash = std::max(0.0f, ent.hit_flash - dt * 5.0f);
        if (ent.hit_shake > 0.0f) ent.hit_shake = std::max(0.0f, ent.hit_shake - dt * 4.5f);
        if (ent.hitstun > 0.0f)   ent.hitstun   = std::max(0.0f, ent.hitstun - dt);
        if (ent.knockdown > 0.0f) ent.knockdown = std::max(0.0f, ent.knockdown - dt);
        ent.impact_squash += (1.0f - ent.impact_squash) * std::min(1.0f, dt * 13.5f);

        if (id == "player") continue;
        if (ent.asset_id.find("pickup") != std::string::npos) continue;

        bool is_drone = (ent.sprite_frame == 0);
        // Horizontal momentum + wall bounce + crashing through Jolt wooden crates & fuel barrels!
        if (std::fabs(ent.vx) > 0.05f) {
            float next_x = ent.x + ent.vx * dt;
            if (next_x < -9.2f || next_x > 9.2f) {
                ent.x = std::clamp(next_x, -9.2f, 9.2f);
                // Wall bounce!
                if (std::fabs(ent.vx) > 6.0f) {
                    ent.vx = -ent.vx * 0.45f;
                    ent.impact_squash = 0.76f;
                    physics.spawn_hit_sparks(ent.x, ent.y + 1.2f, ent.z, ent.vx >= 0 ? 1.0f : -1.0f, true);
                    if (impact_stars.size() < 16) {
                        impact_stars.push_back({ent.x, ent.y + 1.2f, ent.z + 0.30f, ent.vx >= 0 ? 1.0f : -1.0f, 0.0f, 0.0f, 0.24f, 1.15f, 1});
                    }
                    juice.trigger_camera_shake(0.28f, 12.0f);
                } else {
                    ent.vx = 0.0f;
                }
            } else {
                ent.x = next_x;
            }
            if (std::fabs(ent.vx) > 3.5f) {
                physics.push_props_near(ent.x, ent.y, ent.z, ent.vx * 1.45f, 1.35f);
            }
            float drag = (ent.y > 0.08f && !is_drone) ? 1.8f : 7.5f;
            ent.vx *= std::max(0.0f, 1.0f - drag * dt);
        }

        // Vertical Launch / Juggle / Ground Bounce Physics for Grounded Humanoids & Boss!
        if (!is_drone) {
            if (ent.y > 0.01f || ent.vy > 0.01f || ent.vy < -0.01f) {
                ent.vy += -25.5f * dt;
                ent.y += ent.vy * dt;
                // Smooth backward air tumble pitch while juggled!
                float target_pitch = std::clamp(-ent.vy * 0.14f - 0.65f, -1.55f, 0.35f);
                ent.launch_pitch += (target_pitch - ent.launch_pitch) * std::min(1.0f, dt * 11.0f);

                if (ent.y <= 0.0f) {
                    ent.y = 0.0f;
                    if (ent.ground_bounce && ent.vy < -5.5f) {
                        // KOF GROUND BOUNCE! Enemy slams concrete, bounces up with seismic shockwave, starburst & sparks!
                        ent.ground_bounce = false;
                        ent.vy = 7.2f;
                        ent.vx *= 0.65f;
                        ent.knockdown = 0.65f;
                        ent.recoil_type = 2;
                        ent.hitstun = std::max(ent.hitstun, 0.80f);
                        ent.hitstun_dur = std::max(ent.hitstun_dur, 0.80f);
                        ent.impact_squash = 0.64f;
                        camera_kick_y = -0.42f;
                        camera_zoom_punch = std::max(camera_zoom_punch, 0.78f);
                        physics.spawn_ripple(ent.x, ent.z, 1.85f);
                        physics.spawn_hit_sparks(ent.x, 0.18f, ent.z, ent.vx >= 0 ? 1.0f : -1.0f, true);
                        if (impact_stars.size() < 16) {
                            impact_stars.push_back({ent.x, 0.24f, ent.z + 0.32f, 0.0f, 1.0f, 0.0f, 0.28f, 1.50f, 1});
                        }
                        juice.trigger_camera_shake(0.42f, 11.0f);
                        pending_sfx.push_back({"sfx_ground_slam", 1.0f, 0.85f});
                    } else {
                        if (ent.vy < -3.5f) {
                            physics.spawn_ripple(ent.x, ent.z, 1.15f);
                            ent.knockdown = std::max(ent.knockdown, 0.42f);
                            ent.impact_squash = 0.78f;
                        }
                        ent.vy = 0.0f;
                    }
                }
            } else {
                // Knocked down flat on concrete -> smoothly rises back up to fighting stance!
                float target_pitch = (ent.knockdown > 0.05f) ? -1.42f : 0.0f;
                ent.launch_pitch += (target_pitch - ent.launch_pitch) * std::min(1.0f, dt * 10.0f);
            }
        }
    }

    // Physical Hero-Enemy Body Pushbox (prevents walking straight through enemies like ghosts unless Dashing or Airborne!)
    auto pit = entities.find("player");
    if (pit != entities.end()) {
        auto& p = pit->second;
        bool can_pass = (p.combat_action == 7 || p.combat_action == 5) || (p.y > 1.25f);
        if (!can_pass) {
            for (auto& [id, ent] : entities) {
                if (id == "player" || ent.asset_id.find("pickup") != std::string::npos) continue;
                if (ent.sprite_frame == 0 || ent.y > 1.25f) continue; // ignore flying drones or juggled airborne foes
                float min_sep = (ent.sprite_frame == 3) ? 1.55f : 1.18f;
                float dx = p.x - ent.x;
                float adx = std::fabs(dx);
                if (adx < min_sep) {
                    float sign = (dx >= 0.0f) ? 1.0f : -1.0f;
                    float overlap = min_sep - adx;
                    p.x = std::clamp(p.x + sign * overlap * 0.65f, -9.4f, 9.4f);
                    ent.x = std::clamp(ent.x - sign * overlap * 0.35f, -9.2f, 9.2f);
                }
            }
        }
        physics.hero_scarf.update({p.x - p.facing * 0.14f, p.y + 1.65f * physics.hero_squash, p.z}, p.facing, cloth_t, dt);
    }

    auto bit = entities.find("e3");
    if (bit != entities.end()) {
        const auto& b = bit->second;
        physics.boss_cape.update({b.x - b.facing * 0.35f, b.y + 2.55f, b.z}, b.facing, cloth_t, dt);
    }

    for (auto it = flash_lights.begin(); it != flash_lights.end(); ) {
        it->remaining_sec -= dt;
        if (it->remaining_sec <= 0.0f) it = flash_lights.erase(it);
        else ++it;
    }
    for (auto it = beams.begin(); it != beams.end(); ) {
        it->ttl -= dt;
        if (it->ttl <= 0.0f) it = beams.erase(it);
        else ++it;
    }
    for (auto it = impact_stars.begin(); it != impact_stars.end(); ) {
        it->age += dt;
        if (it->age >= it->duration) it = impact_stars.erase(it);
        else ++it;
    }
}

} // namespace adrenoforge

#ifndef ADRENOFORGE_HAS_LUAU

namespace adrenoforge {
LuauScriptEngine::~LuauScriptEngine() { shutdown(); }
bool LuauScriptEngine::load_and_init(const std::string&, LiveGameWorld* world, std::string&) {
    world_ = world;
    return true;
}
bool LuauScriptEngine::tick_update(float dt, std::string&) {
    if (world_) world_->tick_transients(dt);
    ++ticks_executed_;
    return true;
}
void LuauScriptEngine::shutdown() { lua_state_ = nullptr; }
} // namespace adrenoforge

#else

#include "lua.h"
#include "lualib.h"
#include "Luau/Compiler.h"
#include "Luau/CodeGen.h"

namespace adrenoforge {

namespace {

LiveGameWorld* get_world(lua_State* L) {
    lua_getfield(L, LUA_REGISTRYINDEX, "__af_world");
    auto* w = static_cast<LiveGameWorld*>(lua_touserdata(L, -1));
    lua_pop(L, 1);
    return w;
}

Button parse_button(const char* s) {
    if (!s) return Button::Count;
    if (std::strcmp(s, "A") == 0) return Button::A;
    if (std::strcmp(s, "B") == 0) return Button::B;
    if (std::strcmp(s, "X") == 0) return Button::X;
    if (std::strcmp(s, "Y") == 0) return Button::Y;
    if (std::strcmp(s, "L1") == 0) return Button::L1;
    if (std::strcmp(s, "R1") == 0) return Button::R1;
    if (std::strcmp(s, "L2") == 0) return Button::L2;
    if (std::strcmp(s, "R2") == 0) return Button::R2;
    if (std::strcmp(s, "Start") == 0) return Button::Start;
    if (std::strcmp(s, "Select") == 0) return Button::Select;
    return Button::Count;
}

void push_entity(lua_State* L, const LiveEntity& e) {
    lua_newtable(L);
    lua_pushstring(L, e.id.c_str()); lua_setfield(L, -2, "id");
    lua_pushnumber(L, e.x);          lua_setfield(L, -2, "x");
    lua_pushnumber(L, e.y);          lua_setfield(L, -2, "y");
    lua_pushnumber(L, e.z);          lua_setfield(L, -2, "z");
    lua_pushnumber(L, e.hp);         lua_setfield(L, -2, "hp");
    lua_pushnumber(L, e.max_hp);     lua_setfield(L, -2, "maxHp");
    lua_pushnumber(L, e.facing);     lua_setfield(L, -2, "facing");
    lua_pushstring(L, e.state.c_str()); lua_setfield(L, -2, "state");
}

// --- world.* ---
int l_world_spawnSprite(lua_State* L) {
    auto* w = get_world(L);
    const char* id = luaL_checkstring(L, 1);
    const char* asset = luaL_checkstring(L, 2);
    float x = static_cast<float>(luaL_checknumber(L, 3));
    float y = static_cast<float>(luaL_checknumber(L, 4));
    float z = static_cast<float>(luaL_checknumber(L, 5));
    LiveEntity e{id, asset, x, y, z, 100.0f, 100.0f, 1.0f, "idle", 0, 0.0f, 0.0f, 1.0f};
    w->entities[id] = e;
    push_entity(L, e);
    return 1;
}
int l_world_removeEntity(lua_State* L) {
    get_world(L)->entities.erase(luaL_checkstring(L, 1));
    return 0;
}
int l_world_clearEntities(lua_State* L) {
    auto* w = get_world(L);
    w->entities.clear();
    w->physics.reset_harbor_props();
    return 0;
}
int l_world_findEntity(lua_State* L) {
    auto* w = get_world(L);
    const char* id = luaL_checkstring(L, 1);
    auto it = w->entities.find(id);
    if (it == w->entities.end()) { lua_pushnil(L); return 1; }
    push_entity(L, it->second);
    return 1;
}
int l_world_moveEntity(lua_State* L) {
    auto* w = get_world(L);
    const char* id = luaL_checkstring(L, 1);
    float dx = static_cast<float>(luaL_checknumber(L, 2));
    float dy = static_cast<float>(luaL_checknumber(L, 3));
    float dz = static_cast<float>(luaL_checknumber(L, 4));
    auto it = w->entities.find(id);
    if (it != w->entities.end()) {
        it->second.x = std::clamp(it->second.x + dx, -8.8f, 8.8f);
        it->second.y = std::clamp(it->second.y + dy, 0.0f, 5.0f);
        it->second.z = std::clamp(it->second.z + dz, -3.0f, 3.0f);
        if (std::fabs(dx) > 0.001f) it->second.facing = (dx > 0.0f) ? 1.0f : -1.0f;
    }
    return 0;
}
int l_world_setEntityPos(lua_State* L) {
    auto* w = get_world(L);
    const char* id = luaL_checkstring(L, 1);
    auto it = w->entities.find(id);
    if (it != w->entities.end()) {
        it->second.x = std::clamp(static_cast<float>(luaL_checknumber(L, 2)), -9.2f, 9.2f);
        it->second.y = static_cast<float>(luaL_checknumber(L, 3));
        it->second.z = static_cast<float>(luaL_checknumber(L, 4));
    }
    return 0;
}
int l_world_setEntityFacing(lua_State* L) {
    auto* w = get_world(L);
    auto it = w->entities.find(luaL_checkstring(L, 1));
    if (it != w->entities.end()) it->second.facing = static_cast<float>(luaL_checknumber(L, 2));
    return 0;
}
int l_world_setEntityHealth(lua_State* L) {
    auto* w = get_world(L);
    auto it = w->entities.find(luaL_checkstring(L, 1));
    if (it != w->entities.end()) {
        it->second.hp = static_cast<float>(luaL_checknumber(L, 2));
        it->second.max_hp = static_cast<float>(luaL_checknumber(L, 3));
    }
    return 0;
}
int l_world_setEntityVisual(lua_State* L) {
    auto* w = get_world(L);
    auto it = w->entities.find(luaL_checkstring(L, 1));
    if (it != w->entities.end()) {
        it->second.sprite_frame = luaL_checkinteger(L, 2);
        it->second.hit_flash = static_cast<float>(luaL_checknumber(L, 3));
        it->second.telegraph = static_cast<float>(luaL_checknumber(L, 4));
        it->second.scale = static_cast<float>(luaL_checknumber(L, 5));
    }
    return 0;
}
int l_world_setEntityState(lua_State* L) {
    auto* w = get_world(L);
    const char* id = luaL_checkstring(L, 1);
    const char* st = luaL_checkstring(L, 2);
    auto it = w->entities.find(id);
    if (it != w->entities.end()) it->second.state = st;
    return 0;
}
int l_world_knockbackEntity(lua_State* L) {
    auto* w = get_world(L);
    auto it = w->entities.find(luaL_checkstring(L, 1));
    float imp = static_cast<float>(luaL_checknumber(L, 2));
    if (it != w->entities.end()) {
        it->second.vx += imp;
        w->physics.spawn_debris_burst(it->second.x, it->second.y + 1.1f, it->second.z, 8, 1.0f, 0.85f, 0.35f, 2.5f, 7.0f, 0.065f);
    }
    return 0;
}
int l_world_applyImpulse(lua_State* L) {
    auto* w = get_world(L);
    float cx = static_cast<float>(luaL_checknumber(L, 1));
    float cy = static_cast<float>(luaL_checknumber(L, 2));
    float rad = static_cast<float>(luaL_checknumber(L, 3));
    float dir = static_cast<float>(luaL_checknumber(L, 4));
    float dmg = static_cast<float>(luaL_checknumber(L, 5));
    float exp_x = cx;
    int exps = w->physics.apply_combat_impulse(cx, cy, rad, dir, dmg, exp_x);
    if (exps > 0) {
        w->flash_lights.push_back({exp_x, 1.4f, 0.2f, 1.0f, 0.45f, 0.10f, 12.0f, 0.28f});
    }
    lua_pushinteger(L, exps);
    return 1;
}
int l_world_heroPhysicsStep(lua_State* L) {
    auto* w = get_world(L);
    float dt = static_cast<float>(luaL_checknumber(L, 1));
    float ax = static_cast<float>(luaL_checknumber(L, 2));
    bool jump_req = lua_toboolean(L, 3) != 0;
    float dash_vel = static_cast<float>(luaL_checknumber(L, 4));
    bool air_cleave = lua_toboolean(L, 5) != 0;

    auto pit = w->entities.find("player");
    if (pit == w->entities.end()) { lua_pushinteger(L, 0); return 1; }
    auto& p = pit->second;
    auto& ph = w->physics;

    // 1. Real horizontal inertia (acceleration + ground friction vs air control)
    if (std::fabs(dash_vel) > 0.1f) {
        ph.hero_vx = dash_vel;
        ph.hero_vy = std::max(ph.hero_vy, 1.2f);
        ph.spawn_ripple(p.x, p.z, 0.85f);
    } else {
        float target_vx = (std::fabs(ax) > 0.12f) ? (ax * 8.6f) : 0.0f;
        float accel = ph.hero_grounded ? (std::fabs(target_vx) > 0.1f ? 42.0f : 32.0f) : 18.0f;
        float diff = target_vx - ph.hero_vx;
        float max_d = accel * dt;
        ph.hero_vx += std::clamp(diff, -max_d, max_d);
        if (std::fabs(ax) > 0.14f) p.facing = (ax > 0.0f) ? 1.0f : -1.0f;
    }

    // 2. Jump & Double Jump ([A]) + Aerial Downward Plasma Cleave!
    int event_flags = 0; // bit 0 = jumped, bit 1 = landed, bit 2 = air slam landed
    if (jump_req && ph.hero_jumps_left > 0) {
        ph.hero_vy = (ph.hero_jumps_left == 2) ? 11.4f : 10.2f;
        ph.hero_grounded = false;
        ph.hero_jumps_left--;
        ph.hero_squash = 1.22f;
        ph.spawn_ripple(p.x, p.z, 0.75f);
        ph.spawn_debris_burst(p.x, p.y + 0.1f, p.z, 7, 0.25f, 0.92f, 1.0f, 2.0f, 4.5f, 0.055f);
        event_flags |= 1;
    }
    if (air_cleave && !ph.hero_grounded) {
        ph.hero_vy = -19.5f;
        ph.hero_air_cleave = 0.55f;
    }

    // 3. Real Gravity Integration + Jolt Physics NarrowPhase Ground Raycast (can jump & stand ON stacked crates!)
    ph.hero_vy += -27.5f * dt;
    p.x = std::clamp(p.x + ph.hero_vx * dt, -9.4f, 9.4f);
    p.y += ph.hero_vy * dt;
    ph.push_props_near(p.x, p.y, p.z, ph.hero_vx, 1.15f);

    float ground_y = ph.raycast_ground(p.x, p.y, p.z);
    if (p.y <= ground_y && ph.hero_vy <= 0.0f) {
        if (!ph.hero_grounded) {
            bool slam = (ph.hero_air_cleave > 0.0f);
            ph.hero_squash = slam ? 0.68f : 0.80f;
            ph.spawn_ripple(p.x, p.z, slam ? 1.55f : 0.95f);
            ph.spawn_debris_burst(p.x, ground_y + 0.08f, p.z, slam ? 14 : 5, 0.25f, 0.95f, 1.0f, 2.2f, slam ? 8.0f : 3.8f, 0.06f);
            event_flags |= (slam ? 6 : 2);
            ph.hero_air_cleave = 0.0f;
        }
        p.y = ground_y;
        ph.hero_vy = 0.0f;
        ph.hero_grounded = true;
        ph.hero_jumps_left = 2;
        float step_d = std::fabs(ph.hero_vx) * dt;
        ph.hero_run_phase += step_d * 3.1f;
        ph.hero_step_accum += step_d;
        if (ph.hero_step_accum > 1.35f) {
            ph.hero_step_accum = 0.0f;
            ph.spawn_ripple(p.x, p.z, 0.55f);
        }
    } else if (p.y > ground_y + 0.08f) {
        ph.hero_grounded = false;
    }

    lua_pushinteger(L, event_flags);
    return 1;
}
int l_world_spawnRigidBox(lua_State* L) {
    auto* w = get_world(L);
    float x = static_cast<float>(luaL_checknumber(L, 1));
    float y = static_cast<float>(luaL_checknumber(L, 2));
    float z = static_cast<float>(luaL_checknumber(L, 3));
    float hx = static_cast<float>(luaL_checknumber(L, 4));
    float hy = static_cast<float>(luaL_checknumber(L, 5));
    float hz = static_cast<float>(luaL_checknumber(L, 6));
    float mass = static_cast<float>(luaL_optnumber(L, 7, 22.0));
    lua_pushinteger(L, w->physics.spawn_rigid_box(x, y, z, hx, hy, hz, mass));
    return 1;
}
int l_world_spawnFuelBarrel(lua_State* L) {
    auto* w = get_world(L);
    float x = static_cast<float>(luaL_checknumber(L, 1));
    float y = static_cast<float>(luaL_checknumber(L, 2));
    float z = static_cast<float>(luaL_checknumber(L, 3));
    lua_pushinteger(L, w->physics.spawn_fuel_barrel(x, y, z));
    return 1;
}
int l_world_raycastGround(lua_State* L) {
    auto* w = get_world(L);
    float x = static_cast<float>(luaL_checknumber(L, 1));
    float y = static_cast<float>(luaL_checknumber(L, 2));
    float z = static_cast<float>(luaL_checknumber(L, 3));
    lua_pushnumber(L, w->physics.raycast_ground(x, y, z));
    return 1;
}
int l_world_setCombatPose(lua_State* L) {
    auto* w = get_world(L);
    auto it = w->entities.find(luaL_checkstring(L, 1));
    if (it != w->entities.end()) {
        it->second.combat_action = static_cast<int>(luaL_checkinteger(L, 2));
        it->second.combat_progress = static_cast<float>(luaL_checknumber(L, 3));
    }
    return 0;
}
int l_world_launchEntity(lua_State* L) {
    auto* w = get_world(L);
    auto it = w->entities.find(luaL_checkstring(L, 1));
    float vx = static_cast<float>(luaL_checknumber(L, 2));
    float vy = static_cast<float>(luaL_checknumber(L, 3));
    float hstun = static_cast<float>(luaL_checknumber(L, 4));
    bool bounce = lua_toboolean(L, 5) != 0;
    int recoil = static_cast<int>(luaL_optinteger(L, 6, -1));
    if (it != w->entities.end()) {
        auto& e = it->second;
        e.vx = vx;
        if (e.sprite_frame != 0) { // grounded humanoid/boss launches vertically
            e.vy = vy;
            if (vy > 0.5f && e.y < 0.08f) e.y = 0.08f;
            e.ground_bounce = bounce;
        }
        if (recoil < 0) recoil = bounce ? 2 : (vy > 6.5f ? 1 : 0);
        e.recoil_type = std::clamp(recoil, 0, 2);
        e.hitstun = std::max(e.hitstun, hstun);
        e.hitstun_dur = std::max(hstun, 0.22f);
        e.hit_shake = 1.0f;
        e.hit_flash = 1.0f;
        e.impact_squash = (e.recoil_type == 1) ? 1.26f : ((e.recoil_type == 2) ? 0.68f : 0.84f);

        float dir = (vx >= 0.0f) ? 1.0f : -1.0f;
        bool heavy = (std::fabs(vx) > 9.0f || std::fabs(vy) > 8.0f || bounce || e.recoil_type > 0);
        float contact_x = e.x - dir * 0.34f;
        float contact_y = e.y + (e.recoil_type == 1 ? 1.52f : (e.recoil_type == 2 ? 1.08f : 1.24f));
        w->physics.spawn_hit_sparks(contact_x, contact_y, e.z + 0.15f, dir, heavy);
        if (heavy) w->physics.spawn_ripple(e.x, e.z, 1.15f);

        if (w->impact_stars.size() < 16) {
            float dy = (e.recoil_type == 1) ? 0.85f : ((e.recoil_type == 2) ? -0.75f : 0.12f);
            w->impact_stars.push_back({contact_x, contact_y, e.z + 0.35f, dir, dy, 0.0f, heavy ? 0.25f : 0.19f, heavy ? 1.38f : 0.96f, heavy ? 1 : 0});
        }
        w->camera_zoom_punch = std::max(w->camera_zoom_punch, heavy ? 0.98f : 0.40f);
        w->camera_kick_x = dir * (heavy ? 0.46f : 0.20f);
        w->camera_kick_y = (e.recoil_type == 1) ? 0.24f : ((e.recoil_type == 2) ? -0.30f : 0.0f);
    }
    return 0;
}
int l_world_knockbackHero(lua_State* L) {
    auto* w = get_world(L);
    float vx = static_cast<float>(luaL_checknumber(L, 1));
    float vy = static_cast<float>(luaL_checknumber(L, 2));
    w->physics.hero_vx = vx;
    w->physics.hero_vy = std::max(w->physics.hero_vy, vy);
    if (vy > 0.5f) w->physics.hero_grounded = false;
    auto pit = w->entities.find("player");
    if (pit != w->entities.end()) {
        pit->second.hit_shake = 1.0f;
        pit->second.hitstun = 0.28f;
        w->physics.spawn_hit_sparks(pit->second.x, pit->second.y + 1.2f, pit->second.z, vx >= 0 ? 1.0f : -1.0f, true);
    }
    return 0;
}
int l_world_spawnRagdollKO(lua_State* L) {
    auto* w = get_world(L);
    float x = static_cast<float>(luaL_checknumber(L, 1));
    float y = static_cast<float>(luaL_checknumber(L, 2));
    float z = static_cast<float>(luaL_checknumber(L, 3));
    float vx = static_cast<float>(luaL_checknumber(L, 4));
    float vy = static_cast<float>(luaL_checknumber(L, 5));
    int etype = static_cast<int>(luaL_checkinteger(L, 6));
    w->physics.spawn_ragdoll_ko(x, y, z, vx, vy, etype);
    return 0;
}
int l_world_damageEntity(lua_State* L) {
    auto* w = get_world(L);
    const char* id = luaL_checkstring(L, 1);
    float dmg = static_cast<float>(luaL_checknumber(L, 2));
    auto it = w->entities.find(id);
    if (it != w->entities.end()) {
        it->second.hp = std::max(0.0f, it->second.hp - dmg);
        it->second.hit_flash = 1.0f;
        lua_pushnumber(L, it->second.hp);
        return 1;
    }
    lua_pushnumber(L, 0.0);
    return 1;
}
int l_world_distance2D(lua_State* L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    luaL_checktype(L, 2, LUA_TTABLE);
    lua_getfield(L, 1, "x"); float ax = static_cast<float>(lua_tonumber(L, -1)); lua_pop(L, 1);
    lua_getfield(L, 1, "z"); float az = static_cast<float>(lua_tonumber(L, -1)); lua_pop(L, 1);
    lua_getfield(L, 2, "x"); float bx = static_cast<float>(lua_tonumber(L, -1)); lua_pop(L, 1);
    lua_getfield(L, 2, "z"); float bz = static_cast<float>(lua_tonumber(L, -1)); lua_pop(L, 1);
    lua_pushnumber(L, std::hypot(ax - bx, az - bz));
    return 1;
}

// --- input.* ---
int l_input_axisX(lua_State* L) { lua_pushnumber(L, get_world(L)->gamepad.left_stick_x); return 1; }
int l_input_axisY(lua_State* L) { lua_pushnumber(L, get_world(L)->gamepad.left_stick_y); return 1; }
int l_input_isDown(lua_State* L) {
    Button b = parse_button(luaL_checkstring(L, 1));
    lua_pushboolean(L, b != Button::Count && get_world(L)->gamepad.is_down(b));
    return 1;
}
int l_input_wasPressed(lua_State* L) {
    Button b = parse_button(luaL_checkstring(L, 1));
    lua_pushboolean(L, b != Button::Count && get_world(L)->gamepad.was_pressed(b));
    return 1;
}
int l_input_buffer(lua_State* L) {
    get_world(L)->juice.buffer_action(luaL_checkstring(L, 1), static_cast<float>(luaL_checknumber(L, 2)));
    return 0;
}
int l_input_consumeBuffer(lua_State* L) {
    lua_pushboolean(L, get_world(L)->juice.consume_buffered_action(luaL_checkstring(L, 1)));
    return 1;
}
int l_input_refreshCoyote(lua_State* L) {
    get_world(L)->juice.refresh_coyote_time(luaL_checkstring(L, 1), static_cast<float>(luaL_checknumber(L, 2)));
    return 0;
}
int l_input_canCoyoteJump(lua_State* L) {
    lua_pushboolean(L, get_world(L)->juice.can_coyote_jump(luaL_checkstring(L, 1)));
    return 1;
}

// --- juice.* ---
int l_juice_hitstop(lua_State* L) {
    get_world(L)->juice.trigger_hitstop(static_cast<float>(luaL_checknumber(L, 1)));
    return 0;
}
int l_juice_cameraShake(lua_State* L) {
    get_world(L)->juice.trigger_camera_shake(static_cast<float>(luaL_checknumber(L, 1)), static_cast<float>(luaL_checknumber(L, 2)));
    return 0;
}
int l_juice_cameraFollow(lua_State* L) {
    get_world(L)->juice.set_camera_target(static_cast<float>(luaL_checknumber(L, 1)), static_cast<float>(luaL_checknumber(L, 2)));
    return 0;
}
int l_juice_hapticsPulse(lua_State* L) {
    auto* w = get_world(L);
    float intensity = static_cast<float>(luaL_checknumber(L, 1));
    float dur = static_cast<float>(luaL_checknumber(L, 2));
    w->haptics_trigger_count++;
    w->last_haptics_ms = static_cast<uint32_t>(std::clamp(dur * 1000.0f, 18.0f, 160.0f));
    if (w->hw_gamepad) w->hw_gamepad->trigger_haptics(intensity, dur);
    return 0;
}

// --- vfx.* ---
int l_vfx_spawnBurst(lua_State* L) {
    get_world(L)->vfx_burst_count++;
    return 0;
}
int l_vfx_flashLight(lua_State* L) {
    auto* w = get_world(L);
    TransientFlashLight fl{
        static_cast<float>(luaL_checknumber(L, 1)),
        static_cast<float>(luaL_checknumber(L, 2)),
        static_cast<float>(luaL_checknumber(L, 3)),
        static_cast<float>(luaL_checknumber(L, 4)),
        static_cast<float>(luaL_checknumber(L, 5)),
        static_cast<float>(luaL_checknumber(L, 6)),
        static_cast<float>(luaL_checknumber(L, 7)),
        static_cast<float>(luaL_checknumber(L, 8))
    };
    if (w->flash_lights.size() < 24) w->flash_lights.push_back(fl);
    return 0;
}
int l_vfx_spawnBeam(lua_State* L) {
    auto* w = get_world(L);
    HazardBeam bm{
        static_cast<float>(luaL_checknumber(L, 1)),
        static_cast<float>(luaL_checknumber(L, 2)),
        static_cast<float>(luaL_checknumber(L, 3)),
        static_cast<float>(luaL_checknumber(L, 4)),
        static_cast<float>(luaL_checknumber(L, 5)),
        static_cast<float>(luaL_checknumber(L, 6)),
        static_cast<float>(luaL_checknumber(L, 7)),
        static_cast<float>(luaL_checknumber(L, 8))
    };
    if (w->beams.size() < 24) w->beams.push_back(bm);
    return 0;
}
int l_vfx_parryRing(lua_State* L) {
    auto* w = get_world(L);
    w->parry_ring_x = static_cast<float>(luaL_checknumber(L, 1));
    w->parry_ring_y = static_cast<float>(luaL_checknumber(L, 2));
    w->parry_ring_timer = 0.36f;
    w->screen_flash = 0.65f;
    return 0;
}
int l_vfx_dashGhost(lua_State* L) {
    auto* w = get_world(L);
    w->dash_ghost_x = static_cast<float>(luaL_checknumber(L, 1));
    w->dash_ghost_timer = 0.24f;
    return 0;
}
int l_vfx_impactBurst(lua_State* L) {
    auto* w = get_world(L);
    float x = static_cast<float>(luaL_checknumber(L, 1));
    float y = static_cast<float>(luaL_checknumber(L, 2));
    float z = static_cast<float>(luaL_checknumber(L, 3));
    float dx = static_cast<float>(luaL_checknumber(L, 4));
    float dy = static_cast<float>(luaL_checknumber(L, 5));
    bool heavy = lua_toboolean(L, 6) != 0;
    if (w->impact_stars.size() < 16) {
        w->impact_stars.push_back({x, y, z, dx, dy, 0.0f, heavy ? 0.26f : 0.18f, heavy ? 1.42f : 0.95f, heavy ? 1 : 0});
    }
    w->physics.spawn_hit_sparks(x, y, z, dx >= 0.0f ? 1.0f : -1.0f, heavy);
    if (heavy) {
        w->camera_zoom_punch = std::max(w->camera_zoom_punch, 0.85f);
        w->camera_kick_x = dx * 0.36f;
        w->camera_kick_y = dy * 0.28f;
    }
    return 0;
}
int l_vfx_setWeather(lua_State* L) {
    get_world(L)->active_weather = luaL_checkstring(L, 1);
    return 0;
}

// --- audio.* ---
int l_audio_playSfx(lua_State* L) {
    auto* w = get_world(L);
    w->sfx_trigger_count++;
    const char* id = luaL_checkstring(L, 1);
    float vol = static_cast<float>(luaL_optnumber(L, 2, 0.8));
    float pitch = static_cast<float>(luaL_optnumber(L, 3, 1.0));
    if (w->pending_sfx.size() < 16) w->pending_sfx.push_back({id, vol, pitch});
    return 0;
}
int l_audio_playBgm(lua_State* L) {
    auto* w = get_world(L);
    w->active_bgm = luaL_checkstring(L, 1);
    return 0;
}
int l_audio_setBgmIntensity(lua_State* L) {
    get_world(L)->bgm_intensity = luaL_checkinteger(L, 1);
    return 0;
}

// --- hud.* ---
int l_hud_setHealth(lua_State* L) {
    auto* w = get_world(L);
    w->hud_hp = luaL_checkinteger(L, 1);
    w->hud_max_hp = luaL_checkinteger(L, 2);
    return 0;
}
int l_hud_setEnergy(lua_State* L) {
    auto* w = get_world(L);
    w->hud_energy = luaL_checkinteger(L, 1);
    w->hud_max_energy = luaL_checkinteger(L, 2);
    return 0;
}
int l_hud_setCombo(lua_State* L) {
    auto* w = get_world(L);
    w->hud_combo = luaL_checkinteger(L, 1);
    if (w->hud_combo > w->hud_max_combo) w->hud_max_combo = w->hud_combo;
    return 0;
}
int l_hud_setWave(lua_State* L) {
    auto* w = get_world(L);
    w->hud_wave = luaL_checkinteger(L, 1);
    w->hud_total_waves = luaL_checkinteger(L, 2);
    return 0;
}
int l_hud_setBoss(lua_State* L) {
    auto* w = get_world(L);
    w->boss_name = luaL_checkstring(L, 1);
    w->boss_hp = static_cast<float>(luaL_checknumber(L, 2));
    w->boss_max_hp = static_cast<float>(luaL_checknumber(L, 3));
    w->boss_posture = static_cast<float>(luaL_checknumber(L, 4));
    w->boss_max_posture = static_cast<float>(luaL_checknumber(L, 5));
    w->boss_phase = luaL_checkinteger(L, 6);
    return 0;
}
int l_hud_setGameMode(lua_State* L) {
    auto* w = get_world(L);
    w->hud_mode = luaL_checkstring(L, 1);
    w->hud_clear_time = static_cast<float>(luaL_optnumber(L, 2, w->hud_clear_time));
    w->hud_max_combo = luaL_optinteger(L, 3, w->hud_max_combo);
    w->hud_parry_count = luaL_optinteger(L, 4, w->hud_parry_count);
    return 0;
}
int l_hud_showBanner(lua_State* L) {
    auto* w = get_world(L);
    w->hud_banner = luaL_checkstring(L, 1);
    w->hud_banner_timer = static_cast<float>(luaL_checknumber(L, 2));
    return 0;
}

// --- EnTT ECS & Recast/Detour 3D NavMesh bindings ---
int l_world_ecsCount(lua_State* L) {
    auto* w = get_world(L);
    w->sync_ecs();
    lua_pushinteger(L, static_cast<int>(w->ecs_entity_count()));
    return 1;
}
int l_nav_polyCount(lua_State* L) {
    auto* w = get_world(L);
    lua_pushinteger(L, w->navmesh.poly_count());
    return 1;
}
int l_nav_findPath(lua_State* L) {
    auto* w = get_world(L);
    float sx = static_cast<float>(luaL_checknumber(L, 1));
    float sy = static_cast<float>(luaL_checknumber(L, 2));
    float sz = static_cast<float>(luaL_checknumber(L, 3));
    float tx = static_cast<float>(luaL_checknumber(L, 4));
    float ty = static_cast<float>(luaL_checknumber(L, 5));
    float tz = static_cast<float>(luaL_checknumber(L, 6));
    std::vector<Vec3f> pts;
    if (!w->navmesh.find_path({sx, sy, sz}, {tx, ty, tz}, pts) || pts.empty()) {
        lua_pushnil(L);
        return 1;
    }
    const Vec3f& next = (pts.size() >= 2) ? pts[1] : pts[0];
    lua_newtable(L);
    lua_pushnumber(L, next.x); lua_setfield(L, -2, "x");
    lua_pushnumber(L, next.y); lua_setfield(L, -2, "y");
    lua_pushnumber(L, next.z); lua_setfield(L, -2, "z");
    lua_pushinteger(L, static_cast<int>(pts.size())); lua_setfield(L, -2, "waypoints");
    return 1;
}

void register_table(lua_State* L, const char* name, const luaL_Reg* funcs) {
    lua_newtable(L);
    for (const luaL_Reg* f = funcs; f->name; ++f) {
        lua_pushcfunction(L, f->func, f->name);
        lua_setfield(L, -2, f->name);
    }
    lua_setglobal(L, name);
}

} // namespace

LuauScriptEngine::~LuauScriptEngine() { shutdown(); }

bool LuauScriptEngine::load_and_init(const std::string& luau_source, LiveGameWorld* world, std::string& out_error) {
    shutdown();
    world_ = world;

    lua_State* L = luaL_newstate();
    if (!L) { out_error = "Failed to allocate Luau VM state"; return false; }
    lua_state_ = L;
    luaL_openlibs(L);

    lua_pushlightuserdata(L, world_);
    lua_setfield(L, LUA_REGISTRYINDEX, "__af_world");

    if (Luau::CodeGen::isSupported()) {
        Luau::CodeGen::create(L);
        native_codegen_active_ = true;
    }

    static const luaL_Reg world_fns[] = {
        {"spawnSprite", l_world_spawnSprite}, {"removeEntity", l_world_removeEntity},
        {"clearEntities", l_world_clearEntities}, {"findEntity", l_world_findEntity},
        {"moveEntity", l_world_moveEntity}, {"setEntityPos", l_world_setEntityPos},
        {"setEntityFacing", l_world_setEntityFacing}, {"setEntityHealth", l_world_setEntityHealth},
        {"setEntityVisual", l_world_setEntityVisual}, {"setEntityState", l_world_setEntityState},
        {"damageEntity", l_world_damageEntity}, {"distance2D", l_world_distance2D},
        {"knockbackEntity", l_world_knockbackEntity}, {"applyImpulse", l_world_applyImpulse},
        {"heroPhysicsStep", l_world_heroPhysicsStep},
        {"spawnRigidBox", l_world_spawnRigidBox}, {"spawnFuelBarrel", l_world_spawnFuelBarrel},
        {"raycastGround", l_world_raycastGround}, {"setCombatPose", l_world_setCombatPose},
        {"launchEntity", l_world_launchEntity}, {"knockbackHero", l_world_knockbackHero},
        {"spawnRagdollKO", l_world_spawnRagdollKO}, {"ecsCount", l_world_ecsCount},
        {nullptr, nullptr}
    };
    static const luaL_Reg nav_fns[] = {
        {"polyCount", l_nav_polyCount}, {"findPath", l_nav_findPath},
        {nullptr, nullptr}
    };
    static const luaL_Reg input_fns[] = {
        {"axisX", l_input_axisX}, {"axisY", l_input_axisY},
        {"isDown", l_input_isDown}, {"wasPressed", l_input_wasPressed},
        {"buffer", l_input_buffer}, {"consumeBuffer", l_input_consumeBuffer},
        {"refreshCoyote", l_input_refreshCoyote}, {"canCoyoteJump", l_input_canCoyoteJump},
        {nullptr, nullptr}
    };
    static const luaL_Reg juice_fns[] = {
        {"hitstop", l_juice_hitstop}, {"cameraShake", l_juice_cameraShake},
        {"cameraFollow", l_juice_cameraFollow}, {"hapticsPulse", l_juice_hapticsPulse},
        {nullptr, nullptr}
    };
    static const luaL_Reg vfx_fns[] = {
        {"spawnBurst", l_vfx_spawnBurst}, {"flashLight", l_vfx_flashLight},
        {"spawnBeam", l_vfx_spawnBeam}, {"parryRing", l_vfx_parryRing},
        {"dashGhost", l_vfx_dashGhost}, {"impactBurst", l_vfx_impactBurst},
        {"setWeather", l_vfx_setWeather},
        {nullptr, nullptr}
    };
    static const luaL_Reg audio_fns[] = {
        {"playSfx", l_audio_playSfx}, {"playBgm", l_audio_playBgm},
        {"setBgmIntensity", l_audio_setBgmIntensity}, {nullptr, nullptr}
    };
    static const luaL_Reg hud_fns[] = {
        {"setHealth", l_hud_setHealth}, {"setEnergy", l_hud_setEnergy},
        {"setCombo", l_hud_setCombo}, {"setWave", l_hud_setWave},
        {"setBoss", l_hud_setBoss}, {"setGameMode", l_hud_setGameMode},
        {"showBanner", l_hud_showBanner}, {nullptr, nullptr}
    };

    register_table(L, "world", world_fns);
    register_table(L, "nav", nav_fns);
    register_table(L, "input", input_fns);
    register_table(L, "juice", juice_fns);
    register_table(L, "vfx", vfx_fns);
    register_table(L, "audio", audio_fns);
    register_table(L, "hud", hud_fns);

    luaL_sandbox(L);
    luaL_sandboxthread(L);

    Luau::CompileOptions opts{};
    opts.optimizationLevel = 2;
    opts.debugLevel = 1;
    std::string bytecode = Luau::compile(luau_source, opts);
    if (luau_load(L, "@cartridge.luau", bytecode.data(), bytecode.size(), 0) != 0) {
        out_error = std::string("luau_load error: ") + lua_tostring(L, -1);
        return false;
    }

    if (native_codegen_active_) {
        Luau::CodeGen::compile(L, -1, 0u);
    }

    if (lua_pcall(L, 0, 1, 0) != 0) {
        out_error = std::string("Luau module load error: ") + lua_tostring(L, -1);
        return false;
    }
    if (!lua_istable(L, -1)) {
        out_error = "Cartridge Luau module must return an exports table";
        return false;
    }
    lua_setfield(L, LUA_REGISTRYINDEX, "__af_exports");

    lua_getfield(L, LUA_REGISTRYINDEX, "__af_exports");
    lua_getfield(L, -1, "onInit");
    if (lua_isfunction(L, -1)) {
        if (lua_pcall(L, 0, 0, 0) != 0) {
            out_error = std::string("Luau onInit() error: ") + lua_tostring(L, -1);
            return false;
        }
    } else {
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    return true;
}

bool LuauScriptEngine::tick_update(float dt, std::string& out_error) {
    if (!lua_state_ || !world_) return true;
    auto* L = static_cast<lua_State*>(lua_state_);

    float sim_dt = world_->juice.update(dt);
    world_->hitstop_active = (sim_dt <= 0.0f);
    if (world_->hitstop_active) {
        // TRUE KOF FREEZE-FRAME HITSTOP! Freeze physics, animations & gameplay while struck bodies vibrate at 50Hz!
        world_->hitstop_clock += dt;
        ++ticks_executed_;
        return true;
    }
    world_->tick_transients(sim_dt);

    lua_getfield(L, LUA_REGISTRYINDEX, "__af_exports");
    lua_getfield(L, -1, "onUpdate");
    if (lua_isfunction(L, -1)) {
        lua_pushnumber(L, sim_dt);
        if (lua_pcall(L, 1, 0, 0) != 0) {
            out_error = std::string("Luau onUpdate() error: ") + lua_tostring(L, -1);
            lua_pop(L, 1);
            return false;
        }
    } else {
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    ++ticks_executed_;
    return true;
}

void LuauScriptEngine::shutdown() {
    if (lua_state_) {
        lua_close(static_cast<lua_State*>(lua_state_));
        lua_state_ = nullptr;
    }
    native_codegen_active_ = false;
}

} // namespace adrenoforge

#endif
