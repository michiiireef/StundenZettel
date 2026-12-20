#pragma once
// Gerätevariante: dieselbe Firmware-Basis für Frostfutter- und Plankton-Automat.
//   0 = Frostfutter-Automat (Peltier-Kühlung, Lüfter, NTC-Fühler, L293D)
//   1 = Plankton-Automat    (2x DRV8871 für Pumpe und Rührer, LED fest an GPIO 23, keine Kühlung)
// Arduino IDE: hier umstellen. PlatformIO: build_flags = -DDEVICE_PLANKTON=1
#ifndef DEVICE_PLANKTON
#define DEVICE_PLANKTON 0
#endif

#if DEVICE_PLANKTON
#define DEV_TYPE  "plankton"
#define DEV_NAME  "Plankton-Automat"
#define DEV_SHORT "Plankton"
#define DEV_HOST  "plankton"
#else
#define DEV_TYPE  "frostfutter"
#define DEV_NAME  "Frostfutter-Automat"
#define DEV_SHORT "Frostfutter"
#define DEV_HOST  "frostfutter"
#endif
