#include "gfx.h"
#include "font8x8_basic.h"
#include <cstdlib>

Gfx gfx;

/* ============================== 2D primitives ============================== */

void Gfx::clear(u32 c) {
  for (int i = 0; i < SW * SH; i++) fb[i] = c;
}

void Gfx::rect(int x, int y, int w, int h, u32 c) {
  int x0 = clampi(x, 0, SW), y0 = clampi(y, 0, SH);
  int x1 = clampi(x + w, 0, SW), y1 = clampi(y + h, 0, SH);
  for (int yy = y0; yy < y1; yy++) {
    u32* row = fb + yy * SW;
    for (int xx = x0; xx < x1; xx++) row[xx] = c;
  }
}

void Gfx::frameRect(int x, int y, int w, int h, u32 c) {
  rect(x, y, w, 1, c); rect(x, y + h - 1, w, 1, c);
  rect(x, y, 1, h, c); rect(x + w - 1, y, 1, h, c);
}

void Gfx::line(int x1, int y1, int x2, int y2, u32 c, int w) {
  int dx = abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
  int dy = -abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
  int err = dx + dy;
  int off = w / 2;
  for (;;) {
    for (int oy = -off; oy <= off; oy++) for (int ox = -off; ox <= off; ox++) put(x1 + ox, y1 + oy, c);
    if (x1 == x2 && y1 == y2) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x1 += sx; }
    if (e2 <= dx) { err += dx; y1 += sy; }
  }
}

void Gfx::circle(int cx, int cy, int r, u32 c) {
  if (r <= 0) return;
  int r2 = r * r;
  for (int y = -r; y <= r; y++) {
    int w = (int)sqrtf((float)(r2 - y * y));
    for (int x = -w; x <= w; x++) put(cx + x, cy + y, c);
  }
}

void Gfx::glow(int cx, int cy, int r, u32 c, float a) {
  for (int y = -r; y <= r; y++) {
    for (int x = -r; x <= r; x++) {
      float d = sqrtf((float)(x * x + y * y)) / (float)r;
      if (d > 1) continue;
      blend(cx + x, cy + y, c, a * (1.0f - d) * (1.0f - d));
    }
  }
}

void Gfx::ellipse(int cx, int cy, int rx, int ry, u32 c) {
  if (rx <= 0 || ry <= 0) return;
  for (int y = -ry; y <= ry; y++) {
    float t = 1.0f - (float)(y * y) / (float)(ry * ry);
    if (t < 0) continue;
    int w = (int)(rx * sqrtf(t));
    for (int x = -w; x <= w; x++) put(cx + x, cy + y, c);
  }
}

