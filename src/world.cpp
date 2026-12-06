#include "world_impl.h"
#include "content.h"
#include "audio.h"

Vec3 gPed[PED_N];
WEnemy gEnemies[MAX_EN];
int gEnemyCount = 0;
WItem gMotes[MAX_MOTES];
int gMoteCount = 0;
Vec3 gChest(37, 0, -17);
bool gChestOpen = false;
float gWorldT = 0;
int gLock = -1;
float gCamX = 0, gCamZ = 30;
Vec3 gPlayerVel(0, 0, 0);
float gJumpY = 0, gJumpV = 0, gSwingT = 0, gDodgeT = 0, gInvuln = 0;
float gFaceX = 0, gFaceZ = -1;
int gNearKind = 0, gNearId = -1;
int gDuel = -1;

WProp gTrees[16] = {
  { Vec3(30, 0, -28), 2.6f, 8 }, { Vec3(42, 0, -24), 2.4f, 7 }, { Vec3(48, 0, -12), 2.8f, 9 },
  { Vec3(52, 0, 2), 2.2f, 7 }, { Vec3(44, 0, 14), 2.6f, 8 }, { Vec3(34, 0, 22), 2.3f, 7 },
  { Vec3(56, 0, -2), 2.7f, 9 }, { Vec3(26, 0, -10), 2.1f, 6 }, { Vec3(40, 0, 4), 2.5f, 8 },
  { Vec3(50, 0, -30), 2.4f, 7 }, { Vec3(36, 0, -36), 2.2f, 7 }, { Vec3(28, 0, 12), 2.0f, 6 }
};
int gTreeCount = 12;
WProp gRocks[8] = {
  { Vec3(20, 0, 20), 2.0f, 2 }, { Vec3(-22, 0, 16), 1.8f, 2 },
  { Vec3(-18, 0, -16), 2.2f, 2 }, { Vec3(24, 0, -6), 1.6f, 2 },
  { Vec3(-40, 0, -8), 2.4f, 3 }
};
int gRockCount = 5;
Vec3 gSigns[3] = { Vec3(8, 0, 18), Vec3(-12, 0, 4), Vec3(-2, 0, -26) };
const char* gSignText[3] = {
  "The sign reads: Z attacks. X shields. Tap X while moving to roll. Space jumps.",
  "The sign reads: hold C to lock onto the nearest Hollow. Circle it, then strike.",
  "The sign reads: the north gate opens at seventeen shards. Mira waits by the fountain."
};

static const Vec3 FOUNTAIN(0, 0, 0);
static const Vec3 MIRA(-8, 0, 8);
static const Vec3 SABLE(8, 0, 8);
static const Vec3 GATE(0, 0, -36);
static int pending = 0;
static int combo = 0;
static bool swingHit = false;
static float promptT = 0;

static float distXZ(const Vec3& a, const Vec3& b) { return len2(a.x - b.x, a.z - b.z); }

static void pushOut(Vec3& p, float cx, float cz, float r) {
  float d = len2(p.x - cx, p.z - cz);
  if (d < r && d > 0.0001f) {
    p.x = cx + (p.x - cx) / d * r;
    p.z = cz + (p.z - cz) / d * r;
  }
}

void worldResetEnemies() {
  gEnemyCount = 4;
  Vec3 homes[4] = { Vec3(12, 0, 10), Vec3(-16, 0, -8), Vec3(28, 0, 4), Vec3(31, 0, -14) };
  for (int i = 0; i < 4; i++) {
    WEnemy& e = gEnemies[i];
    e.pos = homes[i]; e.home = homes[i];
    e.yaw = 0; e.hp = (i == 3 ? 4 : 2); e.maxhp = e.hp;
    e.state = 0; e.t = frand(0.5f, 1.8f); e.flash = 0; e.respawn = 0;
    e.alive = ((game.flags & (512 << i)) == 0);
    e.hp = e.alive ? e.maxhp : 0;
    e.boss = (i == 3);
  }
  for (int i = 4; i < MAX_EN; i++) { gEnemies[i].alive = false; gEnemies[i].hp = 0; }
  gLock = -1;
}

