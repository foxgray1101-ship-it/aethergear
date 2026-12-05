#include "game.h"
#include "audio.h"
#include "trials_impl.h"

namespace {
const int PZ_SHAPES[4][4][2] = {
  { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 } },
  { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 } },
  { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 1, 1 } },
  { { 0, 0 }, { 0, 1 }, { 0, 2 }, { 1, 2 } }
};
const int PZ_COL[20] = { 0 };
int PZ_OX = 170, PZ_OY = 38, PZ_CELL = 14, PZ_W = 10, PZ_H = 14;

void pzCell(int piece, int rot, int k, int& x, int& y) {
  x = PZ_SHAPES[piece][k][0];
  y = PZ_SHAPES[piece][k][1];
  for (int r = 0; r < rot; r++) { int nx = -y, ny = x; x = nx; y = ny; }
  int minx = 99, miny = 99;
  for (int i = 0; i < 4; i++) {
    int cx, cy; int px = PZ_SHAPES[piece][i][0], py = PZ_SHAPES[piece][i][1];
    for (int r = 0; r < rot; r++) { int nx = -py, ny = px; px = nx; py = ny; }
    minx = std::min(minx, px); miny = std::min(miny, py);
  }
  x -= minx; y -= miny;
}

bool pzHit(int px, int py, int piece, int rot) {
  for (int k = 0; k < 4; k++) {
    int cx, cy; pzCell(piece, rot, k, cx, cy);
    int x = px + cx, y = py + cy;
    if (x < 0 || x >= PZ_W || y >= PZ_H) return true;
    if (y >= 0 && S.grid[y][x]) return true;
  }
  return false;
}

void pzSpawn() {
  S.i2 = irand(0, 3);
  S.i3 = 0;
  S.px = 3;
  S.py = 0;
  S.timer = 0.55f;
  if (pzHit(S.px, S.py, S.i2, S.i3)) finishTrial(0);
}

void pzLock() {
  for (int k = 0; k < 4; k++) {
    int cx, cy; pzCell(S.i2, S.i3, k, cx, cy);
    int x = S.px + cx, y = S.py + cy;
    if (y >= 0 && y < PZ_H && x >= 0 && x < PZ_W) S.grid[y][x] = 1 + S.i2;
  }
  int cleared = 0;
  for (int y = PZ_H - 1; y >= 0; y--) {
    bool full = true;
    for (int x = 0; x < PZ_W; x++) if (!S.grid[y][x]) { full = false; break; }
    if (full) {
      for (int yy = y; yy > 0; yy--) for (int x = 0; x < PZ_W; x++) S.grid[yy][x] = S.grid[yy - 1][x];
      for (int x = 0; x < PZ_W; x++) S.grid[0][x] = 0;
      cleared++; y++;
    }
  }
  if (cleared) {
    S.i1 += cleared;
    S.score += cleared * 200;
    audioSfx(3);
    if (S.i1 >= 3) { finishTrial(1); return; }
  }
  pzSpawn();
}
}

void trialBInit(int id) {
  if (id == 6) {
    S.px = 240; S.py = 215; S.lives = 3; S.i1 = 6; S.i2 = 0; S.i3 = irand(0, 2);
    S.timer = 1.0f; S.p1 = 0;
  } else if (id == 7) {
    S.px = 390; S.py = 135; S.p1 = -PI * 0.5f; S.p2 = 0; S.timer = 40; S.i2 = 0; S.i3 = 0;
  } else if (id == 8) {
    memset(S.grid, 0, sizeof(S.grid));
    S.i1 = 0; S.i2 = 0; S.i3 = 0; S.px = 3; S.py = 0; S.timer = 0.55f;
  } else if (id == 9) {
    S.px = 240; S.py = 135; S.i1 = 0; S.i2 = 3; S.i3 = 0; S.timer = 0.6f;
    for (int i = 0; i < 3; i++) addEnt(-20 - i * 40, frand(50, 220), frand(55, 80), frand(-12, 12), 1, 1);
  } else if (id == 10) {
    S.px = 60; S.lives = 6;
    for (int i = 0; i < 4; i++) addEnt(300 + i * 40, 190, 0, 0, 2, 0);
  } else {
    S.px = 240; S.py = 230; S.lives = 3; S.i1 = 0; S.timer = 0.7f;
    for (int i = 0; i < 8; i++) addEnt(frand(30, 450), -20 - i * 42, 0, frand(30, 50), 1, 0);
  }
}

