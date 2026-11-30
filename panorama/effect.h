#pragma once
/*
 *  Panorama — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "panorama_dsp.h"

class Effect : public Processor {
 public:
  enum { WIDTH = 0U, DECAY, MIX, SIZE, PREDELAY, TONE, MOD, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return pn::Panorama::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case WIDTH: fx_.setWidth(value * 0.01f); break;
      case DECAY: fx_.setDecay(value * 0.1f); break;
      case MIX: fx_.setMix(pct); break;
      case SIZE: fx_.setSize(pct); break;
      case PREDELAY: fx_.setPredelay((float)value); break;
      case TONE: fx_.setTone((float)value); break;
      case MOD: fx_.setModulation(pct); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

 private:
  pn::Panorama fx_;
};
