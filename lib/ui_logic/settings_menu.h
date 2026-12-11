#pragma once
// Mapeamento puro dos itens de Configurações (oculta Brilho quando TFT_HAS_BL=0).
#include <cstdint>

enum class SettingsItem : uint8_t {
  Back,
  Id,
  Brightness,
  Volume,
  Declination,
  CompassCal,
  ImuMount,
  Channel,
};

uint8_t settingsItemCount(bool hasBacklight);
SettingsItem settingsItemAt(bool hasBacklight, uint8_t index);
