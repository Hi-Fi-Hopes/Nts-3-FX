#pragma once
/*
 *  Deja Vu — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "deja_dsp.h"

class Effect : public Processor {
 public:
  enum { RECALL = 0U, AGE, MIX, DECAY, PITCH, REVERSE, TONE, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return dv::DejaVu::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case RECALL: fx_.setRecall(value * 0.01f); break;
      case AGE: fx_.setAge(value * 0.1f); break;
      case MIX: fx_.setMix(pct); break;
      case DECAY: fx_.setDecay(value * 0.1f); break;
      case PITCH: fx_.setPitch(pct); break;
      case REVERSE: fx_.setReverse(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

 private:
  dv::DejaVu fx_;
};
