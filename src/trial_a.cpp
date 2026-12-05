#include "game.h"
#include "audio.h"
#include "trials_impl.h"

namespace {
struct Plat { float x, y, w; };
const Plat LEAP_PLATS[] = {
  { 0, 220, 96 }, { 136, 220, 74 }, { 246, 208, 86 }, { 368, 200, 112 }
};
const int LEAP_N = 4;

void drawPlayer2D(float x, float y, u32 col) {
  gfx.rect((int)x - 5, (int)y - 16, 10, 16, col);
  gfx.rect((int)x - 4, (int)y - 22, 8, 7, rgb(232, 200, 168));
  gfx.rect((int)x - 6, (int)y - 24, 12, 3, shade(col, 0.5f));
}
}

void trialAInit(int id) {
  if (id == 0) {
    S.i1 = 1; S.i2 = 10; S.i3 = 0; S.sel = 0;
  } else if (id == 1) {
    S.px = 30; S.py = 210; S.timer = 45; S.i1 = 0; S.i2 = 0;
    for (int i = 0; i < 6; i++) addEnt(frand(70, 410), frand(70, 225), 0, 0, 1, 0);
  } else if (id == 2) {
    S.px = 30; S.py = 190; S.lives = 3; S.i1 = 0; S.i2 = 0;
  } else if (id == 3) {
    S.px = 40; S.py = 220; S.lives = 3; S.p1 = 0;
    for (int i = 0; i < 3; i++) addEnt(220 + i * 60, 90 + i * 40, 0, 0, 2, 0);
  } else if (id == 4) {
    S.px = 40; S.py = 150; S.lives = 3;
    for (int i = 0; i < 6; i++) addEnt(frand(140, 450), frand(50, 230), 0, 0, 1, 0);
  } else {
    S.px = 30; S.py = 180; S.lives = 3; S.i1 = 0;
    for (int i = 0; i < 6; i++) addEnt(120 + i * 58, 180, 0, 0, 1, 0);
  }
}

