#include "settings_menu.h"

namespace {
constexpr SettingsItem kItemsWithBl[] = {
    SettingsItem::Back,       SettingsItem::Id,          SettingsItem::Brightness,
    SettingsItem::Volume,     SettingsItem::Declination, SettingsItem::CompassCal,
    SettingsItem::ImuMount,   SettingsItem::Channel,
};

constexpr SettingsItem kItemsNoBl[] = {
    SettingsItem::Back,       SettingsItem::Id,          SettingsItem::Volume,
    SettingsItem::Declination, SettingsItem::CompassCal, SettingsItem::ImuMount,
    SettingsItem::Channel,
};
}  // namespace

uint8_t settingsItemCount(bool hasBacklight) {
  return hasBacklight ? (uint8_t)(sizeof(kItemsWithBl) / sizeof(kItemsWithBl[0]))
                      : (uint8_t)(sizeof(kItemsNoBl) / sizeof(kItemsNoBl[0]));
}

SettingsItem settingsItemAt(bool hasBacklight, uint8_t index) {
  const uint8_t n = settingsItemCount(hasBacklight);
  if (index >= n) return SettingsItem::Back;
  return hasBacklight ? kItemsWithBl[index] : kItemsNoBl[index];
}