void worldResetMotes() {
  Vec3 spots[6] = {
    Vec3(18, 0, 12), Vec3(-20, 0, -6), Vec3(30, 0, 2),
    Vec3(-6, 0, -22), Vec3(46, 0, -30), Vec3(-26, 0, -20)
  };
  gMoteCount = 6;
  for (int i = 0; i < 6; i++) { gMotes[i].pos = spots[i]; gMotes[i].kind = 0; gMotes[i].taken = false; gMotes[i].phase = frand(0, 6); }
}

void worldEnter(Game& g) {
  for (int i = 0; i < PED_N; i++) {
    float a = -PI * 0.5f + (float)i * (2.0f * PI / PED_N);
    gPed[i] = Vec3(cosf(a) * 22.0f, 0, sinf(a) * 22.0f);
  }
  gChestOpen = (g.flags & 64) != 0;
  worldResetEnemies();
  worldResetMotes();
  gCamX = g.player.x;
  gCamZ = g.player.z;
  gPlayerVel = Vec3(0, 0, 0);
  gJumpY = gJumpV = gSwingT = gDodgeT = gInvuln = 0;
  gFaceX = 0; gFaceZ = -1;
  gLock = -1;
  gDuel = -1;
  g.stamina = g.maxStamina;
  if ((g.flags & 128) == 0) {
    g.player = Vec3(0, 0, 30);
    g.hp = g.maxhp;
    g.flags |= 128;
    g.sayBig("AETHER PLAZA");
    g.sayToast("Z ATTACK / INTERACT   X SHIELD / ROLL   C LOCK   SPACE JUMP   ESC JOURNAL");
    g.flags |= 256;
  }
  audioSetTrack(2);
}

static void hitEnemies(Game& g) {
  for (int i = 0; i < gEnemyCount; i++) {
    WEnemy& e = gEnemies[i];
    if (!e.alive) continue;
    float d = distXZ(g.player, e.pos);
    if (d > 5.4f) continue;
    float nx = (e.pos.x - g.player.x) / (d + 0.001f);
    float nz = (e.pos.z - g.player.z) / (d + 0.001f);
    if (gFaceX * nx + gFaceZ * nz < -0.15f) continue;
    int dmg = (combo % 3 == 0 && combo > 0) ? 2 : 1;
    e.hp -= dmg;
    e.flash = 0.22f;
    e.state = 3; e.t = 0.5f;
    e.pos.x += nx * 1.3f; e.pos.z += nz * 1.3f;
    audioSfx(2);
    if (gDuel < 0) {
      gDuel = i; gLock = i;
      g.sayBig(e.boss ? "DUEL: HOLLOW BRUTE" : "DUEL: HOLLOW");
      g.sayToast("Fight mode. Erase it with Z. X shields, tap X rolls.");
      audioSfx(7);
    }
    if (e.hp <= 0) {
      e.alive = false;
      e.hp = 0;
      g.flags |= (512 << i);
      g.save();
      if (gDuel == i) gDuel = -1;
      if (gLock == i) gLock = -1;
      g.hp = std::min(g.maxhp, g.hp + 1);
      g.sayBig(e.boss ? "BRUTE ERASED" : "HOLLOW ERASED");
      g.sayToast("No respawn. The memory is gone for good.");
      audioSfx(3);
    }
  }
}

