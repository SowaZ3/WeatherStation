#pragma once
#include <Arduino.h>
#if defined(ARDUINO_ARCH_ESP32)
  #include "soc/gpio_struct.h"
#endif

#define USE_ESP32_PARALLEL

// TTGO D1 R32 / UNO-shield style
#define LCD_RD    2
#define LCD_WR    4
#define LCD_RS   15   // D/C
#define LCD_CS   33
#define LCD_RESET 32

#define LCD_D0   12
#define LCD_D1   13
#define LCD_D2   26
#define LCD_D3   25
#define LCD_D4   17
#define LCD_D5   16
#define LCD_D6   27
#define LCD_D7   14
