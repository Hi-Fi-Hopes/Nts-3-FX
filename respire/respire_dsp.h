#pragma once
/*
 *  Respire — a room that breathes with you.
 *  Hi-Fi Hopes
 *
 *    in -> level follower (INHALE / EXHALE times) -----+
 *    in -> HP -> (24 kHz) -> pre-delay -> 8-line FDN --+-> mix
 *                             (size, pre-delay and brightness follow the breath)
 *
 *  Play harder and the room inhales: it swells larger, its pre-delay
 *  stretches out and it brightens; go quiet and it slowly exhales back to
 *  a small, dark space. Because the walls really move, the tail bends in
 *  pitch as the room grows and shrinks, like air rushing in and out.
 *  LUNGS sets how much the room follows your playing. BREATH adds its own
 *  slow, steady breathing (0 = off), so held sounds keep moving too.
 *
 *  Memory: kBufferFloats floats (~360 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace rs {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

class Respire {
 public:
  static constexpr uint32_t kLineSize = 8192, kApSize = 1024, kPreSize = 4096;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + 2 * kPreSize + Stability::kBufferFloats;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kFdnLineMs, kFdnApMs, 6007u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    pre_[0].init(p, kPreSize); p += kPreSize;
    pre_[1].init(p, kPreSize); p += kPreSize;
    stab_.init(p);
    hr_.init();
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(40.f);
    fdn_.setLowCut(30.f);
    fdn_.setModDepthMs(0.35f);
    fdn_.setModRate(0.1f, 0.04f);
    breathDrift_ = Drift(77u);
    breathDrift_.setRate(0.13f);
    breath_.setTime(150.f);
    lungs_.setTime(0.5f * 80.f);
    mix_.setTime(40.f);
    setLungs(0.6f);
    lungs_.snap(lungs_.target());
    setBreath(0.12f);
    setDecay(8.f);
    setSize(0.5f);
    setInhale(250.f);
    setExhale(3.f);
    setTone(5000.f);
    setMix(0.5f);
    env_ = 0.f;
    breathPh_ = 0.f;
    breath_.snap(baseScale_);
    fdn_.setScale(baseScale_);
  }

  void setLungs(float l) { lungs_.setTarget(clampf(l, 0.f, 1.f)); }
  void setBreath(float hz) { breathHz_ = clampf(hz, 0.f, 0.6f); }
  void setDecay(float sec) { fdn_.setDecay(sec); }
  void setSize(float s) { baseScale_ = expMap(s, 0.45f, 1.2f); }
  void setInhale(float ms) { att_ = timeCoef(clampf(ms, 10.f, 3000.f)); }
  void setExhale(float sec) { rel_ = timeCoef(1000.f * clampf(sec, 0.3f, 15.f)); }
  void setTone(float hz) { toneHz_ = clampf(hz, 800.f, 10000.f); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }
  void setStability(float s) { stab_.setAmount(s); }

  void process(const float *in, float *out, uint32_t frames) {
    // Breath, per block: follow the input level on a dB scale (-48 .. -6 dB).
    float pk = 0.f;
    for (uint32_t i = 0; i < frames; ++i) pk = maxf(pk, absf(in[2 * i]) + absf(in[2 * i + 1]));
    const float lvl = clampf((gainToDb(0.5f * pk) + 48.f) / 42.f, 0.f, 1.f);
    const float c = lvl > env_ ? att_ : rel_;
    env_ += (1.f - fexp2((float)frames * flog2(1.f - c + 1e-12f))) * (lvl - env_);
    breathPh_ += breathHz_ * kSampleTime * (float)frames;
    breathPh_ -= (float)floorToInt(breathPh_);
    const float lg = lungs_.value();
    const float own = breathHz_ > 0.f ? 0.4f * (sinTurns(breathPh_) + 0.3f * breathDrift_.nextBlock(frames)) : 0.f;
    // Inhale: up to +1.2 octaves of room; own breathing +/- 0.4 octave.
    const float oct = 1.2f * lg * env_ + own;
    breath_.setTarget(minf(baseScale_ * fexp2(oct), 2.7f));   // 2.7x = the longest line fits
    sizeNow_ = breath_.nextBlock(frames);
    const float open = clampf(0.5f * oct + 0.3f, 0.f, 1.f);
    fdn_.setTone(toneHz_ * fexp2(1.2f * open - 0.4f), 0.5f);
    preMs_ = 5.f + 90.f * clampf(lg * env_, 0.f, 1.f);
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
    lungs_.next();
    // Glide size and pre-delay smoothly between blocks.
    curScale_ += 0.004f * (sizeNow_ - curScale_);
    curPre_ += 0.002f * (preMs_ - curPre_);
    fdn_.setScale(curScale_);
    pre_[0].write(l);
    pre_[1].write(r);
    const float d = tailSamples(curPre_) + 2.f;
    float tl, tr;
    fdn_.tick(0.6f * pre_[0].readLinear(d), 0.6f * pre_[1].readLinear(d * 1.013f), tl, tr);
    outL = 1.15f * tl;
    outR = 1.15f * tr;
  }

  Fdn8 fdn_;
  DelayLine pre_[2];
  OnePoleHP inHp_[2];
  Drift breathDrift_;
  HalfRate hr_;
  Stability stab_;
  Smoother breath_, lungs_, mix_;
  float baseScale_ = 0.7f, breathHz_ = 0.12f, att_ = 0.01f, rel_ = 0.001f, toneHz_ = 5000.f;
  float env_ = 0.f, breathPh_ = 0.f, sizeNow_ = 0.7f, curScale_ = 0.7f, preMs_ = 5.f, curPre_ = 5.f;
};

}  // namespace rs
