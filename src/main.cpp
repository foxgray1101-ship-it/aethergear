#include <SDL.h>
#include "core.h"
#include "gfx.h"
#include "game.h"
#include "audio.h"
#include "world_impl.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

Game game;

static SDL_Window* gWin = nullptr;
static SDL_Renderer* gRen = nullptr;
static SDL_Texture* gTex = nullptr;
static bool gRunning = true;

/* ---------------- save / load ---------------- */
void Game::save() {
#ifdef __EMSCRIPTEN__
  char buf[64];
  snprintf(buf, sizeof(buf), "%d %d %d %d %d", shards, story, gear ? 1 : 0, flags, maxhp);
  EM_ASM({ try { localStorage.setItem('aethergear/save', UTF8ToString($0)); } catch (e) {} }, buf);
#else
  FILE* f = fopen("aethergear.sav", "w");
  if (f) { fprintf(f, "%d %d %d %d %d\n", shards, story, gear ? 1 : 0, flags, maxhp); fclose(f); }
#endif
}
void Game::load() {
  char buf[64] = { 0 };
#ifdef __EMSCRIPTEN__
  EM_ASM({ try { var v = localStorage.getItem('aethergear/save'); if (v) stringToUTF8(v, $0, 64); } catch (e) {} }, buf);
#else
  FILE* f = fopen("aethergear.sav", "r");
  if (f) { if (!fgets(buf, sizeof(buf), f)) buf[0] = 0; fclose(f); }
#endif
  if (!buf[0]) return;
  int s = 0, st = 0, g = 0, fl = 0, mh = 6;
  if (sscanf(buf, "%d %d %d %d %d", &s, &st, &g, &fl, &mh) >= 2) {
    shards = s & 0x1ffff;
    shardCount = 0;
    for (int i = 0; i < 17; i++) if (shard(i)) shardCount++;
    story = st;
    gear = g != 0;
    flags = fl;
    maxhp = (mh >= 6 && mh <= 20) ? mh : 6;
    hp = maxhp;
    hasSave = true;
  }
}

void Game::sayToast(const char* s) { snprintf(toast, sizeof(toast), "%s", s ? s : ""); toastT = 3.0f; }
void Game::sayBig(const char* s) { snprintf(big, sizeof(big), "%s", s ? s : ""); bigT = 2.4f; }
void Game::damage(int n) {
  if (n <= 0) return;
  hp -= n;
  if (hp < 0) hp = 0;
  hurtFlash = 0.5f;
  audioSfx(2);
}

void Game::grantShard(int i) {
  if (i < 0 || i > 16) return;
  int before = shardCount;
  shards |= (1 << i);
  shardCount = 0;
  for (int k = 0; k < 17; k++) if (shard(k)) shardCount++;
  if (shardCount > before) save();
}

void Game::startDialogue(int who, int expr, std::initializer_list<const char*> lines) {
  dlgCount = 0;
  for (const char* s : lines) { if (dlgCount < 8) dlg[dlgCount++] = s ? s : ""; }
  dlgOn = true;
  dlgWho = who;
  dlgExpr = expr;
  dlgPos = 0;
  dlgChars = 0;
  dlgT = 0;
  audioSfx(7);
}

void Game::advanceDialogue() {
  if (!dlgOn) return;
  int len = (int)strlen(dlg[dlgPos]);
  if (dlgChars < len) { dlgChars = len; return; }
  dlgPos++;
  if (dlgPos >= dlgCount) {
    dlgOn = false;
    dlgPos = 0;
    dlgChars = 0;
  } else {
    dlgChars = 0;
    dlgT = 0;
    audioSfx(7);
  }
}

