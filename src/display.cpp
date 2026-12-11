#include "display.h"

#include <atomic>
#include "config.h"
#include "display_power.h"
#include "spi_bus.h"

namespace {
TFT_eSPI gTft;
TFT_eSprite gFrame(&gTft);
#if TFT_HAS_BL
constexpr uint8_t kBlChannel = 0;
constexpr uint32_t kBlFreq = 5000;
#endif
constexpr uint8_t kCmdSlpIn = 0x10;
constexpr uint8_t kCmdSlpOut = 0x11;
constexpr uint8_t kCmdDispOff = 0x28;
constexpr uint8_t kCmdDispOn = 0x29;

DisplayPower gPower(TFT_HAS_BL != 0);
uint8_t gBrightnessPct = 100;
std::atomic<bool> gReady{false};

void executePowerCmd(DisplayPowerCmd cmd) {
  switch (cmd) {
    case DisplayPowerCmd::None:
      break;
    case DisplayPowerCmd::SetBacklightOn:
#if TFT_HAS_BL
      ledcWrite(kBlChannel, (uint32_t)gBrightnessPct * 255 / 100);
#endif
      break;
    case DisplayPowerCmd::SetBacklightOff:
#if TFT_HAS_BL
      ledcWrite(kBlChannel, 0);
#endif
      break;
    case DisplayPowerCmd::SendDispOffSlpIn:
      spiLock();
      gTft.writecommand(kCmdDispOff);
      gTft.writecommand(kCmdSlpIn);
      spiUnlock();
      break;
    case DisplayPowerCmd::SendSlpOut:
      spiLock();
      gTft.writecommand(kCmdSlpOut);
      spiUnlock();
      break;
    case DisplayPowerCmd::SendDispOn:
      spiLock();
      gTft.writecommand(kCmdDispOn);
      spiUnlock();
      break;
  }
}
}  // namespace

bool displayBegin() {
  spiLock();
  gTft.init();
  gTft.setRotation(TFT_ROTATION);
  gTft.fillScreen(TFT_BLACK);
  spiUnlock();

#if TFT_HAS_BL
  ledcSetup(kBlChannel, kBlFreq, 8);
  ledcAttachPin(PIN_TFT_BL, kBlChannel);
#endif

  gFrame.setColorDepth(16);
  void* buf = gFrame.createSprite(SCREEN_W, SCREEN_H);  // PSRAM quando disponível
  if (!buf) LOGE("Display: sem memoria para o quadro %dx%d", (int)SCREEN_W, (int)SCREEN_H);
  gReady = true;  // o SPI já está configurado, mesmo sem quadro
  return buf != nullptr;
}

TFT_eSprite& frame() { return gFrame; }

void displayPush() {
  spiLock();
  gFrame.pushSprite(0, 0);
  spiUnlock();
}

bool displayReady() { return gReady; }
SPIClass& displaySpi() { return TFT_eSPI::getSPIinstance(); }

void displaySetBrightness(uint8_t pct) {
  if (pct > 100) pct = 100;
  gBrightnessPct = pct;
#if TFT_HAS_BL
  if (gPower.isOn()) ledcWrite(kBlChannel, (uint32_t)pct * 255 / 100);
#endif
}

void displaySetPower(bool on, uint32_t nowMs) { executePowerCmd(gPower.setOn(on, nowMs)); }

bool displayTick(uint32_t nowMs) {
  const DisplayPowerCmd cmd = gPower.tick(nowMs);
  executePowerCmd(cmd);
  return cmd == DisplayPowerCmd::SendDispOn;
}

bool displayIsAwake() { return gPower.isOn(); }
