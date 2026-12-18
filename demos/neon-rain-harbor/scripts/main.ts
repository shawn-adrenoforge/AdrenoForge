import type { EntityHandle, NavWaypoint } from "../../../sdk/engine";

// Neon Rain Harbor V3 — True 3D PBR + 2K Shadows + Real Physics Action Game (Strict TS -> Luau ARM64-JIT)
// Controls: Stick/Dpad = Move | [A] Jump/Double Jump | [X] 3-Hit Slash / Air Cleave | [B] Dash | [L1] Parry | [Y] Overdrive

let runTime: number = 0;
let gameEnded: boolean = false;
let currentWave: number = 1;
let waveClearDelay: number = 0;

let playerHp: number = 100;
let playerMaxHp: number = 100;
let energy: number = 1;
let energyCharge: number = 0;
let comboCount: number = 0;
let maxCombo: number = 0;
let comboDecay: number = 0;
let parryCount: number = 0;

let slashComboStep: number = 0;
let slashAnimTimer: number = 0;
let slashAnimDur: number = 0.34;
let slashAction: number = 0;
let slashCooldown: number = 0;
let comboStepResetTimer: number = 0;
let pendingAtkActive: boolean = false;
let pendingAtkStep: number = 0;
let pendingAtkDelay: number = 0;
let pendingAtkAir: boolean = false;
let airJuggleCount: number = 0;
let dashCooldown: number = 0;
let dashAnimTimer: number = 0;
let invulnTimer: number = 0;
let parryWindow: number = 0;
let parryCooldown: number = 0;
let parryAnimTimer: number = 0;
let overdriveTimer: number = 0;
let animClock: number = 0;

// 4-slot enemy pool (0=Drone-X, 1=Riot Enforcer, 2=Blink Assassin, 3=Boss SHOGUN-MK4)
let e0Alive: boolean = false;
let e0Type: number = 0;
let e0Hp: number = 0;
let e0MaxHp: number = 1;
let e0Posture: number = 0;
let e0Stun: number = 0;
let e0AtkTimer: number = 1.5;
let e0Telegraph: number = 0;
let e0HitFlash: number = 0;

let e1Alive: boolean = false;
let e1Type: number = 1;
let e1Hp: number = 0;
let e1MaxHp: number = 1;
let e1Posture: number = 0;
let e1Stun: number = 0;
let e1AtkTimer: number = 2.0;
let e1Telegraph: number = 0;
let e1HitFlash: number = 0;

let e2Alive: boolean = false;
let e2Type: number = 2;
let e2Hp: number = 0;
let e2MaxHp: number = 1;
let e2Posture: number = 0;
let e2Stun: number = 0;
let e2AtkTimer: number = 2.4;
let e2Telegraph: number = 0;
let e2HitFlash: number = 0;

let e3Alive: boolean = false;
let e3Type: number = 3;
let e3Hp: number = 0;
let e3MaxHp: number = 420;
let e3Posture: number = 0;
let e3Stun: number = 0;
let e3AtkTimer: number = 1.8;
let e3Telegraph: number = 0;
let e3HitFlash: number = 0;
let bossPhase: number = 1;
let bossLightningTimer: number = 3.2;
let bossLightningWarn: number = 0;
let bossLightningX: number = 0;

let medPickupActive: boolean = false;
let medPickupX: number = 0;
let batPickupActive: boolean = false;
let batPickupX: number = 0;

function addEnergy(delta: number): void {
  energy += delta;
  if (energy > 3) {
    energy = 3;
  }
  hud.setEnergy(energy, 3);
}

function addCombo(amount: number): void {
  comboCount += amount;
  if (comboCount > maxCombo) {
    maxCombo = comboCount;
  }
  comboDecay = 4.2;
  hud.setCombo(comboCount);
}

function spawnPickup(isMed: boolean, x: number): void {
  if (isMed) {
    medPickupActive = true;
    medPickupX = x;
    world.spawnSprite("pickup_med", "pickup_med_cell", x, 0.2, 0.2);
  } else {
    batPickupActive = true;
    batPickupX = x;
    world.spawnSprite("pickup_bat", "pickup_battery", x, 0.2, 0.2);
  }
}

function setEnemySlot(slot: number, etype: number, hp: number, atk: number, x: number, y: number, sc: number): void {
  let id: string = "e0";
  if (slot === 1) {
    id = "e1";
  } else if (slot === 2) {
    id = "e2";
  } else if (slot === 3) {
    id = "e3";
  }

  if (slot === 0) {
    e0Alive = true;
    e0Type = etype;
    e0Hp = hp;
    e0MaxHp = hp;
    e0Posture = 0;
    e0Stun = 0;
    e0AtkTimer = atk;
    e0Telegraph = 0;
    e0HitFlash = 0;
  } else if (slot === 1) {
    e1Alive = true;
    e1Type = etype;
    e1Hp = hp;
    e1MaxHp = hp;
    e1Posture = 0;
    e1Stun = 0;
    e1AtkTimer = atk;
    e1Telegraph = 0;
    e1HitFlash = 0;
  } else if (slot === 2) {
    e2Alive = true;
    e2Type = etype;
    e2Hp = hp;
    e2MaxHp = hp;
    e2Posture = 0;
    e2Stun = 0;
    e2AtkTimer = atk;
    e2Telegraph = 0;
    e2HitFlash = 0;
  } else {
    e3Alive = true;
    e3Type = etype;
    e3Hp = hp;
    e3MaxHp = hp;
    e3Posture = 0;
    e3Stun = 0;
    e3AtkTimer = atk;
    e3Telegraph = 0;
    e3HitFlash = 0;
  }

  world.spawnSprite(id, "enemy_hd", x, y, 0.2);
  world.setEntityHealth(id, hp, hp);
  world.setEntityVisual(id, etype, 0, 0, sc);
}

