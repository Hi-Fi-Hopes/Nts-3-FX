// Desktop listening test for Supernova (all modes).
#include "supernova_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = sn::Supernova;
static Rig<FX> g_rig;
static const char *kModes[8] = {"NOVA","PULSAR","QUASAR","COMET","ECLIPSE","GALAXY","CORONA","VOID"};

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  for (int m = 0; m < 8; ++m) {
    char label[64];
    snprintf(label, sizeof label, "supernova %s wet", kModes[m]);
    measure(g_rig, label, [m](FX &f) { f.setMode(m); f.setFeedback(0.7f); f.setDelay(60.f); f.setMix(1.f); }, 0.f);
  }
  for (int m = 0; m < 8; m += 2) {
    Buf o = g_rig.run(bellPhrase(16.f), [m](FX &f) { f.setMode(m); f.setDelay(220.f); f.setFeedback(0.75f); f.setMix(0.5f); });
    std::string fn = dir + "/supernova_" + kModes[m] + ".wav";
    for (auto &c : fn) if (c == ' ') c = '_';
    writeWav(fn, o);
    char label[64];
    snprintf(label, sizeof label, "supernova %s bells", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(padPhrase(20.f), [](FX &f) { f.setMode(1); f.setDelay(220.f); f.setFeedback(0.75f); f.setMix(0.5f); });
    writeWav(dir + "/supernova_pad.wav", o);
    report("supernova pad", o);
  }
  for (int m = 0; m < 8; ++m) {
    Buf in = noiseBurst(12.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [m](FX &f) { f.setMode(m); f.setDelay(1000.f); f.setFeedback(1.f); f.setDensity(1.f); f.setModulation(1.f); f.setMix(1.f); });
    char label[64];
    snprintf(label, sizeof label, "supernova %s stress", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setDelay(10.f + 990.f * (0.5f + 0.5f * std::sin(t * 3.f))); f.setFeedback(0.5f + 0.5f * std::sin(t * 1.7f)); f.setMode(((int)(t * 2.f)) % 8); });
    reportJump("supernova pad dance + mode changes", o);
  }
  return 0;
}
