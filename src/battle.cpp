#include "game.h"
#include "audio.h"
#include "content.h"

bool battleDone = false;
int battleWin = 0;
bool battleFinal = false;

namespace {
struct A { const char* name; int hp, maxhp, mp, maxmp, atk; bool guard; };
A party[3];
int enemyHp = 0, enemyMax = 0, enemyAtk = 0;
int mode = 0;
int phase = 0;      // 0 choose, 1 player anim, 2 enemy anim
int turn = 0;
int menu = 0;
float animT = 0;
int lastDmg = 0, lastTarget = 0;
float shake = 0, flash = 0;
int gearHp = 0, gearMax = 0, gearAP = 0, bossHp = 0, bossMax = 0;
bool enemyHitDone = false;

void drawActor(Scene3D& s, const Vec3& p, u32 main, u32 skin, float yaw, bool flash, float sc = 1.0f) {
  float c = cosf(yaw), sn = sinf(yaw);
  u32 body = flash ? rgb(255, 255, 255) : main;
  auto at = [&](float lx, float ly, float lz) { return Vec3(p.x + lx * c - lz * sn, p.y + ly, p.z + lx * sn + lz * c); };
  s.addBox(at(-0.24f * sc, 0.55f * sc, 0), Vec3(0.32f * sc, 1.1f * sc, 0.36f * sc), shade(body, 0.55f));
  s.addBox(at(0.24f * sc, 0.55f * sc, 0), Vec3(0.32f * sc, 1.1f * sc, 0.36f * sc), shade(body, 0.55f));
  s.addBox(at(0, 1.55f * sc, 0), Vec3(1.0f * sc, 1.2f * sc, 0.55f * sc), body);
  s.addBox(at(-0.66f * sc, 1.5f * sc, 0), Vec3(0.26f * sc, 1.1f * sc, 0.28f * sc), shade(body, 0.8f));
  s.addBox(at(0.66f * sc, 1.5f * sc, 0), Vec3(0.26f * sc, 1.1f * sc, 0.28f * sc), shade(body, 0.8f));
  s.addBox(at(0, 2.45f * sc, 0), Vec3(0.62f * sc, 0.62f * sc, 0.6f * sc), skin);
  s.addBox(at(0, 2.78f * sc, 0), Vec3(0.68f * sc, 0.2f * sc, 0.66f * sc), shade(body, 0.4f));
  s.addBox(at(0, 1.5f * sc, -0.38f * sc), Vec3(0.9f * sc, 1.6f * sc, 0.12f), shade(body, 0.62f));
}

void finish(int win) {
  battleDone = true;
  battleWin = win;
  if (win) {
    if (battleFinal) {
      game.story |= 16;
      audioSetTrack(6);
    } else {
      game.story |= 2;
      game.gear = true;
      audioSetTrack(6);
    }
    game.save();
  }
}

bool allDead() {
  for (int i = 0; i < 3; i++) if (party[i].hp > 0) return false;
  return true;
}
int aliveCount() {
  int n = 0;
  for (int i = 0; i < 3; i++) if (party[i].hp > 0) n++;
  return n;
}
}

void battleStart(int m) {
  mode = m;
  battleFinal = (m == 1);
  battleDone = false;
  battleWin = 0;
  phase = 0;
  turn = 0;
  menu = 0;
  animT = 0;
  lastDmg = 0;
  shake = 0;
  flash = 0;
  enemyHitDone = false;

  if (!battleFinal) {
    party[0] = { "KAEL", 60, 60, 20, 20, 13, false };
    party[1] = { "MIRA", 46, 46, 30, 30, 9, false };
    party[2] = { "SABLE", 52, 52, 24, 24, 11, false };
    enemyHp = 120; enemyMax = 120; enemyAtk = 11;
  } else {
    gearHp = 150; gearMax = 150; gearAP = 3;
    bossHp = 210; bossMax = 210;
    party[0] = { "VESPER", gearHp, gearMax, 0, 0, 0, false };
    party[1] = { "", 0, 0, 0, 0, 0, false };
    party[2] = { "", 0, 0, 0, 0, 0, false };
  }
  audioSetTrack(4);
}

