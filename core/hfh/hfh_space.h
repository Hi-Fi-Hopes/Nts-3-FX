#pragma once
/*
 *  HFH core — space
 *  Building blocks for big reverbs (the "Spaces" collection):
 *
 *  - ModAllpass: allpass with a smoothly variable, fractional length
 *  - fwht8: lossless 8-point Hadamard mix; loopSafety: bounds a feedback loop
 *  - HalfRate: run a tail at 24 kHz inside a 48 kHz effect (double the
 *    room per byte, half the processor load, dark top end like old Lexicons)
 *  - Fdn8: 8-line feedback delay network at any rate. Decay is accurate in
 *    seconds, highs die faster above TONE, size scales every line, freeze.
 *  - PlateTank: Dattorro's figure-eight plate, true stereo input, at 48 kHz
 *  - Widener (mid/side, mono bass), rotateLR, EnvFollower
 *
 *  Not included by hfh.h; include "hfh_space.h" directly.
 */

#include "hfh_math.h"
#include "hfh_filter.h"
#include "hfh_delay.h"
#include "hfh_mod.h"
#include "hfh_smooth.h"

namespace hfh {

// Allpass with a smoothly variable (fractional) length in samples.
class ModAllpass {
 public:
  void init(float *buf, uint32_t sizePow2) { line_.init(buf, sizePow2); }
  float process(float x, float delay, float g) {
    const float vd = line_.readLinear(delay - 1.f);
    const float v = x + g * vd;
    line_.write(undenormal(v));
    return vd - g * v;
  }
  // Read inside the allpass's delay (for plate output taps).
  float at(int32_t d) const { return line_.at(d); }
  float atLinear(float d) const { return line_.readLinear(d); }
 private:
  DelayLine line_;
};

// Fast Walsh-Hadamard transform of 8 values, normalised (lossless).
inline void fwht8(float *x) {
  for (int h = 1; h < 8; h <<= 1) {
    for (int i = 0; i < 8; i += h << 1) {
      for (int j = i; j < i + h; ++j) {
        const float a = x[j], b = x[j + h];
        x[j] = a + b;
        x[j + h] = a - b;
      }
    }
  }
  for (int i = 0; i < 8; ++i) x[i] *= 0.35355339f;  // 1/sqrt(8)
}

// Transparent below 1.0, then rounds off toward 1.5. Keeps a loop bounded in
// freeze and with pitch feedback without colouring normal levels.
inline float loopSafety(float x) {
  const float a = absf(x);
  if (a <= 1.f) return x;
  const float y = 1.f + 0.5f * ftanh(2.f * (a - 1.f));
  return x < 0.f ? -y : y;
}

// Rotate a stereo pair by an angle given as its cosine and sine.
inline void rotateLR(float &l, float &r, float c, float s) {
  const float a = l, b = r;
  l = c * a - s * b;
  r = s * a + c * b;
}

// Equal-power pan: p -1 (left) .. +1 (right).
inline void panGains(float p, float &gl, float &gr) {
  const float a = (clampf(p, -1.f, 1.f) + 1.f) * (0.25f * kPi);
  gl = fcos(a);
  gr = fsin(a);
}

// Runs a tail at half rate. Per 48 kHz frame:
//   float l = inL, r = inR;
//   if (hr.push(l, r)) { tick(l, r, oL, oR); hr.put(oL, oR); }
//   hr.pull(wl, wr);
class HalfRate {
 public:
  void init(float aaHz = 9500.f, float imgHz = 10000.f) {
    for (int i = 0; i < 2; ++i) { aa_[i].set(aaHz, 0.7071f); img_[i].set(imgHz, 0.7071f); }
    phase_ = 0;
    prevL_ = prevR_ = curL_ = curR_ = 0.f;
  }
  bool push(float &l, float &r) {
    l = aa_[0].process(l, Svf::kLowPass);
    r = aa_[1].process(r, Svf::kLowPass);
    phase_ ^= 1;
    return phase_ != 0;
  }
  void put(float l, float r) { prevL_ = curL_; prevR_ = curR_; curL_ = l; curR_ = r; }
  void pull(float &l, float &r) {
    if (phase_) { l = 0.5f * (prevL_ + curL_); r = 0.5f * (prevR_ + curR_); }
    else { l = curL_; r = curR_; }
    l = img_[0].process(l, Svf::kLowPass);
    r = img_[1].process(r, Svf::kLowPass);
  }
 private:
  Svf24 aa_[2], img_[2];
  float prevL_ = 0.f, prevR_ = 0.f, curL_ = 0.f, curR_ = 0.f;
  int phase_ = 0;
};

// Prime-ish line lengths (ms at scale 1) and in-loop allpasses, shared by
// several spaces. Each effect can bring its own.
static const float kFdnLineMs[8] = {41.3f, 49.9f, 58.7f, 68.9f, 79.3f, 91.1f, 103.7f, 117.1f};
static const float kFdnApMs[8] = {2.3f, 2.9f, 3.7f, 4.3f, 5.1f, 5.9f, 6.7f, 7.9f};

// 8-line feedback delay network. Runs at `rate` (48000 or 24000): every
// time and frequency is given in real units and converted here.
class Fdn8 {
 public:
  static constexpr int kLines = 8;
  static constexpr uint32_t bufferFloats(uint32_t lineSize, uint32_t apSize) { return 8u * (lineSize + apSize); }

