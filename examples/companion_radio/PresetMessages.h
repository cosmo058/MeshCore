#pragma once

#if ENABLE_PRESET_MESSAGES

#include <string.h>
#include <stdint.h>

#ifndef MAX_PRESET_MSGS
  #define MAX_PRESET_MSGS 8
#endif
#ifndef MAX_PRESET_MSG_LEN
  #define MAX_PRESET_MSG_LEN 120
#endif

struct PresetMessages {
  uint8_t channel_idx;   // group channel the presets are sent to (0 = Public)
  char msgs[MAX_PRESET_MSGS][MAX_PRESET_MSG_LEN + 1];

  void setDefaults() {
    channel_idx = 0;
    memset(msgs, 0, sizeof(msgs));
    static const char* DEFAULTS[] = {
      "Hi", "Bye", "Yes", "No", "Are you OK?", "I'm OK", "Ok", "ILY",
      "See you home", "Come find me", "I need help", "I'll be late",
      "On my way", "Low battery", "Safe here", "Send location", "Need supplies",
    };
    for (unsigned int i = 0; i < sizeof(DEFAULTS)/sizeof(DEFAULTS[0]) && i < MAX_PRESET_MSGS; i++) {
      strcpy(msgs[i], DEFAULTS[i]);
    }
  }

  int count() const {
    int n = 0;
    for (int i = 0; i < MAX_PRESET_MSGS; i++) {
      if (msgs[i][0]) n++;
    }
    return n;
  }

  // index of the n-th non-empty preset, or -1
  int nthUsed(int n) const {
    for (int i = 0; i < MAX_PRESET_MSGS; i++) {
      if (msgs[i][0] && n-- == 0) return i;
    }
    return -1;
  }
};

#endif
