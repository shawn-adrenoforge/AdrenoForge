#include "adrenoforge/linux_gamepad.hpp"

#include <cmath>
#include <cstring>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace adrenoforge {

LinuxGamepadDriver::~LinuxGamepadDriver() {
    shutdown();
}

bool LinuxGamepadDriver::initialize() {
    // Scan /dev/input/event0..15 to auto-discover Odin 2 Xbox Wireless Controller & qcom-hv-haptics
    for (int i = 0; i < 16; ++i) {
        std::string dev_path = "/dev/input/event" + std::to_string(i);
        int fd = ::open(dev_path.c_str(), O_RDONLY | O_NONBLOCK);
        if (fd < 0) continue;
        char name[128]{};
        if (::ioctl(fd, EVIOCGNAME(sizeof(name)), name) >= 0) {
            std::string n(name);
            if (gp_fd_ < 0 && (n.find("Xbox") != std::string::npos ||
                               n.find("Controller") != std::string::npos ||
                               n.find("Odin") != std::string::npos ||
                               n.find("Gamepad") != std::string::npos)) {
                gp_fd_ = fd;
                gamepad_name_ = n + " (" + dev_path + ")";
                continue;
            }
            if (haptics_fd_ < 0 && n.find("haptics") != std::string::npos) {
                ::close(fd);
                int hfd = ::open(dev_path.c_str(), O_RDWR | O_NONBLOCK);
                if (hfd >= 0) {
                    haptics_fd_ = hfd;
                    haptics_name_ = n + " (" + dev_path + ")";
                }
                continue;
            }
        }
        ::close(fd);
    }
    return gp_fd_ >= 0;
}

void LinuxGamepadDriver::shutdown() {
    if (gp_fd_ >= 0) {
        ::close(gp_fd_);
        gp_fd_ = -1;
    }
    if (haptics_fd_ >= 0) {
        ::close(haptics_fd_);
        haptics_fd_ = -1;
    }
}

void LinuxGamepadDriver::inject_virtual_button(Button b, bool down) {
    uint32_t mask = 1u << static_cast<uint32_t>(b);
    if (down) virt_down_ |= mask;
    else virt_down_ &= ~mask;
}

void LinuxGamepadDriver::inject_virtual_stick(float lx, float ly) {
    virt_lx_ = lx;
    virt_ly_ = ly;
}

GamepadState LinuxGamepadDriver::poll() {
    if (gp_fd_ >= 0) {
        struct input_event ev{};
        while (::read(gp_fd_, &ev, sizeof(ev)) == sizeof(ev)) {
            if (ev.type == EV_KEY) {
                Button mapped = Button::Count;
                switch (ev.code) {
                    case BTN_SOUTH:  mapped = Button::A; break;
                    case BTN_EAST:   mapped = Button::B; break;
                    case BTN_NORTH:  mapped = Button::X; break;
                    case BTN_WEST:   mapped = Button::Y; break;
                    case BTN_TL:     mapped = Button::L1; break;
                    case BTN_TR:     mapped = Button::R1; break;
                    case BTN_TL2:    mapped = Button::L2; break;
                    case BTN_TR2:    mapped = Button::R2; break;
                    case BTN_START:  mapped = Button::Start; break;
                    case BTN_SELECT: mapped = Button::Select; break;
                    default: break;
                }
                if (mapped != Button::Count) {
                    uint32_t mask = 1u << static_cast<uint32_t>(mapped);
                    if (ev.value != 0) current_.buttons_down |= mask;
                    else current_.buttons_down &= ~mask;
                }
            } else if (ev.type == EV_ABS) {
                auto norm_stick = [](int32_t v) -> float {
                    // Handle both signed [-32768..32767] and unsigned [0..65535] axes gracefully
                    float f = (v > 32767) ? ((static_cast<float>(v) - 32768.0f) / 32768.0f)
                                          : (static_cast<float>(v) / 32767.0f);
                    return std::fabs(f) < 0.14f ? 0.0f : std::max(-1.0f, std::min(1.0f, f));
                };
                if (ev.code == ABS_X)  current_.left_stick_x = norm_stick(ev.value);
                if (ev.code == ABS_Y)  current_.left_stick_y = norm_stick(ev.value);
                if (ev.code == ABS_RX) current_.right_stick_x = norm_stick(ev.value);
                if (ev.code == ABS_RY) current_.right_stick_y = norm_stick(ev.value);
                if (ev.code == ABS_HAT0X) {
                    uint32_t ml = 1u << static_cast<uint32_t>(Button::DpadLeft);
                    uint32_t mr = 1u << static_cast<uint32_t>(Button::DpadRight);
                    current_.buttons_down &= ~(ml | mr);
                    if (ev.value < 0) current_.buttons_down |= ml;
                    if (ev.value > 0) current_.buttons_down |= mr;
                }
                if (ev.code == ABS_HAT0Y) {
                    uint32_t mu = 1u << static_cast<uint32_t>(Button::DpadUp);
                    uint32_t md = 1u << static_cast<uint32_t>(Button::DpadDown);
                    current_.buttons_down &= ~(mu | md);
                    if (ev.value < 0) current_.buttons_down |= mu;
                    if (ev.value > 0) current_.buttons_down |= md;
                }
            }
        }
    }

    GamepadState merged = current_;
    merged.buttons_down |= virt_down_;
    if (std::fabs(virt_lx_) > 0.01f) merged.left_stick_x = virt_lx_;
    if (std::fabs(virt_ly_) > 0.01f) merged.left_stick_y = virt_ly_;
    merged.buttons_pressed = merged.buttons_down & (~prev_down_);
    prev_down_ = merged.buttons_down;
    return merged;
}

void LinuxGamepadDriver::trigger_haptics(float intensity, float duration_sec) {
    if (haptics_fd_ < 0) return;
    struct ff_effect eff{};
    eff.type = FF_RUMBLE;
    eff.id = ff_effect_id_;
    eff.u.rumble.strong_magnitude = static_cast<uint16_t>(std::min(1.0f, std::max(0.0f, intensity)) * 0xFFFF);
    eff.u.rumble.weak_magnitude = eff.u.rumble.strong_magnitude / 2;
    eff.replay.length = static_cast<uint16_t>(std::max(10.0f, std::min(500.0f, duration_sec * 1000.0f)));
    eff.replay.delay = 0;
    if (::ioctl(haptics_fd_, EVIOCSFF, &eff) == 0) {
        ff_effect_id_ = eff.id;
        struct input_event play{};
        play.type = EV_FF;
        play.code = static_cast<uint16_t>(eff.id);
        play.value = 1;
        ssize_t ignored = ::write(haptics_fd_, &play, sizeof(play));
        (void)ignored;
    }
}

} // namespace adrenoforge
