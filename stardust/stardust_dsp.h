#pragma once
/*
 *  Stardust — granular space: the input scattered into clouds of grains,
 *  then into a hall.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> 5.4 s memory -> up to 12 grains
 *       (position, length, pitch, direction, pan per MODE)
 *       -> hall (SPACE) -> mix
 *
 *    CLOUD    dense, overlapping grains: a soft, wide haze
 *    SCATTER  sparse short grains thrown across the field, some backwards
 *    FREEZE   recording stops; the grains keep playing what was captured
 *    SMEAR    long, slow, slightly detuned grains: a stretched wash
 *    REVERSE  every grain plays backwards
 *    OCTAVES  grains an octave down, at pitch, or an octave up
 *    SHIMMER  grains at pitch, up a fifth and up an octave, into the hall
 *    STRETCH  the read point crawls through the memory at a tenth of real
 *             time: whatever you play is slowed into a long, frozen pad
 *
 *  SIZE (grain length) and DENSITY (grains per second) are on the pad.
 *  SPRAY sets how far back in time grains can reach.
 *
 *  Memory: kBufferFloats floats (~700 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace st {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

enum ModeId { kCloud, kScatter, kFreeze, kSmear, kReverse, kOctaves, kShimmer, kStretch };

class Stardust {
 public:
  static constexpr uint32_t kMemSize = 131072, kHallLine = 8192, kHallAp = 1024;
  static constexpr uint32_t kBufferFloats = kMemSize + 8 * (kHallLine + kHallAp);
  static constexpr int kNumModes = 8, kGrains = 12;

  void init(float *buffer) {
    float *p = buffer;
    mem_.init(p, kMemSize); p += kMemSize;
    hall_.init(p, kHallLine, kHallAp, kRate, kFdnLineMs, kFdnApMs, 8117u);
    hr_.init();
    for (int s = 0; s < 2; ++s) inHp_[s].setCutoff(40.f);
    for (int g = 0; g < kGrains; ++g) grain_[g].active = false;
    hall_.setScale(1.5f);
    hall_.setLowCut(40.f);
    hall_.setModDepthMs(0.6f);
    hall_.setModRate(0.07f, 0.03f);
    fader_.init(30.f, kRate);
    fader_.force(0);
    space_.setTime(0.5f * 60.f);
    mix_.setTime(40.f);
    modeId_ = 0;
    written_ = 0;
    countdown_ = 0.f;
    stretchPos_ = 0.f;
    setSize(160.f);
    setDensity(14.f);
    setSpray(1.2f);
    setSpace(0.5f);
    setTone(7000.f);
    setWidth(0.8f);
    setMix(0.5f);
  }

  void setSize(float ms) { sizeMs_ = clampf(ms, 15.f, 1000.f); }
  void setDensity(float perSec) { density_ = clampf(perSec, 0.5f, 60.f); }
  void setMode(int m) { fader_.request(m < 0 ? 0 : (m >= kNumModes ? kNumModes - 1 : m)); }
  void setSpray(float sec) { spray_ = clampf(sec, 0.f, 4.f); }
  void setSpace(float s) { s = clampf(s, 0.f, 1.f); space_.setTarget(s); hall_.setDecay(2.f + 14.f * s); }
  void setTone(float hz) { hz = clampf(hz, 1000.f, 10000.f); for (int s = 0; s < 2; ++s) tone_[s].setCutoff(2.f * hz); }
  void setWidth(float w) { width_ = clampf(w, 0.f, 1.f); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }

  void process(const float *in, float *out, uint32_t frames) {
    hall_.updateGains();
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
  struct Grain {
    bool active;
    float pos, rate, len, t, gl, gr, offR;
  };

  void spawn() {
    int gi = -1;
    for (int g = 0; g < kGrains; ++g) if (!grain_[g].active) { gi = g; break; }
    if (gi < 0) return;
    const float have = (float)written_ - 2.f;
    if (have < tailSamples(60.f)) return;
    Grain &g = grain_[gi];
    float len = tailSamples(sizeMs_);
    if (modeId_ == kSmear) len *= 3.f;
    if (modeId_ == kScatter) len *= 0.5f;
    float rate = 1.f;
    const float pick = rng_.unipolar();
    switch (modeId_) {
      case kOctaves: rate = pick < 0.33f ? 0.5f : (pick < 0.66f ? 1.f : 2.f); break;
      case kShimmer: rate = pick < 0.4f ? 1.f : (pick < 0.7f ? 1.4983f : 2.f); break;
      case kSmear: rate = 1.f + 0.006f * rng_.bipolar(); break;
      default: break;
    }
    bool rev = modeId_ == kReverse || (modeId_ == kScatter && pick < 0.3f);
    // Start point: how far back. Forward grains must not overtake the
    // write head: start at least (rate - 1) x length behind it.
    const float signedRate = rev ? -rate : rate;
    const float minBack = maxf(tailSamples(20.f), (signedRate - 1.f) * len + tailSamples(20.f));
    float back;
    if (modeId_ == kStretch) {
      back = (float)mem_.writeIndex() - stretchPos_;
      while (back < 0.f) back += (float)kMemSize;
      back += tailSamples(30.f) * rng_.unipolar();
    } else {
      back = minBack + spray_ * kRate * rng_.unipolar();
    }
    // Backwards grains read older material: the oldest read must be
    // something already recorded. And whatever the direction, the grain must
    // finish before the write head comes round and overwrites it.
    const float older = (rev ? rate * len : 0.f) + tailSamples(20.f);   // + the right side's offset
    if (back + older > have) back = have - older;
    const float lag = maxf(0.f, (1.f - signedRate) * len);
    if (back + lag > (float)kMemSize - 64.f) back = (float)kMemSize - 64.f - lag;
    if (back < minBack) return;
    g.pos = (float)mem_.writeIndex() - back;
    g.rate = signedRate;
    g.len = len;
    g.t = 0.f;
    panGains(width_ * rng_.bipolar(), g.gl, g.gr);
    // The right side reads a few ms earlier: each grain is a little
    // different in each ear, which is what makes the cloud wide.
    g.offR = tailSamples(2.f + 16.f * rng_.unipolar()) * width_;
    g.active = true;
  }

  void tick(float l, float r, float &outL, float &outR) {
    bool swap;
    const float fg = fader_.next(swap);
    if (swap) {
      modeId_ = fader_.mode();
      stretchPos_ = (float)mem_.writeIndex() - tailSamples(500.f);
    }
    const float sp = space_.next();
    // Record (frozen in FREEZE).
    if (modeId_ != kFreeze || written_ < (uint32_t)(2.f * kRate)) {
      mem_.write(0.5f * (l + r));
      if (written_ < kMemSize) ++written_;
    }
    // Stretch read point: a tenth of real time; jump forward if it falls
    // more than 4.5 s behind.
    if (modeId_ == kStretch) {
      stretchPos_ += 0.1f;
      float behind = (float)mem_.writeIndex() - stretchPos_;
      while (behind < 0.f) behind += (float)kMemSize;
      if (behind > 4.5f * kRate) stretchPos_ = (float)mem_.writeIndex() - 0.5f * kRate;
    }
    // Scheduler: DENSITY grains a second, jittered.
    countdown_ -= 1.f;
    if (countdown_ <= 0.f) {
      const float dens = modeId_ == kScatter ? 0.35f * density_ : density_;
      countdown_ = kRate / dens * (0.5f + rng_.unipolar());
      spawn();
    }
    float gl = 0.f, gr = 0.f;
    for (int k = 0; k < kGrains; ++k) {
      Grain &g = grain_[k];
      if (!g.active) continue;
      const float w = windowHann(g.t / g.len);
      gl += g.gl * w * mem_.readAbsLinear(g.pos);
      gr += g.gr * w * mem_.readAbsLinear(g.pos - g.offR);
      g.pos += g.rate;
      g.t += 1.f;
      if (g.t >= g.len) g.active = false;
    }
    // Overlap compensation: roughly constant level from sparse to dense.
    const float ov = density_ * sizeMs_ * 0.001f * (modeId_ == kSmear ? 3.f : 1.f);
    const float norm = 1.f / fsqrt(maxf(1.f, ov));
    gl = tone_[0].process(gl * norm);
    gr = tone_[1].process(gr * norm);
    const float send = modeId_ == kShimmer ? minf(1.f, sp + 0.3f) : sp;
    float hl, hr;
    hall_.tick(0.5f * send * gl, 0.5f * send * gr, hl, hr);
    outL = fg * (1.3f * (1.f - 0.4f * send) * gl + 1.2f * send * hl);
    outR = fg * (1.3f * (1.f - 0.4f * send) * gr + 1.2f * send * hr);
  }

  DelayLine mem_;
  Fdn8 hall_;
  Grain grain_[kGrains];
  OnePoleHP inHp_[2];
  OnePoleLP tone_[2];
  HalfRate hr_;
  ModeFader fader_;
  Smoother space_, mix_;
  Rng rng_{0x57A2Du};
  float sizeMs_ = 160.f, density_ = 14.f, spray_ = 1.2f, width_ = 0.8f;
  float countdown_ = 0.f, stretchPos_ = 0.f;
  uint32_t written_ = 0;
  int modeId_ = 0;
};

}  // namespace st
