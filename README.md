# Promise

**Promise** is a **VST3** audio effect plugin (stereo) for **FL Studio**, made by **ymMatyy**.
It takes the audio of a track and transforms it with a **16-step sequencer** where, on every step, you can switch on and
combine **8 effects**: Loop, Stretch, Varispeed, Spread, Blur, Distort, Color and Space.
It is meant to twist a source sound in time with the music: stutters, tape stops, granular half-time,
lo-fi filters, reverb clouds.

> ### Project status: in testing
> Promise is **still being tested** and **has not been optimized yet**. It may contain bugs, higher CPU usage than
> necessary and behaviours that still need polishing. Parameters, factory presets and the look of the plugin may
> change from one version to the next, so projects saved with a test version might sound different with a later one.
> If you find a problem, please report it (see the end of this file).

## Installation (Windows)

From the repository's **Releases** page you can always download the latest version:

| File | What it is for |
|---|---|
| `Promise-Setup.exe` | Classic installer: copies the plugin to `C:\Program Files\Common Files\VST3` and can be uninstalled from Windows "Installed apps". |
| `Promise-Updater.exe` | Checks whether a newer version exists, downloads it and installs it over the old one. Run it by hand, with FL Studio closed. |
| `Promise-VST3-Windows.zip` | The plugin without an installer, for those who prefer to copy the `Promise.vst3` folder themselves. |

The installer and the updater are not digitally signed, so Windows may show "Windows protected your PC".
Click **More info** and then **Run anyway**. For now their messages are in Italian.

### First start in FL Studio

1. Open FL Studio, go to **Options > Manage plugins** and press **Find installed plugins**.
2. Open the **Mixer**, pick an empty effect slot on a channel that contains audio and look for **Promise**
   (if you do not see it, use **More plugins**).
3. Press play: the sequencer follows FL Studio's tempo.

Promise is an **effect**: load it in the Mixer slots, not in the Channel Rack.

## How it works

### The signal path, in order

1. **Input**: the incoming signal goes through the **INPUT** knob (-24 to +12 dB).
2. **Read source**: if Loop, Varispeed or Stretch is active on the current step, the sound is re-read from an internal
   buffer (the recent history of the audio, several seconds long) instead of passing through as it is.
   **Only one at a time** applies, with this priority: **Loop > Varispeed > Stretch**.
3. **Effects in series**, always in this order: **Distort > Color > Blur > Spread > Space**.
   The ones switched on for the step process the sound, the others let it through.
4. Global **Mix**: blends the original sound (0%) with the processed one (100%).
5. **Output**: final volume with the **OUTPUT** knob (-24 to +12 dB).

Every effect fades in and out over about 4 milliseconds to avoid clicks.
If no effect is active, the sound passes through unchanged.

### The sequencer

- **16 steps**, each with 8 switches (one per effect). Several effects can be on at the same time on the same step.
- The length of a step is chosen in the FX page: **1/8**, **1/16** (default) or **1/32** note.
  With 1/16 the 16 steps last exactly one bar in 4/4; with 1/8 they last two bars; with 1/32 half a bar.
- The sequencer is **locked to FL Studio's position**: the current step is calculated from the song position
  and the BPM. If the transport is stopped it runs **free**, at the host's BPM (120 if the host does not provide one),
  so you can try the sound without starting the song.
- Steps with no effect switched on let the original audio through.

### The three pages

**MAIN** - Eight buttons, one per effect. A button that is on keeps the effect **always active**, in addition to
whatever the sequencer switches on. The button's **LED** lights up every time the effect is working (by hand or from the sequencer).

**TABLE** - The **16 x 8** sequencer grid: columns are steps, rows are effects. Click a cell
to switch that effect on for that step. The column of the current step is highlighted.

**FX** - The effect parameters, the step length, the loop length and the global Mix.

### The eight effects

| Effect | What it does | Parameters (FX page) |
|---|---|---|
| **Loop** | Repeats a very short piece of the audio that just played: stutter / roll effect. The piece is a fraction of the step. | **Loop length**: 1/2, 1/4 (default), 1/8 or 1/16 of a step |
| **Stretch** | Stretches time without changing pitch, using overlapping grains (80 ms): grainy texture, half-time. | **Stretch**: speed from 25% to 100% (50% default) |
| **Varispeed** | Gradual slowdown like a tape or a vinyl record coming to a stop (tape stop). The speed drops and the volume fades as the tape stops. | **Vari depth**: 0-100% (how much it slows down, 100% = full stop); **Vari steps**: 1 to 8 steps to complete the slowdown (4 default) |
| **Spread** | Widens the stereo image, even on nearly mono signals (mid/side plus a 12 ms delay to decorrelate). | **Spread**: 0-100% |
| **Blur** | Smears transients and softens the sound with a two-stage diffusion and a filter that darkens from 12 kHz down to 1.2 kHz as the effect increases. | **Blur**: 0-100% |
| **Distort** | Soft-curve saturation (tanh). The volume is **automatically brought back to that of the original signal**, so the distortion does not raise the level. | **Drive**: 0-100%; **Dist level**: -18 to +6 dB to set the volume to taste |
| **Color** | Band-pass filter, radio or telephone style: keeps only a band of frequencies. | **Color freq**: 200-8000 Hz (1200 default); **Color amt**: 0-100% (85% default) |
| **Space** | Reverb. The sound of the step goes into the reverb and its tail keeps ringing after the step has ended. | **Space lvl**: reverb level, 0-100%; **Space size**: room size, 0-100% |

