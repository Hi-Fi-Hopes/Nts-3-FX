#pragma once
/*
 *  Hush — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "hush_dsp.h"

class Effect : public Processor {
 public:
  enum { DUCK = 0U, SWELL, MIX, DECAY, SIZE, TONE, SENS, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return hu::Hush::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case DUCK: fx_.setDuck(pct); break;
      case SWELL: fx_.setSwell(value * 0.1f); break;
      case MIX: fx_.setMix(pct); break;
      case DECAY: fx_.setDecay(value * 0.1f); break;
      case SIZE: fx_.setSize(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case SENS: fx_.setSens(pct); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

 private:
  hu::Hush fx_;
};
