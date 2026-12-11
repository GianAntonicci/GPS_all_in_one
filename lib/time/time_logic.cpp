#include "time_logic.h"

namespace {

bool isLeap(uint16_t y) { return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0); }

uint8_t daysInMonth(uint16_t y, uint8_t m) {
  static const uint8_t kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m < 1 || m > 12) return 0;
  if (m == 2 && isLeap(y)) return 29;
  return kDays[m - 1];
}

// Howard Hinnant: days_from_civil (dias desde 1970-01-01).
int64_t daysFromCivil(int64_t y, unsigned m, unsigned d) {
  y -= (m <= 2) ? 1 : 0;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int64_t)doe - 719468;
}

// Howard Hinnant: civil_from_days.
void civilFromDays(int64_t z, uint16_t& year, uint8_t& month, uint8_t& day) {
  z += 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = (unsigned)(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int64_t y = (int64_t)yoe + era * 400;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  const unsigned d = doy - (153 * mp + 2) / 5 + 1;
  const unsigned m = mp + (mp < 10 ? 3 : -9);
  y += (m <= 2) ? 1 : 0;
  year = (uint16_t)y;
  month = (uint8_t)m;
  day = (uint8_t)d;
}

}  // namespace

const char* timeSourceName(TimeSource s) {
  switch (s) {
    case TimeSource::Gps: return "GPS";
    case TimeSource::Rtc: return "RTC";
    case TimeSource::None: return "nenhuma";
  }
  return "nenhuma";
}

bool isValidDateTime(const DateTime& dt) {
  if (dt.year < 2024 || dt.year > 2099) return false;
  if (dt.month < 1 || dt.month > 12) return false;
  const uint8_t dim = daysInMonth(dt.year, dt.month);
  if (dt.day < 1 || dt.day > dim) return false;
  if (dt.hour > 23 || dt.minute > 59 || dt.second > 59) return false;
  return true;
}

int64_t dateTimeToEpoch(const DateTime& dt) {
  const int64_t days = daysFromCivil(dt.year, dt.month, dt.day);
  return days * 86400 + (int64_t)dt.hour * 3600 + (int64_t)dt.minute * 60 + (int64_t)dt.second;
}

DateTime epochToDateTime(int64_t epochSec) {
  int64_t days = epochSec / 86400;
  int64_t rem = epochSec % 86400;
  if (rem < 0) {
    rem += 86400;
    --days;
  }
  DateTime dt{};
  civilFromDays(days, dt.year, dt.month, dt.day);
  dt.hour = (uint8_t)(rem / 3600);
  rem %= 3600;
  dt.minute = (uint8_t)(rem / 60);
  dt.second = (uint8_t)(rem % 60);
  return dt;
}

TimeSelection selectTime(bool gpsValid, const DateTime& gpsUtc,
                         bool rtcValid, const DateTime& rtcUtc) {
  TimeSelection sel{};
  if (gpsValid && isValidDateTime(gpsUtc)) {
    sel.valid = true;
    sel.source = TimeSource::Gps;
    sel.utc = gpsUtc;
    return sel;
  }
  if (rtcValid && isValidDateTime(rtcUtc)) {
    sel.valid = true;
    sel.source = TimeSource::Rtc;
    sel.utc = rtcUtc;
    return sel;
  }
  return sel;
}

bool RtcSyncPolicy::shouldSync(uint32_t nowMs, bool gpsFix, const DateTime& gpsUtc,
                               bool rtcValid, const DateTime& rtcUtc) const {
  if (!gpsFix || !isValidDateTime(gpsUtc)) return false;
  if (!rtcValid || !isValidDateTime(rtcUtc)) return true;

  const int64_t gpsEp = dateTimeToEpoch(gpsUtc);
  const int64_t rtcEp = dateTimeToEpoch(rtcUtc);
  const int64_t diff = gpsEp >= rtcEp ? (gpsEp - rtcEp) : (rtcEp - gpsEp);
  if (diff > kMaxDriftSec) return true;

  if (!synced_) return false;
  return (uint32_t)(nowMs - lastSyncMs_) >= kMaxSyncIntervalMs;
}

void RtcSyncPolicy::markSynced(uint32_t nowMs) {
  synced_ = true;
  lastSyncMs_ = nowMs;
}

I2c6869Plan resolveI2c6869(bool has68, bool whoAmI68IsIcm, bool has69, bool whoAmI69IsIcm) {
  I2c6869Plan plan{};
  if (has68 && has69) {
    if (whoAmI69IsIcm) {
      // Caso padrão com RTC + ICM (AD0 em 3V3): 0x68 = DS3231, 0x69 = ICM-20948.
      plan.useRtcAt68 = !whoAmI68IsIcm;
      plan.icmAddr = 0x69;
      plan.conflictAt68 = whoAmI68IsIcm;
    } else if (whoAmI68IsIcm) {
      plan.icmAddr = 0x68;
    } else {
      plan.useRtcAt68 = true;
    }
    return plan;
  }
  if (has69) {
    if (whoAmI69IsIcm) plan.icmAddr = 0x69;
    return plan;
  }
  if (has68) {
    if (whoAmI68IsIcm) {
      plan.icmAddr = 0x68;
    } else {
      plan.useRtcAt68 = true;
    }
  }
  return plan;
}
