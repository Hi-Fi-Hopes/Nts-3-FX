#pragma once
/*
 *  Stasis — an infinite hold you can keep painting into.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> blur diffusers -> 8-line FDN -> mix
 *
 *  Below the top of HOLD it's a long reverb (2 - 60 s). At the top the tail
 *  never decays, but unlike a plain freeze the input keeps flowing in, so
 *  every new phrase is layered onto what's already hanging in the air.
 *  An automatic level keeper stops the layers from piling up into mush, and
 *  FADE wears older layers away a little whenever something new comes in
 *  (0 = keep everything, 100% = new playing replaces the old).
 *  WRITE = TOUCH only lets sound in while a finger is on the pad: lift it
 *  and whatever's in the air is held, untouched by new playing.
 *
 *  Memory: kBufferFloats floats (~340 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace sx {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

static const float kLineMs[8] = {47.9f, 57.1f, 66.7f, 77.3f, 89.9f, 101.3f, 113.9f, 131.7f};
static const float kApMs[8] = {2.7f, 3.3f, 4.1f, 4.9f, 5.7f, 6.5f, 7.1f, 8.3f};

class Stasis {
 public:
  static constexpr uint32_t kLineSize = 8192, kApSize = 1024, kDiffSize = 2048;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + 4 * kDiffSize + Stability::kBufferFloats;
  static constexpr float kTarget = 0.07f;   // held level the keeper aims for

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kLineMs, kApMs, 1709u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    for (int i = 0; i < 4; ++i) { diff_[i].init(p, kDiffSize); p += kDiffSize; }
    stab_.init(p);
    hr_.init();
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(45.f);
    fdn_.setScale(1.5f);
    fdn_.setLowCut(30.f);
    fdn_.setModRate(0.05f, 0.02f);
    inEnv_.set(2.f * 10.f, 2.f * 300.f);   // at tail rate
    blur_.setTime(0.5f * 120.f);
    write_.setTime(0.5f * 25.f);
    add_.setTime(0.5f * 40.f);
    mix_.setTime(40.f);
    setBlur(0.4f);
    blur_.snap(blur_.target());
    setHold(0.5f);
    setAdd(0.8f);
    add_.snap(add_.target());
    setFade(0.3f);
    setTone(6000.f);
    setWriteMode(false);
    write_.snap(1.f);
    setMix(0.55f);
    keep_ = 1.f;
    level_ = 0.f;
  }

  void setBlur(float b) {
    b = clampf(b, 0.f, 1.f);
    blur_.setTarget(b);
    fdn_.setModDepthMs(0.08f + 2.8f * b * b);
    fdn_.setApGain(0.3f + 0.4f * b);
  }
  // 0..1: 2 - 60 s; at the top (>= 0.98) the hold is infinite.
  void setHold(float h) {
    h = clampf(h, 0.f, 1.f);
    infinite_ = h >= 0.98f;
    fdn_.setFreeze(infinite_);
    fdn_.setDecay(expMap(h / 0.98f, 2.f, 60.f));
  }
  void setAdd(float a) { add_.setTarget(clampf(a, 0.f, 1.f)); }
  void setFade(float f) { fade_ = clampf(f, 0.f, 1.f); }
  void setTone(float hz) { fdn_.setTone(hz, 0.6f); toneLp_[0].setCutoff(2.f * hz); toneLp_[1].setCutoff(2.f * hz); }
  void setWriteMode(bool touchOnly) { touchOnly_ = touchOnly; updateWrite(); }
  void setTouch(bool down) { touching_ = down; updateWrite(); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }
  void setStability(float s) { stab_.setAmount(s); }

  void process(const float *in, float *out, uint32_t frames) {
    fdn_.updateGains();
    for (uint32_t i = 0; i < frames; ++i) {
      const float inL = in[2 * i], inR = in[2 * i + 1];
      float l = inHp_[0].process(inL), r = inHp_[1].process(inR);
      if (hr_.push(l, r)) {
        float oL, oR;
        tick(l, r, oL, oR);
        hr_.put(oL, oR);
      }
      float wl, wr;
      hr_.pull(wl, wr);
      stab_.process(wl, wr);
      float dry, wet;
      equalPowerGains(mix_.next(), dry, wet);
      out[2 * i] = softLimit(dry * inL + wet * wl);
      out[2 * i + 1] = softLimit(dry * inR + wet * wr);
    }
  }

 private:
  void updateWrite() { write_.setTarget(!touchOnly_ || touching_ ? 1.f : 0.f); }

  void tick(float l, float r, float &outL, float &outR) {
    const float b = blur_.next();
    const float g = add_.next() * write_.next();
    // Blur: smear what goes into the hold.
    const float gd = 0.25f + 0.45f * b;
    l = diff_[1].process(diff_[0].process(l, tailSamples(7.1f + 9.f * b), gd), tailSamples(11.3f + 17.f * b), gd);
    r = diff_[3].process(diff_[2].process(r, tailSamples(8.3f + 10.f * b), gd), tailSamples(13.1f + 19.f * b), gd);
    l *= g;
    r *= g;

    // Infinite hold: new sound wears the old away (FADE), and the keeper
    // trims the loop so layers settle at a steady level instead of piling up.
    if (infinite_) {
      const float e = inEnv_.process(0.5f * (absf(l) + absf(r)));
      // (Loop trim acts once per trip round a line, ~10 trips a second.)
      const float wear = 1.f - 0.13f * fade_ * fade_ * minf(1.f, 8.f * e);
      const float over = level_ > kTarget ? 1.f - 0.08f * (level_ / kTarget - 1.f) : 1.f;
      keep_ = clampf(wear * over, 0.85f, 1.f);
    } else {
      keep_ = 1.f;
    }
    fdn_.setLoopTrim(keep_);
    float tl, tr;
    fdn_.tick(0.6f * l, 0.6f * r, tl, tr);
    level_ += 0.0002f * (0.5f * (absf(tl) + absf(tr)) - level_);
    outL = 1.15f * toneLp_[0].process(tl);
    outR = 1.15f * toneLp_[1].process(tr);
  }

  Fdn8 fdn_;
  ModAllpass diff_[4];
  OnePoleLP toneLp_[2];
  OnePoleHP inHp_[2];
  EnvFollower inEnv_;
  HalfRate hr_;
  Stability stab_;
  Smoother blur_, write_, add_, mix_;
  float fade_ = 0.3f, keep_ = 1.f, level_ = 0.f;
  bool infinite_ = false, touchOnly_ = false, touching_ = false;
};

}  // namespace sx
