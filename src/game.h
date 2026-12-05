#pragma once
#include "core.h"
#include "gfx.h"

enum class St { Title, Cinema, World, Trial, Battle, Journal, Ending, GameOver };

struct Game {
  St st = St::Title;
  Input in;
  float time = 0, dt = 0;
  int shards = 0;
  int shardCount = 0;
  Vec3 player = Vec3(0, 0, 26);
  float face = PI;
  bool gear = false;
  bool finalOpen = false;
  int story = 0;
  float fade = 1.0f;
  int titleSel = 0;
  bool hasSave = false;
  bool titleHelp = false;

  int hp = 6, maxhp = 6;
  float stamina = 100.0f, maxStamina = 100.0f;
  int flags = 0;
  float dayTime = 0.36f;
  float hurtFlash = 0.0f;
  int lockId = -1;
  int journalTab = 0;

  float toastT = 0.0f;
  char toast[96] = { 0 };
  float bigT = 0.0f;
  char big[64] = { 0 };

  // dialogue
  bool dlgOn = false;
  int dlgWho = 0, dlgExpr = 0;
  const char* dlg[8];
  int dlgCount = 0;
  int dlgPos = 0;
  int dlgChars = 0;
  float dlgT = 0;

  void startDialogue(int who, int expr, std::initializer_list<const char*> lines);
  void advanceDialogue();
  bool shard(int i) const { return ((shards >> i) & 1) != 0; }
  void grantShard(int i);
  void save();
  void load();
  void sayToast(const char* s);
  void sayBig(const char* s);
  void damage(int n);
};

const char* questObjective(Game& g);
void journalUpdate(Game& g, float dt);
void journalDraw(Game& g);

extern Game game;

void worldEnter(Game&);
void worldUpdate(Game&, float);
void worldDraw(Game&);
void drawDialogueOverlay(Game&);
void drawPrompt(const char* text, float t);

extern bool cinemaActive;
extern int cinemaId;
void cinemaStart(int id);
void cinemaUpdate(Game&, float);
void cinemaDraw(Game&);

void battleStart(int mode);
void battleUpdate(Game&, float);
void battleDraw(Game&);
extern bool battleDone;
extern int battleWin;
extern bool battleFinal;

void trialStart(int id);
void trialUpdate(Game&, float);
void trialDraw(Game&);
extern bool trialDone;
extern int trialWin;
extern int trialId;