/* ---------------- title ---------------- */
static void drawTitle() {
  gfx.clear(rgb(6, 8, 18));
  gfx.gradientV(0, SH, rgb(12, 16, 38), rgb(4, 4, 12));

  for (int i = 0; i < 110; i++) {
    float x = fmodf(i * 97.3f + game.time * (4 + i % 5), 480.0f);
    float y = fmodf(i * 53.7f, 270.0f);
    float tw = 0.45f + 0.55f * (0.5f + 0.5f * sinf(game.time * 2.2f + i));
    gfx.blend((int)x, (int)y, rgb(200, 220, 255), tw * 0.55f);
  }

  // planet
  int px = 372, py = 92, pr = 58;
  gfx.circle(px, py, pr, rgb(24, 42, 68));
  gfx.circle(px - 8, py - 8, pr - 6, rgb(40, 70, 104));
  gfx.circle(px - 22, py - 18, pr - 26, rgb(70, 110, 148));
  for (int i = 0; i < 9; i++) {
    int a = i * 40 + (int)(game.time * 4);
    int rx = px + (int)(cosf(a * PI / 180.0f) * (pr - 14));
    int ry = py + (int)(sinf(a * PI / 180.0f) * (pr - 20));
    gfx.ellipse(rx, ry, 10, 4, rgb(22, 40, 62));
  }
  gfx.glow(px - 20, py - 24, 70, rgb(90, 150, 220), 0.12f);

  // ring / gear
  int gx = 92, gy = 196, gr = 58;
  for (int i = 0; i < 12; i++) {
    float a = game.time * 0.25f + i * PI / 6.0f;
    int x0 = gx + (int)(cosf(a) * (gr - 12));
    int y0 = gy + (int)(sinf(a) * (gr - 12));
    int x1 = gx + (int)(cosf(a) * gr);
    int y1 = gy + (int)(sinf(a) * gr);
    gfx.line(x0, y0, x1, y1, rgb(70, 92, 122), 3);
  }
  gfx.ellipse(gx, gy, gr, gr, rgb(18, 24, 36));
  gfx.ellipse(gx, gy, gr - 8, gr - 8, rgb(10, 14, 22));
  gfx.ellipse(gx, gy, gr - 16, gr - 16, rgb(30, 42, 60));
  gfx.circle(gx, gy, 8, rgb(80, 120, 160));

  // ground silhouette
  int gxs[7] = { 0, 80, 150, 240, 330, 410, 480 };
  int gys[7] = { 244, 226, 236, 220, 232, 222, 240 };
  gfx.poly(gxs, gys, 7, rgb(8, 10, 18));

  // logo
  const char* title = "AETHERGEAR";
  int tw2 = (int)strlen(title) * 8 * 3 + 9 * 4;
  int tx = (SW - tw2) / 2;
  gfx.textShadow(tx + 1, 56, title, rgb(224, 236, 255), 3);
  for (int i = 0; i < 10; i++) {
    char c[2] = { title[i], 0 };
    gfx.text(tx + i * 28, 56, c, rgb(228, 238, 255), 3);
  }
  gfx.text(128, 86, "ECHOES OF THE FALL", rgb(120, 200, 220), 1);
  gfx.line(130, 98, 350, 98, rgb(60, 90, 120), 1);
  gfx.text(100, 101, "AN OPEN-AIR ACTION ADVENTURE", rgb(90, 120, 150), 1);

  // menu
  const char* items[3] = { "NEW GAME", "CONTINUE", "HOW TO PLAY" };
  for (int i = 0; i < 3; i++) {
    if (i == 1 && !game.hasSave) continue;
    bool on = game.titleSel == i;
    int y = 150 + i * 18;
    if (on) {
      gfx.rect(150, y - 3, 180, 15, rgba(20, 40, 60, 0.85f));
      gfx.frameRect(150, y - 3, 180, 15, rgb(70, 130, 150));
      gfx.text(156, y, ">", rgb(140, 240, 240), 1);
    }
    gfx.text(170, y, items[i], on ? rgb(210, 250, 250) : rgb(110, 130, 150), 1);
  }
  gfx.text(150, 232, "M: SOUND    ESC: TOGGLE", rgb(60, 80, 100), 1);
  gfx.text(150, 212, "ARROWS SELECT   ENTER CONFIRM", rgb(70, 90, 110), 1);
  gfx.text(150, 226, "17 SHARDS   ONE GEAR   ONE CHOICE", rgb(60, 80, 100), 1);

  if (game.titleHelp) {
    gfx.rect(20, 40, SW - 40, 190, rgba(6, 10, 18, 0.94f));
    gfx.frameRect(20, 40, SW - 40, 190, rgb(120, 150, 180));
    gfx.text(34, 52, "HOW TO PLAY", rgb(240, 220, 150), 2);
    const char* rows[9][2] = {
      { "MOVE", "ARROWS / WASD" }, { "ATTACK / INTERACT", "Z" }, { "SHIELD (HOLD)", "X" },
      { "DODGE ROLL", "TAP X WHILE MOVING" }, { "LOCK ON / OFF", "C" }, { "JUMP", "SPACE" },
      { "SPRINT", "SHIFT" }, { "JOURNAL / PAUSE", "ESC OR ENTER" }, { "TRIALS", "Z AT A PEDESTAL" }
    };
    for (int i = 0; i < 9; i++) {
      int y = 82 + i * 15;
      gfx.text(50, y, rows[i][0], rgb(170, 196, 220), 1);
      gfx.text(270, y, rows[i][1], rgb(236, 240, 248), 1);
    }
    gfx.text(50, 212, "FOLLOW THE GOLD COMPASS MARKER. THE JOURNAL TRACKS EVERY QUEST.", rgb(110, 140, 165), 1);
    gfx.text(50, 222, "PRESS Z / ENTER TO RETURN", rgb(220, 200, 140), 1);
  }

  gfx.text(6, 258, "ORIGINAL WORK - NO AFFILIATION WITH ANY PUBLISHER", rgb(40, 52, 68), 1);
  gfx.vignette();
}

