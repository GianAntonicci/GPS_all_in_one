#include "tone_seq.h"

namespace {

struct Step {
  uint16_t freqHz;
  uint16_t ms;
};
struct Def {
  const Step* steps;
  uint8_t n;
};

constexpr Step kMessage[] = {{1000, 100}, {0, 60}, {1500, 100}};
constexpr Step kHold[] = {{1500, 80}};
constexpr Step kClick[] = {{2000, 15}};

constexpr int16_t kMaxAmp = 26000;

Def def(Pattern p) {
  switch (p) {
    case Pattern::Message: return {kMessage, 3};
    case Pattern::Hold: return {kHold, 1};
    case Pattern::Click: return {kClick, 1};
    default: return {nullptr, 0};
  }
}

}  // namespace

uint8_t patternPriority(Pattern p) {
  switch (p) {
    case Pattern::Message: return 1;
    case Pattern::Hold:
    case Pattern::Click: return 2;
    default: return 255;
  }
}

void ToneSequencer::play(Pattern p, uint32_t now) {
  if (p == Pattern::None || p == p_) return;
  if (p_ != Pattern::None && patternPriority(p) > patternPriority(p_)) return;
  p_ = p;
  start_ = now;
}

void ToneSequencer::stop(Pattern p) {
  if (p == p_) p_ = Pattern::None;
}

Tone ToneSequencer::current(uint32_t now) {
  const Def d = def(p_);
  if (!d.n) return {0};
  uint32_t total = 0;
  for (uint8_t i = 0; i < d.n; ++i) total += d.steps[i].ms;
  uint32_t t = now - start_;
  if (t >= total) {
    p_ = Pattern::None;
    return {0};
  }
  for (uint8_t i = 0; i < d.n; ++i) {
    if (t < d.steps[i].ms) return {d.steps[i].freqHz};
    t -= d.steps[i].ms;
  }
  return {0};
}

int16_t toneAmplitude(uint8_t volumePct) {
  uint32_t v = volumePct > 100 ? 100 : volumePct;
  return (int16_t)(kMaxAmp * v * v / 10000);
}
