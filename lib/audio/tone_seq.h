#pragma once
// Padrões de tom, precedência e amplitude (todos os sons respeitam o volume do usuário).
#include <cstdint>

enum class Pattern : uint8_t {
  None,
  Message,
  Hold,
  Click
};

struct Tone {
  uint16_t freqHz;  // 0 = silêncio
};

uint8_t patternPriority(Pattern p);  // 1 = maior; None = 255

class ToneSequencer {
 public:
  void play(Pattern p, uint32_t now);  // menor prioridade que o atual: ignorado
  void stop(Pattern p);                // só se p for o que está tocando
  Tone current(uint32_t now);          // padrão de uma vez que acabou vira None
  Pattern playing() const { return p_; }

 private:
  Pattern p_ = Pattern::None;
  uint32_t start_ = 0;
};

int16_t toneAmplitude(uint8_t volumePct);  // 0..26000 (curva quadrática; 0 = mudo)
