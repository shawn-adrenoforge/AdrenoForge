#pragma once

#include <cstdint>
#include <cstring>
#include <vector>

namespace adrenoforge {

// Zero-copy parser for official ARM astc-encoder (.astc) hardware-compressed textures
// Uploads directly to Qualcomm Adreno 740 VK_FORMAT_ASTC_4x4_UNORM_BLOCK with ZERO CPU decode!
struct AstcTextureData {
    uint32_t width = 0;
    uint32_t height = 0;
    uint8_t block_x = 4;
    uint8_t block_y = 4;
    const uint8_t* payload = nullptr;
    size_t payload_bytes = 0;
};

inline bool parse_astc_memory(const uint8_t* bytes, size_t len, AstcTextureData& out) {
    if (!bytes || len < 16) return false;
    // Official ARM ASTC magic: 0x13 0xAB 0xA1 0x5C
    if (bytes[0] != 0x13 || bytes[1] != 0xAB || bytes[2] != 0xA1 || bytes[3] != 0x5C) return false;
    out.block_x = bytes[4];
    out.block_y = bytes[5];
    uint8_t block_z = bytes[6];
    if (block_z != 1 || out.block_x == 0 || out.block_y == 0) return false;
    out.width  = static_cast<uint32_t>(bytes[7])  | (static_cast<uint32_t>(bytes[8])  << 8) | (static_cast<uint32_t>(bytes[9])  << 16);
    out.height = static_cast<uint32_t>(bytes[10]) | (static_cast<uint32_t>(bytes[11]) << 8) | (static_cast<uint32_t>(bytes[12]) << 16);
    uint32_t blocks_x = (out.width  + out.block_x - 1) / out.block_x;
    uint32_t blocks_y = (out.height + out.block_y - 1) / out.block_y;
    size_t expected = static_cast<size_t>(blocks_x) * static_cast<size_t>(blocks_y) * 16u;
    if (len < 16u + expected) return false;
    out.payload = bytes + 16;
    out.payload_bytes = expected;
    return true;
}

} // namespace adrenoforge
