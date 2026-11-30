#pragma once
/*
 *  Vast Plate — an enormous, true-stereo plate.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> pre-delay -> 4 diffusers per side -> Dattorro figure-eight
 *       (left input into the left half, right into the right) -> width -> mix
 *
 *  Runs at full rate for a plate's shimmering top end. SIZE scales the whole
 *  tank (0.5x - 1.6x of Dattorro's), so the top of the range is a plate the
 *  size of a building. DECAY at its top freezes the tank.
 *
 *  Memory: kBufferFloats floats (~520 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace vp {

using namespace hfh;

class VastPlate {
 public:
  static constexpr uint32_t kPreSize = 16384;   // 341 ms
  static constexpr uint32_t kBufferFloats = PlateTank::kBufferFloats + 2 * kPreSize + Stability::kBufferFloats;

  void init(float *buffer) {
    float *p = buffer;
    tank_.init(p, 71u); p += PlateTank::kBufferFloats;
    pre_[0].init(p, kPreSize); p += kPreSize;
    pre_[1].init(p, kPreSize); p += kPreSize;
    stab_.init(p);
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(40.f);
    width_.setBassMonoHz(160.f);
    scale_.setTime(500.f);
    pre_ms_.setTime(200.f);
    mix_.setTime(40.f);
    setSize(0.6f);
    scale_.snap(scale_.target());
    setDecay(8.f);
    setTone(6500.f);
    setModulation(0.4f);
    setPredelay(20.f);
    pre_ms_.snap(20.f);
    setWidth(1.4f);
    setDiffusion(1.f);
    setMix(0.5f);
  }

  void setSize(float s) { scale_.setTarget(expMap(s, 0.5f, PlateTank::kMaxScale)); }
  void setDecay(float sec) { tank_.setFreeze(false); tank_.setDecay(sec); }
  void setFreeze(bool f) { tank_.setFreeze(f); }
  void setTone(float hz) { tank_.setDamping(hz); }
  void setModulation(float m) { tank_.setModDepthMs(0.05f + 1.45f * clampf(m, 0.f, 1.f)); }
  void setPredelay(float ms) { pre_ms_.setTarget(clampf(ms, 0.f, 300.f)); }
  void setWidth(float w) { width_.setWidth(w); }
  void setDiffusion(float d) { tank_.setDiffusion(d); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }
  void setStability(float s) { stab_.setAmount(s); }

  void process(const float *in, float *out, uint32_t frames) {
    tank_.setScale(scale_.value());
    tank_.updateGains();
    for (uint32_t i = 0; i < frames; ++i) {
      tank_.setScale(scale_.next());
      const float inL = in[2 * i], inR = in[2 * i + 1];
      pre_[0].write(inHp_[0].process(inL));
      pre_[1].write(inHp_[1].process(inR));
      const float d = msToSamples(pre_ms_.next());
      float wl, wr;
      tank_.process(pre_[0].readLinear(d), pre_[1].readLinear(d), wl, wr);
      width_.process(wl, wr);
      stab_.process(wl, wr);
      float dry, wet;
      equalPowerGains(mix_.next(), dry, wet);
      out[2 * i] = softLimit(dry * inL + wet * wl);
      out[2 * i + 1] = softLimit(dry * inR + wet * wr);
    }
  }

 private:
  PlateTank tank_;
  DelayLine pre_[2];
  OnePoleHP inHp_[2];
  Widener width_;
  Stability stab_;
  Smoother scale_, pre_ms_, mix_;
};

}  // namespace vp
