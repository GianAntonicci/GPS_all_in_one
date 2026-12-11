#include "rtc_hw.h"

#include <RTClib.h>
#include <Wire.h>
#include "i2c_bus.h"

namespace {
RTC_DS3231 gRtc;
bool gReady = false;
}  // namespace

bool rtcHwBegin(bool& lostPowerOut) {
  i2cLock();
  const bool ok = gRtc.begin(&Wire);
  if (ok) {
    lostPowerOut = gRtc.lostPower();
    gReady = true;
  }
  i2cUnlock();
  return ok;
}

bool rtcHwReadUtc(uint16_t& year, uint8_t& month, uint8_t& day,
                  uint8_t& hour, uint8_t& minute, uint8_t& second) {
  if (!gReady) return false;
  i2cLock();
  const ::DateTime now = gRtc.now();
  i2cUnlock();
  year = now.year();
  month = now.month();
  day = now.day();
  hour = now.hour();
  minute = now.minute();
  second = now.second();
  return true;
}

bool rtcHwWriteUtc(uint16_t year, uint8_t month, uint8_t day,
                   uint8_t hour, uint8_t minute, uint8_t second) {
  if (!gReady) return false;
  i2cLock();
  gRtc.adjust(::DateTime(year, month, day, hour, minute, second));
  i2cUnlock();
  return true;
}