static float edgeFn(float ax, float ay, float bx, float by, float px, float py) {
  return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

void Gfx::tri2d(int x1, int y1, int x2, int y2, int x3, int y3, u32 c) {
  int minX = std::min(x1, std::min(x2, x3));
  int maxX = std::max(x1, std::max(x2, x3));
  int minY = std::min(y1, std::min(y2, y3));
  int maxY = std::max(y1, std::max(y2, y3));
  minX = clampi(minX, 0, SW - 1); maxX = clampi(maxX, 0, SW - 1);
  minY = clampi(minY, 0, SH - 1); maxY = clampi(maxY, 0, SH - 1);
  float area = edgeFn((float)x1, (float)y1, (float)x2, (float)y2, (float)x3, (float)y3);
  if (fabsf(area) < 0.01f) return;
  for (int y = minY; y <= maxY; y++) {
    for (int x = minX; x <= maxX; x++) {
      float px = x + 0.5f, py = y + 0.5f;
      float w0 = edgeFn((float)x2, (float)y2, (float)x3, (float)y3, px, py) / area;
      float w1 = edgeFn((float)x3, (float)y3, (float)x1, (float)y1, px, py) / area;
      float w2 = edgeFn((float)x1, (float)y1, (float)x2, (float)y2, px, py) / area;
      if (w0 >= -0.001f && w1 >= -0.001f && w2 >= -0.001f) put(x, y, c);
    }
  }
}

void Gfx::poly(const int* xs, const int* ys, int n, u32 c) {
  for (int i = 1; i + 1 < n; i++) tri2d(xs[0], ys[0], xs[i], ys[i], xs[i + 1], ys[i + 1], c);
}

void Gfx::text(int x, int y, const char* s, u32 c, int scale) {
  if (!s) return;
  int cx = x;
  for (const char* p = s; *p; p++) {
    unsigned char ch = (unsigned char)*p;
    if (ch == '\n') { cx = x; y += 8 * scale + 2; continue; }
    if (ch < 128) {
      for (int row = 0; row < 8; row++) {
        unsigned char bits = (unsigned char)font8x8_basic[ch][row];
        for (int col = 0; col < 8; col++) {
          if (bits & (1 << col)) {
            rect(cx + col * scale, y + row * scale, scale, scale, c);
          }
        }
      }
    }
    cx += 8 * scale;
  }
}

void Gfx::textShadow(int x, int y, const char* s, u32 c, int scale) {
  text(x + 1, y + 1, s, rgba(160, 0, 0, 0), scale);
  text(x, y, s, c, scale);
}

void Gfx::textWrap(int x, int y, int maxW, const char* s, u32 c, int scale, int lineH) {
  int cx = x;
  int cy = y;
  const char* p = s;
  while (*p) {
    if (*p == '\n') { cx = x; cy += lineH; p++; continue; }
    const char* start = p;
    while (*p && *p != ' ' && *p != '\n') p++;
    int wlen = (int)(p - start);
    int wpx = wlen * 8 * scale;
    if (cx > x && cx + wpx > x + maxW) { cx = x; cy += lineH; }
    char buf[128];
    int n = wlen < 127 ? wlen : 127;
    memcpy(buf, start, n);
    buf[n] = 0;
    text(cx, cy, buf, c, scale);
    cx += wpx;
    if (*p == ' ') { cx += 4 * scale; p++; }
  }
}

void Gfx::gradientV(int y0, int y1, u32 top, u32 bot) {
  if (y1 <= y0) return;
  for (int y = y0; y < y1; y++) {
    if (y < 0 || y >= SH) continue;
    float t = (float)(y - y0) / (float)(y1 - y0);
    u32 c = mixColor(top, bot, t);
    u32* row = fb + y * SW;
    for (int x = 0; x < SW; x++) row[x] = c;
  }
}

void Gfx::vignette() {
  float cx = SW * 0.5f, cy = SH * 0.5f;
  float maxd = sqrtf(cx * cx + cy * cy);
  for (int y = 0; y < SH; y++) {
    for (int x = 0; x < SW; x++) {
      float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) / maxd;
      float v = 1.0f - 0.55f * d * d;
      u32& p = fb[y * SW + x];
      p = rgb((int)(cr(p) * v), (int)(cg(p) * v), (int)(cb(p) * v));
    }
  }
}

void Gfx::dim(float f) {
  f = clampf(f, 0, 1);
  if (f <= 0) return;
  for (int i = 0; i < SW * SH; i++) fb[i] = mixColor(fb[i], rgb(0, 0, 0), f);
}

void Gfx::tint(u32 c, float a) {
  a = clampf(a, 0, 1);
  if (a <= 0) return;
  for (int i = 0; i < SW * SH; i++) fb[i] = mixColor(fb[i], c, a);
}

void Gfx::scanlines(float a) {
  for (int y = 0; y < SH; y += 2) {
    u32* row = fb + y * SW;
    for (int x = 0; x < SW; x++) row[x] = mixColor(row[x], rgb(0, 0, 0), a);
  }
}

void drawPanel(int x, int y, int w, int h, u32 border, u32 fill) {
  gfx.rect(x, y, w, h, fill);
  gfx.frameRect(x, y, w, h, border);
  gfx.frameRect(x + 2, y + 2, w - 4, h - 4, mixColor(fill, border, 0.45f));
  // corner ticks
  u32 a = border;
  gfx.rect(x, y, 6, 1, a); gfx.rect(x, y, 1, 6, a);
  gfx.rect(x + w - 6, y, 6, 1, a); gfx.rect(x + w - 1, y, 1, 6, a);
  gfx.rect(x, y + h - 1, 6, 1, a); gfx.rect(x, y + h - 6, 1, 6, a);
  gfx.rect(x + w - 6, y + h - 1, 6, 1, a); gfx.rect(x + w - 1, y + h - 6, 1, 6, a);
}

/* ============================== 3D ============================== */

void Scene3D::clear() { count = 0; }
void Scene3D::addTri(const Vec3& a, const Vec3& b, const Vec3& c, u32 col) {
  if (count >= 4096) return;
  tris[count].a = a; tris[count].b = b; tris[count].c = c; tris[count].col = col;
  count++;
}
void Scene3D::addQuad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, u32 col) {
  addTri(a, b, c, col);
  addTri(a, c, d, col);
}

