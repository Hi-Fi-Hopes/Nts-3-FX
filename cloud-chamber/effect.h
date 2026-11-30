#pragma once
/*
 *  Cloud Chamber — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "cloud_dsp.h"

class Effect : public Processor {
 public:
  enum { DENSITY = 0U, DECAY, MIX, SIZE, TONE, MOD, WIDTH, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return cc::CloudChamber::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case DENSITY: fx_.setDensity(pct); break;
      case DECAY: if (value >= 600) fx_.setFreeze(true); else { fx_.setFreeze(false); fx_.setDecay(value * 0.1f); }; break;
      case MIX: fx_.setMix(pct); break;
      case SIZE: fx_.setSize(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case MOD: fx_.setModulation(pct); break;
      case WIDTH: fx_.setWidth(value * 0.01f); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

 private:
  cc::CloudChamber fx_;
};
