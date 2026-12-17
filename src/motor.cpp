#include "motor.h"
#include <esp_arduino_version.h>

static const uint8_t PWM_BITS = 8;

static void pwmSetup(int8_t pin, uint8_t ch, uint32_t freq) {
  if (pin < 0) return;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttachChannel(pin, freq, PWM_BITS, ch);
#else
  ledcSetup(ch, freq, PWM_BITS);
  ledcAttachPin(pin, ch);
#endif
}

void HBridge::out(int8_t pin, uint8_t ch, uint32_t duty) {
  if (pin < 0) return;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, duty);
#else
  ledcWrite(ch, duty);
#endif
}

void HBridge::begin(const MotorCfg* c, uint8_t chBase) {
  _c = c;
  _ch = chBase;
  _ok = c->in1 >= 0 && c->in2 >= 0;
  if (!_ok) return;
  if (c->en >= 0) {
    // Richtung über IN1/IN2 (digital), Geschwindigkeit über EN (PWM)
    pinMode(c->in1, OUTPUT);
    pinMode(c->in2, OUTPUT);
    digitalWrite(c->in1, LOW);
    digitalWrite(c->in2, LOW);
    pwmSetup(c->en, _ch, c->pwmFreq);
  } else {
    // PWM direkt auf IN1 bzw. IN2
    pwmSetup(c->in1, _ch, c->pwmFreq);
    pwmSetup(c->in2, _ch + 1, c->pwmFreq);
  }
  apply(0);
  _last = millis();
}

void HBridge::setTarget(int speed) {
  _target = constrain(speed, -100, 100);
}

void HBridge::stopNow() {
  _target = 0;
  _cur = 0;
  apply(0);
}

void HBridge::update() {
  if (!_ok) return;
  uint32_t now = millis();
  uint32_t dt = now - _last;
  _last = now;

  if ((int32_t)(now - _holdUntil) < 0) return;  // kurze Totzeit beim Richtungswechsel

  float t = (float)_target;
  if (_cur == t) return;

  if (_c->rampMs == 0) {
    // Ohne Rampe: bei Richtungswechsel kurz auf 0 (schont die H-Brücke)
    if (_cur != 0 && t != 0 && ((_cur > 0) != (t > 0))) {
      _cur = 0;
      apply(0);
      _holdUntil = now + 150;
      return;
    }
    _cur = t;
  } else {
    float step = 100.0f * dt / _c->rampMs;
    if (fabsf(t - _cur) <= step) _cur = t;
    else _cur += (t > _cur) ? step : -step;
  }
  apply(_cur);
}

void HBridge::apply(float s) {
  if (!_ok) return;
  if (_c->invert) s = -s;
  float a = fabsf(s);
  uint32_t duty = 0;
  if (a >= 0.5f) {
    // 1..100 % auf minDuty..100 % abbilden
    float pct = _c->minDuty + (100.0f - _c->minDuty) * (a / 100.0f);
    duty = (uint32_t)lroundf(pct * ((1 << PWM_BITS) - 1) / 100.0f);
  }
  bool fwd = s > 0;

  if (_c->en >= 0) {
    digitalWrite(_c->in1, duty && fwd ? HIGH : LOW);
    digitalWrite(_c->in2, duty && !fwd ? HIGH : LOW);
    out(_c->en, _ch, duty);
  } else {
    out(_c->in1, _ch, fwd ? duty : 0);
    out(_c->in2, _ch + 1, fwd ? 0 : duty);
  }
}
