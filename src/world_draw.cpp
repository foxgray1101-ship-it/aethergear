#include "world_impl.h"
#include "content.h"
#include "audio.h"

namespace {
void drawActor(Scene3D& s, const Vec3& p, u32 body, u32 skin, float yaw, bool flash, float scale, bool sword, bool shield, bool boss) {
  float c = cosf(yaw), sn = sinf(yaw);
  u32 b = flash ? rgb(255, 255, 255) : body;
  float sc = scale;
  auto at = [&](float lx, float ly, float lz) { return Vec3(p.x + lx * c - lz * sn, p.y + ly, p.z + lx * sn + lz * c); };
  s.addBox(at(-0.24f * sc, 0.55f * sc, 0), Vec3(0.32f * sc, 1.1f * sc, 0.36f * sc), shade(b, 0.5f));
  s.addBox(at(0.24f * sc, 0.55f * sc, 0), Vec3(0.32f * sc, 1.1f * sc, 0.36f * sc), shade(b, 0.5f));
  s.addBox(at(0, 1.5f * sc, 0), Vec3(1.0f * sc, 1.2f * sc, 0.55f * sc), b);
  s.addBox(at(-0.66f * sc, 1.45f * sc, 0), Vec3(0.26f * sc, 1.1f * sc, 0.28f * sc), shade(b, 0.8f));
  s.addBox(at(0.66f * sc, 1.45f * sc, 0), Vec3(0.26f * sc, 1.1f * sc, 0.28f * sc), shade(b, 0.8f));
  s.addBox(at(0, 2.4f * sc, 0), Vec3(0.62f * sc, 0.62f * sc, 0.6f * sc), skin);
  s.addBox(at(0, 2.72f * sc, -0.03f), Vec3(0.7f * sc, 0.22f * sc, 0.68f * sc), shade(b, 0.4f));
  s.addBox(at(0, 1.45f * sc, -0.4f * sc), Vec3(0.9f * sc, 1.6f * sc, 0.12f), shade(b, 0.62f));
  if (sword) s.addBox(at(0.9f * sc, 1.5f * sc, 1.0f * sc), Vec3(0.12f, 1.8f * sc, 0.12f), rgb(220, 230, 245));
  if (shield) s.addBox(at(0, 1.5f * sc, 1.0f * sc), Vec3(1.0f * sc, 1.2f * sc, 0.12f), rgb(80, 100, 140));
  if (boss) {
    s.addBox(at(-0.9f * sc, 2.1f * sc, 0), Vec3(0.2f, 0.4f, 0.2f), rgb(230, 80, 80));
    s.addBox(at(0.9f * sc, 2.1f * sc, 0), Vec3(0.2f, 0.4f, 0.2f), rgb(230, 80, 80));
  }
  // eyes
  s.addBox(at(0, 2.45f * sc, 0.31f * sc), Vec3(0.38f * sc, 0.08f, 0.06f), boss ? rgb(255, 80, 60) : rgb(20, 16, 24));
}

struct SkyKey { float t; u32 top, bot, fog, amb; };
static const SkyKey SKY_KEYS[5] = {
    { 0.00f, rgb(8, 12, 34), rgb(24, 26, 46), rgb(18, 20, 34), rgb(60, 68, 92) },
    { 0.25f, rgb(50, 36, 74), rgb(190, 120, 86), rgb(90, 66, 70), rgb(150, 118, 104) },
    { 0.50f, rgb(58, 104, 156), rgb(168, 200, 224), rgb(140, 168, 196), rgb(255, 246, 226) },
    { 0.75f, rgb(54, 34, 70), rgb(202, 96, 60), rgb(96, 56, 60), rgb(160, 110, 96) },
    { 1.00f, rgb(8, 12, 34), rgb(24, 26, 46), rgb(18, 20, 34), rgb(60, 68, 92) }
};

void skyPalette(float d, u32& top, u32& bot, u32& fog, u32& amb) {
  for (int i = 0; i < 4; i++) {
    if (d >= SKY_KEYS[i].t && d <= SKY_KEYS[i + 1].t) {
      float t = (d - SKY_KEYS[i].t) / (SKY_KEYS[i + 1].t - SKY_KEYS[i].t);
      top = mixColor(SKY_KEYS[i].top, SKY_KEYS[i + 1].top, t);
      bot = mixColor(SKY_KEYS[i].bot, SKY_KEYS[i + 1].bot, t);
      fog = mixColor(SKY_KEYS[i].fog, SKY_KEYS[i + 1].fog, t);
      amb = mixColor(SKY_KEYS[i].amb, SKY_KEYS[i + 1].amb, t);
      return;
    }
  }
  top = SKY_KEYS[0].top; bot = SKY_KEYS[0].bot; fog = SKY_KEYS[0].fog; amb = SKY_KEYS[0].amb;
}

void drawSky(Game& g, u32 top, u32 bot) {
  gfx.gradientV(0, SH, top, bot);
  float d = g.dayTime;
  float night = (d < 0.22f) ? (1.0f - d / 0.22f) : (d > 0.78f ? (d - 0.78f) / 0.22f : 0.0f);
  if (night > 0.01f) {
    for (int i = 0; i < 110; i++) {
      float x = fmodf(i * 83.7f, 480.0f);
      float y = fmodf(i * 47.3f, 190.0f);
      float tw = 0.4f + 0.6f * (0.5f + 0.5f * sinf(g.time * 2 + i));
      gfx.blend((int)x, (int)y, rgb(220, 230, 255), night * tw * 0.75f);
    }
  }
  float sunT = fmodf(d + 0.5f, 1.0f);
  if (sunT > 0.08f && sunT < 0.92f) {
    float a = (sunT - 0.08f) / 0.84f;
    int sx = (int)(40 + a * 400);
    int sy = (int)(180 - sinf(a * PI) * 135);
    bool moon = (d > 0.78f || d < 0.2f);
    gfx.circle(sx, sy, moon ? 12 : 18, moon ? rgb(222, 230, 244) : rgb(250, 226, 140));
    gfx.glow(sx, sy, moon ? 34 : 60, moon ? rgb(200, 220, 255) : rgb(255, 210, 120), 0.16f);
    if (moon) gfx.circle(sx - 5, sy - 4, 9, mixColor(top, bot, 0.3f));
  }
}
}

