import type { EntityHandle } from "../../../sdk/engine";

// Lantern Mist Shrine — 120Hz Eastern Folklore Parry Action (Strict TS -> Luau)
let parryWindow: number = 0;
let spiritGauge: number = 0;

export function onInit(): void {
  vfx.setWeather("spirit_fireflies", 0.9);
  audio.playBgm("bgm_bamboo_mist_guqin", 0.8);
  hud.setHealth(100, 100);
  hud.showBanner("红灯竹林 — 狐火破阵", 2.6);
}

function resolvePerfectParry(player: EntityHandle, phantom: EntityHandle): void {
  spiritGauge += 35;
  hud.setCombo(spiritGauge);
  audio.playSfx("sfx_blade_ring_parry", 1.0, 1.15);
  vfx.flashLight(player.x + 0.6, player.y + 1.0, player.z, 1.0, 0.28, 0.2, 9.0, 0.14);
  vfx.spawnBurst("crimson_spirit_sparks", player.x + 0.6, player.y + 0.8, player.z, 64);
  juice.hitstop(0.08);
  juice.cameraShake(0.38, 12.0);
  juice.hapticsPulse(0.85, 0.1);
  world.damageEntity(phantom.id, 42);
}

export function onUpdate(dt: number): void {
  const player: EntityHandle | undefined = world.findEntity("player");
  const phantom: EntityHandle | undefined = world.findEntity("phantom_boss");
  if (player === undefined) {
    return;
  }

  if (parryWindow > 0) {
    parryWindow -= dt;
  }

  world.moveEntity(player.id, input.axisX() * 6.8 * dt, 0, input.axisY() * 4.8 * dt);
  juice.cameraFollow(player.x, player.z);

  if (input.wasPressed("L1")) {
    parryWindow = 0.22;
    world.setEntityState(player.id, "parry_stance");
  }

  if (parryWindow > 0 && phantom !== undefined) {
    if (world.distance2D(player, phantom) < 3.0) {
      parryWindow = 0;
      resolvePerfectParry(player, phantom);
    }
  }
}
