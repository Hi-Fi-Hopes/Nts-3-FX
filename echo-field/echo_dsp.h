#pragma once
/*
 *  Echo Field — eight kinds of echo, each able to pour into a hall.
 *  Hi-Fi Hopes
 *
 *    in -> HP -> (24 kHz) -> stereo delay with a per-mode feedback path
 *       (tone, saturation, smear, wobble, crossfeed, taps) ----+--> mix
 *                                    |                          |
 *                                    +--> SPACE --> hall -------+
 *
 *    TAPE     warm, saturating, wow and flutter
 *    BBD      dark bucket-brigade: chorused, softly gritty, rolls off fast
 *    DIGITAL  clean repeats that stay bright
 *    DIFFUSE  every repeat smears a little more, into a wash
 *    PINGPONG repeats bounce between the sides
 *    MULTI    three taps (1/3, 2/3, full) panned left, centre, right
 *    DUB      thick, dark, resonant; runs away gracefully near the top
 *    LOFI     sample-rate crushed and band-limited, like a cheap old unit
 *
 *  TIME glides like a tape transport (pitch bends included). SPACE sends
 *  the echoes into a hall whose size and length grow with it.
 *
 *  Memory: kBufferFloats floats (~700 KB).
 */

#include "hfh.h"
#include "hfh_space.h"

namespace ef {

using namespace hfh;

constexpr float kRate = 24000.f;
inline float tailSamples(float ms) { return ms * (kRate * 0.001f); }

enum ModeId { kTape, kBbd, kDigital, kDiffuse, kPingPong, kMulti, kDub, kLofi };

struct Mode {
  float lpHz, hpHz;   // feedback-path band
  float drive;        // saturation (0 = clean)
  float smear;        // in-loop allpass gain
  float wow;          // wow/flutter scale
  float chorus;       // fast chorus depth (ms)
  float fbMax;        // feedback at the top of the range
};

static const Mode kModes[8] = {
  {5500.f, 90.f, 2.2f, 0.f, 1.f, 0.f, 1.02f},     // TAPE
  {2800.f, 70.f, 1.6f, 0.f, 0.3f, 1.2f, 1.0f},    // BBD
  {11000.f, 30.f, 0.f, 0.f, 0.f, 0.f, 0.99f},     // DIGITAL
  {6500.f, 80.f, 0.f, 0.62f, 0.3f, 0.f, 0.99f},   // DIFFUSE
  {8000.f, 60.f, 0.f, 0.f, 0.2f, 0.f, 0.99f},     // PINGPONG
  {7000.f, 70.f, 1.2f, 0.f, 0.4f, 0.f, 0.97f},    // MULTI
  {1600.f, 160.f, 2.6f, 0.35f, 0.6f, 0.f, 1.06f}, // DUB
  {3200.f, 200.f, 1.4f, 0.f, 0.5f, 0.f, 0.98f},   // LOFI
};

class EchoField {
 public:
  static constexpr uint32_t kDelSize = 65536, kHallLine = 4096, kHallAp = 512, kSmearSize = 1024;
  static constexpr uint32_t kBufferFloats = 2 * kDelSize + 8 * (kHallLine + kHallAp) + 4 * kSmearSize;
  static constexpr int kNumModes = 8;

