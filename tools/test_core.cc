// Desktop tests for the HFH core library.
//   g++ -O2 -std=c++17 -I core/hfh tools/test_core.cc -o test_core && ./test_core
#include "hfh.h"
#include "hfh_space.h"

#include <cmath>
#include <cstdio>
#include <vector>

using namespace hfh;

static int g_fail = 0, g_pass = 0;
#define CHECK(cond, ...)                                   \
  do {                                                     \
    if (cond) { ++g_pass; }                                \
    else { ++g_fail; printf("FAIL %s:%d  ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } \
  } while (0)

static const float fs = kSampleRate;

// Steady-state gain of a filter at a frequency, by running a sine through it.
template <class F>
static float gainAt(F &&proc, float hz) {
  double in = 0, out = 0;
  const int n = (int)fs;
  for (int i = 0; i < n; ++i) {
    float x = sinf(2.f * (float)M_PI * hz * i / fs);
    float y = proc(x);
    if (i > n / 2) { in += x * x; out += y * y; }
  }
  return (float)std::sqrt(out / in);
}

static void testMath() {
  float worst = 0;
  for (float x = -20.f; x < 20.f; x += 0.01f) worst = std::max(worst, std::fabs(fexp2(x) / std::exp2(x) - 1.f));
  CHECK(worst < 1e-4f, "fexp2 rel err %g", worst);

  worst = 0;
  for (float x = 1e-4f; x < 1e4f; x *= 1.01f) worst = std::max(worst, std::fabs(flog2(x) - std::log2(x)));
  CHECK(worst < 2e-4f, "flog2 abs err %g", worst);

  worst = 0;
  for (float x = -50.f; x < 50.f; x += 0.003f) worst = std::max(worst, std::fabs(fsin(x) - std::sin(x)));
  CHECK(worst < 2e-5f, "fsin abs err %g", worst);

  worst = 0;
  for (float x = 0.001f; x < 1.42f; x += 0.001f) worst = std::max(worst, std::fabs(ftan(x) / std::tan(x + 1e-9f) - 1.f));
  CHECK(worst < 1e-3f, "ftan rel err %g (to 0.45 fs)", worst);

  CHECK(std::fabs(dbToGain(-6.0206f) - 0.5f) < 1e-3f, "dbToGain");
  CHECK(std::fabs(gainToDb(0.5f) + 6.0206f) < 0.01f, "gainToDb");
  CHECK(std::fabs(expMap(0.5f, 20.f, 20000.f) - 632.46f) < 1.f, "expMap midpoint %f", expMap(0.5f, 20.f, 20000.f));
  worst = 0;
  for (float x = -4.f; x < 4.f; x += 0.01f) worst = std::max(worst, std::fabs(ftanh(x) - std::tanh(x)));
  CHECK(worst < 0.025f, "ftanh abs err %g", worst);
  CHECK(ftanh(10.f) == 1.f && softclip(-10.f) == -1.f, "saturators bounded");

  float d, w;
  equalPowerGains(0.5f, d, w);
  CHECK(std::fabs(d * d + w * w - 1.f) < 1e-5f, "equal power");
}

static void testSmooth() {
  Smoother s(10.f);
  s.snap(0.f);
  s.setTarget(1.f);
  float v = 0;
  for (int i = 0; i < (int)msToSamples(10.f); ++i) v = s.next();
  CHECK(std::fabs(v - 0.632f) < 0.01f, "smoother 63%% at tau: %f", v);

  Smoother b(10.f);
  b.snap(0.f);
  b.setTarget(1.f);
  float vb = b.nextBlock((uint32_t)msToSamples(10.f));
  CHECK(std::fabs(vb - 0.632f) < 0.01f, "block smoother %f", vb);

  Ramp r(10.f);
  r.snap(0.f);
  r.setTarget(1.f);
  int n = 0;
  while (r.busy()) { r.next(); ++n; }
  CHECK(std::abs(n - 480) <= 1 && r.value() == 1.f, "ramp arrives on time (%d samples)", n);
}

static void testFilters() {
  Svf f;
  f.set(1000.f, 0.7071f);
  float g = gainAt([&](float x) { return f.process(x, Svf::kLowPass); }, 1000.f);
  CHECK(std::fabs(20 * std::log10(g) + 3.01f) < 0.3f, "SVF LP -3 dB at cutoff: %.2f dB", 20 * std::log10(g));
  f.reset();
  g = gainAt([&](float x) { return f.process(x, Svf::kLowPass); }, 100.f);
  CHECK(std::fabs(g - 1.f) < 0.01f, "SVF LP passband %f", g);
  f.reset();
  g = gainAt([&](float x) { return f.process(x, Svf::kHighPass); }, 100.f);
  CHECK(g < 0.02f, "SVF HP stopband %f", g);

  Svf24 f4;
  f4.set(1000.f, 0.7071f);
  g = gainAt([&](float x) { return f4.process(x, Svf::kLowPass); }, 1000.f);
  CHECK(std::fabs(20 * std::log10(g) + 3.01f) < 0.5f, "SVF24 Butterworth -3 dB: %.2f dB", 20 * std::log10(g));
  f4.reset();
  g = gainAt([&](float x) { return f4.process(x, Svf::kLowPass); }, 4000.f);
  CHECK(20 * std::log10(g) < -45.f, "SVF24 slope: %.1f dB two octaves up", 20 * std::log10(g));

  // Fast cutoff sweep at high resonance must stay finite and bounded.
  Svf s;
  Rng rng;
  float peak = 0;
  for (int i = 0; i < 48000 * 2; ++i) {
    s.set(expMap(0.5f + 0.5f * std::sin(i * 0.01f), 20.f, 20000.f), 15.f);
    float y = s.process(rng.bipolar() * 0.5f, Svf::kLowPass);
    peak = std::max(peak, std::fabs(y));
    if (!std::isfinite(y)) { peak = 1e9; break; }
  }
  CHECK(peak < 50.f, "SVF stable under fast resonant sweep (peak %.2f)", peak);

  OnePoleLP lp;
  lp.setCutoff(1000.f);
  g = gainAt([&](float x) { return lp.process(x); }, 1000.f);
  CHECK(std::fabs(20 * std::log10(g) + 3.f) < 0.5f, "one-pole -3 dB: %.2f", 20 * std::log10(g));

  DCBlocker dc;
  float y = 0;
  for (int i = 0; i < 48000; ++i) y = dc.process(1.f);
  CHECK(std::fabs(y) < 0.01f, "DC blocker removes DC (%f)", y);
}

static void testDelay() {
  std::vector<float> mem(1024);
  DelayLine d;
  d.init(mem.data(), 1024);
  for (int i = 0; i < 100; ++i) d.write((float)i);
  CHECK(d.at(0) == 99.f && d.at(10) == 89.f, "delay integer read");
  CHECK(std::fabs(d.readLinear(10.5f) - 88.5f) < 1e-4f, "delay linear read");
  CHECK(std::fabs(d.readHermite(10.25f) - 88.75f) < 1e-4f, "hermite exact on a ramp");
  // Hermite on a sine should be much closer than linear.
  DelayLine s;
  s.init(mem.data(), 1024);
  const float hz = 3000.f;
  for (int i = 0; i < 1000; ++i) s.write(std::sin(2 * M_PI * hz * i / fs));
  double eL = 0, eH = 0;
  for (float dd = 5.f; dd < 500.f; dd += 0.37f) {
    float truth = std::sin(2 * M_PI * hz * (999 - dd) / fs);
    eL = std::max(eL, (double)std::fabs(s.readLinear(dd) - truth));
    eH = std::max(eH, (double)std::fabs(s.readHermite(dd) - truth));
  }
  CHECK(eH < eL * 0.5, "hermite beats linear (%.4f vs %.4f)", eH, eL);
}

static void testMod() {
  Rng r;
  float lo = 1, hi = -1;
  for (int i = 0; i < 100000; ++i) { float v = r.bipolar(); lo = std::min(lo, v); hi = std::max(hi, v); }
  CHECK(lo >= -1.f && hi <= 1.f && lo < -0.99f && hi > 0.99f, "rng range %f..%f", lo, hi);

  Drift dr(5);
  dr.setRate(2.f);
  float maxStep = 0, prev = dr.next(), mx = 0;
  for (int i = 0; i < 48000 * 5; ++i) { float v = dr.next(); maxStep = std::max(maxStep, std::fabs(v - prev)); prev = v; mx = std::max(mx, std::fabs(v)); }
  CHECK(mx <= 1.f && maxStep < 0.001f, "drift smooth and bounded (step %g)", maxStep);

  Lfo l;
  l.setRate(5.f);
  int crossings = 0;
  float p = l.next();
  for (int i = 1; i < 48000; ++i) { float v = l.next(); if (p < 0 && v >= 0) ++crossings; p = v; }
  CHECK(crossings == 5 || crossings == 4, "lfo rate (%d up-crossings in 1 s)", crossings);

  Ramper rp;
  rp.setMode(Ramper::kBounce);
  rp.setShape(Ramper::kLinear);
  rp.setTime(0.5f);
  float top = 0;
  int topAt = 0;
  for (int i = 0; i < 48000; ++i) { float v = rp.next(); if (v > top) { top = v; topAt = i; } }
  CHECK(top > 0.999f && std::abs(topAt - 24000) < 50, "bounce reaches top at 0.5 s (%d)", topAt);
  Ramper rf;
  rf.setMode(Ramper::kFall);
  rf.setTime(0.1f);
  float v = 1;
  for (int i = 0; i < 9600; ++i) v = rf.next();
  CHECK(v < 1e-4f, "fall ramps to 0 and holds (%f)", v);
}

static void testGrain() {
  CHECK(windowHann(0.f) < 1e-6f && std::fabs(windowHann(0.5f) - 1.f) < 1e-4f && windowHann(1.f) < 1e-6f, "hann shape");
  // Overlapping Hann windows at 50% sum to 1 (no amplitude ripple in clouds).
  float worst = 0;
  for (float p = 0; p < 0.5f; p += 0.01f) worst = std::max(worst, std::fabs(windowHann(p) + windowHann(p + 0.5f) - 1.f));
  CHECK(worst < 1e-4f, "hann overlap-add flat (%g)", worst);
  CHECK(windowTukey(0.5f, 0.3f) == 1.f && windowTukey(0.f, 0.3f) < 1e-6f, "tukey shape");
}

static void testCharacter() {
  CHECK(std::fabs(quantizeClock(1.f, 4, 12) - 1.f) < 1e-4f, "clock top = 1");
  CHECK(std::fabs(quantizeClock(0.f, 4, 1) - 1.f / 16.f) < 1e-4f, "clock bottom 4 oct = 1/16");
  CHECK(std::fabs(quantizeClock(0.76f, 4, 1) - 0.5f) < 1e-3f, "clock snaps to octaves");

  TapeSat t;
  t.setDrive(1.f);
  float g = gainAt([&](float x) { return t.process(x * 0.01f) * 100.f; }, 1000.f);
  CHECK(std::fabs(g - 1.f) < 0.03f, "tape sat unity at low level (%f)", g);
  t.setDrive(8.f);
  float peak = 0;
  for (int i = 0; i < 48000; ++i) peak = std::max(peak, std::fabs(t.process(3.f * std::sin(i * 0.05f))));
  CHECK(peak < 0.6f, "tape sat compresses hot input (peak %f)", peak);

  Clock c;
  c.setRate(0.25f, true);
  g = gainAt([&](float x) { return c.process(x); }, 12000.f);
  CHECK(g < 0.1f, "clock 1/4 removes highs above its Nyquist (%f)", g);
  c.setRate(0.25f, true);
  g = gainAt([&](float x) { return c.process(x); }, 500.f);
  CHECK(g > 0.85f, "clock 1/4 keeps lows (%f)", g);

  std::vector<float> mem(Stability::kBufferFloats);
  Stability st;
  st.init(mem.data());
  st.setAmount(1.f);
  float mx = 0;
  bool finite = true;
  for (int i = 0; i < 48000 * 3; ++i) {
    float l = std::sin(i * 0.02f) * 0.5f, r = l;
    st.process(l, r);
    finite = finite && std::isfinite(l) && std::isfinite(r);
    mx = std::max(mx, std::fabs(l));
  }
  CHECK(finite && mx < 0.7f && mx > 0.3f, "stability full: stable, level kept (%f)", mx);
  // At 0 it should be (nearly) transparent after the smoother settles.
  Stability st0;
  st0.init(mem.data());
  st0.setAmount(0.f);
  double err = 0;
  for (int i = 0; i < 48000; ++i) {
    float x = std::sin(i * 0.02f) * 0.5f, l = x, r = x;
    st0.process(l, r);
    if (i > 24000) err = std::max(err, (double)std::fabs(l - x));
  }
  CHECK(err < 0.01, "stability 0 is transparent (%g)", err);
}

static void testReverb() {
  static std::vector<float> mem(Haze::kBufferFloats);
  for (float target : {1.5f, 6.f}) {
    Haze h;
    h.init(mem.data());
    h.setDecay(target);
    h.setDamping(20000.f);
    h.setModulation(0.f);
    // Steady noise in, then silence; measure the -30 dB time of the tail (x2 = RT60).
    Rng rng;
    const int n = (int)(fs * (target * 2.f + 2.f));
    std::vector<float> e(n);
    for (int i = 0; i < n; ++i) {
      float x = i < (int)fs ? rng.bipolar() * 0.3f : 0.f, l, r;
      h.process(x, x, l, r);
      e[i] = l * l + r * r;
    }
    // 50 ms RMS windows after the input stops
    auto rmsDb = [&](int at) { double s = 0; for (int k = 0; k < 2400; ++k) s += e[at + k]; return 10 * std::log10(s / 2400 + 1e-30); };
    int start = (int)fs + 4800;
    double ref = rmsDb(start);
    int t = start;
    while (t + 2400 < n && rmsDb(t) > ref - 30.0) t += 480;
    float rt = 2.f * (t - start) / fs;
    CHECK(std::fabs(rt / target - 1.f) < 0.25f, "Haze RT60 %.2f s for target %.2f s", rt, target);
  }
  // Freeze holds the tail
  Haze f;
  f.init(mem.data());
  f.setDecay(2.f);
  Rng rng;
  float l, r;
  for (int i = 0; i < 48000; ++i) { float x = rng.bipolar() * 0.3f; f.process(x, x, l, r); }
  f.setFreeze(true);
  double a = 0, b = 0;
  for (int i = 0; i < 48000 * 6; ++i) {
    f.process(rng.bipolar(), rng.bipolar(), l, r);   // input ignored while frozen
    if (i < 48000) a += l * l; else if (i >= 48000 * 5) b += l * l;
  }
  float dropDb = (float)(10 * std::log10(b / a));
  CHECK(dropDb > -6.f && dropDb < 1.f, "freeze holds the tail (%.1f dB over 5 s)", dropDb);
}

// Estimate the dominant frequency by counting upward zero crossings.
static float zcFreq(const std::vector<float> &v, int from, int to) {
  int c = 0;
  for (int i = from + 1; i < to; ++i) if (v[i - 1] < 0 && v[i] >= 0) ++c;
  return c * fs / (to - from);
}

static void testPitchAndGrains() {
  static std::vector<float> mem(PitchShifter::kBufferFloats);
  for (float st : {12.f, 7.f, -12.f}) {
    PitchShifter ps;
    ps.init(mem.data());
    ps.setSemitones(st);
    std::vector<float> out(48000);
    for (int i = 0; i < 48000; ++i) out[i] = ps.process(std::sin(2 * M_PI * 300.0 * i / fs));
    float f = zcFreq(out, 9600, 48000), want = 300.f * std::pow(2.f, st / 12.f);
    CHECK(std::fabs(f / want - 1.f) < 0.03f, "pitch shift %+.0f st: %.1f Hz (want %.1f)", st, f, want);
  }

  static std::vector<float> buf(1 << 16);
  DelayLine src;
  src.init(buf.data(), 1 << 16);
  for (int i = 0; i < 30000; ++i) src.write(std::sin(2 * M_PI * 400.0 * i / fs));
  GrainCloud cloud;
  cloud.init(&src);
  cloud.setTaper(1.f);
  GrainSpec s{2000.f, 2.f, 9600.f, 0.5f, 1.f};
  CHECK(cloud.spawn(s), "grain spawns");
  std::vector<float> out(9600);
  for (int i = 0; i < 9600; ++i) { float l, r; cloud.process(l, r); out[i] = l; src.write(std::sin(2 * M_PI * 400.0 * (30000 + i) / fs)); }
  float f = zcFreq(out, 2000, 7600);
  CHECK(std::fabs(f / 800.f - 1.f) < 0.03f, "grain at 2x plays an octave up: %.1f Hz", f);
  CHECK(cloud.activeCount() == 0, "grain finishes after its length");
  CHECK(std::fabs(out[0]) < 1e-3f && std::fabs(out[9599]) < 2e-3f, "grain starts and ends silent");
  for (int i = 0; i < 20; ++i) cloud.spawn(s);
  CHECK(cloud.activeCount() == GrainCloud::kMaxGrains, "voice limit respected");

  GrainScheduler sch(3);
  sch.setDensity(10.f);
  int n = 0;
  for (int i = 0; i < 48000 * 10; ++i) n += sch.tick() ? 1 : 0;
  CHECK(n > 85 && n < 115, "scheduler density ~10/s (%d in 10 s)", n);
}


// -30 dB time (x2 = RT60) of a stereo process after 1 s of noise.
template <class Proc>
static float measureRt(Proc &&proc, float target) {
  Rng rng(5);
  const int n = (int)(fs * (target * 2.f + 2.f));
  std::vector<float> e(n);
  for (int i = 0; i < n; ++i) {
    float x = i < (int)fs ? rng.bipolar() * 0.3f : 0.f, l, r;
    proc(x, l, r);
    e[i] = l * l + r * r;
  }
  auto rmsDb = [&](int at) { double s = 0; for (int k = 0; k < 2400; ++k) s += e[at + k]; return 10 * std::log10(s / 2400 + 1e-30); };
  const int start = (int)fs + 4800;
  const double ref = rmsDb(start);
  int t = start;
  while (t + 2400 < n && rmsDb(t) > ref - 30.0) t += 480;
  return 2.f * (t - start) / fs;
}

static void testSpace() {
  // Fdn8 at full and half rate: decay accurate in seconds.
  static std::vector<float> mem(Fdn8::bufferFloats(8192, 1024));
  for (float rate : {48000.f, 24000.f}) {
    for (float target : {2.f, 8.f}) {
      Fdn8 f;
      f.init(mem.data(), 8192, 1024, rate, kFdnLineMs, kFdnApMs, 1u);
      f.setDecay(target);
      f.setTone(20000.f, 1.f);
      f.setLowCut(5.f);
      f.updateGains();
      int phase = 0;
      float hl = 0.f, hr = 0.f;
      float rt = measureRt([&](float x, float &l, float &r) {
        if (rate > 30000.f || (phase ^= 1)) f.tick(x, x, hl, hr);
        l = hl; r = hr;
      }, target);
      CHECK(std::fabs(rt / target - 1.f) < 0.25f, "Fdn8 @%.0f RT60 %.2f s for %.2f s", rate, rt, target);
    }
  }
  // Plate: decay accurate, freeze holds and stays bounded.
  static std::vector<float> pm(PlateTank::kBufferFloats);
  for (float target : {2.f, 6.f}) {
    PlateTank p;
    p.init(pm.data(), 3u);
    p.setDecay(target);
    p.setDamping(20000.f);
    p.updateGains();
    float rt = measureRt([&](float x, float &l, float &r) { p.process(x, x, l, r); }, target);
    CHECK(std::fabs(rt / target - 1.f) < 0.25f, "PlateTank RT60 %.2f s for %.2f s", rt, target);
  }
  PlateTank p;
  p.init(pm.data(), 3u);
  p.setDecay(3.f);
  p.updateGains();
  Rng rng;
  float l, r, peak = 0.f;
  bool finite = true;
  for (int i = 0; i < 48000; ++i) { float x = rng.bipolar() * 0.5f; p.process(x, x, l, r); }
  p.setFreeze(true);
  p.updateGains();
  double a = 0, b = 0;
  for (int i = 0; i < 48000 * 8; ++i) {
    p.process(rng.bipolar(), rng.bipolar(), l, r);
    if (!std::isfinite(l) || !std::isfinite(r)) finite = false;
    peak = std::max(peak, std::fabs(l));
    if (i < 48000) a += l * l; else if (i >= 48000 * 7) b += l * l;
  }
  float dropDb = (float)(10 * std::log10(b / a));
  CHECK(finite && peak < 2.f && dropDb > -6.f && dropDb < 1.f, "plate freeze holds (%.1f dB over 7 s, peak %.2f)", dropDb, peak);

  // Widener: 0% is mono, 100% untouched, bass stays mono.
  Widener w;
  w.setBassMonoHz(150.f);
  w.setWidth(0.f);
  float wl = 1.f, wr = -1.f;
  w.process(wl, wr);
  CHECK(std::fabs(wl - wr) < 1e-6f, "width 0%% is mono");
  Widener w2;
  w2.setBassMonoHz(1.f);
  w2.setWidth(1.f);
  float sum = 0.f;
  for (int i = 0; i < 4800; ++i) { float a2 = std::sin(i * 0.3f), b2 = std::cos(i * 0.17f), x1 = a2, y1 = b2; w2.process(x1, y1); if (i > 2400) sum += std::fabs(x1 - a2) + std::fabs(y1 - b2); }
  CHECK(sum / 2400.f < 0.01f, "width 100%% is transparent (%g)", sum / 2400.f);

  // HalfRate passes audio below 9 kHz at unity.
  HalfRate h;
  h.init();
  float g = gainAt([&](float x) { float a3 = x, b3 = x, o1, o2; if (h.push(a3, b3)) h.put(a3, b3); h.pull(o1, o2); return o1; }, 1000.f);
  CHECK(std::fabs(g - 1.f) < 0.05f, "HalfRate passes 1 kHz at unity (%.3f)", g);
  // FreqShifter: a 1 kHz tone shifted +100 Hz lands at 1100, and the
  // mirror at 900 is at least 18 dB down (up and down outputs).
  {
    auto tonePower = [](const std::vector<float> &x, double f) {
      const double w = 2.0 * 3.14159265358979 * f / 48000.0, c = 2.0 * std::cos(w);
      double s1 = 0, s2 = 0;
      for (float v : x) { const double s0 = v + c * s1 - s2; s2 = s1; s1 = s0; }
      return s1 * s1 + s2 * s2 - c * s1 * s2;
    };
    FreqShifter fsh;
    fsh.setShift(100.f, 48000.f);
    std::vector<float> up, dn;
    for (int n = 0; n < 48000; ++n) {
      float d;
      const float u = fsh.process(std::sin(2.f * 3.14159265f * 1000.f * (float)n / 48000.f), d);
      if (n > 2000) { up.push_back(u); dn.push_back(d); }
    }
    const double upRej = 10.0 * std::log10(tonePower(up, 1100.0) / tonePower(up, 900.0));
    const double dnRej = 10.0 * std::log10(tonePower(dn, 900.0) / tonePower(dn, 1100.0));
    CHECK(upRej > 18.0 && dnRej > 18.0, "FreqShifter sideband rejection up %.1f dB, down %.1f dB", upRej, dnRej);
  }
  // ModeFader: swaps exactly once, at silence, and returns to unity.
  {
    ModeFader mf;
    mf.init(10.f, 48000.f);
    mf.force(0);
    mf.request(3);
    int swaps = 0;
    float gAtSwap = 1.f, g = 0.f;
    for (int i = 0; i < 4800; ++i) { bool sw; g = mf.next(sw); if (sw) { ++swaps; gAtSwap = g; } }
    CHECK(swaps == 1 && gAtSwap < 1e-6f && g > 0.999f && mf.mode() == 3, "ModeFader swaps once at silence (%d swaps)", swaps);
  }
}


int main() {
  testMath();
  testSmooth();
  testFilters();
  testDelay();
  testMod();
  testGrain();
  testCharacter();
  testReverb();
  testPitchAndGrains();
  testSpace();
  printf("%d passed, %d failed\n", g_pass, g_fail);
  return g_fail ? 1 : 0;
}