function spawnWave(wave: number): void {
  currentWave = wave;
  hud.setWave(wave, 4);
  e0Alive = false;
  e1Alive = false;
  e2Alive = false;
  e3Alive = false;
  world.removeEntity("e0");
  world.removeEntity("e1");
  world.removeEntity("e2");
  world.removeEntity("e3");

  if (wave === 1) {
    hud.setBoss("", 0, 0, 0, 100, 1);
    hud.showBanner("WAVE 1 // [X]四段格斗连招: 居合斩→反手撩→升龙挑空→霸王重劈砸地!", 3.4);
    setEnemySlot(0, 2, 185, 2.0, 1.4, 0.0, 0.96);
    setEnemySlot(1, 1, 155, 2.5, 5.4, 0.0, 1.0);
    setEnemySlot(2, 0, 60, 2.8, -4.8, 2.35, 0.95);
  } else if (wave === 2) {
    hud.setBoss("", 0, 0, 0, 100, 1);
    hud.showBanner("WAVE 2 // 霓虹伏击 · 注意刺客瞬移紫光弹反!", 2.8);
    setEnemySlot(0, 2, 125, 1.4, 4.6, 0.0, 0.96);
    setEnemySlot(1, 2, 125, 2.2, -4.8, 0.0, 0.96);
    setEnemySlot(2, 0, 65, 2.5, 2.0, 2.55, 0.95);
  } else if (wave === 3) {
    hud.setBoss("", 0, 0, 0, 100, 1);
    hud.showBanner("WAVE 3 // 精英混战 · 蓄满能量迎战机甲将军!", 2.8);
    setEnemySlot(0, 1, 165, 1.7, 4.4, 0.0, 1.02);
    setEnemySlot(1, 1, 165, 2.4, -4.8, 0.0, 1.02);
    setEnemySlot(2, 2, 130, 1.9, 6.2, 0.0, 0.98);
  } else {
    bossPhase = 1;
    bossLightningTimer = 2.8;
    bossLightningWarn = 0;
    setEnemySlot(3, 3, 420, 1.5, 4.8, 0.0, 1.08);
    hud.setBoss("SHOGUN-MK4", 420, 420, 0, 100, 1);
    hud.showBanner("BOSS WARNING // SHOGUN-MK4 机甲武士降临!", 3.2);
    audio.playSfx("sfx_overdrive", 0.9, 0.72);
    juice.cameraShake(0.45, 7.0);
    juice.hapticsPulse(0.85, 0.12);
  }
}

export function onInit(): void {
  runTime = 0;
  gameEnded = false;
  waveClearDelay = 0;
  playerHp = 100;
  playerMaxHp = 100;
  energy = 1;
  energyCharge = 0;
  comboCount = 0;
  maxCombo = 0;
  comboDecay = 0;
  parryCount = 0;
  slashComboStep = 0;
  slashAnimTimer = 0;
  slashAnimDur = 0.34;
  slashAction = 0;
  slashCooldown = 0;
  comboStepResetTimer = 0;
  pendingAtkActive = false;
  pendingAtkStep = 0;
  pendingAtkDelay = 0;
  pendingAtkAir = false;
  airJuggleCount = 0;
  dashCooldown = 0;
  dashAnimTimer = 0;
  invulnTimer = 0;
  parryWindow = 0;
  parryCooldown = 0;
  parryAnimTimer = 0;
  overdriveTimer = 0;
  animClock = 0;
  medPickupActive = false;
  batPickupActive = false;

  world.clearEntities();
  world.spawnSprite("player", "hero_kai09", -2.8, 0.0, 0.2);
  world.setEntityHealth("player", 100, 100);
  world.setEntityFacing("player", 1);
  world.setEntityVisual("player", 0, 0, 0, 1.0);

  vfx.setWeather("heavy_neon_rain", 1.0);
  audio.playBgm("bgm_neon_harbor", 0.78);
  audio.setBgmIntensity(1);
  hud.setHealth(100, 100);
  hud.setEnergy(1, 3);
  hud.setCombo(0);
  spawnWave(1);
}

function damagePlayer(rawDmg: number, attackerId: string, attackerX: number, isProjectile: boolean): void {
  const player: EntityHandle | undefined = world.findEntity("player");
  if (player === undefined || gameEnded) {
    return;
  }

  if (parryWindow > 0) {
    parryCount++;
    parryWindow = 0;
    parryAnimTimer = 0.28;
    invulnTimer = 0.35;
    addCombo(4);
    addEnergy(1);
    audio.playSfx("sfx_perfect_parry", 1.0, 1.08);
    vfx.parryRing(player.x + player.facing * 0.85, 1.55);
    vfx.flashLight(player.x + player.facing * 0.8, 1.5, 0.4, 1.0, 0.88, 0.35, 9.0, 0.16);
    juice.hitstop(0.075);
    juice.cameraShake(0.42, 10.0);
    juice.hapticsPulse(0.95, 0.10);
    hud.showBanner("PERFECT PARRY! +1 ENERGY", 1.2);

    if (isProjectile) {
      vfx.spawnBeam(player.x, 1.5, attackerX, 2.3, 0.25, 0.98, 1.0, 0.22);
      if (attackerId === "e0" && e0Alive) {
        e0Hp = 0;
      }
      if (attackerId === "e1" && e1Alive) {
        e1Hp = 0;
      }
      if (attackerId === "e2" && e2Alive) {
        e2Hp = 0;
      }
    } else {
      let pDir: number = 1;
      if (attackerX < player.x) {
        pDir = -1;
      }
      world.knockbackEntity(attackerId, pDir * 11.5);
      if (attackerId === "e0" && e0Alive) {
        e0Posture += 50;
        e0Stun = 1.4;
        e0HitFlash = 1.0;
      }
      if (attackerId === "e1" && e1Alive) {
        e1Posture += 50;
        e1Stun = 1.4;
        e1HitFlash = 1.0;
      }
      if (attackerId === "e2" && e2Alive) {
        e2Posture += 55;
        e2Stun = 1.5;
        e2HitFlash = 1.0;
      }
      if (attackerId === "e3" && e3Alive) {
        e3Posture += 38;
        e3HitFlash = 1.0;
        if (e3Posture >= 100) {
          e3Posture = 100;
          e3Stun = 2.6;
          hud.showBanner("BOSS POSTURE BROKEN! 2X CRIT!", 2.2);
          audio.playSfx("sfx_overdrive", 0.95, 1.25);
        }
      }
    }
    return;
  }

  if (invulnTimer > 0) {
    return;
  }

  playerHp -= rawDmg;
  if (playerHp < 0) {
    playerHp = 0;
  }
  invulnTimer = 0.55;
  comboCount = 0;
  hud.setCombo(0);
  hud.setHealth(playerHp, playerMaxHp);
  let hurtDir: number = -1;
  if (attackerX < player.x) {
    hurtDir = 1;
  }
  world.knockbackHero(hurtDir * 10.5, 5.2);
  audio.playSfx("sfx_hurt", 0.95, 0.95);
  juice.hitstop(0.065);
  juice.cameraShake(0.48, 9.0);
  juice.hapticsPulse(0.90, 0.11);
  world.setEntityVisual("player", 0, 1.0, 0, 1.0);

  if (playerHp <= 0) {
    gameEnded = true;
    hud.setGameMode("DEFEAT", runTime, maxCombo, parryCount);
    hud.showBanner("SYSTEM OFFLINE // 按 [A] 瞬时重开", 9.0);
  }
}

