#pragma once
#include "core.h"

struct TrialDef {
  const char* name;
  const char* genre;
  const char* hint;
  u32 color;
};

constexpr int TRIAL_COUNT = 17;
extern const TrialDef TRIALS[TRIAL_COUNT];
extern const char* TRIAL_SHORT[TRIAL_COUNT];
extern const u32 CHAR_COLORS[4];
