#pragma once

#ifdef PIN_FEEDBACK_LED

#include <Arduino.h>

#ifndef LED_STATE_ON
  #define LED_STATE_ON 1
#endif

// non-blocking pulse pattern driver for the feedback LED
class FeedbackLed {
  int _remaining = 0;
  bool _lit = false;
  unsigned long _next_change = 0;
  int _on_ms = 60, _off_ms = 140;

public:
  void begin() {
    pinMode(PIN_FEEDBACK_LED, OUTPUT);
    digitalWrite(PIN_FEEDBACK_LED, !LED_STATE_ON);
  }

  void pulse(int count, int on_ms = 60, int off_ms = 140) {
    _remaining = count;
    _on_ms = on_ms;
    _off_ms = off_ms;
    _lit = false;
    _next_change = 0;   // start on next loop
  }

  void loop() {
    if (_remaining == 0 && !_lit) return;
    if (millis() < _next_change) return;
    if (!_lit) {
      _lit = true;
      _remaining--;
      digitalWrite(PIN_FEEDBACK_LED, LED_STATE_ON);
      _next_change = millis() + _on_ms;
    } else {
      _lit = false;
      digitalWrite(PIN_FEEDBACK_LED, !LED_STATE_ON);
      _next_change = millis() + _off_ms;
    }
  }
};

#endif
