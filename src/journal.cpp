#include "world_impl.h"
#include "content.h"
#include "audio.h"

namespace {
const char* TABS[4] = { "QUEST", "SHARDS", "CONTROLS", "MAP" };

void tabQuest(Game& g, int x, int y, int w, int h) {
  gfx.text(x + 12, y + 10, "CURRENT OBJECTIVE", rgb(240, 210, 100), 1);
  gfx.textWrap(x + 12, y + 24, w - 24, questObjective(g), rgb(226, 234, 246), 1, 12);
  gfx.line(x + 12, y + 44, x + w - 12, y + 44, rgb(60, 74, 96), 1);
  const char* lines[6];
  int n = 0;
  lines[n++] = "Restore the erased memories in the pedestals around the plaza.";
  if (g.shardCount >= 5) lines[n++] = "Five shards wake the Gear. Speak with Mira.";
  if (g.story & 2) lines[n++] = "The Gear is online. It will answer the Choir.";
  if (g.shardCount >= 10) lines[n++] = "The Choir has noticed you. Keep going.";
  if (g.shardCount >= 17) lines[n++] = "The north gate is open. The final duel waits.";
  lines[n++] = "The chest east of the plaza holds a heart container.";
  for (int i = 0; i < n; i++) {
    gfx.textWrap(x + 12, y + 54 + i * 24, w - 24, lines[i], rgb(180, 192, 210), 1, 12);
  }
  gfx.text(x + 12, y + h - 20, "TIP: FOLLOW THE GOLD MARKER ON THE COMPASS.", rgb(100, 130, 150), 1);
}

void tabShards(Game& g, int x, int y, int w, int h) {
  gfx.text(x + 12, y + 10, "MEMORY SHARDS", rgb(240, 210, 100), 1);
  for (int i = 0; i < 17; i++) {
    int col = i % 2;
    int row = i / 2;
    int lx = x + 12 + col * (w / 2);
    int ly = y + 28 + row * 22;
    bool lit = g.shard(i);
    u32 c = lit ? TRIALS[i].color : rgb(92, 98, 116);
    gfx.rect(lx, ly + 2, 7, 7, c);
    char line[48];
    snprintf(line, sizeof(line), "%02d %s", i + 1, TRIAL_SHORT[i]);
    gfx.text(lx + 12, ly, line, c, 1);
    gfx.text(lx + 12 + gfx.textW(line, 1) + 6, ly, lit ? "RESTORED" : "LOST", lit ? rgb(120, 190, 140) : rgb(110, 90, 100), 1);
  }
  char count[48];
  snprintf(count, sizeof(count), "%d / 17 RESTORED", g.shardCount);
  gfx.text(x + w - 140, y + 10, count, rgb(150, 220, 230), 1);
  gfx.text(x + 12, y + h - 20, "EVERY SHARD IS A PLAYABLE MEMORY. WALK UP AND PRESS Z.", rgb(100, 130, 150), 1);
}

void tabControls(Game& g, int x, int y, int w, int h) {
  (void)g;
  gfx.text(x + 12, y + 10, "CONTROLS", rgb(240, 210, 100), 1);
  const char* rows[10][2] = {
    { "MOVE", "ARROWS / WASD" },
    { "ATTACK / INTERACT", "Z" },
    { "SHIELD (HOLD)", "X" },
    { "DODGE ROLL", "TAP X WHILE MOVING" },
    { "LOCK ON / OFF", "C" },
    { "JUMP", "SPACE" },
    { "SPRINT", "SHIFT" },
    { "JOURNAL", "ESC / ENTER" },
    { "ENTER A TRIAL", "Z AT A PEDESTAL" },
    { "SKIP CINEMATIC", "ENTER" }
  };
  for (int i = 0; i < 10; i++) {
    int ly = y + 30 + i * 16;
    gfx.text(x + 16, ly, rows[i][0], rgb(180, 200, 220), 1);
    gfx.text(x + w / 2 + 10, ly, rows[i][1], rgb(230, 236, 246), 1);
  }
  gfx.text(x + 12, y + h - 20, "CLASSIC ACTION COMBAT, A COMPASS, AND A JOURNAL THAT TRACKS EVERY QUEST.", rgb(100, 130, 150), 1);
}

void tabMap(Game& g, int x, int y, int w, int h) {
  (void)h;
  gfx.text(x + 12, y + 10, "AETHER PLAZA", rgb(240, 210, 100), 1);
  int size = 196;
  int mx = x + (w - size) / 2, my = y + 28;
  drawPanel(mx, my, size, size, rgb(110, 130, 160), rgba(6, 10, 16, 0.85f));
  int cx = mx + size / 2, cy = my + size / 2;
  float sc = 1.5f;
  gfx.circle(cx, cy, (int)(25 * sc), rgb(52, 56, 68));
  gfx.circle(cx, cy, (int)(22 * sc), rgb(34, 38, 48));
  gfx.circle((int)(cx + POND_X * sc), (int)(cy + POND_Z * sc), (int)(POND_R * sc), rgb(30, 58, 78));
  gfx.rect(cx - 2, (int)(cy - 36 * sc) - 3, 5, 5, g.shardCount >= 17 ? rgb(240, 210, 90) : rgb(90, 84, 110));
  for (int i = 0; i < PED_N; i++) {
    int px = (int)(cx + gPed[i].x * sc), py = (int)(cy + gPed[i].z * sc);
    gfx.circle(px, py, 3, g.shard(i) ? TRIALS[i].color : rgb(96, 102, 120));
  }
  gfx.rect((int)(cx - 8 * sc) - 1, (int)(cy + 8 * sc) - 1, 4, 4, rgb(90, 180, 210));
  gfx.rect((int)(cx + 8 * sc) - 1, (int)(cy + 8 * sc) - 1, 4, 4, rgb(160, 120, 210));
  if (!gChestOpen) gfx.rect((int)(cx + 37 * sc) - 2, (int)(cy - 17 * sc) - 2, 5, 5, rgb(240, 210, 120));
  for (int i = 0; i < gEnemyCount; i++) {
    if (!gEnemies[i].alive) continue;
    gfx.rect((int)(cx + gEnemies[i].pos.x * sc) - 1, (int)(cy + gEnemies[i].pos.z * sc) - 1, 4, 4, rgb(220, 70, 80));
  }
  int px = (int)(cx + g.player.x * sc), py = (int)(cy + g.player.z * sc);
  gfx.circle(px, py, 3, rgb(240, 230, 140));
  gfx.text(mx + 6, my + 4, "N", rgb(200, 210, 220), 1);
  const char* legend[4] = { "GOLD: YOU", "RED: HOLLOWS", "BLUE: MIRA / SABLE", "YELLOW: HEART CHEST" };
  for (int i = 0; i < 4; i++) gfx.text(x + 16, my + size + 10 + i * 12, legend[i], rgb(130, 150, 170), 1);
}
}