static void interact(Game& g) {
  if (gNearKind == 1) {
    trialStart(gNearId);
    g.st = St::Trial;
    g.fade = 0.5f;
    audioSetTrack(5);
    audioSfx(0);
    return;
  }
  if (gNearKind == 2) {
    if (gNearId == 0) {
      if (g.shardCount >= 5 && !(g.story & 2)) {
        g.startDialogue(1, 3, {
          "Five shards. The Gear under the plaza is waking up.",
          "Take it out for a test run. If it holds, the north gate is yours.",
          "And Kael - the Choir is already inside the gate. Do not let it sing."
        });
        pending = 1;
      } else if (g.story & 2) {
        g.startDialogue(1, 3, {
          "The Gear is stable. Whatever the Choir sends, we meet it in the machine.",
          "The Choir is close. I can hear it through the plaza stones."
        });
      } else {
        g.startDialogue(1, 0, {
          "The reliquary answers only to restored memory.",
          "Bring five shards back to the plaza and I will wake the Gear.",
          "The pedestals ring the fountain. Walk to one and press Z."
        });
      }
    } else {
      g.startDialogue(2, 1, {
        "Each pedestal is a life the Choir erased. You are putting them back.",
        "There is a heart container in the old chest, east of the plaza.",
        "The Hollows guard it. Lock on with C, roll with X, and do not get surrounded."
      });
    }
    return;
  }
  if (gNearKind == 3) {
    if (g.shardCount >= 17) {
      g.startDialogue(0, 2, {
        "Seventeen shards. The plaza is brighter than it has been in a century.",
        "The gate is open. The Choir is waiting in the machine."
      });
      pending = 2;
    } else {
      g.startDialogue(0, 2, {
        "The seal holds. Seventeen shards, Kael. Not one fewer.",
        "Follow the compass. The unlit pedestals are marked on your map."
      });
    }
    return;
  }
  if (gNearKind == 4) {
    if (!gChestOpen) {
      gChestOpen = true;
      g.flags |= 64;
      g.maxhp += 2;
      g.hp = g.maxhp;
      g.sayBig("HEART CONTAINER");
      g.sayToast("Maximum hearts increased.");
      audioSfx(3);
      g.save();
    } else {
      g.sayToast("The chest is empty.");
    }
    return;
  }
  if (gNearKind == 5) {
    g.startDialogue(0, 0, { gSignText[gNearId < 0 ? 0 : (gNearId % 3)] });
  }
}