  void init(float *buffer) {
    float *p = buffer;
    del_[0].init(p, kDelSize); p += kDelSize;
    del_[1].init(p, kDelSize); p += kDelSize;
    hall_.init(p, kHallLine, kHallAp, kRate, kFdnLineMs, kFdnApMs, 3881u); p += Fdn8::bufferFloats(kHallLine, kHallAp);
    for (int i = 0; i < 4; ++i) { smear_[i].init(p, kSmearSize); p += kSmearSize; }
    hr_.init();
    for (int s = 0; s < 2; ++s) {
      inHp_[s].setCutoff(30.f);
      wowLfo_[s].setRate(2.f * (0.5f + 0.07f * (float)s));
      wowLfo_[s].setPhase(0.3f * (float)s);
      flut_[s] = Drift(41u + 3u * (uint32_t)s);
      flut_[s].setRate(2.f * 5.7f);
      chor_[s].setRate(2.f * (0.7f + 0.13f * (float)s));
      chor_[s].setPhase(0.25f * (float)s);
      fb_[s] = 0.f;
    }
    hall_.setScale(1.3f);
    hall_.setLowCut(40.f);
    hall_.setModDepthMs(0.4f);
    hall_.setModRate(0.09f, 0.03f);
    fader_.init(20.f, kRate);
    fader_.force(0);
    time_.setTime(0.5f * 350.f);
    fbS_.setTime(0.5f * 40.f);
    space_.setTime(0.5f * 60.f);
    mix_.setTime(40.f);
    applyMode(0);
    setTime(380.f);
    time_.snap(time_.target());
    setFeedback(0.45f);
    setSpace(0.35f);
    setTone(0.5f);
    setModulation(0.4f);
    setSpread(0.5f);
    setMix(0.45f);
  }

  void setTime(float ms) { time_.setTarget(clampf(ms, 20.f, 1500.f)); }
  void setFeedback(float f) { fbNorm_ = clampf(f, 0.f, 1.f); fbS_.setTarget(fbNorm_ * mode_->fbMax); }
  void setMode(int m) { fader_.request(m < 0 ? 0 : (m >= kNumModes ? kNumModes - 1 : m)); }
  void setSpace(float s) {
    s = clampf(s, 0.f, 1.f);
    space_.setTarget(s);
    hall_.setDecay(1.5f + 9.f * s);
  }
  // TONE 0..1: darker .. brighter than the mode's own voice.
  void setTone(float t) { tone_ = fexp2(2.f * (clampf(t, 0.f, 1.f) - 0.5f)); configure(); }
  void setModulation(float m) { modAmt_ = clampf(m, 0.f, 1.f); }
  void setSpread(float s) { spread_ = clampf(s, 0.f, 1.f); }
  void setMix(float m) { mix_.setTarget(clampf(m, 0.f, 1.f)); }

  void process(const float *in, float *out, uint32_t frames) {
    hall_.updateGains();
    for (uint32_t i = 0; i < frames; ++i) {
      const float inL = in[2 * i], inR = in[2 * i + 1];
      float l = inHp_[0].process(inL), r = inHp_[1].process(inR);
      if (hr_.push(l, r)) {
        float oL, oR;
        tick(l, r, oL, oR);
        hr_.put(oL, oR);
      }
      float wl, wr;
      hr_.pull(wl, wr);
      float dry, wet;
      equalPowerGains(mix_.next(), dry, wet);
      out[2 * i] = softLimit(dry * inL + wet * wl);
      out[2 * i + 1] = softLimit(dry * inR + wet * wr);
    }
  }

 private:
  void applyMode(int m) {
    modeId_ = m;
    mode_ = &kModes[m];
    for (int s = 0; s < 2; ++s) sat_[s].setDrive(maxf(1.f, mode_->drive));
    fbS_.setTarget(fbNorm_ * mode_->fbMax);
    configure();
  }
  void configure() {
    if (!mode_) return;
    for (int s = 0; s < 2; ++s) {
      lp_[s].setCutoff(2.f * clampf(mode_->lpHz * tone_, 400.f, 10000.f));
      hp_[s].setCutoff(2.f * mode_->hpHz);
    }
    for (int s = 0; s < 2; ++s) crush_[s].setRate(modeId_ == kLofi ? 0.3f / tone_ : 1.f, false);
  }

