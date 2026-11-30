// Desktop listening test for Stasis.
#include "stasis_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = sx::Stasis;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    // Layering: three phrases painted into an infinite hold, then silence.
    Buf in = silence(40.f);
    addPad(in, 0.2f, 4.f, {57, 64, 69}, 0.45f);
    addBell(in, 6.f, 76, 0.3f);
    addBell(in, 7.f, 79, 0.3f);
    addPad(in, 12.f, 4.f, {53, 60, 65}, 0.45f);
    addPad(in, 20.f, 4.f, {50, 57, 62}, 0.45f);
    Buf o = g_rig.run(in, [](FX &f) { f.setHold(1.f); f.setBlur(0.5f); f.setFade(0.4f); f.setMix(0.6f); });
    writeWav(dir + "/stasis_layers.wav", o);
    report("stasis layers", o);
    printf("%-44s held level at 10 s %.1f dB, 18 s %.1f dB, 30 s %.1f dB, 39 s %.1f dB\n", "", rmsDb(o, 9.5f, 10.5f),
           rmsDb(o, 17.5f, 18.5f), rmsDb(o, 29.f, 30.f), rmsDb(o, 38.f, 39.f));
  }
  measure(g_rig, "stasis wet (decaying)", [](FX &f) { f.setHold(0.4f); f.setMix(1.f); }, 8.9f);
  {
    Buf in = noiseBurst(40.f, 20.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setHold(1.f); f.setBlur(1.f); f.setAdd(1.f); f.setFade(0.f); f.setMix(1.f); });
    report("stasis stress 20 s noise into hold", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setBlur(0.5f + 0.5f * std::sin(t * 3.f)); f.setHold(0.5f + 0.5f * std::sin(t * 1.7f)); f.setTouch(((int)(t * 3.f)) & 1); f.setWriteMode(t > 6.f); });
    reportJump("stasis pad dance", o);
  }
  return 0;
}
