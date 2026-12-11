#include <unity.h>
#include "tone_seq.h"

void setUp() {}
void tearDown() {}

void test_idle_is_silent() {
  ToneSequencer s;
  TEST_ASSERT_EQUAL_UINT16(0, s.current(0).freqHz);
  TEST_ASSERT_TRUE(s.playing() == Pattern::None);
}

void test_message_steps() {
  ToneSequencer s;
  s.play(Pattern::Message, 0);
  TEST_ASSERT_EQUAL_UINT16(1000, s.current(0).freqHz);
  TEST_ASSERT_EQUAL_UINT16(1000, s.current(99).freqHz);
  TEST_ASSERT_EQUAL_UINT16(0, s.current(100).freqHz);
  TEST_ASSERT_EQUAL_UINT16(0, s.current(159).freqHz);
  TEST_ASSERT_EQUAL_UINT16(1500, s.current(160).freqHz);
  TEST_ASSERT_EQUAL_UINT16(1500, s.current(259).freqHz);
  TEST_ASSERT_TRUE(s.playing() == Pattern::Message);
  TEST_ASSERT_EQUAL_UINT16(0, s.current(260).freqHz);
  TEST_ASSERT_TRUE(s.playing() == Pattern::None);
}

void test_click_does_not_interrupt_message() {
  ToneSequencer s;
  s.play(Pattern::Message, 0);
  s.play(Pattern::Click, 50);
  TEST_ASSERT_TRUE(s.playing() == Pattern::Message);
  TEST_ASSERT_EQUAL_UINT16(1000, s.current(50).freqHz);
}

void test_message_interrupts_click() {
  ToneSequencer s;
  s.play(Pattern::Click, 0);
  s.play(Pattern::Message, 5);
  TEST_ASSERT_TRUE(s.playing() == Pattern::Message);
  TEST_ASSERT_EQUAL_UINT16(1000, s.current(5).freqHz);
}

void test_play_same_pattern_keeps_phase() {
  ToneSequencer s;
  s.play(Pattern::Message, 0);
  s.play(Pattern::Message, 160);
  TEST_ASSERT_EQUAL_UINT16(1500, s.current(160).freqHz);
}

void test_equal_priority_replaces() {
  ToneSequencer s;
  s.play(Pattern::Hold, 0);
  s.play(Pattern::Click, 10);
  TEST_ASSERT_TRUE(s.playing() == Pattern::Click);
  TEST_ASSERT_EQUAL_UINT16(2000, s.current(10).freqHz);
}

void test_stop_only_matching() {
  ToneSequencer s;
  s.play(Pattern::Message, 0);
  s.stop(Pattern::Click);
  TEST_ASSERT_TRUE(s.playing() == Pattern::Message);
  s.stop(Pattern::Message);
  TEST_ASSERT_TRUE(s.playing() == Pattern::None);
  TEST_ASSERT_EQUAL_UINT16(0, s.current(10).freqHz);
}

void test_volume_curve() {
  TEST_ASSERT_EQUAL_INT16(0, toneAmplitude(0));
  TEST_ASSERT_EQUAL_INT16(6500, toneAmplitude(50));
  TEST_ASSERT_EQUAL_INT16(26000, toneAmplitude(100));
  TEST_ASSERT_EQUAL_INT16(26000, toneAmplitude(150));
}

void test_priorities() {
  TEST_ASSERT_EQUAL_UINT8(1, patternPriority(Pattern::Message));
  TEST_ASSERT_EQUAL_UINT8(2, patternPriority(Pattern::Hold));
  TEST_ASSERT_EQUAL_UINT8(2, patternPriority(Pattern::Click));
  TEST_ASSERT_EQUAL_UINT8(255, patternPriority(Pattern::None));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_idle_is_silent);
  RUN_TEST(test_message_steps);
  RUN_TEST(test_click_does_not_interrupt_message);
  RUN_TEST(test_message_interrupts_click);
  RUN_TEST(test_play_same_pattern_keeps_phase);
  RUN_TEST(test_equal_priority_replaces);
  RUN_TEST(test_stop_only_matching);
  RUN_TEST(test_volume_curve);
  RUN_TEST(test_priorities);
  return UNITY_END();
}
