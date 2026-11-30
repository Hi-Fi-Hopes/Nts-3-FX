#pragma once
/*
 *  Déjà Vu — a room that remembers what you played.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> 8-line FDN ---------------------------> mix
 *            |                 ^
 *            +-> 10 s memory --+-- fragments surface from the past:
 *                                  windowed, sometimes an octave or a
 *                                  fifth away, sometimes backwards,
 *                                  darker the older they are
 *
 *  Everything you play is kept for about ten seconds. Every so often
 *  (RECALL), a fragment from 2 seconds to AGE seconds ago drifts back up
 *  inside the reverb, faded in and out, panned somewhere new, softened like
 *  a half-remembered thing. PITCH sets how often a memory comes back
 *  transposed (octave up, fifth up or octave down); REVERSE how often it
 *  comes back backwards. Two memories can surface at once.
 *
 *  Memory: kBufferFloats floats (~1.4 MB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace dv {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

class DejaVu {
 public:
  static constexpr uint32_t kLineSize = 8192, kApSize = 1024, kMemSize = 262144;   // 10.9 s at 24 kHz
  static constexpr uint32_t kBufferFloats = 8 * (kLineSize + kApSize) + kMemSize + Stability::kBufferFloats;
  static constexpr int kVoices = 2;

  void init(float *buffer) {
    float *p = buffer;
    fdn_.init(p, kLineSize, kApSize, kRate, kFdnLineMs, kFdnApMs, 9001u); p += Fdn8::bufferFloats(kLineSize, kApSize);
    mem_.init(p, kMemSize); p += kMemSize;
    stab_.init(p);
    hr_.init();
    for (int i = 0; i < 2; ++i) inHp_[i].setCutoff(40.f);
    fdn_.setScale(1.5f);
    fdn_.setLowCut(30.f);
    fdn_.setModDepthMs(0.5f);
    fdn_.setModRate(0.07f, 0.03f);
    for (int v = 0; v < kVoices; ++v) { voice_[v].active = false; voice_[v].lp.setCutoff(2.f * 4000.f); }
    mix_.setTime(40.f);
    setRecall(0.4f);
    setAge(6.f);
    setDecay(12.f);
    setPitch(0.3f);
    setReverse(0.25f);
    setTone(5500.f);
    setMix(0.5f);
    countdown_ = 1.f;
    written_ = 0;
  }

  void setRecall(float perSec) { recall_ = clampf(perSec, 0.02f, 2.f); }
  void setAge(float sec) { ageMax_ = clampf(sec, 2.5f, 7.f); }
  void setDecay(float sec) { fdn_.setDecay(sec); }
  void setPitch(float p) { pitch_ = clampf(p, 0.f, 1.f); }
  void setReverse(float r) { reverse_ = clampf(r, 0.f, 1.f); }
  void setTone(float hz) { fdn_.setTone(hz, 0.5f); toneHz_ = clampf(hz, 1000.f, 10000.f); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }
  void setStability(float s) { stab_.setAmount(s); }

  void process(const float *in, float *out, uint32_t frames) {
    fdn_.updateGains();
    // Scheduler, per block: random gaps around 1/RECALL seconds.
    countdown_ -= (float)frames * kSampleTime;
    if (countdown_ <= 0.f) {
      countdown_ = (0.4f + 1.2f * rng_.unipolar()) / recall_;
      trigger();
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
  struct Voice {
    bool active;
    float pos, rate, len, t, gl, gr, gain;
    OnePoleLP lp;
  };

  void trigger() {
    int v = -1;
    for (int k = 0; k < kVoices; ++k) if (!voice_[k].active) { v = k; break; }
    if (v < 0) return;
    // How far back: 2 s .. AGE. Never reach past what's been recorded.
    const float maxBack = minf(ageMax_, (float)written_ / kRate - 0.5f);
    if (maxBack < 2.f) return;
    Voice &vo = voice_[v];
    const float back = 2.f + (maxBack - 2.f) * rng_.unipolar();
    vo.len = (0.5f + 1.1f * rng_.unipolar()) * kRate;     // 0.5 - 1.6 s
    float rate = 1.f;
    if (rng_.unipolar() < pitch_) {
      const float pick = rng_.unipolar();
      rate = pick < 0.4f ? 2.f : (pick < 0.75f ? 1.5f : 0.5f);
    }
    if (rng_.unipolar() < reverse_) rate = -rate;
    vo.rate = rate;
    vo.pos = (float)mem_.writeIndex() - back * kRate;
    vo.t = 0.f;
    panGains(1.6f * rng_.unipolar() - 0.8f, vo.gl, vo.gr);
    // Older memories are darker and softer.
    const float age = (back - 2.f) / 5.f;
    vo.lp.setCutoff(2.f * toneHz_ * fexp2(-1.5f * age));
    vo.gain = 0.9f * (1.f - 0.35f * age);
    vo.active = true;
  }

  void tick(float l, float r, float &outL, float &outR) {
    mem_.write(0.5f * (l + r));
    if (written_ < kMemSize) ++written_;
    float fl = 0.f, fr = 0.f;
    for (int v = 0; v < kVoices; ++v) {
      Voice &vo = voice_[v];
      if (!vo.active) continue;
      const float w = windowHann(vo.t / vo.len);
      float y = mem_.readAbsLinear(vo.pos);
      y = vo.lp.process(y) * w * vo.gain;
      fl += vo.gl * y;
      fr += vo.gr * y;
      vo.pos += vo.rate;
      vo.t += 1.f;
      if (vo.t >= vo.len) vo.active = false;
    }
    float tl, tr;
    fdn_.tick(0.6f * l + 0.5f * fl, 0.6f * r + 0.5f * fr, tl, tr);
    outL = 1.15f * tl + 0.45f * fl;
    outR = 1.15f * tr + 0.45f * fr;
  }

  Fdn8 fdn_;
  DelayLine mem_;
  Voice voice_[kVoices];
  OnePoleHP inHp_[2];
  HalfRate hr_;
  Stability stab_;
  Smoother mix_;
  Rng rng_{0xDE7A5Eu};
  float recall_ = 0.4f, ageMax_ = 6.f, pitch_ = 0.3f, reverse_ = 0.25f, toneHz_ = 5500.f, countdown_ = 1.f;
  uint32_t written_ = 0;
};

}  // namespace dv