  void init(float *buf, uint32_t lineSize, uint32_t apSize, float rate, const float *lineMs, const float *apMs,
            uint32_t seed) {
    float *p = buf;
    for (int k = 0; k < kLines; ++k) { line_[k].init(p, lineSize); p += lineSize; }
    hasAp_ = apSize > 0 && apMs != nullptr;
    if (hasAp_) for (int k = 0; k < kLines; ++k) { ap_[k].init(p, apSize); p += apSize; }
    maxD_ = (float)lineSize - 4.f;
    maxAp_ = hasAp_ ? (float)apSize - 4.f : 2.f;
    spm_ = rate * 0.001f;
    rateMul_ = kSampleRate / rate;
    lineMs_ = lineMs;
    apMs_ = apMs;
    for (int k = 0; k < kLines; ++k) {
      mod_[k] = Drift(seed + 37u * (uint32_t)k);
      lowCut_[k].setCutoff(rateMul_ * 20.f);
      v_[k] = 0.f;
    }
    scale_ = 1.f;
    rt60_ = 4.f;
    apGain_ = 0.5f;
    modDepth_ = 0.f;
    trim_ = 1.f;
    freeze_ = false;
    setModRate(0.1f, 0.04f);
    setTone(6000.f, 0.5f);
    updateGains();
  }

  void setScale(float s) { scale_ = s; }
  void setDecay(float sec) { rt60_ = clampf(sec, 0.1f, 300.f); }
  // Above hz, highs ring for hfRatio x DECAY.
  void setTone(float hz, float hfRatio) {
    hfRatio_ = clampf(hfRatio, 0.05f, 1.f);
    for (int k = 0; k < kLines; ++k) damp_[k].setCutoff(rateMul_ * clampf(hz, 200.f, 20000.f / rateMul_));
  }
  void setLowCut(float hz) { for (int k = 0; k < kLines; ++k) lowCut_[k].setCutoff(rateMul_ * hz); }
  void setModDepthMs(float ms) { modDepth_ = ms * spm_; }
  void setModRate(float hz, float spreadPerLine) {
    for (int k = 0; k < kLines; ++k) mod_[k].setRate(rateMul_ * (hz + spreadPerLine * (float)k));
  }
  void setFreeze(bool f) { freeze_ = f; }
  void setApGain(float g) { apGain_ = g; }
  // Extra loop gain multiplier (<= 1), e.g. for level keepers.
  void setLoopTrim(float t) { trim_ = t; }
  bool frozen() const { return freeze_; }

  // Once per block, after size or decay changes.
  void updateGains() {
    for (int k = 0; k < kLines; ++k) {
      if (freeze_) { gain_[k] = 1.f; hfMul_[k] = 1.f; continue; }
      const float ms = lineMs_[k] + (hasAp_ ? apMs_[k] : 0.f);
      const float sec = ms * scale_ * 0.001f;
      gain_[k] = fexp2(-9.9657843f * sec / rt60_);   // 10^(-3 t / rt60)
      hfMul_[k] = fexp2(-9.9657843f * sec * (1.f / (rt60_ * hfRatio_) - 1.f / rt60_));
    }
  }

  // a feeds the even lines, b the odd ones (both already scaled by the caller).
  void tick(float a, float b, float &outL, float &outR) {
    float v[kLines];
    for (int k = 0; k < kLines; ++k) {
      float d = lineMs_[k] * scale_ * spm_ + 2.f;
      if (modDepth_ > 0.f) d += modDepth_ * (1.f + mod_[k].next());
      d = clampf(d, 2.f, maxD_);
      float y = line_[k].readHermite(d);
      if (hasAp_) y = ap_[k].process(y, clampf(apMs_[k] * scale_ * spm_, 2.f, maxAp_), apGain_);
      if (!freeze_) {
        const float lo = damp_[k].process(y);
        y = lo + hfMul_[k] * (y - lo);
        y = lowCut_[k].process(y);
      }
      v[k] = y * gain_[k] * trim_;
      v_[k] = v[k];
    }
    outL = 0.42f * (v[0] - v[2] + v[4] - v[6]);
    outR = 0.42f * (v[1] - v[3] + v[5] - v[7]);
    fwht8(v);
    for (int k = 0; k < kLines; ++k) line_[k].write(undenormal(loopSafety(v[k] + ((k & 1) ? b : a))));
  }

