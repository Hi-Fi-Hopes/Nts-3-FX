#pragma once
/*
 *  Vast Plate — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "plate_dsp.h"

class Effect : public Processor {
 public:
  enum { SIZE = 0U, DECAY, MIX, TONE, MOD, PREDELAY, WIDTH, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return vp::VastPlate::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case SIZE: fx_.setSize(pct); break;
      case DECAY: if (value >= 600) fx_.setFreeze(true); else fx_.setDecay(value * 0.1f); break;
      case MIX: fx_.setMix(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case MOD: fx_.setModulation(pct); break;
      case PREDELAY: fx_.setPredelay((float)value); break;
      case WIDTH: fx_.setWidth(value * 0.01f); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

 private:
  vp::VastPlate fx_;
};