void worldUpdate(Game& g, float dt) {
  promptT += dt;
  gWorldT += dt;
  g.dayTime += dt * 0.0055f;
  if (g.dayTime > 1) g.dayTime -= 1;
  if (g.toastT > 0) g.toastT = fmaxf(0, g.toastT - dt);
  if (g.bigT > 0) g.bigT = fmaxf(0, g.bigT - dt);
  if (g.hurtFlash > 0) g.hurtFlash = fmaxf(0, g.hurtFlash - dt);
  gSwingT = fmaxf(0, gSwingT - dt);
  gDodgeT = fmaxf(0, gDodgeT - dt);
  gInvuln = fmaxf(0, gInvuln - dt);

  if (g.hp <= 0) {
    g.hp = g.maxhp;
    g.stamina = g.maxStamina;
    g.player = Vec3(0, 0, 30);
    gPlayerVel = Vec3(0, 0, 0);
    gJumpY = gJumpV = 0;
    gDuel = -1;
    gLock = -1;
    for (int i = 0; i < gEnemyCount; i++) {
      if (gEnemies[i].alive) { gEnemies[i].pos = gEnemies[i].home; gEnemies[i].state = 0; gEnemies[i].t = 1.0f; }
    }
    g.sayBig("YOU FELL");
    g.sayToast("The plaza returns you. Shards and erased Hollows stay erased.");
    g.fade = 0.8f;
    audioSfx(1);
    return;
  }

  if (!(g.story & 4) && g.shardCount >= 5) { cinemaStart(1); g.st = St::Cinema; g.fade = 1.0f; return; }
  if (!(g.story & 8) && g.shardCount >= 10) { cinemaStart(3); g.st = St::Cinema; g.fade = 1.0f; return; }

  if (pending && !g.dlgOn) {
    int act = pending; pending = 0;
    if (act == 1) { battleStart(0); g.st = St::Battle; audioSetTrack(4); g.fade = 0.5f; return; }
    if (act == 2) { battleStart(1); g.st = St::Battle; audioSetTrack(4); g.fade = 0.5f; return; }
  }

  Input& in = g.in;

  // lock-on
  if (gLock >= 0) {
    WEnemy& e = gEnemies[gLock];
    if (!e.alive || distXZ(g.player, e.pos) > 28) { gLock = -1; g.sayToast("LOCK RELEASED"); }
  }
  if (in.p(K_LOCK)) {
    int best = -1; float bd = 22;
    for (int i = 0; i < gEnemyCount; i++) {
      if (!gEnemies[i].alive) continue;
      float d = distXZ(g.player, gEnemies[i].pos);
      if (d < bd) { bd = d; best = i; }
    }
    gLock = (gLock == best) ? -1 : best;
    if (gLock >= 0) audioSfx(0); else audioSfx(1);
  }

  float mx = (in.h(K_RIGHT) ? 1.0f : 0.0f) - (in.h(K_LEFT) ? 1.0f : 0.0f);
  float mz = (in.h(K_DOWN) ? 1.0f : 0.0f) - (in.h(K_UP) ? 1.0f : 0.0f);
  bool moving = mx != 0 || mz != 0;

  Vec3 wish(0, 0, 0);
  if (gLock >= 0) {
    WEnemy& e = gEnemies[gLock];
    float d = distXZ(g.player, e.pos) + 0.001f;
    float fx = (e.pos.x - g.player.x) / d, fz = (e.pos.z - g.player.z) / d;
    wish = Vec3(fx * mz + (-fz) * mx, 0, fz * mz + fx * mx);
    gFaceX = fx; gFaceZ = fz;
  } else {
    wish = Vec3(mx, 0, mz);
    if (moving) {
      float l = len2(wish.x, wish.z);
      gFaceX = wish.x / l; gFaceZ = wish.z / l;
    }
  }

  bool shield = in.h(K_B) && gDodgeT <= 0;
  bool sprint = in.h(K_SPRINT) && moving && g.stamina > 1.0f && !shield;
  float maxSpeed = 8.6f;
  if (sprint) maxSpeed = 13.2f;
  if (shield) maxSpeed = 4.2f;
  if (gDodgeT > 0) maxSpeed = 16.0f;

  if (sprint) g.stamina = fmaxf(0, g.stamina - 30 * dt);
  else g.stamina = fminf(g.maxStamina, g.stamina + 18 * dt);

  Vec3 desired(0, 0, 0);
  if (moving) {
    float l = len2(wish.x, wish.z);
    desired = Vec3(wish.x / l * maxSpeed, 0, wish.z / l * maxSpeed);
  }
  float k = fminf(1.0f, 11.0f * dt);
  gPlayerVel.x = lerpf(gPlayerVel.x, desired.x, k);
  gPlayerVel.z = lerpf(gPlayerVel.z, desired.z, k);

  if (in.p(K_B) && moving && g.stamina >= 22 && gDodgeT <= 0) {
    gDodgeT = 0.28f;
    gInvuln = 0.34f;
    g.stamina -= 22;
    float l = len2(gPlayerVel.x, gPlayerVel.z);
    if (l > 0.01f) { gPlayerVel.x = gPlayerVel.x / l * 17; gPlayerVel.z = gPlayerVel.z / l * 17; }
    audioSfx(6);
  }

  if (in.p(K_JUMP) && gJumpY <= 0.01f) { gJumpV = 8.6f; audioSfx(6); }
  gJumpV -= 24 * dt;
  gJumpY += gJumpV * dt;
  if (gJumpY <= 0) { gJumpY = 0; gJumpV = 0; }

  Vec3 np = g.player;
  np.x += gPlayerVel.x * dt;
  np.z += gPlayerVel.z * dt;

  pushOut(np, FOUNTAIN.x, FOUNTAIN.z, 3.6f);
  for (int i = 0; i < PED_N; i++) pushOut(np, gPed[i].x, gPed[i].z, 1.9f);
  pushOut(np, MIRA.x, MIRA.z, 1.5f);
  pushOut(np, SABLE.x, SABLE.z, 1.5f);
  pushOut(np, POND_X, POND_Z, POND_R + 1.0f);
  pushOut(np, gChest.x, gChest.z, 1.5f);
  for (int i = 0; i < gTreeCount; i++) pushOut(np, gTrees[i].pos.x, gTrees[i].pos.z, gTrees[i].r);
  for (int i = 0; i < gRockCount; i++) pushOut(np, gRocks[i].pos.x, gRocks[i].pos.z, gRocks[i].r);
  for (int i = 0; i < 3; i++) pushOut(np, gSigns[i].x, gSigns[i].z, 0.9f);
  np.x = clampf(np.x, -58, 58);
  np.z = clampf(np.z, -58, 44);
  if (np.z < -33.0f && fabsf(np.x) < 6.0f) np.z = -33.0f;
  g.player = np;

  // attack / interact
  if (in.p(K_A)) {
    if (gNearKind && gDuel < 0) interact(g);
    else {
      gSwingT = 0.3f;
      combo = (combo + 1) % 3;
      swingHit = false;
      audioSfx(4);
    }
  }
  if (gSwingT > 0.16f && !swingHit) { swingHit = true; hitEnemies(g); }

  // enemies
  for (int i = 0; i < gEnemyCount; i++) {
    WEnemy& e = gEnemies[i];
    e.flash = fmaxf(0, e.flash - dt);
    if (!e.alive) continue;
    if (gDuel >= 0 && gDuel != i) { e.state = 0; continue; }
    float d = distXZ(g.player, e.pos);
    float fx = (g.player.x - e.pos.x) / (d + 0.001f);
    float fz = (g.player.z - e.pos.z) / (d + 0.001f);
    e.yaw = atan2f(fx, fz);
    if (gDuel == i && d > 16.0f) {
      gDuel = -1; gLock = -1;
      g.sayToast("DISENGAGED - the Hollow is still out there.");
    }
    if (gDuel < 0 && d < 3.8f) {
      gDuel = i; gLock = i;
      e.state = 2; e.t = 0.6f;
      g.sayBig(e.boss ? "DUEL: HOLLOW BRUTE" : "DUEL: HOLLOW");
      g.sayToast("Fight mode. Erase it with Z. X shields, tap X rolls.");
      audioSfx(7);
    }
    if (e.state == 0) {
      e.t -= dt;
      e.pos.x = e.home.x + sinf(gWorldT * 0.8f + i) * 2.4f;
      e.pos.z = e.home.z + cosf(gWorldT * 0.6f + i) * 2.4f;
      if (d < 15) { e.state = 1; e.t = 0; }
    } else if (e.state == 1) {
      if (d > 18) { e.state = 0; e.t = 1; }
      else if (d > 3.1f) {
        e.pos.x += fx * 3.4f * dt;
        e.pos.z += fz * 3.4f * dt;
      } else {
        e.state = 2; e.t = 0.55f;
        audioSfx(7);
      }
    } else if (e.state == 2) {
      e.t -= dt;
      if (e.t <= 0) {
        if (gDuel == i && d < 4.4f && gInvuln <= 0 && gDodgeT <= 0) {
          bool facing = gFaceX * (-fx) + gFaceZ * (-fz) > 0.15f;
          if (shield && facing) {
            g.stamina = fmaxf(0, g.stamina - 28);
            if (g.stamina <= 0) { g.damage(1); g.sayToast("GUARD BROKEN"); }
            else g.sayToast("BLOCKED");
            audioSfx(1);
          } else {
            g.damage(e.boss ? 2 : 1);
            g.sayToast("HIT - dodge or shield");
          }
          gInvuln = 0.9f;
          gPlayerVel.x -= fx * 7; gPlayerVel.z -= fz * 7;
        }
        e.state = 3; e.t = 0.8f;
      }
    } else if (e.state == 3) {
      e.t -= dt;
      if (e.t <= 0) { e.state = 1; }
    }
  }

  // items
  for (int i = 0; i < gMoteCount; i++) {
    if (gMotes[i].taken) continue;
    if (distXZ(g.player, gMotes[i].pos) < 2.4f) {
      gMotes[i].taken = true;
      if (g.hp < g.maxhp) { g.hp = std::min(g.maxhp, g.hp + 1); g.sayToast("AETHER MOTE - HEART RESTORED"); }
      else g.sayToast("AETHER MOTE");
      audioSfx(3);
    }
  }

  // nearest interactable + prompt
  gNearKind = 0; gNearId = -1;
  float best = 3.4f;
  for (int i = 0; i < PED_N; i++) {
    float d = distXZ(g.player, gPed[i]);
    if (d < best) { best = d; gNearKind = 1; gNearId = i; }
  }
  if (distXZ(g.player, MIRA) < 3.0f) { gNearKind = 2; gNearId = 0; }
  if (distXZ(g.player, SABLE) < 3.0f) { gNearKind = 2; gNearId = 1; }
  if (distXZ(g.player, GATE) < 5.5f) { gNearKind = 3; gNearId = 0; }
  if (distXZ(g.player, gChest) < 3.0f) { gNearKind = 4; gNearId = 0; }
  for (int i = 0; i < 3; i++) if (distXZ(g.player, gSigns[i]) < 2.6f) { gNearKind = 5; gNearId = i; }

  gCamX = lerpf(gCamX, g.player.x, 0.10f);
  gCamZ = lerpf(gCamZ, g.player.z, 0.10f);
}

