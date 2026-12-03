# Nts-3-FX

Custom effects for the **Korg Nu:Tekt NTS-3 kaoss pad kit**, built with Korg's [logue SDK](https://github.com/korginc/logue-sdk). Hi-Fi Hopes.

GitHub Actions builds every effect on each push. The `.nts3unit` files appear under **Actions → latest run → Artifacts → nts3-units**, and on the **Releases** page for tagged versions.

## Loading an effect onto the NTS-3

1. Install the **KORG KONTROL Editor** (Windows/Mac) and update the NTS-3 to its latest system firmware.
2. Connect the NTS-3 to the computer over USB and open the editor.
3. Drag the `.nts3unit` file onto the user effects list, then press **SEND**.
4. The effect appears at the end of the NTS-3's effect list.

## Effects

### Spring Tank (`spring-tank/`)

A spring reverb modelled on how real tanks work: each spring is a feedback loop with a dispersive allpass chain (the "drip" chirp), a transit delay, and the dull-top / thin-bottom tone of a spring.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **DWELL** | How hard the springs are driven: clean → splashy and saturated |
| Pad Y | **MIX** | Dry → wet |
| Depth | **DECAY** | Short tank → long tank |
| Quick tap | **CRASH** | Tap and lift within ~0.2 s to bump the tank |
| Editor | **TONE** | Darker ↔ brighter springs |
| Editor | **DRIP** | Amount of chirp/"boing" |
| Editor | **SPRINGS** | 2 or 3 springs |
| Editor | **CHARACTER** | **SR-202W** (short tank, tight and dark) or **SURF** (long tank, wet and drippy) |
| Editor | **CRASH** | Turn the tap-to-crash on or off |

### Sympathetic Strings (`sympathetic-strings/`)

Twelve tuned strings that ring along with whatever you play, like a sitar's sympathetic strings or a piano with the sustain pedal down. Notes in the chosen chord set them ringing; notes outside it barely touch them (about 34 dB less). Changing chord re-tunes the strings with a short glide, so ringing strings slide into the new chord.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **CHORD** | 7 dreamy voicings in the key, with hysteresis so a resting finger doesn't flicker between chords (major: I maj9, ii m9, iii m7, IV maj9, V sus, vi m9, I open; minor: i m9, bIII maj7, iv m9, bVI maj9, bVII add9, v m7, i open) |
| Pad Y | **RING** | 0.5 – 30 s |
| Depth | **STRINGS** | Strings level, added on top of the untouched dry sound |
| Editor | **KEY** / **SCALE** | Root note, major or minor |
| Editor | **TONE** | String brightness, 800 Hz – 12 kHz |
| Editor | **DRIFT** | Slow random detune between strings, up to ±12 cents (chorus shimmer) |
| Editor | **STABILITY** | Tape wow, flutter, hiss and darkening |

### Bloom (`bloom/`)

Removes the attack from every note and swells it in, then into a soft, slowly moving reverb. Bells become bowed glass; plucks become pads. An 8 ms look-ahead ducks each new attack before it arrives, and the Sustain stage lifts decaying notes back up so they hold like a bowed note while the swell rises.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **SWELL** | 20 ms – 4 s |
| Pad Y | **SPACE** | Swelled dry → reverb |
| Depth | **DECAY** | Reverb tail 0.5 – 20 s (room size follows) |
| Editor | **SUSTAIN** | How much decaying notes are lifted (up to +24 dB) |
| Editor | **SENS** | How easily a new note restarts the swell |
| Editor | **CURVE** | SOFT (S-curve), LINEAR, LATE (blooms at the end) |
| Editor | **TONE** | Reverb brightness, 1.5 – 12 kHz |
| Editor | **STABILITY** | Tape wow, flutter, hiss and darkening |

### Memory Fog (`memory-fog/`)

