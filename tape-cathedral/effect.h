#pragma once
/*
 *  Tape Cathedral — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "tape_dsp.h"

class Effect : public Processor {
 public:
  enum { SPEED = 0U, INTENSITY, MIX, HEADS, REVERB, DECAY, TONE, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return tc::TapeCathedral::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case SPEED: fx_.setSpeed(pct); break;
      case INTENSITY: fx_.setIntensity(pct); break;
      case MIX: fx_.setMix(pct); break;
      case HEADS: fx_.setHeads((int)value); break;
      case REVERB: fx_.setReverb(pct); break;
      case DECAY: fx_.setDecay(value * 0.1f); break;
      case TONE: fx_.setTone((float)value); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

  const char *getParameterStrValue(uint8_t index, int32_t value) const override final {
    static const char *kHeads[] = {"H1", "H2", "H3", "H1+2", "H2+3", "H1+3", "ALL"};
    if (index == HEADS && value >= 0 && value < 7) return kHeads[value];
    return nullptr;
  }

 private:
  tc::TapeCathedral fx_;
};