void journalUpdate(Game& g, float dt) {
  (void)dt;
  if (g.in.p(K_LEFT)) { g.journalTab = (g.journalTab + 3) % 4; audioSfx(7); }
  if (g.in.p(K_RIGHT)) { g.journalTab = (g.journalTab + 1) % 4; audioSfx(7); }
}

void journalDraw(Game& g) {
  gfx.clear(rgb(6, 8, 14));
  gfx.gradientV(0, SH, rgb(14, 20, 34), rgb(4, 6, 10));
  for (int i = 0; i < 80; i++) gfx.blend((int)fmodf(i * 83.1f, 480), (int)fmodf(i * 47.7f, 270), rgb(120, 160, 210), 0.06f);

  gfx.text(20, 16, "JOURNAL", rgb(238, 228, 190), 2);
  gfx.text(150, 22, "AETHERGEAR", rgb(110, 150, 180), 1);
  gfx.line(20, 36, SW - 20, 36, rgb(70, 90, 120), 1);

  for (int i = 0; i < 4; i++) {
    int x = 20 + i * 112;
    bool on = g.journalTab == i;
    gfx.rect(x, 44, 104, 18, on ? rgba(40, 64, 92, 0.9f) : rgba(14, 18, 26, 0.9f));
    gfx.frameRect(x, 44, 104, 18, on ? rgb(180, 200, 220) : rgb(60, 74, 96));
    gfx.text(x + 10, 49, TABS[i], on ? rgb(240, 246, 252) : rgb(130, 146, 170), 1);
  }

  int cx = 20, cy = 70, cw = SW - 40, ch = SH - 106;
  drawPanel(cx, cy, cw, ch, rgb(96, 118, 146), rgba(8, 12, 20, 0.92f));
  if (g.journalTab == 0) tabQuest(g, cx, cy, cw, ch);
  else if (g.journalTab == 1) tabShards(g, cx, cy, cw, ch);
  else if (g.journalTab == 2) tabControls(g, cx, cy, cw, ch);
  else tabMap(g, cx, cy, cw, ch);

  gfx.text(20, SH - 22, "ESC CLOSE    LEFT / RIGHT TAB", rgb(110, 130, 155), 1);
  char stats[80];
  snprintf(stats, sizeof(stats), "HEARTS %d/%d   STAMINA %d%%   SHARDS %d/17", g.hp, g.maxhp, (int)g.stamina, g.shardCount);
  gfx.text(SW - 8 - gfx.textW(stats, 1), SH - 22, stats, rgb(150, 190, 200), 1);
  gfx.vignette();
}
