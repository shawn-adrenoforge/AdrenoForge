#pragma once

#include "adrenoforge/adreno_vk_backend.hpp"
#include "adrenoforge/cartridge.hpp"
#include "adrenoforge/juice_api.hpp"
#include <string>

namespace adrenoforge {

// Formats structured JSON telemetry packets sent back over USB/Wi-Fi to the PC MCP Server
// so AI Agents can visually & quantitatively audit Adreno GPU budgets.
class LiveLinkTelemetry {
public:
    static std::string serialize_frame_report(
        const LoadedCartridge& cart,
        const AdrenoFrameTelemetry& telemetry,
        const JuiceSystem& juice,
        uint32_t simulated_frames
    );
};

} // namespace adrenoforge