function hitEnemySlot(slot: number, dmg: number, postureDmg: number, originX: number, facing: number, ignoreShield: boolean, reach: number, knockX: number, launchY: number, groundBounce: boolean): boolean {
  let id: string = "e0";
  let alive: boolean = e0Alive;
  let etype: number = e0Type;
  let stun: number = e0Stun;
  if (slot === 1) {
    id = "e1";
    alive = e1Alive;
    etype = e1Type;
    stun = e1Stun;
  } else if (slot === 2) {
    id = "e2";
    alive = e2Alive;
    etype = e2Type;
    stun = e2Stun;
  } else if (slot === 3) {
    id = "e3";
    alive = e3Alive;
    etype = e3Type;
    stun = e3Stun;
  }
  if (!alive) {
    return false;
  }

  const ent: EntityHandle | undefined = world.findEntity(id);
  if (ent === undefined) {
    return false;
  }

  const signedDx: number = ent.x - originX;
  const dx: number = Math.abs(signedDx);
  if (dx > reach) {
    return false;
  }
  // Directional front hitbox for melee slashes (so slashing air behind you never hits!)
  if (!ignoreShield && facing !== 0) {
    if (signedDx * facing < -0.75) {
      return false;
    }
  }

  let finalDmg: number = dmg;
  let actualKnockX: number = knockX;
  let actualLaunchY: number = launchY;
  let actualBounce: boolean = groundBounce;
  let recoilType: number = 0;
  let hitStunDur: number = 0.50;
  if (actualBounce) {
    recoilType = 2;
    hitStunDur = 1.05;
  } else if (actualLaunchY > 5.0) {
    recoilType = 1;
    hitStunDur = 1.05;
  }

  let kDir: number = 1;
  if (ent.x < originX) {
    kDir = -1;
  }

  if (etype === 1 && !ignoreShield && stun <= 0 && ent.y < 0.25) {
    const playerInFront: boolean = (ent.facing < 0 && originX < ent.x) || (ent.facing > 0 && originX > ent.x);
    if (playerInFront) {
      finalDmg = dmg * 0.22;
      actualKnockX = knockX * 0.30;
      actualLaunchY = 0;
      actualBounce = false;
      recoilType = 0;
      hitStunDur = 0.20;
      audio.playSfx("sfx_guard_clang", 0.96, 1.06);
      vfx.impactBurst(ent.x + ent.facing * 0.65, ent.y + 1.25, ent.z + 0.35, -kDir, 0.25, false);
      world.knockbackHero(-kDir * 4.4, 0.0);
      hud.showBanner("正面护盾铿锵格挡! 用第4段重劈破盾 / [B]冲刺绕背 / [L1]弹反!", 1.45);
    }
  }
  if (stun > 0 || ent.y > 0.35) {
    finalDmg = finalDmg * 1.65;
  }

  if (etype === 3) {
    actualKnockX = actualKnockX * 0.42;
    actualLaunchY = actualLaunchY * 0.45;
  }
  // If enemy is ALREADY juggled in mid-air and struck again, pop them back up for KOF/DMC air-juggle!
  if (ent.y > 0.35 && !actualBounce && actualLaunchY < 6.5) {
    actualLaunchY = 8.2;
    recoilType = 1;
  }

  world.launchEntity(id, kDir * actualKnockX, actualLaunchY, hitStunDur, actualBounce, recoilType);

  if (slot === 0) {
    e0Hp -= finalDmg;
    e0Posture += postureDmg;
    e0HitFlash = 1.0;
    if (e0Stun < hitStunDur) {
      e0Stun = hitStunDur;
    }
  } else if (slot === 1) {
    e1Hp -= finalDmg;
    e1Posture += postureDmg;
    e1HitFlash = 1.0;
    if (e1Stun < hitStunDur) {
      e1Stun = hitStunDur;
    }
  } else if (slot === 2) {
    e2Hp -= finalDmg;
    e2Posture += postureDmg;
    e2HitFlash = 1.0;
    if (e2Stun < hitStunDur) {
      e2Stun = hitStunDur;
    }
  } else {
    e3Hp -= finalDmg;
    e3Posture += postureDmg;
    e3HitFlash = 1.0;
    if (e3Posture >= 100 && e3Stun <= 0) {
      e3Posture = 100;
      e3Stun = 2.5;
      hud.showBanner("BOSS POSTURE BROKEN! 2X CRIT!", 2.2);
      audio.playSfx("sfx_perfect_parry", 1.0, 0.85);
    }
    if (bossPhase === 1 && e3Hp > 0 && e3Hp <= e3MaxHp * 0.5) {
      bossPhase = 2;
      audio.setBgmIntensity(2);
      audio.playSfx("sfx_overdrive", 1.0, 0.65);
      juice.cameraShake(0.55, 6.0);
      juice.hapticsPulse(1.0, 0.14);
      hud.showBanner("SHOGUN-MK4 // OVERHEAT PHASE 2! 小心红雷!", 2.8);
    }
  }
  return true;
}

