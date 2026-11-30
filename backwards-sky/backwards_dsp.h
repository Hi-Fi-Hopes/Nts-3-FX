#pragma once
/*
 *  Backwards Sky — reverse reverb: every note's tail swells up into it.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> FDN reverb -> stereo reverse buffer
 *       -> two backwards read heads per side (Hann-crossfaded)
 *       -> smear diffusers -> mix
 *              ^                         |
 *              +-------- REGEN ----------+   (reversed tails fed back in)
 *
 *  Each head plays the last LENGTH of the reverb backwards, so a note's tail
 *  rises toward it like a breath drawn in. REGEN feeds the reversed sound
 *  back into the room, so it gets reverbed and reversed again: cascades of
 *  rising swells. BLEND adds the forward tail back on top.
 *  Each head picks up a new LENGTH only when it restarts, so moving LENGTH
 *  never bends the pitch.
 *
 *  Memory: kBufferFloats floats (~1.2 MB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace bs {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

static const float kLineMs[8] = {23.1f, 29.3f, 34.7f, 39.1f, 45.7f, 51.3f, 57.9f, 66.1f};
static const float kApMs[8] = {1.9f, 2.3f, 2.9f, 3.1f, 3.7f, 4.1f, 4.7f, 5.3f};

class BackwardsSky {
 public:
  static constexpr uint32_t kLineSize = 4096, kApSize = 512, kRevSize = 131072, kSmearSize = 1024;
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + 2 * kRevSize + 4 * kSmearSize + Stability::kBufferFloats;
  static constexpr float kMaxLenSec = 2.5f;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kLineMs, kApMs, 211u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    rev_[0].init(p, kRevSize); p += kRevSize;
    rev_[1].init(p, kRevSize); p += kRevSize;
    for (int i = 0; i < 4; ++i) { smear_[i].init(p, kSmearSize); p += kSmearSize; }
    stab_.init(p);
    hr_.init();
    for (int i = 0; i < 2; ++i) {
      inHp_[i].setCutoff(40.f);
      fbHp_[i].setCutoff(2.f * 120.f);
    }
    fdn_.setModDepthMs(0.4f);
    fdn_.setModRate(0.11f, 0.04f);
    fdn_.setLowCut(30.f);
    regen_.setTime(0.5f * 60.f);
    scale_.setTime(0.5f * 400.f);
    blend_.setTime(0.5f * 60.f);
    mix_.setTime(40.f);
    setLength(1.2f);
    for (int h = 0; h < 2; ++h) { win_[h] = lenTarget_; phase_[h] = 0.5f * (float)h; }
    setRegen(0.25f);
    setSize(0.6f);
    scale_.snap(scale_.target());
    fdn_.setScale(scale_.value());
    setTone(7000.f);
    setSmear(0.5f);
    setBlend(0.1f);
    setMix(0.5f);
    fbL_ = fbR_ = 0.f;
  }

  void setLength(float sec) {
    lenTarget_ = tailSamples(1000.f * clampf(sec, 0.15f, kMaxLenSec));
    fdn_.setDecay(maxf(0.6f, 1.3f * clampf(sec, 0.15f, kMaxLenSec)));
  }
  void setRegen(float r) { regen_.setTarget(0.85f * clampf(r, 0.f, 1.f)); }
  void setSize(float s) { scale_.setTarget(expMap(s, 0.5f, 1.8f)); }
  void setTone(float hz) { fdn_.setTone(hz, 0.6f); toneLp_[0].setCutoff(2.f * hz); toneLp_[1].setCutoff(2.f * hz); }
  void setSmear(float s) { smear_g_ = 0.7f * clampf(s, 0.f, 1.f); }
  void setBlend(float b) { blend_.setTarget(clampf(b, 0.f, 1.f)); }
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
    const float rg = regen_.next();
    fdn_.setScale(scale_.next());
    float tl, tr;
    fdn_.tick(0.6f * l + rg * fbL_, 0.6f * r + rg * fbR_, tl, tr);
    rev_[0].write(tl);
    rev_[1].write(tr);

    // Two backwards heads, half a window apart. A head reading at phase p
    // is 2*p*W behind the write point, so it walks back through the last W.
    float acc[2] = {0.f, 0.f}, wsum = 0.f;
    for (int h = 0; h < 2; ++h) {
      const float w = windowHann(phase_[h]);
      const float d = 2.f + 2.f * phase_[h] * win_[h];
      // The right side reads slightly offset for a wider image.
      acc[0] += w * rev_[0].readLinear(d);
      acc[1] += w * rev_[1].readLinear(d * 0.987f);
      wsum += w;
    }
    const float norm = 1.f / maxf(wsum, 0.5f);
    float yl = acc[0] * norm, yr = acc[1] * norm;
    advanceHeads();

    // Smear: soften the seams and spread the swells.
    yl = smear_[1].process(smear_[0].process(yl, tailSamples(7.3f), smear_g_), tailSamples(17.9f), smear_g_);
    yr = smear_[3].process(smear_[2].process(yr, tailSamples(8.9f), smear_g_), tailSamples(21.1f), smear_g_);
    yl = toneLp_[0].process(yl);
    yr = toneLp_[1].process(yr);

    fbL_ = fbHp_[0].process(softclip(yl));
    fbR_ = fbHp_[1].process(softclip(yr));

    const float b = blend_.next();
    outL = 1.3f * yl + b * tl;
    outR = 1.3f * yr + b * tr;
  }

  // Heads restart independently and pick up the new LENGTH only then; a
  // gentle pull keeps them half a window apart so their windows sum flat.
  void advanceHeads() {
    float off = phase_[1] - phase_[0];
    off -= (float)floorToInt(off);
    const float err = off - 0.5f;   // >0: head 1 too far ahead
    for (int h = 0; h < 2; ++h) {
      const float pull = (h == 0 ? 1.f : -1.f) * 0.02f * err;
      phase_[h] += (1.f + pull) / win_[h];
      if (phase_[h] >= 1.f) { phase_[h] -= 1.f; win_[h] = lenTarget_; }
    }
  }

  Fdn8 fdn_;
  DelayLine rev_[2];
  ModAllpass smear_[4];
  OnePoleLP toneLp_[2];
  OnePoleHP inHp_[2], fbHp_[2];
  HalfRate hr_;
  Stability stab_;
  Smoother regen_, blend_, mix_, scale_;
  float win_[2] = {1.f, 1.f}, phase_[2] = {0.f, 0.5f};
  float lenTarget_ = 1.f, smear_g_ = 0.35f, fbL_ = 0.f, fbR_ = 0.f;
};

}  // namespace bs
