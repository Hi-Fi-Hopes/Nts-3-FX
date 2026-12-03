#pragma once
/*
 *  Redshift — echoes that slide in frequency every time they repeat.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> stereo delay -------------------------> mix
 *                              ^                        |
 *                              +-- frequency shifter <--+  (per MODE)
 *                                  band-pass, smear, feedback
 *
 *  A frequency shifter moves every partial by the same number of Hz (not a
 *  pitch shift), so each repeat drifts further from harmony: chords turn
 *  glassy, then bell-like, then into spiralling metal. SHIFT is on the pad.
 *
 *    UP       each repeat rises
 *    DOWN     each repeat falls (red-shift)
 *    SPLIT    left rises, right falls
 *    SPIRAL   rising, smeared and band-limited: an endless upward swirl
 *    RING     ring-modulated repeats: both directions at once, clangy
 *    CLANG    rising, through a short metallic resonator
 *    BEAT     a tiny shift (SHIFT / 100): slow phasing, swirling repeats
 *
 *  Memory: kBufferFloats floats (~600 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace rd {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

enum ModeId { kUp, kDown, kSplit, kSpiral, kRing, kClang, kBeat };

class Redshift {
 public:
  static constexpr uint32_t kDelSize = 65536, kSmearSize = 1024, kCombSize = 512;
  static constexpr uint32_t kBufferFloats = 2 * kDelSize + 4 * kSmearSize + 2 * kCombSize;
  static constexpr int kNumModes = 7;

  void init(float *buffer) {
    float *p = buffer;
    del_[0].init(p, kDelSize); p += kDelSize;
    del_[1].init(p, kDelSize); p += kDelSize;
    for (int i = 0; i < 4; ++i) { smear_[i].init(p, kSmearSize); p += kSmearSize; }
    comb_[0].init(p, kCombSize); p += kCombSize;
    comb_[1].init(p, kCombSize); p += kCombSize;
    hr_.init();
    for (int s = 0; s < 2; ++s) { inHp_[s].setCutoff(40.f); hp_[s].setCutoff(2.f * 70.f); fb_[s] = 0.f; }
    fader_.init(20.f, kRate);
    fader_.force(0);
    time_.setTime(0.5f * 300.f);
    fbS_.setTime(0.5f * 40.f);
    shift_.setTime(0.5f * 60.f);
    space_.setTime(0.5f * 60.f);
    mix_.setTime(40.f);
    ringPh_ = 0.f;
    modeId_ = 0;
    setTime(330.f);
    time_.snap(time_.target());
    setShift(40.f);
    shift_.snap(shift_.target());
    setFeedback(0.6f);
    setSpace(0.3f);
    setTone(7000.f);
    setSpread(0.4f);
    setMix(0.45f);
  }

  void setTime(float ms) { time_.setTarget(clampf(ms, 20.f, 1500.f)); }
  void setShift(float hz) { shift_.setTarget(clampf(hz, 0.f, 800.f)); }
  void setMode(int m) { fader_.request(m < 0 ? 0 : (m >= kNumModes ? kNumModes - 1 : m)); }
  void setFeedback(float f) { fbS_.setTarget(0.97f * clampf(f, 0.f, 1.f)); }
  void setSpace(float s) { space_.setTarget(clampf(s, 0.f, 1.f)); }
  void setTone(float hz) { hz = clampf(hz, 1000.f, 10000.f); for (int s = 0; s < 2; ++s) lp_[s].setCutoff(2.f * hz); }
  void setSpread(float s) { spread_ = clampf(s, 0.f, 1.f); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }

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
      float dry, wet;
      equalPowerGains(mix_.next(), dry, wet);
      out[2 * i] = softLimit(dry * inL + wet * wl);
      out[2 * i + 1] = softLimit(dry * inR + wet * wr);
    }
  }

 private:
  void tick(float l, float r, float &outL, float &outR) {
    bool swap;
    const float fg = fader_.next(swap);
    if (swap) {
      modeId_ = fader_.mode();
      // Spiral keeps a narrow band so the climb fades out at the top.
      for (int s = 0; s < 2; ++s) hp_[s].setCutoff(2.f * (modeId_ == kSpiral ? 220.f : 70.f));
    }
    const float t = tailSamples(time_.next());
    const float fb = fbS_.next();
    const float sp = space_.next();
    float hz = shift_.next();
    if (modeId_ == kBeat) hz *= 0.01f;
    for (int s = 0; s < 2; ++s) shifter_[s].setShift(hz, kRate);
    ringPh_ += hz / kRate;
    ringPh_ -= (float)floorToInt(ringPh_);

    float y[2];
    const float maxD = (float)kDelSize - 8.f;
    y[0] = del_[0].readHermite(clampf(t, 4.f, maxD));
    y[1] = del_[1].readHermite(clampf(t * (1.f + 0.11f * spread_), 4.f, maxD));

    for (int s = 0; s < 2; ++s) {
      float v = y[s], down;
      float up = shifter_[s].process(v, down);
      switch (modeId_) {
        case kUp: case kSpiral: case kBeat: v = up; break;
        case kDown: v = down; break;
        case kSplit: v = s ? down : up; break;
        case kRing: v = v * fcos(kTwoPi * ringPh_ + (s ? 0.7f : 0.f)); break;
        case kClang:
        default: {
          v = up;
          const float cd = tailSamples(s ? 4.7f : 3.9f);
          const float c = comb_[s].readLinear(cd);
          comb_[s].write(undenormal(v + 0.72f * c));
          v = 0.5f * (v + c);
          break;
        }
      }
      // Smear: more with SPACE (and always some in SPIRAL).
      const float g = maxf(modeId_ == kSpiral ? 0.55f : 0.f, 0.65f * sp);
      if (g > 0.01f) {
        v = smear_[2 * s + 1].process(smear_[2 * s].process(v, tailSamples(s ? 8.3f : 6.9f), g),
                                      tailSamples(s ? 19.3f : 16.1f), g);
      }
      v = lp_[s].process(hp_[s].process(v));
      fb_[s] = loopSafety(v * fb);
    }
    // Feedback crosses a little between sides with SPREAD.
    const float x = 0.3f * spread_;
    del_[0].write(undenormal(l + (1.f - x) * fb_[0] + x * fb_[1]));
    del_[1].write(undenormal(r + (1.f - x) * fb_[1] + x * fb_[0]));
    outL = fg * 1.05f * y[0];
    outR = fg * 1.05f * y[1];
  }

  DelayLine del_[2], comb_[2];
  ModAllpass smear_[4];
  FreqShifter shifter_[2];
  OnePoleHP inHp_[2], hp_[2];
  OnePoleLP lp_[2];
  HalfRate hr_;
  ModeFader fader_;
  Smoother time_, fbS_, shift_, space_, mix_;
  float fb_[2] = {};
  float ringPh_ = 0.f, spread_ = 0.4f;
  int modeId_ = 0;
};

}  // namespace rd
