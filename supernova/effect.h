#pragma once
/*
 *  Supernova — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "supernova_dsp.h"

class Effect : public Processor {
 public:
  enum { DELAY = 0U, FEEDBACK, MIX, MODE, DENSITY, MOD, TONE, WIDTH, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return sn::Supernova::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case DELAY: fx_.setDelay((float)value); break;
      case FEEDBACK: fx_.setFeedback(pct); break;
      case MIX: fx_.setMix(pct); break;
      case MODE: fx_.setMode((int)value); break;
      case DENSITY: fx_.setDensity(pct); break;
      case MOD: fx_.setModulation(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case WIDTH: fx_.setWidth(value * 0.01f); break;
      default: break;
    }
  }

  const char *getParameterStrValue(uint8_t index, int32_t value) const override final {
    static const char *kMode[] = {"NOVA", "PULSAR", "QUASAR", "COMET", "ECLIPSE", "GALAXY", "CORONA", "VOID"};
    if (index == MODE && value >= 0 && value < 8) return kMode[value];
    return nullptr;
  }

 private:
  sn::Supernova fx_;
};