void trialAUpdate(float dt) {
  Input& in = game.in;
  if (tId == 0) {
    if (S.phase == 0) {
      if (in.p(K_UP)) { S.sel = (S.sel + 3) % 4; audioSfx(7); }
      if (in.p(K_DOWN)) { S.sel = (S.sel + 1) % 4; audioSfx(7); }
      if (in.p(K_A) || in.p(K_START)) {
        int base[4] = { 4, 7, 16, 5 }, spread[4] = { 3, 4, 10, 4 };
        float risk[4] = { 0.06f, 0.28f, 0.45f, 0.16f };
        int def = irand(0, 3);
        int gain = base[S.sel] + irand(-spread[S.sel], spread[S.sel]) + 1;
        if (def == S.sel) gain -= 4;
        if (frand() < risk[S.sel] + (def == S.sel ? 0.18f : 0)) gain = 0;
        S.p1 = (float)gain;
        S.i4 = def;
        S.phase = 1;
        S.timer = 0.85f;
        audioSfx(2);
      }
    } else if (S.phase == 1) {
      S.timer -= dt;
      if (S.timer <= 0) {
        S.i3 += (int)S.p1;
        if (S.i3 < 0) S.i3 = 0;
        if (S.i3 >= 100) { S.score = 500 + S.i3 * 5; finishTrial(1); return; }
        if (S.p1 >= S.i2) { S.i1 = 1; S.i2 = 10; audioSfx(0); }
        else {
          S.i1++;
          S.i2 -= (int)S.p1;
          if (S.i1 > 4) { finishTrial(0); return; }
        }
        S.phase = 0;
      }
    }
  } else if (tId == 1) {
    S.timer -= dt;
    if (S.timer <= 0) { finishTrial(0); return; }
    float mx = (in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0);
    float my = (in.h(K_DOWN) ? 1 : 0) - (in.h(K_UP) ? 1 : 0);
    float l = len2(mx, my);
    if (l > 0) {
      S.px = clampf(S.px + mx / l * 118 * dt, 10, 470);
      S.py = clampf(S.py + my / l * 118 * dt, 40, 240);
    }
    if (in.p(K_A)) {
      float ad = len2(S.px - 438, S.py - 54);
      if (ad < 44 && S.i1 > 0) {
        int n = 0;
        for (int i = 0; i < S.ne; i++) if (S.e[i].state == 1) { S.e[i].state = 2; n++; }
        S.i1 = 0; S.i2 += n; S.score += n * 100;
        audioSfx(3);
        if (S.i2 >= 6) { finishTrial(1); return; }
      } else if (S.i1 < 2) {
        int best = -1; float bd = 20;
        for (int i = 0; i < S.ne; i++) {
          if (S.e[i].state != 0) continue;
          float d = len2(S.px - S.e[i].x, S.py - S.e[i].y);
          if (d < bd) { bd = d; best = i; }
        }
        if (best >= 0) { S.e[best].state = 1; S.i1++; audioSfx(0); }
      }
    }
  } else if (tId == 2) {
    S.vx = ((in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0)) * 120.0f;
    S.px += S.vx * dt;
    bool ground = false;
    float prev = S.py;
    S.vy += 860 * dt;
    S.py += S.vy * dt;
    for (int i = 0; i < LEAP_N; i++) {
      const Plat& p = LEAP_PLATS[i];
      if (S.px + 6 > p.x && S.px - 6 < p.x + p.w) {
        if (prev + 20 <= p.y && S.py + 20 >= p.y && S.vy >= 0) {
          S.py = p.y - 20; S.vy = 0; ground = true;
        }
      }
    }
    if ((in.p(K_A) || in.p(K_JUMP)) && ground) { S.vy = -350; audioSfx(6); }
    S.px = clampf(S.px, 10, 470);
    if (S.py > 280) {
      S.lives--; audioSfx(5);
      if (S.lives <= 0) { finishTrial(0); return; }
      S.px = 30; S.py = 160; S.vy = 0;
    }
    if (S.px > 442) { S.score = 300; finishTrial(1); }
  } else if (tId == 3) {
    S.p1 = fmaxf(0, S.p1 - dt);
    float mx = (in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0);
    float my = (in.h(K_DOWN) ? 1 : 0) - (in.h(K_UP) ? 1 : 0);
    float l = len2(mx, my);
    if (l > 0) {
      S.px = clampf(S.px + mx / l * 100 * dt, 16, 464);
      S.py = clampf(S.py + my / l * 100 * dt, 40, 244);
    }
    int alive = 0;
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) continue;
      alive++;
      float d = len2(S.px - e.x, S.py - e.y);
      if (d > 24) { e.x += (S.px - e.x) / d * 30 * dt; e.y += (S.py - e.y) / d * 30 * dt; }
      else if (S.p1 <= 0) {
        S.lives--; S.p1 = 1.2f; audioSfx(2);
        if (S.lives <= 0) { finishTrial(0); return; }
      }
    }
    if (in.p(K_A) && S.timer <= 0) {
      S.timer = 0.28f;
      audioSfx(4);
      for (int i = 0; i < S.ne; i++) {
        Ent& e = S.e[i];
        if (e.hp > 0 && len2(S.px - e.x, S.py - e.y) < 36) { e.hp--; S.score += 60; }
      }
    }
    S.timer = fmaxf(0, S.timer - dt);
    if (alive == 0) { S.score += 200; finishTrial(1); }
  } else if (tId == 4) {
    float mx = (in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0);
    float my = (in.h(K_DOWN) ? 1 : 0) - (in.h(K_UP) ? 1 : 0);
    float l = len2(mx, my);
    if (l > 0) {
      S.px = clampf(S.px + mx / l * 130 * dt, 12, 468);
      S.py = clampf(S.py + my / l * 130 * dt, 36, 240);
    }
    S.timer = fmaxf(0, S.timer - dt);
    if (in.h(K_A) && S.timer <= 0) { addBullet(S.px + 10, S.py, 320, 0); S.timer = 0.18f; audioSfx(0); }
    for (int b = 0; b < S.nb; b++) {
      S.bx[b] += S.bvx[b] * dt; S.by[b] += S.bvy[b] * dt;
      if (S.bx[b] > 480) { S.bx[b] = 9999; }
      for (int i = 0; i < S.ne; i++) {
        Ent& e = S.e[i];
        if (e.hp <= 0) continue;
        if (len2(S.bx[b] - e.x, S.by[b] - e.y) < 14) { e.hp = 0; S.bx[b] = 9999; S.score += 60; audioSfx(2); break; }
      }
    }
    int kills = 0;
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) { kills++; continue; }
      e.x += sinf(S.t * 0.6f + i) * 10 * dt;
      if (len2(S.px - e.x, S.py - e.y) < 16 && S.p1 <= 0) {
        S.lives--; S.p1 = 1.4f; audioSfx(2);
        if (S.lives <= 0) { finishTrial(0); return; }
      }
    }
    S.p1 = fmaxf(0, S.p1 - dt);
    if (kills >= 6) { finishTrial(1); }
  } else if (tId == 5) {
    float mx = (in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0);
    S.px = clampf(S.px + mx * 110 * dt, 14, 466);
    S.vy += 860 * dt;
    S.py += S.vy * dt;
    if (S.py > 200) { S.py = 200; S.vy = 0; S.phase = 1; } else S.phase = 0;
    if ((in.p(K_UP) || in.p(K_JUMP)) && S.phase == 1) { S.vy = -330; audioSfx(6); }
    S.timer = fmaxf(0, S.timer - dt);
    if (in.h(K_A) && S.timer <= 0) { addBullet(S.px + 10, S.py + 4, 330, 0); S.timer = 0.17f; audioSfx(0); }
    for (int b = 0; b < S.nb; b++) {
      S.bx[b] += S.bvx[b] * dt;
      if (S.bx[b] > 480) S.bx[b] = 9999;
      for (int i = 0; i < S.ne; i++) {
        Ent& e = S.e[i];
        if (e.hp <= 0) continue;
        if (len2(S.bx[b] - e.x, S.by[b] - e.y) < 16) { e.hp = 0; S.bx[b] = 9999; S.score += 60; audioSfx(2); break; }
      }
    }
    int kills = 0;
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) { kills++; continue; }
      e.x += e.vx * dt;
      e.vx = 0;
      float d = S.px - e.x;
      if (fabsf(d) > 22) e.x += (d > 0 ? 1 : -1) * 18 * dt;
      if (len2(S.px - e.x, S.py + 8 - (e.y - 8)) < 20 && S.p1 <= 0) {
        S.lives--; S.p1 = 1.4f; audioSfx(2);
        if (S.lives <= 0) { finishTrial(0); return; }
      }
    }
    S.p1 = fmaxf(0, S.p1 - dt);
    if (kills >= 6) finishTrial(1);
  }
}

