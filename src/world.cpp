#include "game.h"
#include "content.h"
#include "audio.h"

namespace {
Vec3 ped[17];
float camX = 0, camZ = 50;
int nearKind = 0, nearId = -1;
int pending = 0;
float promptT = 0;

const Vec3 FOUNTAIN(0, 0, -2);
const Vec3 MIRA(-8, 0, 7);
const Vec3 SABLE(8, 0, 7);
const Vec3 GATE(0, 0, -34);

void drawActor(Scene3D& s, const Vec3& p, u32 main, u32 skin, float yaw, float flash, bool big) {
  float sc = big ? 1.6f : 1.0f;
  float c = cosf(yaw), sn = sinf(yaw);
  u32 body = flash > 0 ? rgb(255, 255, 255) : main;
  auto at = [&](float lx, float ly, float lz) {
    return Vec3(p.x + lx * c - lz * sn, p.y + ly, p.z + lx * sn + lz * c);
  };
  // legs
  s.addBox(at(-0.24f * sc, 0.55f * sc, 0), Vec3(0.32f * sc, 1.1f * sc, 0.36f * sc), shade(body, 0.55f));
  s.addBox(at(0.24f * sc, 0.55f * sc, 0), Vec3(0.32f * sc, 1.1f * sc, 0.36f * sc), shade(body, 0.55f));
  // torso
  s.addBox(at(0, 1.55f * sc, 0), Vec3(1.0f * sc, 1.2f * sc, 0.55f * sc), body);
  // arms
  s.addBox(at(-0.66f * sc, 1.5f * sc, 0), Vec3(0.26f * sc, 1.1f * sc, 0.28f * sc), shade(body, 0.8f));
  s.addBox(at(0.66f * sc, 1.5f * sc, 0), Vec3(0.26f * sc, 1.1f * sc, 0.28f * sc), shade(body, 0.8f));
  // head
  s.addBox(at(0, 2.45f * sc, 0), Vec3(0.62f * sc, 0.62f * sc, 0.6f * sc), skin);
  // hair/hood
  s.addBox(at(0, 2.78f * sc, -0.03f), Vec3(0.68f * sc, 0.2f * sc, 0.66f * sc), shade(body, 0.4f));
  // cape
  s.addBox(at(0, 1.5f * sc, -0.38f * sc), Vec3(0.9f * sc, 1.6f * sc, 0.12f), shade(body, 0.65f));
  // blade
  if (!big) {
    s.addBox(at(0.8f * sc, 1.2f * sc, 0.2f), Vec3(0.08f, 1.3f * sc, 0.08f), rgb(200, 210, 230));
  }
}

void computePedestals() {
  for (int i = 0; i < TRIAL_COUNT; i++) {
    float a = -PI * 0.5f + (float)i * (2.0f * PI / TRIAL_COUNT);
    ped[i] = Vec3(cosf(a) * 22.0f, 0, -2 + sinf(a) * 22.0f);
  }
}

void drawSky(float t) {
  gfx.gradientV(0, SH, rgb(10, 14, 34), rgb(44, 42, 58));
  for (int i = 0; i < 90; i++) {
    float x = fmodf(i * 79.7f + t * (2 + i % 4), 480.0f);
    float y = fmodf(i * 47.3f, 200.0f);
    float tw = 0.4f + 0.6f * (0.5f + 0.5f * sinf(t * 1.7f + i));
    gfx.blend((int)x, (int)y, rgb(210, 225, 255), tw * 0.5f);
  }
  int px = 392, py = 58, pr = 42;
  gfx.circle(px, py, pr, rgb(36, 54, 82));
  gfx.circle(px - 6, py - 6, pr - 5, rgb(52, 80, 116));
  gfx.circle(px - 16, py - 14, pr - 20, rgb(84, 122, 160));
  gfx.glow(px - 14, py - 16, 54, rgb(120, 170, 220), 0.10f);
}

void drawWorld(Game& g) {
  drawSky(g.time);
  Scene3D s;
  u32 fog = rgb(26, 32, 48);

  // distant mountains
  for (int i = 0; i < 9; i++) {
    float x = -70 + i * 18;
    s.addPyramid(Vec3(x, 0, -62 - (i % 3) * 6), 14, 20 + (i % 4) * 5, rgb(22, 30, 44));
  }

  // ground
  for (int x = -48; x < 48; x += 8) {
    for (int z = -52; z < 32; z += 8) {
      bool alt = (((x + 48) / 8 + (z + 52) / 8) & 1) != 0;
      u32 c = alt ? rgb(43, 62, 44) : rgb(38, 55, 40);
      s.addQuad(Vec3(x, 0, z), Vec3(x + 8, 0, z), Vec3(x + 8, 0, z + 8), Vec3(x, 0, z + 8), c);
    }
  }
  // plaza ring
  for (int i = 0; i < 40; i++) {
    float a0 = i * (2 * PI / 40), a1 = (i + 1) * (2 * PI / 40);
    float r0 = 25, r1 = 30;
    Vec3 p0(cosf(a0) * r0, 0.03f, -2 + sinf(a0) * r0);
    Vec3 p1(cosf(a1) * r0, 0.03f, -2 + sinf(a1) * r0);
    Vec3 p2(cosf(a1) * r1, 0.03f, -2 + sinf(a1) * r1);
    Vec3 p3(cosf(a0) * r1, 0.03f, -2 + sinf(a0) * r1);
    s.addQuad(p0, p1, p2, p3, (i & 1) ? rgb(72, 76, 92) : rgb(62, 66, 82));
  }

  // fountain
  s.addBox(FOUNTAIN + Vec3(0, 0.5f, 0), Vec3(6, 1, 6), rgb(70, 74, 90));
  s.addBox(FOUNTAIN + Vec3(0, 1.6f, 0), Vec3(1.2f, 2.4f, 1.2f), rgb(88, 92, 108));
  s.addOcta(FOUNTAIN + Vec3(0, 3.2f, 0), 1.0f, rgb(90, 190, 220));

  // pedestals
  for (int i = 0; i < TRIAL_COUNT; i++) {
    Vec3 p = ped[i];
    s.addBox(p + Vec3(0, 0.35f, 0), Vec3(2.2f, 0.7f, 2.2f), rgb(60, 64, 80));
    s.addBox(p + Vec3(0, 1.9f, 0), Vec3(0.9f, 2.4f, 0.9f), rgb(78, 82, 100));
    float bob = sinf(g.time * 2.0f + i * 1.3f) * 0.25f;
    u32 c = g.shard(i) ? TRIALS[i].color : rgb(52, 58, 74);
    s.addOcta(p + Vec3(0, 4.2f + bob, 0), 0.95f, c);
    if (g.shard(i)) {
      s.addBox(p + Vec3(0, 5.4f, 0), Vec3(0.12f, 3.0f, 0.12f), mixColor(TRIALS[i].color, rgb(255, 255, 255), 0.4f));
    }
  }

  // gate
  s.addBox(GATE + Vec3(-6, 5, 0), Vec3(3, 10, 3), rgb(52, 48, 68));
  s.addBox(GATE + Vec3(6, 5, 0), Vec3(3, 10, 3), rgb(52, 48, 68));
  s.addBox(GATE + Vec3(0, 9.6f, 0), Vec3(15, 1.6f, 2.6f), rgb(62, 56, 84));
  s.addOcta(GATE + Vec3(0, 5.2f, 0), 1.7f, g.shardCount >= 17 ? rgb(240, 210, 90) : rgb(40, 44, 60));

  // torches
  for (int i = 0; i < 6; i++) {
    float a = i * (2 * PI / 6) + 0.3f;
    Vec3 p(cosf(a) * 29, 0, -2 + sinf(a) * 29);
    s.addBox(p + Vec3(0, 1.4f, 0), Vec3(0.3f, 2.8f, 0.3f), rgb(50, 44, 42));
    s.addOcta(p + Vec3(0, 3.1f + sinf(g.time * 8 + i) * 0.08f, 0), 0.35f, rgb(240, 150, 60));
  }

  // NPCs
  drawActor(s, MIRA, rgb(58, 104, 122), rgb(232, 200, 170), 0.6f, 0, false);
  drawActor(s, SABLE, rgb(58, 48, 72), rgb(200, 160, 130), -0.7f, 0, false);
  // player
  float flash = 0;
  drawActor(s, g.player, rgb(58, 78, 122), rgb(232, 194, 152), g.face, flash, false);
  // gear silhouette on the ridge
  drawActor(s, Vec3(-24, 0, -18), rgb(90, 96, 120), rgb(90, 96, 120), 0.9f, 0, true);

  Cam cam(Vec3(camX * 0.4f, 15.0f, camZ + 22.0f), Vec3(g.player.x * 0.55f, 5.0f, g.player.z - 8.0f), 1.02f);
  s.render(cam, fog, 40, 110);

  // projected glows + labels
  for (int i = 0; i < TRIAL_COUNT; i++) {
    int sx, sy; float d;
    if (!projectPoint(ped[i] + Vec3(0, 4.2f, 0), cam, sx, sy, d) || d > 60) continue;
    if (g.shard(i)) gfx.glow(sx, sy, (int)(10 + 4 * sinf(g.time * 3 + i)), TRIALS[i].color, 0.30f);
    if (d < 18) {
      char label[40];
      snprintf(label, sizeof(label), "%02d %s", i + 1, TRIAL_SHORT[i]);
      gfx.textShadow(sx - gfx.textW(label, 1) / 2, sy - 18, label, g.shard(i) ? TRIALS[i].color : rgb(130, 140, 160), 1);
    }
  }
  // torch glows
  for (int i = 0; i < 6; i++) {
    float a = i * (2 * PI / 6) + 0.3f;
    int sx, sy; float d;
    if (projectPoint(Vec3(cosf(a) * 29, 3.1f, -2 + sinf(a) * 29), cam, sx, sy, d)) {
      gfx.glow(sx, sy, 12, rgb(240, 150, 60), 0.25f);
    }
  }

  // HUD
  char buf[80];
  snprintf(buf, sizeof(buf), "SHARDS %d/17", g.shardCount);
  gfx.text(10, 8, buf, rgb(150, 220, 230), 1);
  gfx.text(SW - 130, 8, "ARROWS MOVE  A ACT", rgb(90, 110, 140), 1);
  if (g.gear) gfx.text(SW - 70, 20, "GEAR: ONLINE", rgb(120, 200, 160), 1);
  gfx.text(10, SH - 12, "AETHER PLAZA", rgb(70, 90, 120), 1);
  if (g.shardCount >= 5 && !(g.story & 2)) {
    gfx.text(10, 20, "MIRA HAS SOMETHING FOR YOU", rgb(200, 200, 120), 1);
  }

  // prompt
  if (!g.dlgOn && nearKind) {
    char pr[96];
    if (nearKind == 1) snprintf(pr, sizeof(pr), "A: ENTER TRIAL %02d - %s", nearId + 1, TRIALS[nearId].name);
    else if (nearKind == 2) snprintf(pr, sizeof(pr), "A: TALK TO %s", nearId == 0 ? "MIRA" : "SABLE");
    else snprintf(pr, sizeof(pr), g.shardCount >= 17 ? "A: OPEN THE GATE" : "SEALED - 17 SHARDS REQUIRED");
    drawPrompt(pr, g.time);
  }
}
}

