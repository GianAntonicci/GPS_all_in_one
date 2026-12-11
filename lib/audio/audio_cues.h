#pragma once
// Mapeia eventos de entrada e notificações para padrões sonoros.
#include "input_logic.h"
#include "tone_seq.h"

class AudioCues {
 public:
  static Pattern forGesture(Gesture g);
  static Pattern forMessage() { return Pattern::Message; }
};