A delay where every repeat is older than the last. Each pass through the loop is darkened, thinned, run at a lower sample rate, saturated and hissed, so the damage compounds: the first echo is nearly clean and the tail dissolves into fog. Moving TIME glides the pitch like a tape machine changing speed.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **TIME** | 20 ms – 1.3 s |
| Pad Y | **AGE** | How much damage each repeat takes |
| Depth | **FEEDBACK** | Number of repeats; 100% is self-sustaining (held by saturation) |
| Editor | **MIX**, **SPREAD** (ping-pong), **WARBLE** (wow/flutter), **HISS**, **TONE** | |

### Aurora (`aurora/`)

A shimmer reverb whose shimmer follows a chord. Two pitch voices re-pitch the reverb's own output and feed it back in, so the tail blooms into chord tones rather than a plain octave stack.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **CHORD** | Octave, Fifth, Oct 5th, 2 Octaves, 5th 9th, Major, Minor, Sub Oct |
| Pad Y | **BLOOM** | How much shimmer feeds back |
| Depth | **DECAY** | 1 – 30 s |
| Editor | **MIX**, **TONE**, **MOD** (tail movement), **SIZE**, **STABILITY** | |

### Constellation (`constellation/`)

Tiny pitched-up grains of what you play, scattered across the stereo field like stars and softened in a short reverb. The dry sound passes untouched; the sparkles are added on top.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **DENSITY** | 0.5 – 40 grains per second |
| Pad Y | **HEIGHT** | Pitch sets: Unison Oct, Octave, Oct 5th, Oct 5th 2Oct, High |
| Depth | **SPARKLE** | Sparkle level |
| Editor | **SIZE** (grain length), **SCATTER** (how far back grains reach), **REVERSE**, **SPACE**, **TONE** | |

### Supermassive (`supermassive/`)

A huge, slowly moving reverb to dance around in space and time, in the spirit of Valhalla's big modulated spaces. An 8-line feedback delay network with size-scaled diffusion runs at half sample rate, so it fits rooms far bigger than Haze in the same memory. Decays run up to 99 s, and the top of the pad freezes the tail.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **SIZE** | Chamber → supermassive (lines 16 – 330 ms); pre-delay grows with it (0 – 120 ms) |
| Pad Y | **DECAY** | 1 – 99 s; the top edge **freezes** the tail (input muted, holds forever) |
| Depth | **MIX** | Dry → wet |
| Editor | **TONE** | Shelf corner, 800 Hz – 10 kHz: above it the tail dies sooner |
| Editor | **SHIMMER** | Octave-up bloom in the feedback, level-controlled so it can't run away |
| Editor | **MOD** | Tail movement |
| Editor | **WARP** | How fast SIZE glides (20 ms – 5 s); fast glides bend the whole tail's pitch |
| Editor | **STABILITY** | Tape wow, flutter, hiss and darkening |

Built in: **redshift** (longer decays darken the tail) and **gravity** (longer decays slow the modulation).

### Glass Bells (`glass-bells/`)

A bell synth you play on the pad, like the NTS-3's own playable programs. Touch to strike; slide to a new note to strike it. Bells ring on after you lift, into a built-in reverb, and play on top of whatever comes into the NTS-3. Each voice is two-operator FM (the classic DX bell), 8 voices.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **NOTE** | Two octaves of the scale, so every note fits; shows the note name |
| Pad Y | **TONE** | Soft celesta → glass → sparkle (set when each bell is struck) |
| Depth | **LEVEL** | Bell level on top of the input |
| Editor | **KEY** / **SCALE** | Root (C4 – B4) and Penta Maj, Penta Min, Major, Minor, Lydian, Dorian |
| Editor | **RING** | 0.5 – 30 s |
| Editor | **SPACE** | Reverb amount (more space also lengthens the hall) |
| Editor | **REPEAT** | Mallet roll while you hold, up to 12 Hz; 0 = off |

## Spaces — 16 big reverbs

