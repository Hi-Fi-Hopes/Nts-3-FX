// Desktop listening test for Redshift (all modes).
#include "redshift_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = rd::Redshift;
static Rig<FX> g_rig;
static const char *kModes[7] = {"UP","DOWN","SPLIT","SPIRAL","RING","CLANG","BEAT"};

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  for (int m = 0; m < 7; ++m) {
    char label[64];
    snprintf(label, sizeof label, "redshift %s wet", kModes[m]);
    measure(g_rig, label, [m](FX &f) { f.setMode(m); f.setTime(200.f); f.setShift(50.f); f.setFeedback(0.6f); f.setMix(1.f); }, 0.f);
  }
  for (int m = 0; m < 7; m += 2) {
    Buf o = g_rig.run(bellPhrase(16.f), [m](FX &f) { f.setMode(m); f.setTime(350.f); f.setShift(60.f); f.setFeedback(0.7f); f.setMix(0.45f); });
    std::string fn = dir + "/redshift_" + kModes[m] + ".wav";
    for (auto &c : fn) if (c == ' ') c = '_';
    writeWav(fn, o);
    char label[64];
    snprintf(label, sizeof label, "redshift %s bells", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(padPhrase(20.f), [](FX &f) { f.setMode(1); f.setTime(350.f); f.setShift(60.f); f.setFeedback(0.7f); f.setMix(0.45f); });
    writeWav(dir + "/redshift_pad.wav", o);
    report("redshift pad", o);
  }
  for (int m = 0; m < 7; ++m) {
    Buf in = noiseBurst(12.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [m](FX &f) { f.setMode(m); f.setTime(1500.f); f.setShift(800.f); f.setFeedback(1.f); f.setSpace(1.f); f.setMix(1.f); });
    char label[64];
    snprintf(label, sizeof label, "redshift %s stress", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setTime(20.f + 1480.f * (0.5f + 0.5f * std::sin(t * 3.f))); f.setShift(400.f + 400.f * std::sin(t * 1.7f)); f.setMode(((int)(t * 2.f)) % 7); });
    reportJump("redshift pad dance + mode changes", o);
  }
  return 0;
}
