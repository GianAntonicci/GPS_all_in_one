#include <unity.h>
#include "nav.h"
#include "settings_menu.h"

void setUp() {}
void tearDown() {}

void test_cursor_wraps_forward() {
  Cursor c(6);
  c.move(5);
  TEST_ASSERT_EQUAL_UINT8(5, c.index());
  c.move(1);
  TEST_ASSERT_EQUAL_UINT8(0, c.index());
}
void test_cursor_wraps_backward() {
  Cursor c(6);
  c.move(-1);
  TEST_ASSERT_EQUAL_UINT8(5, c.index());
}
void test_cursor_big_delta() {
  Cursor c(6);
  c.move(13);
  TEST_ASSERT_EQUAL_UINT8(1, c.index());
  c.move(-14);
  TEST_ASSERT_EQUAL_UINT8(5, c.index());
}
void test_cursor_setcount_clamps() {
  Cursor c(6);
  c.move(5);
  c.setCount(3);
  TEST_ASSERT_EQUAL_UINT8(2, c.index());
}
void test_cursor_single_item() {
  Cursor c(1);
  c.move(3);
  TEST_ASSERT_EQUAL_UINT8(0, c.index());
  c.move(-7);
  TEST_ASSERT_EQUAL_UINT8(0, c.index());
}
void test_cursor_reset() {
  Cursor c(4);
  c.move(2);
  c.reset();
  TEST_ASSERT_EQUAL_UINT8(0, c.index());
}
void test_cursor_zero_count_safe() {
  Cursor c(0);
  c.move(1);
  TEST_ASSERT_EQUAL_UINT8(0, c.index());
}

void test_settings_menu_with_backlight() {
  TEST_ASSERT_EQUAL_UINT8(8, settingsItemCount(true));
  TEST_ASSERT_EQUAL(SettingsItem::Back, settingsItemAt(true, 0));
  TEST_ASSERT_EQUAL(SettingsItem::Id, settingsItemAt(true, 1));
  TEST_ASSERT_EQUAL(SettingsItem::Brightness, settingsItemAt(true, 2));
  TEST_ASSERT_EQUAL(SettingsItem::Volume, settingsItemAt(true, 3));
  TEST_ASSERT_EQUAL(SettingsItem::Declination, settingsItemAt(true, 4));
  TEST_ASSERT_EQUAL(SettingsItem::CompassCal, settingsItemAt(true, 5));
  TEST_ASSERT_EQUAL(SettingsItem::ImuMount, settingsItemAt(true, 6));
  TEST_ASSERT_EQUAL(SettingsItem::Channel, settingsItemAt(true, 7));
  TEST_ASSERT_EQUAL(SettingsItem::Back, settingsItemAt(true, 8));
}

void test_settings_menu_without_backlight_hides_brightness_and_wraps() {
  TEST_ASSERT_EQUAL_UINT8(7, settingsItemCount(false));
  TEST_ASSERT_EQUAL(SettingsItem::Back, settingsItemAt(false, 0));
  TEST_ASSERT_EQUAL(SettingsItem::Id, settingsItemAt(false, 1));
  TEST_ASSERT_EQUAL(SettingsItem::Volume, settingsItemAt(false, 2));
  TEST_ASSERT_EQUAL(SettingsItem::Declination, settingsItemAt(false, 3));
  TEST_ASSERT_EQUAL(SettingsItem::CompassCal, settingsItemAt(false, 4));
  TEST_ASSERT_EQUAL(SettingsItem::ImuMount, settingsItemAt(false, 5));
  TEST_ASSERT_EQUAL(SettingsItem::Channel, settingsItemAt(false, 6));

  Cursor c(settingsItemCount(false));
  c.move(1);  // Id
  TEST_ASSERT_EQUAL(SettingsItem::Id, settingsItemAt(false, c.index()));
  c.move(1);  // pula Brilho -> Volume
  TEST_ASSERT_EQUAL(SettingsItem::Volume, settingsItemAt(false, c.index()));
  c.move(5);  // volta ao Back sem buracos
  TEST_ASSERT_EQUAL(SettingsItem::Back, settingsItemAt(false, c.index()));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_cursor_wraps_forward);
  RUN_TEST(test_cursor_wraps_backward);
  RUN_TEST(test_cursor_big_delta);
  RUN_TEST(test_cursor_setcount_clamps);
  RUN_TEST(test_cursor_single_item);
  RUN_TEST(test_cursor_reset);
  RUN_TEST(test_cursor_zero_count_safe);
  RUN_TEST(test_settings_menu_with_backlight);
  RUN_TEST(test_settings_menu_without_backlight_hides_brightness_and_wraps);
  return UNITY_END();
}
