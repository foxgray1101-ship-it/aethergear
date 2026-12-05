#include "game.h"
#include "audio.h"
#include "trials_impl.h"

namespace {
const int BG_W = 11, BG_H = 8;
bool bgSolid(int x, int y) {
  if (x < 0 || y < 0 || x >= BG_W || y >= BG_H) return true;
  return S.grid[y][x] != 0;
}
void bgBlast(int gx, int gy) {
  int dirs[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  S.nf = 0;
  S.fx[S.nf] = (float)gx; S.fy[S.nf] = (float)gy; S.nf++;
  for (int d = 0; d < 4; d++) {
    for (int r = 1; r <= 2; r++) {
      int x = gx + dirs[d][0] * r, y = gy + dirs[d][1] * r;
      if (x < 0 || y < 0 || x >= BG_W || y >= BG_H) break;
      if (S.grid[y][x] == 1) break;
      if (S.grid[y][x] == 2) { S.grid[y][x] = 0; }
      if (S.nf < 20) { S.fx[S.nf] = (float)x; S.fy[S.nf] = (float)y; S.nf++; }
    }
  }
  audioSfx(5);
  for (int i = 0; i < S.ne; i++) {
    Ent& e = S.e[i];
    if (e.hp <= 0) continue;
    for (int f = 0; f < S.nf; f++) {
      if (fabsf(e.x - S.fx[f]) < 0.5f && fabsf(e.y - S.fy[f]) < 0.5f) { e.hp = 0; S.score += 150; }
    }
  }
  for (int f = 0; f < S.nf; f++) {
    if (fabsf(S.px - S.fx[f]) < 0.5f && fabsf(S.py - S.fy[f]) < 0.5f) {
      S.lives--; audioSfx(2);
      if (S.lives <= 0) finishTrial(0);
      S.px = 1; S.py = 1;
    }
  }
}
}

void trialCInit(int id) {
  if (id == 12) {
    memset(S.grid, 0, sizeof(S.grid));
    for (int y = 0; y < BG_H; y++) for (int x = 0; x < BG_W; x++) {
      if (x == 0 || y == 0 || x == BG_W - 1 || y == BG_H - 1) S.grid[y][x] = 1;
      else if (x % 2 == 0 && y % 2 == 0) S.grid[y][x] = 1;
      else if (frand() < 0.38f) S.grid[y][x] = 2;
    }
    S.grid[1][1] = 0; S.grid[1][2] = 0; S.grid[2][1] = 0;
    S.px = 1; S.py = 1; S.lives = 3; S.timer = 0; S.i3 = -1; S.i4 = 0;
    addEnt(7, 5, 0, 0, 1, 0);
    addEnt(9, 2, 0, 0, 1, 0);
  } else if (id == 13) {
    S.phase = 0; S.p1 = 0.5f; S.p2 = 0.5f; S.p3 = 0.5f; S.i1 = 0; S.timer = 60; S.lives = 0;
  } else if (id == 14) {
    S.px = 240; S.py = 220; S.vx = 0; S.vy = 0; S.p1 = -PI * 0.5f; S.p2 = 0; S.i1 = 0; S.phase = 0;
  } else if (id == 15) {
    S.lives = 3; S.i2 = 3; S.i1 = (rand() % 2) ? 1 : -1; S.phase = 0; S.timer = 0.75f; S.p1 = 0;
  } else {
    S.lives = 20; S.i1 = 6; S.i2 = 16; S.i3 = 0; S.phase = 0; S.timer = 0;
  }
}

void trialCUpdate(float dt) {
  Input& in = game.in;
  if (tId == 12) {
    S.p2 = fmaxf(0, S.p2 - dt);
    if (in.p(K_A) && S.i3 < 0) {
      S.i3 = (int)S.px; S.i4 = (int)S.py; S.timer = 1.4f; audioSfx(0);
    }
    if (S.i3 >= 0) {
      S.timer -= dt;
      if (S.timer <= 0) { bgBlast(S.i3, S.i4); S.i3 = -1; }
    }
    if (S.p2 <= 0) {
      float mx = (in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0);
      float my = (in.h(K_DOWN) ? 1 : 0) - (in.h(K_UP) ? 1 : 0);
      if (mx || my) {
        int nx = (int)S.px + (mx > 0 ? 1 : (mx < 0 ? -1 : 0));
        int ny = (int)S.py + (my > 0 ? 1 : (my < 0 ? -1 : 0));
        if (!bgSolid(nx, ny) && !(nx == S.i3 && ny == S.i4)) { S.px = (float)nx; S.py = (float)ny; }
        S.p2 = 0.12f;
      }
    }
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) continue;
      e.t += dt;
      if (e.t > 0.7f) {
        e.t = 0;
        int d = irand(0, 3);
        int dx = d == 0 ? 1 : (d == 1 ? -1 : 0), dy = d == 2 ? 1 : (d == 3 ? -1 : 0);
        int nx = (int)e.x + dx, ny = (int)e.y + dy;
        if (!bgSolid(nx, ny)) { e.x = (float)nx; e.y = (float)ny; }
      }
      if ((int)e.x == (int)S.px && (int)e.y == (int)S.py) {
        S.lives--; audioSfx(2);
        if (S.lives <= 0) { finishTrial(0); return; }
        S.px = 1; S.py = 1;
      }
    }
    int alive = 0; for (int i = 0; i < S.ne; i++) if (S.e[i].hp > 0) alive++;
    if (alive == 0) { S.score += 300; finishTrial(1); }
    if (S.nf) { S.nf--; if (S.nf == 0) { } }
  } else if (tId == 13) {
    S.timer -= dt;
    if (S.timer <= 0) { finishTrial(0); return; }
    if (S.phase == 0) {
      S.p1 = (sinf(S.t * 2.2f) + 1) * 0.5f;
      if (in.p(K_A)) { S.phase = 1; S.timer = 60; S.p2 = S.p1; S.p3 = 0.5f; S.i1 = 45; }
    } else if (S.phase == 1) {
      S.p3 -= dt;
      if (S.p3 <= 0) { S.phase = 2; S.p3 = frand(1.2f, 2.4f); }
    } else if (S.phase == 2) {
      S.p3 -= dt;
      if (S.p3 <= 0) { S.phase = 3; S.p3 = 0.8f; audioSfx(3); }
    } else if (S.phase == 3) {
      S.p3 -= dt;
      if (in.p(K_A)) { S.phase = 4; S.p2 = 0.5f; S.p3 = frand(0.34f, 0.66f); }
      else if (S.p3 <= 0) { S.phase = 0; }
    } else {
      float d = (in.h(K_UP) ? 1 : 0) - (in.h(K_DOWN) ? 1 : 0);
      S.p2 = clampf(S.p2 - d * 0.9f * dt, 0.05f, 0.95f);
      bool inside = fabsf(S.p2 - S.p3) < 0.18f;
      S.i1 += (inside ? 34 : -24) * dt;
      if (S.i1 >= 100) { S.score = 300; finishTrial(1); return; }
      if (S.i1 <= 0) S.phase = 0;
    }
  } else if (tId == 14) {
    float sp = len2(S.vx, S.vy);
    if (S.phase == 0) {
      float d = (in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0);
      if (d) S.p1 += d * 1.7f * dt;
      if (in.p(K_A)) { S.phase = 1; S.p2 = 0.08f; }
    } else if (S.phase == 1) {
      S.p2 = fminf(1.0f, S.p2 + dt * 0.9f);
      if (!in.h(K_A)) {
        float speed = 42 + S.p2 * 170;
        S.vx = cosf(S.p1) * speed;
        S.vy = sinf(S.p1) * speed;
        S.i1++;
        S.phase = 2;
        audioSfx(0);
      }
    } else if (S.phase == 2) {
      S.px += S.vx * dt; S.py += S.vy * dt;
      float damp = powf(0.983f, dt * 60);
      S.vx *= damp; S.vy *= damp;
      sp = len2(S.vx, S.vy);
      if (len2(S.px - 240, S.py - 60) < 8 && sp < 90) { S.score = 300; finishTrial(1); return; }
      if (S.px < 14 || S.px > 466 || S.py < 36 || S.py > 246) { S.px = 240; S.py = 220; S.vx = S.vy = 0; S.phase = 0; S.lives++; }
      if (sp < 8) {
        S.vx = S.vy = 0;
        S.phase = 0;
        if (S.i1 >= 8) { finishTrial(0); return; }
      }
      if (sp < 8 && S.i1 == 0) S.phase = 0;
      if (S.vx == 0 && S.vy == 0 && S.px != 240) S.phase = 0;
    }
    if (S.i1 > 8) { finishTrial(0); return; }
  } else if (tId == 15) {
    if (S.phase == 0) {
      S.timer -= dt;
      if (S.timer <= 0) { S.phase = 1; S.timer = 0.42f; S.p1 = 0; }
    } else if (S.phase == 1) {
      if (in.p(K_LEFT) || in.p(K_RIGHT)) {
        int dir = in.p(K_LEFT) ? -1 : 1;
        S.p1 = (dir == -S.i1) ? 1 : 0;
      }
      S.timer -= dt;
      if (S.timer <= 0) {
        if (!S.p1) { S.lives--; audioSfx(2); if (S.lives <= 0) { finishTrial(0); return; } }
        S.phase = 2; S.timer = 0.45f;
      }
    } else if (S.phase == 2) {
      if (in.p(K_A)) {
        S.i2--; S.score += 80; audioSfx(2);
        if (S.i2 <= 0) { S.score += 300; finishTrial(1); return; }
        S.phase = 3; S.timer = 0.4f;
      } else {
        S.timer -= dt;
        if (S.timer <= 0) { S.phase = 3; S.timer = 0.35f; }
      }
    } else {
      S.timer -= dt;
      if (S.timer <= 0) { S.phase = 0; S.timer = 0.75f; S.i1 = (rand() % 2) ? 1 : -1; }
    }
  } else {
    if (S.phase == 0) {
      if (in.p(K_UP)) { S.sel = (S.sel + 2) % 3; audioSfx(7); }
      if (in.p(K_DOWN)) { S.sel = (S.sel + 1) % 3; audioSfx(7); }
      if (in.p(K_A)) {
        if (S.sel == 0) { S.i2 -= 4 + irand(0, 2); audioSfx(2); }
        else if (S.sel == 1) { if (S.i1 >= 3) { S.i1 -= 3; S.i2 -= 9; audioSfx(3); } else audioSfx(1); }
        else { if (S.i1 >= 2) { S.i1 -= 2; S.lives = std::min(20, S.lives + 7); audioSfx(0); } else audioSfx(1); }
        if (S.i2 <= 0) { S.score = 300; finishTrial(1); return; }
        S.phase = 1; S.timer = 0.7f;
      }
    } else {
      S.timer -= dt;
      if (S.timer <= 0) {
        S.lives -= 3 + irand(0, 2);
        audioSfx(2);
        if (S.lives <= 0) { finishTrial(0); return; }
        S.phase = 0;
      }
    }
  }
}