/* ---------------- dialogue overlay ---------------- */
void drawDialogueOverlay(Game& g) {
  if (!g.dlgOn) return;
  int px = 14, py = 172, pw = 452, ph = 90;
  drawPanel(px, py, pw, ph, rgb(96, 128, 170), rgba(8, 10, 20, 0.92f));
  drawPortrait(g.dlgWho, g.dlgExpr, g.time, px + 6, py + 6, 76, 78);
  const char* names[4] = { "KAEL", "MIRA", "SABLE", "THE CHOIR" };
  gfx.text(px + 92, py + 6, names[g.dlgWho & 3], rgb(150, 210, 240), 1);
  gfx.line(px + 92, py + 18, px + pw - 8, py + 18, rgb(50, 70, 100), 1);

  const char* line = g.dlg[g.dlgPos];
  int chars = (int)strlen(line);
  int shown = (int)(g.dlgChars < chars ? g.dlgChars : chars);
  char part[512];
  if (shown > 511) shown = 511;
  memcpy(part, line, shown);
  part[shown] = 0;
  gfx.textWrap(px + 92, py + 24, pw - 100, part, rgb(226, 232, 244), 1, 12);

  bool ready = (int)g.dlgChars >= chars;
  if (ready && fmodf(g.time, 1.0f) < 0.6f) {
    gfx.text(px + pw - 18, py + ph - 14, "A", rgb(120, 220, 220), 1);
  }
}

void drawPrompt(const char* text, float t) {
  int w = gfx.textW(text, 1) + 16;
  int x = (SW - w) / 2, y = 226;
  gfx.rect(x, y, w, 15, rgba(6, 10, 18, 0.84f));
  gfx.frameRect(x, y, w, 15, rgb(70, 110, 140));
  gfx.text(x + 8, y + 4, text, rgb(190, 230, 235), 1);
  (void)t;
}

/* ---------------- update ---------------- */
static void beginNew() {
  game.shards = 0;
  game.shardCount = 0;
  game.story = 0;
  game.gear = false;
  game.maxhp = 6; game.hp = 6;
  game.stamina = game.maxStamina;
  game.flags = 0;
  game.lockId = -1;
  game.journalTab = 0;
  game.titleHelp = false;
  game.player = Vec3(0, 0, 30);
  game.hasSave = true;
  game.save();
  cinemaStart(0);
  game.st = St::Cinema;
  game.fade = 1.0f;
}

