import fs from "node:fs";
import path from "node:path";
import { transpileTsToLuau } from "./ts2luau.mjs";

const VALID_PRESETS = new Set([
  "cyberpunk_rain_neon",
  "fantasy_torch_crypt",
  "eastern_lantern_mist",
  "golden_dusk_ruins",
  "frozen_moonlit_peak",
  "emerald_forest_glade"
]);

const VALID_ROLES = new Set(["player", "enemy", "boss", "npc", "prop"]);

/**
 * Validates a cartridge project directory against AdrenoForge schemas,
 * Adreno 740 GMEM/lighting/particle budgets, and TS->Luau compilation rules.
 * @param {string} gameDir
 */
export function validateCartridgeProject(gameDir) {
  const errors = [];
  const warnings = [];

  const manifestPath = path.join(gameDir, "cartridge.json");
  if (!fs.existsSync(manifestPath)) {
    return { ok: false, errors: [`Missing cartridge.json in ${gameDir}`], warnings };
  }

  let manifest;
  try {
    manifest = JSON.parse(fs.readFileSync(manifestPath, "utf8"));
  } catch (e) {
    return { ok: false, errors: [`Invalid JSON in cartridge.json: ${e.message}`], warnings };
  }

  // Manifest required checks
  const reqManifest = ["id", "title", "version", "theme", "target_fps", "entry_scene", "entry_script", "controls", "sandbox"];
  for (const field of reqManifest) {
    if (manifest[field] === undefined) {
      errors.push(`cartridge.json: missing required field '${field}'`);
    }
  }
  if (manifest.id && !/^[a-z0-9-]+$/.test(manifest.id)) {
    errors.push(`cartridge.json: id '${manifest.id}' must match ^[a-z0-9-]+$`);
  }
  if (manifest.target_fps !== 60 && manifest.target_fps !== 120) {
    errors.push(`cartridge.json: target_fps must be 60 or 120 (got ${manifest.target_fps})`);
  }
  if (manifest.sandbox) {
    if (manifest.sandbox.max_memory_mb < 32 || manifest.sandbox.max_memory_mb > 512) {
      errors.push(`cartridge.json: sandbox.max_memory_mb out of [32..512]`);
    }
  }

  // Validate entry scene
  const scenePath = path.join(gameDir, manifest.entry_scene || "");
  let scene = null;
  if (!fs.existsSync(scenePath)) {
    errors.push(`Missing entry_scene file: ${manifest.entry_scene}`);
  } else {
    try {
      scene = JSON.parse(fs.readFileSync(scenePath, "utf8"));
    } catch (e) {
      errors.push(`Invalid JSON in ${manifest.entry_scene}: ${e.message}`);
    }
  }

  if (scene) {
    if (!VALID_PRESETS.has(scene.lighting_preset)) {
      errors.push(`scene: invalid lighting_preset '${scene.lighting_preset}'`);
    }
    if (scene.ppu !== 16 && scene.ppu !== 32) {
      errors.push(`scene: ppu must be strictly 16 or 32 for coherent HD-2D pixel density`);
    }

    const rb = scene.render_budget || {};
    if ((rb.dynamic_lights ?? 0) > 128) {
      errors.push(`scene: dynamic_lights (${rb.dynamic_lights}) exceeds Adreno 740 GMEM subpass limit of 128`);
    }
    if ((rb.gpu_particles ?? 0) > 65536) {
      errors.push(`scene: gpu_particles (${rb.gpu_particles}) exceeds Compute Shader budget of 65536`);
    }
    if (manifest.target_fps === 120 && rb.planar_water_reflection && (rb.dynamic_lights ?? 0) > 100) {
      warnings.push("120Hz + planar water + >100 dynamic lights: VRS thermal scaling will engage automatically on Adreno 740");
    }

    if (!Array.isArray(scene.tiles) || scene.tiles.length === 0) {
      errors.push("scene: must contain at least 1 modular 3D tile");
    }
    if (!Array.isArray(scene.actors) || scene.actors.length === 0) {
      errors.push("scene: must contain at least 1 sprite actor");
    } else {
      const hasPlayer = scene.actors.some((a) => a.role === "player");
      if (!hasPlayer) errors.push("scene: missing an actor with role 'player'");
      for (const a of scene.actors) {
        if (!VALID_ROLES.has(a.role)) {
          errors.push(`scene: invalid actor role '${a.role}' for actor '${a.id}'`);
        }
      }
    }
    if (!Array.isArray(scene.lights) || scene.lights.length === 0 || scene.lights.length > 128) {
      errors.push("scene: lights array must contain 1..128 point lights");
    }
  }

  // Validate & transpile entry TypeScript script
  const scriptPath = path.join(gameDir, manifest.entry_script || "");
  let compiledLuau = "";
  if (!fs.existsSync(scriptPath)) {
    errors.push(`Missing entry_script file: ${manifest.entry_script}`);
  } else {
    const tsCode = fs.readFileSync(scriptPath, "utf8");
    const res = transpileTsToLuau(tsCode, manifest.entry_script);
    if (!res.ok) {
      errors.push(...res.errors);
    } else {
      compiledLuau = res.luau;
      if (!res.exports.includes("onInit") || !res.exports.includes("onUpdate")) {
        errors.push(`${manifest.entry_script}: must export both onInit() and onUpdate(dt: number)`);
      }
    }
  }

  return {
    ok: errors.length === 0,
    manifest,
    scene,
    compiledLuau,
    errors,
    warnings
  };
}
