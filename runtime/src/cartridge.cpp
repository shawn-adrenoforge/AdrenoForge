#include "adrenoforge/cartridge.hpp"
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace adrenoforge {

namespace {

uint32_t read_u32_le(const std::vector<uint8_t>& buf, size_t offset) {
    return static_cast<uint32_t>(buf[offset]) |
           (static_cast<uint32_t>(buf[offset + 1]) << 8) |
           (static_cast<uint32_t>(buf[offset + 2]) << 16) |
           (static_cast<uint32_t>(buf[offset + 3]) << 24);
}

std::string extract_json_string(const std::string& json, const std::string& key, const std::string& fallback = "") {
    const std::string needle = "\"" + key + "\"";
    auto pos = json.find(needle);
    if (pos == std::string::npos) return fallback;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return fallback;
    auto start = json.find('"', pos + 1);
    if (start == std::string::npos) return fallback;
    auto end = json.find('"', start + 1);
    if (end == std::string::npos) return fallback;
    return json.substr(start + 1, end - start - 1);
}

uint32_t extract_json_uint(const std::string& json, const std::string& key, uint32_t fallback = 0) {
    const std::string needle = "\"" + key + "\"";
    auto pos = json.find(needle);
    if (pos == std::string::npos) return fallback;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return fallback;
    ++pos;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\n')) ++pos;
    uint32_t val = 0;
    bool found_digit = false;
    while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9') {
        found_digit = true;
        val = val * 10u + static_cast<uint32_t>(json[pos] - '0');
        ++pos;
    }
    return found_digit ? val : fallback;
}

bool extract_json_bool(const std::string& json, const std::string& key, bool fallback = false) {
    const std::string needle = "\"" + key + "\"";
    auto pos = json.find(needle);
    if (pos == std::string::npos) return fallback;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return fallback;
    ++pos;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\n')) ++pos;
    if (json.compare(pos, 4, "true") == 0) return true;
    if (json.compare(pos, 5, "false") == 0) return false;
    return fallback;
}

} // namespace

bool CartridgeLoader::load_from_file(const std::string& path, LoadedCartridge& out, std::string& err) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        err = "Failed to open cartridge file: " + path;
        return false;
    }
    const auto size = ifs.tellg();
    if (size < 52) {
        err = "Cartridge file too small (< 52 bytes header)";
        return false;
    }
    ifs.seekg(0, std::ios::beg);
    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    if (!ifs.read(reinterpret_cast<char*>(bytes.data()), size)) {
        err = "Failed to read cartridge bytes";
        return false;
    }
    return parse_bytes(bytes, out, err);
}

bool CartridgeLoader::parse_bytes(const std::vector<uint8_t>& bytes, LoadedCartridge& out, std::string& err) {
    constexpr size_t kHeaderSize = 52;
    if (bytes.size() < kHeaderSize) {
        err = "Invalid .agpak buffer: smaller than header";
        return false;
    }
    if (std::memcmp(bytes.data(), "AGPK", 4) != 0) {
        err = "Invalid .agpak magic bytes (expected AGPK)";
        return false;
    }

    out.format_version = read_u32_le(bytes, 4);
    const uint32_t manifest_len = read_u32_le(bytes, 8);
    const uint32_t scene_len = read_u32_le(bytes, 12);
    const uint32_t luau_len = read_u32_le(bytes, 16);

    if (kHeaderSize + manifest_len + scene_len + luau_len != bytes.size()) {
        err = "Corrupt .agpak payload sizes do not match total file length";
        return false;
    }

    std::ostringstream hex;
    hex << std::hex << std::setfill('0');
    for (size_t i = 20; i < 52; ++i) {
        hex << std::setw(2) << static_cast<int>(bytes[i]);
    }
    out.sha256_hex = hex.str();

    size_t cursor = kHeaderSize;
    out.manifest_json.assign(reinterpret_cast<const char*>(bytes.data() + cursor), manifest_len);
    cursor += manifest_len;
    out.scene_json.assign(reinterpret_cast<const char*>(bytes.data() + cursor), scene_len);
    cursor += scene_len;
    out.luau_code.assign(reinterpret_cast<const char*>(bytes.data() + cursor), luau_len);

    // Populate metadata from manifest + scene JSON
    out.meta.id = extract_json_string(out.manifest_json, "id", "unknown");
    out.meta.title = extract_json_string(out.manifest_json, "title", "Untitled");
    out.meta.theme = extract_json_string(out.manifest_json, "theme", "hd2d");
    out.meta.target_fps = extract_json_uint(out.manifest_json, "target_fps", 60);

    out.meta.static_meshes = extract_json_uint(out.scene_json, "static_3d_meshes", 64);
    out.meta.sprite_actors = extract_json_uint(out.scene_json, "sprite_actors", 16);
    out.meta.dynamic_lights = extract_json_uint(out.scene_json, "dynamic_lights", 32);
    out.meta.gpu_particles = extract_json_uint(out.scene_json, "gpu_particles", 4000);
    out.meta.volumetric_fog = extract_json_bool(out.scene_json, "volumetric_fog", true);
    out.meta.bokeh_dof = extract_json_bool(out.scene_json, "bokeh_dof", true);
    out.meta.planar_water = extract_json_bool(out.scene_json, "planar_water_reflection", false);

    return true;
}

} // namespace adrenoforge
