#pragma once
#include "core.h"
#include "gfx.h"
#include "game.h"

struct WEnemy {
  Vec3 pos, home;
  float yaw;
  int hp, maxhp;
  int state;   // 0 idle, 1 chase, 2 windup, 3 recover, 4 dead
  float t;
  float flash;
  float respawn;
  bool alive;
  bool boss;
};

struct WItem { Vec3 pos; int kind; bool taken; float phase; };
struct WProp { Vec3 pos; float r, h; };

constexpr int MAX_EN = 8;
constexpr int MAX_MOTES = 8;
constexpr int PED_N = 17;

extern Vec3 gPed[PED_N];
extern WEnemy gEnemies[MAX_EN];
extern int gEnemyCount;
extern WItem gMotes[MAX_MOTES];
extern int gMoteCount;
extern WProp gTrees[16];
extern int gTreeCount;
extern WProp gRocks[8];
extern int gRockCount;
extern Vec3 gSigns[3];
extern const char* gSignText[3];
constexpr float POND_X = -34.0f, POND_Z = 8.0f, POND_R = 9.0f;
extern Vec3 gChest;
extern bool gChestOpen;
extern float gWorldT;
extern int gLock;
extern float gCamX, gCamZ;
extern Vec3 gPlayerVel;
extern float gJumpY, gJumpV, gSwingT, gDodgeT, gInvuln;
extern float gFaceX, gFaceZ;
extern int gNearKind, gNearId;
extern int gDuel;

void worldDrawScene(Game& g, const Cam& cam, float t);
void worldDrawHud(Game& g);
void worldResetEnemies();
void worldResetMotes();
const char* worldPrompt(Game& g);
