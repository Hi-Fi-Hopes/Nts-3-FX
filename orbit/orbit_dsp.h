#pragma once
/*
 *  Orbit — the reverb's echoes are moons, circling your head.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> 8-line FDN (the room) ----------------> mix
 *                               |                         ^
 *                               +-> 1 - 3 moons ----------+
 *                                   (each a moving point source: distance
 *                                    -> delay (Doppler), level, air;
 *                                    angle -> pan) --> back into the room
 *
 *  Each moon reads the tail from a delay whose length is its distance from
 *  you, so as it swings close and away its pitch bends like a passing car,
 *  it gets louder and brighter up close and darker far away, and it pans
 *  around as it goes. The orbits are ellipses and the moons share them,
 *  evenly spaced. The Doppler bend is capped at about a semitone however
 *  fast or wide the orbit, so it stays musical.
 *
 *  Memory: kBufferFloats floats (~200 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace ob {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

class Orbit {
 public:
  static constexpr uint32_t kLineSize = 4096, kApSize = 512, kSkySize = 4096;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + kSkySize + Stability::kBufferFloats;
  static constexpr float kEcc = 0.7f;    // how egg-shaped the orbits are
  static constexpr float kMaxBend = 0.055f;   // max Doppler pitch change (~1 semitone)

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kFdnLineMs, kFdnApMs, 2711u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    sky_.init(p, kSkySize); p += kSkySize;
    stab_.init(p);
    hr_.init();
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(40.f);
    fdn_.setLowCut(30.f);
    fdn_.setModDepthMs(0.3f);
    fdn_.setModRate(0.1f, 0.04f);
    speed_.setTime(0.5f * 300.f);
    radius_.setTime(0.5f * 300.f);
    scale_.setTime(0.5f * 500.f);
    mix_.setTime(40.f);
    for (int m = 0; m < 3; ++m) { moonGain_[m].setTime(0.5f * 200.f); air_[m].setCutoff(2.f * 8000.f); }
    setSpeed(0.25f);
    speed_.snap(speed_.target());
    setRadius(0.6f);
    radius_.snap(radius_.target());
    setDecay(8.f);
    setSize(0.6f);
    scale_.snap(scale_.target());
    setMoons(3);
    for (int m = 0; m < 3; ++m) moonGain_[m].snap(moonGain_[m].target());
    setTone(7000.f);
    setMix(0.5f);
    phase_ = 0.f;
    fb_ = 0.f;
  }

  void setSpeed(float hz) { speed_.setTarget(clampf(hz, 0.01f, 3.f)); }
  void setRadius(float r) { radius_.setTarget(clampf(r, 0.f, 1.f)); }
  void setDecay(float sec) { fdn_.setDecay(sec); }
  void setSize(float s) { scale_.setTarget(expMap(s, 0.5f, 1.4f)); }
  void setMoons(int n) {
    n = n < 1 ? 1 : (n > 3 ? 3 : n);
    moons_ = n;
    for (int m = 0; m < 3; ++m) moonGain_[m].setTarget(m < n ? 1.f / fsqrt((float)n) : 0.f);
  }
  void setTone(float hz) { toneHz_ = clampf(hz, 1000.f, 10000.f); fdn_.setTone(hz, 0.5f); }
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
    fdn_.setScale(scale_.next());
    const float hz = speed_.next();
    const float rad = radius_.next();
    float tl, tr;
    fdn_.tick(0.6f * l + 0.3f * fb_, 0.6f * r - 0.3f * fb_, tl, tr);
    sky_.write(0.5f * (tl + tr));

    // Orbit radius in samples (2 - 45 ms), capped so the Doppler bend
    // (peak rate of change of the delay) stays under kMaxBend.
    const float swingMax = kMaxBend * kRate / (kTwoPi * hz * kEcc);
    const float R = minf(tailSamples(2.f + 43.f * rad), swingMax);
    phase_ += hz / kRate;
    phase_ -= (float)floorToInt(phase_);

    float mL = 0.f, mR = 0.f, back = 0.f;
    for (int m = 0; m < 3; ++m) {
      const float g = moonGain_[m].next();
      if (g < 1e-4f && m >= moons_) continue;
      const float th = kTwoPi * (phase_ + (float)m * (1.f / 3.f));   // fixed spacing: no jumps when MOONS changes
      const float c = fcos(th), s = fsin(th);
      const float dist = 1.f + kEcc * c;              // 0.3 (close) .. 1.7 (far)
      const float d = 4.f + R * dist;
      float y = sky_.readHermite(d);
      // Air: far moons are darker; level falls with distance.
      air_[m].setCutoff(2.f * toneHz_ / (dist * dist));
      y = air_[m].process(y) * g * (1.3f / (0.5f + dist));
      float gl, gr;
      panGains(s, gl, gr);
      mL += gl * y;
      mR += gr * y;
      back += y;
    }
    fb_ = 0.5f * back;
    outL = 0.55f * tl + 0.9f * mL;
    outR = 0.55f * tr + 0.9f * mR;
  }

  Fdn8 fdn_;
  DelayLine sky_;
  OnePoleLP air_[3];
  OnePoleHP inHp_[2];
  HalfRate hr_;
  Stability stab_;
  Smoother speed_, radius_, scale_, mix_, moonGain_[3];
  float phase_ = 0.f, fb_ = 0.f, toneHz_ = 7000.f;
  int moons_ = 3;
};

}  // namespace ob
