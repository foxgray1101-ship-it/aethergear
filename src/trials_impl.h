#pragma once
#include "core.h"
#include "content.h"

struct Ent { float x, y, vx, vy, t; int hp, state; };

struct TS {
  int phase, sel, i1, i2, i3, i4;
  int lives, score, ne, nb, nf;
  float t, timer, p1, p2, p3;
  float px, py, vx, vy;
  Ent e[30];
  int grid[16][12];
  float bx[48], by[48], bvx[48], bvy[48];
  float fx[24], fy[24];
};

extern TS S;
extern int tId;

void finishTrial(int win);
void addEnt(float x, float y, float vx, float vy, int hp, int state);
void addBullet(float x, float y, float vx, float vy);

void trialAInit(int id); void trialAUpdate(float dt); void trialADraw();
void trialBInit(int id); void trialBUpdate(float dt); void trialBDraw();
void trialCInit(int id); void trialCUpdate(float dt); void trialCDraw();
