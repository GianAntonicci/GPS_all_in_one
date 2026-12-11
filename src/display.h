#pragma once
// TFT ST7789 em retrato (240x320) com quadro inteiro em PSRAM.
#include <TFT_eSPI.h>
#include <cstdint>

constexpr int16_t SCREEN_W = 240, SCREEN_H = 320;

bool displayBegin();                        // TFT + sprite (+ backlight PWM se TFT_HAS_BL=1)
TFT_eSprite& frame();                       // desenhar aqui
void displayPush();                         // envia o quadro (seção crítica do SPI)
void displaySetBrightness(uint8_t pct);     // 0..100 (efetivo apenas com TFT_HAS_BL=1)
void displaySetPower(bool on, uint32_t nowMs);  // liga/apaga (BL PWM ou DISPOFF/SLPIN)
bool displayTick(uint32_t nowMs);           // completa SLPOUT->DISPON após 120 ms; true se acordou
bool displayIsAwake();                      // true quando pronto para exibir quadros
bool displayReady();                        // true depois de displayBegin() (thread-safe)
SPIClass& displaySpi();                     // SPIClass do TFT_eSPI (o SD usa o mesmo barramento)
