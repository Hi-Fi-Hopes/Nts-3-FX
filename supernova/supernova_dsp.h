#pragma once
/*
 *  Supernova — eight delay-network spaces in one unit.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> input diffusion -> 8-line feedback delay
 *       network whose lines are all set by DELAY (10 ms - 1 s), with
 *       allpass smearing inside the loop (DENSITY) -> width -> mix
 *
 *  Short DELAY is a reverb, long DELAY is echoes; DENSITY decides how fast
 *  echoes melt into a cloud, FEEDBACK how long it all lasts (the top holds
 *  it forever). Each MODE is a different network shape:
 *
 *    NOVA     spread lines: echoes that bloom into a wash
 *    PULSAR   lines on rhythmic ratios: pulsing, discrete echoes
 *    QUASAR   maximum smear: an instant cloud, no echoes at all
 *    COMET    near-equal lines: slapback that spreads and trails
 *    ECLIPSE  dark and slow: heavy damping, drifting
 *    GALAXY   long lines, deep slow modulation: vast and seasick
 *    CORONA   bright, fast shimmer-like modulation
 *    VOID     dense, dark, near-endless
 *
 *  Memory: kBufferFloats floats (~1.2 MB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace sn {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

struct Mode {
  float ratio[8];      // line length / DELAY
  float apRatio;       // in-loop allpass length / DELAY
  float apGain;        // smear at DENSITY 100%
  float inDiff;        // input diffusion at DENSITY 100%
  float mod;           // modulation depth scale
  float modRate;       // Hz
  float dark;          // damping: multiplies TONE
};

static const Mode kModes[8] = {
  {{0.503f, 0.571f, 0.643f, 0.701f, 0.769f, 0.839f, 0.911f, 1.f}, 0.031f, 0.62f, 0.7f, 0.5f, 0.11f, 1.f},
  {{1.f, 0.5f, 0.751f, 0.25f, 0.997f, 0.503f, 0.748f, 0.376f}, 0.006f, 0.25f, 0.1f, 0.25f, 0.09f, 1.f},
  {{0.317f, 0.419f, 0.523f, 0.613f, 0.709f, 0.811f, 0.907f, 1.f}, 0.061f, 0.74f, 1.f, 0.6f, 0.13f, 0.9f},
  {{1.f, 0.983f, 0.967f, 1.013f, 0.951f, 1.029f, 0.937f, 0.991f}, 0.012f, 0.45f, 0.2f, 0.4f, 0.17f, 1.f},
  {{0.587f, 0.643f, 0.719f, 0.773f, 0.829f, 0.887f, 0.941f, 1.f}, 0.041f, 0.66f, 0.8f, 0.7f, 0.05f, 0.4f},
  {{0.701f, 0.743f, 0.787f, 0.829f, 0.871f, 0.913f, 0.959f, 1.f}, 0.037f, 0.65f, 0.6f, 1.f, 0.04f, 0.8f},
  {{0.467f, 0.541f, 0.613f, 0.683f, 0.761f, 0.829f, 0.907f, 1.f}, 0.029f, 0.6f, 0.6f, 0.8f, 0.6f, 1.6f},
  {{0.809f, 0.839f, 0.863f, 0.887f, 0.919f, 0.941f, 0.971f, 1.f}, 0.053f, 0.72f, 1.f, 0.5f, 0.06f, 0.5f},
};

class Supernova {
 public:
  static constexpr uint32_t kLineSize = 32768, kApSize = 2048, kDiffSize = 1024;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + 4 * kDiffSize + Stability::kBufferFloats;
  static constexpr int kNumModes = 8;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, lineMs_, apMs_, 6211u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    for (int i = 0; i < 4; ++i) { diff_[i].init(p, kDiffSize); p += kDiffSize; }
    stab_.init(p);
    hr_.init();
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(40.f);
    fdn_.setLowCut(35.f);
    fader_.init(25.f, kRate);
    fader_.force(0);
    width_.setBassMonoHz(150.f);
    delay_.setTime(0.5f * 400.f);
    inGain_.setTime(0.5f * 40.f);
    mix_.setTime(40.f);
    density_ = 0.6f;
    modAmt_ = 0.5f;
    toneHz_ = 6000.f;
    applyMode(0);
    setDelay(180.f);
    delay_.snap(delay_.target());
    setFeedback(0.6f);
    setWidth(1.3f);
    setMix(0.5f);
    inGain_.snap(1.f);
  }

  void setDelay(float ms) { delay_.setTarget(clampf(ms, 10.f, 1000.f)); }
  void setFeedback(float f) {
    f = clampf(f, 0.f, 1.f);
    const bool hold = f >= 0.99f;
    fdn_.setFreeze(hold);
    lastFb_ = 0.985f * f;
    fdn_.setFeedbackGain(lastFb_, hfKeep_);
    inGain_.setTarget(hold ? 0.f : 1.f);
  }
  void setMode(int m) { fader_.request(m < 0 ? 0 : (m >= kNumModes ? kNumModes - 1 : m)); }
  void setDensity(float d) { density_ = clampf(d, 0.f, 1.f); configure(); }
  void setModulation(float m) { modAmt_ = clampf(m, 0.f, 1.f); configure(); }
  void setTone(float hz) { toneHz_ = clampf(hz, 500.f, 10000.f); configure(); }
  void setWidth(float w) { width_.setWidth(w); }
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
      width_.process(wl, wr);
      stab_.process(wl, wr);
      float dry, wet;
      equalPowerGains(mix_.next(), dry, wet);
      out[2 * i] = softLimit(dry * inL + wet * wl);
      out[2 * i + 1] = softLimit(dry * inR + wet * wr);
    }
  }

 private:
  void applyMode(int m) {
    mode_ = &kModes[m];
    for (int k = 0; k < 8; ++k) { lineMs_[k] = mode_->ratio[k]; apMs_[k] = mode_->apRatio * (0.8f + 0.06f * (float)k); }
    configure();
  }

  void configure() {
    if (!mode_) return;
    fdn_.setApGain(mode_->apGain * (0.3f + 0.7f * density_));
    fdn_.setModDepthMs(0.05f + 2.2f * mode_->mod * modAmt_);
    fdn_.setModRate(mode_->modRate, 0.3f * mode_->modRate / 8.f);
    // Damping as a gentle per-trip loss above TONE (fixed-feedback mode).
    fdn_.setTone(toneHz_ * mode_->dark, 0.5f);
    hfKeep_ = clampf(0.55f + 0.4f * mode_->dark, 0.3f, 0.95f);
    fdn_.setFeedbackGain(lastFb_, hfKeep_);
    diffG_ = mode_->inDiff * density_ * 0.72f;
  }

  void tick(float l, float r, float &outL, float &outR) {
    bool swap;
    const float fg = fader_.next(swap);
    if (swap) applyMode(fader_.mode());
    fdn_.setScale(delay_.next());
    const float ig = inGain_.next();
    l *= ig;
    r *= ig;
    if (diffG_ > 0.01f) {
      l = diff_[1].process(diff_[0].process(l, tailSamples(5.3f), diffG_), tailSamples(11.9f), diffG_);
      r = diff_[3].process(diff_[2].process(r, tailSamples(6.7f), diffG_), tailSamples(13.1f), diffG_);
    }
    float tl, tr;
    fdn_.tick(0.6f * l, 0.6f * r, tl, tr);
    outL = 1.1f * fg * tl;
    outR = 1.1f * fg * tr;
  }

  Fdn8 fdn_;
  ModAllpass diff_[4];
  OnePoleHP inHp_[2];
  HalfRate hr_;
  ModeFader fader_;
  Widener width_;
  Stability stab_;
  Smoother delay_, inGain_, mix_;
  const Mode *mode_ = nullptr;
  float lineMs_[8] = {}, apMs_[8] = {};
  float density_ = 0.6f, modAmt_ = 0.5f, toneHz_ = 6000.f, diffG_ = 0.f, lastFb_ = 0.6f, hfKeep_ = 0.95f;
};

}  // namespace sn