  void tick(float l, float r, float &outL, float &outR) {
    bool swap;
    const float fg = fader_.next(swap);
    if (swap) applyMode(fader_.mode());
    const float t = tailSamples(time_.next());
    const float fb = fbS_.next();
    const float sp = space_.next();
    const float maxD = (float)kDelSize - 8.f;

    // Read the repeats. Wobble = wow + flutter (tape-like modes) and/or chorus.
    float y[2];
    float tapsL = 0.f, tapsR = 0.f;
    for (int s = 0; s < 2; ++s) {
      const float w = modAmt_ * mode_->wow * t * (0.004f * wowLfo_[s].next() + 0.0012f * flut_[s].next());
      const float c = modAmt_ * tailSamples(mode_->chorus) * (1.f + chor_[s].next());
      // Right side runs up to 9% longer (SPREAD); ping-pong keeps them equal.
      const float ts = (s == 1 && modeId_ != kPingPong) ? t * (1.f + 0.09f * spread_) : t;
      y[s] = del_[s].readHermite(clampf(ts + w + c, 4.f, maxD));
      if (modeId_ == kMulti) {
        const float a = del_[s].readHermite(clampf(ts / 3.f + w + c, 4.f, maxD));
        const float b = del_[s].readHermite(clampf(2.f * ts / 3.f + w + c, 4.f, maxD));
        if (s == 0) { tapsL += 0.8f * a + 0.45f * b; tapsR += 0.15f * a + 0.45f * b; }
        else { tapsL += 0.15f * a + 0.45f * b; tapsR += 0.8f * a + 0.45f * b; }
      }
    }
    // Feedback path.
    for (int s = 0; s < 2; ++s) {
      float v = (modeId_ == kPingPong) ? y[1 - s] : y[s];
      v = lp_[s].process(hp_[s].process(v));
      if (mode_->smear > 0.f) {
        v = smear_[2 * s + 1].process(smear_[2 * s].process(v, tailSamples(s ? 9.1f : 7.3f), mode_->smear),
                                      tailSamples(s ? 21.7f : 17.9f), mode_->smear);
      }
      if (modeId_ == kLofi) v = crush_[s].process(v);
      if (mode_->drive > 0.f) v = sat_[s].process(v);
      fb_[s] = loopSafety(v * fb);
    }
    // Ping-pong: input enters the left side only, so the first repeat is
    // left, then right, then left...
    const float inA = (modeId_ == kPingPong) ? 0.5f * (l + r) : l;
    const float inB = (modeId_ == kPingPong) ? 0.f : r;
    del_[0].write(undenormal(inA + fb_[0]));
    del_[1].write(undenormal(inB + fb_[1]));

    float eL = y[0], eR = y[1];
    if (modeId_ == kMulti) { eL = 0.6f * (tapsL + 0.8f * y[0] + 0.2f * y[1]); eR = 0.6f * (tapsR + 0.2f * y[0] + 0.8f * y[1]); }
    // Narrow or widen the echoes with SPREAD (mid/side).
    const float m = 0.5f * (eL + eR), sd = 0.5f * (eL - eR) * (0.4f + 1.2f * spread_);
    eL = m + sd;
    eR = m - sd;

    float hl, hr;
    hall_.tick(0.5f * sp * (eL + 0.3f * l), 0.5f * sp * (eR + 0.3f * r), hl, hr);
    outL = fg * ((1.f - 0.35f * sp) * eL + 1.3f * sp * hl);
    outR = fg * ((1.f - 0.35f * sp) * eR + 1.3f * sp * hr);
  }

  DelayLine del_[2];
  Fdn8 hall_;
  ModAllpass smear_[4];
  OnePoleLP lp_[2];
  OnePoleHP hp_[2], inHp_[2];
  TapeSat sat_[2];
  Clock crush_[2];
  Lfo wowLfo_[2], chor_[2];
  Drift flut_[2];
  HalfRate hr_;
  ModeFader fader_;
  Smoother time_, fbS_, space_, mix_;
  const Mode *mode_ = &kModes[0];
  int modeId_ = 0;
  float fb_[2] = {};
  float fbNorm_ = 0.45f, tone_ = 1.f, modAmt_ = 0.4f, spread_ = 0.5f;
};

}  // namespace ef
