// Compiles every HFH core module with the NTS-3 compiler flags (CI check).
#include "hfh.h"
#include "hfh_space.h"
// Instantiate everything so the compiler checks and sizes it all.
using namespace hfh;
static float mem[Stability::kBufferFloats + 4096];
float smoke(const float* in, float* out, unsigned n) {
  static Smoother s; static Ramp r; static Svf f; static Svf24 f4; static OnePoleLP lp; static OnePoleHP hp; static DCBlocker dc;
  static DelayLine d; static Drift dr; static Lfo l; static Ramper rp; static ArEnv env; static TapeSat ts; static Clock c; static Stability st;
  static bool init = false;
  if (!init) { d.init(mem, 4096); st.init(mem + 4096); init = true; }
  f.set(expMap(in[0], 20.f, 20000.f), 0.7f); f4.set(1000.f, 1.f); c.setRate(quantizeClock(in[1], 4, 12), true); ts.setDrive(4.f); st.setAmount(0.5f);
  float acc = 0;
  for (unsigned i = 0; i < n; ++i) {
    float x = in[i];
    x = f.process(x, Svf::kLowPass) + f4.process(x, Svf::kHighPass) + lp.process(x) + hp.process(x) + dc.process(x);
    d.write(x); x += d.readHermite(100.5f + l.next() * dr.next()) * s.next() * r.next() * rp.next() * env.next();
    x = c.process(ts.process(x)) * windowHann(0.3f) * windowTukey(0.2f, 0.5f);
    float L = x, R = x; st.process(L, R); out[i] = L + R + fpow(2.f, in[i]) + gainToDb(x) + ftanh(x) + fsin(x);
    acc += out[i];
  }
  return acc;
}

// The Spaces building blocks (hfh_space.h).
static float smem[Fdn8::bufferFloats(1024, 256) + PlateTank::kBufferFloats + 1024];
float smoke_space(const float* in, float* out, unsigned n) {
  static Fdn8 fdn; static PlateTank plate; static HalfRate hr; static Widener w; static EnvFollower ef; static ModAllpass ap;
  static bool init = false;
  if (!init) {
    fdn.init(smem, 1024, 256, 24000.f, kFdnLineMs, kFdnApMs, 1u);
    plate.init(smem + Fdn8::bufferFloats(1024, 256), 2u);
    ap.init(smem + Fdn8::bufferFloats(1024, 256) + PlateTank::kBufferFloats, 1024);
    hr.init(); w.setBassMonoHz(150.f); ef.set(5.f, 100.f); init = true;
  }
  fdn.setDecay(in[0] * 10.f); fdn.setTone(5000.f, 0.5f); fdn.setScale(1.f); fdn.updateGains();
  plate.setDecay(4.f); plate.setScale(in[1]); plate.updateGains(); w.setWidth(in[2]);
  float acc = 0;
  for (unsigned i = 0; i < n; ++i) {
    float l = in[i], r = -in[i], a, b, c, d;
    if (hr.push(l, r)) { fdn.tick(l, r, a, b); hr.put(a, b); }
    hr.pull(a, b);
    plate.process(a, b, c, d);
    w.process(c, d);
    float g1, g2; panGains(in[i], g1, g2); rotateLR(c, d, g1, g2);
    out[i] = ap.process(c + d, 100.5f, 0.5f) + ef.process(c) + fdn.tap(3) + loopSafety(d);
    acc += out[i];
  }
  return acc;
}

float smoke_space2(const float* in, float* out, unsigned n) {
  static FreqShifter fs; static ModeFader mf; static Hilbert hb;
  fs.setShift(in[0] * 100.f, 24000.f); mf.init(20.f, 24000.f); mf.request((int)in[1]);
  float acc = 0;
  for (unsigned i = 0; i < n; ++i) { float d, a, b; bool sw; out[i] = fs.process(in[i], d) * mf.next(sw) + d; hb.process(in[i], a, b); acc += out[i] + a - b; }
  return acc;
}
