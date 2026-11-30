// Desktop listening test for Cloud Chamber.
#include "cloud_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = cc::CloudChamber;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(20.f), [](FX &f) { f.setDensity(0.7f); f.setDecay(12.f); f.setMix(0.5f); });
    writeWav(dir + "/cloud_chamber_bells.wav", o);
    report("cloud chamber bells", o);
  }
  {
    Buf o = g_rig.run(padPhrase(24.f), [](FX &f) { f.setSize(1.f); f.setDensity(1.f); f.setDecay(25.f); f.setMix(0.6f); });
    writeWav(dir + "/cloud_chamber_pad_fog.wav", o);
    report("cloud chamber pad fog", o);
  }
  measure(g_rig, "cloud chamber wet", [](FX &f) { f.setDecay(5.f); f.setMix(1.f); }, 5.f);
  measure(g_rig, "cloud chamber wet dense", [](FX &f) { f.setDensity(1.f); f.setDecay(5.f); f.setMix(1.f); }, 5.f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setSize(1.f); f.setDensity(1.f); f.setDecay(60.f); f.setMix(1.f); f.setModulation(1.f); f.setWidth(2.f); },
                      [](FX &f, float t) { if (t > 3.f) f.setFreeze(true); });
    report("cloud chamber stress freeze", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setDensity(0.5f + 0.5f * std::sin(t * 3.f)); f.setDecay(1.f + 30.f * (0.5f + 0.5f * std::sin(t * 1.7f))); f.setSize(0.5f + 0.5f * std::sin(t)); });
    reportJump("cloud chamber pad dance", o);
  }
  return 0;
}
