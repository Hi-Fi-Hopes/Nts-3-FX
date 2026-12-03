// Desktop listening test for Phase Space (all modes).
#include "phase_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = ps::PhaseSpace;
static Rig<FX> g_rig;
static const char *kModes[9] = {"CHORUS","ENSEMBLE","FLANGER","TZFLANGE","BARBERUP","BARBERDN","DOUBLER","VIBRATO","PHASER"};

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  for (int m = 0; m < 9; ++m) {
    char label[64];
    snprintf(label, sizeof label, "phase_space %s wet", kModes[m]);
    measure(g_rig, label, [m](FX &f) { f.setMode(m); f.setRate(0.5f); f.setDepth(0.7f); f.setFeedback(0.5f); f.setMix(1.f); }, 0.f);
  }
  for (int m = 0; m < 9; m += 2) {
    Buf o = g_rig.run(bellPhrase(16.f), [m](FX &f) { f.setMode(m); f.setRate(0.3f); f.setDepth(0.6f); f.setMix(0.5f); });
    std::string fn = dir + "/phase_space_" + kModes[m] + ".wav";
    for (auto &c : fn) if (c == ' ') c = '_';
    writeWav(fn, o);
    char label[64];
    snprintf(label, sizeof label, "phase_space %s bells", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(padPhrase(20.f), [](FX &f) { f.setMode(1); f.setRate(0.3f); f.setDepth(0.6f); f.setMix(0.5f); });
    writeWav(dir + "/phase_space_pad.wav", o);
    report("phase_space pad", o);
  }
  for (int m = 0; m < 9; ++m) {
    Buf in = noiseBurst(12.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [m](FX &f) { f.setMode(m); f.setRate(12.f); f.setDepth(1.f); f.setFeedback(1.f); f.setDiffuse(1.f); f.setMix(1.f); });
    char label[64];
    snprintf(label, sizeof label, "phase_space %s stress", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setRate(0.01f + 12.f * (0.5f + 0.5f * std::sin(t * 3.f))); f.setDepth(0.5f + 0.5f * std::sin(t * 1.7f)); f.setMode(((int)(t * 2.f)) % 9); });
    reportJump("phase_space pad dance + mode changes", o);
  }
  return 0;
}
