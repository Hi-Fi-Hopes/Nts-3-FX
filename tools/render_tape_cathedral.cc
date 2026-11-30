// Desktop listening test for Tape Cathedral.
#include "tape_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = tc::TapeCathedral;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(20.f), [](FX &f) { f.setSpeed(0.4f); f.setIntensity(0.55f); f.setMix(0.5f); });
    writeWav(dir + "/tape_cathedral_bells.wav", o);
    report("tape cathedral bells", o);
  }
  {
    Buf o = g_rig.run(padPhrase(24.f), [](FX &f) { f.setSpeed(0.2f); f.setIntensity(0.8f); f.setHeads(6); f.setReverb(0.9f); f.setDecay(15.f); f.setMix(0.55f); });
    writeWav(dir + "/tape_cathedral_pad.wav", o);
    report("tape cathedral pad", o);
  }
  measure(g_rig, "tape cathedral wet", [](FX &f) { f.setIntensity(0.3f); f.setReverb(1.f); f.setDecay(5.f); f.setMix(1.f); }, 5.f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setSpeed(1.f); f.setIntensity(1.f); f.setHeads(6); f.setReverb(1.f); f.setDecay(20.f); f.setMix(1.f); f.setStability(1.f); });
    report("tape cathedral stress self-osc", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setSpeed(0.5f + 0.5f * std::sin(t * 3.f)); f.setIntensity(0.5f + 0.5f * std::sin(t * 1.7f)); f.setHeads(((int)(t * 2.f)) % 7); });
    reportJump("tape cathedral pad dance", o);
  }
  return 0;
}
