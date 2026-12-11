#include "audio_cues.h"

Pattern AudioCues::forGesture(Gesture g) {
  switch (g) {
    case Gesture::Click: return Pattern::Click;
    case Gesture::Hold2s: return Pattern::Hold;
    default: return Pattern::None;
  }
}
