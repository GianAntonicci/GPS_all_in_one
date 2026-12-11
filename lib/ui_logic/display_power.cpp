#include "display_power.h"

DisplayPowerCmd DisplayPower::setOn(bool on, uint32_t nowMs) {
  if (!on) {
    if (state_ == State::Off) return DisplayPowerCmd::None;
    state_ = State::Off;
    return hasBl_ ? DisplayPowerCmd::SetBacklightOff : DisplayPowerCmd::SendDispOffSlpIn;
  }

  if (state_ == State::On || state_ == State::WakingWait) return DisplayPowerCmd::None;
  if (hasBl_) {
    state_ = State::On;
    return DisplayPowerCmd::SetBacklightOn;
  }
  state_ = State::WakingWait;
  wakeStartMs_ = nowMs;
  return DisplayPowerCmd::SendSlpOut;
}

DisplayPowerCmd DisplayPower::tick(uint32_t nowMs) {
  if (state_ == State::WakingWait && (uint32_t)(nowMs - wakeStartMs_) >= kSlpOutWaitMs) {
    state_ = State::On;
    return DisplayPowerCmd::SendDispOn;
  }
  return DisplayPowerCmd::None;
}