Sixteen reverbs built for size and width, on a shared set of building blocks (`core/hfh/hfh_space.h`). Most tails run at 24 kHz, which doubles the room per byte, halves the processor load and gives a dark, old-Lexicon top end. Each one is roughly 0.6 – 1.15x Supermassive's processor load, measured on a desktop. The last six are original ideas rather than classic designs.

Every one has **MIX** on Depth, and **STABILITY** (tape wow, flutter, hiss and darkening) in the editor unless noted. Width figures assume headphones: settings past 100% push the image outside the speakers and get phasey if summed to mono, while the bass stays centred.

### Vast Plate (`vast-plate/`)
Dattorro's figure-eight plate, true stereo (left input enters the left half, right the right), scaled up to 1.6x: a plate the size of a building, with a plate's shimmering top end (runs at full rate).

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **SIZE** | 0.5x – 1.6x of a classic plate |
| Pad Y | **DECAY** | 0.5 – 60 s; the top edge **freezes** the plate |
| Editor | **TONE** (damping), **MOD**, **PREDELAY** (0 – 300 ms), **WIDTH** (0 – 200%) | |

### Basilica (`basilica/`)
A vast stone nave: twelve slow, audible reflections per side (the arches and pillars, a different pattern in each ear) in front of a long, dark, heavy tail.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **SIZE** | Hall size; the arches spread out with it |
| Pad Y | **DECAY** | 2 – 40 s |
| Editor | **PREDELAY** (0 – 250 ms), **ECHOES** (level of the arches), **TONE**, **MOD** | |

### Cloud Chamber (`cloud-chamber/`)
Reverb with no echoes at all, only mist. The loop is almost all long, drifting allpasses, so sound smears straight into a dense wash with no discrete repeats.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **DENSITY** | Airy and grainy → thick fog |
| Pad Y | **DECAY** | 1 – 60 s; the top edge **freezes** the cloud |
| Editor | **SIZE**, **TONE**, **MOD**, **WIDTH** (0 – 200%) | |

