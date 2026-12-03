#pragma once
/*
 *  Lucid — clean, transparent rooms through to endless space.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> pre-delay -> early reflections + 4 diffusers per side
 *       -> 8-line FDN at full rate (48 kHz) with gentle random drift
 *       -> width -> mix
 *
 *  Unlike the 24 kHz Spaces, Lucid runs at full rate for an open, airy top,
 *  and aims for smoothness over colour: dense diffusion before the loop,
 *  line lengths with no common factors, and a little independent drift on
 *  every line so no single ringing frequency builds up.
 *
 *    ROOM  STUDIO  CHAMBER  PLATE  HALL  CATHEDRAL  SPACE  FROZEN
 *
 *  FROZEN holds the space forever while new sound keeps flowing in, with a
 *  level keeper so it never piles up (DECAY sets how fast old sound gives
 *  way to new).
 *
 *  Memory: kBufferFloats floats (~900 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace lu {

using namespace hfh;

struct Mode {
  float minMs;      // shortest line at SIZE 1
  float erLevel;    // early reflections
  float erSpread;   // ER time scale (ms)
  float diff;       // input diffusion gain
  float mod;        // drift depth (ms)
  float hfRatio;    // highs ring for hfRatio x DECAY
  bool frozen;
};

static const Mode kModes[8] = {
  {6.1f, 0.55f, 9.f, 0.62f, 0.06f, 0.45f, false},    // ROOM
  {9.7f, 0.45f, 14.f, 0.66f, 0.08f, 0.5f, false},    // STUDIO
  {15.3f, 0.4f, 21.f, 0.7f, 0.1f, 0.55f, false},     // CHAMBER
  {11.9f, 0.f, 10.f, 0.75f, 0.12f, 0.8f, false},     // PLATE
  {24.7f, 0.32f, 33.f, 0.72f, 0.14f, 0.5f, false},   // HALL
  {37.1f, 0.25f, 52.f, 0.72f, 0.16f, 0.45f, false},  // CATHEDRAL
  {47.9f, 0.f, 40.f, 0.75f, 0.35f, 0.6f, false},     // SPACE
  {47.9f, 0.f, 40.f, 0.75f, 0.3f, 1.f, true},        // FROZEN
};
// Relative line lengths: no common factors, about two octaves of spread.
static const float kRel[8] = {1.f, 1.131f, 1.277f, 1.429f, 1.597f, 1.789f, 2.017f, 2.309f};
static const float kErMs[8] = {0.37f, 0.53f, 0.71f, 0.89f, 1.13f, 1.37f, 1.61f, 1.97f};   // x erSpread
static const float kErG[8] = {0.8f, -0.7f, 0.62f, -0.55f, 0.48f, -0.4f, 0.33f, -0.27f};

class Lucid {
 public:
  static constexpr uint32_t kLineSize = 16384, kPreSize = 32768, kDiffSize = 2048;
  static constexpr uint32_t kBufferFloats = 8 * kLineSize + 2 * kPreSize + 8 * kDiffSize;
  static constexpr int kNumModes = 8;
  static constexpr float kKeepTarget = 0.07f;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, 0, kSampleRate, lineMs_, nullptr, 4441u); p += Fdn8::bufferFloats(kLineSize, 0);
    pre_[0].init(p, kPreSize); p += kPreSize;
    pre_[1].init(p, kPreSize); p += kPreSize;
    for (int i = 0; i < 8; ++i) { diff_[i].init(p, kDiffSize); p += kDiffSize; }
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(30.f);
    for (int i = 0; i < 8; ++i) { dmod_[i] = Drift(77u + 13u * (uint32_t)i); dmod_[i].setRate(0.21f + 0.07f * (float)i); }
    fdn_.setLinearReads(true);
    fdn_.setModStride(4);
    fdn_.setModRate(0.13f, 0.05f);
    fader_.init(25.f, kSampleRate);
    fader_.force(0);
    width_.setBassMonoHz(120.f);
    size_.setTime(400.f);
    pre_ms_.setTime(200.f);
    mix_.setTime(40.f);
    decay_ = 2.f;
    toneHz_ = 8000.f;
    applyMode(4);
    fader_.force(4);
    setSize(0.5f);
    size_.snap(size_.target());
    setDecay(2.5f);
    setPredelay(15.f);
    pre_ms_.snap(15.f);
    setTone(8000.f);
    setLowCut(60.f);
    setWidth(1.1f);
    setMix(0.4f);
    level_ = 0.f;
  }

  void setSize(float s) { size_.setTarget(expMap(s, 0.6f, 2.f)); }
  void setDecay(float sec) { decay_ = clampf(sec, 0.2f, 60.f); configure(); }
  void setMode(int m) { fader_.request(m < 0 ? 0 : (m >= kNumModes ? kNumModes - 1 : m)); }
  void setPredelay(float ms) { pre_ms_.setTarget(clampf(ms, 0.f, 250.f)); }
  void setTone(float hz) { toneHz_ = clampf(hz, 1000.f, 18000.f); configure(); }
  void setLowCut(float hz) { fdn_.setLowCut(clampf(hz, 10.f, 600.f)); }
  void setWidth(float w) { width_.setWidth(w); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }

  void process(const float *in, float *out, uint32_t frames) {
    fdn_.setScale(size_.value());
    fdn_.updateGains();
    for (uint32_t i = 0; i < frames; ++i) {
      bool swap;
      const float fg = fader_.next(swap);
      if (swap) applyMode(fader_.mode());
      fdn_.setScale(size_.next());
      const float inL = in[2 * i], inR = in[2 * i + 1];
      const float l = inHp_[0].process(inL), r = inHp_[1].process(inR);
      pre_[0].write(l);
      pre_[1].write(r);
      const float pd = msToSamples(pre_ms_.next()) + 1.f;
      float a = pre_[0].readLinear(pd), b = pre_[1].readLinear(pd);
      // Early reflections (alternating sides, scaled with SIZE).
      float eL = 0.f, eR = 0.f;
      if (mode_->erLevel > 0.f) {
        const float es = msToSamples(mode_->erSpread) * size_.value();
        for (int j = 0; j < 8; ++j) {
          const float d = pd + es * kErMs[j];
          if (j & 1) { eL += kErG[j] * pre_[1].readLinear(d); eR += kErG[j] * pre_[0].readLinear(d * 1.043f); }
          else { eL += kErG[j] * pre_[0].readLinear(d); eR += kErG[j] * pre_[1].readLinear(d * 1.061f); }
        }
        eL *= 0.35f * mode_->erLevel;
        eR *= 0.35f * mode_->erLevel;
      }
      // Diffusion: four drifting allpasses per side.
      static const float kDiffMs[8] = {1.3f, 2.9f, 4.7f, 7.3f, 1.7f, 3.3f, 5.3f, 8.1f};
      const float g = mode_->diff;
      if ((++dcount_ & 7) == 0) for (int j = 0; j < 4; ++j) dm_[j] = 0.2f * (1.f + dmod_[j].nextBlock(8));
      for (int j = 0; j < 4; ++j) {
        const float m = dm_[j];
        a = diff_[j].process(a + (j == 1 ? 0.5f * eL : 0.f), msToSamples(kDiffMs[j] + m), g);
        b = diff_[j + 4].process(b + (j == 1 ? 0.5f * eR : 0.f), msToSamples(kDiffMs[j + 4] + m), g);
      }
      // Frozen: a level keeper trims the loop once it's louder than the target.
      if (mode_->frozen) {
        const float over = level_ > kKeepTarget ? 0.08f * (level_ / kKeepTarget - 1.f) : 0.f;
        const float wear = 1.f - clampf(0.6f / decay_, 0.f, 0.12f) * minf(1.f, 10.f * (absf(a) + absf(b)));
        fdn_.setLoopTrim(clampf(wear * (1.f - over), 0.85f, 1.f));
      }
      float tl, tr;
      fdn_.tick(0.5f * a, 0.5f * b, tl, tr);
      level_ += 0.0001f * (0.5f * (absf(tl) + absf(tr)) - level_);
      float wl = 0.75f * fg * (tl + eL), wr = 0.75f * fg * (tr + eR);
      width_.process(wl, wr);
      float dry, wet;
      equalPowerGains(mix_.next(), dry, wet);
      out[2 * i] = softLimit(dry * inL + wet * wl);
      out[2 * i + 1] = softLimit(dry * inR + wet * wr);
    }
  }

 private:
  void applyMode(int m) {
    mode_ = &kModes[m];
    for (int k = 0; k < 8; ++k) lineMs_[k] = mode_->minMs * kRel[k];
    fdn_.setModDepthMs(mode_->mod);
    fdn_.setFreeze(mode_->frozen);
    fdn_.setLoopTrim(1.f);
    configure();
  }
  void configure() {
    if (!mode_) return;
    fdn_.setDecay(decay_);
    fdn_.setTone(toneHz_, mode_->hfRatio);
  }

  Fdn8 fdn_;
  DelayLine pre_[2];
  ModAllpass diff_[8];
  Drift dmod_[8];
  OnePoleHP inHp_[2];
  ModeFader fader_;
  Widener width_;
  Smoother size_, pre_ms_, mix_;
  const Mode *mode_ = nullptr;
  float lineMs_[8] = {};
  float decay_ = 2.f, toneHz_ = 8000.f, level_ = 0.f, dm_[4] = {};
  uint32_t dcount_ = 0;
};

}  // namespace lu
