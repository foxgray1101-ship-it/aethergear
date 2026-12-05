#include "audio.h"
#include "core.h"
#include <SDL.h>
#include <cmath>

namespace {
constexpr int SR = 22050;

struct Song {
  int tempoMs;
  int len;
  int lead[64];
  int bass[64];
};

// MIDI note helpers. -1 = rest.
const Song SONGS[] = {
  // 0: silence
  { 500, 1, { -1 }, { -1 } },
  // 1: title — slow minor
  { 170, 32,
    { 64,-1,67,-1,71,-1,67,-1, 64,-1,62,-1,60,-1,62,-1, 64,-1,67,-1,72,-1,71,-1, 67,-1,64,-1,62,-1,60,-1 },
    { 40,-1,-1,-1,40,-1,-1,-1, 38,-1,-1,-1,38,-1,-1,-1, 36,-1,-1,-1,36,-1,-1,-1, 35,-1,-1,-1,35,-1,-1,-1 } },
  // 2: town — gentle
  { 150, 32,
    { 72,74,76,-1,79,-1,76,-1, 74,72,71,-1,72,-1,-1,-1, 72,74,76,-1,81,-1,79,-1, 76,74,72,-1,71,-1,-1,-1 },
    { 48,-1,48,-1,52,-1,48,-1, 47,-1,47,-1,50,-1,47,-1, 48,-1,48,-1,52,-1,55,-1, 47,-1,47,-1,43,-1,47,-1 } },
  // 3: cinema — drone
  { 260, 32,
    { 57,-1,-1,-1,-1,-1,-1,-1, 60,-1,-1,-1,-1,-1,-1,-1, 57,-1,-1,-1,-1,-1,-1,-1, 55,-1,-1,-1,-1,-1,-1,-1 },
    { 33,-1,-1,-1,-1,-1,-1,-1, 33,-1,-1,-1,-1,-1,-1,-1, 31,-1,-1,-1,-1,-1,-1,-1, 31,-1,-1,-1,-1,-1,-1,-1 } },
  // 4: battle — driving
  { 110, 32,
    { 64,64,67,64,71,69,67,64, 62,62,64,62,67,64,62,59, 64,64,67,64,72,71,69,67, 64,62,60,59,57,59,60,62 },
    { 40,40,40,40,43,43,40,40, 38,38,38,38,41,41,38,38, 40,40,40,40,43,43,45,45, 38,38,41,41,36,36,35,35 } },
  // 5: trial — arcade
  { 120, 32,
    { 76,79,83,79,76,79,83,86, 84,81,79,76,74,76,79,81, 76,79,83,79,84,83,79,76, 74,76,79,81,83,81,79,76 },
    { 45,45,52,52,45,45,52,52, 43,43,50,50,43,43,50,50, 45,45,52,52,45,45,52,52, 43,43,50,50,41,41,48,48 } },
  // 6: victory — fanfare
  { 140, 24,
    { 72,76,79,84,79,84,88,-1, 86,84,79,76,72,-1,-1,-1, 74,77,81,86,81,86,89,-1 },
    { 48,-1,48,-1,55,-1,55,-1, 50,-1,50,-1,43,-1,43,-1, 46,-1,46,-1,53,-1,53,-1 } }
};
constexpr int SONG_COUNT = (int)(sizeof(SONGS) / sizeof(SONGS[0]));

int gTrack = 0;
bool gMuted = false;
bool gReady = false;
SDL_AudioDeviceID gDev = 0;

// shared with callback
volatile int gSong = 0;
volatile int gStep = 0;
double gPhaseLead = 0, gPhaseBass = 0;
int gLastStep = -1;

// sfx
volatile float gSfxEnv = 0;
volatile float gSfxFreq = 0;
volatile int gSfxType = 0;
double gSfxPhase = 0;

float midiFreq(int n) { return 440.0f * powf(2.0f, (n - 69) / 12.0f); }

void mix(float* out, int frames) {
  const Song& s = SONGS[gSong < 0 || gSong >= SONG_COUNT ? 0 : gSong];
  double stepDur = s.tempoMs / 1000.0;
  for (int i = 0; i < frames; i++) {
    float v = 0.0f;
    if (!gMuted && gSong > 0) {
      int step = (int)((gPhaseLead > 0 ? 0 : 0) + 0);
      (void)step;
      // derive step from a sample clock kept in gSfxPhase? use static clock
      static double clock = 0;
      clock += 1.0 / SR;
      int st = (int)(clock / stepDur) % s.len;
      if (st != gLastStep) {
        gLastStep = st;
        gStep = st;
        int ln = s.lead[st];
        int bn = s.bass[st];
        if (ln >= 0) gPhaseLead = 0;
        if (bn >= 0) gPhaseBass = 0;
      }
      double lf = s.lead[gStep] >= 0 ? midiFreq(s.lead[gStep]) : 0.0;
      double bf = s.bass[gStep] >= 0 ? midiFreq(s.bass[gStep]) : 0.0;
      double frac = (clock / stepDur) - floor(clock / stepDur);
      float env = (float)(1.0 - frac * 0.85);
      if (lf > 0) {
        gPhaseLead += lf / SR;
        if (gPhaseLead > 1) gPhaseLead -= 1;
        v += (gPhaseLead < 0.5 ? 1.0f : -1.0f) * 0.11f * env;
      }
      if (bf > 0) {
        gPhaseBass += bf / SR;
        if (gPhaseBass > 1) gPhaseBass -= 1;
        float tri = (float)(gPhaseBass < 0.5 ? (gPhaseBass * 4 - 1) : (3 - gPhaseBass * 4));
        v += tri * 0.16f * env;
      }
      if (st % 4 == 0) {
        v += (frand() * 2 - 1) * 0.02f * env;
      }
    }
    if (gSfxEnv > 0) {
      gSfxPhase += gSfxFreq / SR;
      if (gSfxPhase > 1) gSfxPhase -= 1;
      float t = (float)gSfxEnv;
      if (gSfxType == 0) v += (gSfxPhase < 0.5 ? 1.0f : -1.0f) * 0.16f * t;
      else if (gSfxType == 1) v += (float)(gSfxPhase < 0.5 ? (gSfxPhase * 4 - 1) : (3 - gSfxPhase * 4)) * 0.18f * t;
      else v += (frand() * 2 - 1) * 0.16f * t;
      gSfxEnv -= 1.0f / (SR * 0.16f);
      if (gSfxEnv < 0) gSfxEnv = 0;
    }
    if (v > 1) v = 1;
    if (v < -1) v = -1;
    out[i * 2] = v;
    out[i * 2 + 1] = v;
  }
}

void callback(void*, Uint8* stream, int lenBytes) {
  int frames = lenBytes / (sizeof(float) * 2);
  mix((float*)stream, frames);
}
}