static void beginContinue() {
  game.load();
  if (!game.hasSave || game.shardCount == 0) { beginNew(); return; }
  worldEnter(game);
  game.st = St::World;
  game.fade = 1.0f;
}

static void onConfirm() {
  audioEnsure();
  audioSfx(0);
  if (game.st == St::Title) {
    if (game.titleHelp) { game.titleHelp = false; return; }
    if (game.titleSel == 2) { game.titleHelp = true; return; }
    if (game.titleSel == 1) beginContinue();
    else beginNew();
  }
}

static void update(float dt) {
  game.dt = dt;
  game.time += dt;
  if (game.fade > 0) game.fade = fmaxf(0.0f, game.fade - dt * 1.8f);

  // global confirm routing
  if (game.in.p(K_START) || game.in.p(K_A)) {
    if (game.st == St::Title) { onConfirm(); game.in.clearPressed(); return; }
  }

  switch (game.st) {
    case St::Title:
      if (game.in.p(K_UP)) { game.titleSel = (game.titleSel + 2) % 3; audioSfx(7); }
      if (game.in.p(K_DOWN)) { game.titleSel = (game.titleSel + 1) % 3; audioSfx(7); }
      if (game.in.p(K_MENU)) { audioToggleMute(); audioSfx(7); }
      break;
    case St::Cinema:
      cinemaUpdate(game, dt);
      if (!cinemaActive) {
        if (cinemaId == 0) { game.story |= 1; worldEnter(game); game.st = St::World; audioSetTrack(2); }
        else if (cinemaId == 1) { game.story |= 4; game.st = St::World; game.save(); audioSetTrack(2); }
        else if (cinemaId == 3) { game.story |= 8; game.st = St::World; game.save(); audioSetTrack(2); }
        else { game.st = St::Title; audioSetTrack(1); }
      }
      break;
    case St::World:
      if (game.dlgOn) {
        if (game.in.p(K_A) || game.in.p(K_START)) game.advanceDialogue();
      } else {
        if (game.in.p(K_MENU) || game.in.p(K_START)) { game.st = St::Journal; game.journalTab = 0; audioSfx(7); break; }
        worldUpdate(game, dt);
      }
      break;
    case St::Journal:
      journalUpdate(game, dt);
      if (game.in.p(K_MENU) || game.in.p(K_B) || game.in.p(K_START)) { game.st = St::World; audioSetTrack(2); }
      break;
    case St::Trial:
      trialUpdate(game, dt);
      if (trialDone) {
        trialDone = false;
        if (trialWin) game.grantShard(trialId);
        game.st = St::World;
        game.fade = 0.7f;
        audioSetTrack(2);
      }
      break;
    case St::Battle:
      battleUpdate(game, dt);
      if (battleDone) {
        battleDone = false;
        if (!battleWin) {
          game.st = St::GameOver;
          audioSetTrack(1);
          game.fade = 1.0f;
        } else if (battleFinal) {
          cinemaStart(2);
          game.st = St::Ending;
          game.fade = 1.0f;
        } else {
          game.st = St::World;
          audioSetTrack(2);
        }
      }
      break;
    case St::Ending:
      cinemaUpdate(game, dt);
      if (!cinemaActive) { game.st = St::Title; game.fade = 1.0f; audioSetTrack(1); }
      break;
    case St::GameOver:
      if (game.in.p(K_START)) { game.st = St::Title; game.fade = 1.0f; audioSetTrack(1); }
      break;
  }

}

/* ---------------- render ---------------- */
static void render() {
  switch (game.st) {
    case St::Title: drawTitle(); break;
    case St::Cinema: cinemaDraw(game); break;
    case St::World: worldDraw(game); break;
    case St::Trial: trialDraw(game); break;
    case St::Battle: battleDraw(game); break;
    case St::Journal: journalDraw(game); break;
    case St::Ending: cinemaDraw(game); break;
    case St::GameOver: {
      gfx.clear(rgb(8, 4, 6));
      gfx.gradientV(0, SH, rgb(30, 6, 8), rgb(6, 2, 4));
      gfx.text(128, 104, "THE CHOIR ENDURES", rgb(200, 70, 70), 2);
      gfx.text(150, 140, "PRESS ENTER", rgb(160, 160, 180), 1);
      gfx.text(120, 170, "Your memory was overwritten.", rgb(110, 90, 100), 1);
      gfx.vignette();
    } break;
  }

  if (game.st == St::World && game.dlgOn) drawDialogueOverlay(game);
  if (game.fade > 0) gfx.dim(game.fade);
}

