import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { transpileTsToLuau } from "../src/ts2luau.mjs";
import { validateCartridgeProject } from "../src/validator.mjs";
import { packCartridge } from "../src/packager.mjs";
import { handleRpcMessage } from "../src/mcp_server.mjs";
import { validateSkills } from "../src/validate_skills.mjs";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "../..");
const RUNTIME_BIN = path.join(REPO_ROOT, "build", "adrenoforge_runtime");

console.log("=== AdrenoForge End-to-End Verification Suite ===\n");

// 1. TS -> Luau Transpiler safety tests
{
  const bad = transpileTsToLuau(`const x: any = eval("1+1");`, "bad.ts");
  assert.equal(bad.ok, false, "Must reject eval() and any");
  assert.ok(bad.errors.length >= 2);
  console.log("[PASS] ts2luau sandbox & strict-type rejection");
}

// 2. Validate, compile, pack, and execute ALL 3 Flagship HD-2D Demos on C++20 Runtime
const demoNames = ["neon-rain-harbor", "ember-crypt-rogue", "lantern-mist-shrine"];
const packedPaths = [];

for (const name of demoNames) {
  const dir = path.join(REPO_ROOT, "demos", name);
  const val = validateCartridgeProject(dir);
  assert.equal(val.ok, true, `Validation failed for ${name}: ${val.errors.join("; ")}`);
  assert.ok(val.compiledLuau.startsWith("--!strict"), `Compiled Luau must start with --!strict`);
  assert.ok(val.compiledLuau.includes("onInit = onInit"), `Must export onInit`);
  assert.ok(val.compiledLuau.includes("onUpdate = onUpdate"), `Must export onUpdate`);

  const outPak = path.join(REPO_ROOT, "dist", `${name}.agpak`);
  const packed = packCartridge(dir, outPak);
  assert.equal(packed.ok, true, `Packing failed for ${name}`);
  assert.ok(fs.existsSync(outPak), `Missing .agpak output for ${name}`);
  packedPaths.push(outPak);

  const rawOut = execFileSync(RUNTIME_BIN, ["--cartridge", outPak, "--frames", "120", "--simulate-combat"], {
    encoding: "utf8"
  });
  const report = JSON.parse(rawOut);
  assert.equal(report.cartridge_id, name);
  assert.equal(report.adreno_telemetry.gmem_resident_pass, true);
  assert.equal(report.adreno_telemetry.within_frame_budget, true, `${name} exceeded Adreno 740 frame budget!`);
  assert.ok(report.adreno_telemetry.estimated_ddr_saved_pct >= 55.0, `${name} DDR savings too low`);

  console.log(
    `[PASS] Demo '${name}' | ${packed.bytes}B .agpak | ` +
    `${report.adreno_telemetry.gpu_frame_ms}ms GPU (target ${report.target_fps}fps) | ` +
    `GMEM DDR saved ${report.adreno_telemetry.estimated_ddr_saved_pct}% | ` +
    `${report.adreno_telemetry.active_lights} lights / ${report.adreno_telemetry.active_particles} particles`
  );
}

// 3. MCP JSON-RPC 2.0 protocol end-to-end tests
{
  const initResp = handleRpcMessage({ jsonrpc: "2.0", id: 1, method: "initialize" });
  assert.equal(initResp.result.serverInfo.name, "adrenoforge-mcp");

  const listResp = handleRpcMessage({ jsonrpc: "2.0", id: 2, method: "tools/list" });
  assert.equal(listResp.result.tools.length, 6);

  const searchResp = handleRpcMessage({
    jsonrpc: "2.0",
    id: 3,
    method: "tools/call",
    params: { name: "asset_catalog_search", arguments: { theme: "eastern_lantern_mist" } }
  });
  const parsedSearch = JSON.parse(searchResp.result.content[0].text);
  assert.equal(parsedSearch.count, 5);

  const reloadResp = handleRpcMessage({
    jsonrpc: "2.0",
    id: 4,
    method: "tools/call",
    params: {
      name: "device_hot_reload",
      arguments: { game_dir: path.join(REPO_ROOT, "demos", "neon-rain-harbor") }
    }
  });
  const parsedReload = JSON.parse(reloadResp.result.content[0].text);
  assert.equal(parsedReload.ok, true);

  console.log("[PASS] MCP JSON-RPC 2.0 server (initialize, tools/list, asset_catalog_search, device_hot_reload)");
}

// 4. Multi-Genre Skills Ecosystem validation (frontmatter, links, router coverage)
{
  const sk = validateSkills(REPO_ROOT);
  assert.equal(sk.ok, true, `Skills validation failed: ${sk.errors.join("; ")}`);
  assert.equal(sk.byLayer.genre.length, 12, "Must cover all 12 handheld genres");
  console.log(
    `[PASS] Skills Ecosystem v2.0 (${sk.count} skills: ${sk.byLayer.router.length} router, ` +
    `${sk.byLayer.engine.length} engine, ${sk.byLayer.discipline.length} disciplines, ` +
    `${sk.byLayer.genre.length} genres, ${sk.byLayer.workflow.length} workflows)`
  );
}

console.log("\nALL TESTS PASSED!");
