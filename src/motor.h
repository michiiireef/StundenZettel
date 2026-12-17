#pragma once
#include <Arduino.h>
#include "config.h"

// Ansteuerung einer Seite einer H-Brücke mit PWM, Richtung und Rampe.
// Geschwindigkeit: -100 (rückwärts) .. 0 .. +100 (vorwärts)
class HBridge {
 public:
  void begin(const MotorCfg* c, uint8_t ledcChannelBase);
  void setTarget(int speed);   // mit Rampe
  void stopNow();              // sofort aus
  void update();               // regelmäßig aufrufen
  int  target() const { return _target; }
  int  current() const { return (int)lroundf(_cur); }
  bool ready() const { return _ok; }

 private:
  void apply(float s);
  void out(int8_t pin, uint8_t ch, uint32_t duty);
  const MotorCfg* _c = nullptr;
  uint8_t  _ch = 0;
  float    _cur = 0;
  int      _target = 0;
  uint32_t _last = 0;
  uint32_t _holdUntil = 0;
  bool     _ok = false;
};
