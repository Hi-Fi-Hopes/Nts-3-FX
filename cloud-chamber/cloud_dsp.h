#pragma once
/*
 *  Cloud Chamber — reverb with no echoes at all, only mist.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> two chains of six long, slowly drifting
 *       allpasses in a figure-eight -> width -> mix
 *
 *  Almost the whole loop is allpass diffusion, so the sound smears straight
 *  into a dense wash with no discrete repeats (the long-allpass idea behind
 *  "cloud" reverbs). DENSITY sets how hard each allpass smears: low is airy
 *  and grainy, high is thick fog. DECAY at its top freezes the cloud.
 *
 *  Memory: kBufferFloats floats (~240 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace cc {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

static const float kApMs[2][6] = {{13.7f, 21.1f, 29.3f, 37.9f, 47.3f, 59.9f}, {15.1f, 23.3f, 31.1f, 41.7f, 51.1f, 63.7f}};
static const float kDelMs[2] = {19.3f, 23.9f};

class CloudChamber {
 public:
  static constexpr uint32_t kApSize = 4096, kDelSize = 2048;
  static constexpr uint32_t kBufferFloats = 12 * kApSize + 2 * kDelSize + Stability::kBufferFloats;
  static constexpr float kScaleMin = 0.6f, kScaleMax = 2.4f;

  void init(float *buffer) {
    float *p = buffer;
    for (int s = 0; s < 2; ++s)
      for (int j = 0; j < 6; ++j) { ap_[s][j].init(p, kApSize); p += kApSize; }
    for (int s = 0; s < 2; ++s) { del_[s].init(p, kDelSize); p += kDelSize; }
    stab_.init(p);
    hr_.init();
    for (int s = 0; s < 2; ++s) {
      inHp_[s].setCutoff(40.f);
      lowCut_[s].setCutoff(2.f * 25.f);
      fb_[s] = 0.f;
      for (int j = 0; j < 6; ++j) {
        mod_[s][j] = Drift(97u + 31u * (uint32_t)(6 * s + j));
        mod_[s][j].setRate(2.f * (0.05f + 0.023f * (float)(j + 3 * s)));
      }
    }
    width_.setBassMonoHz(140.f);
    scale_.setTime(0.5f * 900.f);
    density_.setTime(0.5f * 150.f);
    inGain_.setTime(0.5f * 40.f);
    mix_.setTime(40.f);
    setSize(0.5f);
    scale_.snap(scale_.target());
    setDensity(0.6f);
    density_.snap(density_.target());
    setDecay(10.f);
    setTone(5000.f);
    setModulation(0.5f);
    setWidth(1.3f);
    setMix(0.5f);
    inGain_.snap(1.f);
  }

  void setSize(float s) { scale_.setTarget(expMap(s, kScaleMin, kScaleMax)); }
  void setDensity(float d) { density_.setTarget(lerpf(0.38f, 0.76f, clampf(d, 0.f, 1.f))); }
  void setDecay(float sec) { rt60_ = clampf(sec, 0.5f, 120.f); }
  void setFreeze(bool f) { freeze_ = f; inGain_.setTarget(f ? 0.f : 1.f); }
  void setTone(float hz) { for (int s = 0; s < 2; ++s) damp_[s].setCutoff(2.f * clampf(hz, 500.f, 10000.f)); }
  void setModulation(float m) { modMs_ = 0.1f + 3.4f * clampf(m, 0.f, 1.f); }
  void setWidth(float w) { width_.setWidth(w); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }
  void setStability(float s) { stab_.setAmount(s); }

  void process(const float *in, float *out, uint32_t frames) {
    // Loop gain per half of the figure-eight, from the current size.
    const float sc = scale_.value();
    for (int s = 0; s < 2; ++s) {
      float ms = kDelMs[s];
      for (int j = 0; j < 6; ++j) ms += kApMs[s][j];
      g_[s] = freeze_ ? 1.f : fexp2(-9.9657843f * ms * sc * 0.001f / rt60_);
    }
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
      width_.process(wl, wr);
      stab_.process(wl, wr);
      float dry, wet;
      equalPowerGains(mix_.next(), dry, wet);
      out[2 * i] = softLimit(dry * inL + wet * wl);
      out[2 * i + 1] = softLimit(dry * inR + wet * wr);
    }
  }

 private:
  void tick(float l, float r, float &outL, float &outR) {
    const float sc = scale_.next();
    const float g = density_.next();
    const float ig = inGain_.next();
    const float modS = tailSamples(modMs_);
    const float x[2] = {l * ig, r * ig};
    float taps[2][3];
    for (int s = 0; s < 2; ++s) {
      float v = 0.6f * x[s] + fb_[1 - s];
      for (int j = 0; j < 6; ++j) {
        const float d = tailSamples(kApMs[s][j] * sc) + modS * (1.f + mod_[s][j].next()) + 2.f;
        v = ap_[s][j].process(v, d, (j & 1) ? -g : g);
        if (j & 1) taps[s][j >> 1] = v;
      }
      del_[s].write(undenormal(v));
      float w = del_[s].readLinear(tailSamples(kDelMs[s] * sc));
      if (!freeze_) w = lowCut_[s].process(damp_[s].process(w));
      fb_[s] = loopSafety(w * g_[s]);
    }
    // Each ear listens mostly to its own chain.
    outL = 0.55f * (taps[0][0] + taps[0][2] - 0.5f * taps[1][1]);
    outR = 0.55f * (taps[1][0] + taps[1][2] - 0.5f * taps[0][1]);
  }

  ModAllpass ap_[2][6];
  DelayLine del_[2];
  OnePoleLP damp_[2];
  OnePoleHP lowCut_[2], inHp_[2];
  Drift mod_[2][6];
  HalfRate hr_;
  Widener width_;
  Stability stab_;
  Smoother scale_, density_, inGain_, mix_;
  float fb_[2] = {}, g_[2] = {};
  float rt60_ = 10.f, modMs_ = 1.f;
  bool freeze_ = false;
};

}  // namespace cc
