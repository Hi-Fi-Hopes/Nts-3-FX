#pragma once
/*
 *  Phase Space — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "phase_dsp.h"

class Effect : public Processor {
 public:
  enum { RATE = 0U, DEPTH, MIX, MODE, FEEDBACK, DIFFUSE, SPREAD, TONE, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return ps::PhaseSpace::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case RATE: fx_.setRate(value * 0.01f); break;
      case DEPTH: fx_.setDepth(pct); break;
      case MIX: fx_.setMix(pct); break;
      case MODE: fx_.setMode((int)value); break;
      case FEEDBACK: fx_.setFeedback(pct); break;
      case DIFFUSE: fx_.setDiffuse(pct); break;
      case SPREAD: fx_.setSpread(pct); break;
      case TONE: fx_.setTone((float)value); break;
      default: break;
    }
  }

  const char *getParameterStrValue(uint8_t index, int32_t value) const override final {
    static const char *kMode[] = {"CHORUS", "ENSEMBLE", "FLANGER", "TZFLANGE", "BARBERUP", "BARBERDN", "DOUBLER", "VIBRATO", "PHASER"};
    if (index == MODE && value >= 0 && value < 9) return kMode[value];
    return nullptr;
  }

 private:
  ps::PhaseSpace fx_;
};
