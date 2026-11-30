// Desktop listening test for Vast Plate.
#include "plate_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = vp::VastPlate;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(20.f), [](FX &f) { f.setSize(0.8f); f.setDecay(12.f); f.setMix(0.5f); });
    writeWav(dir + "/vast_plate_bells.wav", o);
    report("vast plate bells", o);
  }
  {
    Buf o = g_rig.run(padPhrase(24.f), [](FX &f) { f.setSize(1.f); f.setDecay(30.f); f.setMix(0.55f); f.setWidth(2.f); });
    writeWav(dir + "/vast_plate_pad_huge.wav", o);
    report("vast plate pad huge", o);
  }
  measure(g_rig, "vast plate wet", [](FX &f) { f.setSize(0.6f); f.setDecay(4.f); f.setMix(1.f); f.setPredelay(0.f); }, 4.f);
  measure(g_rig, "vast plate wet big", [](FX &f) { f.setSize(1.f); f.setDecay(10.f); f.setMix(1.f); f.setPredelay(0.f); }, 10.f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setSize(1.f); f.setDecay(60.f); f.setMix(1.f); f.setModulation(1.f); f.setWidth(2.f); },
                      [](FX &f, float t) { if (t > 3.f) f.setFreeze(true); });
    report("vast plate stress freeze", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setSize(0.5f + 0.5f * std::sin(t * 3.f)); f.setDecay(1.f + 20.f * (0.5f + 0.5f * std::sin(t * 1.7f))); });
    reportJump("vast plate pad dance", o);
  }
  return 0;
}