void Scene3D::addBox(const Vec3& c, const Vec3& s, u32 col) {
  float x0 = c.x - s.x * 0.5f, x1 = c.x + s.x * 0.5f;
  float y0 = c.y - s.y * 0.5f, y1 = c.y + s.y * 0.5f;
  float z0 = c.z - s.z * 0.5f, z1 = c.z + s.z * 0.5f;
  Vec3 p000(x0, y0, z0), p100(x1, y0, z0), p110(x1, y1, z0), p010(x0, y1, z0);
  Vec3 p001(x0, y0, z1), p101(x1, y0, z1), p111(x1, y1, z1), p011(x0, y1, z1);
  u32 top = shade(col, 1.18f), side = col, dark = shade(col, 0.78f);
  addQuad(p010, p110, p111, p011, top);
  addQuad(p000, p100, p110, p010, dark);
  addQuad(p001, p101, p111, p011, shade(col, 0.6f));
  addQuad(p000, p001, p011, p010, side);
  addQuad(p100, p101, p111, p110, shade(col, 0.9f));
  addQuad(p000, p001, p101, p100, shade(col, 0.7f));
}

void Scene3D::addOcta(const Vec3& c, float r, u32 col) {
  Vec3 n(0, r, 0), s(0, -r, 0), e(r, 0, 0), w(-r, 0, 0), f(0, 0, r), b(0, 0, -r);
  u32 a1 = shade(col, 1.2f), a2 = shade(col, 0.9f), a3 = shade(col, 0.7f);
  addTri(n, e, f, a1); addTri(n, f, w, a2); addTri(n, w, b, a1); addTri(n, b, e, a2);
  addTri(s, f, e, a3); addTri(s, w, f, a2); addTri(s, b, w, a3); addTri(s, e, b, a2);
}

void Scene3D::addPyramid(const Vec3& c, float r, float h, u32 col) {
  Vec3 apex(c.x, c.y + h, c.z);
  Vec3 a(c.x - r, c.y, c.z - r), b(c.x + r, c.y, c.z - r);
  Vec3 d(c.x + r, c.y, c.z + r), e(c.x - r, c.y, c.z + r);
  addTri(a, b, apex, shade(col, 0.9f));
  addTri(b, d, apex, shade(col, 1.1f));
  addTri(d, e, apex, shade(col, 0.8f));
  addTri(e, a, apex, shade(col, 1.0f));
  addQuad(a, b, d, e, shade(col, 0.7f));
}

bool projectPoint(const Vec3& p, const Cam& cam, int& sx, int& sy, float& depth) {
  Vec3 f = norm(cam.target - cam.pos);
  Vec3 r = norm(cross(Vec3(0, 1, 0), f));
  Vec3 u = cross(f, r);
  Vec3 rel = p - cam.pos;
  float cz = dot(rel, f);
  if (cz < 0.25f) return false;
  float cx = dot(rel, r), cy = dot(rel, u);
  float focal = (SH * 0.5f) / tanf(cam.fov * 0.5f);
  sx = (int)(SW * 0.5f + cx * focal / cz);
  sy = (int)(SH * 0.5f - cy * focal / cz);
  depth = cz;
  return true;
}

namespace {
struct DrawTri {
  int x1, y1, x2, y2, x3, y3;
  float depth;
  u32 col;
};
int farFirstCmp(const void* pa, const void* pb) {
  const DrawTri* a = (const DrawTri*)pa;
  const DrawTri* b = (const DrawTri*)pb;
  if (a->depth > b->depth) return -1;
  if (a->depth < b->depth) return 1;
  return 0;
}
}

