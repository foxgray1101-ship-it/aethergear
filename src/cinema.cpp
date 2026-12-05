#include "game.h"
#include "audio.h"
#include "content.h"

bool cinemaActive = false;
int cinemaId = -1;

namespace {
struct Beat {
  float dur;
  Vec3 ca, cb, ta, tb;
  int scene;   // 0 space, 1 ruins, 2 gear
  int who;     // -1 caption / title
  int expr;
  const char* line;
  bool title;
  bool flash;
};

Beat beats[16];
int beatCount = 0;
float ct = 0;
float total = 0;

void add(float d, Vec3 ca, Vec3 cb, Vec3 ta, Vec3 tb, int sc, int who, int expr, const char* line, bool title = false, bool flash = false) {
  if (beatCount >= 16) return;
  Beat& b = beats[beatCount++];
  b.dur = d; b.ca = ca; b.cb = cb; b.ta = ta; b.tb = tb;
  b.scene = sc; b.who = who; b.expr = expr; b.line = line; b.title = title; b.flash = flash;
  total += d;
}

const char* speakerName(int who) {
  const char* n[4] = { "KAEL", "MIRA", "SABLE", "THE CHOIR" };
  return (who >= 0 && who < 4) ? n[who] : "";
}

void build(int id) {
  beatCount = 0;
  total = 0;
  ct = 0;
  if (id == 0) {
    add(4.5f, Vec3(0, 9, 34), Vec3(0, 9, 30), Vec3(0, 6, 0), Vec3(0, 6, 0), 0, -1, 0, "", true);
    add(5.0f, Vec3(-16, 8, 26), Vec3(-6, 9, 20), Vec3(0, 5, -4), Vec3(2, 6, -8), 0, 0, 0,
        "The planet keeps every life it has ever lost. Tonight, it is missing seventeen.");
    add(5.0f, Vec3(12, 6, 22), Vec3(6, 7, 18), Vec3(-2, 4, -6), Vec3(0, 5, -9), 1, 1, 0,
        "The reliquary is open. Seventeen shards, Kael. Seventeen memories the Choir tried to erase.");
    add(4.5f, Vec3(-10, 7, 20), Vec3(-2, 8, 16), Vec3(4, 5, -4), Vec3(2, 6, -7), 1, 2, 1,
        "I have seen what sings inside that gate. It does not forgive. It only remembers.");
    add(5.0f, Vec3(2, 5, 24), Vec3(0, 6, 18), Vec3(0, 7, -6), Vec3(0, 7, -8), 2, 3, 0,
        "Seventeen shards of a broken world. Bring them home, Gearwright, and I will sing the last one.");
    add(4.0f, Vec3(0, 9, 26), Vec3(0, 8, 20), Vec3(0, 5, 0), Vec3(0, 5, 0), 0, 0, 3,
        "Then I will answer with a machine that remembers you.");
    add(3.5f, Vec3(0, 8, 22), Vec3(0, 8, 20), Vec3(0, 5, 0), Vec3(0, 5, 0), 0, -1, 0, "", true);
  } else if (id == 1) {
    add(4.0f, Vec3(4, 6, 22), Vec3(0, 7, 18), Vec3(2, 7, -6), Vec3(0, 7, -8), 2, 3, 0,
        "Five memories, lit like candles. You are teaching the dark to read.");
    add(3.6f, Vec3(-8, 6, 20), Vec3(-3, 7, 16), Vec3(2, 5, -4), Vec3(0, 5, -6), 1, 1, 1,
        "It knows we are awake. Keep moving.");
  } else if (id == 3) {
    add(4.0f, Vec3(0, 8, 24), Vec3(0, 8, 18), Vec3(0, 6, -4), Vec3(0, 6, -8), 0, 3, 2,
        "Ten. You are half a planet's worth of grief, little machinist.");
    add(3.8f, Vec3(-10, 5, 22), Vec3(-4, 6, 18), Vec3(4, 6, -4), Vec3(2, 6, -7), 2, 0, 1,
        "Then stop singing and finish it.");
  } else {
    add(4.5f, Vec3(-8, 8, 26), Vec3(-2, 8, 22), Vec3(0, 6, -4), Vec3(0, 6, -6), 1, 0, 3,
        "The plaza is bright again. Seventeen names, and every one of them is ours.");
    add(4.5f, Vec3(6, 9, 24), Vec3(0, 10, 18), Vec3(0, 6, 0), Vec3(0, 6, 0), 0, 1, 3,
        "The Choir is quiet. Not gone. Quiet. Let us take the quiet while it lasts.");
    add(4.0f, Vec3(-6, 7, 22), Vec3(0, 8, 18), Vec3(4, 5, -4), Vec3(0, 5, -6), 1, 2, 3,
        "You rebuilt a world out of other people's memories. Try keeping one of your own now.");
    add(4.0f, Vec3(0, 8, 26), Vec3(0, 8, 22), Vec3(0, 5, 0), Vec3(0, 5, 0), 0, -1, 0, "", true);
    add(3.5f, Vec3(0, 8, 24), Vec3(0, 8, 20), Vec3(0, 5, 0), Vec3(0, 5, 0), 0, -1, 0, "", true);
  }
}

void sceneSpace(float t) {
  gfx.gradientV(0, SH, rgb(4, 6, 16), rgb(10, 8, 20));
  for (int i = 0; i < 150; i++) {
    float x = fmodf(i * 83.7f + t * 6, 480.0f);
    float y = fmodf(i * 57.1f, 270.0f);
    float tw = 0.35f + 0.65f * (0.5f + 0.5f * sinf(t * 3 + i));
    gfx.blend((int)x, (int)y, rgb(210, 225, 255), tw * 0.7f);
  }
  int px = 120, py = 88, pr = 62;
  gfx.circle(px, py, pr, rgb(38, 50, 76));
  gfx.circle(px - 10, py - 8, pr - 6, rgb(58, 82, 118));
  gfx.circle(px - 24, py - 18, pr - 28, rgb(94, 132, 170));
  gfx.glow(px - 20, py - 20, 78, rgb(110, 160, 220), 0.12f);
  for (int i = 0; i < 7; i++) {
    float a = i * 0.9f + t * 0.05f;
    gfx.ellipse(px + (int)(cosf(a) * (pr - 18)), py + (int)(sinf(a) * (pr - 26)), 12, 4, rgb(30, 46, 68));
  }

  Scene3D s;
  s.addBox(Vec3(6, 10, -10), Vec3(3, 16, 3), rgb(44, 50, 74));
  s.addBox(Vec3(6, 18, -10), Vec3(5, 2, 5), rgb(64, 72, 100));
  s.addOcta(Vec3(6, 19.4f, -10), 1.2f, rgb(140, 210, 240));
  for (int i = 0; i < 10; i++) {
    float a = i * (2 * PI / 10) + t * 0.15f;
    s.addOcta(Vec3(6 + cosf(a) * 8, 12 + sinf(a) * 2, -10 + sinf(a) * 8), 0.22f, rgb(80, 110, 150));
  }
  Cam cam(Vec3(0, 9, 34), Vec3(0, 6, 0), 1.0f);
  s.render(cam, rgb(6, 8, 18), 30, 70);
}

void sceneRuins(float t, const Cam& cam) {
  gfx.gradientV(0, SH, rgb(16, 18, 34), rgb(52, 40, 40));
  for (int i = 0; i < 60; i++) {
    float x = fmodf(i * 97.3f + t * 3, 480.0f);
    gfx.blend((int)x, (int)fmodf(i * 41.7f, 160.0f), rgb(220, 220, 255), 0.25f);
  }
  Scene3D s;
  for (int x = -30; x <= 30; x += 6) {
    s.addQuad(Vec3(x, 0, -26), Vec3(x + 6, 0, -26), Vec3(x + 6, 0, 26), Vec3(x, 0, 26), (x / 6) % 2 ? rgb(48, 44, 50) : rgb(42, 38, 44));
  }
  for (int i = 0; i < 8; i++) {
    float x = -21 + i * 6;
    float h = 9 + (i % 3) * 4;
    s.addBox(Vec3(x, h * 0.5f, -12), Vec3(2.2f, h, 2.2f), rgb(58, 54, 64));
    s.addBox(Vec3(x, h + 0.6f, -12), Vec3(2.8f, 1.2f, 2.8f), rgb(70, 64, 76));
  }
  s.addBox(Vec3(0, 7, -13), Vec3(30, 1.6f, 2.4f), rgb(64, 58, 70));
  s.addOcta(Vec3(0, 4.5f, -13), 1.4f, rgb(220, 150, 70));
  for (int i = 0; i < 24; i++) {
    float a = i * 1.7f + t * 0.4f;
    float r = 4 + (i % 6) * 2.4f;
    s.addOcta(Vec3(cosf(a) * r, 1 + fmodf(i * 1.3f + t, 6), -13 + sinf(a) * r), 0.10f, rgb(240, 160, 70));
  }
  s.render(cam, rgb(40, 32, 38), 30, 80);
}

void sceneGear(float t, const Cam& cam) {
  gfx.gradientV(0, SH, rgb(8, 10, 16), rgb(16, 14, 22));
  for (int i = 0; i < 10; i++) {
    gfx.rect(20 + i * 46, 30 + (i % 3) * 18, 2, 90, rgba(40, 60, 80, 0.5f));
  }
  Scene3D s;
  s.addQuad(Vec3(-30, 0, -20), Vec3(30, 0, -20), Vec3(30, 0, 20), Vec3(-30, 0, 20), rgb(30, 32, 42));
  // legs
  s.addBox(Vec3(-5, 5, 0), Vec3(3, 10, 3), rgb(72, 78, 96));
  s.addBox(Vec3(5, 5, 0), Vec3(3, 10, 3), rgb(72, 78, 96));
  // torso
  s.addBox(Vec3(0, 13, 0), Vec3(10, 7, 5), rgb(84, 92, 112));
  s.addBox(Vec3(0, 15.5f, -2.6f), Vec3(6, 4, 1), rgb(60, 68, 86));
  // shoulders
  s.addBox(Vec3(-7, 15.5f, 0), Vec3(4, 4, 4), rgb(70, 78, 98));
  s.addBox(Vec3(7, 15.5f, 0), Vec3(4, 4, 4), rgb(70, 78, 98));
  // head
  s.addBox(Vec3(0, 18.4f, 0), Vec3(3, 2.4f, 3), rgb(96, 104, 124));
  s.addBox(Vec3(0, 18.4f, 1.6f), Vec3(2.4f, 0.5f, 0.4f), rgb(140, 230, 240));
  // core
  s.addOcta(Vec3(0, 13, 2.2f), 1.3f + sinf(t * 3) * 0.08f, rgb(120, 230, 240));
  // cannons
  s.addBox(Vec3(-9, 17, 0), Vec3(1.2f, 1.2f, 8), rgb(70, 76, 94));
  s.addBox(Vec3(9, 17, 0), Vec3(1.2f, 1.2f, 8), rgb(70, 76, 94));
  for (int i = 0; i < 12; i++) {
    float a = i * (2 * PI / 12) + t * 0.2f;
    s.addOcta(Vec3(cosf(a) * 13, 19 + sinf(a) * 3, -8 + sinf(a) * 2), 0.16f, rgb(90, 200, 220));
  }
  s.render(cam, rgb(10, 12, 20), 26, 70);
}

void drawBeat(const Beat& b, float local) {
  float k = b.dur > 0 ? clampf(local / b.dur, 0, 1) : 1;
  float e = k * k * (3 - 2 * k);
  Vec3 cp = vlerp(b.ca, b.cb, e);
  Vec3 tp = vlerp(b.ta, b.tb, e);
  Cam cam(cp, tp, 1.0f);

  if (b.scene == 0) sceneSpace(ct);
  else if (b.scene == 1) sceneRuins(ct, cam);
  else sceneGear(ct, cam);

  // letterbox
  gfx.rect(0, 0, SW, 26, rgb(0, 0, 0));
  gfx.rect(0, SH - 26, SW, 26, rgb(0, 0, 0));

  if (b.title) {
    gfx.rect(0, 74, SW, 110, rgba(4, 6, 14, 0.55f));
    const char* title = "AETHERGEAR";
    int tw = (int)strlen(title) * 8 * 3 + 9 * 4;
    int tx = (SW - tw) / 2;
    for (int i = 0; i < 10; i++) {
      char c[2] = { title[i], 0 };
      gfx.text(tx + i * 28, 92, c, rgb(228, 240, 255), 3);
    }
    gfx.text(182, 124, "ECHOES OF THE FALL", rgb(120, 200, 220), 1);
    gfx.line(170, 138, 310, 138, rgb(60, 90, 120), 1);
    gfx.text(196, 146, "PRESS ENTER TO SKIP", rgb(90, 110, 140), 1);
  }

  if (b.who >= 0 && b.line && b.line[0]) {
    int side = (b.who == 1 || b.who == 3) ? 1 : 0;
    int px = side ? SW - 108 : 12;
    drawPortrait(b.who, b.expr, ct, px, SH - 154, 96, 122);
    int bx = side ? 100 : 120;
    int bw = SW - bx - 14;
    drawPanel(bx, SH - 78, bw, 60, rgb(96, 128, 170), rgba(6, 8, 16, 0.9f));
    gfx.text(bx + 8, SH - 72, speakerName(b.who), rgb(150, 210, 240), 1);
    int chars = (int)(local * 34.0f);
    char s[512];
    int ln = (int)strlen(b.line);
    if (chars < ln) ln = chars;
    if (ln > 511) ln = 511;
    memcpy(s, b.line, ln);
    s[ln] = 0;
    gfx.textWrap(bx + 8, SH - 60, bw - 16, s, rgb(224, 230, 242), 1, 11);
  }

  if (b.flash) {
    float f = (float)sin(local * 9.0f);
    if (f > 0.75f) gfx.dim(0.55f);
  }

  // grain + scanlines
  for (int i = 0; i < 140; i++) {
    int x = (int)(fmodf(i * 137.1f + ct * 90, 480));
    int y = (int)(fmodf(i * 61.7f, 270));
    gfx.blend(x, y, rgb(255, 255, 255), 0.05f);
  }
  gfx.scanlines(0.10f);
  gfx.vignette();
}
}

void cinemaStart(int id) {
  cinemaId = id;
  build(id);
  cinemaActive = true;
  ct = 0;
  audioSetTrack(3);
}

void cinemaUpdate(Game& g, float dt) {
  if (!cinemaActive) return;
  ct += dt;
  if ((g.in.h(K_START) || g.in.h(K_A)) && ct > 2.0f) ct = total + 1.0f;
  if (ct >= total) cinemaActive = false;
}

void cinemaDraw(Game&) {
  if (!cinemaActive) {
    gfx.clear(rgb(0, 0, 0));
    return;
  }
  float acc = 0;
  const Beat* cur = &beats[0];
  float local = 0;
  for (int i = 0; i < beatCount; i++) {
    if (ct < acc + beats[i].dur) { cur = &beats[i]; local = ct - acc; break; }
    acc += beats[i].dur;
    cur = &beats[i];
    local = beats[i].dur;
  }
  drawBeat(*cur, local);
}
