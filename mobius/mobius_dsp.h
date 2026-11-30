#pragma once
/*
 *  Möbius — a reverb whose tail climbs (or sinks) forever.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> 8-line FDN ---------------------------> mix
 *                              ^                      |
 *                              +-- band-pass <- pitch shift (SPIRAL) <-+
 *                                  (x REGEN, level-kept)
 *
 *  Every time the tail comes round it's shifted by SPIRAL (-12 .. +12
 *  semitones, 0.1 steps) and fed back into the room. Small steps (a
 *  quarter tone, a semitone) make the barber-pole illusion: the tail seems
 *  to rise without ever getting higher, because the top fades out through
 *  TONE while fresh sound keeps entering at the bottom. Big steps (a fifth,
 *  an octave) stack into shimmering towers, or sink into the floor when
 *  negative. REGEN sets how many times round it goes; at the top it spirals
 *  on forever, held level by an automatic gain control.
 *
 *  Memory: kBufferFloats floats (~250 KB).
 */

#include "hfh.h"
#include "hfh_space.h"
#include "hfh_pitch.h"

namespace mb {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

class Mobius {
 public:
  static constexpr uint32_t kLineSize = 4096, kApSize = 512;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + 2 * PitchShifter::kBufferFloats + Stability::kBufferFloats;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kFdnLineMs, kFdnApMs, 1337u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    for (int s = 0; s < 2; ++s) { shift_[s].init(p); p += PitchShifter::kBufferFloats; }
    stab_.init(p);
    hr_.init();
    for (int s = 0; s < 2; ++s) {
      inHp_[s].setCutoff(40.f);
      bandHp_[s].setCutoff(2.f * 140.f);
      shift_[s].setWindowMs(0.5f * (s ? 83.f : 71.f));   // different windows: the two sides never warble together
      fb_[s] = 0.f;
    }
    fdn_.setLowCut(30.f);
    fdn_.setModRate(0.09f, 0.03f);
    regen_.setTime(0.5f * 80.f);
    scale_.setTime(0.5f * 500.f);
    mix_.setTime(40.f);
    setSpiral(7.f);
    setRegen(0.5f);
    regen_.snap(regen_.target());
    setDecay(4.f);
    setSize(0.6f);
    scale_.snap(scale_.target());
    setTone(7000.f);
    setModulation(0.4f);
    setMix(0.5f);
    env_ = 0.f;
  }

  void setSpiral(float st) { for (int s = 0; s < 2; ++s) shift_[s].setSemitones(clampf(st, -12.f, 12.f)); }
  void setRegen(float r) { regen_.setTarget(clampf(r, 0.f, 1.f)); }
  void setDecay(float sec) { fdn_.setDecay(sec); }
  void setSize(float s) { scale_.setTarget(expMap(s, 0.5f, 1.6f)); }
  void setTone(float hz) {
    hz = clampf(hz, 1500.f, 10000.f);
    fdn_.setTone(hz, 0.6f);
    for (int s = 0; s < 2; ++s) bandLp_[s].setCutoff(2.f * hz);
  }
  void setModulation(float m) { fdn_.setModDepthMs(0.05f + 0.8f * clampf(m, 0.f, 1.f)); }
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
    // Regen gain backs off as the tail gets loud, so it can spiral on
    // forever without building up.
    const float rg = regen_.next();
    const float e = env_ * 20.f;   // 1.0 at about -26 dB
    const float g = 0.9f * rg / (1.f + e * e);
    // Level keeper: with lots of REGEN, trim the room once the spiral is
    // louder than about -26 dB (acts per trip round a line).
    const float over = env_ > 0.05f ? rg * 0.08f * (env_ / 0.05f - 1.f) : 0.f;
    fdn_.setLoopTrim(clampf(1.f - over, 0.85f, 1.f));
    float tl, tr;
    fdn_.tick(0.6f * l + g * fb_[0], 0.6f * r + g * fb_[1], tl, tr);
    const float t[2] = {tl, tr};
    for (int s = 0; s < 2; ++s) {
      float y = shift_[s].process(t[s]);
      y = bandLp_[s].process(bandHp_[s].process(y));
      fb_[s] = softclip(1.25f * y);
    }
    env_ += 0.0004f * (0.5f * (absf(tl) + absf(tr)) - env_);
    outL = 1.15f * tl;
    outR = 1.15f * tr;
  }

  Fdn8 fdn_;
  PitchShifter shift_[2];
  OnePoleHP inHp_[2], bandHp_[2];
  OnePoleLP bandLp_[2];
  HalfRate hr_;
  Stability stab_;
  Smoother regen_, scale_, mix_;
  float fb_[2] = {};
  float env_ = 0.f;
};

}  // namespace mb
