#include <unity.h>
#include "audio_cues.h"

void setUp() {}
void tearDown() {}

void test_gestures() {
  TEST_ASSERT_TRUE(AudioCues::forGesture(Gesture::Click) == Pattern::Click);
  TEST_ASSERT_TRUE(AudioCues::forGesture(Gesture::Hold2s) == Pattern::Hold);
  TEST_ASSERT_TRUE(AudioCues::forGesture(Gesture::None) == Pattern::None);
}

void test_message_cue() {
  TEST_ASSERT_TRUE(AudioCues::forMessage() == Pattern::Message);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_gestures);
  RUN_TEST(test_message_cue);
  return UNITY_END();
}
