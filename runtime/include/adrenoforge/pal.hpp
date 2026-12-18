#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace adrenoforge {

enum class Button : uint16_t {
    A = 0,
    B = 1,
    X = 2,
    Y = 3,
    L1 = 4,
    R1 = 5,
    L2 = 6,
    R2 = 7,
    DpadUp = 8,
    DpadDown = 9,
    DpadLeft = 10,
    DpadRight = 11,
    Start = 12,
    Select = 13,
    Count = 14
};

struct GamepadState {
    float left_stick_x = 0.0f;
    float left_stick_y = 0.0f;
    float right_stick_x = 0.0f;
    float right_stick_y = 0.0f;
    uint32_t buttons_down = 0;
    uint32_t buttons_pressed = 0;

    bool is_down(Button b) const {
        return (buttons_down & (1u << static_cast<uint32_t>(b))) != 0;
    }
    bool was_pressed(Button b) const {
        return (buttons_pressed & (1u << static_cast<uint32_t>(b))) != 0;
    }
};

enum class ThermalState : uint8_t {
    Nominal = 0,
    Light = 1,
    Moderate = 2,
    Severe = 3
};

struct DisplaySurfaceInfo {
    uint32_t width = 1920;
    uint32_t height = 1080;
    uint32_t refresh_hz = 120;
    // Many handheld panels (e.g. Odin 2 / Pocket S) are physically portrait mounted;
    // used by VK_QCOM_render_pass_transform to avoid compositor blit rotation.
    uint32_t physical_rotation_deg = 0;
};

// Minimal 5-interface Platform Abstraction Layer (PAL):
// Swap Android NDK (AGDK/GameActivity) <-> Custom Console AOSP <-> Embedded Linux/Turnip
// without touching engine core, Adreno Vulkan renderer, or .agpak cartridges.
class IPlatformPAL {
public:
    virtual ~IPlatformPAL() = default;

    // 1. Window / Display
    virtual DisplaySurfaceInfo get_display_info() const = 0;

    // 2. Gamepad Input & Haptics
    virtual GamepadState poll_gamepad() = 0;
    virtual void trigger_haptics(float intensity, float duration_sec) = 0;

    // 3. Low-latency Audio (AAudio/Oboe on Android, PipeWire/ALSA on Linux)
    virtual void play_sfx(const std::string& asset_id, float volume, float pitch) = 0;

    // 4. Sandboxed Filesystem
    virtual bool read_file_bytes(const std::string& path, std::vector<uint8_t>& out) const = 0;

    // 5. Thermal & Power Telemetry
    virtual ThermalState query_thermal_state() const = 0;
    virtual float query_soc_temp_c() const = 0;
};

} // namespace adrenoforge
