#pragma once
// Política pura de energia do TFT ST7789 (com ou sem pino de backlight).
#include <cstdint>

enum class DisplayPowerCmd : uint8_t {
  None,
  SetBacklightOn,
  SetBacklightOff,
  SendDispOffSlpIn,  // DISPOFF (0x28) + SLPIN (0x10)
  SendSlpOut,        // SLPOUT (0x11) — inicia espera não bloqueante de 120 ms
  SendDispOn,        // DISPON (0x29) — após 120 ms de SLPOUT
};

class DisplayPower {
 public:
  static constexpr uint32_t kSlpOutWaitMs = 120;

  explicit DisplayPower(bool hasBacklight) : hasBl_(hasBacklight) {}

  DisplayPowerCmd setOn(bool on, uint32_t nowMs);
  DisplayPowerCmd tick(uint32_t nowMs);

  bool hasBacklight() const { return hasBl_; }
  bool isOn() const { return state_ == State::On; }
  bool isWaking() const { return state_ == State::WakingWait; }
  bool isOff() const { return state_ == State::Off; }

 private:
  enum class State : uint8_t { On, Off, WakingWait };
  bool hasBl_;
  State state_ = State::On;
  uint32_t wakeStartMs_ = 0;
};