  // Last output of line k (before mixing), for custom stereo taps.
  float tap(int k) const { return v_[k]; }

 private:
  DelayLine line_[kLines];
  ModAllpass ap_[kLines];
  OnePoleLP damp_[kLines];
  OnePoleHP lowCut_[kLines];
  Drift mod_[kLines];
  const float *lineMs_ = kFdnLineMs;
  const float *apMs_ = kFdnApMs;
  float gain_[kLines] = {}, hfMul_[kLines] = {}, v_[kLines] = {};
  float scale_ = 1.f, rt60_ = 4.f, hfRatio_ = 0.5f, apGain_ = 0.5f, modDepth_ = 0.f, trim_ = 1.f;
  float spm_ = 48.f, rateMul_ = 1.f, maxD_ = 1000.f, maxAp_ = 2.f;
  bool hasAp_ = true, freeze_ = false;
};

// Dattorro's tank lengths at 29761 Hz (left half, right half) and output taps.
static const float kPlateAp1[2] = {672.f, 908.f};
static const float kPlateDel1[2] = {4453.f, 4217.f};
static const float kPlateAp2[2] = {1800.f, 2656.f};
static const float kPlateDel2[2] = {3720.f, 3163.f};
static const float kPlateTaps[14] = {266.f, 2974.f, 1913.f, 1996.f, 1990.f, 187.f, 1066.f,
                                     353.f, 3627.f, 1228.f, 2673.f, 2111.f, 335.f, 121.f};

// Dattorro's plate ("Effect Design Part 1", 1997), at 48 kHz, true stereo:
// left input enters the left half of the figure-eight, right the right.
class PlateTank {
 public:
  static constexpr float kMaxScale = 1.6f;
  static constexpr uint32_t kDelaySize = 16384, kAp1Size = 4096, kAp2Size = 8192, kDiffSize = 1024;
  static constexpr uint32_t kBufferFloats = 4 * kDelaySize + 2 * kAp1Size + 2 * kAp2Size + 8 * kDiffSize;

  void init(float *buf, uint32_t seed) {
    float *p = buf;
    for (int i = 0; i < 4; ++i) { del_[i].init(p, kDelaySize); p += kDelaySize; }
    for (int i = 0; i < 2; ++i) { ap1_[i].init(p, kAp1Size); p += kAp1Size; }
    for (int i = 0; i < 2; ++i) { ap2_[i].init(p, kAp2Size); p += kAp2Size; }
    for (int i = 0; i < 8; ++i) { diff_[i].init(p, kDiffSize); p += kDiffSize; }
    for (int i = 0; i < 2; ++i) {
      drift_[i] = Drift(seed + 13u * (uint32_t)i);
      drift_[i].setRate(0.31f + 0.17f * (float)i);
      lfo_[i].setRate(0.83f + 0.21f * (float)i);
      lfo_[i].setPhase(0.25f * (float)i);
      bw_[i].setCutoff(11000.f);
      lowCut_[i].setCutoff(25.f);
      fb_[i] = 0.f;
    }
    scale_ = 1.f;
    rt60_ = 4.f;
    diffusion_ = 1.f;
    modDepth_ = msToSamples(0.5f);
    freeze_ = false;
    setDamping(6000.f);
    updateGains();
  }

  void setScale(float s) { scale_ = clampf(s, 0.25f, kMaxScale); }
  void setDecay(float sec) { rt60_ = clampf(sec, 0.2f, 300.f); }
  void setDamping(float hz) { dampHz_ = hz; for (int i = 0; i < 2; ++i) damp_[i].setCutoff(hz); }
  void setModDepthMs(float ms) { modDepth_ = msToSamples(ms); }
  void setDiffusion(float d) { diffusion_ = clampf(d, 0.f, 1.f); }
  void setFreeze(bool f) {
    if (f == freeze_) return;
    freeze_ = f;
    for (int i = 0; i < 2; ++i) damp_[i].setCutoff(f ? 20000.f : dampHz_);
  }

  // Once per block.
  void updateGains() {
    const float k = kRatio * scale_;
    // Each half has two decay multipliers, so each gets half its time.
    for (int i = 0; i < 2; ++i) {
      const float n = 0.5f * (kPlateAp1[i] + kPlateDel1[i] + kPlateAp2[i] + kPlateDel2[i]) * k;
      g_[i] = freeze_ ? 1.f : fexp2(-9.9657843f * n * kSampleTime / rt60_);
    }
  }

