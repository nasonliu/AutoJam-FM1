# AutoJam FM-1

[简体中文](README.md) · [English](README.en.md)

Turn the M-VAVE FM-1 into a small band that can play call-and-response with you. Press **PLAY** to get lead, bass, harmony, and drums. Press **REC**, play a few notes, and press it again; the band will remember your pauses and durations, responding on the subsequent chords. The entire generation and synthesis process runs locally within the device.

**[Download v1.5.0 Firmware (FM-1_743)](https://github.com/nasonliu/AutoJam-FM1/releases/tag/v1.5.0) · [Player guide](AUTOJAM.en.md) · [Building & USB Installation](BUILDING.md#install)**

## 743 · Three electronic styles

On **PHRASE**, turn **ALGORITHM** past **BLUES** to reach the three styles below. Turn **K1** to set the tempo and **SELECT** to choose one of six chord progressions (P1–P6) for each style. Press **PLAY** to start the band. To hear a reply to your own phrase, press **REC**, play a few notes, then press **REC** again.

All three clips were recorded from the FM-1’s USB audio output using the same five-note motif. The first four bars isolate drums and bass. Harmony and lead replies join for the next four.

| Style | Try it on the FM-1 | Hardware recording |
|---|---|---|
| **Acid House** | On **TRACKS**, turn **SELECT** to **Bass** and turn **PRESETS** fully left to **AUTO**. Listen for the 303 sliding between notes and the filter opening on accented steps. | [128 BPM · Acid House](https://github.com/nasonliu/AutoJam-FM1/releases/download/v1.5.0/FM1-743-Acid-House.m4a) |
| **Electro** | Keep Acid’s 128 BPM and switch to **ELECTRO**. Count along with the clap, then listen for the short bass answers in the gaps between kicks. Record a phrase to hear the lead answer in octaves. | [128 BPM · Electro](https://github.com/nasonliu/AutoJam-FM1/releases/download/v1.5.0/FM1-743-Electro.m4a) |
| **Jungle** | Set the drum track to **AUTO**. On **DRUMS**, play the rightmost eight white keys to audition the eight slices of the original **BREAK 8** loop. Press **PLAY** to hear the opening bar in order and the later endings rearranged and retriggered. | [172 BPM · Jungle](https://github.com/nasonliu/AutoJam-FM1/releases/download/v1.5.0/FM1-743-Jungle.m4a) |

## Moon Jam · circle of fifths

![Animated Moon Jam screen showing the chord-root star and the pink notes of a lead reply](docs/media/FM1-742-moon.gif)

1. **Open the wheel.** From **PHRASE**, press **HOME** four times, then press **PLAY**. The rabbit bobs to the beat. The boxes at the bottom show your place in the chord progression.
2. **Follow the harmony.** The gold ring marks the current chord root. When the root changes, the star hops to its new position. Neighbouring positions on the wheel are a fifth apart. Longer progressions appear four slots at a time.
3. **Watch the band answer.** Press **REC** on the wheel, play a short phrase, then press **REC** again. Pink dots light up for the keys you play and the notes the lead sounds. A line traces the last six pitch classes. To see a chordal reply, try **Pop** with **K2 (Variation)** at **100** on the performance page. When the lead sounds two or three notes together, their dots light up together.

[Listen to the 742 hardware recording](https://github.com/nasonliu/AutoJam-FM1/releases/download/v1.4.0/FM1-742-moon-live.m4a) · [Full player guide](AUTOJAM.en.md)

## Listening to 738

Select AUTO on each track and use the style scale. Listen for the climbing shuffle bass in Blues, the chromatic pickup into the next chord in R&B, and the space between two plucked answers in Miyako.

[Nine-style A/B recording](https://github.com/nasonliu/AutoJam-FM1/releases/download/v1.3.1/FM1-738-AB.m4a) · [Scores, research and listening cues](docs/STYLE-738.md)

## Getting Started

1. Press **PLAY** and count the beat with the green light. The 16 white keys are grouped in fours from left to right to indicate the four beats of a measure.
2. Turn **ALGORITHM** to change styles. The poster updates immediately, and arrangement changes take effect at the next measure during playback.
3. Press **HOME** to switch to **TRACKS**, turn **SELECT** to choose a track, and turn **PRESETS** to select a timbre. The four bottom cells correspond to K1–K4 on the panel; rotating them will enlarge the function and value display. Stop playback and press **SAVE** to save custom arrangements for each style.

![From cassette tapes to harmonicas: 14 styles of screen posters](docs/media/FM1-736-themes.png)

FM-1_737 extends the progression of each style across P1–P6. Use **SELECT** or **ARP** to change progressions; on the standard performance page, **K2** controls the intensity of variation within a four-measure phrase. [737 Arrangement Operations](AUTOJAM.en.md)

[Chaptered live recordings of 14 styles](https://github.com/nasonliu/AutoJam-FM1/releases/download/v1.3.1/FM1-738-live-14-styles.m4a) · [84 chord progressions](docs/FM1-737-progressions.csv)

### Audio Demo Archive · v1.1.0

[Play 19-second multi-track demo](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/band-demo.mp3). Each segment is 2.4 seconds. The first three segments are Pop drums, bass, and harmony respectively; the 4th segment is full ensemble. This is followed by transitions through 8-bit, Synthwave, R&B, and Swing. All sounds are offline rendered by the firmware's synthesizer.

### One Motif, Three Responses (v1.1.0 Demo)

The demo begins with the same simulated keyboard input: the first note is slightly long, the second is short, followed by a small gap, then holding the third note. After listening to the three notes, wait for the next measure to hear the machine's response. All three examples retain only the lead track to facilitate comparison of timbre, duration, and resolution.

[Listen to R&B](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/reply-7.mp3) · [Listen to 8-bit](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/reply-5.mp3) · [Listen to Synthwave](https://cdn.jsdelivr.net/gh/nasonliu/AutoJam-FM1@v1.1.0/docs/media/reply-6.mp3)

### Performance and Drum Machine

743 offers 125 melodic presets, 42 drum kits and 17 arrangements. Swing uses swung eighths and ride cymbal; Bluegrass uses short off-beat harmonies; 8-bit uses chiptune timbres; Synthwave uses synth bass. On the track page, turn **SELECT** to choose a track, then use **PRESETS** to modify the arrangement for the current style; **AUTO** restores the default for that track. **HOME** cycles through Phrases, Stages, Six-line Tracks, Drum Machine, and Moon Jam. The movements of the Stage keyboardist, bassist, harmony keyboardist, and drummer are driven by actual note triggers.

![Seven interfaces and enlarged knob prompts for drum machine tuning](docs/media/FM1-736-panels.png)

The drum machine supports 42 kits, 16 white-key percussion positions, and four saveable 16-step layered rhythms. You can play percussion while performing or use **EDIT** to program drums step-by-step using the keys. The four knobs on the track page control Lead, Bass, Harmony, and Drums respectively; overall device volume is controlled by **MASTER**.

### Sources and Building

This project ports the motif engine from the small guitar [AutoJam](https://github.com/nasonliu/AutoJam) onto the FM-1 audio and hardware base of [Felucca](https://github.com/hugelton/Felucca). The interaction for drum machine white-key percussion and performance feedback is referenced from [sloop-fm1](https://github.com/isod89/sloop-fm1). For attributions and licenses, see [CREDITS](CREDITS.md), [LICENSING](LICENSING.md), and the [Motif Engine License](firmware/autojam/LICENSE).

Recursively clone to obtain fixed versions of the BSP and sound sources. Build dependencies can be found in [BUILDING](BUILDING.md). After configuring the SDK and toolchain according to the documentation, run `./build.sh` to output `build/AutoJam-FM1.fwsc` (Device ID FM-1_743).

For the 738 timing test, we recorded all 14 styles on a single FM-1 at 110 BPM, with at least 16 measures per style. Total of 3,612 steps, with a maximum scheduling latency of 2 ms. Audio buffer timeout and USB packet loss were both 0, with 31 cumulative instances of early voice release. [Per-style live data](docs/FM1-738-timing.csv)
