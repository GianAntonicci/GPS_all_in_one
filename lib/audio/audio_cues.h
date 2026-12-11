#pragma once
// Decide quando tocar cada som a partir do estado da UI (chamado a cada iteração).
#include <cstdint>
#include "input_logic.h"
#include "tone_seq.h"

// Stubs temporários até a Etapa 4 remover os cues de SOS.
enum class Overlay : uint8_t { None, Countdown, Sending, Received, Seen, PeerSos };
enum class SosState : uint8_t { Idle, Sending, Received, Seen };

struct CueInput {
  Overlay top;
  bool counting;
  uint8_t countdownLeft;
  SosState mine;
};

struct CueOut {
  Pattern play[2];
  uint8_t n;
  bool stopAlarm;
  bool alarm;  // nível: o alarme deve estar tocando agora
};

class AudioCues {
 public:
  CueOut update(const CueInput& in);
  static Pattern forGesture(Gesture g);

 private:
  bool alarm_ = false;
  bool counting_ = false;
  uint8_t lastLeft_ = 0;
  SosState mine_ = SosState::Idle;
};