void trialADraw() {
  if (tId == 0) {
    gfx.rect(20, 46, 440, 118, rgb(38, 96, 48));
    for (int i = 0; i <= 10; i++) {
      int x = 20 + i * 44;
      gfx.rect(x, 46, 1, 118, rgb(70, 140, 80));
      char n[4]; snprintf(n, sizeof(n), "%d", i * 10);
      gfx.text(x - 4, 50, n, rgb(140, 200, 150), 1);
    }
    int bx = 20 + clampi(S.i3, 0, 100) * 4;
    gfx.circle(bx, 120, 4, rgb(190, 130, 60));
    gfx.text(24, 170, "CALL A PLAY", rgb(200, 210, 220), 1);
    for (int i = 0; i < 4; i++) {
      int x = 30 + (i % 2) * 210, y = 184 + (i / 2) * 24;
      bool on = (S.phase == 0 && S.sel == i);
      gfx.rect(x, y, 190, 20, on ? rgba(40, 70, 100, 0.9f) : rgba(18, 22, 30, 0.9f));
      gfx.frameRect(x, y, 190, 20, on ? TRIALS[0].color : rgb(50, 60, 76));
      const char* n[4] = { "RUN", "SHORT PASS", "DEEP PASS", "SCREEN" };
      gfx.text(x + 8, y + 6, n[i], on ? rgb(230, 240, 250) : rgb(130, 140, 160), 1);
    }
    char st[64];
    snprintf(st, sizeof(st), "DOWN %d & %d   BALL ON %d", S.i1, S.i2, S.i3);
    gfx.text(300, 170, st, rgb(180, 200, 220), 1);
    if (S.phase == 1) {
      int ex = 20 + clampi(S.i3 + (int)S.p1, 0, 100) * 4;
      gfx.rect(ex - 2, 100, 4, 40, rgb(240, 210, 80));
    }
  } else if (tId == 1) {
    gfx.rect(0, 22, SW, SH - 22, rgb(52, 96, 48));
    for (int i = 0; i < 60; i++) gfx.rect((i * 83) % SW, 40 + (i * 47) % 210, 2, 3, rgb(44, 84, 42));
    // ark
    gfx.rect(414, 36, 58, 38, rgb(140, 92, 48));
    gfx.rect(408, 30, 70, 8, rgb(168, 112, 58));
    gfx.text(443, 48, "ARK", rgb(250, 230, 150), 1);
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.state == 2) continue;
      if (e.state == 1) continue;
      u32 c[6] = { rgb(230, 170, 80), rgb(170, 120, 80), rgb(230, 230, 240), rgb(150, 110, 70), rgb(210, 110, 110), rgb(120, 170, 220) };
      gfx.rect((int)e.x - 4, (int)e.y - 4, 9, 8, c[i % 6]);
      gfx.rect((int)e.x - 4, (int)e.y - 8, 2, 3, c[i % 6]);
      gfx.rect((int)e.x + 3, (int)e.y - 8, 2, 3, c[i % 6]);
    }
    drawPlayer2D(S.px, S.py, rgb(90, 120, 180));
    int ci = 0;
    for (int i = 0; i < S.ne && ci < S.i1; i++) if (S.e[i].state == 1) {
      gfx.rect((int)S.px - 8 + ci * 9, (int)S.py - 30, 7, 6, rgb(230, 200, 120));
      ci++;
    }
    char b[64]; snprintf(b, sizeof(b), "TIME %d   ARK %d/6", (int)ceilf(S.timer), S.i2);
    gfx.text(10, 28, b, rgb(200, 240, 200), 1);
    gfx.text(300, 28, "A: PICK / DROP", rgb(180, 200, 170), 1);
  } else if (tId == 2) {
    gfx.gradientV(22, SH, rgb(20, 30, 60), rgb(8, 8, 20));
    for (int i = 0; i < 50; i++) gfx.rect((i * 97) % SW, 30 + (i * 53) % 170, 1, 1, rgb(60, 80, 120));
    for (int i = 0; i < LEAP_N; i++) {
      gfx.rect((int)LEAP_PLATS[i].x, (int)LEAP_PLATS[i].y, (int)LEAP_PLATS[i].w, 26, rgb(50, 42, 60));
      gfx.rect((int)LEAP_PLATS[i].x, (int)LEAP_PLATS[i].y, (int)LEAP_PLATS[i].w, 3, rgb(90, 74, 100));
    }
    gfx.rect(452, 170, 6, 30, rgb(90, 76, 50));
    gfx.circle(455, 166, 7, rgb(240, 210, 80));
    drawPlayer2D(S.px, S.py, rgb(80, 100, 150));
    char b[32]; snprintf(b, sizeof(b), "LIVES %d", S.lives);
    gfx.text(10, 28, b, rgb(220, 180, 120), 1);
  } else if (tId == 3) {
    gfx.rect(0, 22, SW, SH - 22, rgb(22, 16, 30));
    for (int y = 30; y < SH; y += 20) for (int x = 0; x < SW; x += 20)
      gfx.rect(x, y, 18, 18, ((x + y) / 20) % 2 ? rgb(30, 22, 40) : rgb(26, 18, 34));
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) continue;
      gfx.circle((int)e.x, (int)e.y, 10, rgb(150, 60, 160));
      gfx.circle((int)e.x - 3, (int)e.y - 2, 2, rgb(240, 220, 240));
      gfx.circle((int)e.x + 3, (int)e.y - 2, 2, rgb(240, 220, 240));
    }
    drawPlayer2D(S.px, S.py, rgb(80, 120, 170));
    for (int i = 0; i < S.lives; i++) gfx.rect(10 + i * 10, 28, 7, 7, rgb(220, 70, 70));
    if (S.timer > 0.2f) gfx.glow((int)S.px, (int)S.py, 22, rgb(200, 240, 255), 0.4f);
  } else if (tId == 4) {
    gfx.gradientV(22, SH, rgb(8, 14, 30), rgb(4, 6, 16));
    for (int i = 0; i < 80; i++) gfx.rect((i * 83) % SW, 30 + (i * 47) % 210, 1, 1, rgb(50, 70, 110));
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) continue;
      gfx.circle((int)e.x, (int)e.y, 10, rgb(160, 100, 210));
      gfx.circle((int)e.x - 3, (int)e.y - 2, 2, rgb(240, 220, 255));
      gfx.circle((int)e.x + 3, (int)e.y - 2, 2, rgb(240, 220, 255));
    }
    for (int b = 0; b < S.nb; b++) if (S.bx[b] < 500) gfx.rect((int)S.bx[b], (int)S.by[b] - 1, 6, 2, rgb(240, 220, 120));
    gfx.rect((int)S.px - 8, (int)S.py - 5, 16, 10, rgb(80, 130, 180));
    gfx.rect((int)S.px + 6, (int)S.py - 3, 6, 6, rgb(140, 190, 230));
    int kills = 0; for (int i = 0; i < S.ne; i++) if (S.e[i].hp <= 0) kills++;
    char b[32]; snprintf(b, sizeof(b), "KILLS %d/6", kills);
    gfx.text(10, 28, b, rgb(160, 220, 230), 1);
  } else {
    gfx.gradientV(22, 120, rgb(30, 50, 30), rgb(20, 40, 20));
    gfx.rect(0, 120, SW, SH - 120, rgb(40, 70, 40));
    gfx.rect(0, 200, SW, 40, rgb(80, 60, 30));
    for (int i = 0; i < 20; i++) gfx.rect((i * 47) % SW, 30 + (i * 31) % 80, 4, 40, rgb(24, 44, 24));
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) continue;
      gfx.rect((int)e.x - 6, (int)e.y - 20, 12, 20, rgb(140, 100, 60));
      gfx.rect((int)e.x - 5, (int)e.y - 28, 10, 8, rgb(220, 180, 140));
      gfx.rect((int)e.x - 5, (int)e.y - 30, 10, 3, rgb(70, 80, 40));
    }
    for (int b = 0; b < S.nb; b++) if (S.bx[b] < 500) gfx.rect((int)S.bx[b], (int)S.by[b], 6, 2, rgb(240, 220, 120));
    drawPlayer2D(S.px, S.py, rgb(70, 110, 80));
    int kills = 0; for (int i = 0; i < S.ne; i++) if (S.e[i].hp <= 0) kills++;
    char b[40]; snprintf(b, sizeof(b), "KILLS %d/6  LIVES %d", kills, S.lives);
    gfx.text(10, 28, b, rgb(200, 240, 200), 1);
    gfx.text(300, 28, "UP JUMP  A FIRE", rgb(160, 200, 160), 1);
  }
}
