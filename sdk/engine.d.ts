/**
 * AdrenoForge Engine — Strict TypeScript API Contract (v0.2 HD 2.5D Action)
 * Compiled directly to --!strict Luau bytecode for Qualcomm Adreno handhelds.
 * AI Agents MUST only call APIs declared in this contract.
 */

export interface Vec2 { x: number; y: number; }
export interface Vec3 { x: number; y: number; z: number; }

export type GamepadButton =
  | "A" | "B" | "X" | "Y" | "L1" | "R1" | "L2" | "R2"
  | "DpadUp" | "DpadDown" | "DpadLeft" | "DpadRight" | "Start" | "Select";

export interface EntityHandle {
  id: string;
  x: number;
  y: number;
  z: number;
  hp: number;
  maxHp: number;
  facing: number;
  state: string;
}

export declare const world: {
  spawnSprite(id: string, assetId: string, x: number, y: number, z: number): EntityHandle;
  removeEntity(id: string): void;
  clearEntities(): void;
  findEntity(id: string): EntityHandle | undefined;
  moveEntity(id: string, dx: number, dy: number, dz: number): void;
  setEntityPos(id: string, x: number, y: number, z: number): void;
  setEntityFacing(id: string, facing: number): void;
  setEntityHealth(id: string, hp: number, maxHp: number): void;
  setEntityVisual(id: string, frameIdx: number, hitFlash: number, telegraph: number, scale: number): void;
  setEntityState(id: string, state: string): void;
  damageEntity(id: string, amount: number): number;
  distance2D(a: EntityHandle, b: EntityHandle): number;
  knockbackEntity(id: string, impulseX: number): void;
  applyImpulse(x: number, y: number, radius: number, pushDir: number, dmg: number): number;
  heroPhysicsStep(dt: number, axisX: number, jumpPressed: boolean, dashVel: number, airCleave: boolean): number;
  spawnRigidBox(x: number, y: number, z: number, hx: number, hy: number, hz: number, mass?: number): number;
  spawnFuelBarrel(x: number, y: number, z: number): number;
  raycastGround(x: number, y: number, z: number): number;
  setCombatPose(id: string, action: number, progress: number): void;
  launchEntity(id: string, vx: number, vy: number, hitstun: number, groundBounce: boolean, recoilType?: number): void;
  knockbackHero(vx: number, vy: number): void;
  spawnRagdollKO(x: number, y: number, z: number, vx: number, vy: number, etype: number): void;
  ecsCount(): number;
};

export interface NavWaypoint {
  x: number;
  y: number;
  z: number;
  waypoints: number;
}

export declare const nav: {
  polyCount(): number;
  findPath(sx: number, sy: number, sz: number, tx: number, ty: number, tz: number): NavWaypoint | undefined;
};

export declare const input: {
  axisX(): number;
  axisY(): number;
  isDown(btn: GamepadButton): boolean;
  wasPressed(btn: GamepadButton): boolean;
  buffer(action: string, windowSec: number): void;
  consumeBuffer(action: string): boolean;
  refreshCoyote(entityId: string, durationSec: number): void;
  canCoyoteJump(entityId: string): boolean;
};

export declare const juice: {
  hitstop(durationSec: number): void;
  cameraShake(intensity: number, decay: number): void;
  cameraFollow(x: number, y: number): void;
  hapticsPulse(intensity: number, durationSec: number): void;
};

export declare const vfx: {
  spawnBurst(presetId: string, x: number, y: number, z: number, count: number): void;
  flashLight(x: number, y: number, z: number, r: number, g: number, b: number, intensity: number, durationSec: number): void;
  spawnBeam(x0: number, y0: number, x1: number, y1: number, r: number, g: number, b: number, ttl: number): void;
  parryRing(x: number, y: number): void;
  dashGhost(x: number): void;
  impactBurst(x: number, y: number, z: number, dirX: number, dirY: number, heavy: boolean): void;
  setWeather(presetId: string, intensity: number): void;
};

export declare const audio: {
  playSfx(assetId: string, volume: number, pitch: number): void;
  playBgm(assetId: string, volume: number): void;
  setBgmIntensity(level: number): void;
};

export declare const hud: {
  setHealth(current: number, max: number): void;
  setEnergy(current: number, max: number): void;
  setCombo(count: number): void;
  setWave(current: number, total: number): void;
  setBoss(name: string, hp: number, maxHp: number, posture: number, maxPosture: number, phase: number): void;
  setGameMode(mode: string, clearTime: number, maxCombo: number, parryCount: number): void;
  showBanner(text: string, durationSec: number): void;
};
