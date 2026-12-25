# Sawhenge

A supersaw synth that goes a long way past seven. Up to 2,048 band-limited saws on every note
(1,024 in the main stack, 512 an octave down, 512 an octave up), two filters with five models,
and a blade that rises behind the stones while you play.

A Fintonlabs plugin. macOS, VST3 and AU, plus a standalone app. Built with JUCE 8 and CMake.

![Dark](docs/sawhenge-dark.png)
![Light](docs/sawhenge-light.png)

`docs/sawhenge-demo.wav` is rendered straight from the engine.

## Download

Every push to `main` is built on a Mac by GitHub Actions. Open the latest run under the Actions tab and
download `Sawhenge-macOS`: a universal VST3, AU and standalone app, with install notes. Tagging a commit
`v0.4.0` style attaches the same zip to a GitHub Release. The builds are unsigned, so see `INSTALL.txt`
in the zip for the one Terminal line macOS needs.

## Build

```
./build.sh
```

Needs Xcode command line tools and CMake (`brew install cmake`). It runs the core tests, prints how
much CPU the engine uses on your machine, fetches JUCE 8.0.9, builds a universal binary and installs
into `~/Library/Audio/Plug-Ins`. To use a JUCE checkout you already have:
`SAWHENGE_JUCE_PATH=/path/to/JUCE ./build.sh`.

## How big is it

| Synth | Saws or oscillators per note |
| --- | --- |
| Roland JP-8000 Super Saw | 7 |
| Access Virus HyperSaw | 9 |
| Synapse Dune 3 (advertised) | 520 |
| Sawhenge | 2,048 |

The Dune figure is Synapse Audio's own. I have not found a product that advertises more per note,
which is not the same as proof that none exists. At 16 voices Sawhenge can run 32,768 saws, but that
is a CPU question: run `./build.sh` and read the timing table before leaning on it.

## CPU

| Control | What it does |
| --- | --- |
| CPU cores | 1 to 8, default 4. Each sounding note is rendered on its own core when the load is worth splitting. The audio is bit-identical whatever you set |
| Quality | Full, or Eco. Eco halves the stack above 16 saws and runs the filters once per sample instead of twice |

Both are machine settings: changing patch does not touch them. `./build.sh` prints a timing table for one core,
four cores and four cores with Eco. Threading helps chords, not a single held note, because a note is one job.

Since v0.4 the saw kernel, filter and compressor do less work per sample: stacks of 128 to 2,048 saws measured 15 to 35% less
CPU on one core, chords spread better over several cores, and the effects sleep after five seconds of silence.

## The saw

| Control | What it does |
| --- | --- |
| Saws | 1 to 1,024 in the main stack. Level stays put as you turn it |
| Detune | Spread of the stack, up to about 120 cents either side |
| Spread | Classic (dense in the middle, like the old hardware), Even, or Cloud (random) |
| Focus | Quietens the outer saws so the pitch centre is clearer |
| Width | Stereo spread |
| Scatter | Random start phase. At 0 every saw starts together, which gives a hard laser attack |
| Drift | Slow random pitch wander on each saw |
| Air | High-pass that follows the note and takes the rumble out of the beating |
| Low and High octave | Two more stacks, each half the size of the main one |
| Sub sine, Noise | A sine an octave down and white noise, both through the filters |

## The filters

Two filters, each with the same eight controls, routed serial, parallel or anywhere between.
Morph means something different in each model, and the curve above the controls shows it.

| Model | Character | Morph |
| --- | --- | --- |
| Ladder | Four-pole, saturating, self-oscillates | LP24, LP12, band, HP24 |
| State | Clean two-pole | Low, band, high, notch |
| Scream | Two-pole with overdriven resonance | Low, band, high |
| Comb | Tuned feedback comb, best with key track at 100 | Damping |
| Vowel | Three formants | A E I O U, and cutoff shifts the formants |

Ladder, State and Scream run twice per sample so they stay in tune and stable near the top.

## Effects

| Effect | What it does |
| --- | --- |
| Hyper | Four moving taps per side that thicken the whole signal after the filters. Hyper detune sets how far they move |
| Compress | One control. More lowers the threshold and adds make-up gain, so the sound gets denser |
| Delay | Tempo-synced ping-pong, 1/16 to 1/2 |
| Reverb | Eight-line hall with size and damping |

Order is Hyper, Compress, Delay, Reverb, then a soft limiter.

## Playing

- 102 factory patches in seven groups, level-matched. The arrows step through them, the name opens the list.
- Save and Load sit next to the patch name. Patches are `.sawhenge` files, kept by default in `Documents/Fintonlabs/Sawhenge Patches`, and anything in that folder also shows under "Your patches".
- Drag a row sideways to change it. Shift drags finely, double-click resets, the mouse wheel and arrow keys work too.
- Every control is a host automation parameter. Pitch bend, mod wheel (to cutoff) and sustain pedal are wired in.
- Light, Dark or Auto, saved with the project. The window resizes from the corner.

## The picture

One tooth per saw. Teeth move around the blade at their own detune rate, so with Detune at 0 the blade is
rigid and it shears slowly as you open it up. The grey rings are the two octave stacks. The whole blade
swells gently with the output level. It moves at 10 frames a second and draws at most a few hundred teeth. Under the ground line is the same stack laid out on a cents rule.

## Tests

```
c++ -O3 -std=c++17 -pthread -I core tests/core_tests.cpp -o /tmp/t && /tmp/t
```

Checks the saw shape, that loudness holds from 1 to 1,024 saws, 600 random filter settings for stability,
ladder attenuation, every patch (finite, audible, under full scale, silent after release) and voice handling.
`/tmp/t --bench` times the engine, `/tmp/t --demo out.wav` renders the demo.

After editing `core/Presets.h` run `tools/calibrate.sh` to level-match the patches again.
`-DSAWHENGE_BUILD_TOOLS=ON` adds `SawhengeShot`, which renders audio and screenshots the editor.

## Licences

Archivo typeface: SIL Open Font Licence (`assets/OFL-Archivo.txt`). Icons: Tabler Icons, MIT.
JUCE is AGPLv3 or commercial, which matters if you hand out builds.