### Backwards Sky (`backwards-sky/`)
Reverse reverb: every note's tail swells up into it like a breath drawn in. REGEN feeds the reversed sound back into the room, so it's reverbed and reversed again into cascades of rising swells. Moving LENGTH never bends the pitch (each read head picks up the new length when it restarts).

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **LENGTH** | 0.15 – 2.5 s swells (the room's decay follows) |
| Pad Y | **REGEN** | Reversed tails fed back in |
| Editor | **SIZE**, **TONE**, **SMEAR** (softens the swells), **BLEND** (forward tail on top) | |

### Starfield (`starfield/`)
Echoes that dissolve into reverb as they travel: every trip round the loop passes through four allpasses per side, so the first repeat is nearly clean and each one after is blurrier and wider, until the repeats melt into a starry wash.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **TIME** | 40 – 1300 ms, glides like tape |
| Pad Y | **FEEDBACK** | The top edge holds the field forever |
| Editor | **DIFFUSE** (blur per repeat), **SPREAD** (ping-pong, right side up to 25% longer), **TONE**, **MOD** | |

### Ocean (`ocean/`)
A deep, chorused hall that rolls like the sea: the whole tail sways across the stereo field, swells and brightens at each crest, with a little random swell riding on every wave.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **TIDE** | 0.02 – 0.4 Hz (waves every 50 s – 2.5 s) |
| Pad Y | **WAVES** | How far it sways and swells; 0 = still |
| Editor | **DECAY** (1 – 60 s), **SIZE**, **TONE**, **CHORUS** (depth of the tail's chorus) | |

### Tape Cathedral (`tape-cathedral/`)
A three-head tape echo pouring into a vast hall, in the spirit of a multi-head echo's mode selector with a cathedral in place of the spring. Heads are panned left, centre and right.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **SPEED** | Head spacing 300 ms → 60 ms; glides with tape pitch bends |
| Pad Y | **INTENSITY** | Feedback; self-oscillates near the top, held by tape saturation |
| Editor | **HEADS** (H1, H2, H3, H1+2, H2+3, H1+3, ALL), **REVERB** (echo → hall), **DECAY** (1 – 20 s), **TONE**, **STABILITY** | |

### Hush (`hush/`)
Steps aside while you play and blooms when you stop. The tail is held down while notes are sounding, then swells up on an S-curve the moment you stop, so the room breathes in the gaps. It's always fed: what blooms is everything you just played.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **DUCK** | How far the tail drops while you play (to −36 dB) |
| Pad Y | **SWELL** | 0.1 – 10 s bloom |
| Editor | **DECAY**, **SIZE**, **TONE**, **SENS** (how quiet still counts as playing) | |

### Stasis (`stasis/`)
An infinite hold you can keep painting into. At the top of HOLD the tail never decays, but the input keeps flowing in, so each phrase layers onto what's already hanging in the air. A level keeper stops layers piling into mush; FADE wears older layers away whenever something new comes in. **WRITE = TOUCH** only lets sound in while a finger is on the pad.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **BLUR** | Clean hold → blurred cloud |
| Pad Y | **HOLD** | 2 – 60 s; the top edge is infinite |
| Editor | **ADD** (input into the hold), **FADE**, **TONE**, **WRITE** (ALWAYS / TOUCH) | |

### Panorama (`panorama/`)
The widest hall. Left input only enters half the network and right the other half, each ear listens to its own set of lines, and each side gets its own wall reflections, so the two sides share almost nothing.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **WIDTH** | Mono (0%) → natural (100%) → past the speakers (200%, with Haas delay) |
| Pad Y | **DECAY** | 1 – 40 s |
| Editor | **SIZE**, **PREDELAY** (0 – 250 ms), **TONE**, **MOD** | |

### Orbit (`orbit/`) — original
The reverb's echoes are moons circling your head. Each moon is a moving point source reading the tail: as it swings close and away its pitch bends (Doppler), it gets louder and brighter up close and darker far away, and it pans round as it goes. The bend is capped near a semitone however fast or wide the orbit.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **SPEED** | 0.01 – 3 orbits per second |
| Pad Y | **RADIUS** | Orbit size: Doppler depth, distance, air |
| Editor | **DECAY** (1 – 30 s), **SIZE**, **MOONS** (1 – 3), **TONE** | |

### Mobius (`mobius/`) — original
A tail that climbs or sinks forever. Each trip round, the tail is pitch-shifted by SPIRAL and fed back in. Small steps make the barber-pole illusion (rising without ever getting higher, because the top fades out through TONE while fresh sound enters at the bottom); big steps stack into shimmering towers, or sink into the floor when negative.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **SPIRAL** | −12 … +12 semitones per trip, in 0.1 steps (shows e.g. "+7.0st") |
| Pad Y | **REGEN** | Trips round; the top spirals on forever (level-kept) |
| Editor | **DECAY** (room), **SIZE**, **TONE** (where the climb fades out), **MOD** | |

### Respire (`respire/`) — original
A room that breathes with you. Play harder and it inhales (swells larger, pre-delay stretches out, it brightens); go quiet and it slowly exhales back to a small, dark space. The walls really move, so the tail bends in pitch like air rushing in and out. No STABILITY on this one.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **LUNGS** | How much the room follows your playing |
| Pad Y | **BREATH** | Its own slow breathing, 0 – 0.6 Hz (0 = off) |
| Editor | **DECAY**, **SIZE** (resting size), **INHALE** (10 – 3000 ms), **EXHALE** (0.3 – 15 s), **TONE** | |

### Solar Wind (`solar-wind/`) — original
The reverb tail turns into wind. Eight filters measure the tail's spectrum and shape two noise sources to match, so the tail is redrawn as moving air with the same colour and chord. Each band gusts on its own and drifts across the field.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **WIND** | Tail → wind |
| Pad Y | **GUSTS** | How hard and fast it blows |
| Editor | **DECAY**, **SIZE**, **WHISTLE** (breath → whistling bottles), **TONE** | |

### Prism (`prism/`) — original
A reverb split into light. The tail is split into lows, mids and highs; the highs trail the lows by up to 400 ms so every note smears into a rainbow, and the three bands circle your head at different speeds (mids against the others).

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **REFRACT** | How fast the colours circle; 0 = fanned out but still |
| Pad Y | **DISPERSE** | 0 – 400 ms: how far the highs trail |
| Editor | **DECAY**, **SIZE**, **TONE**, **MOD** | |

### Deja Vu (`deja-vu/`) — original
A room that remembers what you played. Everything is kept for about ten seconds; every so often a fragment from 2 s to AGE ago drifts back up inside the reverb, faded in and out, panned somewhere new, darker the older it is. Sometimes it comes back an octave or a fifth away, sometimes backwards.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **RECALL** | 0.02 – 2 memories per second |
| Pad Y | **AGE** | How far back: 2 s up to 2.5 – 7 s |
| Editor | **DECAY**, **PITCH** (chance of transposing), **REVERSE** (chance of backwards), **TONE** | |

## Space Machines — 6 multi-mode units, 48 algorithms

Six units with a **MODE** control (in the editor), so dozens of spaces fit in a few slots. Changing MODE fades the effect out and back in over about 25 ms, so it never clicks. They're built on the same core as the Spaces (`core/hfh/hfh_space.h`). Depth is **MIX** on all six.

### Supernova (`supernova/`) — delay-network spaces, in the spirit of Supermassive
An 8-line feedback delay network whose lines are all set by DELAY. Short DELAY is a reverb, long DELAY is echoes. DENSITY sets how fast echoes melt into a cloud.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **DELAY** | 10 ms – 1 s; every line scales with it |
| Pad Y | **FEEDBACK** | Per trip round the network; the top edge holds it forever |
| Editor | **MODE**, **DENSITY**, **MOD**, **TONE**, **WIDTH** | |

Modes: **NOVA** (echoes that bloom into a wash), **PULSAR** (rhythmic, discrete), **QUASAR** (instant cloud, no echoes), **COMET** (slapback that spreads and trails), **ECLIPSE** (dark, slow), **GALAXY** (long, deep slow modulation), **CORONA** (bright, fast shimmer), **VOID** (dense, dark, near-endless).

### Lucid (`lucid/`) — clean, transparent reverb, in the spirit of FutureVerb
Runs at full rate (48 kHz) for an open top. Dense diffusion before the loop, line lengths with no common factors, and independent drift on every line keep it smooth rather than metallic.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **SIZE** | Room size |
| Pad Y | **DECAY** | 0.2 – 60 s |
| Editor | **MODE**, **PREDELAY** (0 – 250 ms), **TONE**, **LOWCUT**, **WIDTH** | |

Modes: **ROOM**, **STUDIO**, **CHAMBER**, **PLATE**, **HALL**, **CATHEDRAL**, **SPACE**, **FROZEN**. FROZEN holds the space forever while new sound keeps flowing in, with a level keeper; there, DECAY sets how fast old sound gives way to new.

### Echo Field (`echo-field/`) — eight kinds of echo, each able to pour into a hall
| Control | Parameter | What it does |
|---|---|---|
| Pad X | **TIME** | 20 ms – 1.5 s; glides like tape |
| Pad Y | **FEEDBACK** | TAPE and DUB can run away gracefully at the top |
| Editor | **MODE**, **SPACE** (send into the hall), **TONE** (darker ↔ brighter than the mode), **MOD** (wow, flutter, chorus), **SPREAD** | |

Modes: **TAPE**, **BBD** (dark bucket-brigade), **DIGITAL**, **DIFFUSE** (each repeat smears more), **PINGPONG**, **MULTI** (three taps, left/centre/right), **DUB**, **LOFI**.

### Phase Space (`phase-space/`) — modulation that smears into space, in the spirit of Space Modulator
| Control | Parameter | What it does |
|---|---|---|
| Pad X | **RATE** | 0.01 – 12 Hz |
| Pad Y | **DEPTH** | |
| Editor | **MODE**, **FEEDBACK**, **DIFFUSE** (dry motion → moving haze), **SPREAD** (right side's sweep offset), **TONE** | |

Modes: **CHORUS**, **ENSEMBLE**, **FLANGER**, **TZFLANGE** (through-zero), **BARBERUP** / **BARBERDN** (endless flange), **DOUBLER**, **VIBRATO**, **PHASER**.

### Redshift (`redshift/`) — echoes that slide in frequency every repeat
A frequency shifter in the feedback moves every partial by the same number of Hz, so each repeat drifts further from harmony: glassy, then bell-like, then spiralling metal.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **TIME** | 20 ms – 1.5 s |
| Pad Y | **SHIFT** | 0 – 800 Hz per repeat (BEAT mode divides by 100) |
| Editor | **MODE**, **FEEDBACK**, **SMEAR**, **TONE**, **SPREAD** | |

Modes: **UP**, **DOWN**, **SPLIT** (left up, right down), **SPIRAL** (endless upward swirl), **RING** (ring-modulated), **CLANG** (through a metallic resonator), **BEAT** (tiny shifts: slow phasing).

### Stardust (`stardust/`) — granular space
The input is kept for 5.4 s and scattered into up to 12 grains, then into a hall. Each grain is slightly different in each ear, which keeps the cloud wide.

| Control | Parameter | What it does |
|---|---|---|
| Pad X | **SIZE** | Grain length, 15 ms – 1 s |
| Pad Y | **DENSITY** | 0.5 – 60 grains per second |
| Editor | **MODE**, **SPRAY** (how far back grains reach, up to 4 s), **SPACE**, **TONE**, **WIDTH** | |

Modes: **CLOUD**, **SCATTER**, **FREEZE** (stops recording; grains keep playing what was captured), **SMEAR**, **REVERSE**, **OCTAVES**, **SHIMMER**, **STRETCH** (crawls through the memory at a tenth of real time).

## Listening without the hardware

`tools/render_<effect>.cc` runs the exact same DSP on a computer and writes WAV files, using bells, pads and test signals from `tools/demo_signals.h`:

```
g++ -O2 -std=c++17 -I core/hfh -I tools -I bloom tools/render_bloom.cc -o render_bloom
./render_bloom .
```

The CI run uploads these as the **demo-audio** artifact.

## Layout

- `<effect>/header.c`: name, parameters and default pad mappings
- `<effect>/effect.h`: maps NTS-3 parameters and touches onto the DSP
- `<effect>/unit.cc`, `config.mk`: Korg's template glue
- `<effect>/*_dsp.h`: the DSP itself, with no SDK dependencies
- `core/hfh/`: the shared HFH core DSP library (see `core/README.md`)
- `tools/render_common.h`: the Spaces test harness (width, RT60, click checks)
- The Makefile comes from Korg's template at build time.

Developer ID `0x48464850` ('HFHP'). Unit IDs: 1 = Spring Tank, 2 = Sympathetic Strings, 3 = Bloom, 4 = Memory Fog, 5 = Aurora, 6 = Constellation, 7 = Supermassive, 8 = Glass Bells, 9 – 24 = Spaces (Vast Plate, Basilica, Cloud Chamber, Backwards Sky, Starfield, Ocean, Tape Cathedral, Hush, Stasis, Panorama, Orbit, Mobius, Respire, Solar Wind, Prism, Deja Vu), 25 – 30 = Space Machines (Supernova, Lucid, Echo Field, Phase Space, Redshift, Stardust).
