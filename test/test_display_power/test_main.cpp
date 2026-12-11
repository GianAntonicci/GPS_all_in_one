#include <unity.h>
#include "display_power.h"

void setUp() {}
void tearDown() {}

void test_with_bl_turns_off_and_on_immediately() {
  DisplayPower p(true);
  TEST_ASSERT_TRUE(p.hasBacklight());
  TEST_ASSERT_TRUE(p.isOn());

  TEST_ASSERT_EQUAL(DisplayPowerCmd::None, p.setOn(true, 100));
  TEST_ASSERT_EQUAL(DisplayPowerCmd::SetBacklightOff, p.setOn(false, 200));
  TEST_ASSERT_TRUE(p.isOff());
  TEST_ASSERT_EQUAL(DisplayPowerCmd::None, p.setOn(false, 250));
  TEST_ASSERT_EQUAL(DisplayPowerCmd::None, p.tick(500));

  TEST_ASSERT_EQUAL(DisplayPowerCmd::SetBacklightOn, p.setOn(true, 600));
  TEST_ASSERT_TRUE(p.isOn());
  TEST_ASSERT_EQUAL(DisplayPowerCmd::None, p.tick(1000));
}

void test_without_bl_sleep_and_nonblocking_wake_sequence() {
  DisplayPower p(false);
  TEST_ASSERT_FALSE(p.hasBacklight());
  TEST_ASSERT_TRUE(p.isOn());

  TEST_ASSERT_EQUAL(DisplayPowerCmd::SendDispOffSlpIn, p.setOn(false, 30000));
  TEST_ASSERT_TRUE(p.isOff());
  TEST_ASSERT_EQUAL(DisplayPowerCmd::None, p.setOn(false, 30100));
  TEST_ASSERT_EQUAL(DisplayPowerCmd::None, p.tick(35000));

  // Acorda: envia SLPOUT e aguarda 120 ms sem bloquear
  TEST_ASSERT_EQUAL(DisplayPowerCmd::SendSlpOut, p.setOn(true, 40000));
  TEST_ASSERT_TRUE(p.isWaking());
  TEST_ASSERT_FALSE(p.isOn());
  TEST_ASSERT_EQUAL(DisplayPowerCmd::None, p.setOn(true, 40050));
  TEST_ASSERT_EQUAL(DisplayPowerCmd::None, p.tick(40119));
  TEST_ASSERT_TRUE(p.isWaking());

  // Aos 120 ms envia DISPON
  TEST_ASSERT_EQUAL(DisplayPowerCmd::SendDispOn, p.tick(40120));
  TEST_ASSERT_TRUE(p.isOn());
  TEST_ASSERT_EQUAL(DisplayPowerCmd::None, p.tick(40500));
}

void test_without_bl_sleep_during_waking_cancels_wake() {
  DisplayPower p(false);
  TEST_ASSERT_EQUAL(DisplayPowerCmd::SendDispOffSlpIn, p.setOn(false, 1000));
  TEST_ASSERT_EQUAL(DisplayPowerCmd::SendSlpOut, p.setOn(true, 2000));
  TEST_ASSERT_TRUE(p.isWaking());

  TEST_ASSERT_EQUAL(DisplayPowerCmd::SendDispOffSlpIn, p.setOn(false, 2050));
  TEST_ASSERT_TRUE(p.isOff());
  TEST_ASSERT_EQUAL(DisplayPowerCmd::None, p.tick(2500));
}

void test_without_bl_millis_wraparound() {
  DisplayPower p(false);
  TEST_ASSERT_EQUAL(DisplayPowerCmd::SendDispOffSlpIn, p.setOn(false, 0xFFFFFF00u));
  TEST_ASSERT_EQUAL(DisplayPowerCmd::SendSlpOut, p.setOn(true, 0xFFFFFFC0u));
  TEST_ASSERT_EQUAL(DisplayPowerCmd::None, p.tick(0x00000037u));
  TEST_ASSERT_EQUAL(DisplayPowerCmd::SendDispOn, p.tick(0x00000038u));
  TEST_ASSERT_TRUE(p.isOn());
}

void test_wake_policy_timeout_and_wakeup() {
  WakePolicy w(30000);
  TEST_ASSERT_TRUE(w.screenOn());
  w.tick(29999, false);
  TEST_ASSERT_TRUE(w.screenOn());
  w.tick(30000, false);
  TEST_ASSERT_FALSE(w.screenOn());
  // Qualquer entrada com tela apagada só acorda sem propagar a ação
  TEST_ASSERT_FALSE(w.onInput(Gesture::Click, false, 31000));
  TEST_ASSERT_TRUE(w.screenOn());
  TEST_ASSERT_TRUE(w.onInput(Gesture::Hold2s, false, 32000));
  w.tick(62000, false);
  TEST_ASSERT_FALSE(w.screenOn());
  TEST_ASSERT_FALSE(w.onInput(Gesture::Hold2s, false, 63000));
  TEST_ASSERT_TRUE(w.screenOn());
  // keepOn mantém tela acesa
  w.tick(100000, true);
  TEST_ASSERT_TRUE(w.screenOn());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_with_bl_turns_off_and_on_immediately);
  RUN_TEST(test_without_bl_sleep_and_nonblocking_wake_sequence);
  RUN_TEST(test_without_bl_sleep_during_waking_cancels_wake);
  RUN_TEST(test_without_bl_millis_wraparound);
  RUN_TEST(test_wake_policy_timeout_and_wakeup);
  return UNITY_END();
}
