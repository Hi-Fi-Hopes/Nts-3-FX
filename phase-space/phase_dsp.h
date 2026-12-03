#pragma once
/*
 *  Phase Space — modulation that smears into space.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> modulator (per MODE) -> feedback -> tone
 *       -> DIFFUSE: 4 allpasses per side, from dry motion to a moving haze
 *       -> mix
 *
 *    CHORUS    two voices per side, sides in quadrature
 *    ENSEMBLE  three voices per side, 120 degrees apart, plus shimmer
 *    FLANGER   classic swept comb, FEEDBACK for the jet
 *    TZFLANGE  through-zero: the sweep passes through the dry signal and
 *              the notch cancels completely at the crossing
 *    BARBERUP  endless flange: the notches rise forever
 *    BARBERDN  ...and fall forever
 *    DOUBLER   two slowly wandering voices, panned wide: a second take
 *    VIBRATO   pure pitch wobble (turn MIX up)
 *    PHASER    six allpass stages, with feedback
 *
 *  RATE and DEPTH are on the pad. SPREAD offsets the right side's sweep up
 *  to half a cycle for width. Runs at full rate.
 *
 *  Memory: kBufferFloats floats (~70 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace ps {

using namespace hfh;

enum ModeId { kChorus, kEnsemble, kFlanger, kTzFlange, kBarberUp, kBarberDown, kDoubler, kVibrato, kPhaser };

class PhaseSpace {
 public:
  static constexpr uint32_t kDelSize = 4096, kDiffSize = 2048;
  static constexpr uint32_t kBufferFloats = 2 * kDelSize + 8 * kDiffSize;
  static constexpr int kNumModes = 9;

  void init(float *buffer) {
    float *p = buffer;
    del_[0].init(p, kDelSize); p += kDelSize;
    del_[1].init(p, kDelSize); p += kDelSize;
    for (int i = 0; i < 8; ++i) { diff_[i].init(p, kDiffSize); p += kDiffSize; }
    for (int s = 0; s < 2; ++s) {
      inHp_[s].setCutoff(25.f);
      fb_[s] = 0.f;
      wander_[s][0] = Drift(500u + 7u * (uint32_t)s);
      wander_[s][1] = Drift(900u + 11u * (uint32_t)s);
      for (int k = 0; k < 6; ++k) apz_[s][k] = 0.f;
    }
    for (int i = 0; i < 8; ++i) { dmod_[i] = Drift(1300u + 17u * (uint32_t)i); dmod_[i].setRate(0.3f + 0.09f * (float)i); }
    fader_.init(20.f, kSampleRate);
    fader_.force(0);
    rate_.setTime(80.f);
    depth_.setTime(60.f);
    fbS_.setTime(40.f);
    diffS_.setTime(80.f);
    mix_.setTime(40.f);
    phase_ = 0.f;
    shimmer_ = 0.f;
    modeId_ = 0;
    setRate(0.4f);
    rate_.snap(rate_.target());
    setDepth(0.5f);
    depth_.snap(depth_.target());
    setFeedback(0.f);
    setDiffuse(0.3f);
    diffS_.snap(diffS_.target());
    setSpread(0.5f);
    setTone(12000.f);
    setMix(0.5f);
  }

  void setRate(float hz) { rate_.setTarget(clampf(hz, 0.01f, 12.f)); }
  void setDepth(float d) { depth_.setTarget(clampf(d, 0.f, 1.f)); }
  void setMode(int m) { fader_.request(m < 0 ? 0 : (m >= kNumModes ? kNumModes - 1 : m)); }
  void setFeedback(float f) { fbS_.setTarget(0.92f * clampf(f, 0.f, 1.f)); }
  void setDiffuse(float d) { diffS_.setTarget(0.7f * clampf(d, 0.f, 1.f)); }
  void setSpread(float s) { spread_ = 0.5f * clampf(s, 0.f, 1.f); }
  void setTone(float hz) { for (int s = 0; s < 2; ++s) tone_[s].setCutoff(clampf(hz, 1000.f, 20000.f)); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }

  void process(const float *in, float *out, uint32_t frames) {
    for (uint32_t i = 0; i < frames; ++i) {
      bool swap;
      const float fg = fader_.next(swap);
      if (swap) { modeId_ = fader_.mode(); fb_[0] = fb_[1] = 0.f; }
      const float hz = rate_.next();
      const float dep = depth_.next();
      const float fb = fbS_.next();
      const float dg = diffS_.next();
      phase_ += hz * kSampleTime;
      phase_ -= (float)floorToInt(phase_);
      shimmer_ += 6.3f * kSampleTime;
      shimmer_ -= (float)floorToInt(shimmer_);

      const float x[2] = {inHp_[0].process(in[2 * i]), inHp_[1].process(in[2 * i + 1])};
      float y[2];
      for (int s = 0; s < 2; ++s) {
        const float ph = phase_ + (s ? spread_ : 0.f);
        y[s] = voice(s, x[s], ph, dep, fb);
      }
      // Diffuse into space.
      if (dg > 0.01f) {
        static const float kDiffMs[8] = {3.1f, 5.9f, 9.7f, 14.3f, 3.7f, 6.7f, 10.9f, 15.7f};
        for (int j = 0; j < 4; ++j) {
          const float m0 = 0.15f * (1.f + dmod_[j].next());
          const float m1 = 0.15f * (1.f + dmod_[j + 4].next());
          y[0] = diff_[j].process(y[0], msToSamples(kDiffMs[j] + m0), dg);
          y[1] = diff_[j + 4].process(y[1], msToSamples(kDiffMs[j + 4] + m1), dg);
        }
      }
      float wl = fg * tone_[0].process(y[0]), wr = fg * tone_[1].process(y[1]);
      float dry, wet;
      equalPowerGains(mix_.next(), dry, wet);
      out[2 * i] = softLimit(dry * in[2 * i] + wet * wl);
      out[2 * i + 1] = softLimit(dry * in[2 * i + 1] + wet * wr);
    }
  }

 private:
  // One side's modulator. ph = LFO phase in turns.
  float voice(int s, float x, float ph, float dep, float fb) {
    DelayLine &d = del_[s];
    switch (modeId_) {
      case kChorus: {
        d.write(x);
        const float base = msToSamples(11.f), amt = msToSamples(1.f + 5.f * dep);
        const float a = d.readHermite(base + amt * (1.f + sinTurns(ph)));
        const float b = d.readHermite(base * 1.37f + amt * (1.f + sinTurns(ph + 0.5f)));
        return 0.6f * (a + b);
      }
      case kEnsemble: {
        d.write(x);
        const float base = msToSamples(7.f), amt = msToSamples(0.5f + 3.5f * dep);
        const float sh = msToSamples(0.18f) * dep * sinTurns(shimmer_ + 0.33f * (float)s);
        float acc = 0.f;
        for (int v = 0; v < 3; ++v) acc += d.readHermite(base + amt * (1.f + sinTurns(ph + (float)v / 3.f)) + sh);
        return 0.45f * acc;
      }
      case kFlanger: {
        const float dl = msToSamples(0.3f) + msToSamples(0.2f + 6.f * dep) * 0.5f * (1.f + sinTurns(ph));
        const float yv = d.readHermite(dl);
        d.write(undenormal(x + fb * fb_[s]));
        fb_[s] = loopSafety(yv);
        return 0.7f * (x + yv);
      }
      case kTzFlange: {
        // Dry is delayed by D0; the swept copy moves 0..2*D0 around it.
        const float d0 = msToSamples(0.4f + 3.6f * dep);
        d.write(undenormal(x + 0.7f * fb * fb_[s]));
        const float ref = d.readHermite(d0 + 1.f);
        const float sw = d.readHermite(1.f + d0 * (1.f + sinTurns(ph)));
        fb_[s] = loopSafety(sw);
        return 0.7f * (ref - sw);
      }
      case kBarberUp:
      case kBarberDown: {
        // Four staggered sweeps, each faded in and out, all moving the same
        // way: the comb seems to move forever. Delay falling = notches rise.
        d.write(undenormal(x + 0.8f * fb * fb_[s]));
        const float span = msToSamples(0.5f + 7.5f * dep);
        float acc = 0.f;
        for (int v = 0; v < 4; ++v) {
          float p = ph + 0.25f * (float)v;
          p -= (float)floorToInt(p);
          const float pos = (modeId_ == kBarberUp) ? 1.f - p : p;
          acc += windowHann(p) * d.readHermite(2.f + span * pos);
        }
        const float yv = 0.5f * acc;   // Hann windows a quarter apart sum to 2
        fb_[s] = loopSafety(yv);
        return 0.7f * (x + yv);
      }
      case kDoubler: {
        d.write(x);
        wander_[s][0].setRate(0.07f + 0.3f * dep);
        wander_[s][1].setRate(0.11f + 0.4f * dep);
        const float a = d.readHermite(msToSamples(14.f + 6.f * dep * (1.f + wander_[s][0].next())));
        const float b = d.readHermite(msToSamples(23.f + 8.f * dep * (1.f + wander_[s][1].next())));
        return s ? 0.75f * b + 0.25f * a : 0.75f * a + 0.25f * b;
      }
      case kVibrato: {
        d.write(x);
        return d.readHermite(2.f + msToSamples(0.2f + 4.f * dep) * (1.f + sinTurns(ph)));
      }
      case kPhaser:
      default: {
        // Sweep 6 first-order allpasses between ~150 Hz and ~4 kHz.
        const float f = 150.f * fexp2((0.5f + 4.2f * dep) * 0.5f * (1.f + sinTurns(ph)));
        const float t = ftan(kPi * clampf(f, 20.f, 18000.f) * kSampleTime);
        const float a = (t - 1.f) / (t + 1.f);
        float v = x + fb * fb_[s];
        for (int k = 0; k < 6; ++k) {
          const float yk = a * v + apz_[s][k];
          apz_[s][k] = undenormal(v - a * yk);
          v = yk;
        }
        fb_[s] = loopSafety(v);
        return 0.7f * (x + v);
      }
    }
  }

  DelayLine del_[2];
  ModAllpass diff_[8];
  Drift dmod_[8], wander_[2][2];
  OnePoleHP inHp_[2];
  OnePoleLP tone_[2];
  ModeFader fader_;
  Smoother rate_, depth_, fbS_, diffS_, mix_;
  float fb_[2] = {}, apz_[2][6] = {};
  float phase_ = 0.f, shimmer_ = 0.f, spread_ = 0.25f;
  int modeId_ = 0;
};

}  // namespace ps
