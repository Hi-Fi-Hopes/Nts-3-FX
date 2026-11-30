#pragma once
/*
 *  Ocean — a reverb that rolls like the sea.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> diffusers -> 8-line FDN with deep, slow chorus
 *       -> tide: the whole tail sways across the stereo field, swells and
 *          brightens at each crest -> mix
 *
 *  The tide is a slow wave (TIDE sets its period, 2.5 - 50 s) with a little
 *  random swell riding on it, so no two waves are the same. WAVES sets how
 *  far the tail sways, how much it swells, and how much brighter the crests
 *  get. At 0 it's a deep, chorused hall that doesn't move.
 *
 *  Memory: kBufferFloats floats (~340 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace oc {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

class Ocean {
 public:
  static constexpr uint32_t kLineSize = 8192, kApSize = 1024, kDiffSize = 1024;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + 4 * kDiffSize + Stability::kBufferFloats;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kFdnLineMs, kFdnApMs, 811u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    for (int i = 0; i < 4; ++i) { diff_[i].init(p, kDiffSize); p += kDiffSize; }
    stab_.init(p);
    hr_.init();
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(40.f);
    fdn_.setLowCut(30.f);
    fdn_.setModRate(0.06f, 0.025f);
    swell_ = Drift(4242u);
    swell_.setRate(0.07f);
    scale_.setTime(600.f);
    waves_.setTime(80.f);
    mix_.setTime(40.f);
    setTide(0.08f);
    setWaves(0.5f);
    waves_.snap(waves_.target());
    setDecay(12.f);
    setSize(0.6f);
    scale_.snap(scale_.target());
    setTone(5000.f);
    setChorus(0.5f);
    setMix(0.5f);
  }

  void setTide(float hz) { tideHz_ = clampf(hz, 0.01f, 1.f); }
  void setWaves(float w) { waves_.setTarget(clampf(w, 0.f, 1.f)); }
  void setDecay(float sec) { fdn_.setDecay(sec); }
  void setSize(float s) { scale_.setTarget(expMap(s, 0.5f, 2.2f)); }
  void setTone(float hz) { toneHz_ = clampf(hz, 800.f, 10000.f); }
  void setChorus(float c) { fdn_.setModDepthMs(0.2f + 4.3f * clampf(c, 0.f, 1.f)); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }
  void setStability(float s) { stab_.setAmount(s); }

  void process(const float *in, float *out, uint32_t frames) {
    // Block-rate tide: sway angle, swell gain, crest brightness.
    const float w = waves_.nextBlock(frames);
    const float ph = tidePh_;
    tidePh_ += tideHz_ * kSampleTime * (float)frames;
    tidePh_ -= (float)floorToInt(tidePh_);
    const float wave = sinTurns(ph) + 0.35f * swell_.nextBlock(frames);
    const float crest = sinTurns(ph - 0.25f + 1.f);   // a quarter behind the sway
    const float ang = 0.42f * kPi * w * wave;
    const float c = fcos(ang), s = fsin(ang);
    const float g = 1.f + 0.3f * w * crest;
    fdn_.setTone(toneHz_ * fexp2(0.8f * w * crest), 0.5f);
    fdn_.setScale(scale_.nextBlock(frames) * (1.f + 0.008f * w * wave));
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
      // Ramp the sway across the block so it never steps.
      const float t = (float)(i + 1) / (float)frames;
      const float cc = lerpf(prevC_, c, t), ss = lerpf(prevS_, s, t), gg = lerpf(prevG_, g, t);
      rotateLR(wl, wr, cc, ss);
      wl *= gg;
      wr *= gg;
      stab_.process(wl, wr);
      float dry, wet;
      equalPowerGains(mix_.next(), dry, wet);
      out[2 * i] = softLimit(dry * inL + wet * wl);
      out[2 * i + 1] = softLimit(dry * inR + wet * wr);
    }
    prevC_ = c; prevS_ = s; prevG_ = g;
  }

 private:
  void tick(float l, float r, float &outL, float &outR) {
    static const float kDiffMs[4] = {4.1f, 6.7f, 5.3f, 8.3f};
    l = diff_[1].process(diff_[0].process(l, tailSamples(kDiffMs[0]), 0.68f), tailSamples(kDiffMs[1]), 0.62f);
    r = diff_[3].process(diff_[2].process(r, tailSamples(kDiffMs[2]), 0.68f), tailSamples(kDiffMs[3]), 0.62f);
    fdn_.tick(0.6f * l, 0.6f * r, outL, outR);
    outL *= 1.1f;
    outR *= 1.1f;
  }

  Fdn8 fdn_;
  ModAllpass diff_[4];
  OnePoleHP inHp_[2];
  HalfRate hr_;
  Stability stab_;
  Drift swell_;
  Smoother scale_, waves_, mix_;
  float tideHz_ = 0.08f, tidePh_ = 0.f, toneHz_ = 5000.f, prevC_ = 1.f, prevS_ = 0.f, prevG_ = 1.f;
};

}  // namespace oc
