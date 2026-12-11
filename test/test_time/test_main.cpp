#include <unity.h>
#include "time_logic.h"

void setUp() {}
void tearDown() {}

void test_valid_datetime_and_epoch_roundtrip() {
  const DateTime dt{2026, 12, 10, 22, 30, 45};
  TEST_ASSERT_TRUE(isValidDateTime(dt));
  const int64_t ep = dateTimeToEpoch(dt);
  const DateTime back = epochToDateTime(ep);
  TEST_ASSERT_EQUAL_UINT16(dt.year, back.year);
  TEST_ASSERT_EQUAL_UINT8(dt.month, back.month);
  TEST_ASSERT_EQUAL_UINT8(dt.day, back.day);
  TEST_ASSERT_EQUAL_UINT8(dt.hour, back.hour);
  TEST_ASSERT_EQUAL_UINT8(dt.minute, back.minute);
  TEST_ASSERT_EQUAL_UINT8(dt.second, back.second);

  // Ano bissexto
  TEST_ASSERT_TRUE(isValidDateTime({2024, 2, 29, 0, 0, 0}));
  TEST_ASSERT_FALSE(isValidDateTime({2025, 2, 29, 0, 0, 0}));
  TEST_ASSERT_FALSE(isValidDateTime({2023, 12, 31, 23, 59, 59}));
  TEST_ASSERT_FALSE(isValidDateTime({2026, 13, 1, 0, 0, 0}));
}

void test_select_time_priority_gps_over_rtc_over_none() {
  const DateTime gps{2026, 12, 10, 15, 0, 0};
  const DateTime rtc{2026, 12, 10, 14, 59, 58};

  TimeSelection s = selectTime(true, gps, true, rtc);
  TEST_ASSERT_TRUE(s.valid);
  TEST_ASSERT_EQUAL(TimeSource::Gps, s.source);
  TEST_ASSERT_EQUAL_UINT8(15, s.utc.hour);

  s = selectTime(false, gps, true, rtc);
  TEST_ASSERT_TRUE(s.valid);
  TEST_ASSERT_EQUAL(TimeSource::Rtc, s.source);
  TEST_ASSERT_EQUAL_UINT8(14, s.utc.hour);

  s = selectTime(false, gps, false, rtc);
  TEST_ASSERT_FALSE(s.valid);
  TEST_ASSERT_EQUAL(TimeSource::None, s.source);
}

void test_rtc_sync_policy_lost_power_and_drift() {
  RtcSyncPolicy p;
  const DateTime gps{2026, 12, 10, 15, 0, 10};
  const DateTime rtcClose{2026, 12, 10, 15, 0, 8};   // 2 s diff -> não precisa
  const DateTime rtcDrift{2026, 12, 10, 15, 0, 7};   // 3 s diff -> precisa

  // Sem fix GPS nunca sincroniza
  TEST_ASSERT_FALSE(p.shouldSync(1000, false, gps, false, rtcClose));
  // Com fix e RTC inválido (lostPower) sincroniza
  TEST_ASSERT_TRUE(p.shouldSync(1000, true, gps, false, rtcClose));
  // Com RTC válido e diferença <= 2 s não sincroniza imediatamente
  TEST_ASSERT_FALSE(p.shouldSync(1000, true, gps, true, rtcClose));
  // Com diferença > 2 s sincroniza imediatamente
  TEST_ASSERT_TRUE(p.shouldSync(1000, true, gps, true, rtcDrift));
}

void test_rtc_sync_policy_hourly_refresh() {
  RtcSyncPolicy p;
  const DateTime t{2026, 12, 10, 15, 0, 10};
  p.markSynced(10000);
  TEST_ASSERT_TRUE(p.hasSynced());
  TEST_ASSERT_FALSE(p.shouldSync(10000 + 3599999u, true, t, true, t));
  TEST_ASSERT_TRUE(p.shouldSync(10000 + 3600000u, true, t, true, t));
}

void test_resolve_i2c_68_69() {
  // RTC em 0x68 + ICM em 0x69 (AD0=3V3)
  I2c6869Plan p = resolveI2c6869(true, false, true, true);
  TEST_ASSERT_TRUE(p.useRtcAt68);
  TEST_ASSERT_EQUAL_HEX8(0x69, p.icmAddr);
  TEST_ASSERT_FALSE(p.conflictAt68);

  // Só ICM em 0x68 (sem RTC)
  p = resolveI2c6869(true, true, false, false);
  TEST_ASSERT_FALSE(p.useRtcAt68);
  TEST_ASSERT_EQUAL_HEX8(0x68, p.icmAddr);
  TEST_ASSERT_FALSE(p.conflictAt68);

  // Só RTC em 0x68 (sem ICM)
  p = resolveI2c6869(true, false, false, false);
  TEST_ASSERT_TRUE(p.useRtcAt68);
  TEST_ASSERT_EQUAL_HEX8(0x00, p.icmAddr);
  TEST_ASSERT_FALSE(p.conflictAt68);

  // Só ICM em 0x69 (sem RTC)
  p = resolveI2c6869(false, false, true, true);
  TEST_ASSERT_FALSE(p.useRtcAt68);
  TEST_ASSERT_EQUAL_HEX8(0x69, p.icmAddr);
  TEST_ASSERT_FALSE(p.conflictAt68);

  // Nenhum
  p = resolveI2c6869(false, false, false, false);
  TEST_ASSERT_FALSE(p.useRtcAt68);
  TEST_ASSERT_EQUAL_HEX8(0x00, p.icmAddr);
}

void test_time_source_names() {
  TEST_ASSERT_EQUAL_STRING("GPS", timeSourceName(TimeSource::Gps));
  TEST_ASSERT_EQUAL_STRING("RTC", timeSourceName(TimeSource::Rtc));
  TEST_ASSERT_EQUAL_STRING("nenhuma", timeSourceName(TimeSource::None));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_valid_datetime_and_epoch_roundtrip);
  RUN_TEST(test_select_time_priority_gps_over_rtc_over_none);
  RUN_TEST(test_rtc_sync_policy_lost_power_and_drift);
  RUN_TEST(test_rtc_sync_policy_hourly_refresh);
  RUN_TEST(test_resolve_i2c_68_69);
  RUN_TEST(test_time_source_names);
  return UNITY_END();
}
