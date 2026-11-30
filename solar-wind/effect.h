#pragma once
/*
 *  Solar Wind — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "wind_dsp.h"

class Effect : public Processor {
 public:
  enum { WIND = 0U, GUSTS, MIX, DECAY, SIZE, WHISTLE, TONE, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return sw::SolarWind::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case WIND: fx_.setWind(pct); break;
      case GUSTS: fx_.setGusts(pct); break;
      case MIX: fx_.setMix(pct); break;
      case DECAY: fx_.setDecay(value * 0.1f); break;
      case SIZE: fx_.setSize(pct); break;
      case WHISTLE: fx_.setWhistle(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

 private:
  sw::SolarWind fx_;
};
