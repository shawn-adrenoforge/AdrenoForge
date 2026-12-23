// Neon Pulse Dash — 18-Level 3D Action-Rhythm Cartridge Script (Strict TS -> Luau ARM64-JIT)
// Syncs stage progression, beat combo telemetry, and haptic cues with the 120Hz Vulkan/Jolt runtime.

let elapsedSec: number = 0;
let activeStage: number = 1;
let activeBpm: number = 110;
let beatCounter: number = 0;
let stageScore: number = 0;
let comboRank: number = 1;
let lastBeatIndex: number = -1;

function stageBpmFor(stage: number): number {
  if (stage === 1) {
    return 110;
  }
  if (stage === 2) {
    return 118;
  }
  if (stage === 3) {
    return 124;
  }
  if (stage === 4) {
    return 126;
  }
  if (stage === 5) {
    return 130;
  }
  if (stage === 6) {
    return 134;
  }
  if (stage === 7) {
    return 132;
  }
  if (stage === 8) {
    return 138;
  }
  if (stage === 9) {
    return 142;
  }
  if (stage === 10) {
    return 144;
  }
  if (stage === 11) {
    return 148;
  }
  if (stage === 12) {
    return 152;
  }
  if (stage === 13) {
    return 155;
  }
  if (stage === 14) {
    return 160;
  }
  if (stage === 15) {
    return 166;
  }
  if (stage === 16) {
    return 168;
  }
  if (stage === 17) {
    return 172;
  }
  return 176;
}

export function onInit(): void {
  elapsedSec = 0;
  activeStage = 1;
  activeBpm = stageBpmFor(activeStage);
  beatCounter = 0;
  stageScore = 0;
  comboRank = 1;
  lastBeatIndex = -1;
  hud.showBanner("NEON PULSE DASH // LV.01 NEON AWAKENING · 110 BPM", 2.8);
  hud.setCombo(1);
}

export function onUpdate(dt: number): void {
  elapsedSec += dt;
  const beatsPerSec: number = activeBpm / 60.0;
  const curBeat: number = Math.floor(elapsedSec * beatsPerSec);
  if (curBeat > lastBeatIndex) {
    lastBeatIndex = curBeat;
    beatCounter += 1;
    stageScore += 10 * comboRank;
  }

  if (input.wasPressed("DpadRight")) {
    activeStage += 1;
    if (activeStage > 18) {
      activeStage = 1;
    }
    activeBpm = stageBpmFor(activeStage);
    elapsedSec = 0;
    lastBeatIndex = -1;
  }
  if (input.wasPressed("DpadLeft")) {
    activeStage -= 1;
    if (activeStage < 1) {
      activeStage = 18;
    }
    activeBpm = stageBpmFor(activeStage);
    elapsedSec = 0;
    lastBeatIndex = -1;
  }

  if (input.wasPressed("R2") || input.wasPressed("Y")) {
    comboRank += 1;
    if (comboRank > 8) {
      comboRank = 8;
    }
    hud.setCombo(comboRank);
    juice.cameraShake(0.24, 0.14);
  }
}
