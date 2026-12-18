#pragma once

#include "adrenoforge/pal.hpp"
#include <string>

namespace adrenoforge {

// Real Linux evdev driver for Odin 2 physical gamepad (/dev/input/event7 "Xbox Wireless Controller")
// and Qualcomm High-Voltage Linear Haptics motor (/dev/input/event0 "qcom-hv-haptics").
class LinuxGamepadDriver {
public:
    LinuxGamepadDriver() = default;
    ~LinuxGamepadDriver();

    bool initialize();
    void shutdown();

    // Non-blocking poll of physical sticks & buttons + external injected state
    GamepadState poll();
    void inject_virtual_button(Button b, bool down);
    void inject_virtual_stick(float lx, float ly);

    // Trigger real physical rumble on qcom-hv-haptics
    void trigger_haptics(float intensity, float duration_sec);

    const std::string& gamepad_device_name() const { return gamepad_name_; }
    const std::string& haptics_device_name() const { return haptics_name_; }
    bool has_hardware_gamepad() const { return gp_fd_ >= 0; }
    bool has_hardware_haptics() const { return haptics_fd_ >= 0; }

private:
    int gp_fd_ = -1;
    int haptics_fd_ = -1;
    int ff_effect_id_ = -1;
    std::string gamepad_name_ = "virtual";
    std::string haptics_name_ = "none";

    GamepadState current_{};
    uint32_t prev_down_ = 0;
    float virt_lx_ = 0.0f;
    float virt_ly_ = 0.0f;
    uint32_t virt_down_ = 0;
};

} // namespace adrenoforge
