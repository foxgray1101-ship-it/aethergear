#include "game.h"
#include "audio.h"
#include "trials_impl.h"

TS S;
int tId = -1;
int trialId = -1;
bool trialDone = false;
int trialWin = 0;
static int result = -1;
static float endT = 0;

void addEnt(float x, float y, float vx, float vy, int hp, int state) {
  if (S.ne >= 30) return;
  Ent& e = S.e[S.ne++];
  e.x = x; e.y = y; e.vx = vx; e.vy = vy; e.hp = hp; e.state = state; e.t = 0;
}
void addBullet(float x, float y, float vx, float vy) {
  if (S.nb >= 48) return;
  int i = S.nb++;
  S.bx[i] = x; S.by[i] = y; S.bvx[i] = vx; S.bvy[i] = vy;
}

void finishTrial(int win) {
  if (result >= 0) return;
  result = win;
  endT = 1.5f;
  audioSfx(win ? 3 : 1);
}

void trialStart(int id) {
  memset(&S, 0, sizeof(S));
  S.lives = 3;
  tId = id;
  trialId = id;
  result = -1;
  endT = 0;
  trialDone = false;
  trialWin = 0;
  S.phase = 0;
  if (id <= 5) trialAInit(id);
  else if (id <= 11) trialBInit(id);
  else trialCInit(id);
  audioSetTrack(5);
}

void trialUpdate(Game& g, float dt) {
  if (result >= 0) {
    endT -= dt;
    if (endT <= 0) { trialDone = true; trialWin = result; }
    return;
  }
  S.t += dt;
  if (g.in.p(K_MENU)) { finishTrial(0); return; }
  if (tId <= 5) trialAUpdate(dt);
  else if (tId <= 11) trialBUpdate(dt);
  else trialCUpdate(dt);
}

void trialDraw(Game&) {
  gfx.clear(rgb(8, 10, 18));
  gfx.gradientV(22, SH, rgb(14, 18, 30), rgb(6, 6, 12));
  for (int i = 0; i < 40; i++) {
    gfx.blend((int)fmodf(i * 97.3f + S.t * 4, 480), (int)fmodf(i * 61.1f, 240), rgb(120, 160, 200), 0.10f);
  }
  if (tId <= 5) trialADraw();
  else if (tId <= 11) trialBDraw();
  else trialCDraw();

  // header
  gfx.rect(0, 0, SW, 22, rgba(6, 8, 14, 0.92f));
  gfx.rect(0, 21, SW, 1, TRIALS[tId].color);
  char hd[80];
  snprintf(hd, sizeof(hd), "TRIAL %02d  %s", tId + 1, TRIALS[tId].name);
  gfx.text(8, 7, hd, TRIALS[tId].color, 1);
  gfx.text(SW - 122, 7, "ESC: ABANDON", rgb(80, 96, 120), 1);
  gfx.text(8, SH - 10, TRIALS[tId].hint, rgb(70, 90, 110), 1);

  if (result >= 0) {
    gfx.dim(0.55f);
    int bw = 300, bh = 74;
    int bx = (SW - bw) / 2, by = (SH - bh) / 2;
    drawPanel(bx, by, bw, bh, result ? rgb(120, 230, 200) : rgb(220, 90, 90), rgba(6, 8, 16, 0.95f));
    gfx.text(bx + 20, by + 14, result ? "SHARD RESTORED" : "FRAGMENT LOST", result ? rgb(150, 240, 210) : rgb(230, 120, 120), 2);
    gfx.text(bx + 20, by + 42, result ? "The memory returns to the reliquary." : "The memory fades. Try again.", rgb(160, 170, 190), 1);
    if (S.score) {
      char sc[32]; snprintf(sc, sizeof(sc), "SCORE %d", S.score);
      gfx.text(bx + 20, by + 56, sc, rgb(110, 130, 150), 1);
    }
  }
}
