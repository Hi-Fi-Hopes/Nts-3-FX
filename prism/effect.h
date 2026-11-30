#pragma once
/*
 *  Prism — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "prism_dsp.h"

class Effect : public Processor {
 public:
  enum { REFRACT = 0U, DISPERSE, MIX, DECAY, SIZE, TONE, MOD, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return pr::Prism::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case REFRACT: fx_.setRefract(pct); break;
      case DISPERSE: fx_.setDisperse((float)value); break;
      case MIX: fx_.setMix(pct); break;
      case DECAY: fx_.setDecay(value * 0.1f); break;
      case SIZE: fx_.setSize(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case MOD: fx_.setModulation(pct); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

 private:
  pr::Prism fx_;
};
