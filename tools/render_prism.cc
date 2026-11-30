// Desktop listening test for Prism.
#include "prism_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = pr::Prism;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(20.f), [](FX &f) { f.setRefract(0.5f); f.setDisperse(200.f); f.setMix(0.55f); });
    writeWav(dir + "/prism_bells.wav", o);
    report("prism bells", o);
  }
  {
    Buf o = g_rig.run(padPhrase(24.f), [](FX &f) { f.setRefract(0.8f); f.setDisperse(400.f); f.setDecay(15.f); f.setMix(0.6f); });
    writeWav(dir + "/prism_pad.wav", o);
    report("prism pad", o);
  }
  measure(g_rig, "prism wet", [](FX &f) { f.setRefract(0.f); f.setDisperse(0.f); f.setDecay(5.f); f.setMix(1.f); }, 5.f);
  measure(g_rig, "prism wet refracting", [](FX &f) { f.setRefract(1.f); f.setDisperse(300.f); f.setDecay(5.f); f.setMix(1.f); }, 5.f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setRefract(1.f); f.setDisperse(400.f); f.setDecay(60.f); f.setSize(1.f); f.setMix(1.f); });
    report("prism stress", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setRefract(0.5f + 0.5f * std::sin(t * 3.f)); f.setDisperse(200.f + 200.f * std::sin(t * 1.7f)); });
    reportJump("prism pad dance", o);
  }
  return 0;
}
