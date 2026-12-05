#pragma once
#include "core.h"

struct Cam {
  Vec3 pos, target;
  float fov;
  Cam() : pos(0, 12, 24), target(0, 4, 0), fov(1.05f) {}
  Cam(const Vec3& p, const Vec3& t, float f = 1.05f) : pos(p), target(t), fov(f) {}
};

struct Tri3 { Vec3 a, b, c; u32 col; };

struct Scene3D {
  Tri3 tris[4096];
  int count;
  Scene3D() : count(0) {}
  void clear();
  void addTri(const Vec3& a, const Vec3& b, const Vec3& c, u32 col);
  void addQuad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, u32 col);
  void addBox(const Vec3& center, const Vec3& size, u32 col);
  void addOcta(const Vec3& c, float r, u32 col);
  void addPyramid(const Vec3& c, float r, float h, u32 col);
  void render(const Cam& cam, u32 fogCol, float fogStart, float fogEnd);
};

struct Gfx {
  u32 fb[SW * SH];
  void clear(u32 c);
  inline void put(int x, int y, u32 c) {
    if (x < 0 || y < 0 || x >= SW || y >= SH) return;
    fb[y * SW + x] = c;
  }
  inline void blend(int x, int y, u32 c, float a) {
    if (x < 0 || y < 0 || x >= SW || y >= SH) return;
    u32& d = fb[y * SW + x];
    d = mixColor(d, c, a);
  }
  void rect(int x, int y, int w, int h, u32 c);
  void frameRect(int x, int y, int w, int h, u32 c);
  void line(int x1, int y1, int x2, int y2, u32 c, int w = 1);
  void circle(int cx, int cy, int r, u32 c);
  void glow(int cx, int cy, int r, u32 c, float a);
  void ellipse(int cx, int cy, int rx, int ry, u32 c);
  void tri2d(int x1, int y1, int x2, int y2, int x3, int y3, u32 c);
  void poly(const int* xs, const int* ys, int n, u32 c);
  void text(int x, int y, const char* s, u32 c, int scale = 1);
  void textShadow(int x, int y, const char* s, u32 c, int scale = 1);
  int textW(const char* s, int scale = 1) { return (int)strlen(s) * 8 * scale; }
  void textWrap(int x, int y, int maxW, const char* s, u32 c, int scale = 1, int lineH = 12);
  void gradientV(int y0, int y1, u32 top, u32 bot);
  void vignette();
  void dim(float f);
  void tint(u32 c, float a);
  void scanlines(float a);
  u32 get(int x, int y) { if (x < 0 || y < 0 || x >= SW || y >= SH) return 0; return fb[y * SW + x]; }
};

extern Gfx gfx;

bool projectPoint(const Vec3& p, const Cam& cam, int& sx, int& sy, float& depth);
void drawPortrait(int who, int expr, float time, int x, int y, int w, int h);
void drawPanel(int x, int y, int w, int h, u32 border, u32 fill);
