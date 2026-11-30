#pragma once
/*
 *  Respire — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "respire_dsp.h"

class Effect : public Processor {
 public:
  enum { LUNGS = 0U, BREATH, MIX, DECAY, SIZE, INHALE, EXHALE, TONE, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return rs::Respire::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case LUNGS: fx_.setLungs(pct); break;
      case BREATH: fx_.setBreath(value * 0.01f); break;
      case MIX: fx_.setMix(pct); break;
      case DECAY: fx_.setDecay(value * 0.1f); break;
      case SIZE: fx_.setSize(pct); break;
      case INHALE: fx_.setInhale((float)value); break;
      case EXHALE: fx_.setExhale(value * 0.1f); break;
      case TONE: fx_.setTone((float)value); break;
      default: break;
    }
  }

 private:
  rs::Respire fx_;
};
