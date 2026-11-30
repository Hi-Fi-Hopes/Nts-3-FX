#pragma once
/*
 *  Stasis — NTS-3 parameter glue.
 */

#include "processor.h"
#include "unit_genericfx.h"
#include "stasis_dsp.h"

class Effect : public Processor {
 public:
  enum { BLUR = 0U, HOLD, MIX, ADD, FADE, TONE, WRITE, STABILITY, NUM_PARAMS };

  uint32_t getBufferSize() const override final { return sx::Stasis::kBufferFloats; }
  void init(float *buf) override final { fx_.init(buf); }
  void process(const float *__restrict in, float *__restrict out, uint32_t frames) override final { fx_.process(in, out, frames); }

  void setParameter(uint8_t index, int32_t value) override final {
    const float pct = value * 0.001f;
    (void)pct;
    switch (index) {
      case BLUR: fx_.setBlur(pct); break;
      case HOLD: fx_.setHold(pct); break;
      case MIX: fx_.setMix(pct); break;
      case ADD: fx_.setAdd(pct); break;
      case FADE: fx_.setFade(pct); break;
      case TONE: fx_.setTone((float)value); break;
      case WRITE: fx_.setWriteMode(value != 0); break;
      case STABILITY: fx_.setStability(pct); break;
      default: break;
    }
  }

  const char *getParameterStrValue(uint8_t index, int32_t value) const override final {
    static const char *kWrite[] = {"ALWAYS", "TOUCH"};
    if (index == WRITE && value >= 0 && value < 2) return kWrite[value];
    return nullptr;
  }

  void touchEvent(uint8_t id, uint8_t phase, uint32_t x, uint32_t y) override final {
    (void)id; (void)x; (void)y;
    if (phase == k_unit_touch_phase_began) fx_.setTouch(true);
    else if (phase == k_unit_touch_phase_ended || phase == k_unit_touch_phase_cancelled) fx_.setTouch(false);
  }

 private:
  sx::Stasis fx_;
};
