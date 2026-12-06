#include "world_impl.h"
#include "content.h"

namespace {
void drawHeart(int x, int y, bool full) {
  u32 c = full ? rgb(228, 62, 78) : rgb(58, 32, 40);
  gfx.circle(x + 4, y + 4, 4, c);
  gfx.circle(x + 9, y + 4, 4, c);
  gfx.tri2d(x, y + 4, x + 13, y + 4, x + 6, y + 12, c);
  if (full) {
    gfx.circle(x + 3, y + 3, 1, rgb(255, 180, 190));
  }
}

Vec3 objectiveTarget(Game& g) {
  if (g.shardCount >= 5 && !(g.story & 2)) return Vec3(-8, 0, 8);
  if (g.shardCount >= 17) return Vec3(0, 0, -36);
  float best = 1e9f; int bi = 0;
  for (int i = 0; i < PED_N; i++) {
    if (g.shard(i)) continue;
    float d = len2(gPed[i].x - g.player.x, gPed[i].z - g.player.z);
    if (d < best) { best = d; bi = i; }
  }
  return gPed[bi];
}

void drawCompass(Game& g) {
  int x = 146, y = 6, w = 188, h = 15;
  gfx.rect(x, y, w, h, rgba(6, 10, 18, 0.82f));
  gfx.frameRect(x, y, w, h, rgb(96, 120, 150));
  gfx.rect(x + w / 2, y + 2, 1, h - 4, rgb(90, 110, 130));
  for (int i = 0; i <= 12; i++) {
    int tx = x + 8 + i * (w - 16) / 12;
    gfx.rect(tx, y + h - 4, 1, i % 3 == 0 ? 3 : 2, rgb(80, 100, 120));
  }
  gfx.text(x + 10, y + 4, "W", rgb(120, 150, 175), 1);
  gfx.text(x + w / 2 - 3, y + 4, "N", rgb(220, 230, 240), 1);
  gfx.text(x + w - 18, y + 4, "E", rgb(120, 150, 175), 1);

  Vec3 t = objectiveTarget(g);
  float bearing = atan2f(t.x - g.player.x, -(t.z - g.player.z));
  float mx = x + w / 2 + clampf(bearing / PI, -1, 1) * (w / 2 - 10);
  int ix = (int)mx;
  gfx.rect(ix - 1, y + 3, 3, 3, rgb(240, 210, 100));
  gfx.rect(ix - 3, y + 5, 7, 2, rgb(240, 210, 100));
  float dist = len2(t.x - g.player.x, t.z - g.player.z);
  char db[32]; snprintf(db, sizeof(db), "%dm", (int)dist);
  gfx.textShadow((int)mx - gfx.textW(db, 1) / 2, y + h + 2, db, rgb(220, 200, 140), 1);
}

void drawMap(Game& g) {
  int x0 = SW - 102, y0 = SH - 102, size = 94;
  drawPanel(x0, y0, size, size, rgba(110, 130, 160, 0.8f), rgba(6, 10, 16, 0.85f));
  int cx = x0 + size / 2, cy = y0 + size / 2;
  float sc = 0.74f;
  gfx.circle(cx, cy, (int)(25 * sc), rgb(52, 56, 68));
  gfx.circle(cx, cy, (int)(22 * sc), rgb(34, 38, 48));
  gfx.circle((int)(cx + POND_X * sc), (int)(cy + POND_Z * sc), (int)(POND_R * sc), rgb(30, 58, 78));

  // gate
  gfx.rect(cx - 2, (int)(cy - 36 * sc) - 2, 5, 4, g.shardCount >= 17 ? rgb(240, 210, 90) : rgb(90, 84, 110));
  // pedestals
  for (int i = 0; i < PED_N; i++) {
    int px = (int)(cx + gPed[i].x * sc), py = (int)(cy + gPed[i].z * sc);
    gfx.circle(px, py, 2, g.shard(i) ? TRIALS[i].color : rgb(96, 102, 120));
  }
  // npcs
  gfx.rect((int)(cx - 8 * sc) - 1, (int)(cy + 8 * sc) - 1, 3, 3, rgb(90, 180, 210));
  gfx.rect((int)(cx + 8 * sc) - 1, (int)(cy + 8 * sc) - 1, 3, 3, rgb(160, 120, 210));
  // chest
  if (!gChestOpen) gfx.rect((int)(cx + 37 * sc) - 1, (int)(cy - 17 * sc) - 1, 4, 4, rgb(240, 210, 120));
  // enemies
  for (int i = 0; i < gEnemyCount; i++) {
    if (!gEnemies[i].alive) continue;
    gfx.rect((int)(cx + gEnemies[i].pos.x * sc) - 1, (int)(cy + gEnemies[i].pos.z * sc) - 1, 3, 3, rgb(220, 70, 80));
  }
  // player arrow
  int px = (int)(cx + g.player.x * sc), py = (int)(cy + g.player.z * sc);
  int ax = (int)(px + gFaceX * 5), ay = (int)(py + gFaceZ * 5);
  int rx = (int)(px - gFaceZ * 3), ry = (int)(py + gFaceX * 3);
  int lx = (int)(px + gFaceZ * 3), ly = (int)(py - gFaceX * 3);
  gfx.tri2d(ax, ay, rx, ry, lx, ly, rgb(240, 230, 140));
  gfx.text(x0 + 4, y0 + 3, "MAP", rgb(130, 150, 170), 1);
  gfx.text(x0 + size - 14, y0 + 3, "N", rgb(180, 190, 200), 1);
}
}

