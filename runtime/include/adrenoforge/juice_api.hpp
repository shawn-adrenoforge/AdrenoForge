#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

namespace adrenoforge {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct CameraRig {
    Vec2 position{0.0f, 0.0f};
    Vec2 velocity{0.0f, 0.0f};
    Vec2 target{0.0f, 0.0f};
    float stiffness = 18.0f;
    float damping = 0.85f;
    float shake_intensity = 0.0f;
    float shake_decay = 8.0f;
    Vec2 shake_offset{0.0f, 0.0f};
};

// Built-in game-feel ("juice") subsystem exposed as 1-line script APIs so
// wish-driven AI games immediately feel crisp and responsive on a handheld.
class JuiceSystem {
public:
    // Freeze gameplay simulation briefly on heavy hits (e.g., 0.05s - 0.08s)
    void trigger_hitstop(float duration_sec);
    bool is_hitstop_active() const { return hitstop_remaining_ > 0.0f; }

    // Screen shake with exponential decay
    void trigger_camera_shake(float intensity, float decay = 8.0f);
    void set_camera_target(float x, float y);

    // Input buffering (remember attack/jump press slightly before action is legal)
    void buffer_action(const std::string& action, float window_sec);
    bool consume_buffered_action(const std::string& action);

    // Coyote time (allow jump slightly after stepping off a ledge)
    void refresh_coyote_time(const std::string& entity_id, float duration_sec);
    bool can_coyote_jump(const std::string& entity_id) const;

    // Advances timers & spring-damped camera; returns effective gameplay dt (0 during hitstop)
    float update(float raw_dt);

    const CameraRig& camera() const { return camera_; }

private:
    float hitstop_remaining_ = 0.0f;
    CameraRig camera_;
    uint32_t prng_state_ = 0x12345678u;
    std::unordered_map<std::string, float> buffered_actions_;
    std::unordered_map<std::string, float> coyote_timers_;

    float next_signed_unit();
};

} // namespace adrenoforge
