#pragma once
/*
 *  Lucid — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "lucid_dsp.h"

class Effect : public Processor {
 public:
  enum { SIZE = 0U, DECAY, MIX, MODE, PREDELAY, TONE, LOWCUT, WIDTH, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return lu::Lucid::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case SIZE: fx_.setSize(pct); break;
      case DECAY: fx_.setDecay(value * 0.1f); break;
      case MIX: fx_.setMix(pct); break;
      case MODE: fx_.setMode((int)value); break;
      case PREDELAY: fx_.setPredelay((float)value); break;
      case TONE: fx_.setTone((float)value); break;
      case LOWCUT: fx_.setLowCut((float)value); break;
      case WIDTH: fx_.setWidth(value * 0.01f); break;
      default: break;
    }
  }

  const char *getParameterStrValue(uint8_t index, int32_t value) const override final {
    static const char *kMode[] = {"ROOM", "STUDIO", "CHAMBER", "PLATE", "HALL", "CATHEDRAL", "SPACE", "FROZEN"};
    if (index == MODE && value >= 0 && value < 8) return kMode[value];
    return nullptr;
  }

 private:
  lu::Lucid fx_;
};
