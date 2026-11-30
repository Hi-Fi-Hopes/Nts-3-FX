#pragma once
/*
 *  Mobius — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "mobius_dsp.h"

class Effect : public Processor {
 public:
  enum { SPIRAL = 0U, REGEN, MIX, DECAY, SIZE, TONE, MOD, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return mb::Mobius::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case SPIRAL: fx_.setSpiral((value - 120) * 0.1f); break;
      case REGEN: fx_.setRegen(pct); break;
      case MIX: fx_.setMix(pct); break;
      case DECAY: fx_.setDecay(value * 0.1f); break;
      case SIZE: fx_.setSize(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case MOD: fx_.setModulation(pct); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

  const char *getParameterStrValue(uint8_t index, int32_t value) const override final {
    if (index == SPIRAL) {
      // -12.0 .. +12.0 semitones, e.g. "+7.0st"
      static char buf[8];
      const int v = (int)value - 120;
      const int a = v < 0 ? -v : v;
      int k = 0;
      buf[k++] = v < 0 ? '-' : (v > 0 ? '+' : ' ');
      if (a >= 100) buf[k++] = (char)('0' + a / 100);
      buf[k++] = (char)('0' + (a / 10) % 10);
      buf[k++] = '.';
      buf[k++] = (char)('0' + a % 10);
      buf[k++] = 's';
      buf[k++] = 't';
      buf[k] = 0;
      return buf;
    }
    return nullptr;
  }

 private:
  mb::Mobius fx_;
};