void worldDraw(Game& g) {
  u32 top, bot, fog, amb;
  skyPalette(g.dayTime, top, bot, fog, amb);
  drawSky(g, top, bot);

  Scene3D s;
  // distant ridge
  for (int i = 0; i < 10; i++) {
    float x = -76 + i * 17;
    s.addPyramid(Vec3(x, 0, -66 - (i % 3) * 7), 15, 22 + (i % 4) * 6, shade(fog, 0.55f));
  }

  // ground
  u32 g1 = mixColor(rgb(52, 78, 52), amb, 0.12f);
  u32 g2 = mixColor(rgb(44, 68, 46), amb, 0.12f);
  for (int x = -56; x < 56; x += 8) {
    for (int z = -56; z < 40; z += 8) {
      bool alt = (((x + 56) / 8 + (z + 56) / 8) & 1) != 0;
      s.addQuad(Vec3(x, 0, z), Vec3(x + 8, 0, z), Vec3(x + 8, 0, z + 8), Vec3(x, 0, z + 8), alt ? g1 : g2);
    }
  }

  // stone path to the gate
  for (int z = -32; z < 32; z += 4) {
    s.addQuad(Vec3(-5, 0.03f, z), Vec3(5, 0.03f, z), Vec3(5, 0.03f, z + 4), Vec3(-5, 0.03f, z + 4), ((z / 4) & 1) ? rgb(96, 98, 112) : rgb(86, 88, 102));
  }

  // plaza ring
  for (int i = 0; i < 44; i++) {
    float a0 = i * (2 * PI / 44), a1 = (i + 1) * (2 * PI / 44);
    Vec3 p0(cosf(a0) * 25, 0.04f, sinf(a0) * 25);
    Vec3 p1(cosf(a1) * 25, 0.04f, sinf(a1) * 25);
    Vec3 p2(cosf(a1) * 29, 0.04f, sinf(a1) * 29);
    Vec3 p3(cosf(a0) * 29, 0.04f, sinf(a0) * 29);
    s.addQuad(p0, p1, p2, p3, (i & 1) ? rgb(104, 106, 122) : rgb(92, 94, 110));
  }

  // pond
  for (int i = 0; i < 20; i++) {
    float a0 = i * (2 * PI / 20), a1 = (i + 1) * (2 * PI / 20);
    s.addTri(Vec3(POND_X, 0.05f, POND_Z),
             Vec3(POND_X + cosf(a0) * POND_R, 0.05f, POND_Z + sinf(a0) * POND_R),
             Vec3(POND_X + cosf(a1) * POND_R, 0.05f, POND_Z + sinf(a1) * POND_R),
             rgb(38, 78, 104));
  }
  for (int i = 0; i < 20; i++) {
    float a = i * (2 * PI / 20);
    s.addOcta(Vec3(POND_X + cosf(a) * (POND_R + 0.7f), 0.25f, POND_Z + sinf(a) * (POND_R + 0.7f)), 0.55f, rgb(96, 98, 112));
  }

  // fountain
  s.addBox(Vec3(0, 0.45f, 0), Vec3(6, 0.9f, 6), rgb(84, 86, 100));
  s.addBox(Vec3(0, 1.5f, 0), Vec3(1.2f, 2.2f, 1.2f), rgb(100, 102, 116));
  s.addOcta(Vec3(0, 3.1f, 0), 0.9f + sinf(g.time * 2) * 0.05f, rgb(90, 200, 220));

  // pedestals
  for (int i = 0; i < PED_N; i++) {
    Vec3 p = gPed[i];
    s.addBox(p + Vec3(0, 0.35f, 0), Vec3(2.2f, 0.7f, 2.2f), rgb(70, 72, 88));
    s.addBox(p + Vec3(0, 1.9f, 0), Vec3(0.9f, 2.4f, 0.9f), rgb(88, 90, 108));
    float bob = sinf(g.time * 2 + i * 1.3f) * 0.25f;
    u32 c = g.shard(i) ? TRIALS[i].color : rgb(56, 60, 76);
    s.addOcta(p + Vec3(0, 4.2f + bob, 0), 0.95f, c);
    if (g.shard(i)) s.addBox(p + Vec3(0, 5.4f, 0), Vec3(0.12f, 3.0f, 0.12f), mixColor(TRIALS[i].color, rgb(255, 255, 255), 0.4f));
  }

  // gate
  s.addBox(Vec3(-6, 5, -36), Vec3(3, 10, 3), rgb(60, 56, 78));
  s.addBox(Vec3(6, 5, -36), Vec3(3, 10, 3), rgb(60, 56, 78));
  s.addBox(Vec3(0, 9.6f, -36), Vec3(15, 1.6f, 2.6f), rgb(70, 64, 94));
  s.addOcta(Vec3(0, 5.2f, -36), 1.7f, g.shardCount >= 17 ? rgb(240, 210, 90) : rgb(44, 48, 64));

  // torches
  for (int i = 0; i < 6; i++) {
    float a = i * (2 * PI / 6) + 0.3f;
    Vec3 p(cosf(a) * 29, 0, sinf(a) * 29);
    s.addBox(p + Vec3(0, 1.4f, 0), Vec3(0.3f, 2.8f, 0.3f), rgb(54, 46, 42));
    s.addOcta(p + Vec3(0, 3.1f + sinf(g.time * 8 + i) * 0.08f, 0), 0.34f, rgb(240, 150, 60));
  }

  // trees
  for (int i = 0; i < gTreeCount; i++) {
    Vec3 p = gTrees[i].pos;
    s.addBox(p + Vec3(0, 2.2f, 0), Vec3(1.0f, 4.4f, 1.0f), rgb(82, 60, 40));
    s.addPyramid(p + Vec3(0, 4.0f, 0), gTrees[i].r * 1.5f, 6.0f, mixColor(rgb(48, 96, 56), amb, 0.10f));
    s.addPyramid(p + Vec3(0, 7.2f, 0), gTrees[i].r * 1.1f, 4.4f, mixColor(rgb(60, 112, 62), amb, 0.10f));
  }
  // rocks
  for (int i = 0; i < gRockCount; i++) {
    s.addOcta(gRocks[i].pos + Vec3(0, 0.8f, 0), gRocks[i].r, rgb(96, 98, 106));
  }
  // signs
  for (int i = 0; i < 3; i++) {
    s.addBox(gSigns[i] + Vec3(0, 1.0f, 0), Vec3(0.22f, 2.0f, 0.22f), rgb(84, 62, 40));
    s.addBox(gSigns[i] + Vec3(0, 2.1f, 0), Vec3(1.8f, 0.7f, 0.16f), rgb(126, 94, 56));
  }
  // chest
  s.addBox(gChest + Vec3(0, 0.6f, 0), Vec3(1.8f, 1.2f, 1.2f), gChestOpen ? rgb(96, 74, 44) : rgb(140, 106, 58));
  s.addBox(gChest + Vec3(0, 1.35f, 0), Vec3(1.9f, 0.35f, 1.3f), gChestOpen ? rgb(70, 54, 34) : rgb(176, 136, 72));
  if (!gChestOpen) s.addOcta(gChest + Vec3(0, 2.3f, 0), 0.3f + sinf(g.time * 3) * 0.06f, rgb(240, 210, 120));

  // motes
  for (int i = 0; i < gMoteCount; i++) {
    if (gMotes[i].taken) continue;
    float bob = sinf(g.time * 3 + gMotes[i].phase) * 0.3f;
    s.addOcta(gMotes[i].pos + Vec3(0, 1.4f + bob, 0), 0.35f, rgb(120, 220, 230));
  }

  // NPCs and enemies
  drawActor(s, Vec3(-8, 0, 8), rgb(58, 104, 122), rgb(232, 200, 170), 0.6f, false, 1.0f, false, false, false);
  drawActor(s, Vec3(8, 0, 8), rgb(58, 48, 72), rgb(200, 160, 130), -0.7f, false, 1.0f, false, false, false);
  for (int i = 0; i < gEnemyCount; i++) {
    WEnemy& e = gEnemies[i];
    if (!e.alive) continue;
    drawActor(s, e.pos, e.boss ? rgb(96, 40, 48) : rgb(52, 46, 62), rgb(180, 150, 140), e.yaw, e.flash > 0, e.boss ? 1.35f : 1.0f, false, false, true);
  }
  drawActor(s, g.player + Vec3(0, gJumpY, 0), rgb(58, 78, 122), rgb(232, 194, 152), atan2f(gFaceX, gFaceZ), false, 1.0f,
            gSwingT > 0, g.in.h(K_B) && gDodgeT <= 0, false);

  Cam cam(Vec3(gCamX * 0.5f, 14.8f, gCamZ + 22.0f), Vec3(gCamX * 0.62f, 5.2f, gCamZ - 8.0f), 1.02f);
  if (gLock >= 0 && gEnemies[gLock].alive) {
    Vec3 e = gEnemies[gLock].pos;
    cam.target = Vec3(lerpf(g.player.x, e.x, 0.30f), 5.0f, lerpf(g.player.z, e.z, 0.30f));
    cam.pos.x = lerpf(cam.pos.x, e.x * 0.30f + gCamX * 0.25f, 0.5f);
  }
  if (g.hurtFlash > 0.2f) {
    cam.pos.x += frand(-1, 1) * 1.8f;
    cam.pos.y += frand(-1, 1) * 1.0f;
  }
  s.render(cam, fog, 38, 110);

  // projected labels + glows
  for (int i = 0; i < PED_N; i++) {
    int sx, sy; float d;
    if (!projectPoint(gPed[i] + Vec3(0, 4.4f, 0), cam, sx, sy, d) || d > 62) continue;
    if (g.shard(i)) gfx.glow(sx, sy, (int)(10 + 4 * sinf(g.time * 3 + i)), TRIALS[i].color, 0.30f);
    if (d < 22) {
      char label[40]; snprintf(label, sizeof(label), "%02d %s", i + 1, TRIAL_SHORT[i]);
      gfx.textShadow(sx - gfx.textW(label, 1) / 2, sy - 20, label, g.shard(i) ? TRIALS[i].color : rgb(160, 168, 186), 1);
    }
  }
  for (int i = 0; i < gMoteCount; i++) {
    if (gMotes[i].taken) continue;
    int sx, sy; float d;
    if (projectPoint(gMotes[i].pos + Vec3(0, 1.4f, 0), cam, sx, sy, d)) gfx.glow(sx, sy, 9, rgb(120, 220, 230), 0.3f);
  }
  if (!gChestOpen) {
    int sx, sy; float d;
    if (projectPoint(gChest + Vec3(0, 2.2f, 0), cam, sx, sy, d) && d < 30) {
      gfx.glow(sx, sy, 14, rgb(240, 210, 120), 0.25f);
      gfx.textShadow(sx - 20, sy - 24, "HEART CHEST", rgb(240, 220, 150), 1);
    }
  }
  // enemy health / lock reticle
  if (gLock >= 0 && gEnemies[gLock].alive) {
    WEnemy& e = gEnemies[gLock];
    int sx, sy; float d;
    if (projectPoint(e.pos + Vec3(0, 3.2f, 0), cam, sx, sy, d)) {
      gfx.frameRect(sx - 10, sy - 14, 20, 20, rgb(240, 210, 100));
      gfx.rect(sx - 10, sy - 18, 20, 3, rgb(40, 20, 24));
      gfx.rect(sx - 10, sy - 18, (int)(20.0f * clampi(e.hp, 0, e.maxhp) / e.maxhp), 3, rgb(220, 80, 90));
      gfx.textShadow(sx - (e.boss ? 32 : 20), sy - 28, e.boss ? "HOLLOW BRUTE" : "HOLLOW", rgb(240, 190, 190), 1);
    }
  }
  if (gNearKind == 5) { int sx, sy; float d; if (projectPoint(gSigns[gNearId] + Vec3(0, 2.8f, 0), cam, sx, sy, d)) gfx.glow(sx, sy, 10, rgb(240, 220, 150), 0.2f); }

  worldDrawHud(g);
}
