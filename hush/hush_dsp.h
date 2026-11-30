#pragma once
/*
 *  Hush — a reverb that steps aside while you play and blooms when you stop.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> diffusers -> 8-line FDN -> duck gain -> mix
 *    in -> level detector (SENS) -----------------------^
 *
 *  While notes are sounding the tail is held down by DUCK, so the playing
 *  stays clear; the moment you stop, the whole space swells up over SWELL
 *  seconds, on an S-curve, so the room breathes in the gaps. The reverb is
 *  always fed: what blooms is everything you just played.
 *
 *  Memory: kBufferFloats floats (~340 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace hu {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

class Hush {
 public:
  static constexpr uint32_t kLineSize = 8192, kApSize = 1024, kDiffSize = 1024;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + 4 * kDiffSize + Stability::kBufferFloats;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kFdnLineMs, kFdnApMs, 1201u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    for (int i = 0; i < 4; ++i) { diff_[i].init(p, kDiffSize); p += kDiffSize; }
    stab_.init(p);
    hr_.init();
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(40.f);
    fdn_.setLowCut(30.f);
    fdn_.setModDepthMs(0.6f);
    fdn_.setModRate(0.09f, 0.035f);
    det_.set(4.f, 120.f);
    scale_.setTime(0.5f * 500.f);
    mix_.setTime(40.f);
    setDuck(0.8f);
    setSwell(2.f);
    setDecay(10.f);
    setSize(0.65f);
    scale_.snap(scale_.target());
    setTone(5500.f);
    setSens(0.5f);
    setMix(0.6f);
    duck_ = 1.f;
    hold_ = 0;
  }

  void setDuck(float d) { floor_ = dbToGain(-36.f * clampf(d, 0.f, 1.f)); }
  void setSwell(float sec) { swellSec_ = clampf(sec, 0.1f, 10.f); }
  void setDecay(float sec) { fdn_.setDecay(sec); }
  void setSize(float s) { scale_.setTarget(expMap(s, 0.5f, 2.6f)); }
  void setTone(float hz) { fdn_.setTone(hz, 0.5f); }
  // SENS: how quiet a note can be and still count as playing (-24 .. -60 dB).
  void setSens(float s) { thresh_ = dbToGain(-24.f - 36.f * clampf(s, 0.f, 1.f)); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }
  void setStability(float s) { stab_.setAmount(s); }

  void process(const float *in, float *out, uint32_t frames) {
    fdn_.updateGains();
    // Detector per block: are we playing? (with a short hold so gaps
    // between notes of a phrase don't count as stopping).
    float peak = 0.f;
    for (uint32_t i = 0; i < frames; ++i) peak = maxf(peak, det_.process(0.5f * (in[2 * i] + in[2 * i + 1])));
    const uint32_t holdFrames = (uint32_t)(0.12f * kSampleRate);
    if (peak > thresh_) hold_ = holdFrames;
    else hold_ = hold_ > frames ? hold_ - frames : 0;
    const bool playing = hold_ > 0;
    // Down fast (80 ms); up along an S-curve over SWELL.
    const float t = (float)frames * kSampleTime;
    if (playing) {
      rise_ = 0.f;
      duck_ += (1.f - fexp(-t / 0.08f)) * (floor_ - duck_);
      from_ = duck_;
    } else {
      rise_ = minf(1.f, rise_ + t / swellSec_);
      const float sc = rise_ * rise_ * (3.f - 2.f * rise_);
      duck_ = lerpf(from_, 1.f, sc);
    }
    const float g0 = prevDuck_, g1 = duck_;
    prevDuck_ = duck_;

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
      const float g = lerpf(g0, g1, (float)(i + 1) / (float)frames);
      wl *= g;
      wr *= g;
      stab_.process(wl, wr);
      float dry, wet;
      equalPowerGains(mix_.next(), dry, wet);
      out[2 * i] = softLimit(dry * inL + wet * wl);
      out[2 * i + 1] = softLimit(dry * inR + wet * wr);
    }
  }

 private:
  void tick(float l, float r, float &outL, float &outR) {
    fdn_.setScale(scale_.next());
    static const float kDiffMs[4] = {3.9f, 6.1f, 4.7f, 7.7f};
    l = diff_[1].process(diff_[0].process(l, tailSamples(kDiffMs[0]), 0.7f), tailSamples(kDiffMs[1]), 0.6f);
    r = diff_[3].process(diff_[2].process(r, tailSamples(kDiffMs[2]), 0.7f), tailSamples(kDiffMs[3]), 0.6f);
    fdn_.tick(0.6f * l, 0.6f * r, outL, outR);
    outL *= 1.2f;
    outR *= 1.2f;
  }

  Fdn8 fdn_;
  ModAllpass diff_[4];
  OnePoleHP inHp_[2];
  EnvFollower det_;
  HalfRate hr_;
  Stability stab_;
  Smoother scale_, mix_;
  float floor_ = 0.1f, swellSec_ = 2.f, thresh_ = 0.01f;
  float duck_ = 1.f, prevDuck_ = 1.f, from_ = 1.f, rise_ = 1.f;
  uint32_t hold_ = 0;
};

}  // namespace hu
