// Desktop listening test for Hush.
#include "hush_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = hu::Hush;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf in = silence(22.f);
    for (int k = 0; k < 6; ++k) addBell(in, 0.3f + 0.35f * k, 64 + 3 * k, 0.3f, 1.5f);   // a quick phrase...
    addPad(in, 8.f, 4.f, {57, 64, 69}, 0.4f);                                            // ...then a held chord
    Buf o = g_rig.run(in, [](FX &f) { f.setDuck(0.8f); f.setSwell(2.f); f.setDecay(12.f); f.setMix(0.6f); });
    writeWav(dir + "/hush_phrase_then_bloom.wav", o);
    report("hush phrase then bloom", o);
    Buf w = g_rig.run(in, [](FX &f) { f.setDuck(0.8f); f.setSwell(2.f); f.setDecay(12.f); f.setMix(1.f); f.setSens(1.f); });
    Buf w0 = g_rig.run(in, [](FX &f) { f.setDuck(0.f); f.setSwell(2.f); f.setDecay(12.f); f.setMix(1.f); });
    printf("%-44s wet while playing %.1f dB (undducked %.1f), 1.5 s after stop %.1f dB (unducked %.1f)\n", "",
           rmsDb(w, 1.0f, 2.0f), rmsDb(w0, 1.0f, 2.0f), rmsDb(w, 6.0f, 6.5f), rmsDb(w0, 6.0f, 6.5f));
  }
  measure(g_rig, "hush wet (no duck)", [](FX &f) { f.setDuck(0.f); f.setDecay(5.f); f.setMix(1.f); }, 5.f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setDuck(1.f); f.setSwell(0.1f); f.setDecay(60.f); f.setSize(1.f); f.setMix(1.f); });
    report("hush stress", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setDuck(0.5f + 0.5f * std::sin(t * 3.f)); f.setSwell(0.2f + 5.f * (0.5f + 0.5f * std::sin(t * 1.7f))); });
    reportJump("hush pad dance", o);
  }
  return 0;
}
