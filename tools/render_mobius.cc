// Desktop listening test for Mobius.
#include "mobius_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = mb::Mobius;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(24.f), [](FX &f) { f.setSpiral(1.f); f.setRegen(0.8f); f.setMix(0.55f); });
    writeWav(dir + "/mobius_bells_barberpole.wav", o);
    report("mobius bells barber-pole +1", o);
  }
  {
    Buf o = g_rig.run(padPhrase(24.f), [](FX &f) { f.setSpiral(7.f); f.setRegen(0.7f); f.setMix(0.55f); });
    writeWav(dir + "/mobius_pad_fifths.wav", o);
    report("mobius pad fifths", o);
  }
  {
    Buf o = g_rig.run(padPhrase(24.f), [](FX &f) { f.setSpiral(-12.f); f.setRegen(0.7f); f.setMix(0.55f); });
    writeWav(dir + "/mobius_pad_sinking.wav", o);
    report("mobius pad sinking -12", o);
  }
  measure(g_rig, "mobius wet (no regen)", [](FX &f) { f.setRegen(0.f); f.setDecay(4.f); f.setMix(1.f); }, 4.f);
  {
    Buf in = noiseBurst(30.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setSpiral(12.f); f.setRegen(1.f); f.setDecay(20.f); f.setMix(1.f); });
    report("mobius stress +12 regen 100%", o);
    printf("%-44s level at 10 s %.1f dB, 28 s %.1f dB\n", "", rmsDb(o, 9.f, 10.f), rmsDb(o, 27.f, 28.f));
  }
  {
    Buf in = noiseBurst(30.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setSpiral(0.f); f.setRegen(1.f); f.setDecay(20.f); f.setMix(1.f); });
    report("mobius stress 0 regen 100%", o);
    printf("%-44s level at 10 s %.1f dB, 28 s %.1f dB\n", "", rmsDb(o, 9.f, 10.f), rmsDb(o, 27.f, 28.f));
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setSpiral(12.f * std::sin(t * 3.f)); f.setRegen(0.5f + 0.5f * std::sin(t * 1.7f)); });
    reportJump("mobius pad dance", o);
  }
  return 0;
}
