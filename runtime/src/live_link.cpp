#include "adrenoforge/live_link.hpp"
#include <iomanip>
#include <sstream>

namespace adrenoforge {

namespace {
std::string escape_json(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    for (char c : in) {
        if (c == '"' || c == '\\') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}
} // namespace

std::string LiveLinkTelemetry::serialize_frame_report(
    const LoadedCartridge& cart,
    const AdrenoFrameTelemetry& t,
    const JuiceSystem& juice,
    uint32_t simulated_frames
) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(2);
    os << "{\n"
       << "  \"cartridge_id\": \"" << escape_json(cart.meta.id) << "\",\n"
       << "  \"title\": \"" << escape_json(cart.meta.title) << "\",\n"
       << "  \"theme\": \"" << escape_json(cart.meta.theme) << "\",\n"
       << "  \"sha256\": \"" << cart.sha256_hex << "\",\n"
       << "  \"target_fps\": " << cart.meta.target_fps << ",\n"
       << "  \"simulated_frames\": " << simulated_frames << ",\n"
       << "  \"luau_bytes\": " << cart.luau_code.size() << ",\n"
       << "  \"adreno_telemetry\": {\n"
       << "    \"gpu_profile\": \"Qualcomm Adreno 740 (Snapdragon 8 Gen 2 / G3x Gen 2)\",\n"
       << "    \"gmem_resident_pass\": " << (t.gmem_resident_pass ? "true" : "false") << ",\n"
       << "    \"vrs_active\": " << (t.vrs_active ? "true" : "false") << ",\n"
       << "    \"gpu_frame_ms\": " << t.gpu_frame_ms << ",\n"
       << "    \"cpu_frame_ms\": " << t.cpu_frame_ms << ",\n"
       << "    \"estimated_ddr_mb_per_frame\": " << t.estimated_ddr_mb_per_frame << ",\n"
       << "    \"estimated_ddr_saved_pct\": " << t.estimated_ddr_saved_pct << ",\n"
       << "    \"draw_calls\": " << t.draw_calls << ",\n"
       << "    \"active_lights\": " << t.active_lights << ",\n"
       << "    \"active_particles\": " << t.active_particles << ",\n"
       << "    \"soc_temp_c\": " << t.soc_temp_c << ",\n"
       << "    \"within_frame_budget\": " << (t.within_frame_budget ? "true" : "false") << "\n"
       << "  },\n"
       << "  \"juice_state\": {\n"
       << "    \"camera_x\": " << juice.camera().position.x << ",\n"
       << "    \"camera_y\": " << juice.camera().position.y << ",\n"
       << "    \"hitstop_active\": " << (juice.is_hitstop_active() ? "true" : "false") << "\n"
       << "  }\n"
       << "}";
    return os.str();
}

} // namespace adrenoforge
