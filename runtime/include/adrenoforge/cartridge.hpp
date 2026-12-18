#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace adrenoforge {

// Binary .agpak Virtual Cartridge format:
//   [0..3]   Magic: "AGPK"
//   [4..7]   Format version (uint32 LE = 1)
//   [8..11]  Manifest JSON byte length (uint32 LE)
//   [12..15] Scene JSON byte length (uint32 LE)
//   [16..19] Compiled Luau script byte length (uint32 LE)
//   [20..51] SHA-256 hex prefix / integrity digest (32 raw bytes)
//   [52..]   Manifest JSON | Scene JSON | Compiled Luau
struct CartridgeMetadata {
    std::string id;
    std::string title;
    std::string theme;
    uint32_t target_fps = 60;
    uint32_t dynamic_lights = 0;
    uint32_t gpu_particles = 0;
    uint32_t static_meshes = 0;
    uint32_t sprite_actors = 0;
    bool volumetric_fog = true;
    bool bokeh_dof = true;
    bool planar_water = false;
};

struct LoadedCartridge {
    uint32_t format_version = 0;
    std::string manifest_json;
    std::string scene_json;
    std::string luau_code;
    std::string sha256_hex;
    CartridgeMetadata meta;
};

class CartridgeLoader {
public:
    static bool load_from_file(const std::string& path, LoadedCartridge& out, std::string& err);
    static bool parse_bytes(const std::vector<uint8_t>& bytes, LoadedCartridge& out, std::string& err);
};

} // namespace adrenoforge