  void process(float inL, float inR, float &outL, float &outR) {
    const float k = kRatio * scale_;
    const float ig = freeze_ ? 0.f : 1.f;
    float x[2] = {bw_[0].process(inL) * ig, bw_[1].process(inR) * ig};
    // Input diffusion: four allpasses per side (classic gains, scaled by DIFFUSE).
    static const float kDiff[4] = {142.f, 107.f, 379.f, 277.f};
    const float g1 = 0.75f * diffusion_, g2 = 0.625f * diffusion_;
    for (int s = 0; s < 2; ++s) {
      const float sk = s ? 1.07f : 1.f;   // decorrelate the two sides
      for (int j = 0; j < 4; ++j) x[s] = diff_[4 * s + j].process(x[s], kDiff[j] * kRatio * sk, j < 2 ? g1 : g2);
    }
    // Figure-eight tank. Each half feeds the other.
    const float in0 = x[0] + fb_[1];
    const float in1 = x[1] + fb_[0];
    const float tin[2] = {in0, in1};
    for (int i = 0; i < 2; ++i) {
      const float m = modDepth_ * (0.6f * lfo_[i].next() + 0.4f * drift_[i].next());
      float y = ap1_[i].process(tin[i], kPlateAp1[i] * k + modDepth_ + 2.f + m, 0.7f);
      del1w(i, y);
      y = del_[2 * i].readLinear(kPlateDel1[i] * k);
      y = freeze_ ? y : lowCut_[i].process(damp_[i].process(y));
      y *= g_[i];
      y = ap2_[i].process(y, kPlateAp2[i] * k, 0.5f);
      del_[2 * i + 1].write(undenormal(y));
      fb_[i] = loopSafety(del_[2 * i + 1].readLinear(kPlateDel2[i] * k) * g_[i]);
    }
    // Output taps (Dattorro's table; left half = 0, right half = 1). Read
    // fractionally so the taps glide with SIZE instead of stepping.
    float t[14];
    for (int j = 0; j < 14; ++j) t[j] = kPlateTaps[j] * k;
    const DelayLine &aD1 = del_[0], &aD2 = del_[1], &bD1 = del_[2], &bD2 = del_[3];
    outL = 0.6f * kOut * (bD1.readLinear(t[0]) + bD1.readLinear(t[1]) - ap2_[1].atLinear(t[2]) + bD2.readLinear(t[3]) -
                   aD1.readLinear(t[4]) - ap2_[0].atLinear(t[5]) - aD2.readLinear(t[6]));
    outR = 0.6f * kOut * (aD1.readLinear(t[7]) + aD1.readLinear(t[8]) - ap2_[0].atLinear(t[9]) + aD2.readLinear(t[10]) -
                   bD1.readLinear(t[11]) - ap2_[1].atLinear(t[12]) - bD2.readLinear(t[13]));
  }

 private:
  void del1w(int i, float y) { del_[2 * i].write(undenormal(y)); }

  static constexpr float kRatio = 48000.f / 29761.f;
  static constexpr float kOut = 0.55f;   // level-matched with the FDN spaces

  DelayLine del_[4];
  ModAllpass ap1_[2], ap2_[2], diff_[8];
  OnePoleLP damp_[2], bw_[2];
  OnePoleHP lowCut_[2];
  Drift drift_[2];
  Lfo lfo_[2];
  float fb_[2] = {}, g_[2] = {};
  float scale_ = 1.f, rt60_ = 4.f, dampHz_ = 6000.f, modDepth_ = 24.f, diffusion_ = 1.f;
  bool freeze_ = false;
};

// Mid/side width, 0 (mono) .. 2 (200%), with the side's bass removed so the
// low end stays solid and mono-compatible. Level-compensated above 100%.
class Widener {
 public:
  void setWidth(float w) {
    w_ = clampf(w, 0.f, 2.f);
    norm_ = w_ > 1.f ? fsqrt(2.f / (1.f + w_ * w_)) : 1.f;
  }
  void setBassMonoHz(float hz) { lp_.setCutoff(hz); }
  void process(float &l, float &r) {
    const float m = 0.5f * (l + r);
    float s = 0.5f * (l - r);
    s = (s - lp_.process(s)) * w_;
    l = norm_ * (m + s);
    r = norm_ * (m - s);
  }
 private:
  OnePoleLP lp_;
  float w_ = 1.f, norm_ = 1.f;
};

// Peak follower with separate attack and release (ms, at 48 kHz unless the
// caller scales them).
class EnvFollower {
 public:
  void set(float attackMs, float releaseMs) { a_ = timeCoef(attackMs); r_ = timeCoef(releaseMs); }
  float process(float x) {
    const float v = absf(x);
    z_ += (v > z_ ? a_ : r_) * (v - z_);
    return z_;
  }
  float value() const { return z_; }
  void reset() { z_ = 0.f; }
 private:
  float a_ = 1.f, r_ = 0.001f, z_ = 0.f;
};

}  // namespace hfh
