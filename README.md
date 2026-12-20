# Promise – VST3 Effect Sequencer

**Promise** is a creative VST3 audio effect plugin featuring a 16-step sequencer with 8 combinable audio effects.

Designed for FL Studio and other VST3-compatible DAWs, Promise allows you to create rhythmic patterns, glitch effects, tape stops, lo-fi textures and experimental sound transitions.

## Features

- **16-Step Sequencer** – Assign effects to individual steps.
- **8 Built-in Effects** – Combine multiple effects on each step.
- **Real-Time Sequencing** – Follows your DAW's playback position.
- **Free Running Mode** – When playback is stopped, the sequencer runs freely.
- **Global Mix Control** – Adjust the overall wet/dry balance.
- **Built-in Presets** – Explore different sound combinations.
- **DAW Integration** – Change presets using your DAW's program selection controls.

## Available Effects

| Effect | Description |
|---|---|
| Loop | Repeats audio segments for rhythmic stutters and glitches. |
| Stretch | Alters playback duration. |
| Varispeed | Changes playback speed and pitch simultaneously. |
| Spread | Creates stereo width. |
| Blur | Adds atmospheric textures. |
| Distort | Adds distortion and saturation. |
| Color | Changes the tonal character of the audio. |
| Space | Adds spatial depth and ambience. |

## Interface & Controls

### MAIN
Eight dedicated buttons allow you to activate or deactivate each effect manually.

The LED indicator lights up whenever an effect is active, whether triggered manually or by the sequencer.

### TABLE
A 16 × 8 grid where each cell represents an effect assigned to a specific step.

- Each column represents one of the 16 sequencer steps.
- Each row represents one of the 8 effects.
- Multiple effects can be activated on the same step.
- The sequencer follows the DAW playback position.

### FX
The FX section provides access to effect parameters and global controls.

- Individual effect parameters.
- Step length selection: 1/8, 1/16 and 1/32.
- Global Mix control.

## Effect Priority

When multiple effects are assigned to the same step, the plugin processes them according to the following rules.

**Playback-based effects:**

1. Loop
2. Varispeed
3. Stretch

Only the highest-priority playback effect is selected.

**Additional effects:**

The following effects can be combined and are processed in this order:

1. Distort
2. Color
3. Blur
4. Spread
5. Space

### Distortion Level Compensation

The Distort effect automatically compensates its output volume to match the original signal level.

The **Dist Level** parameter provides additional adjustment from -18 dB to +6 dB.

## Built-in Presets

| Preset | Effects & Description |
|---|---|
| Dark Trap – Tape Stop | Varispeed + Distort on the last 4 steps. |
| Lo-Fi Hop – Half Time | Stretch + Blur + Space. |
| Trap / EDM – Stutter | Loop + Spread on selected steps. |
| Boom Bap – Radio Lo-Fi | Color + Space on offbeats. |
| Ambient – Cloud | Continuous Stretch + Blur + Space. |
| Industrial – Crush | Distort + Color + Loop + short tape stop. |

Presets can be selected using the menu at the top of the interface, the navigation arrows or your DAW's program change controls.

## Compatibility

- **Format:** VST3
- **Primary DAW:** FL Studio
- **Other DAWs:** Compatible with VST3-supported software.

## Installation

1. Download Promise.
2. Place the VST3 file in your VST3 installation folder.
3. Open your DAW and perform a plugin rescan.
4. Load **Promise** as an effect on an audio track.
5. Start creating your own effect sequences!

## License

See the repository's license information for usage and distribution terms.
