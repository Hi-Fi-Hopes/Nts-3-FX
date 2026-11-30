// Desktop listening test for Respire.
#include "respire_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = rs::Respire;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf in = silence(24.f);
    addBell(in, 0.3f, 69, 0.1f);           // soft...
    addBell(in, 2.5f, 72, 0.1f);
    for (int k = 0; k < 8; ++k) addBell(in, 5.f + 0.25f * k, 76 + (k % 3) * 3, 0.4f, 2.f);   // ...a loud flurry...
    addBell(in, 12.f, 69, 0.1f);           // ...soft again
    Buf o = g_rig.run(in, [](FX &f) { f.setLungs(0.9f); f.setBreath(0.f); f.setDecay(8.f); f.setMix(0.55f); });
    writeWav(dir + "/respire_soft_loud_soft.wav", o);
    report("respire soft-loud-soft", o);
  }
  {
    Buf o = g_rig.run(padPhrase(24.f), [](FX &f) { f.setLungs(0.5f); f.setBreath(0.2f); f.setDecay(12.f); f.setMix(0.55f); });
    writeWav(dir + "/respire_pad_breathing.wav", o);
    report("respire pad breathing", o);
  }
  measure(g_rig, "respire wet", [](FX &f) { f.setLungs(0.f); f.setBreath(0.f); f.setDecay(5.f); f.setMix(1.f); }, 5.f);
  {
    Buf in = noiseBurst(20.f, 3.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setLungs(1.f); f.setBreath(0.6f); f.setDecay(40.f); f.setSize(1.f); f.setInhale(10.f); f.setExhale(0.3f); f.setMix(1.f); });
    report("respire stress", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setLungs(0.5f + 0.5f * std::sin(t * 3.f)); f.setBreath(0.3f + 0.3f * std::sin(t * 1.7f)); });
    reportJump("respire pad dance", o);
  }
  return 0;
}
