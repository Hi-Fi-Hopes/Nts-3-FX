// Desktop listening test for Solar Wind.
#include "wind_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = sw::SolarWind;
static Rig<FX> g_rig;

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  {
    Buf o = g_rig.run(bellPhrase(20.f), [](FX &f) { f.setWind(0.6f); f.setGusts(0.5f); f.setMix(0.55f); });
    writeWav(dir + "/solar_wind_bells.wav", o);
    report("solar wind bells", o);
  }
  {
    Buf o = g_rig.run(padPhrase(24.f), [](FX &f) { f.setWind(1.f); f.setGusts(0.7f); f.setWhistle(0.8f); f.setDecay(15.f); f.setMix(0.6f); });
    writeWav(dir + "/solar_wind_pad_whistle.wav", o);
    report("solar wind pad whistle", o);
  }
  {
    Buf w0 = g_rig.run(padPhrase(12.f), [](FX &f) { f.setWind(0.f); f.setMix(1.f); });
    Buf w1 = g_rig.run(padPhrase(12.f), [](FX &f) { f.setWind(1.f); f.setMix(1.f); });
    Buf w2 = g_rig.run(padPhrase(12.f), [](FX &f) { f.setWind(1.f); f.setWhistle(1.f); f.setMix(1.f); });
    printf("%-44s tail %.1f dB, wind %.1f dB, whistling wind %.1f dB (2-6 s)\n", "solar wind level match", rmsDb(w0, 2.f, 6.f), rmsDb(w1, 2.f, 6.f), rmsDb(w2, 2.f, 6.f));
  }
  measure(g_rig, "solar wind wet (all wind)", [](FX &f) { f.setWind(1.f); f.setDecay(5.f); f.setMix(1.f); }, 5.f);
  {
    Buf in = noiseBurst(20.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [](FX &f) { f.setWind(1.f); f.setGusts(1.f); f.setWhistle(1.f); f.setDecay(60.f); f.setMix(1.f); });
    report("solar wind stress", o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setWind(0.5f + 0.5f * std::sin(t * 3.f)); f.setGusts(0.5f + 0.5f * std::sin(t * 1.7f)); f.setWhistle(0.5f + 0.5f * std::sin(t)); });
    reportJump("solar wind pad dance", o);
  }
  return 0;
}
