// Desktop listening test for Basilica.
#include "basilica_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = bas::Basilica;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(24.f), [](FX &f) { f.setSize(0.8f); f.setDecay(18.f); f.setMix(0.5f); f.setPredelay(90.f); });
    writeWav(dir + "/basilica_bells.wav", o);
    report("basilica bells", o);
  }
  {
    Buf o = g_rig.run(padPhrase(26.f), [](FX &f) { f.setSize(1.f); f.setDecay(30.f); f.setMix(0.55f); });
    writeWav(dir + "/basilica_pad.wav", o);
    report("basilica pad", o);
  }
  measure(g_rig, "basilica wet", [](FX &f) { f.setSize(0.5f); f.setDecay(6.f); f.setMix(1.f); f.setPredelay(0.f); }, 6.f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setSize(1.f); f.setDecay(40.f); f.setMix(1.f); f.setModulation(1.f); f.setEchoes(1.f); f.setPredelay(250.f); });
    report("basilica stress", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setSize(0.5f + 0.5f * std::sin(t * 3.f)); f.setDecay(2.f + 30.f * (0.5f + 0.5f * std::sin(t * 1.7f))); f.setPredelay(125.f + 125.f * std::sin(t * 2.3f)); });
    reportJump("basilica pad dance", o);
  }
  return 0;
}
