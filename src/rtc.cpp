#include "rtc.h"

#include <Arduino.h>
#include "config.h"
#include "i2c_bus.h"
#include "rtc_hw.h"
#include "state.h"

namespace {

constexpr uint8_t kIcmRegWhoAmI = 0x00;
constexpr uint8_t kIcmWhoAmIVal = 0xEA;
constexpr int kUtcOffsetHours = -3;
constexpr uint32_t kRtcPollMs = 1000;

bool gRtcOk = false;
bool gRtcLostPower = false;
bool gRtcUses68 = false;
uint8_t gResolvedIcmAddr = 0;
uint32_t gLastPollMs = 0;
RtcSyncPolicy gSyncPolicy;

bool probeIsIcm(uint8_t addr) {
  uint8_t who = 0;
  return i2cReadReg8(addr, kIcmRegWhoAmI, who) && (who == kIcmWhoAmIVal);
}

bool readRtcDateTime(DateTime& out) {
  uint16_t y = 0;
  uint8_t mo = 0, d = 0, h = 0, mi = 0, s = 0;
  if (!rtcHwReadUtc(y, mo, d, h, mi, s)) return false;
  out = DateTime{y, mo, d, h, mi, s};
  return isValidDateTime(out);
}

void publishRtcTime(const DateTime& utc, bool valid) {
  stateLock();
  SharedState& s = state();
  s.rtcOk = gRtcOk;
  s.rtcLostPower = gRtcLostPower;
  // Nunca sobrescreve hora vinda do GPS com hora do RTC (prioridade GPS > RTC > inválida).
  if (s.timeSource != TimeSource::Gps) {
    if (valid) {
      s.utcTime = utc;
      s.localTime = utcToLocal(utc, kUtcOffsetHours);
      s.timeValid = true;
      s.timeSource = TimeSource::Rtc;
    } else if (s.timeSource == TimeSource::Rtc) {
      s.timeValid = false;
      s.timeSource = TimeSource::None;
    }
  }
  stateUnlock();
}

}  // namespace

bool rtcBegin() {
  const bool has68 = i2cProbeAddr(I2C_ADDR_RTC);
  const bool has69 = i2cProbeAddr(I2C_ADDR_ICM_ALT);
  const bool icm69 = has69 && probeIsIcm(I2C_ADDR_ICM_ALT);
  // Só lê WHO_AM_I em 0x68 se não houver ICM confirmado em 0x69 (evita mexer em 0x68 à toa).
  const bool icm68 = has68 && !icm69 && probeIsIcm(I2C_ADDR_RTC);

  const I2c6869Plan plan = resolveI2c6869(has68, icm68, has69, icm69);
  gResolvedIcmAddr = plan.icmAddr;
  gRtcUses68 = plan.useRtcAt68;

  if (plan.conflictAt68) {
    LOGW("I2C: conflito em 0x68 entre DS3231 e ICM-20948! Ligue AD0 do ICM-20948 em 3V3 (0x69)");
  }

  if (!plan.useRtcAt68) {
    if (has68 && icm68 && !has69) {
      LOGI("RTC: 0x68 pertence ao ICM-20948 (DS3231 ausente; para usar ambos, ligue AD0 do ICM em 3V3)");
    } else {
      LOGI("RTC: DS3231 ausente em 0x68 (funcionando sem RTC)");
    }
    stateLock();
    state().rtcOk = false;
    state().rtcLostPower = false;
    stateUnlock();
    return false;
  }

  bool lostPower = false;
  if (!rtcHwBegin(lostPower)) {
    LOGW("RTC: falha ao iniciar DS3231 em 0x68 (possivel conflito com ICM-20948 em 0x68 — ligue AD0 do ICM em 3V3)");
    gRtcUses68 = false;
    stateLock();
    state().rtcOk = false;
    stateUnlock();
    return false;
  }

  gRtcOk = true;
  gRtcLostPower = lostPower;

  DateTime utc{};
  const bool valid = !lostPower && readRtcDateTime(utc);
  if (lostPower) {
    LOGW("RTC: DS3231 em 0x68 perdeu energia (bateria) — hora invalida ate fix GPS");
  } else if (!valid) {
    LOGW("RTC: DS3231 em 0x68 retornou data/hora invalida — aguardando fix GPS");
  } else {
    const DateTime loc = utcToLocal(utc, kUtcOffsetHours);
    LOGI("RTC: DS3231 pronto em 0x68 — %02u/%02u/%04u %02u:%02u:%02u UTC-3",
         loc.day, loc.month, loc.year, loc.hour, loc.minute, loc.second);
  }

  publishRtcTime(utc, valid);
  gLastPollMs = millis();
  return true;
}

void rtcPoll(uint32_t nowMs) {
  if (!gRtcOk || gRtcLostPower) return;
  if ((uint32_t)(nowMs - gLastPollMs) < kRtcPollMs) return;
  gLastPollMs = nowMs;

  // Se o GPS já está fornecendo hora, não precisa ler o DS3231 pelo I2C a cada segundo.
  stateLock();
  const bool gpsHasTime = (state().timeSource == TimeSource::Gps && state().timeValid);
  stateUnlock();
  if (gpsHasTime) return;

  DateTime utc{};
  if (readRtcDateTime(utc)) publishRtcTime(utc, true);
}

void rtcMaybeSyncFromGps(uint32_t nowMs, bool gpsFix, const DateTime& gpsUtc) {
  if (!gRtcOk || !gpsFix || !isValidDateTime(gpsUtc)) return;

  DateTime rtcUtc{};
  const bool rtcValid = !gRtcLostPower && readRtcDateTime(rtcUtc);
  if (!gSyncPolicy.shouldSync(nowMs, gpsFix, gpsUtc, rtcValid, rtcUtc)) return;

  if (rtcHwWriteUtc(gpsUtc.year, gpsUtc.month, gpsUtc.day,
                    gpsUtc.hour, gpsUtc.minute, gpsUtc.second)) {
    gSyncPolicy.markSynced(nowMs);
    gRtcLostPower = false;
    stateLock();
    state().rtcLostPower = false;
    stateUnlock();
    LOGI("RTC: sincronizado pelo GPS (%04u-%02u-%02u %02u:%02u:%02u UTC)",
         gpsUtc.year, gpsUtc.month, gpsUtc.day, gpsUtc.hour, gpsUtc.minute, gpsUtc.second);
  }
}

bool rtcUsesAddr68() { return gRtcUses68; }

uint8_t rtcResolvedIcmAddr() { return gResolvedIcmAddr; }

bool timeNow(DateTime& utcOut, DateTime& localOut, TimeSource& sourceOut) {
  stateLock();
  const SharedState& s = state();
  const bool ok = s.timeValid;
  utcOut = s.utcTime;
  localOut = s.localTime;
  sourceOut = s.timeSource;
  stateUnlock();
  return ok;
}