void worldDrawHud(Game& g) {
  // hearts
  int n = g.maxhp > 8 ? 8 : g.maxhp;
  for (int i = 0; i < n; i++) drawHeart(8 + i * 14, 6, i < g.hp);
  // stamina
  gfx.rect(8, 24, 86, 5, rgb(16, 26, 24));
  gfx.rect(8, 24, (int)(86 * clampf(g.stamina / g.maxStamina, 0, 1)), 5, g.stamina < 25 ? rgb(220, 150, 60) : rgb(90, 200, 150));
  gfx.frameRect(8, 24, 86, 5, rgb(50, 80, 70));

  // quest
  drawPanel(6, 34, 236, 30, rgba(90, 110, 140, 0.7f), rgba(6, 10, 18, 0.8f));
  gfx.text(10, 38, "QUEST", rgb(240, 210, 100), 1);
  gfx.text(10, 49, questObjective(g), rgb(214, 224, 238), 1);

  // shards
  char sb[40]; snprintf(sb, sizeof(sb), "SHARDS %d/17", g.shardCount);
  gfx.textShadow(8, 69, sb, rgb(140, 210, 230), 1);

  drawCompass(g);
  if (gDuel >= 0) {
    gfx.textShadow(150, 31, "DUEL - ERASE IT", rgb(240, 120, 100), 1);
    WEnemy& e = gEnemies[gDuel];
    int w = 120;
    gfx.rect(240 - w / 2, 42, w, 5, rgb(30, 16, 20));
    gfx.rect(240 - w / 2, 42, (int)(w * clampi(e.hp, 0, e.maxhp) / (float)e.maxhp), 5, rgb(230, 80, 90));
  } else if (gLock >= 0) {
    gfx.textShadow(150, 31, "LOCKED", rgb(240, 200, 120), 1);
  } else {
    gfx.textShadow(150, 31, "C: LOCK-ON", rgb(100, 120, 140), 1);
  }

  // prompt
  const char* pr = worldPrompt(g);
  if (pr[0]) {
    int w = gfx.textW(pr, 1) + 16;
    if (w > 360) w = 360;
    gfx.rect(8, SH - 26, w, 16, rgba(6, 10, 18, 0.86f));
    gfx.frameRect(8, SH - 26, w, 16, rgb(90, 120, 150));
    gfx.text(16, SH - 22, pr, rgb(210, 230, 240), 1);
  }

  // small toast
  if (g.toastT > 0 && g.toast[0]) {
    int w = gfx.textW(g.toast, 1) + 14;
    if (w > 340) w = 340;
    gfx.rect(8, SH - 48, w, 15, rgba(8, 12, 20, 0.9f));
    gfx.frameRect(8, SH - 48, w, 15, rgb(70, 100, 120));
    gfx.text(15, SH - 44, g.toast, rgb(200, 220, 230), 1);
  }

  // big toast
  if (g.bigT > 0 && g.big[0]) {
    int w = gfx.textW(g.big, 2) + 40;
    int x = (SW - w) / 2, y = 96;
    drawPanel(x, y, w, 38, rgb(220, 190, 110), rgba(8, 10, 18, 0.9f));
    gfx.text(x + 20, y + 12, g.big, rgb(248, 228, 160), 2);
  }

  drawMap(g);

  if (g.hurtFlash > 0) gfx.tint(rgb(170, 24, 24), g.hurtFlash * 0.45f);
  if (g.hp <= 2 && g.hp > 0) {
    float pulse = 0.25f + 0.2f * (0.5f + 0.5f * sinf(g.time * 6));
    gfx.tint(rgb(150, 20, 20), pulse * 0.25f);
  }
}
