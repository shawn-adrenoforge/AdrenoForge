#!/usr/bin/env node
import { execFileSync } from "node:child_process";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { transpileTsToLuau } from "./ts2luau.mjs";
import { validateCartridgeProject } from "./validator.mjs";
import { packCartridge } from "./packager.mjs";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "../..");
const RUNTIME_BIN = path.join(REPO_ROOT, "build", "adrenoforge_runtime");

const [cmd, target, extra] = process.argv.slice(2);

function usage() {
  console.log(`AdrenoForge CLI (v0.1) — Qualcomm Adreno 740 HD-2D AI-Native Engine
Usage:
  af validate <game-dir>            Validate schemas, Adreno GMEM budgets & TS->Luau types
  af compile  <file.ts>             Compile strict TypeScript gameplay script to --!strict Luau
  af pack     <game-dir> [out.agpak] Pack game project into binary .agpak virtual cartridge
  af run      <file.agpak>          Run cartridge on local C++20 Adreno 740 runtime simulator
`);
}

if (!cmd) {
  usage();
  process.exit(0);
}

if (cmd === "validate") {
  const res = validateCartridgeProject(path.resolve(target || "."));
  console.log(JSON.stringify({ ok: res.ok, errors: res.errors, warnings: res.warnings }, null, 2));
  process.exit(res.ok ? 0 : 1);
}

if (cmd === "compile") {
  const srcPath = path.resolve(target);
  const ts = fs.readFileSync(srcPath, "utf8");
  const res = transpileTsToLuau(ts, path.basename(srcPath));
  if (!res.ok) {
    console.error(res.errors.join("\n"));
    process.exit(1);
  }
  console.log(res.luau);
  process.exit(0);
}

if (cmd === "pack") {
  const gameDir = path.resolve(target || ".");
  const defaultOut = path.join(REPO_ROOT, "dist", `${path.basename(gameDir)}.agpak`);
  const outPath = extra ? path.resolve(extra) : defaultOut;
  const res = packCartridge(gameDir, outPath);
  console.log(JSON.stringify(res, null, 2));
  process.exit(res.ok ? 0 : 1);
}

if (cmd === "run") {
  if (!fs.existsSync(RUNTIME_BIN)) {
    console.error(`Runtime binary not built yet at ${RUNTIME_BIN}. Run cmake build first.`);
    process.exit(1);
  }
  const out = execFileSync(RUNTIME_BIN, ["--cartridge", path.resolve(target), "--frames", "120", "--simulate-combat"], {
    encoding: "utf8"
  });
  console.log(out);
  process.exit(0);
}

usage();
process.exit(2);
