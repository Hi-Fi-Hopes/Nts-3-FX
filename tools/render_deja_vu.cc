// Desktop listening test for Deja Vu.
#include "deja_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = dv::DejaVu;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    // A short melody, then silence for the room to remember it.
    Buf in = silence(30.f);
    const float notes[6] = {69, 72, 76, 74, 72, 64};
    for (int k = 0; k < 6; ++k) addBell(in, 0.3f + 0.7f * k, notes[k], 0.3f);
    Buf o = g_rig.run(in, [](FX &f) { f.setRecall(0.6f); f.setAge(6.f); f.setPitch(0.4f); f.setReverse(0.3f); f.setMix(0.55f); });
    writeWav(dir + "/deja_vu_melody.wav", o);
    report("deja vu melody", o);
    printf("%-44s level 8-14 s %.1f dB (after the melody: memories)\n", "", rmsDb(o, 8.f, 14.f));
  }
  {
    Buf o = g_rig.run(padPhrase(30.f), [](FX &f) { f.setRecall(1.f); f.setPitch(0.7f); f.setDecay(15.f); f.setMix(0.6f); });
    writeWav(dir + "/deja_vu_pad.wav", o);
    report("deja vu pad", o);
  }
  measure(g_rig, "deja vu wet", [](FX &f) { f.setRecall(0.02f); f.setDecay(5.f); f.setMix(1.f); }, 5.f);
  {
    Buf in = noiseBurst(30.f, 12.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setRecall(2.f); f.setAge(7.f); f.setPitch(1.f); f.setReverse(1.f); f.setDecay(40.f); f.setMix(1.f); });
    report("deja vu stress", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setRecall(1.f + std::sin(t * 3.f)); f.setAge(4.5f + 2.5f * std::sin(t * 1.7f)); });
    reportJump("deja vu pad dance", o);
  }
  return 0;
}
