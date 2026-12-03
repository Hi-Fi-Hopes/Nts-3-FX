// Desktop listening test for Stardust (all modes).
#include "stardust_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = st::Stardust;
static Rig<FX> g_rig;
static const char *kModes[8] = {"CLOUD","SCATTER","FREEZE","SMEAR","REVERSE","OCTAVES","SHIMMER","STRETCH"};

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  for (int m = 0; m < 8; ++m) {
    char label[64];
    snprintf(label, sizeof label, "stardust %s wet", kModes[m]);
    measure(g_rig, label, [m](FX &f) { f.setMode(m); f.setSize(150.f); f.setDensity(15.f); f.setMix(1.f); }, 0.f);
  }
  for (int m = 0; m < 8; m += 2) {
    Buf o = g_rig.run(bellPhrase(16.f), [m](FX &f) { f.setMode(m); f.setSize(180.f); f.setDensity(14.f); f.setMix(0.5f); });
    std::string fn = dir + "/stardust_" + kModes[m] + ".wav";
    for (auto &c : fn) if (c == ' ') c = '_';
    writeWav(fn, o);
    char label[64];
    snprintf(label, sizeof label, "stardust %s bells", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(padPhrase(20.f), [](FX &f) { f.setMode(1); f.setSize(180.f); f.setDensity(14.f); f.setMix(0.5f); });
    writeWav(dir + "/stardust_pad.wav", o);
    report("stardust pad", o);
  }
  for (int m = 0; m < 8; ++m) {
    Buf in = noiseBurst(12.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [m](FX &f) { f.setMode(m); f.setSize(1000.f); f.setDensity(60.f); f.setSpray(4.f); f.setSpace(1.f); f.setMix(1.f); });
    char label[64];
    snprintf(label, sizeof label, "stardust %s stress", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setSize(15.f + 985.f * (0.5f + 0.5f * std::sin(t * 3.f))); f.setDensity(0.5f + 60.f * (0.5f + 0.5f * std::sin(t * 1.7f))); f.setMode(((int)(t * 2.f)) % 8); });
    reportJump("stardust pad dance + mode changes", o);
  }
  return 0;
}