void audioEnsure() {
  if (gReady) return;
  if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return;
  SDL_AudioSpec want, have;
  SDL_zero(want);
  want.freq = SR;
  want.format = AUDIO_F32SYS;
  want.channels = 2;
  want.samples = 1024;
  want.callback = callback;
  want.userdata = nullptr;
  gDev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
  if (gDev == 0) return;
  SDL_PauseAudioDevice(gDev, 0);
  gReady = true;
}

void audioSetTrack(int track) {
  if (track < 0 || track >= SONG_COUNT) track = 0;
  if (gSong == track) return;
  gSong = track;
  gStep = 0;
  gLastStep = -1;
  gPhaseLead = 0;
  gPhaseBass = 0;
}

void audioSfx(int id) {
  if (gMuted) return;
  switch (id) {
    case 0: gSfxFreq = 880; gSfxType = 0; break; // confirm
    case 1: gSfxFreq = 260; gSfxType = 1; break; // cancel
    case 2: gSfxFreq = 180; gSfxType = 2; break; // hit
    case 3: gSfxFreq = 1175; gSfxType = 1; break; // shard
    case 4: gSfxFreq = 660; gSfxType = 0; break; // sword
    case 5: gSfxFreq = 90; gSfxType = 2; break; // explosion
    case 6: gSfxFreq = 520; gSfxType = 1; break; // jump
    case 7: gSfxFreq = 440; gSfxType = 0; break; // menu
    default: gSfxFreq = 440; gSfxType = 0; break;
  }
  gSfxEnv = 0.9f;
  gSfxPhase = 0;
}

void audioToggleMute() { gMuted = !gMuted; }
bool audioMuted() { return gMuted; }
void audioStop() { gSong = 0; }
