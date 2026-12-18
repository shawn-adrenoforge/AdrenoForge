--!strict
-- AdrenoForge Engine — Luau Runtime Type Declarations (v0.1)
-- Executed inside ARM64 Native-Codegen Luau Sandbox on Qualcomm Adreno handhelds.

export type Vec2 = { x: number, y: number }
export type Vec3 = { x: number, y: number, z: number }

export type EntityHandle = {
    id: string,
    x: number,
    y: number,
    z: number,
    hp: number,
    maxHp: number,
    facing: number,
    state: string,
}

declare world: {
    spawnSprite: (id: string, assetId: string, x: number, y: number, z: number) -> EntityHandle,
    findEntity: (id: string) -> EntityHandle?,
    moveEntity: (id: string, dx: number, dy: number, dz: number) -> (),
    setEntityState: (id: string, state: string) -> (),
    damageEntity: (id: string, amount: number) -> number,
    distance2D: (a: EntityHandle, b: EntityHandle) -> number,
}

declare input: {
    axisX: () -> number,
    axisY: () -> number,
    isDown: (btn: string) -> boolean,
    wasPressed: (btn: string) -> boolean,
    buffer: (action: string, windowSec: number) -> (),
    consumeBuffer: (action: string) -> boolean,
    refreshCoyote: (entityId: string, durationSec: number) -> (),
    canCoyoteJump: (entityId: string) -> boolean,
}

declare juice: {
    hitstop: (durationSec: number) -> (),
    cameraShake: (intensity: number, decay: number) -> (),
    cameraFollow: (x: number, y: number) -> (),
    hapticsPulse: (intensity: number, durationSec: number) -> (),
}

declare vfx: {
    spawnBurst: (presetId: string, x: number, y: number, z: number, count: number) -> (),
    flashLight: (x: number, y: number, z: number, r: number, g: number, b: number, intensity: number, durationSec: number) -> (),
    setWeather: (presetId: string, intensity: number) -> (),
}

declare audio: {
    playSfx: (assetId: string, volume: number, pitch: number) -> (),
    playBgm: (assetId: string, volume: number) -> (),
}

declare hud: {
    setHealth: (current: number, max: number) -> (),
    setCombo: (count: number) -> (),
    showBanner: (text: string, durationSec: number) -> (),
}
