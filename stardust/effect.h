#pragma once
/*
 *  Stardust — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "stardust_dsp.h"

class Effect : public Processor {
 public:
  enum { SIZE = 0U, DENSITY, MIX, MODE, SPRAY, SPACE, TONE, WIDTH, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return st::Stardust::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case SIZE: fx_.setSize((float)value); break;
      case DENSITY: fx_.setDensity(value * 0.1f); break;
      case MIX: fx_.setMix(pct); break;
      case MODE: fx_.setMode((int)value); break;
      case SPRAY: fx_.setSpray(value * 0.1f); break;
      case SPACE: fx_.setSpace(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case WIDTH: fx_.setWidth(pct); break;
      default: break;
    }
  }

  const char *getParameterStrValue(uint8_t index, int32_t value) const override final {
    static const char *kMode[] = {"CLOUD", "SCATTER", "FREEZE", "SMEAR", "REVERSE", "OCTAVES", "SHIMMER", "STRETCH"};
    if (index == MODE && value >= 0 && value < 8) return kMode[value];
    return nullptr;
  }

 private:
  st::Stardust fx_;
};