void trialBUpdate(float dt) {
  Input& in = game.in;
  if (tId == 6) {
    float mx = (in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0);
    float my = (in.h(K_DOWN) ? 1 : 0) - (in.h(K_UP) ? 1 : 0);
    float l = len2(mx, my);
    if (l > 0) { S.px = clampf(S.px + mx / l * 110 * dt, 40, 440); S.py = clampf(S.py + my / l * 110 * dt, 70, 230); }
    if (in.p(K_B)) { S.i2 = (S.i2 + 1) % 3; audioSfx(7); }
    S.timer -= dt;
    if (S.timer <= 0) {
      S.timer = 1.05f;
      float a = atan2f(S.py - 90, S.px - 240);
      for (int k = -2; k <= 2; k++) addBullet(240, 90, cosf(a + k * 0.26f) * 95, sinf(a + k * 0.26f) * 95);
      audioSfx(1);
    }
    if (in.p(K_A) && S.p1 <= 0) {
      S.p1 = 0.35f;
      if (S.i2 == S.i3) { S.i1--; S.score += 60; audioSfx(3); }
      else audioSfx(1);
      if (S.i1 <= 0) { finishTrial(1); return; }
    }
    S.p1 = fmaxf(0, S.p1 - dt);
    for (int b = 0; b < S.nb; b++) {
      S.bx[b] += S.bvx[b] * dt; S.by[b] += S.bvy[b] * dt;
      if (S.bx[b] < 0 || S.bx[b] > 480 || S.by[b] < 22 || S.by[b] > 260) { S.bx[b] = 9999; continue; }
      if (len2(S.bx[b] - S.px, S.by[b] - S.py) < 12 && S.p1 <= 0) {
        S.bx[b] = 9999; S.lives--; S.p1 = 1.2f; audioSfx(2);
        if (S.lives <= 0) { finishTrial(0); return; }
      }
    }
  } else if (tId == 7) {
    float steer = (in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0);
    S.timer -= dt;
    if (S.timer <= 0) { finishTrial(0); return; }
    if (steer && fabsf(S.p2) > 4) S.p1 += steer * dt * 2.4f * clampf(fabsf(S.p2) / 90, 0, 1);
    if (in.h(K_A)) S.p2 += 150 * dt;
    S.p2 *= 0.995f;
    S.p2 = clampf(S.p2, -40, 195);
    S.px += cosf(S.p1) * S.p2 * dt;
    S.py += sinf(S.p1) * S.p2 * dt;
    float qo = (S.px - 240) * (S.px - 240) / (190.0f * 190.0f) + (S.py - 135) * (S.py - 135) / (110.0f * 110.0f);
    float qi = (S.px - 240) * (S.px - 240) / (90.0f * 90.0f) + (S.py - 135) * (S.py - 135) / (50.0f * 50.0f);
    bool on = qo <= 1 && qi >= 1;
    if (!on) S.p2 *= 0.94f;
    float ang = atan2f((S.py - 135) / 110.0f, (S.px - 240) / 190.0f);
    int sec = ((int)floorf((ang + PI * 2) / (PI * 0.5f))) % 4;
    if (on) {
      if (sec != S.i2) {
        if (sec == 3 && S.i2 == 0) S.p3 = 1;
        else if (sec == 2 && S.p3 == 1) S.p3 = 2;
        else if (sec == 1 && S.p3 == 2) S.p3 = 3;
        else if (sec == 0 && S.p3 == 3) { finishTrial(1); return; }
        else if (sec == 0) S.p3 = 0;
        S.i2 = sec;
      }
    }
  } else if (tId == 8) {
    S.timer -= dt;
    if (S.timer <= 0) {
      S.timer = 0.55f - S.i1 * 0.1f;
      if (pzHit(S.px, S.py + 1, S.i2, S.i3)) pzLock();
      else S.py++;
      if (S.phase == 1) { S.phase = 0; S.timer = 0.05f; }
    }
    if (in.p(K_LEFT) && !pzHit(S.px - 1, S.py, S.i2, S.i3)) S.px--;
    if (in.p(K_RIGHT) && !pzHit(S.px + 1, S.py, S.i2, S.i3)) S.px++;
    if (in.p(K_UP)) {
      int nr = (S.i3 + 1) % 4;
      if (!pzHit(S.px, S.py, S.i2, nr)) { S.i3 = nr; audioSfx(7); }
    }
    if (in.p(K_A)) {
      while (!pzHit(S.px, S.py + 1, S.i2, S.i3)) S.py++;
      pzLock();
    }
  } else if (tId == 9) {
    float mx = (in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0);
    float my = (in.h(K_DOWN) ? 1 : 0) - (in.h(K_UP) ? 1 : 0);
    S.px = clampf(S.px + mx * 160 * dt, 12, 468);
    S.py = clampf(S.py + my * 160 * dt, 34, 236);
    if (in.p(K_A) && S.i2 > 0) {
      S.i2--;
      int best = -1; float bd = 16;
      for (int i = 0; i < S.ne; i++) {
        Ent& e = S.e[i];
        if (e.state != 1) continue;
        float d = len2(S.px - e.x, S.py - e.y);
        if (d < bd) { bd = d; best = i; }
      }
      if (best >= 0) { S.e[best].state = 0; S.i3++; S.score += 100; audioSfx(3); }
      else audioSfx(1);
    }
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.state != 1) continue;
      e.x += e.vx * dt;
      e.y += e.vy * dt + sinf(S.t * 5 + i) * 20 * dt;
      e.y = clampf(e.y, 36, 226);
      if (e.x > 500) e.state = 0;
    }
    int alive = 0; for (int i = 0; i < S.ne; i++) if (S.e[i].state == 1) alive++;
    if (S.i2 <= 0 || alive == 0) {
      S.timer -= dt;
      if (S.timer <= 0) {
        S.i1++;
        if (S.i1 >= 3) { if (S.i3 >= 6) finishTrial(1); else finishTrial(0); return; }
        S.i2 = 3; S.timer = 0.9f; S.ne = 0;
        for (int i = 0; i < 3; i++) addEnt(-20 - i * 40, frand(50, 220), frand(55, 80), frand(-12, 12), 1, 1);
      }
    }
  } else if (tId == 10) {
    S.px = clampf(S.px + ((in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0)) * 90 * dt, 20, 440);
    S.timer = fmaxf(0, S.timer - dt);
    if (in.p(K_A) && S.timer <= 0) {
      S.timer = 0.28f; audioSfx(4);
      for (int i = 0; i < S.ne; i++) {
        Ent& e = S.e[i];
        if (e.hp > 0 && fabsf(e.x - S.px) < 26) { e.hp--; S.score += 40; }
      }
    }
    if (in.p(K_B) && S.timer <= 0) {
      S.timer = 0.5f; audioSfx(2);
      for (int i = 0; i < S.ne; i++) {
        Ent& e = S.e[i];
        if (e.hp > 0 && fabsf(e.x - S.px) < 34) { e.hp -= 2; S.score += 60; }
      }
    }
    int alive = 0;
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) continue;
      alive++;
      float d = S.px - e.x;
      if (fabsf(d) > 24) e.x += (d > 0 ? 1 : -1) * 24 * dt;
      else {
        e.t -= dt;
        if (e.t <= 0) {
          e.t = 1.4f;
          S.lives--; audioSfx(2);
          if (S.lives <= 0) { finishTrial(0); return; }
        }
      }
    }
    if (alive == 0) { S.score += 300; finishTrial(1); }
  } else {
    float mx = (in.h(K_RIGHT) ? 1 : 0) - (in.h(K_LEFT) ? 1 : 0);
    float my = (in.h(K_DOWN) ? 1 : 0) - (in.h(K_UP) ? 1 : 0);
    S.px = clampf(S.px + mx * 150 * dt, 14, 466);
    S.py = clampf(S.py + my * 150 * dt, 60, 244);
    S.timer = fmaxf(0, S.timer - dt);
    if (in.h(K_A) && S.timer <= 0) { addBullet(S.px, S.py - 10, 0, -330); S.timer = 0.14f; audioSfx(0); }
    for (int b = 0; b < S.nb; b++) {
      S.bx[b] += S.bvx[b] * dt; S.by[b] += S.bvy[b] * dt;
      if (S.by[b] < -10) { S.bx[b] = 9999; continue; }
      for (int i = 0; i < S.ne; i++) {
        Ent& e = S.e[i];
        if (e.hp <= 0) continue;
        if (len2(S.bx[b] - e.x, S.by[b] - e.y) < 14) { e.hp = 0; e.state = 1; S.bx[b] = 9999; S.score += 60; audioSfx(2); break; }
      }
    }
    int kills = 0;
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) { if (e.state == 1) kills++; continue; }
      e.y += e.vy * dt;
      e.x += sinf(S.t * 2 + i) * 20 * dt;
      if (e.y > 250) { e.hp = 0; e.state = 2; S.lives--; audioSfx(2); }
      if (len2(S.px - e.x, S.py - e.y) < 16 && S.p1 <= 0) {
        S.lives--; S.p1 = 1.4f; audioSfx(2);
        if (S.lives <= 0) { finishTrial(0); return; }
      }
    }
    S.p1 = fmaxf(0, S.p1 - dt);
    if (kills >= 8) { S.score += 300; finishTrial(1); }
  }
}

