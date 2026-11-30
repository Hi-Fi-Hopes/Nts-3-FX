#pragma once
// Shared harness for the Spaces renders: runs an effect in 64-frame blocks,
// writes listening WAVs, and measures what a reverb should get right:
//   - no NaN/Inf, sane peaks under stress and fast pad moves
//   - stereo width (L/R correlation of the wet signal: 1 = mono, 0 = wide)
//   - decay: RT60 estimated from the tail after a noise burst
//   - clicks: the largest sample-to-sample jump
#include <cmath>
#include <functional>
#include <memory>
#include "demo_signals.h"

namespace demo {

template <class FX>
class Rig {
 public:
  Rig() : mem_(FX::kBufferFloats), fx_(new FX) {}
  using Setup = std::function<void(FX &)>;
  using Ctl = std::function<void(FX &, float)>;
  Buf run(const Buf &in, const Setup &setup, const Ctl &ctl = nullptr) {
    fx_->init(mem_.data());
    if (setup) setup(*fx_);
    Buf out(in.size());
    const uint32_t frames = in.size() / 2;
    for (uint32_t f = 0; f < frames; f += 64) {
      if (ctl) ctl(*fx_, (float)f / kFs);
      fx_->process(&in[2 * f], &out[2 * f], std::min<uint32_t>(64, frames - f));
    }
    return out;
  }
 private:
  std::vector<float> mem_;
  std::unique_ptr<FX> fx_;
};

inline float rmsDb(const Buf &v, float t0, float t1) {
  size_t a = (size_t)(t0 * kFs) * 2, b = std::min(v.size(), (size_t)(t1 * kFs) * 2);
  double s = 0;
  for (size_t i = a; i < b; ++i) s += (double)v[i] * v[i];
  return 10.f * std::log10((float)(s / std::max<size_t>(1, b - a)) + 1e-20f);
}

inline float correlation(const Buf &v, float t0, float t1) {
  size_t a = (size_t)(t0 * kFs), b = std::min(v.size() / 2, (size_t)(t1 * kFs));
  double lr = 0, ll = 0, rr = 0;
  for (size_t i = a; i < b; ++i) { lr += (double)v[2 * i] * v[2 * i + 1]; ll += (double)v[2 * i] * v[2 * i]; rr += (double)v[2 * i + 1] * v[2 * i + 1]; }
  return (float)(lr / std::sqrt(ll * rr + 1e-30));
}

inline float maxJump(const Buf &v) {
  float m = 0.f;
  for (size_t i = 2; i < v.size(); ++i) m = std::max(m, std::fabs(v[i] - v[i - 2]));
  return m;
}

inline Buf noiseBurst(float total, float len, float amp, unsigned seed = 1) {
  Buf b = silence(total);
  srand(seed);
  for (int i = 0; i < (int)(len * kFs); ++i) {
    b[2 * i] = ((rand() / (float)RAND_MAX) * 2.f - 1.f) * amp;
    b[2 * i + 1] = ((rand() / (float)RAND_MAX) * 2.f - 1.f) * amp;
  }
  return b;
}

inline Buf bellPhrase(float total) {
  Buf b = silence(total);
  addBell(b, 0.3f, 69, 0.35f);
  addBell(b, 1.5f, 76, 0.3f);
  addBell(b, 2.7f, 72, 0.3f);
  addBell(b, 4.6f, 81, 0.25f);
  return b;
}

inline Buf padPhrase(float total) {
  Buf b = silence(total);
  addPad(b, 0.2f, 6.f, {57, 64, 69, 76}, 0.5f);
  addBell(b, 7.f, 81, 0.25f);
  return b;
}

// Wet-only measurement after a 50 ms noise burst: width and RT60.
template <class FX>
void measure(Rig<FX> &rig, const char *name, const typename Rig<FX>::Setup &setupWet, float expectRt) {
  Buf in = noiseBurst(14.f, 0.05f, 0.5f, 7);
  Buf o = rig.run(in, setupWet);
  const float corr = correlation(o, 0.3f, 4.f);
  const float a = rmsDb(o, 1.0f, 1.5f), b = rmsDb(o, 3.0f, 3.5f);
  const float rt = (a - b) > 0.1f ? 60.f * 2.f / (a - b) : 999.f;
  bool bad = false;
  for (float s : o) if (!std::isfinite(s)) bad = true;
  printf("%-34s width corr %+.2f  RT60 ~%.1f s (set %.1f)  level %.1f dB  %s\n", name, corr, rt, expectRt, a, bad ? "NaN/Inf!" : "ok");
}

// Report with click check.
inline void reportJump(const char *name, const Buf &v) {
  report(name, v);
  printf("%-44s max jump %.3f\n", "", maxJump(v));
}

}  // namespace demo
