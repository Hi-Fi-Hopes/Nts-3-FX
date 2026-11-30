#pragma once
/*
 *  Panorama — the widest hall: a space that wraps all the way around you.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> pre-delay -> side reflections (hard left /
 *       hard right) + diffusers -> 8-line FDN, left and right kept apart
 *       -> decorrelated taps -> width (mid/side, mono bass) + Haas -> mix
 *
 *  Left input only ever enters the even lines and right the odd ones, and
 *  each ear listens to a different set of lines with different signs, so
 *  the two sides of the tail share almost nothing: it sounds as wide as
 *  the headphones. WIDTH goes from mono (0%) through natural (100%) to
 *  past the speakers (200%, with up to 14 ms of Haas delay on one side);
 *  the bass stays centred at every setting.
 *
 *  Memory: kBufferFloats floats (~430 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace pn {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

static const float kLineMs[8] = {37.3f, 43.1f, 53.9f, 59.3f, 71.7f, 79.1f, 97.3f, 107.9f};
static const float kApMs[8] = {2.1f, 2.7f, 3.3f, 3.9f, 4.7f, 5.3f, 6.1f, 6.9f};
static const float kSideMs[4] = {11.3f, 23.9f, 37.1f, 52.7f};

class Panorama {
 public:
  static constexpr uint32_t kLineSize = 8192, kApSize = 1024, kPreSize = 16384, kDiffSize = 1024, kHaasSize = 1024;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + 2 * kPreSize + 4 * kDiffSize + kHaasSize +
                                            Stability::kBufferFloats;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kLineMs, kApMs, 3301u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    pre_[0].init(p, kPreSize); p += kPreSize;
    pre_[1].init(p, kPreSize); p += kPreSize;
    for (int i = 0; i < 4; ++i) { diff_[i].init(p, kDiffSize); p += kDiffSize; }
    haas_.init(p, kHaasSize); p += kHaasSize;
    stab_.init(p);
    hr_.init();
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(40.f);
    fdn_.setLowCut(30.f);
    fdn_.setModRate(0.08f, 0.037f);
    width_.setBassMonoHz(2.f * 180.f);
    scale_.setTime(0.5f * 500.f);
    pre_ms_.setTime(0.5f * 200.f);
    widthS_.setTime(0.5f * 60.f);
    mix_.setTime(40.f);
    setWidth(1.5f);
    widthS_.snap(widthS_.target());
    setDecay(9.f);
    setSize(0.6f);
    scale_.snap(scale_.target());
    setPredelay(30.f);
    pre_ms_.snap(30.f);
    setTone(6000.f);
    setModulation(0.45f);
    setMix(0.5f);
  }

  void setWidth(float w) { widthS_.setTarget(clampf(w, 0.f, 2.f)); }
  void setDecay(float sec) { fdn_.setDecay(sec); }
  void setSize(float s) { scale_.setTarget(expMap(s, 0.5f, 2.4f)); }
  void setPredelay(float ms) { pre_ms_.setTarget(clampf(ms, 0.f, 250.f)); }
  void setTone(float hz) { fdn_.setTone(hz, 0.5f); }
  void setModulation(float m) { fdn_.setModDepthMs(0.05f + 1.1f * clampf(m, 0.f, 1.f)); }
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
  void tick(float l, float r, float &outL, float &outR) {
    const float sc = scale_.next();
    fdn_.setScale(sc);
    const float w = widthS_.next();
    pre_[0].write(l);
    pre_[1].write(r);
    const float pre = tailSamples(pre_ms_.next());
    const float ss = 0.6f + 0.4f * sc;
    // Side reflections: what each ear hears off its own wall, hard-panned.
    float sL = 0.f, sR = 0.f;
    for (int j = 0; j < 4; ++j) {
      const float g = 0.5f - 0.09f * (float)j;
      sL += g * pre_[0].readLinear(pre + tailSamples(kSideMs[j] * ss));
      sR += g * pre_[1].readLinear(pre + tailSamples(kSideMs[j] * ss * 1.087f));
    }
    float a = 0.5f * pre_[0].readLinear(pre) + 0.4f * sL;
    float b = 0.5f * pre_[1].readLinear(pre) + 0.4f * sR;
    a = diff_[1].process(diff_[0].process(a, tailSamples(4.3f), 0.7f), tailSamples(7.1f), 0.62f);
    b = diff_[3].process(diff_[2].process(b, tailSamples(4.9f), 0.7f), tailSamples(7.9f), 0.62f);
    float tl, tr;
    fdn_.tick(0.6f * a, 0.6f * b, tl, tr);
    // Decorrelated ears: each listens to its own set of lines.
    tl = 0.45f * (fdn_.tap(0) - fdn_.tap(3) + fdn_.tap(4) - fdn_.tap(7)) + 0.25f * sL;
    tr = 0.45f * (fdn_.tap(1) - fdn_.tap(2) + fdn_.tap(5) - fdn_.tap(6)) + 0.25f * sR;
    // Past 100%: a little Haas delay on the right pushes the image wider.
    haas_.write(tr);
    const float hd = tailSamples(14.f * clampf(w - 1.f, 0.f, 1.f)) + 1.f;
    tr = haas_.readLinear(hd);
    width_.setWidth(w);
    width_.process(tl, tr);
    outL = 1.15f * tl;
    outR = 1.15f * tr;
  }

  Fdn8 fdn_;
  DelayLine pre_[2], haas_;
  ModAllpass diff_[4];
  OnePoleHP inHp_[2];
  HalfRate hr_;
  Widener width_;
  Stability stab_;
  Smoother scale_, pre_ms_, widthS_, mix_;
};

}  // namespace pn