void worldEnter(Game& g) {
  computePedestals();
  camX = g.player.x;
  camZ = g.player.z;
  nearKind = 0;
  pending = 0;
  audioSetTrack(2);
}

void worldUpdate(Game& g, float dt) {
  promptT += dt;
  if (!(g.story & 4) && g.shardCount >= 5) { cinemaStart(1); g.st = St::Cinema; g.fade = 1.0f; return; }
  if (!(g.story & 8) && g.shardCount >= 10) { cinemaStart(3); g.st = St::Cinema; g.fade = 1.0f; return; }

  if (pending && !g.dlgOn) {
    int act = pending; pending = 0;
    if (act == 1) { battleStart(0); g.st = St::Battle; audioSetTrack(4); g.fade = 0.5f; return; }
    if (act == 2) { battleStart(1); g.st = St::Battle; audioSetTrack(4); g.fade = 0.5f; return; }
  }

  float mx = (g.in.h(K_RIGHT) ? 1.0f : 0.0f) - (g.in.h(K_LEFT) ? 1.0f : 0.0f);
  float mz = (g.in.h(K_DOWN) ? 1.0f : 0.0f) - (g.in.h(K_UP) ? 1.0f : 0.0f);
  if (mx != 0 || mz != 0) {
    float l = len2(mx, mz);
    mx /= l; mz /= l;
    Vec3 np = g.player + Vec3(mx * 9.0f * dt, 0, mz * 9.0f * dt);
    // fountain
    float fd = len2(np.x - FOUNTAIN.x, np.z - FOUNTAIN.z);
    if (fd < 3.4f) { np.x = FOUNTAIN.x + (np.x - FOUNTAIN.x) / fd * 3.4f; np.z = FOUNTAIN.z + (np.z - FOUNTAIN.z) / fd * 3.4f; }
    // pedestals
    for (int i = 0; i < TRIAL_COUNT; i++) {
      float pd = len2(np.x - ped[i].x, np.z - ped[i].z);
      if (pd < 1.7f) { np.x = ped[i].x + (np.x - ped[i].x) / pd * 1.7f; np.z = ped[i].z + (np.z - ped[i].z) / pd * 1.7f; }
    }
    // npcs
    float md = len2(np.x - MIRA.x, np.z - MIRA.z);
    if (md < 1.5f) { np.x = MIRA.x + (np.x - MIRA.x) / md * 1.5f; np.z = MIRA.z + (np.z - MIRA.z) / md * 1.5f; }
    float sd = len2(np.x - SABLE.x, np.z - SABLE.z);
    if (sd < 1.5f) { np.x = SABLE.x + (np.x - SABLE.x) / sd * 1.5f; np.z = SABLE.z + (np.z - SABLE.z) / sd * 1.5f; }
    // bounds
    np.x = clampf(np.x, -34, 34);
    np.z = clampf(np.z, -30, 32);
    g.player = np;
    g.face = atan2f(mx, mz);
  }
  camX = lerpf(camX, g.player.x, 0.08f);
  camZ = lerpf(camZ, g.player.z, 0.08f);

  // nearest interactable
  nearKind = 0; nearId = -1;
  float best = 3.2f;
  for (int i = 0; i < TRIAL_COUNT; i++) {
    float d = len2(g.player.x - ped[i].x, g.player.z - ped[i].z);
    if (d < best) { best = d; nearKind = 1; nearId = i; }
  }
  float dm = len2(g.player.x - MIRA.x, g.player.z - MIRA.z);
  if (dm < 3.0f) { nearKind = 2; nearId = 0; }
  float ds = len2(g.player.x - SABLE.x, g.player.z - SABLE.z);
  if (ds < 3.0f) { nearKind = 2; nearId = 1; }
  float dg = len2(g.player.x - GATE.x, g.player.z - GATE.z);
  if (dg < 5.0f) { nearKind = 3; nearId = 0; }

  if (g.in.p(K_A) && nearKind) {
    if (nearKind == 1) {
      trialStart(nearId);
      g.st = St::Trial;
      audioSetTrack(5);
      g.fade = 0.5f;
      audioSfx(0);
    } else if (nearKind == 2 && nearId == 0) {
      if (g.shardCount >= 5 && !(g.story & 2)) {
        g.startDialogue(1, 3, {
          "Five shards. The Gear under the plaza is waking up.",
          "Take it out for a test run. If it holds, the north gate is yours.",
          "And Kael - the Choir is already inside the gate. Do not let it sing."
        });
        pending = 1;
      } else if (g.story & 2) {
        g.startDialogue(1, 3, {
          "The Gear is stable. Whatever the Choir sends, we meet it in the machine.",
          "Six more shards and the gate opens. Keep the flame steady."
        });
      } else {
        g.startDialogue(1, 0, {
          "The reliquary answers only to restored memory.",
          "Bring five shards back to the plaza and I will wake the Gear."
        });
      }
    } else if (false) {
    } else if (nearKind == 2 && nearId == 1) {
      g.startDialogue(2, 1, {
        "Each pedestal is a life the Choir erased. You are putting them back.",
        "I would not trust the north gate, even with all seventeen.",
        "But I trust you. That is different."
      });
    } else if (nearKind == 3) {
      if (g.shardCount >= 17) {
        g.startDialogue(0, 2, {
          "Seventeen shards. The plaza is brighter than it has been in a century.",
          "The gate is open. The Choir is waiting in the machine."
        });
        pending = 2;
      } else {
        g.startDialogue(0, 2, {
          "The seal holds. Seventeen shards, Kael. Not one fewer."
        });
      }
    }
  }
}

void worldDraw(Game& g) {
  drawWorld(g);
}
