// Desktop listening test for Ocean.
#include "ocean_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = oc::Ocean;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(24.f), [](FX &f) { f.setTide(0.15f); f.setWaves(0.7f); f.setDecay(14.f); f.setMix(0.5f); });
    writeWav(dir + "/ocean_bells.wav", o);
    report("ocean bells", o);
  }
  {
    Buf o = g_rig.run(padPhrase(30.f), [](FX &f) { f.setTide(0.08f); f.setWaves(1.f); f.setDecay(25.f); f.setMix(0.6f); f.setChorus(1.f); });
    writeWav(dir + "/ocean_pad_storm.wav", o);
    report("ocean pad storm", o);
  }
  measure(g_rig, "ocean wet calm", [](FX &f) { f.setWaves(0.f); f.setDecay(5.f); f.setMix(1.f); }, 5.f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setTide(1.f); f.setWaves(1.f); f.setDecay(60.f); f.setSize(1.f); f.setMix(1.f); f.setChorus(1.f); });
    report("ocean stress", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setTide(0.02f + 0.4f * (0.5f + 0.5f * std::sin(t * 3.f))); f.setWaves(0.5f + 0.5f * std::sin(t * 1.7f)); });
    reportJump("ocean pad dance", o);
  }
  return 0;
}
