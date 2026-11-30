// Desktop listening test for Orbit.
#include "orbit_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = ob::Orbit;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(20.f), [](FX &f) { f.setSpeed(0.3f); f.setRadius(0.7f); f.setDecay(10.f); f.setMix(0.55f); });
    writeWav(dir + "/orbit_bells.wav", o);
    report("orbit bells", o);
  }
  {
    Buf o = g_rig.run(padPhrase(24.f), [](FX &f) { f.setSpeed(1.2f); f.setRadius(1.f); f.setMoons(3); f.setDecay(15.f); f.setMix(0.6f); });
    writeWav(dir + "/orbit_pad_fast.wav", o);
    report("orbit pad fast", o);
  }
  measure(g_rig, "orbit wet", [](FX &f) { f.setDecay(5.f); f.setMix(1.f); }, 5.f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setSpeed(3.f); f.setRadius(1.f); f.setDecay(30.f); f.setSize(1.f); f.setMix(1.f); });
    report("orbit stress", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setSpeed(0.01f + 3.f * (0.5f + 0.5f * std::sin(t * 3.f))); f.setRadius(0.5f + 0.5f * std::sin(t * 1.7f)); f.setMoons(1 + ((int)(t * 2.f)) % 3); });
    reportJump("orbit pad dance", o);
  }
  return 0;
}
