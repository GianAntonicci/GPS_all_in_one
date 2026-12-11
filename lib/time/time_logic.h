#pragma once
// Lógica pura de fonte de hora (GPS > RTC > inválida), política de sincronização do DS3231
// e arbitragem de endereços I2C 0x68/0x69 (DS3231 vs ICM-20948).
#include <cstdint>
#include "gps_logic.h"

enum class TimeSource : uint8_t { None, Rtc, Gps };

const char* timeSourceName(TimeSource s);

// Valida data/hora UTC (ano >= 2024 e campos dentro dos limites do calendário).
bool isValidDateTime(const DateTime& dt);

// Conversão UTC <-> segundos desde 1970-01-01T00:00:00Z (algoritmo civil, independente de TZ).
int64_t dateTimeToEpoch(const DateTime& dt);
DateTime epochToDateTime(int64_t epochSec);

struct TimeSelection {
  bool valid = false;
  TimeSource source = TimeSource::None;
  DateTime utc{};
};

// Prioridade: GPS > RTC > inválida.
TimeSelection selectTime(bool gpsValid, const DateTime& gpsUtc,
                         bool rtcValid, const DateTime& rtcUtc);

// Decide quando ajustar o RTC DS3231 a partir do GPS:
// - somente quando há fix GPS e data/hora GPS válidas;
// - se o RTC está inválido / perdeu energia;
// - se |gps - rtc| > 2 s;
// - ou se passou >= 1 hora desde a última sincronização.
class RtcSyncPolicy {
 public:
  static constexpr uint32_t kMaxSyncIntervalMs = 3600000u;  // 1 hora
  static constexpr int64_t kMaxDriftSec = 2;                // > 2 s força ajuste imediato

  bool shouldSync(uint32_t nowMs, bool gpsFix, const DateTime& gpsUtc,
                  bool rtcValid, const DateTime& rtcUtc) const;
  void markSynced(uint32_t nowMs);
  bool hasSynced() const { return synced_; }

 private:
  bool synced_ = false;
  uint32_t lastSyncMs_ = 0;
};

struct I2c6869Plan {
  bool useRtcAt68 = false;
  uint8_t icmAddr = 0;  // 0 = ausente, 0x68 ou 0x69
  bool conflictAt68 = false;
};

// Arbitra 0x68 e 0x69 entre DS3231 (0x68 fixo) e ICM-20948 (0x68 se AD0=GND, 0x69 se AD0=3V3).
I2c6869Plan resolveI2c6869(bool has68, bool whoAmI68IsIcm, bool has69, bool whoAmI69IsIcm);