/* ---------------- SDL plumbing ---------------- */
static void handleKey(SDL_Keycode k, bool down) {
  int key = -1;
  switch (k) {
    case SDLK_LEFT: case SDLK_a: key = K_LEFT; break;
    case SDLK_RIGHT: case SDLK_d: key = K_RIGHT; break;
    case SDLK_UP: case SDLK_w: key = K_UP; break;
    case SDLK_DOWN: case SDLK_s: key = K_DOWN; break;
    case SDLK_z: case SDLK_j: key = K_A; break;
    case SDLK_SPACE: key = K_JUMP; break;
    case SDLK_c: key = K_LOCK; break;
    case SDLK_LSHIFT: case SDLK_RSHIFT: key = K_SPRINT; break;
    case SDLK_x: case SDLK_k: key = K_B; break;
    case SDLK_RETURN: case SDLK_KP_ENTER: key = K_START; break;
    case SDLK_ESCAPE: case SDLK_TAB: key = K_MENU; break;
    case SDLK_q: key = K_CAML; break;
    case SDLK_e: key = K_CAMR; break;
    default: break;
  }
  if (key >= 0) {
    audioEnsure();
    game.in.set(key, down);
  }
}

static void present() {
  SDL_UpdateTexture(gTex, nullptr, gfx.fb, SW * sizeof(u32));
  int ww, wh;
  SDL_GetWindowSize(gWin, &ww, &wh);
  float ar = (float)SW / (float)SH;
  int dw = ww, dh = (int)(ww / ar);
  if (dh > wh) { dh = wh; dw = (int)(wh * ar); }
  SDL_Rect dst = { (ww - dw) / 2, (wh - dh) / 2, dw, dh };
  SDL_SetRenderDrawColor(gRen, 0, 0, 0, 255);
  SDL_RenderClear(gRen);
  SDL_RenderCopy(gRen, gTex, nullptr, &dst);
  SDL_RenderPresent(gRen);
}

#ifdef __EMSCRIPTEN__
static void frame() {
  static Uint32 last = 0;
  Uint32 now = SDL_GetTicks();
  float dt = last ? (now - last) / 1000.0f : 0.016f;
  last = now;
  dt = clampf(dt, 0.0f, 0.05f);
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_QUIT) { emscripten_cancel_main_loop(); return; }
    if (e.type == SDL_KEYDOWN) handleKey(e.key.keysym.sym, true);
    if (e.type == SDL_KEYUP) handleKey(e.key.keysym.sym, false);
  }
  update(dt);
  render();
  present();
  game.in.clearPressed();
}
#else
static void frame() {
  static Uint64 last = 0;
  Uint64 now = SDL_GetPerformanceCounter();
  float dt = last ? (float)((double)(now - last) / SDL_GetPerformanceFrequency()) : 0.016f;
  last = now;
  dt = clampf(dt, 0.0f, 0.05f);
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_QUIT) { gRunning = false; return; }
    if (e.type == SDL_KEYDOWN) handleKey(e.key.keysym.sym, true);
    if (e.type == SDL_KEYUP) handleKey(e.key.keysym.sym, false);
  }
  update(dt);
  render();
  present();
  game.in.clearPressed();
}
#endif