void trialCDraw() {
  if (tId == 12) {
    gfx.rect(0, 22, SW, SH - 22, rgb(12, 22, 14));
    int ox = 160, oy = 46, cell = 22;
    for (int y = 0; y < BG_H; y++) for (int x = 0; x < BG_W; x++) {
      int px = ox + x * cell, py = oy + y * cell;
      if (S.grid[y][x] == 1) { gfx.rect(px, py, cell - 1, cell - 1, rgb(50, 62, 74)); }
      else if (S.grid[y][x] == 2) { gfx.rect(px, py, cell - 1, cell - 1, rgb(60, 120, 54)); }
      else gfx.rect(px, py, cell - 1, cell - 1, rgb(24, 38, 26));
    }
    for (int f = 0; f < S.nf; f++) gfx.rect(ox + (int)S.fx[f] * cell + 2, oy + (int)S.fy[f] * cell + 2, cell - 5, cell - 5, rgb(240, 160, 60));
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) continue;
      gfx.circle(ox + (int)e.x * cell + cell / 2, oy + (int)e.y * cell + cell / 2, 7, rgb(200, 90, 90));
    }
    gfx.circle(ox + (int)S.px * cell + cell / 2, oy + (int)S.py * cell + cell / 2, 7, rgb(220, 225, 235));
    if (S.i3 >= 0) {
      gfx.circle(ox + S.i3 * cell + cell / 2, oy + S.i4 * cell + cell / 2, 6, rgb(20, 20, 26));
      if (fmodf(S.t * 12, 1) < 0.5f) gfx.circle(ox + S.i3 * cell + cell / 2, oy + S.i4 * cell + cell / 2 - 9, 2, rgb(240, 210, 80));
    }
    char b[40]; snprintf(b, sizeof(b), "A: BOMB   LIVES %d", S.lives);
    gfx.text(10, 28, b, rgb(160, 220, 160), 1);
  } else if (tId == 13) {
    gfx.gradientV(22, 130, rgb(30, 45, 75), rgb(18, 26, 46));
    gfx.rect(0, 130, SW, SH - 130, rgb(20, 48, 66));
    for (int i = 0; i < 10; i++) gfx.rect((i * 61 + (int)(S.t * 8)) % SW, 140 + (i * 11) % 90, 40, 1, rgb(30, 70, 94));
    gfx.rect(200, 196, 80, 14, rgb(90, 60, 32));
    gfx.circle(240, 188, 7, rgb(220, 190, 150));
    int fy = 150 + (int)(sinf(S.t * 2) * 3);
    int fx = 240 + (S.phase == 0 ? (int)((S.p1 - 0.5f) * 120) : 80);
    gfx.line(260, 200, fx, fy, rgb(140, 140, 150), 1);
    gfx.circle(fx, fy, 5, rgb(220, 70, 70));
    gfx.circle(fx, fy - 4, 3, rgb(240, 210, 80));
    if (S.phase == 0) {
      gfx.rect(40, 224, 200, 8, rgb(20, 30, 40));
      gfx.rect(40, 224, (int)(200 * S.p1), 8, rgb(240, 210, 80));
      gfx.text(250, 224, "A: CAST", rgb(150, 190, 200), 1);
    } else if (S.phase == 4) {
      gfx.rect(400, 60, 16, 140, rgb(16, 26, 36));
      gfx.rect(400, 60 + (int)(140 * (S.p3 - 0.18f)), 16, (int)(140 * 0.36f), rgb(50, 120, 70));
      gfx.rect(400, 60 + (int)(140 * S.p2) - 2, 16, 4, rgb(240, 210, 80));
      gfx.rect(424, 60, 12, 140, rgb(16, 26, 36));
      gfx.rect(424, 60 + 140 - (int)(140 * S.i1 / 100), 12, (int)(140 * S.i1 / 100), rgb(90, 200, 210));
      gfx.text(398, 46, "TENSION", rgb(150, 200, 190), 1);
    } else {
      gfx.text(210, 218, S.phase == 2 ? "WAIT FOR THE BITE" : (S.phase == 3 ? "PRESS A!" : ""), rgb(200, 220, 230), 1);
    }
    char b[40]; snprintf(b, sizeof(b), "TIME %d", (int)ceilf(S.timer));
    gfx.text(10, 28, b, rgb(170, 210, 230), 1);
  } else if (tId == 14) {
    gfx.rect(0, 22, SW, SH - 22, rgb(52, 96, 52));
    for (int i = 0; i < 50; i++) gfx.rect((i * 83) % SW, 30 + (i * 53) % 210, 2, 2, rgb(44, 84, 44));
    gfx.rect(60, 40, 360, 190, rgb(60, 120, 60));
    gfx.circle(240, 60, 7, rgb(10, 20, 10));
    gfx.rect(241, 34, 2, 26, rgb(230, 230, 240));
    gfx.rect(243, 34, 16, 10, rgb(220, 70, 70));
    gfx.circle(240, 220, 4, rgb(245, 245, 255));
    if (S.phase == 0 || S.phase == 1) {
      for (int a = 10; a < 60; a += 8) gfx.rect(240 + (int)(cosf(S.p1) * a), 220 + (int)(sinf(S.p1) * a), 2, 2, rgb(240, 240, 240));
    }
    gfx.rect(80, 236, 320, 8, rgb(20, 40, 20));
    gfx.rect(80, 236, (int)(320 * S.p2), 8, S.phase == 1 ? rgb(240, 210, 80) : rgb(90, 180, 90));
    char b[40]; snprintf(b, sizeof(b), "STROKES %d", S.i1);
    gfx.text(10, 28, b, rgb(210, 240, 210), 1);
    gfx.text(10, 42, S.phase == 1 ? "RELEASE A" : "HOLD A", rgb(180, 210, 180), 1);
  } else if (tId == 15) {
    gfx.rect(0, 22, SW, SH - 22, rgb(26, 16, 24));
    for (int i = 0; i < 8; i++) gfx.rect(20 + i * 56, 26, 2, 190, rgb(36, 24, 36));
    gfx.rect(0, 216, SW, 24, rgb(50, 36, 44));
    gfx.circle(128, 70, 32, rgb(30, 22, 36));
    gfx.text(128, 66, "VS", rgb(90, 70, 100), 1);
    gfx.rect(60, 130, 36, 70, rgb(90, 110, 160));
    gfx.rect(64, 116, 28, 18, rgb(220, 190, 160));
    gfx.rect(190, 130, 36, 70, rgb(160, 70, 70));
    gfx.rect(194, 116, 28, 18, rgb(220, 190, 160));
    if (S.phase == 0 || S.phase == 1) {
      gfx.text(150, 106, S.i1 > 0 ? "DODGE LEFT <-" : "DODGE RIGHT ->", rgb(240, 210, 80), 1);
    } else if (S.phase == 2) {
      gfx.text(168, 106, "COUNTER: A", rgb(90, 220, 220), 1);
    }
    for (int i = 0; i < S.lives; i++) gfx.rect(20 + i * 12, 30, 8, 8, rgb(90, 200, 220));
    for (int i = 0; i < S.i2; i++) gfx.rect(380 + i * 12, 30, 8, 8, rgb(220, 70, 90));
    gfx.text(20, 44, "YOU", rgb(120, 180, 200), 1);
    gfx.text(380, 44, "CLOCK", rgb(220, 140, 150), 1);
  } else {
    gfx.gradientV(22, SH, rgb(26, 18, 32), rgb(10, 8, 16));
    gfx.circle(300, 96, 30, rgb(208, 90, 208));
    gfx.circle(300, 96, 22, rgb(90, 34, 90));
    gfx.circle(292, 90, 4, rgb(250, 220, 250));
    gfx.circle(308, 90, 4, rgb(250, 220, 250));
    gfx.rect(280, 112, 40, 4, rgb(250, 220, 250));
    gfx.rect(40, 190, 140, 40, rgba(8, 8, 14, 0.9f));
    gfx.frameRect(40, 190, 140, 40, rgb(80, 110, 150));
    gfx.text(46, 196, "KAEL", rgb(160, 210, 240), 1);
    gfx.rect(120, 196, 52, 6, rgb(30, 20, 24));
    gfx.rect(120, 196, (int)(52 * clampf(S.lives / 20.0f, 0, 1)), 6, rgb(90, 200, 160));
    for (int i = 0; i < 6; i++) gfx.rect(120 + i * 9, 206, 7, 5, i < S.i1 ? rgb(80, 110, 224) : rgb(24, 24, 38));
    gfx.text(120, 196, "", rgb(0, 0, 0), 1);
    char b[32]; snprintf(b, sizeof(b), "ENEMY %d", S.i2);
    gfx.text(260, 132, b, rgb(230, 170, 250), 1);
    gfx.rect(260, 142, 120, 6, rgb(30, 20, 34));
    gfx.rect(260, 142, (int)(120 * clampf(S.i2 / 16.0f, 0, 1)), 6, rgb(210, 90, 210));
    const char* items[3] = { "ATTACK", "MAGIC 3", "MEND 2" };
    for (int i = 0; i < 3; i++) {
      int y = 190 + i * 16;
      bool on = (S.sel == i && S.phase == 0);
      gfx.rect(350, y, 110, 14, on ? rgba(40, 60, 90, 0.9f) : rgba(10, 10, 16, 0.9f));
      gfx.frameRect(350, y, 110, 14, on ? rgb(150, 200, 240) : rgb(50, 50, 70));
      gfx.text(356, y + 4, items[i], on ? rgb(220, 240, 250) : rgb(120, 130, 150), 1);
    }
    if (S.phase == 1) gfx.text(220, 170, "ENEMY TURN", rgb(220, 150, 170), 1);
  }
}