const char* worldPrompt(Game& g) {
  static char buf[128];
  if (g.dlgOn) { buf[0] = 0; return buf; }
  if (gDuel >= 0) snprintf(buf, sizeof(buf), "DUEL  -  Z STRIKE   X SHIELD   TAP X ROLL   (RUN TO DISENGAGE)");
  else if (gNearKind == 1) snprintf(buf, sizeof(buf), "Z  ENTER TRIAL %02d - %s", gNearId + 1, TRIAL_SHORT[gNearId]);
  else if (gNearKind == 2) snprintf(buf, sizeof(buf), "Z  TALK TO %s", gNearId == 0 ? "MIRA" : "SABLE");
  else if (gNearKind == 3) snprintf(buf, sizeof(buf), g.shardCount >= 17 ? "Z  OPEN THE NORTH GATE" : "Z  INSPECT THE SEAL");
  else if (gNearKind == 4) snprintf(buf, sizeof(buf), gChestOpen ? "Z  OPEN CHEST (EMPTY)" : "Z  OPEN CHEST");
  else if (gNearKind == 5) snprintf(buf, sizeof(buf), "Z  READ THE SIGN");
  else if (gLock >= 0) snprintf(buf, sizeof(buf), "C  RELEASE LOCK     Z  STRIKE");
  else snprintf(buf, sizeof(buf), "Z ATTACK   X SHIELD/ROLL   C LOCK   SPACE JUMP   ESC JOURNAL");
  return buf;
}

const char* questObjective(Game& g) {
  static char q[96];
  if (g.shardCount < 5) snprintf(q, sizeof(q), "RESTORE FIVE SHARDS  (%d/5)", g.shardCount);
  else if (!(g.story & 2)) snprintf(q, sizeof(q), "SPEAK WITH MIRA ABOUT THE GEAR");
  else if (g.shardCount < 10) snprintf(q, sizeof(q), "RESTORE TEN SHARDS  (%d/10)", g.shardCount);
  else if (g.shardCount < 17) snprintf(q, sizeof(q), "RESTORE ALL SHARDS  (%d/17)", g.shardCount);
  else snprintf(q, sizeof(q), "ENTER THE NORTH GATE");
  return q;
}
