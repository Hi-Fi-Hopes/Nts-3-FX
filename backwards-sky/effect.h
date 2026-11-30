#pragma once
/*
 *  Backwards Sky — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "backwards_dsp.h"

class Effect : public Processor {
 public:
  enum { LENGTH = 0U, REGEN, MIX, SIZE, TONE, SMEAR, BLEND, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return bs::BackwardsSky::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case LENGTH: fx_.setLength(value * 0.001f); break;
      case REGEN: fx_.setRegen(pct); break;
      case MIX: fx_.setMix(pct); break;
      case SIZE: fx_.setSize(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case SMEAR: fx_.setSmear(pct); break;
      case BLEND: fx_.setBlend(pct); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

 private:
  bs::BackwardsSky fx_;
};
