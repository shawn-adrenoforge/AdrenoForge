import crypto from "node:crypto";
import fs from "node:fs";
import path from "node:path";
import { validateCartridgeProject } from "./validator.mjs";

/**
 * Packs a validated game directory into a binary .agpak Virtual Cartridge
 * directly readable by the C++20 adrenoforge_runtime binary.
 *
 * Binary layout (52-byte header):
 *   [0..3]   Magic "AGPK"
 *   [4..7]   Format version (uint32 LE = 1)
 *   [8..11]  Manifest JSON byte length (uint32 LE)
 *   [12..15] Scene JSON byte length (uint32 LE)
 *   [16..19] Compiled Luau byte length (uint32 LE)
 *   [20..51] SHA-256 raw 32-byte digest of (manifest || scene || luau)
 *   [52..]   Payload bytes
 */
export function packCartridge(gameDir, outPath) {
  const result = validateCartridgeProject(gameDir);
  if (!result.ok) {
    return { ok: false, errors: result.errors, warnings: result.warnings };
  }

  const manifestBuf = Buffer.from(JSON.stringify(result.manifest), "utf8");
  const sceneBuf = Buffer.from(JSON.stringify(result.scene), "utf8");
  const luauBuf = Buffer.from(result.compiledLuau, "utf8");

  const digest = crypto
    .createHash("sha256")
    .update(manifestBuf)
    .update(sceneBuf)
    .update(luauBuf)
    .digest();

  const header = Buffer.alloc(52);
  header.write("AGPK", 0, 4, "ascii");
  header.writeUInt32LE(1, 4);
  header.writeUInt32LE(manifestBuf.length, 8);
  header.writeUInt32LE(sceneBuf.length, 12);
  header.writeUInt32LE(luauBuf.length, 16);
  digest.copy(header, 20);

  const finalBuf = Buffer.concat([header, manifestBuf, sceneBuf, luauBuf]);
  fs.mkdirSync(path.dirname(outPath), { recursive: true });
  fs.writeFileSync(outPath, finalBuf);

  return {
    ok: true,
    outPath,
    bytes: finalBuf.length,
    sha256: digest.toString("hex"),
    cartridgeId: result.manifest.id,
    warnings: result.warnings
  };
}
