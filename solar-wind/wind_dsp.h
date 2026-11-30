#pragma once
/*
 *  Solar Wind — the reverb tail turns into wind.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> 8-line FDN tail --------------------+--> mix
 *                               |                                |
 *                               +-> 8 band followers             |
 *                                     | (the tail's spectrum)    |
 *    noise L/R -> 8 band-passes x 2 --+-> wind, gusting, swirling-+
 *
 *  Eight filters listen to the tail and measure how much of it is in each
 *  band; matching filters shape two noise sources to that spectrum, so the
 *  tail is re-drawn as moving air with the same colour and the same chord
 *  shape. Each band gusts on its own and drifts across the stereo field.
 *  WHISTLE narrows the bands: low is breath and hiss, high whistles the
 *  notes like wind across bottles. WIND crossfades from the tail to the
 *  wind; GUSTS sets how hard and fast it blows.
 *
 *  Memory: kBufferFloats floats (~340 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace sw {

using namespace hfh;

constexpr float kRate = 24000.f;
constexpr int kBands = 8;
static const float kBandHz[kBands] = {160.f, 300.f, 560.f, 1000.f, 1800.f, 3200.f, 5600.f, 9000.f};

class SolarWind {
 public:
  static constexpr uint32_t kLineSize = 8192, kApSize = 1024;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + Stability::kBufferFloats;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kFdnLineMs, kFdnApMs, 4801u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    stab_.init(p);
    hr_.init();
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(40.f);
    fdn_.setLowCut(30.f);
    fdn_.setModDepthMs(0.4f);
    fdn_.setModRate(0.08f, 0.03f);
    for (int b = 0; b < kBands; ++b) {
      // Followers run at tail rate: times doubled into 48 kHz terms.
      env_[b].set(2.f * 0.5f * 15.f, 2.f * 0.5f * 180.f);
      gust_[b] = Drift(911u + 101u * (uint32_t)b);
      pan_[b] = Drift(5003u + 77u * (uint32_t)b);
      pan_[b].setRate(2.f * (0.05f + 0.013f * (float)b));
      gain_[b] = 0.f;
    }
    wind_.setTime(0.5f * 60.f);
    scale_.setTime(0.5f * 500.f);
    mix_.setTime(40.f);
    setWind(0.6f);
    wind_.snap(wind_.target());
    setGusts(0.5f);
    setDecay(10.f);
    setSize(0.6f);
    scale_.snap(scale_.target());
    setWhistle(0.3f);
    setTone(7000.f);
    setMix(0.5f);
  }

  void setWind(float w) { wind_.setTarget(clampf(w, 0.f, 1.f)); }
  void setGusts(float g) {
    gusts_ = clampf(g, 0.f, 1.f);
    for (int b = 0; b < kBands; ++b) gust_[b].setRate(2.f * (0.08f + 1.2f * gusts_ * gusts_) * (1.f + 0.15f * (float)b));
  }
  void setDecay(float sec) { fdn_.setDecay(sec); }
  void setSize(float s) { scale_.setTarget(expMap(s, 0.5f, 2.2f)); }
  void setWhistle(float w) {
    q_ = expMap(clampf(w, 0.f, 1.f), 1.2f, 40.f);
    for (int b = 0; b < kBands; ++b) {
      // Analysis stays broad and steady; the noise bands narrow with WHISTLE.
      ana_[b].set(2.f * kBandHz[b], 1.4f);
      for (int s = 0; s < 2; ++s) syn_[s][b].set(2.f * kBandHz[b] * (s ? 1.006f : 0.994f), q_);
    }
  }
  void setTone(float hz) { fdn_.setTone(hz, 0.5f); toneHz_ = clampf(hz, 1000.f, 10000.f); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }
  void setStability(float s) { stab_.setAmount(s); }

  void process(const float *in, float *out, uint32_t frames) {
    fdn_.updateGains();
    // Per block: each band's level = what the tail has there x its gust,
    // normalised so white noise through the band comes out at that level.
    for (int b = 0; b < kBands; ++b) {
      const float gst = gust_[b].nextBlock(frames);
      const float g = 1.f + gusts_ * gst;
      const float bright = kBandHz[b] > toneHz_ ? toneHz_ / kBandHz[b] : 1.f;
      gain_[b] = env_[b].value() * maxf(0.f, g) * bright * fsqrt(q_ * 12000.f / kBandHz[b]) * 1.1f;
      panGains(0.85f * pan_[b].nextBlock(frames), pl_[b], pr_[b]);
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
    float tl, tr;
    fdn_.tick(0.6f * l, 0.6f * r, tl, tr);
    const float mono = 0.5f * (tl + tr);
    const float nL = rng_.bipolar(), nR = rng_.bipolar();
    float wL = 0.f, wR = 0.f;
    for (int b = 0; b < kBands; ++b) {
      ana_[b].tick(mono);
      env_[b].process(ana_[b].bp * (1.f / 1.4f));
      syn_[0][b].tick(nL);
      syn_[1][b].tick(nR);
      // Glide the block-rate gains so gusts never step.
      gs_[b] += 0.01f * (gain_[b] - gs_[b]);
      sl_[b] += 0.01f * (pl_[b] - sl_[b]);
      sr_[b] += 0.01f * (pr_[b] - sr_[b]);
      const float k = gs_[b] / q_;   // bp peak gain is q; normalise to unity
      wL += k * sl_[b] * syn_[0][b].bp;
      wR += k * sr_[b] * syn_[1][b].bp;
    }
    const float w = wind_.next();
    float dt, ww;
    equalPowerGains(w, dt, ww);
    outL = 1.15f * (dt * tl + ww * wL);
    outR = 1.15f * (dt * tr + ww * wR);
  }

  Fdn8 fdn_;
  Svf ana_[kBands], syn_[2][kBands];
  EnvFollower env_[kBands];
  Drift gust_[kBands], pan_[kBands];
  Rng rng_{0x5EEDu};
  OnePoleHP inHp_[2];
  HalfRate hr_;
  Stability stab_;
  Smoother wind_, mix_, scale_;
  float gain_[kBands] = {}, pl_[kBands] = {}, pr_[kBands] = {}, gs_[kBands] = {}, sl_[kBands] = {}, sr_[kBands] = {};
  float gusts_ = 0.5f, q_ = 3.f, toneHz_ = 7000.f;
};

}  // namespace sw
