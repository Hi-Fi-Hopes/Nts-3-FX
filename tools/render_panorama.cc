// Desktop listening test for Panorama.
#include "panorama_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = pn::Panorama;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(20.f), [](FX &f) { f.setWidth(2.f); f.setDecay(12.f); f.setMix(0.5f); });
    writeWav(dir + "/panorama_bells_200.wav", o);
    report("panorama bells 200%", o);
  }
  {
    Buf o = g_rig.run(padPhrase(24.f), [](FX &f) { f.setWidth(1.6f); f.setSize(1.f); f.setDecay(25.f); f.setMix(0.55f); });
    writeWav(dir + "/panorama_pad.wav", o);
    report("panorama pad", o);
  }
  measure(g_rig, "panorama wet 100%", [](FX &f) { f.setWidth(1.f); f.setDecay(5.f); f.setMix(1.f); f.setPredelay(0.f); }, 5.f);
  measure(g_rig, "panorama wet 200%", [](FX &f) { f.setWidth(2.f); f.setDecay(5.f); f.setMix(1.f); f.setPredelay(0.f); }, 5.f);
  measure(g_rig, "panorama wet 0%", [](FX &f) { f.setWidth(0.f); f.setDecay(5.f); f.setMix(1.f); f.setPredelay(0.f); }, 5.f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setWidth(2.f); f.setDecay(40.f); f.setSize(1.f); f.setMix(1.f); f.setModulation(1.f); f.setPredelay(250.f); });
    report("panorama stress", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setWidth(1.f + std::sin(t * 3.f)); f.setDecay(1.f + 30.f * (0.5f + 0.5f * std::sin(t * 1.7f))); });
    reportJump("panorama pad dance", o);
  }
  return 0;
}
