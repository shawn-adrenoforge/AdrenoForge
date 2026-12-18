import type { EntityHandle } from "../../../sdk/engine";

// Ember Crypt Rogue — Fantasy Torchlight HD-2D Roguelike (Strict TS -> Luau)
let novaCooldown: number = 0;
let bossTelegraphTimer: number = 2.0;

export function onInit(): void {
  vfx.setWeather("floating_embers", 0.85);
  audio.playBgm("bgm_ember_crypt", 0.7);
  hud.setHealth(120, 120);
  hud.showBanner("DEPTH I — BONE WARDEN SANCTUM", 2.8);
}

export function onUpdate(dt: number): void {
  const player: EntityHandle | undefined = world.findEntity("player");
  const boss: EntityHandle | undefined = world.findEntity("boss_warden");
  if (player === undefined) {
    return;
  }

  if (novaCooldown > 0) {
    novaCooldown -= dt;
  }

  world.moveEntity(player.id, input.axisX() * 5.8 * dt, 0, input.axisY() * 4.5 * dt);
  juice.cameraFollow(player.x, player.z);

  if (input.wasPressed("Y") && novaCooldown <= 0) {
    novaCooldown = 3.0;
    audio.playSfx("sfx_ember_nova", 1.0, 0.95);
    vfx.spawnBurst("fire_nova_ring", player.x, player.y + 0.5, player.z, 96);
    vfx.flashLight(player.x, player.y + 1.2, player.z, 1.0, 0.45, 0.1, 8.5, 0.22);
    juice.hitstop(0.07);
    juice.cameraShake(0.45, 8.5);
    juice.hapticsPulse(0.9, 0.14);

    if (boss !== undefined && world.distance2D(player, boss) < 4.5) {
      world.damageEntity(boss.id, 65);
    }
  }

  if (boss !== undefined) {
    bossTelegraphTimer -= dt;
    if (bossTelegraphTimer <= 0) {
      bossTelegraphTimer = 3.2;
      world.setEntityState(boss.id, "telegraph_slam");
      vfx.flashLight(boss.x, boss.y + 1.5, boss.z, 0.72, 0.2, 1.0, 6.0, 0.35);
    }
  }
}
