#pragma once
/*
 *  Prism — a reverb split into light.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> 8-line FDN tail -> 3 bands (low / mid / high)
 *       -> each band delayed by its own amount (DISPERSE)
 *       -> each band spun round the stereo field at its own speed (REFRACT)
 *       -> recombined -> mix
 *
 *  Like white light through glass, the tail fans out by colour: the highs
 *  trail behind the lows by up to 400 ms, so every note smears into a
 *  rainbow from dark to bright, and the three bands circle your head at
 *  different speeds (the mids against the others), so the colours keep
 *  crossing over each other. REFRACT at 0 leaves the bands fanned out
 *  across the field but still.
 *
 *  Memory: kBufferFloats floats (~600 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace pr {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

class Prism {
 public:
  static constexpr uint32_t kLineSize = 8192, kApSize = 1024, kDispSize = 16384;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + 4 * kDispSize + Stability::kBufferFloats;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kFdnLineMs, kFdnApMs, 7919u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    for (int i = 0; i < 4; ++i) { disp_[i].init(p, kDispSize); p += kDispSize; }
    stab_.init(p);
    hr_.init();
    for (int s = 0; s < 2; ++s) {
      inHp_[s].setCutoff(40.f);
      lo_[s].set(2.f * 280.f, 0.7071f);
      hi_[s].set(2.f * 2600.f, 0.7071f);
    }
    fdn_.setLowCut(30.f);
    fdn_.setModRate(0.08f, 0.035f);
    refract_.setTime(0.5f * 200.f);
    disperse_.setTime(0.5f * 400.f);
    scale_.setTime(0.5f * 500.f);
    mix_.setTime(40.f);
    setRefract(0.3f);
    refract_.snap(refract_.target());
    setDisperse(120.f);
    disperse_.snap(disperse_.target());
    setDecay(10.f);
    setSize(0.6f);
    scale_.snap(scale_.target());
    setTone(7000.f);
    setModulation(0.4f);
    setMix(0.5f);
    for (int b = 0; b < 3; ++b) ang_[b] = 0.f;
  }

  void setRefract(float r) { refract_.setTarget(clampf(r, 0.f, 1.f)); }
  void setDisperse(float ms) { disperse_.setTarget(clampf(ms, 0.f, 400.f)); }
  void setDecay(float sec) { fdn_.setDecay(sec); }
  void setSize(float s) { scale_.setTarget(expMap(s, 0.5f, 2.2f)); }
  void setTone(float hz) { fdn_.setTone(hz, 0.55f); }
  void setModulation(float m) { fdn_.setModDepthMs(0.05f + 1.f * clampf(m, 0.f, 1.f)); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }
  void setStability(float s) { stab_.setAmount(s); }

  void process(const float *in, float *out, uint32_t frames) {
    fdn_.updateGains();
    // Per block: spin each band. Speeds 0 .. 0.12 / 0.3 / 0.5 Hz (mids the
    // other way), on top of a fixed fan: low left of centre, high right.
    const float rf = refract_.nextBlock(frames / 2);
    static const float kSpeed[3] = {0.12f, -0.3f, 0.5f};
    static const float kFan[3] = {-0.22f, 0.f, 0.22f};
    for (int b = 0; b < 3; ++b) {
      ang_[b] += kTwoPi * kSpeed[b] * rf * rf * 2.f * kSampleTime * (float)frames;
      if (ang_[b] > kTwoPi) ang_[b] -= kTwoPi;
      if (ang_[b] < 0.f) ang_[b] += kTwoPi;
      const float a = ang_[b] + kPi * kFan[b] * (0.4f + 0.6f * minf(1.f, 3.f * rf));
      c1_[b] = fcos(a);
      s1_[b] = fsin(a);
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
    const float ds = tailSamples(disperse_.next());
    float tl, tr;
    fdn_.tick(0.6f * l, 0.6f * r, tl, tr);
    // Split, with mid = what's left, so the bands always sum back to the tail.
    float bl[3], br[3];
    bl[0] = lo_[0].process(tl, Svf::kLowPass);
    br[0] = lo_[1].process(tr, Svf::kLowPass);
    bl[2] = hi_[0].process(tl, Svf::kHighPass);
    br[2] = hi_[1].process(tr, Svf::kHighPass);
    bl[1] = tl - bl[0] - bl[2];
    br[1] = tr - br[0] - br[2];
    // Dispersion: mids lag by half, highs by all of DISPERSE.
    disp_[0].write(bl[1]); disp_[1].write(br[1]);
    disp_[2].write(bl[2]); disp_[3].write(br[2]);
    if (ds > 1.f) {
      bl[1] = disp_[0].readLinear(0.5f * ds); br[1] = disp_[1].readLinear(0.5f * ds);
      bl[2] = disp_[2].readLinear(ds); br[2] = disp_[3].readLinear(ds);
    }
    outL = outR = 0.f;
    for (int b = 0; b < 3; ++b) {
      float x = bl[b], y = br[b];
      rotateLR(x, y, c1_[b], s1_[b]);
      outL += x;
      outR += y;
    }
    outL *= 0.8f;
    outR *= 0.8f;
  }

  Fdn8 fdn_;
  DelayLine disp_[4];
  Svf lo_[2], hi_[2];
  OnePoleHP inHp_[2];
  HalfRate hr_;
  Stability stab_;
  Smoother refract_, disperse_, scale_, mix_;
  float ang_[3] = {}, c1_[3] = {1.f, 1.f, 1.f}, s1_[3] = {};
};

}  // namespace pr