void Scene3D::render(const Cam& cam, u32 fogCol, float fogStart, float fogEnd) {
  Vec3 f = norm(cam.target - cam.pos);
  Vec3 r = norm(cross(Vec3(0, 1, 0), f));
  Vec3 u = cross(f, r);
  float focal = (SH * 0.5f) / tanf(cam.fov * 0.5f);
  Vec3 light = norm(Vec3(0.55f, 0.8f, 0.35f));

  DrawTri list[4096];
  int listCount = 0;
  for (int i = 0; i < count; i++) {
    const Tri3& t = tris[i];
    Vec3 rel[3] = { t.a - cam.pos, t.b - cam.pos, t.c - cam.pos };
    float cz[3], cx[3], cy[3];
    bool behind = false;
    for (int k = 0; k < 3; k++) {
      cz[k] = dot(rel[k], f);
      if (cz[k] < 0.3f) behind = true;
      cx[k] = dot(rel[k], r);
      cy[k] = dot(rel[k], u);
    }
    if (behind) continue;
    int sx[3], sy[3];
    for (int k = 0; k < 3; k++) {
      sx[k] = (int)(SW * 0.5f + cx[k] * focal / cz[k]);
      sy[k] = (int)(SH * 0.5f - cy[k] * focal / cz[k]);
    }
    float depth = (cz[0] + cz[1] + cz[2]) / 3.0f;
    if (depth > 260) continue;
    Vec3 n = norm(cross(t.b - t.a, t.c - t.a));
    float lam = fabsf(dot(n, light));
    float sh = 0.42f + 0.72f * lam;
    u32 col = shade(t.col, sh);
    if (depth > fogStart) {
      float ft = clampf((depth - fogStart) / (fogEnd - fogStart), 0, 1);
      col = mixColor(col, fogCol, ft);
    }
    list[listCount].x1 = sx[0]; list[listCount].y1 = sy[0];
    list[listCount].x2 = sx[1]; list[listCount].y2 = sy[1];
    list[listCount].x3 = sx[2]; list[listCount].y3 = sy[2];
    list[listCount].depth = depth; list[listCount].col = col;
    listCount++;
  }
  qsort(list, listCount, sizeof(DrawTri), farFirstCmp);
  for (int i = 0; i < listCount; i++) {
    const DrawTri& d = list[i];
    gfx.tri2d(d.x1, d.y1, d.x2, d.y2, d.x3, d.y3, d.col);
  }
}

/* ============================== portraits ============================== */

namespace {
struct PCol { u32 hair, hair2, skin, skin2, eye, cloak, cloak2, accent; };
PCol portraitColors(int who) {
  switch (who) {
    case 0: return { rgb(26, 34, 66), rgb(44, 58, 104), rgb(232, 194, 152), rgb(200, 154, 114), rgb(242, 178, 64), rgb(96, 36, 40), rgb(132, 52, 50), rgb(232, 168, 72) };
    case 1: return { rgb(222, 226, 238), rgb(176, 184, 208), rgb(240, 210, 180), rgb(206, 168, 136), rgb(74, 200, 200), rgb(38, 66, 96), rgb(56, 92, 126), rgb(120, 226, 220) };
    case 2: return { rgb(30, 22, 34), rgb(56, 40, 62), rgb(200, 154, 120), rgb(164, 118, 90), rgb(176, 106, 224), rgb(24, 22, 30), rgb(46, 40, 58), rgb(196, 120, 240) };
    default: return { rgb(30, 26, 46), rgb(52, 46, 74), rgb(226, 226, 236), rgb(186, 186, 204), rgb(180, 210, 255), rgb(44, 32, 72), rgb(66, 48, 104), rgb(190, 216, 255) };
  }
}
}