function triggerPhysicsImpulse(cx: number, cy: number, rad: number, dir: number, dmg: number): void {
  const exps: number = world.applyImpulse(cx, cy, rad, dir, dmg);
  if (exps > 0) {
    audio.playSfx("sfx_overdrive", 1.0, 0.72);
    vfx.parryRing(cx, 0.85);
    juice.hitstop(0.080);
    juice.cameraShake(0.62, 6.5);
    juice.hapticsPulse(1.0, 0.14);
    hud.showBanner("FUEL BARREL DETONATED! 连锁爆炸轰飞!", 1.8);
    if (hitEnemySlot(0, 58, 30, cx, 0, true, 5.4, 15.0, 10.5, true)) {
      addCombo(2);
    }
    if (hitEnemySlot(1, 58, 30, cx, 0, true, 5.4, 15.0, 10.5, true)) {
      addCombo(2);
    }
    if (hitEnemySlot(2, 58, 30, cx, 0, true, 5.4, 15.0, 10.5, true)) {
      addCombo(2);
    }
    if (hitEnemySlot(3, 62, 26, cx, 0, true, 5.4, 11.5, 6.5, true)) {
      addCombo(3);
    }
  }
}

function updateEnemyAI(slot: number, dt: number, player: EntityHandle): void {
  let id: string = "e0";
  let alive: boolean = e0Alive;
  let etype: number = e0Type;
  let hp: number = e0Hp;
  let stun: number = e0Stun;
  let atkTimer: number = e0AtkTimer;
  let tele: number = e0Telegraph;
  let hf: number = e0HitFlash;

  if (slot === 1) {
    id = "e1"; alive = e1Alive; etype = e1Type; hp = e1Hp; stun = e1Stun; atkTimer = e1AtkTimer; tele = e1Telegraph; hf = e1HitFlash;
  } else if (slot === 2) {
    id = "e2"; alive = e2Alive; etype = e2Type; hp = e2Hp; stun = e2Stun; atkTimer = e2AtkTimer; tele = e2Telegraph; hf = e2HitFlash;
  } else if (slot === 3) {
    id = "e3"; alive = e3Alive; etype = e3Type; hp = e3Hp; stun = e3Stun; atkTimer = e3AtkTimer; tele = e3Telegraph; hf = e3HitFlash;
  }

  if (!alive) {
    return;
  }

  const ent: EntityHandle | undefined = world.findEntity(id);
  if (ent === undefined) {
    return;
  }

  if (hp <= 0) {
    let koDir: number = 1;
    if (ent.x < player.x) {
      koDir = -1;
    }
    world.spawnRagdollKO(ent.x, ent.y, ent.z, koDir * 15.5, 9.8, etype);
    world.removeEntity(id);
    audio.playSfx("sfx_hit_impact", 1.0, 0.68);
    vfx.flashLight(ent.x, 1.4, 0.3, 1.0, 0.25, 0.65, 9.5, 0.22);
    juice.hitstop(0.085);
    juice.cameraShake(0.45, 9.0);
    juice.hapticsPulse(0.95, 0.11);
    if (slot === 0) {
      e0Alive = false;
    } else if (slot === 1) {
      e1Alive = false;
    } else if (slot === 2) {
      e2Alive = false;
    } else {
      e3Alive = false;
      hud.setBoss("SHOGUN-MK4", 0, e3MaxHp, 100, 100, 2);
      gameEnded = true;
      audio.playSfx("sfx_victory", 1.0, 1.0);
      juice.hitstop(0.18);
      juice.cameraShake(0.60, 5.0);
      juice.hapticsPulse(1.0, 0.16);
      hud.setGameMode("VICTORY", runTime, maxCombo, parryCount);
      hud.showBanner("STAGE CLEAR // SHOGUN-MK4 DEFEATED!", 9.0);
    }
    return;
  }

  if (hf > 0) {
    hf -= dt * 4.5;
    if (hf < 0) {
      hf = 0;
    }
  }

  const toPlayerX: number = player.x - ent.x;
  const distX: number = Math.abs(toPlayerX);
  let dir: number = 1;
  if (toPlayerX < 0) {
    dir = -1;
  }

  if (stun > 0) {
    stun -= dt;
    tele = 0;
    if (stun <= 0 && slot === 3) {
      e3Posture = 0;
    }
  } else {
    if (tele <= 0) {
      world.setEntityFacing(id, dir);
    }

    if (tele > 0) {
      tele -= dt;
      if (etype === 0) {
        vfx.spawnBeam(ent.x, 2.35, player.x, 1.35, 1.0, 0.16, 0.48, 0.06);
      }
      if (tele <= 0) {
        if (etype === 0) {
          audio.playSfx("sfx_laser", 0.85, 1.15);
          vfx.spawnBeam(ent.x, 2.35, player.x, 1.35, 1.0, 0.25, 0.72, 0.18);
          damagePlayer(14, id, ent.x, true);
          atkTimer = 2.4;
        } else if (etype === 1) {
          audio.playSfx("sfx_katana_slash", 0.8, 0.72);
          world.moveEntity(id, dir * 1.1, 0, 0);
          if (distX < 3.1) {
            damagePlayer(18, id, ent.x, false);
          }
          atkTimer = 2.0;
        } else if (etype === 2) {
          audio.playSfx("sfx_katana_slash", 0.9, 1.35);
          world.moveEntity(id, dir * 1.4, 0, 0);
          if (distX < 2.9) {
            damagePlayer(15, id, ent.x, false);
          }
          atkTimer = 1.75;
        } else {
          audio.playSfx("sfx_katana_slash", 1.0, 0.65);
          world.moveEntity(id, dir * 2.4, 0, 0);
          vfx.spawnBeam(ent.x, 1.6, ent.x + dir * 3.6, 1.3, 1.0, 0.18, 0.58, 0.16);
          let bDmg: number = 18;
          let bCd: number = 1.75;
          if (bossPhase >= 2) {
            bDmg = 24;
            bCd = 1.25;
          }
          if (distX < 4.1) {
            damagePlayer(bDmg, id, ent.x, false);
          }
          atkTimer = bCd;
        }
      }
    } else {
      atkTimer -= dt;
      if (etype === 0) {
        if (distX > 4.8) {
          world.moveEntity(id, dir * 2.2 * dt, 0, 0);
        } else if (distX < 2.6) {
          world.moveEntity(id, -dir * 1.6 * dt, 0, 0);
        }
      } else if (etype === 1) {
        if (distX > 2.3) {
          let moveDir: number = dir;
          const wp: NavWaypoint | undefined = nav.findPath(ent.x, ent.y, ent.z, player.x, player.y, player.z);
          if (wp !== undefined && wp.x < ent.x) {
            moveDir = -1;
          } else if (wp !== undefined && wp.x > ent.x) {
            moveDir = 1;
          }
          world.moveEntity(id, moveDir * 2.1 * dt, 0, 0);
        }
      } else if (etype === 2) {
        if (distX > 2.0) {
          let moveDir: number = dir;
          const wp: NavWaypoint | undefined = nav.findPath(ent.x, ent.y, ent.z, player.x, player.y, player.z);
          if (wp !== undefined && wp.x < ent.x) {
            moveDir = -1;
          } else if (wp !== undefined && wp.x > ent.x) {
            moveDir = 1;
          }
          world.moveEntity(id, moveDir * 4.4 * dt, 0, 0);
        }
      } else {
        let bSpd: number = 3.0;
        if (bossPhase >= 2) {
          bSpd = 4.3;
        }
        if (distX > 2.8) {
          world.moveEntity(id, dir * bSpd * dt, 0, 0);
        }
      }

      if (atkTimer <= 0) {
        if (etype === 2 && distX > 2.6) {
          world.setEntityPos(id, player.x - player.facing * 2.0, 0, 0.2);
          world.setEntityFacing(id, player.facing);
          audio.playSfx("sfx_dash", 0.75, 1.45);
          tele = 0.44;
        } else if (etype === 0 || distX < 4.0) {
          tele = 0.48;
          if (etype === 3) {
            tele = 0.54;
            if (bossPhase >= 2) {
              tele = 0.42;
            }
          }
          audio.playSfx("sfx_pickup", 0.45, 1.75);
        } else {
          atkTimer = 0.35;
        }
      }
    }
  }

  let sc: number = 0.96;
  if (etype === 3) {
    sc = 1.08;
  } else if (etype === 1) {
    sc = 1.0;
  }
  let teleGlow: number = 0.0;
  let ePoseAct: number = 0;
  let ePoseProg: number = 0.0;
  if (stun > 0 || ent.y > 0.25) {
    teleGlow = 0.35;
    ePoseAct = 6;
    ePoseProg = 0.48;
  } else if (tele > 0) {
    teleGlow = 1.0;
    ePoseAct = 3;
    ePoseProg = 0.14;
  }
  world.setEntityVisual(id, etype, hf, teleGlow, sc);
  world.setCombatPose(id, ePoseAct, ePoseProg);

  if (slot === 0) {
    e0Stun = stun; e0AtkTimer = atkTimer; e0Telegraph = tele; e0HitFlash = hf;
  } else if (slot === 1) {
    e1Stun = stun; e1AtkTimer = atkTimer; e1Telegraph = tele; e1HitFlash = hf;
  } else if (slot === 2) {
    e2Stun = stun; e2AtkTimer = atkTimer; e2Telegraph = tele; e2HitFlash = hf;
  } else {
    e3Stun = stun; e3AtkTimer = atkTimer; e3Telegraph = tele; e3HitFlash = hf;
    hud.setBoss("SHOGUN-MK4", e3Hp, e3MaxHp, e3Posture, 100, bossPhase);
  }
}

