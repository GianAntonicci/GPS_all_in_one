#pragma once
// Driver e fonte centralizada de hora (DS3231 em 0x68 + prioridade GPS > RTC > inválida).
#include <cstdint>
#include "gps_logic.h"
#include "time_logic.h"

// Inicializa o DS3231 no boot (arbitrando 0x68/0x69 com o ICM-20948) e popula SharedState
// imediatamente se a hora do RTC estiver válida.
bool rtcBegin();

// Atualiza SharedState com a hora do RTC (a cada 1 s) quando o GPS não tem hora válida.
void rtcPoll(uint32_t nowMs);

// Sincroniza o DS3231 com o GPS conforme RtcSyncPolicy (1x/h ou diferença > 2 s ou lostPower).
void rtcMaybeSyncFromGps(uint32_t nowMs, bool gpsFix, const DateTime& gpsUtc);

// Retorna true se o DS3231 está ocupando o endereço 0x68.
bool rtcUsesAddr68();

// Endereço I2C sugerido para o ICM-20948 após arbitragem no boot (0x69, 0x68 ou 0).
uint8_t rtcResolvedIcmAddr();

// Fonte centralizada de hora (thread-safe): prioridade GPS > RTC > inválida.
bool timeNow(DateTime& utcOut, DateTime& localOut, TimeSource& sourceOut);