void drawPortrait(int who, int expr, float time, int x, int y, int w, int h) {
  PCol P = portraitColors(who);
  float X = (float)x, Y = (float)y, W = (float)w, H = (float)h;
  auto PX = [&](float u) { return (int)(X + u * W); };
  auto PY = [&](float v) { return (int)(Y + v * H); };
  auto SX = [&](float u) { return (int)(u * W); };
  auto SY = [&](float v) { return (int)(v * H); };

  // background
  gfx.gradientV(y, y + h, rgb(16, 20, 38), rgb(6, 8, 16));
  gfx.glow(PX(0.5f), PY(0.34f), (int)(W * 0.42f), P.accent, 0.10f);
  for (int i = 0; i < 5; i++) {
    int bx = PX(0.1f + 0.2f * i);
    gfx.rect(bx, y, 1, h, rgba(90, 110, 160, 0.10f));
  }

  float bob = sinf(time * 1.1f + who * 1.7f) * H * 0.006f;
  float by = bob;

  // shoulders / cloak
  int shX[5] = { PX(0.02f), PX(0.2f), PX(0.5f), PX(0.8f), PX(0.98f) };
  int shY[5] = { PY(1.02f), PY(0.78f + bob / H), PY(0.70f + bob / H), PY(0.78f + bob / H), PY(1.02f) };
  gfx.poly(shX, shY, 5, P.cloak);
  // cloak highlight
  gfx.tri2d(PX(0.22f), PY(0.79f), PX(0.46f), PY(0.72f), PX(0.38f), PY(1.0f), P.cloak2);
  // collar
  gfx.tri2d(PX(0.36f), PY(0.72f), PX(0.5f), PY(0.78f), PX(0.64f), PY(0.72f), shade(P.cloak, 1.2f));

  // neck
  gfx.rect(PX(0.445f), PY(0.56f), SX(0.11f), SY(0.14f), P.skin2);
  gfx.ellipse(PX(0.5f), PY(0.62f), SX(0.07f), SY(0.05f), P.skin2);

  bool masked = (who == 3);

  if (masked) {
    // hood + mask
    gfx.ellipse(PX(0.5f), PY(0.34f), SX(0.24f), SY(0.30f), P.cloak2);
    gfx.ellipse(PX(0.5f), PY(0.36f), SX(0.19f), SY(0.24f), P.cloak);
    gfx.ellipse(PX(0.5f), PY(0.40f), SX(0.15f), SY(0.19f), P.skin);
    gfx.ellipse(PX(0.5f), PY(0.36f), SX(0.13f), SY(0.16f), shade(P.skin, 0.92f));
    // mask slit
    gfx.rect(PX(0.487f), PY(0.30f), SX(0.026f), SY(0.18f), P.accent);
    gfx.glow(PX(0.5f), PY(0.38f), SX(0.06f), P.accent, 0.6f);
    // halo
    for (int i = 0; i < 60; i++) {
      float a = (float)i / 60.0f * PI * 2.0f;
      int hx = PX(0.5f + cosf(a) * 0.27f);
      int hy = PY(0.30f + sinf(a) * 0.10f);
      gfx.rect(hx, hy, 2, 2, P.accent);
    }
    gfx.glow(PX(0.5f), PY(0.30f), (int)(W * 0.3f), P.accent, 0.16f);
  } else {
    // hair back
    gfx.ellipse(PX(0.5f), PY(0.33f + bob / H), SX(0.26f), SY(0.30f), P.hair);
    gfx.ellipse(PX(0.34f), PY(0.52f + bob / H), SX(0.10f), SY(0.22f), P.hair2);
    gfx.ellipse(PX(0.66f), PY(0.52f + bob / H), SX(0.10f), SY(0.22f), P.hair2);
    if (who == 1) {
      // long hair
      int lx[6] = { PX(0.26f), PX(0.30f), PX(0.36f), PX(0.40f), PX(0.34f), PX(0.24f) };
      int ly[6] = { PY(0.34f), PY(0.60f), PY(0.92f), PY(0.99f), PY(0.75f), PY(0.55f) };
      gfx.poly(lx, ly, 6, P.hair2);
      int rx[6] = { PX(0.74f), PX(0.70f), PX(0.64f), PX(0.60f), PX(0.66f), PX(0.76f) };
      gfx.poly(rx, ly, 6, P.hair2);
    }

    // face
    gfx.ellipse(PX(0.5f), PY(0.40f + bob / H), SX(0.17f), SY(0.21f), P.skin);
    gfx.ellipse(PX(0.5f), PY(0.47f + bob / H), SX(0.125f), SY(0.13f), P.skin);
    // ears
    gfx.ellipse(PX(0.325f), PY(0.41f + bob / H), SX(0.025f), SY(0.045f), P.skin2);
    gfx.ellipse(PX(0.675f), PY(0.41f + bob / H), SX(0.025f), SY(0.045f), P.skin2);

    // bangs
    int bangsX[7] = { PX(0.30f), PX(0.40f), PX(0.5f), PX(0.60f), PX(0.70f), PX(0.62f), PX(0.38f) };
    int bangsY[7] = { PY(0.36f + bob / H), PY(0.24f + bob / H), PY(0.22f + bob / H), PY(0.24f + bob / H), PY(0.36f + bob / H), PY(0.33f + bob / H), PY(0.33f + bob / H) };
    gfx.poly(bangsX, bangsY, 7, P.hair);
    // side locks
    int lockLx[4] = { PX(0.30f), PX(0.35f), PX(0.37f), PX(0.32f) };
    int lockLy[4] = { PY(0.32f), PY(0.44f), PY(0.60f), PY(0.50f) };
    gfx.poly(lockLx, lockLy, 4, P.hair2);
    int lockRx[4] = { PX(0.70f), PX(0.65f), PX(0.63f), PX(0.68f) };
    gfx.poly(lockRx, lockLy, 4, P.hair2);

    // brows + eyes
    float eyeY = 0.415f + bob / H;
    bool blink = fmodf(time + who * 0.9f, 4.3f) < 0.12f;
    float openness = (expr == 1) ? 0.75f : (expr == 2 ? 0.85f : 1.0f);
    int browLift = (expr == 2) ? -2 : 0;
    // brows
    gfx.line(PX(0.405f), PY(eyeY - 0.075f) + browLift, PX(0.465f), PY(eyeY - 0.085f) + (expr == 1 ? 3 : 0) + browLift, P.hair, 2);
    gfx.line(PX(0.595f), PY(eyeY - 0.085f) + (expr == 1 ? 3 : 0) + browLift, PX(0.655f), PY(eyeY - 0.075f) + browLift, P.hair, 2);

    for (int e = 0; e < 2; e++) {
      float ex = e ? 0.575f : 0.425f;
      int cx = PX(ex), cy = PY(eyeY);
      if (blink) {
        gfx.line(cx - SX(0.045f), cy, cx + SX(0.045f), cy, P.hair, 2);
      } else {
        gfx.ellipse(cx, cy, SX(0.050f), (int)(SY(0.042f) * openness), rgb(248, 248, 252));
        gfx.ellipse(cx, cy + 1, SX(0.032f), (int)(SY(0.036f) * openness), P.eye);
        gfx.circle(cx, cy + 1, (int)(SY(0.022f) * openness), rgb(18, 14, 24));
        gfx.circle(cx - (int)(SX(0.010f)), cy - (int)(SY(0.016f)), (int)(SX(0.010f)) + 1, rgb(255, 255, 255));
        // lash line
        gfx.line(cx - SX(0.052f), cy - (int)(SY(0.030f) * openness), cx + SX(0.052f), cy - (int)(SY(0.030f) * openness), P.hair, 1);
      }
    }

    // nose + mouth
    gfx.line(PX(0.5f), PY(eyeY + 0.05f), PX(0.49f), PY(eyeY + 0.075f), shade(P.skin, 0.72f), 1);
    int my = PY(eyeY + 0.135f);
    if (expr == 1) {
      gfx.line(PX(0.455f), my + 2, PX(0.545f), my - 2, shade(P.skin, 0.55f), 2);
    } else if (expr == 2) {
      gfx.line(PX(0.465f), my + 1, PX(0.535f), my + 1, shade(P.skin, 0.55f), 1);
      gfx.line(PX(0.465f), my + 1, PX(0.455f), my - 1, shade(P.skin, 0.55f), 1);
      gfx.line(PX(0.535f), my + 1, PX(0.545f), my - 1, shade(P.skin, 0.55f), 1);
    } else if (expr == 3) {
      gfx.line(PX(0.46f), my, PX(0.5f), my + 3, shade(P.skin, 0.55f), 1);
      gfx.line(PX(0.5f), my + 3, PX(0.54f), my, shade(P.skin, 0.55f), 1);
      gfx.blend(PX(0.39f), PY(eyeY + 0.11f), rgb(232, 120, 120), 0.18f);
      gfx.blend(PX(0.61f), PY(eyeY + 0.11f), rgb(232, 120, 120), 0.18f);
    } else {
      gfx.line(PX(0.475f), my, PX(0.525f), my, shade(P.skin, 0.55f), 1);
    }

    // rim light
    for (int i = 0; i < 14; i++) {
      float a = -1.2f + i * 0.05f;
      int rx = PX(0.5f + cosf(a) * 0.175f);
      int ry = PY(0.40f + sinf(a) * 0.21f + bob / H);
      gfx.blend(rx, ry, P.accent, 0.22f);
    }
    // fringe strands
    gfx.line(PX(0.40f), PY(0.25f + bob / H), PX(0.36f), PY(0.36f + bob / H), P.hair2, 2);
    gfx.line(PX(0.60f), PY(0.25f + bob / H), PX(0.64f), PY(0.36f + bob / H), P.hair2, 2);
  }

  // frame + name-free plate
  gfx.frameRect(x, y, w, h, rgba(140, 160, 210, 0.5f));
  gfx.frameRect(x + 2, y + 2, w - 4, h - 4, rgba(30, 36, 60, 0.8f));
}