### Typical combinations

- **Tape stop**: Varispeed + Distort on the last 4 steps.
- **Granular half-time**: Stretch + Blur + Space on the same steps.
- **Rhythmic stutter**: Loop on single steps, with Spread to widen only those hits.
- **Lo-fi accents**: Color plus a little Space.
- To avoid losing low frequencies with aggressive effects (Distort, Loop), lower the global **Mix**.

## Interface

- **Top**: plugin name, **preset** menu with `<` `>` arrows, **SAVE** and **DEL** buttons.
- **Display**: preset name, 16 bars showing the current step and a status line with the loop length,
  the read speed (SPD), the pitch (PITCH) and whether Varispeed is active.
- **Side knobs**: INPUT on the left, OUTPUT on the right.
- **Knobs**: drag vertically. A **right click** on a knob opens a window where you can type the exact value
  (for percentages type for example `70` to get 70%).
- **Resizable window**: drag the handle in the bottom right corner (75% to 250%, aspect ratio locked).
  Promise remembers the last size. Moving the window around the screen is handled by FL Studio with its title bar.
- Some texts inside the plugin (dialog windows, the preset list heading "I TUOI PRESET", which means "your presets")
  are currently in Italian.

## Presets

The menu at the top contains the factory presets and, under "I TUOI PRESET", the ones you save.

**Factory presets**
- **INIT**: everything off.
- **Dark Trap - Tape Stop**: Varispeed + Distort on the last 4 steps.
- **Lo-Fi Hop - Half Time**: Stretch + Blur + Space on steps 5-8 and 13-16.
- **Trap / EDM - Stutter**: Loop + Spread on steps 4, 8, 12, 15 and 16.
- **Boom Bap - Radio Lo-Fi**: Color + Space on the off-beats (steps 3, 7, 11, 15).
- **Ambient - Cloud**: continuous Stretch + Blur + Space.
- **Industrial - Crush**: Distort + Color + Loop and a short tape stop.

Loading a factory preset sets the parameters to the preset's values and **does not change** INPUT and OUTPUT.

**Your own presets**
- **SAVE** stores the grid, the MAIN buttons and all parameters. If you leave the name empty, Promise names it "Preset 1", "Preset 2" and so on.
- **DEL** deletes the selected personal preset.
- They are `.promisepreset` files stored in `%APPDATA%\ymMatyy\Promise\Presets`.
  To share them with someone else, just copy those files into the same folder.

## Automation and saving

- **All** parameters can be automated from FL Studio: knobs, MAIN switches and the 128 grid cells.
- The plugin state is saved together with the FL Studio project.

## Technical details

- Format: **VST3**, **stereo** in / **stereo** out. No MIDI support.
- Built with **JUCE 8** and **C++20**. Windows builds are compiled by GitHub Actions.
- **Tail**: declared as 3 seconds, to let the reverb finish.
- **Latency**: Promise **does not report any latency** to the host. With **Stretch** active the sound is however delayed by about
  160 ms, because it reads from the history buffer.
- With the transport stopped the sequencer runs free; during playback it follows the host position.

## Known limitations (to be improved)

- **In testing, not optimized**: CPU usage may be higher than necessary, especially with Stretch, Blur and Space on together.
- Only one "read" effect at a time (Loop, Varispeed and Stretch do not add up: the first one according to the priority wins).
- There is no editor for the parameters of single steps: the parameters of every effect are global.
- No latency is reported to the host when Stretch is on (see above).
- Only the **Windows** version is built for now. macOS is not supported.
- Tested only in **FL Studio**: behaviour in other hosts has not been verified.
- The installers are not signed (Windows warning on first start).
- Factory preset values and some behaviours may change in the future.

## Building from source

You need CMake 3.22 or later, Git and Visual Studio with the C++ workload.

    cmake -B build -A x64
    cmake --build build --config Release

The plugin ends up in `build/Promise_artefacts/Release/VST3/Promise.vst3`.

## Reporting a problem

Open an **Issue** on the repository and write: your FL Studio version, what you were doing, what you expected and what happened.
If you can, attach the preset or a screenshot of the plugin.

---

Promise · by **ymMatyy** · test version
