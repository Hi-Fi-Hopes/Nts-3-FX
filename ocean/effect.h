#pragma once
/*
 *  Ocean — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "ocean_dsp.h"

class Effect : public Processor {
 public:
  enum { TIDE = 0U, WAVES, MIX, DECAY, SIZE, TONE, CHORUS, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return oc::Ocean::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case TIDE: fx_.setTide(value * 0.01f); break;
      case WAVES: fx_.setWaves(pct); break;
      case MIX: fx_.setMix(pct); break;
      case DECAY: fx_.setDecay(value * 0.1f); break;
      case SIZE: fx_.setSize(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case CHORUS: fx_.setChorus(pct); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

 private:
  oc::Ocean fx_;
};
