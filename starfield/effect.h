#pragma once
/*
 *  Starfield — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "starfield_dsp.h"

class Effect : public Processor {
 public:
  enum { TIME = 0U, FEEDBACK, MIX, DIFFUSE, SPREAD, TONE, MOD, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return sf::Starfield::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case TIME: fx_.setTime((float)value); break;
      case FEEDBACK: fx_.setFeedback(pct); break;
      case MIX: fx_.setMix(pct); break;
      case DIFFUSE: fx_.setDiffuse(pct); break;
      case SPREAD: fx_.setSpread(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case MOD: fx_.setModulation(pct); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

 private:
  sf::Starfield fx_;
};
