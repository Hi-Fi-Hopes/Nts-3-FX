// Desktop listening test for Echo Field (all modes).
#include "echo_dsp.h"
#include "render_common.h"

using namespace demo;
using FX = ef::EchoField;
static Rig<FX> g_rig;
static const char *kModes[8] = {"TAPE","BBD","DIGITAL","DIFFUSE","PINGPONG","MULTI","DUB","LOFI"};

int main(int argc, char **argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  for (int m = 0; m < 8; ++m) {
    char label[64];
    snprintf(label, sizeof label, "echo_field %s wet", kModes[m]);
    measure(g_rig, label, [m](FX &f) { f.setMode(m); f.setTime(250.f); f.setFeedback(0.5f); f.setSpace(0.f); f.setMix(1.f); }, 0.f);
  }
  for (int m = 0; m < 8; m += 2) {
    Buf o = g_rig.run(bellPhrase(16.f), [m](FX &f) { f.setMode(m); f.setTime(400.f); f.setFeedback(0.6f); f.setMix(0.45f); });
    std::string fn = dir + "/echo_field_" + kModes[m] + ".wav";
    for (auto &c : fn) if (c == ' ') c = '_';
    writeWav(fn, o);
    char label[64];
    snprintf(label, sizeof label, "echo_field %s bells", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(padPhrase(20.f), [](FX &f) { f.setMode(1); f.setTime(400.f); f.setFeedback(0.6f); f.setMix(0.45f); });
    writeWav(dir + "/echo_field_pad.wav", o);
    report("echo_field pad", o);
  }
  for (int m = 0; m < 8; ++m) {
    Buf in = noiseBurst(12.f, 1.f, 0.9f);
    Buf o = g_rig.run(in, [m](FX &f) { f.setMode(m); f.setTime(1500.f); f.setFeedback(1.f); f.setSpace(1.f); f.setModulation(1.f); f.setTone(1.f); f.setMix(1.f); });
    char label[64];
    snprintf(label, sizeof label, "echo_field %s stress", kModes[m]);
    report(label, o);
  }
  {
    Buf o = g_rig.run(bellPhrase(12.f), [](FX &f) { f.setMix(0.6f); },
                      [](FX &f, float t) { f.setTime(20.f + 1480.f * (0.5f + 0.5f * std::sin(t * 3.f))); f.setFeedback(0.5f + 0.5f * std::sin(t * 1.7f)); f.setMode(((int)(t * 2.f)) % 8); });
    reportJump("echo_field pad dance + mode changes", o);
  }
  return 0;
}
