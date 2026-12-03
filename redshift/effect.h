#pragma once
/*
 *  Redshift — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "redshift_dsp.h"

class Effect : public Processor {
 public:
  enum { TIME = 0U, SHIFT, MIX, MODE, FEEDBACK, SMEAR, TONE, SPREAD, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return rd::Redshift::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case TIME: fx_.setTime((float)value); break;
      case SHIFT: fx_.setShift((float)value); break;
      case MIX: fx_.setMix(pct); break;
      case MODE: fx_.setMode((int)value); break;
      case FEEDBACK: fx_.setFeedback(pct); break;
      case SMEAR: fx_.setSpace(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case SPREAD: fx_.setSpread(pct); break;
      default: break;
    }
  }

  const char *getParameterStrValue(uint8_t index, int32_t value) const override final {
    static const char *kMode[] = {"UP", "DOWN", "SPLIT", "SPIRAL", "RING", "CLANG", "BEAT"};
    if (index == MODE && value >= 0 && value < 7) return kMode[value];
    return nullptr;
  }

 private:
  rd::Redshift fx_;
};