#ifdef __EMSCRIPTEN__
extern "C" {
EMSCRIPTEN_KEEPALIVE int ag_state() { return (int)game.st; }
EMSCRIPTEN_KEEPALIVE int ag_shards() { return game.shardCount; }
EMSCRIPTEN_KEEPALIVE int ag_trial_id() { return trialId; }
EMSCRIPTEN_KEEPALIVE int ag_trial_done() { return trialDone ? 1 : 0; }
EMSCRIPTEN_KEEPALIVE int ag_trial_win() { return trialWin; }
EMSCRIPTEN_KEEPALIVE void ag_key(int k, int down) { game.in.set(k, down != 0); }
EMSCRIPTEN_KEEPALIVE void ag_tick(float dt) { if (dt <= 0) dt = 1.0f / 60.0f; update(dt); render(); present(); game.in.clearPressed(); }
EMSCRIPTEN_KEEPALIVE void ag_start() { beginNew(); }
EMSCRIPTEN_KEEPALIVE void ag_world() { game.story |= 1; worldEnter(game); game.st = St::World; game.fade = 0.0f; }
EMSCRIPTEN_KEEPALIVE void ag_grant(int n) { for (int i = 0; i < n && i < 17; i++) game.grantShard(i); }
EMSCRIPTEN_KEEPALIVE void ag_trial_start(int id) { trialStart(id); game.st = St::Trial; game.fade = 0.0f; }
EMSCRIPTEN_KEEPALIVE void ag_battle(int m) { battleStart(m); game.st = St::Battle; game.fade = 0.0f; }
EMSCRIPTEN_KEEPALIVE int ag_hp() { return game.hp; }
EMSCRIPTEN_KEEPALIVE int ag_maxhp() { return game.maxhp; }
EMSCRIPTEN_KEEPALIVE int ag_lock() { return gLock >= 0 ? 1 : 0; }
EMSCRIPTEN_KEEPALIVE int ag_near() { return gNearKind; }
EMSCRIPTEN_KEEPALIVE int ag_duel() { return gDuel >= 0 ? 1 : 0; }
EMSCRIPTEN_KEEPALIVE int ag_enemy_hp(int i) { if (i < 0 || i >= MAX_EN) return -1; return gEnemies[i].hp; }
EMSCRIPTEN_KEEPALIVE void ag_hurt(int n) { game.hp -= n; if (game.hp < 0) game.hp = 0; game.hurtFlash = 0.5f; }
EMSCRIPTEN_KEEPALIVE int ag_enemies() { int n = 0; for (int i = 0; i < MAX_EN; i++) if (gEnemies[i].alive) n++; return n; }
EMSCRIPTEN_KEEPALIVE void ag_tp(int x, int z) { game.player.x = (float)x; game.player.z = (float)z; }
EMSCRIPTEN_KEEPALIVE void ag_journal() { game.st = St::Journal; game.journalTab = 0; }
EMSCRIPTEN_KEEPALIVE void ag_close() { game.st = St::World; }
EMSCRIPTEN_KEEPALIVE int ag_px() { return (int)(game.player.x * 10); }
EMSCRIPTEN_KEEPALIVE int ag_pz() { return (int)(game.player.z * 10); }
EMSCRIPTEN_KEEPALIVE int ag_pix() {
  long sum = 0; int n = 0;
  for (int i = 0; i < SW * SH; i += 997) { u32 c = gfx.fb[i]; sum += cr(c) + cg(c) + cb(c); n++; }
  return n ? (int)(sum / n) : 0;
}
}
#endif

int main(int, char**) {
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
  gWin = SDL_CreateWindow("AETHERGEAR - Echoes of the Fall", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 540, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
  gRen = SDL_CreateRenderer(gWin, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!gRen) gRen = SDL_CreateRenderer(gWin, -1, SDL_RENDERER_SOFTWARE);
  gTex = SDL_CreateTexture(gRen, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SW, SH);
  SDL_SetWindowMinimumSize(gWin, 480, 270);
  audioEnsure();
  audioSetTrack(1);
  game.load();
  game.fade = 1.0f;

#ifdef __EMSCRIPTEN__
  emscripten_set_main_loop(frame, 0, 1);
#else
  while (gRunning) { frame(); SDL_Delay(1); }
  SDL_DestroyTexture(gTex);
  SDL_DestroyRenderer(gRen);
  SDL_DestroyWindow(gWin);
  SDL_Quit();
#endif
  return 0;
}