void trialBDraw() {
  if (tId == 6) {
    gfx.rect(0, 22, SW, SH - 22, rgb(12, 16, 30));
    for (int x = 0; x < SW; x += 20) gfx.rect(x, 22, 1, 240, rgb(20, 26, 46));
    for (int y = 24; y < SH; y += 20) gfx.rect(0, y, SW, 1, rgb(20, 26, 46));
    u32 col[3] = { rgb(90, 210, 210), rgb(230, 140, 70), rgb(210, 100, 210) };
    gfx.circle(240, 90, 26, shade(col[S.i3], 0.3f));
    gfx.circle(240, 90, 20, col[S.i3]);
    gfx.circle(240, 90, 12, rgb(12, 16, 30));
    for (int b = 0; b < S.nb; b++) if (S.bx[b] < 9000) gfx.circle((int)S.bx[b], (int)S.by[b], 4, rgb(230, 100, 90));
    if (S.p1 > 0.2f) gfx.glow((int)S.px, (int)S.py, 26, rgb(200, 240, 255), 0.3f);
    gfx.rect((int)S.px - 7, (int)S.py - 12, 14, 24, rgb(80, 110, 160));
    gfx.rect((int)S.px - 5, (int)S.py - 18, 10, 8, rgb(220, 190, 150));
    for (int i = 0; i < 3; i++) {
      gfx.rect(160 + i * 60, 236, 50, 18, i == S.i2 ? col[i] : rgba(20, 26, 40, 0.9f));
      gfx.frameRect(160 + i * 60, 236, 50, 18, col[i]);
      const char* w[3] = { "VOLT", "EMBER", "VOID" };
      gfx.text(166 + i * 60, 241, w[i], i == S.i2 ? rgb(10, 12, 18) : col[i], 1);
    }
    gfx.text(10, 28, "MATCH THE RING", rgb(170, 190, 220), 1);
    char b[32]; snprintf(b, sizeof(b), "BOSS %d", S.i1);
    gfx.text(400, 28, b, col[S.i3], 1);
    for (int i = 0; i < S.lives; i++) gfx.rect(10 + i * 10, 42, 7, 7, rgb(220, 70, 70));
  } else if (tId == 7) {
    gfx.rect(0, 22, SW, SH - 22, rgb(16, 30, 20));
    gfx.ellipse(240, 135, 190, 110, rgb(38, 38, 46));
    gfx.ellipse(240, 135, 90, 50, rgb(16, 30, 20));
    for (int i = 0; i < 36; i++) {
      float a = i * (2 * PI / 36);
      gfx.rect(240 + (int)(cosf(a) * 140) - 1, 135 + (int)(sinf(a) * 80) - 1, 2, 2, rgb(80, 80, 94));
    }
    gfx.rect(240 + 90, 133, 60, 5, rgb(220, 220, 230));
    gfx.rect(240 + 90, 133, 12, 5, rgb(30, 30, 36));
    gfx.rect(240 + 138, 133, 12, 5, rgb(30, 30, 36));
    NES_DUMMY:;
    int cx = (int)S.px, cy = (int)S.py;
    gfx.rect(cx - 6, cy - 10, 12, 20, rgb(220, 64, 64));
    gfx.rect(cx - 5, cy - 7, 10, 6, rgb(240, 210, 80));
    char b[48]; snprintf(b, sizeof(b), "TIME %d  SPEED %d", (int)ceilf(S.timer), (int)fabsf(S.p2));
    gfx.text(10, 28, b, rgb(150, 220, 160), 1);
    gfx.text(300, 28, "A GAS  B BRAKE", rgb(140, 180, 150), 1);
  } else if (tId == 8) {
    gfx.rect(0, 22, SW, SH - 22, rgb(10, 10, 18));
    for (int y = 0; y < PZ_H; y++) for (int x = 0; x < PZ_W; x++) {
      int px = PZ_OX + x * PZ_CELL, py = PZ_OY + y * PZ_CELL;
      gfx.rect(px, py, PZ_CELL - 1, PZ_CELL - 1, rgb(18, 18, 28));
      if (S.grid[y][x]) {
        u32 c[4] = { rgb(89, 214, 214), rgb(242, 210, 75), rgb(208, 90, 208), rgb(90, 196, 90) };
        gfx.rect(px + 1, py + 1, PZ_CELL - 3, PZ_CELL - 3, c[(S.grid[y][x] - 1) % 4]);
      }
    }
    for (int k = 0; k < 4; k++) {
      int cx, cy; pzCell(S.i2, S.i3, k, cx, cy);
      int x = S.px + cx, y = S.py + cy;
      if (y >= 0) {
        u32 c[4] = { rgb(89, 214, 214), rgb(242, 210, 75), rgb(208, 90, 208), rgb(90, 196, 90) };
        gfx.rect(PZ_OX + x * PZ_CELL + 1, PZ_OY + y * PZ_CELL + 1, PZ_CELL - 3, PZ_CELL - 3, c[S.i2]);
      }
    }
    gfx.frameRect(PZ_OX - 2, PZ_OY - 2, PZ_W * PZ_CELL + 4, PZ_H * PZ_CELL + 4, rgb(70, 70, 100));
    char b[40]; snprintf(b, sizeof(b), "LINES %d/3", S.i1);
    gfx.text(10, 28, b, rgb(210, 160, 240), 1);
    gfx.text(10, 42, "LEFT/RIGHT", rgb(110, 120, 150), 1);
    gfx.text(10, 54, "UP ROTATE", rgb(110, 120, 150), 1);
    gfx.text(10, 66, "A DROP", rgb(110, 120, 150), 1);
  } else if (tId == 9) {
    gfx.gradientV(22, SH, rgb(10, 16, 28), rgb(6, 8, 14));
    gfx.circle(420, 50, 18, rgb(220, 226, 240));
    gfx.circle(410, 44, 16, rgb(10, 16, 28));
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.state != 1) continue;
      gfx.circle((int)e.x, (int)e.y, 6, rgb(200, 184, 120));
      gfx.circle((int)e.x - 5, (int)e.y - 3, 4, rgb(170, 150, 90));
      gfx.circle((int)e.x + 5, (int)e.y + 3, 4, rgb(170, 150, 90));
    }
    gfx.frameRect((int)S.px - 9, (int)S.py - 9, 18, 18, rgb(242, 210, 75));
    gfx.rect((int)S.px - 14, (int)S.py, 5, 2, rgb(242, 210, 75));
    gfx.rect((int)S.px + 9, (int)S.py, 5, 2, rgb(242, 210, 75));
    char b[48]; snprintf(b, sizeof(b), "WAVE %d/3  SHELLS %d  HITS %d", S.i1 + 1, S.i2, S.i3);
    gfx.text(10, 28, b, rgb(240, 220, 150), 1);
  } else if (tId == 10) {
    gfx.rect(0, 22, SW, SH - 22, rgb(26, 18, 26));
    gfx.rect(0, 120, SW, SH - 120, rgb(44, 38, 48));
    for (int i = 0; i < 14; i++) gfx.rect((i * 37) % SW, 26 + (i * 23) % 90, 18, 8, rgb(52, 26, 26));
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) continue;
      gfx.rect((int)e.x - 8, (int)e.y - 26, 16, 26, rgb(80, 56, 90));
      gfx.rect((int)e.x - 6, (int)e.y - 36, 12, 10, rgb(220, 190, 160));
      gfx.rect((int)e.x - 9, (int)e.y - 34, 4, 8, rgb(220, 190, 160));
      gfx.rect((int)e.x + 5, (int)e.y - 34, 4, 8, rgb(220, 190, 160));
    }
    if (S.p1 > 0.2f) gfx.glow(60, 200, 26, rgb(240, 200, 120), 0.3f);
    gfx.rect((int)S.px - 7, 174, 14, 30, rgb(80, 110, 150));
    gfx.rect((int)S.px - 5, 166, 10, 10, rgb(220, 190, 160));
    for (int i = 0; i < S.lives; i++) gfx.rect(10 + i * 9, 28, 6, 6, rgb(220, 70, 70));
    char b[32]; snprintf(b, sizeof(b), "ENEMIES LEFT");
    gfx.text(330, 28, b, rgb(200, 160, 170), 1);
  } else {
    gfx.gradientV(22, SH, rgb(6, 8, 20), rgb(4, 4, 12));
    for (int i = 0; i < 90; i++) gfx.rect((i * 71) % SW, 30 + (i * 43) % 220, 1, 1, rgb(50, 70, 110));
    for (int i = 0; i < S.ne; i++) {
      Ent& e = S.e[i];
      if (e.hp <= 0) continue;
      gfx.rect((int)e.x - 7, (int)e.y - 6, 14, 12, rgb(150, 80, 150));
      gfx.rect((int)e.x - 4, (int)e.y + 5, 8, 3, rgb(80, 40, 80));
    }
    for (int b = 0; b < S.nb; b++) if (S.by[b] > -10) gfx.rect((int)S.bx[b] - 1, (int)S.by[b] - 6, 3, 7, rgb(240, 220, 120));
    gfx.rect((int)S.px - 8, (int)S.py - 4, 16, 12, rgb(80, 130, 180));
    gfx.rect((int)S.px - 3, (int)S.py - 12, 6, 9, rgb(150, 200, 240));
    int kills = 0; for (int i = 0; i < S.ne; i++) if (S.e[i].state == 1) kills++;
    char b[40]; snprintf(b, sizeof(b), "KILLS %d/8  LIVES %d", kills, S.lives);
    gfx.text(10, 28, b, rgb(150, 220, 240), 1);
  }
}
