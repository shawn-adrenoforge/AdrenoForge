#include "adrenoforge/juice_api.hpp"
#include <algorithm>
#include <cmath>

namespace adrenoforge {

void JuiceSystem::trigger_hitstop(float duration_sec) {
    hitstop_remaining_ = std::max(hitstop_remaining_, std::max(0.0f, duration_sec));
}

void JuiceSystem::trigger_camera_shake(float intensity, float decay) {
    camera_.shake_intensity = std::max(camera_.shake_intensity, std::max(0.0f, intensity));
    camera_.shake_decay = std::max(0.1f, decay);
}

void JuiceSystem::set_camera_target(float x, float y) {
    camera_.target = {x, y};
}

void JuiceSystem::buffer_action(const std::string& action, float window_sec) {
    buffered_actions_[action] = std::max(0.0f, window_sec);
}

bool JuiceSystem::consume_buffered_action(const std::string& action) {
    auto it = buffered_actions_.find(action);
    if (it != buffered_actions_.end() && it->second > 0.0f) {
        it->second = 0.0f;
        return true;
    }
    return false;
}

void JuiceSystem::refresh_coyote_time(const std::string& entity_id, float duration_sec) {
    coyote_timers_[entity_id] = std::max(0.0f, duration_sec);
}

bool JuiceSystem::can_coyote_jump(const std::string& entity_id) const {
    auto it = coyote_timers_.find(entity_id);
    return it != coyote_timers_.end() && it->second > 0.0f;
}

float JuiceSystem::next_signed_unit() {
    // Deterministic xorshift32 for reproducible headless tests
    uint32_t x = prng_state_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    prng_state_ = x;
    return (static_cast<float>(x & 0xFFFFu) / 32767.5f) - 1.0f;
}

float JuiceSystem::update(float raw_dt) {
    const float dt = std::clamp(raw_dt, 0.0f, 0.1f);

    // Decay input buffers even during hitstop so players can queue next combo move
    for (auto& [_, timer] : buffered_actions_) {
        if (timer > 0.0f) {
            timer = std::max(0.0f, timer - dt);
        }
    }

    // Camera shake continues vibrating during hitstop for visceral impact
    if (camera_.shake_intensity > 0.001f) {
        camera_.shake_offset.x = next_signed_unit() * camera_.shake_intensity;
        camera_.shake_offset.y = next_signed_unit() * camera_.shake_intensity;
        camera_.shake_intensity *= std::exp(-camera_.shake_decay * dt);
    } else {
        camera_.shake_intensity = 0.0f;
        camera_.shake_offset = {0.0f, 0.0f};
    }

    if (hitstop_remaining_ > 0.0f) {
        hitstop_remaining_ = std::max(0.0f, hitstop_remaining_ - dt);
        return 0.0f;
    }

    // Decay coyote timers during active simulation
    for (auto& [_, timer] : coyote_timers_) {
        if (timer > 0.0f) {
            timer = std::max(0.0f, timer - dt);
        }
    }

    // Critically damped spring camera follow
    const float ax = (camera_.target.x - camera_.position.x) * camera_.stiffness;
    const float ay = (camera_.target.y - camera_.position.y) * camera_.stiffness;
    camera_.velocity.x = (camera_.velocity.x + ax * dt) * std::pow(camera_.damping, dt * 60.0f);
    camera_.velocity.y = (camera_.velocity.y + ay * dt) * std::pow(camera_.damping, dt * 60.0f);
    camera_.position.x += camera_.velocity.x * dt;
    camera_.position.y += camera_.velocity.y * dt;

    return dt;
}

} // namespace adrenoforge
