// Desktop listening test for Backwards Sky.
#include "backwards_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = bs::BackwardsSky;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(16.f), [](FX &f) { f.setLength(1.5f); f.setRegen(0.3f); f.setMix(0.5f); });
    writeWav(dir + "/backwards_sky_bells.wav", o);
    report("backwards sky bells", o);
  }
  {
    Buf o = g_rig.run(padPhrase(20.f), [](FX &f) { f.setLength(2.5f); f.setRegen(0.6f); f.setBlend(0.3f); f.setMix(0.6f); });
    writeWav(dir + "/backwards_sky_pad_cascade.wav", o);
    report("backwards sky pad cascade", o);
  }
  measure(g_rig, "backwards sky wet", [](FX &f) { f.setLength(1.f); f.setRegen(0.f); f.setMix(1.f); }, 1.3f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setLength(2.5f); f.setRegen(1.f); f.setBlend(1.f); f.setMix(1.f); f.setSmear(1.f); });
    report("backwards sky stress", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setLength(0.15f + 2.3f * (0.5f + 0.5f * std::sin(t * 3.f))); f.setRegen(0.5f + 0.5f * std::sin(t * 1.7f)); });
    reportJump("backwards sky pad dance", o);
  }
  return 0;
}