function isEnemyAirborneNear(slot: number, px: number): boolean {
  let id: string = "e0";
  let alive: boolean = e0Alive;
  if (slot === 1) {
    id = "e1";
    alive = e1Alive;
  } else if (slot === 2) {
    id = "e2";
    alive = e2Alive;
  } else if (slot === 3) {
    id = "e3";
    alive = e3Alive;
  }
  if (!alive) {
    return false;
  }
  const ent: EntityHandle | undefined = world.findEntity(id);
  if (ent === undefined) {
    return false;
  }
  if (ent.y > 0.45 && Math.abs(ent.x - px) < 3.85) {
    return true;
  }
  return false;
}

function hasAirborneEnemyNear(px: number): boolean {
  if (isEnemyAirborneNear(0, px)) {
    return true;
  }
  if (isEnemyAirborneNear(1, px)) {
    return true;
  }
  if (isEnemyAirborneNear(2, px)) {
    return true;
  }
  if (isEnemyAirborneNear(3, px)) {
    return true;
  }
  return false;
}

export function onUpdate(dt: number): void {
  if (gameEnded) {
    return;
  }

  const player: EntityHandle | undefined = world.findEntity("player");
  if (player === undefined) {
    return;
  }

  runTime += dt;
  animClock += dt;

  if (slashCooldown > 0) {
    slashCooldown -= dt;
  }
  if (slashAnimTimer > 0) {
    slashAnimTimer -= dt;
  }
  if (comboStepResetTimer > 0) {
    comboStepResetTimer -= dt;
    if (comboStepResetTimer <= 0) {
      slashComboStep = 0;
    }
  }
  if (player.y <= 0.15) {
    airJuggleCount = 0;
  }
  if (dashCooldown > 0) {
    dashCooldown -= dt;
  }
  if (dashAnimTimer > 0) {
    dashAnimTimer -= dt;
  }
  if (invulnTimer > 0) {
    invulnTimer -= dt;
  }
  if (parryWindow > 0) {
    parryWindow -= dt;
  }
  if (parryCooldown > 0) {
    parryCooldown -= dt;
  }
  if (parryAnimTimer > 0) {
    parryAnimTimer -= dt;
  }
  if (overdriveTimer > 0) {
    overdriveTimer -= dt;
  }
  if (comboDecay > 0) {
    comboDecay -= dt;
    if (comboDecay <= 0) {
      comboCount = 0;
      hud.setCombo(0);
    }
  }

  const ax: number = input.axisX();
  const moving: boolean = Math.abs(ax) > 0.14;
  let jumpReq: boolean = input.wasPressed("A");

  // Jump-Cancel out of Hit 3 Shoryuken Uppercut recovery for seamless DMC/KOF Air-Juggle chase!
  if (jumpReq && slashAction === 3 && slashAnimTimer > 0 && !pendingAtkActive) {
    slashAnimTimer = 0;
    slashCooldown = 0;
  }

  let dashVel: number = 0;
  if (input.wasPressed("B") && dashCooldown <= 0) {
    // Dash-Cancel cancels attack recovery cleanly!
    pendingAtkActive = false;
    slashAnimTimer = 0;
    slashCooldown = 0;
    dashCooldown = 0.40;
    dashAnimTimer = 0.24;
    invulnTimer = 0.24;
    dashVel = player.facing * 20.8;
    vfx.dashGhost(player.x);
    audio.playSfx("sfx_dash", 0.88, 1.08);
    juice.hapticsPulse(0.45, 0.045);
    triggerPhysicsImpulse(player.x + player.facing * 1.1, player.y + 0.8, 2.0, player.facing, 18);
  }

  let airCleaveReq: boolean = false;
  if (input.wasPressed("X")) {
    input.buffer("slash", 0.18);
  }
  if (slashCooldown <= 0 && !pendingAtkActive && input.consumeBuffer("slash")) {
    if (player.y > 0.40) {
      if (airJuggleCount < 2 && hasAirborneEnemyNear(player.x)) {
        // DMC/KOF Mid-Air Juggle Spin Slash (action = 5): startup 48ms -> active mid-air pop!
        airJuggleCount += 1;
        slashAction = 5;
        slashAnimDur = 0.28;
        slashAnimTimer = 0.28;
        slashCooldown = 0.20;
        comboStepResetTimer = 0.95;
        pendingAtkActive = true;
        pendingAtkAir = true;
        pendingAtkStep = 0;
        pendingAtkDelay = 0.048;
        world.moveEntity("player", player.facing * 0.36, 0.24, 0);
        audio.playSfx("sfx_katana_slash", 0.95, 1.28);
      } else {
        // Air Downward Earth-Breaker Plasma Cleave Finisher (action = 4)!
        airCleaveReq = true;
        slashComboStep = 3;
        slashAction = 4;
        slashAnimDur = 0.38;
        slashCooldown = 0.30;
        slashAnimTimer = 0.38;
        comboStepResetTimer = 0.95;
        audio.playSfx("sfx_katana_slash", 0.96, 0.78);
        vfx.flashLight(player.x, player.y + 1.0, 0.3, 0.15, 0.95, 1.0, 8.5, 0.14);
      }
    } else {
      // V7 4-HIT FULL-BODY MARTIAL-ARTS COMBO (Startup -> Active Contact Frame -> Follow-Through!)
      const step: number = slashComboStep;
      slashComboStep = (slashComboStep + 1) % 4;
      comboStepResetTimer = 1.08;

      let lunge: number = 0.50;
      let pitch: number = 1.16;
      if (step === 0) {
        // Hit 1: Iaido Cross-Slash (snappy startup 55ms)
        slashAction = 1;
        slashAnimDur = 0.34;
        slashAnimTimer = 0.34;
        slashCooldown = 0.21;
        pendingAtkDelay = 0.055;
        lunge = 0.50;
        pitch = 1.16;
      } else if (step === 1) {
        // Hit 2: Reverse Diagonal Backhand (fluid waist snap, startup 58ms)
        slashAction = 2;
        slashAnimDur = 0.36;
        slashAnimTimer = 0.36;
        slashCooldown = 0.23;
        pendingAtkDelay = 0.058;
        lunge = 0.58;
        pitch = 1.04;
      } else if (step === 2) {
        // Hit 3: SHORYUKEN DRAGON UPPERCUT LAUNCHER (explosive knee-drive leap, startup 68ms)
        slashAction = 3;
        slashAnimDur = 0.44;
        slashAnimTimer = 0.44;
        slashCooldown = 0.28;
        pendingAtkDelay = 0.068;
        lunge = 0.62;
        pitch = 0.94;
      } else {
        // Hit 4: EARTH-BREAKER OVERHEAD SLAM (heavy windup 95ms -> Guard Crush concrete slam!)
        slashAction = 4;
        slashAnimDur = 0.50;
        slashAnimTimer = 0.50;
        slashCooldown = 0.36;
        pendingAtkDelay = 0.095;
        lunge = 0.92;
        pitch = 0.78;
      }

      pendingAtkActive = true;
      pendingAtkAir = false;
      pendingAtkStep = step;
      world.moveEntity("player", player.facing * lunge, 0, 0);
      audio.playSfx("sfx_katana_slash", 0.94, pitch);
    }
  }

  // Resolve Active Impact Frame at the EXACT moment the animated blade/fist sweeps into the target!
  if (pendingAtkActive) {
    pendingAtkDelay -= dt;
    if (pendingAtkDelay <= 0) {
      pendingAtkActive = false;
      const pAtk: EntityHandle | undefined = world.findEntity("player");
      if (pAtk !== undefined) {
        if (pendingAtkAir) {
          vfx.flashLight(pAtk.x + pAtk.facing * 1.25, pAtk.y + 1.25, 0.3, 0.14, 0.98, 1.0, 8.5, 0.12);
          triggerPhysicsImpulse(pAtk.x + pAtk.facing * 1.45, pAtk.y + 0.85, 2.5, pAtk.facing, 28);
          let airHit: boolean = false;
          if (hitEnemySlot(0, 28, 15, pAtk.x, pAtk.facing, false, 3.95, 3.8, 8.6, false)) {
            airHit = true;
          }
          if (hitEnemySlot(1, 28, 15, pAtk.x, pAtk.facing, false, 3.95, 3.8, 8.6, false)) {
            airHit = true;
          }
          if (hitEnemySlot(2, 28, 15, pAtk.x, pAtk.facing, false, 3.95, 3.8, 8.6, false)) {
            airHit = true;
          }
          if (hitEnemySlot(3, 30, 15, pAtk.x, pAtk.facing, false, 4.05, 3.8, 6.4, false)) {
            airHit = true;
          }
          if (airHit) {
            addCombo(2);
            energyCharge += 1;
            audio.playSfx("sfx_hit_impact", 0.96, 1.22);
            juice.hitstop(0.060);
            juice.cameraShake(0.26, 14.0);
            juice.hapticsPulse(0.65, 0.055);
            hud.showBanner("AIR JUGGLE! 空中连斩追击!", 1.15);
            if (energyCharge >= 5) {
              energyCharge = 0;
              addEnergy(1);
            }
          }
        } else {
          let dmg: number = 20;
          let postDmg: number = 12;
          let knockX: number = 6.4;
          let launchY: number = 1.2;
          let groundBounce: boolean = false;
          let guardCrush: boolean = false;
          let stopDur: number = 0.054;
          let shakeAmp: number = 0.24;
          let hapStr: number = 0.56;
          let hapDur: number = 0.048;

          if (pendingAtkStep === 1) {
            dmg = 24;
            postDmg = 15;
            knockX = 7.4;
            launchY = 2.0;
            stopDur = 0.064;
            shakeAmp = 0.28;
            hapStr = 0.66;
            hapDur = 0.056;
          } else if (pendingAtkStep === 2) {
            // Hit 3: SHORYUKEN DRAGON UPPERCUT LAUNCHER!
            dmg = 34;
            postDmg = 22;
            knockX = 4.8;
            launchY = 13.0;
            stopDur = 0.084;
            shakeAmp = 0.36;
            hapStr = 0.84;
            hapDur = 0.072;
          } else if (pendingAtkStep === 3) {
            // Hit 4: EARTH-BREAKER OVERHEAD SLAM (Guard Crush + Concrete Bounce!)
            dmg = 54;
            postDmg = 32;
            knockX = 16.5;
            launchY = -14.5;
            groundBounce = true;
            guardCrush = true;
            stopDur = 0.105;
            shakeAmp = 0.52;
            hapStr = 1.00;
            hapDur = 0.095;
          }

          vfx.flashLight(pAtk.x + pAtk.facing * 1.45, pAtk.y + 1.35, 0.3, 0.14, 0.96, 1.0, 8.2, 0.13);
          triggerPhysicsImpulse(pAtk.x + pAtk.facing * 1.60, pAtk.y + 0.9, 2.85, pAtk.facing, dmg);

          let hitAny: boolean = false;
          if (hitEnemySlot(0, dmg, postDmg, pAtk.x, pAtk.facing, guardCrush, 3.65, knockX, launchY, groundBounce)) {
            hitAny = true;
          }
          if (hitEnemySlot(1, dmg, postDmg, pAtk.x, pAtk.facing, guardCrush, 3.65, knockX, launchY, groundBounce)) {
            hitAny = true;
          }
          if (hitEnemySlot(2, dmg, postDmg, pAtk.x, pAtk.facing, guardCrush, 3.65, knockX, launchY, groundBounce)) {
            hitAny = true;
          }
          if (hitEnemySlot(3, dmg, postDmg, pAtk.x, pAtk.facing, guardCrush, 3.85, knockX, launchY, groundBounce)) {
            hitAny = true;
          }

          if (hitAny) {
            if (pendingAtkStep === 3) {
              addCombo(2);
              energyCharge += 2;
              audio.playSfx("sfx_ground_slam", 1.0, 0.92);
              vfx.parryRing(pAtk.x + pAtk.facing * 1.35, 0.45);
              hud.showBanner("EARTH BREAKER! 霸王重劈破盾砸地弹飞!", 1.40);
            } else if (pendingAtkStep === 2) {
              addCombo(2);
              energyCharge += 1;
              audio.playSfx("sfx_hit_heavy", 1.0, 1.05);
              hud.showBanner("DRAGON SHORYUKEN! 升龙挑空 · 按 [A] 取消起跳追击!", 1.45);
            } else if (pendingAtkStep === 1) {
              addCombo(1);
              energyCharge += 1;
              audio.playSfx("sfx_hit_impact", 0.96, 1.08);
            } else {
              addCombo(1);
              energyCharge += 1;
              audio.playSfx("sfx_hit_impact", 0.94, 1.16);
            }
            juice.hitstop(stopDur);
            juice.cameraShake(shakeAmp, 13.0);
            juice.hapticsPulse(hapStr, hapDur);
            if (energyCharge >= 5) {
              energyCharge = 0;
              addEnergy(1);
            }
          }
        }
      }
    }
  }

  const physEv: number = world.heroPhysicsStep(dt, ax, jumpReq, dashVel, airCleaveReq);
  if (physEv === 1) {
    audio.playSfx("sfx_dash", 0.62, 1.48);
    juice.hapticsPulse(0.28, 0.025);
  } else if (physEv >= 4) {
    // Aerial Downward Plasma Cleave shockwave landing!
    audio.playSfx("sfx_ground_slam", 1.0, 0.86);
    vfx.parryRing(player.x, 0.55);
    vfx.impactBurst(player.x, 0.35, player.z + 0.35, player.facing, -1.0, true);
    vfx.flashLight(player.x, 0.9, 0.3, 0.15, 0.95, 1.0, 10.5, 0.18);
    juice.hitstop(0.088);
    juice.cameraShake(0.50, 9.5);
    juice.hapticsPulse(0.95, 0.095);
    triggerPhysicsImpulse(player.x, 0.65, 3.9, player.facing, 52);

    let slamHit: boolean = false;
    if (hitEnemySlot(0, 48, 26, player.x, 0, true, 4.1, 13.5, 9.5, true)) {
      slamHit = true;
    }
    if (hitEnemySlot(1, 48, 26, player.x, 0, true, 4.1, 13.5, 9.5, true)) {
      slamHit = true;
    }
    if (hitEnemySlot(2, 48, 26, player.x, 0, true, 4.1, 13.5, 9.5, true)) {
      slamHit = true;
    }
    if (hitEnemySlot(3, 52, 24, player.x, 0, true, 4.2, 11.0, 7.2, true)) {
      slamHit = true;
    }
    if (slamHit) {
      addCombo(2);
      energyCharge += 2;
      hud.showBanner("PLASMA CLEAVE SLAM! 震荡波破盾击飞!", 1.3);
      if (energyCharge >= 5) {
        energyCharge = 0;
        addEnergy(1);
      }
    }
  } else if (physEv === 2) {
    juice.hapticsPulse(0.18, 0.018);
  }

  const pNow: EntityHandle | undefined = world.findEntity("player");
  if (pNow !== undefined) {
    juice.cameraFollow(pNow.x, pNow.y);
  }

  if (input.wasPressed("L1") && parryCooldown <= 0) {
    // Parry-Cancel lets you reactively guard mid-combo!
    pendingAtkActive = false;
    slashAnimTimer = 0;
    parryWindow = 0.18;
    parryCooldown = 0.34;
    parryAnimTimer = 0.26;
    audio.playSfx("sfx_katana_slash", 0.55, 1.55);
  }

  if (input.wasPressed("Y") && energy >= 3) {
    energy = 0;
    hud.setEnergy(0, 3);
    pendingAtkActive = false;
    overdriveTimer = 0.44;
    invulnTimer = 0.55;
    audio.playSfx("sfx_overdrive", 1.0, 1.0);
    vfx.dashGhost(player.x);
    vfx.spawnBeam(player.x - 8.5, 1.6, player.x + 8.5, 1.6, 0.18, 0.96, 1.0, 0.32);
    vfx.parryRing(player.x, 1.6);
    vfx.impactBurst(player.x + player.facing * 1.2, 1.45, player.z + 0.35, player.facing, 0.1, true);
    juice.hitstop(0.105);
    juice.cameraShake(0.60, 7.0);
    juice.hapticsPulse(1.0, 0.15);
    hud.showBanner("OVERDRIVE // 过载雷刃清场!", 1.5);
    triggerPhysicsImpulse(player.x, 1.0, 8.2, player.facing, 90);

    if (hitEnemySlot(0, 75, 45, player.x, 0, true, 8.8, 16.0, 11.5, true)) {
      addCombo(3);
    }
    if (hitEnemySlot(1, 75, 45, player.x, 0, true, 8.8, 16.0, 11.5, true)) {
      addCombo(3);
    }
    if (hitEnemySlot(2, 75, 45, player.x, 0, true, 8.8, 16.0, 11.5, true)) {
      addCombo(3);
    }
    if (hitEnemySlot(3, 85, 42, player.x, 0, true, 8.8, 13.0, 8.5, true)) {
      addCombo(5);
    }
  }

  // Hero KAI-09 68-joint ozz::animation CombatClip driver!
  // 0=CombatIdle, 1=Hit1_CrossSlash, 2=Hit2_ReverseBackhand, 3=Hit3_ShoryukenUppercut,
  // 4=Hit4_EarthBreakerSlam, 5=AirJuggleSlash, 6=ParryBrace, 7=DashBurst
  let heroFrame: number = 0;
  let heroPoseAct: number = 0;
  let heroPoseProg: number = 0.0;
  if (overdriveTimer > 0) {
    heroFrame = 5;
    heroPoseAct = 4;
    heroPoseProg = 1.0 - overdriveTimer / 0.44;
  } else if (parryAnimTimer > 0) {
    heroFrame = 7;
    heroPoseAct = 6;
    heroPoseProg = 1.0 - parryAnimTimer / 0.26;
  } else if (dashAnimTimer > 0) {
    heroFrame = 6;
    heroPoseAct = 7;
    heroPoseProg = 1.0 - dashAnimTimer / 0.24;
  } else if (slashAnimTimer > 0) {
    heroFrame = 4;
    if (slashAction === 3 || slashAction === 4) {
      heroFrame = 5;
    }
    heroPoseAct = slashAction;
    if (slashAnimDur > 0.01) {
      heroPoseProg = 1.0 - slashAnimTimer / slashAnimDur;
    }
  } else if (moving) {
    if ((Math.floor(animClock * 9.0) % 2) === 0) {
      heroFrame = 2;
    } else {
      heroFrame = 3;
    }
  } else {
    if ((Math.floor(animClock * 2.8) % 2) === 0) {
      heroFrame = 0;
    } else {
      heroFrame = 1;
    }
  }
  let pFlash: number = 0.0;
  if (invulnTimer > 0.35) {
    pFlash = 0.5;
  }
  let pTele: number = 0.0;
  if (parryWindow > 0) {
    pTele = 0.45;
  }
  world.setEntityVisual("player", heroFrame, pFlash, pTele, 1.0);
  world.setCombatPose("player", heroPoseAct, heroPoseProg);

  if (medPickupActive && Math.abs(player.x - medPickupX) < 1.35) {
    medPickupActive = false;
    world.removeEntity("pickup_med");
    playerHp += 35;
    if (playerHp > playerMaxHp) {
      playerHp = playerMaxHp;
    }
    hud.setHealth(playerHp, playerMaxHp);
    audio.playSfx("sfx_pickup", 0.9, 1.05);
    hud.showBanner("MED-CELL +35 HP", 1.2);
  }
  if (batPickupActive && Math.abs(player.x - batPickupX) < 1.35) {
    batPickupActive = false;
    world.removeEntity("pickup_bat");
    addEnergy(1);
    audio.playSfx("sfx_pickup", 0.9, 1.30);
    hud.showBanner("OVERDRIVE BATTERY +1 ENERGY", 1.2);
  }

  updateEnemyAI(0, dt, player);
  updateEnemyAI(1, dt, player);
  updateEnemyAI(2, dt, player);
  updateEnemyAI(3, dt, player);

  if (e3Alive && bossPhase >= 2 && e3Stun <= 0) {
    if (bossLightningWarn > 0) {
      bossLightningWarn -= dt;
      vfx.spawnBeam(bossLightningX, 0.0, bossLightningX, 7.5, 1.0, 0.22, 0.30, 0.06);
      if (bossLightningWarn <= 0) {
        audio.playSfx("sfx_overdrive", 0.85, 1.35);
        vfx.spawnBeam(bossLightningX, 0.0, bossLightningX, 7.8, 1.0, 0.75, 0.25, 0.22);
        juice.cameraShake(0.35, 11.0);
        if (Math.abs(player.x - bossLightningX) < 1.45) {
          damagePlayer(20, "e3", bossLightningX, false);
        }
        bossLightningTimer = 3.0;
      }
    } else {
      bossLightningTimer -= dt;
      if (bossLightningTimer <= 0) {
        bossLightningX = player.x;
        bossLightningWarn = 0.72;
        audio.playSfx("sfx_laser", 0.55, 1.65);
      }
    }
  }

  if (!e0Alive && !e1Alive && !e2Alive && !e3Alive && currentWave < 4) {
    if (waveClearDelay <= 0) {
      waveClearDelay = 1.6;
      spawnPickup(true, -1.5);
      spawnPickup(false, 1.5);
      audio.playSfx("sfx_pickup", 0.95, 1.0);
      hud.showBanner("WAVE CLEAR! 拾取补给备战下一波", 1.5);
    } else {
      waveClearDelay -= dt;
      if (waveClearDelay <= 0) {
        spawnWave(currentWave + 1);
      }
    }
  }
}
