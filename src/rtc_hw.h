#pragma once
// Camada fina sobre adafruit/RTClib isolada em translation unit própria para evitar colisão
// entre RTClib::DateTime e o struct DateTime de lib/geo/gps_logic.h.
#include <cstdint>

bool rtcHwBegin(bool& lostPowerOut);
bool rtcHwReadUtc(uint16_t& year, uint8_t& month, uint8_t& day,
                  uint8_t& hour, uint8_t& minute, uint8_t& second);
bool rtcHwWriteUtc(uint16_t year, uint8_t month, uint8_t day,
                   uint8_t hour, uint8_t minute, uint8_t second);
