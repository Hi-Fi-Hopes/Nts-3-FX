// Desktop listening test for Lucid (all modes).
#include "lucid_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = lu::Lucid;
static Rig<FX> g_rig;
static const char *kModes[8] = {"ROOM","STUDIO","CHAMBER","PLATE","HALL","CATHEDRAL","SPACE","FROZEN"};

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  for (int m = 0; m < 8; ++m) {
    char label[64];
    snprintf(label, sizeof label, "lucid %s wet", kModes[m]);
    measure(g_rig, label, [m](FX &f) { f.setMode(m); f.setDecay(2.f); f.setMix(1.f); }, 0.f);
  }
  for (int m = 0; m < 8; m += 2) {
    Buf o = g_rig.run(bellPhrase(16.f), [m](FX &f) { f.setMode(m); f.setDecay(4.f); f.setSize(0.6f); f.setMix(0.45f); });
    std::string fn = dir + "/lucid_" + kModes[m] + ".wav";
    for (auto &c : fn) if (c == ' ') c = '_';
    writeWav(fn, o);
    char label[64];
    snprintf(label, sizeof label, "lucid %s bells", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(padPhrase(20.f), [](FX &f) { f.setMode(1); f.setDecay(4.f); f.setSize(0.6f); f.setMix(0.45f); });
    writeWav(dir + "/lucid_pad.wav", o);
    report("lucid pad", o);
  }
  for (int m = 0; m < 8; ++m) {
    Buf in = noiseBurst(12.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [m](FX &f) { f.setMode(m); f.setDecay(60.f); f.setSize(1.f); f.setMix(1.f); f.setTone(18000.f); f.setLowCut(10.f); });
    char label[64];
    snprintf(label, sizeof label, "lucid %s stress", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setSize(0.5f + 0.5f * std::sin(t * 3.f)); f.setDecay(0.2f + 20.f * (0.5f + 0.5f * std::sin(t * 1.7f))); f.setMode(((int)(t * 2.f)) % 8); });
    reportJump("lucid pad dance + mode changes", o);
  }
  return 0;
}
