#pragma once
/*
 *  Starfield — echoes that dissolve into reverb as they travel.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> stereo delay ---------------------> mix
 *                               ^                         |
 *                               +-- diffusers, drift, ----+
 *                                   damping, ping-pong
 *
 *  Every trip around the loop passes through four allpasses per side, so
 *  the first echo is nearly clean and each one after is blurrier and wider
 *  than the last, until the repeats have melted into a starry wash. SPREAD
 *  crosses the feedback between sides (ping-pong) and offsets the right
 *  side's time, so the echoes scatter across the field. TIME glides like
 *  tape. FEEDBACK at its top holds the field forever.
 *
 *  Memory: kBufferFloats floats (~600 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace sf {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

static const float kDiffMs[2][4] = {{4.3f, 7.9f, 12.7f, 19.1f}, {5.1f, 8.7f, 13.9f, 21.7f}};

class Starfield {
 public:
  static constexpr uint32_t kDelSize = 65536, kDiffSize = 2048;
  static constexpr uint32_t kBufferFloats = 2 * kDelSize + 8 * kDiffSize + Stability::kBufferFloats;

  void init(float *buffer) {
    float *p = buffer;
    del_[0].init(p, kDelSize); p += kDelSize;
    del_[1].init(p, kDelSize); p += kDelSize;
    for (int s = 0; s < 2; ++s)
      for (int j = 0; j < 4; ++j) { diff_[s][j].init(p, kDiffSize); p += kDiffSize; }
    stab_.init(p);
    hr_.init();
    for (int s = 0; s < 2; ++s) {
      inHp_[s].setCutoff(40.f);
      lowCut_[s].setCutoff(2.f * 90.f);
      fb_[s] = 0.f;
      drift_[s] = Drift(61u + 7u * (uint32_t)s);
      drift_[s].setRate(2.f * (0.17f + 0.06f * (float)s));
      for (int j = 0; j < 4; ++j) {
        apMod_[s][j] = Drift(131u + 17u * (uint32_t)(4 * s + j));
        apMod_[s][j].setRate(2.f * (0.3f + 0.11f * (float)j));
      }
    }
    time_.setTime(0.5f * 350.f);
    fbAmt_.setTime(0.5f * 50.f);
    diffuse_.setTime(0.5f * 80.f);
    spread_.setTime(0.5f * 80.f);
    inGain_.setTime(0.5f * 40.f);
    mix_.setTime(40.f);
    setTime(420.f);
    time_.snap(time_.target());
    setFeedback(0.6f);
    setDiffuse(0.7f);
    setSpread(0.7f);
    setTone(6000.f);
    setModulation(0.4f);
    setMix(0.45f);
    inGain_.snap(1.f);
  }

  void setTime(float ms) { time_.setTarget(clampf(ms, 40.f, 1300.f)); }
  void setFeedback(float f) {
    f = clampf(f, 0.f, 1.f);
    hold_ = f >= 0.995f;
    fbAmt_.setTarget(hold_ ? 1.f : 0.97f * f);
    inGain_.setTarget(hold_ ? 0.f : 1.f);
  }
  void setDiffuse(float d) { diffuse_.setTarget(0.72f * clampf(d, 0.f, 1.f)); }
  void setSpread(float s) { spread_.setTarget(clampf(s, 0.f, 1.f)); }
  void setTone(float hz) { for (int s = 0; s < 2; ++s) damp_[s].setCutoff(2.f * clampf(hz, 600.f, 10000.f)); }
  void setModulation(float m) { modMs_ = 0.05f + 1.6f * clampf(m, 0.f, 1.f); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }
  void setStability(float s) { stab_.setAmount(s); }

  void process(const float *in, float *out, uint32_t frames) {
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
  void tick(float l, float r, float &outL, float &outR) {
    const float t = time_.next();
    const float fb = fbAmt_.next();
    const float g = diffuse_.next();
    const float sp = spread_.next();
    const float ig = inGain_.next();
    const float modS = tailSamples(modMs_);
    // The right side runs up to 25% longer, so ping-pong echoes never
    // land on the same beat twice.
    const float tm[2] = {t, t * (1.f + 0.25f * sp)};
    float y[2];
    for (int s = 0; s < 2; ++s) {
      const float d = clampf(tailSamples(tm[s]) + modS * (1.f + drift_[s].next()), 4.f, (float)kDelSize - 8.f);
      y[s] = del_[s].readHermite(d);
    }
    const float x[2] = {l * ig, r * ig};
    for (int s = 0; s < 2; ++s) {
      // Cross the feedback between sides by SPREAD (a rotation, so the
      // loop stays lossless at any setting).
      const float ca = fsqrt(1.f - sp), sb = fsqrt(sp);
      float v = s ? ca * y[1] - sb * y[0] : ca * y[0] + sb * y[1];
      for (int j = 0; j < 4; ++j) {
        const float d = tailSamples(kDiffMs[s][j]) + 0.3f * modS * (1.f + apMod_[s][j].next()) + 2.f;
        v = diff_[s][j].process(v, d, (j & 1) ? -g : g);
      }
      if (!hold_) v = lowCut_[s].process(damp_[s].process(v));
      fb_[s] = loopSafety(v * fb);
    }
    for (int s = 0; s < 2; ++s) del_[s].write(undenormal(x[s] + fb_[s]));
    outL = y[0];
    outR = y[1];
  }

  DelayLine del_[2];
  ModAllpass diff_[2][4];
  OnePoleLP damp_[2];
  OnePoleHP lowCut_[2], inHp_[2];
  Drift drift_[2], apMod_[2][4];
  HalfRate hr_;
  Stability stab_;
  Smoother time_, fbAmt_, diffuse_, spread_, inGain_, mix_;
  float fb_[2] = {};
  float modMs_ = 0.6f;
  bool hold_ = false;
};

}  // namespace sf