void battleUpdate(Game& g, float dt) {
  if (battleDone) return;
  animT -= dt;
  shake = fmaxf(0, shake - dt * 2.4f);
  flash = fmaxf(0, flash - dt * 3.0f);

  if (!battleFinal) {
    if (phase == 0) {
      if (g.in.p(K_UP)) { menu = (menu + 2) % 3; audioSfx(7); }
      if (g.in.p(K_DOWN)) { menu = (menu + 1) % 3; audioSfx(7); }
      if (g.in.p(K_A)) {
        A& a = party[turn];
        if (menu == 0) {
          lastDmg = a.atk + irand(-2, 3);
          enemyHp -= lastDmg;
          lastTarget = 0;
          audioSfx(2); shake = 0.6f;
          phase = 1; animT = 0.65f;
        } else if (menu == 1) {
          if (a.mp < 6) { audioSfx(1); }
          else {
            a.mp -= 6;
            lastDmg = 20 + irand(0, 6);
            enemyHp -= lastDmg;
            lastTarget = 0;
            audioSfx(3); shake = 0.8f; flash = 0.4f;
            phase = 1; animT = 0.75f;
          }
        } else {
          a.guard = true;
          audioSfx(0);
          phase = 1; animT = 0.4f;
        }
      }
    } else if (phase == 1) {
      if (animT <= 0) {
        if (enemyHp <= 0) { finish(1); return; }
        turn++;
        while (turn < 3 && party[turn].hp <= 0) turn++;
        if (turn >= 3) {
          phase = 2;
          animT = 0.9f;
          enemyHitDone = false;
        } else {
          phase = 0;
          menu = 0;
        }
      }
    } else if (phase == 2) {
      if (!enemyHitDone && animT < 0.45f) {
        enemyHitDone = true;
        int alive = aliveCount();
        int pick = irand(0, 2);
        for (int tries = 0; tries < 6 && party[pick].hp <= 0; tries++) pick = irand(0, 2);
        int dmg = enemyAtk + irand(-2, 3);
        if (party[pick].guard) dmg = dmg / 2 + 1;
        party[pick].hp -= dmg;
        lastDmg = dmg; lastTarget = 1 + pick;
        shake = 1.0f; flash = 0.35f;
        audioSfx(2);
        (void)alive;
      }
      if (animT <= 0) {
        if (allDead()) { finish(0); return; }
        for (int i = 0; i < 3; i++) party[i].guard = false;
        turn = 0;
        while (turn < 3 && party[turn].hp <= 0) turn++;
        phase = 0;
        menu = 0;
      }
    }
  } else {
    if (phase == 0) {
      if (g.in.p(K_UP)) { menu = (menu + 2) % 3; audioSfx(7); }
      if (g.in.p(K_DOWN)) { menu = (menu + 1) % 3; audioSfx(7); }
      if (g.in.p(K_A)) {
        int cost = menu == 0 ? 1 : (menu == 1 ? 3 : 2);
        if (gearAP < cost) { audioSfx(1); }
        else {
          gearAP -= cost;
          if (menu == 0) { lastDmg = 26 + irand(-3, 4); bossHp -= lastDmg; lastTarget = 0; shake = 0.8f; audioSfx(2); }
          else if (menu == 1) { lastDmg = 48 + irand(-4, 6); bossHp -= lastDmg; lastTarget = 0; shake = 1.2f; flash = 0.5f; audioSfx(3); }
          else { int h = 34; gearHp = clampi(gearHp + h, 0, gearMax); lastDmg = h; lastTarget = 2; audioSfx(0); }
          phase = 1;
          animT = 0.8f;
        }
      }
    } else if (phase == 1) {
      if (animT <= 0) {
        if (bossHp <= 0) { finish(1); return; }
        phase = 2;
        animT = 0.9f;
        enemyHitDone = false;
      }
    } else if (phase == 2) {
      if (!enemyHitDone && animT < 0.45f) {
        enemyHitDone = true;
        lastDmg = 18 + irand(-3, 5);
        gearHp -= lastDmg;
        lastTarget = 1;
        shake = 1.2f; flash = 0.5f;
        audioSfx(2);
      }
      if (animT <= 0) {
        if (gearHp <= 0) { finish(0); return; }
        gearAP = clampi(gearAP + 2, 0, 4);
        phase = 0;
        menu = 0;
      }
    }
  }
}

