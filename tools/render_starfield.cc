// Desktop listening test for Starfield.
#include "starfield_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = sf::Starfield;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(20.f), [](FX &f) { f.setTime(450.f); f.setFeedback(0.75f); f.setMix(0.45f); });
    writeWav(dir + "/starfield_bells.wav", o);
    report("starfield bells", o);
  }
  {
    Buf o = g_rig.run(padPhrase(24.f), [](FX &f) { f.setTime(800.f); f.setFeedback(0.9f); f.setDiffuse(1.f); f.setMix(0.5f); });
    writeWav(dir + "/starfield_pad.wav", o);
    report("starfield pad", o);
  }
  measure(g_rig, "starfield wet", [](FX &f) { f.setTime(300.f); f.setFeedback(0.7f); f.setMix(1.f); }, 0.f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setTime(1300.f); f.setFeedback(1.f); f.setDiffuse(1.f); f.setSpread(1.f); f.setMix(1.f); f.setModulation(1.f); });
    report("starfield stress hold", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setTime(40.f + 1200.f * (0.5f + 0.5f * std::sin(t * 3.f))); f.setFeedback(0.5f + 0.5f * std::sin(t * 1.7f)); });
    reportJump("starfield pad dance", o);
  }
  return 0;
}
