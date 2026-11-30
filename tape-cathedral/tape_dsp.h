#pragma once
/*
 *  Tape Cathedral — a three-head tape echo pouring into a vast hall.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> tape loop with 3 playback heads (1x, 2x, 3x)
 *       -> saturation, tone, wow and flutter in the feedback
 *       -> heads panned left / centre / right -> hall (8-line FDN) -> mix
 *
 *  In the spirit of a Space Echo's multi-head modes, but the "spring" is a
 *  cathedral. SPEED moves the heads together and glides like a real tape
 *  transport (pitch bends included). INTENSITY past about 90% runs into
 *  self-oscillation that the tape saturation holds in check.
 *
 *  Memory: kBufferFloats floats (~320 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace tc {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

// Head combinations, like a multi-head echo's mode selector.
static const uint8_t kHeadModes[7] = {0x1, 0x2, 0x4, 0x3, 0x6, 0x5, 0x7};

class TapeCathedral {
 public:
  static constexpr uint32_t kTapeSize = 32768, kLineSize = 8192, kApSize = 1024;
  static constexpr uint32_t kBufferFloats = kTapeSize + 8 * (kLineSize + kApSize) + Stability::kBufferFloats;

  void init(float *buffer) {
    float *p = buffer;
    tape_.init(p, kTapeSize); p += kTapeSize;
    fdn_.init(p, kLineSize, kApSize, kRate, kFdnLineMs, kFdnApMs, 919u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    stab_.init(p);
    hr_.init();
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(40.f);
    loopHp_.setCutoff(2.f * 110.f);
    fdn_.setScale(1.6f);
    fdn_.setLowCut(35.f);
    fdn_.setModDepthMs(0.5f);
    fdn_.setModRate(0.08f, 0.03f);
    wowLfo_.setRate(2.f * 0.45f);
    flutLfo_.setRate(2.f * 6.3f);
    wowDrift_ = Drift(73u);
    wowDrift_.setRate(2.f * 0.3f);
    sat_.setDrive(2.5f);
    head_.setTime(0.5f * 500.f);
    fb_.setTime(0.5f * 60.f);
    rev_.setTime(0.5f * 60.f);
    mix_.setTime(40.f);
    for (int h = 0; h < 3; ++h) { hg_[h].setTime(0.5f * 30.f); hg_[h].snap(1.f); }
    headNorm_.setTime(0.5f * 30.f);
    setSpeed(0.5f);
    head_.snap(head_.target());
    setIntensity(0.45f);
    setHeads(6);
    for (int h = 0; h < 3; ++h) hg_[h].snap(hg_[h].target());
    headNorm_.snap(headNorm_.target());
    setReverb(0.6f);
    setDecay(8.f);
    setTone(4500.f);
    setStability(0.2f);
    setMix(0.5f);
  }

  // 0 = slow tape (long gaps), 1 = fast. Head 1 spacing 300 -> 60 ms.
  void setSpeed(float s) { head_.setTarget(expMap(1.f - clampf(s, 0.f, 1.f), 60.f, 300.f)); }
  void setIntensity(float i) { fb_.setTarget(1.1f * clampf(i, 0.f, 1.f)); }
  void setHeads(int mode) {
    const uint8_t m = kHeadModes[mode < 0 ? 0 : (mode > 6 ? 6 : mode)];
    int n = 0;
    for (int h = 0; h < 3; ++h) { const bool on = (m >> h) & 1; hg_[h].setTarget(on ? 1.f : 0.f); n += on ? 1 : 0; }
    headNorm_.setTarget(1.f / (float)(n > 0 ? n : 1));
  }
  void setReverb(float r) { rev_.setTarget(clampf(r, 0.f, 1.f)); }
  void setDecay(float sec) { fdn_.setDecay(sec); }
  void setTone(float hz) { loopLp_.setCutoff(2.f * clampf(hz, 1000.f, 10000.f)); fdn_.setTone(hz, 0.45f); }
  void setStability(float s) { s = clampf(s, 0.f, 1.f); flutter_ = 0.15f + 0.85f * s; stab_.setAmount(0.6f * s); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }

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
    const float hd = tailSamples(head_.next());
    const float fb = fb_.next();
    const float rv = rev_.next();
    // Transport wobble: wow (slow) + flutter (fast), as a fraction of delay.
    const float wob = flutter_ * (0.0025f * (0.6f * wowLfo_.next() + 0.4f * wowDrift_.next()) + 0.0006f * flutLfo_.next());

    float hs[3];
    float sum = 0.f;
    for (int h = 0; h < 3; ++h) {
      const float d = clampf(hd * (float)(h + 1) * (1.f + wob), 8.f, (float)kTapeSize - 8.f);
      hs[h] = tape_.readHermite(d) * hg_[h].next();
      sum += hs[h];
    }
    // Record: input + feedback through tape saturation and tone.
    float rec = 0.5f * (l + r) + fb * 0.95f * headNorm_.next() * loopLp_.process(loopHp_.process(sum));
    rec = sat_.process(rec);
    tape_.write(undenormal(rec));

    // Heads across the field: 1 left, 2 centre, 3 right.
    const float hn = 0.5f + 0.5f * headNorm_.value();
    const float eL = hn * (0.95f * hs[0] + 0.6f * hs[1] + 0.25f * hs[2]);
    const float eR = hn * (0.25f * hs[0] + 0.6f * hs[1] + 0.95f * hs[2]);
    float tl, tr;
    fdn_.tick(0.45f * rv * (eL + 0.4f * l), 0.45f * rv * (eR + 0.4f * r), tl, tr);
    outL = (1.f - 0.45f * rv) * eL + 1.2f * rv * tl;
    outR = (1.f - 0.45f * rv) * eR + 1.2f * rv * tr;
  }

  DelayLine tape_;
  Fdn8 fdn_;
  OnePoleHP inHp_[2], loopHp_;
  OnePoleLP loopLp_;
  TapeSat sat_;
  Lfo wowLfo_, flutLfo_;
  Drift wowDrift_;
  HalfRate hr_;
  Stability stab_;
  Smoother head_, fb_, rev_, mix_, headNorm_, hg_[3];
  float flutter_ = 0.3f;
};

}  // namespace tc