void battleDraw(Game& g) {
  float t = g.time;
  bool final = battleFinal;
  if (final) gfx.gradientV(0, SH, rgb(8, 10, 16), rgb(18, 10, 20));
  else gfx.gradientV(0, SH, rgb(14, 18, 34), rgb(40, 30, 44));
  for (int i = 0; i < 70; i++) {
    gfx.blend((int)fmodf(i * 83.1f + t * 4, 480), (int)fmodf(i * 47.7f, 210), rgb(210, 225, 255), 0.35f);
  }

  Scene3D s;
  s.addQuad(Vec3(-26, 0, -18), Vec3(26, 0, -18), Vec3(26, 0, 14), Vec3(-26, 0, 14), final ? rgb(34, 26, 40) : rgb(44, 46, 64));
  for (int i = 0; i < 6; i++) {
    float x = -24 + i * 9.6f;
    s.addBox(Vec3(x, 4, -12), Vec3(1.6f, 8, 1.6f), final ? rgb(50, 40, 58) : rgb(58, 58, 78));
  }
  if (final) {
    // THE CHOIR: a winged core
    s.addBox(Vec3(7, 8, -2), Vec3(7, 12, 5), rgb(60, 44, 78));
    s.addBox(Vec3(7, 15, -2), Vec3(4, 3, 4), rgb(84, 66, 104));
    s.addOcta(Vec3(7, 8.5f, 1.6f), 2.2f + sinf(t * 3) * 0.1f, rgb(220, 120, 230));
    for (int w = 0; w < 2; w++) {
      float sgn = w ? 1 : -1;
      s.addBox(Vec3(7 + sgn * 7, 11, -3), Vec3(8, 0.8f, 3), rgb(70, 52, 90));
      s.addBox(Vec3(7 + sgn * 11, 13, -3), Vec3(5, 0.6f, 2), rgb(90, 66, 110));
    }
    s.addOcta(Vec3(7, 4, -1), 6 + sinf(t * 1.4f) * 0.15f, rgb(40, 26, 52));
    // Vesper
    s.addBox(Vec3(-6, 6, -1), Vec3(8, 10, 5), rgb(90, 110, 136));
    s.addBox(Vec3(-6, 12, -1), Vec3(4, 3, 4), rgb(120, 140, 164));
    s.addBox(Vec3(-10, 13, -1), Vec3(5, 4, 4), rgb(84, 100, 124));
    s.addBox(Vec3(-2, 13, -1), Vec3(5, 4, 4), rgb(84, 100, 124));
    s.addOcta(Vec3(-6, 7, 1.8f), 1.4f + sinf(t * 4) * 0.06f, rgb(120, 230, 240));
  } else {
    // enemy warden
    s.addBox(Vec3(7, 7, -2), Vec3(5, 7, 4), rgb(96, 64, 110));
    s.addOcta(Vec3(7, 7, 0.8f), 2.2f + sinf(t * 2.5f) * 0.12f, rgb(220, 120, 230));
    s.addBox(Vec3(4.6f, 8, -2), Vec3(1.2f, 4, 1.2f), rgb(80, 52, 94));
    s.addBox(Vec3(9.4f, 8, -2), Vec3(1.2f, 4, 1.2f), rgb(80, 52, 94));
    for (int i = 0; i < 3; i++) {
      if (party[i].hp <= 0) continue;
      float x = -8 + i * 4.0f;
      drawActor(s, Vec3(x, 0, 1), CHAR_COLORS[i], i == 1 ? rgb(236, 210, 186) : (i == 2 ? rgb(200, 156, 126) : rgb(232, 194, 152)), 0.4f, false);
    }
  }

  Cam cam(Vec3(sinf(t * 0.12f) * 9, 9.5f, 24), Vec3(0, 5, -1), 1.0f);
  if (shake > 0) {
    cam.pos.x += frand(-shake, shake) * 2.0f;
    cam.pos.y += frand(-shake, shake) * 1.2f;
  }
  s.render(cam, final ? rgb(16, 10, 20) : rgb(30, 26, 40), 26, 70);

  // UI
  if (!final) {
    // enemy HP
    drawPanel(140, 10, 200, 18, rgb(120, 80, 140), rgba(8, 6, 12, 0.8f));
    gfx.text(146, 15, "WARDEN", rgb(220, 180, 240), 1);
    gfx.rect(200, 15, 130, 8, rgb(40, 20, 46));
    gfx.rect(200, 15, (int)(130.0f * clampi(enemyHp, 0, enemyMax) / (float)enemyMax), 8, rgb(210, 90, 210));
    // party status
    drawPanel(8, 196, 292, 66, rgb(80, 110, 150), rgba(6, 8, 16, 0.9f));
    for (int i = 0; i < 3; i++) {
      int y = 202 + i * 20;
      bool on = (i == turn && phase == 0);
      if (on) gfx.rect(12, y - 2, 90, 17, rgba(30, 60, 80, 0.9f));
      gfx.text(14, y, party[i].name, party[i].hp > 0 ? (on ? rgb(200, 250, 250) : rgb(160, 180, 200)) : rgb(90, 70, 80), 1);
      gfx.rect(76, y + 1, 100, 5, rgb(30, 20, 24));
      gfx.rect(76, y + 1, (int)(100.0f * clampi(party[i].hp, 0, party[i].maxhp) / party[i].maxhp), 5, party[i].hp > 0 ? rgb(90, 200, 160) : rgb(80, 40, 40));
      char mp[24]; snprintf(mp, sizeof(mp), "%d/%d", party[i].mp, party[i].maxmp);
      gfx.text(182, y, mp, rgb(110, 150, 210), 1);
    }
    // command menu
    const char* items[3] = { "ATTACK", "ETHER 6", "GUARD" };
    drawPanel(306, 196, 166, 66, rgb(80, 110, 150), rgba(6, 8, 16, 0.9f));
    for (int i = 0; i < 3; i++) {
      int y = 202 + i * 19;
      bool on = (i == menu && phase == 0);
      if (on) gfx.rect(310, y - 2, 100, 16, rgba(30, 60, 80, 0.9f));
      gfx.text(314, y, (on ? "> " : "  "), rgb(120, 220, 220), 1);
      gfx.text(326, y, items[i], on ? rgb(210, 250, 250) : rgb(120, 140, 160), 1);
    }
    if (phase == 0) gfx.text(10, 180, "YOUR TURN", rgb(120, 220, 220), 1);
    else if (phase == 2) gfx.text(10, 180, "ENEMY", rgb(220, 120, 140), 1);
  } else {
    drawPanel(120, 10, 240, 20, rgb(140, 90, 170), rgba(10, 6, 14, 0.85f));
    gfx.text(126, 15, "THE CHOIR", rgb(230, 170, 250), 1);
    gfx.rect(200, 15, 150, 8, rgb(40, 20, 46));
    gfx.rect(200, 15, (int)(150.0f * clampi(bossHp, 0, bossMax) / (float)bossMax), 8, rgb(210, 90, 210));

    drawPanel(8, 178, 292, 84, rgb(80, 110, 150), rgba(6, 8, 16, 0.9f));
    gfx.text(14, 184, "VESPER", rgb(160, 220, 240), 1);
    gfx.rect(80, 186, 150, 7, rgb(30, 20, 24));
    gfx.rect(80, 186, (int)(150.0f * clampi(gearHp, 0, gearMax) / (float)gearMax), 7, rgb(90, 200, 200));
    gfx.text(240, 184, "GEAR", rgb(120, 180, 200), 1);
    for (int i = 0; i < 4; i++) {
      gfx.rect(14 + i * 14, 202, 10, 8, i < gearAP ? rgb(120, 230, 240) : rgb(30, 40, 50));
    }
    gfx.text(80, 202, "AP", rgb(110, 150, 170), 1);
    gfx.text(14, 220, "HULL", rgb(110, 130, 150), 1);
    gfx.rect(80, 222, 150, 7, rgb(30, 20, 24));
    gfx.rect(80, 222, (int)(150.0f * clampi(gearHp, 0, gearMax) / (float)gearMax), 7, rgb(90, 200, 160));

    const char* items[3] = { "STRIKE 1", "BEAM 3", "REPAIR 2" };
    drawPanel(306, 178, 166, 84, rgb(80, 110, 150), rgba(6, 8, 16, 0.9f));
    for (int i = 0; i < 3; i++) {
      int y = 186 + i * 22;
      bool on = (i == menu && phase == 0);
      if (on) gfx.rect(310, y - 2, 130, 18, rgba(30, 60, 80, 0.9f));
      gfx.text(314, y, (on ? "> " : "  "), rgb(120, 220, 220), 1);
      gfx.text(326, y, items[i], on ? rgb(210, 250, 250) : rgb(120, 140, 160), 1);
    }
  }

  if (lastDmg > 0) {
    char d[16]; snprintf(d, sizeof(d), "%d", lastDmg);
    int dx = lastTarget == 0 ? 340 : (lastTarget >= 2 ? 60 : 160);
    int dy = 120;
    gfx.textShadow(dx, dy, d, lastTarget == 0 ? rgb(240, 120, 240) : rgb(240, 160, 120), 2);
  }
  if (phase == 1) gfx.text(10, 180, "ACTION", rgb(220, 220, 140), 1);

  if (flash > 0) gfx.dim(flash * 0.5f);
  gfx.scanlines(0.06f);
}
