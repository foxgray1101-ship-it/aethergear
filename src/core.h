#pragma once
#include <cstdint>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <algorithm>

using u8 = uint8_t;
using u32 = uint32_t;
using i32 = int32_t;

constexpr int SW = 480;
constexpr int SH = 270;
constexpr float PI = 3.14159265358979f;

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float frand() { return (float)rand() / (float)RAND_MAX; }
inline float frand(float a, float b) { return a + (b - a) * frand(); }
inline int irand(int a, int b) { return a + rand() % (b - a + 1); }
inline float len2(float x, float y) { return sqrtf(x * x + y * y); }

inline u32 rgb(int r, int g, int b) {
  r = clampi(r, 0, 255); g = clampi(g, 0, 255); b = clampi(b, 0, 255);
  return 0xff000000u | ((u32)r << 16) | ((u32)g << 8) | (u32)b;
}
inline u32 rgba(int r, int g, int b, float a = 1.0f) {
  int aa = clampi((int)(a * 255.0f), 0, 255);
  return ((u32)aa << 24) | ((u32)clampi(r, 0, 255) << 16) | ((u32)clampi(g, 0, 255) << 8) | (u32)clampi(b, 0, 255);
}
inline int cr(u32 c) { return (c >> 16) & 255; }
inline int cg(u32 c) { return (c >> 8) & 255; }
inline int cb(u32 c) { return c & 255; }
inline u32 mixColor(u32 a, u32 b, float t) {
  t = clampf(t, 0, 1);
  return rgb((int)lerpf((float)cr(a), (float)cr(b), t),
             (int)lerpf((float)cg(a), (float)cg(b), t),
             (int)lerpf((float)cb(a), (float)cb(b), t));
}
inline u32 shade(u32 c, float f) {
  return rgb((int)(cr(c) * f), (int)(cg(c) * f), (int)(cb(c) * f));
}

struct Vec3 {
  float x = 0, y = 0, z = 0;
  Vec3() {}
  Vec3(float X, float Y, float Z) : x(X), y(Y), z(Z) {}
};
inline Vec3 operator+(const Vec3& a, const Vec3& b) { return Vec3(a.x + b.x, a.y + b.y, a.z + b.z); }
inline Vec3 operator-(const Vec3& a, const Vec3& b) { return Vec3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline Vec3 operator*(const Vec3& a, float s) { return Vec3(a.x * s, a.y * s, a.z * s); }
inline float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(const Vec3& a, const Vec3& b) {
  return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
inline float vlen(const Vec3& a) { return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); }
inline Vec3 norm(const Vec3& a) { float l = vlen(a); return l > 0.0001f ? a * (1.0f / l) : Vec3(0, 1, 0); }
inline Vec3 vlerp(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }

enum Key {
  K_LEFT, K_RIGHT, K_UP, K_DOWN, K_A, K_B, K_START, K_MENU, K_CAML, K_CAMR,
  K_JUMP, K_LOCK, K_SPRINT, K_COUNT
};

struct Input {
  bool held[K_COUNT];
  bool pressed[K_COUNT];
  Input() { memset(held, 0, sizeof(held)); memset(pressed, 0, sizeof(pressed)); }
  void clearPressed() { memset(pressed, 0, sizeof(pressed)); }
  void set(int k, bool v) {
    if (k < 0 || k >= K_COUNT) return;
    if (v && !held[k]) pressed[k] = true;
    held[k] = v;
  }
  bool h(int k) const { return held[k]; }
  bool p(int k) const { return pressed[k]; }
};
