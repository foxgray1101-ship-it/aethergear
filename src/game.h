#pragma once
#include "core.h"
#include "gfx.h"

enum class St { Title, Cinema, World, Trial, Battle, Ending, GameOver };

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
};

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
