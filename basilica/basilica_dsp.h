#pragma once
/*
 *  Basilica — a vast stone nave.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> pre-delay line -> 12 early reflections per side
 *       (the arches) -> diffusers -> 8-line FDN with long lines -> mix
 *
 *  The early reflections are slow and audible, like sound coming back off
 *  pillars and vaults; the tail behind them is long, dark and heavy at the
 *  bottom. SIZE scales both the reflection pattern and the hall.
 *
 *  Memory: kBufferFloats floats (~500 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace bas {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

static const float kLineMs[8] = {53.1f, 61.7f, 71.3f, 83.9f, 97.1f, 109.3f, 127.9f, 149.1f};
static const float kApMs[8] = {3.1f, 3.7f, 4.9f, 5.3f, 6.1f, 7.3f, 8.3f, 9.7f};
// Reflection times (ms at size 1), gains, and which input side each reads.
static const float kErMs[12] = {17.f, 29.f, 43.f, 61.f, 79.f, 101.f, 127.f, 151.f, 181.f, 211.f, 247.f, 283.f};
static const float kErGain[12] = {0.62f, 0.55f, 0.6f, 0.48f, 0.5f, 0.42f, 0.4f, 0.33f, 0.3f, 0.25f, 0.21f, 0.17f};

class Basilica {
 public:
  static constexpr uint32_t kLineSize = 8192, kApSize = 1024, kErSize = 16384, kDiffSize = 1024;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + 2 * kErSize + 4 * kDiffSize + Stability::kBufferFloats;
  static constexpr float kScaleMin = 0.6f, kScaleMax = 2.1f;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kLineMs, kApMs, 501u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    er_[0].init(p, kErSize); p += kErSize;
    er_[1].init(p, kErSize); p += kErSize;
    for (int i = 0; i < 4; ++i) { diff_[i].init(p, kDiffSize); p += kDiffSize; }
    stab_.init(p);
    hr_.init(9000.f, 9500.f);
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(35.f);
    fdn_.setLowCut(30.f);
    fdn_.setModRate(0.07f, 0.03f);
    scale_.setTime(0.5f * 700.f);
    pre_.setTime(0.5f * 200.f);
    mix_.setTime(40.f);
    setSize(0.7f);
    scale_.snap(scale_.target());
    setDecay(14.f);
    setTone(3500.f);
    setModulation(0.35f);
    setPredelay(60.f);
    pre_.snap(60.f);
    setEchoes(0.6f);
    setMix(0.5f);
  }

  void setSize(float s) { scale_.setTarget(expMap(s, kScaleMin, kScaleMax)); }
  void setDecay(float sec) { fdn_.setDecay(sec); }
  void setTone(float hz) { fdn_.setTone(hz, 0.35f); erLp_[0].setCutoff(2.f * hz * 1.4f); erLp_[1].setCutoff(2.f * hz * 1.4f); }
  void setModulation(float m) { fdn_.setModDepthMs(0.05f + 0.9f * clampf(m, 0.f, 1.f)); }
  void setPredelay(float ms) { pre_.setTarget(clampf(ms, 0.f, 250.f)); }
  void setEchoes(float e) { echoes_ = clampf(e, 0.f, 1.f); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }
  void setStability(float s) { stab_.setAmount(s); }

  void process(const float *in, float *out, uint32_t frames) {
    fdn_.setScale(scale_.value());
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
  void tick(float l, float r, float &outL, float &outR) {
    const float sc = scale_.next();
    fdn_.setScale(sc);
    er_[0].write(l);
    er_[1].write(r);
    const float pre = tailSamples(pre_.next());
    // Arches: reflections alternate sides and cross over, so each ear hears
    // a different pattern. Their spacing grows with SIZE.
    const float es = 0.55f + 0.45f * (sc - kScaleMin) / (kScaleMax - kScaleMin);
    float eL = 0.f, eR = 0.f;
    for (int j = 0; j < 12; ++j) {
      const float d = pre + tailSamples(kErMs[j] * es);
      const float g = kErGain[j];
      if (j & 1) { eL += g * er_[1].readLinear(d * 1.031f); eR -= g * er_[0].readLinear(d); }
      else { eL += g * er_[0].readLinear(d); eR += g * er_[1].readLinear(d * 1.047f); }
    }
    eL = erLp_[0].process(eL * 0.5f);
    eR = erLp_[1].process(eR * 0.5f);

    // The nave hears the arches and the direct sound, smeared.
    float a = 0.35f * er_[0].readLinear(pre + tailSamples(9.f)) + 0.5f * eL;
    float b = 0.35f * er_[1].readLinear(pre + tailSamples(11.f)) + 0.5f * eR;
    static const float kDiffMs[4] = {5.3f, 8.9f, 6.1f, 10.7f};
    a = diff_[1].process(diff_[0].process(a, tailSamples(kDiffMs[0]), 0.7f), tailSamples(kDiffMs[1]), 0.65f);
    b = diff_[3].process(diff_[2].process(b, tailSamples(kDiffMs[2]), 0.7f), tailSamples(kDiffMs[3]), 0.65f);
    float tl, tr;
    fdn_.tick(0.55f * a, 0.55f * b, tl, tr);
    outL = 1.15f * tl + 0.8f * echoes_ * eL;
    outR = 1.15f * tr + 0.8f * echoes_ * eR;
  }

  Fdn8 fdn_;
  DelayLine er_[2];
  ModAllpass diff_[4];
  OnePoleLP erLp_[2];
  OnePoleHP inHp_[2];
  HalfRate hr_;
  Stability stab_;
  Smoother scale_, pre_, mix_;
  float echoes_ = 0.6f;
};

}  // namespace bas
