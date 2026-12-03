#pragma once
/*
 *  Echo Field — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "echo_dsp.h"

class Effect : public Processor {
 public:
  enum { TIME = 0U, FEEDBACK, MIX, MODE, SPACE, TONE, MOD, SPREAD, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return ef::EchoField::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case TIME: fx_.setTime((float)value); break;
      case FEEDBACK: fx_.setFeedback(pct); break;
      case MIX: fx_.setMix(pct); break;
      case MODE: fx_.setMode((int)value); break;
      case SPACE: fx_.setSpace(pct); break;
      case TONE: fx_.setTone(pct); break;
      case MOD: fx_.setModulation(pct); break;
      case SPREAD: fx_.setSpread(pct); break;
      default: break;
    }
  }

  const char *getParameterStrValue(uint8_t index, int32_t value) const override final {
    static const char *kMode[] = {"TAPE", "BBD", "DIGITAL", "DIFFUSE", "PINGPONG", "MULTI", "DUB", "LOFI"};
    if (index == MODE && value >= 0 && value < 8) return kMode[value];
    return nullptr;
  }

 private:
  ef::EchoField fx_;
};
