#pragma once
// Gemeinsame PWM-Hilfsfunktionen (Arduino-ESP32 Core 2.x und 3.x)
#include <Arduino.h>
#include <esp_arduino_version.h>

static const uint8_t PWM_BITS = 8;  // Tastgrad 0..255

inline void pwmSetup(int8_t pin, uint8_t ch, uint32_t freq) {
  if (pin < 0) return;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttachChannel(pin, freq, PWM_BITS, ch);
#else
  ledcSetup(ch, freq, PWM_BITS);
  ledcAttachPin(pin, ch);
#endif
}

inline void pwmWrite(int8_t pin, uint8_t ch, uint32_t duty) {
  if (pin < 0) return;
  if (duty >= 255) duty = 256;  // 100 % = dauerhaft an (ohne Lücke)
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin, duty);
#else
  ledcWrite(ch, duty);
#endif
}

// LEDC-Kanäle: je zwei Kanäle teilen sich einen Timer (= eine Frequenz)
// Kanal 8 liegt in der zweiten LEDC-Gruppe und hat damit einen eigenen Timer.
enum { CH_STIR = 0, CH_PUMP = 2, CH_PELTIER = 4, CH_FAN = 6, CH_AUX = 8 };
