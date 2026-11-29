# AutoJam FM-1

[简体中文](AUTOJAM.zh-CN.md) · [English](AUTOJAM.en.md)

M-VAVE FM-1 Standalone Improvisation Firmware. Press PLAY at startup to let the band perform; press REC to play, then press REC again to hand the next phrase over to the machine. If a key is still held down, recording will only end once the last key is released. The 16th note serves as the input grid, where each note can have its own duration. Supports up to two bars and eight attacks.

## Listening to 738

Select AUTO on each track and use the style scale. Listen for the climbing shuffle bass in Blues, the chromatic pickup into the next chord in R&B, and the space between two plucked answers in Miyako.

[Nine-style A/B recording](https://github.com/nasonliu/AutoJam-FM1/releases/download/v1.3.1/FM1-738-AB.m4a) · [Scores, research and listening cues](docs/STYLE-738.md)

## First time playing? Use AUTO first

1. Adjust MASTER to a comfortable volume and press PLAY. The default is Pop; start by counting "one, two, three, four" along with the drums.
2. Press REC. When the screen displays REC, play a phrase using any three keys. Try "long, short, pause, long"—the last key can extend into the next bar.
3. Press REC again and release the last key. Wait for BAND / REPLY to hear how the machine responds. The longer the green bars on the bottom row, the longer the note sustains.
4. Retain your recent motif, turn ALGORITHM to select Swing, R&B, or 8-bit. During playback, change arrangements at the bar lines. After selecting GLO, turn K3 ON, and the white keys will play according to the current scale.

## Monitoring the Screen and Lights

The top of the screen displays the current page and tempo. Turning ALGORITHM changes to a different style poster; during playback, characters will bounce along with the beat. The 16 cells below display the position within a bar, with four cells per beat. The PLAY green light breathes on every beat; in the standard performance page, there are four groups of white keys that breathe in rotation. Pressed keys remain lit. Hold SCL to see the eight white keys on the left correspond to the eight chords on the screen.

The bottom four cells indicate the functions and current values of K1–K4 according to the panel order. Turning any knob will briefly enlarge that item. In the Drum Machine page, hold ENV to change the fourth cell from Decay to Tune.

| Page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| PHRASE / STAGE | Tempo | Melody Variation | Melody Density | Lead Volume |
| TRACKS | Lead Volume | Bass Volume | Chord Volume | Drum Volume |
| DRUMS / STEP EDIT | Drum Kit | Drum Part | A–D Patterns | Decay; hold ENV to Tune |
| SETTINGS | Tonic | Scale | Smart White Keys | Lead Volume |

![Panel Layout: All pages and K4 tuning prompt](docs/media/FM1-736-panels.png)

## Controls

| Control | Usage |
|---|---|
| PLAY / REC | Start or Stop / Start or End a motif. Pressing REC while stopped will start playback simultaneously. |
| MASTER | Overall device volume |
| K1 / K2 / K3 / K4 (Phrase, Stage pages) | Tempo, Motif pitch development, Melody density, Lead volume |
| ALGORITHM / PRESETS | Choose a style / browse factory sounds or select AUTO. |
| SELECT / ARP | Select P1–P6 / Toggle progression |
| SEQ | AUTO chord progression; LOOP: select a chord first, play a phrase, then release to let it develop |
| SCL + 8 left white keys | View and select eight chords; change chords at bar lines during playback |
| FX + White Keys | From left to right: 16 percussion positions including Kick, Snare, Closed Hi-hat, Open Hi-hat, Clap, Rimshot, etc.; hand-played rhythms can participate in melody development |
| GLO | Key page. K1 selects Tonic, K2 selects Scale, K3 toggles white keys to follow scale |
| OCT− / OCT+ | Lower or raise keyboard octaves |
| HOME / EDIT | Cycle through Phrase, Stage, Tracks, Drum Machine and Moon Jam / In Drum Machine, switch between Percussion and Step Edit; in other pages, returns to Phrase |
| ENV / LFO | Step-adjust Lead release time / Vibrato depth |
| SAVE | After stopping, save the current motif and performance settings; automatically loads upon restart. Use project slot D; if an existing Felucca project is detected, it will prompt for a second confirmation press. |

During recording, the top row YOU draws the input, while the automatic response BAND is drawn on the bottom row. In the STAGE page, the four characters respond to the attacks of the Lead, Bass, Chords, and Drums respectively. When the machine's lead part is within the current keyboard range, the corresponding keys will light up.

## Create Your Own One-Bar Drum Beat

In DRUM PADS, the white key lights show which drum parts are triggered. After entering EDIT for step editing, moderately lit white keys represent programmed steps; fully lit keys indicate the current playback step or a key being pressed.

Press HOME to go to DRUM PADS and use the white keys to drum. Use K1 to select AUTO, BREAK 8, or one of the 9 Felucca and 32 SLOOP kits, including 808, 909, BOOMBAP, JUNGLE, LATIN, CHIP, JAZZ; K2 selects the percussion part to edit; K3 selects one of four rhythms (A–D); K4 adjusts Decay, or hold ENV and turn K4 to adjust Pitch. Model drums will map certain percussion sounds to the same drum part.

Press EDIT to enter STEP EDIT. After selecting KICK, press the 1st, 5th, 9th, and 13th white keys (counting from the left) to get a kick on every beat; turn K2 to SNARE and press the 5th and 13th keys. Pressing the same cell again will deselect it. Patterns are overlaid on the drums of the current style; switching patterns during playback will wait for the bar line. Press SAVE while stopped to save the four pattern groups, motifs, and mix into slot D.

## Accompaniment Variations in FM-1_737

Each style has six chord progressions. In Phrase, Stage, or Drum Machine pages, turning SELECT cycles forward and backward; ARP can switch forward one by one. During AUTO playback, the selected progression will enter at the start of the next four-bar phrase; in the GLO page, you can view the currently active P number and chords. On the Tracks page, SELECT continues to be used for selecting tracks. P1 and P2 retain their original chord order.

Turning K2 (Variation) on the Phrase or Stage pages also changes the accompaniment. During continuous 16-bar playback, you will hear four 4-bar segments. When K2 is at 0, the basic groove is used for the whole cycle; at 1–33, the 2nd segment uses a variation; at 34–66, the 3rd segment also uses a variation; at 67–100, the 4th segment also uses a variation. The threshold is read at the start of each segment. Each style has independent drum, bass, and chord accents; in LOOP mode, you can still use white keys to select chords while retaining hand-played drums and response space.

## Selecting Style, Key, and Manual Chord Transitions

ALGORITHM allows cycling through Lo-fi, Swing, Ambient, Bluegrass, Bossa Nova, 8-bit, Synthwave, R&B, Rock, Pop, Chinese Pentatonic, Miyako, Americana, and Blues. In GLO, K1 can select one of twelve tonics or follow the style; K2 can select Style Default, Natural Major/Minor, Harmonic Minor, Major/Minor Pentatonic, Dorian, Mixolydian, Lydian, Miyako, or Blues. For example, if K1 selects G and K2 selects Major, then use SELECT to switch P1–P6, the chords and auto-melody will transpose together.

Press SEQ to switch to LOOP. Hold SCL to view eight chords, press the corresponding white keys to select a chord, and play in a motif while leaving space for the machine to respond. On the Tracks page in HOME, you can see the attack positions for Kick, Snare-type, Hi-hat type, Bass, Chords, and Lead; K1–K4 on this page independently adjust the volume of the four tracks. Turn SELECT to choose Lead, Bass, Chord, or Drum tracks, then turn PRESETS to change timbres or drum kits. Turn to the leftmost AUTO to restore the style default for that track. Each style remembers its own four-track instrumentation; pressing SAVE while stopped saves them all together. The Drum track offers BREAK 8, 9 Felucca kits and 32 SLOOP synthetic kits.

## USB MIDI, installation and building

Performance can be completely decoupled from a computer. USB MIDI Channel 16 F3–G5 corresponds to the panel keys; a CC66 value of 64 or higher is equivalent to one REC press. MIDI Start and Stop control playback, and the tempo is determined by the device's K1.

Download the [v1.5.0 firmware](https://github.com/nasonliu/AutoJam-FM1/releases/tag/v1.5.0) or follow the [installation and build guide](BUILDING.md). Set JIELI_TOOLCHAIN and AC79_SDK on Linux x86-64 and run `./build.sh` with both submodules present. The default single-core build produces `build/AutoJam-FM1.fwsc` with identity `FM-1_743`. Follow the migration instructions for the firmware currently on the device.

The hardware base uses Felucca and its BSP; the original license and copyright notices are preserved in this directory. The Melody engine was moved from AutoJam; see the Apache-2.0 license and file headers under `firmware/autojam`.

The firmware transmits the upper and lower halves of the screen asynchronously, with the accompaniment continuing to step during screen refreshes. The K1 speed simultaneously drives the accompaniment and the beat sync delay effect.

[FM-1_739 motif variation and K2](docs/MOTIF-739.md)

[FM-1_740 chordal replies and cadence rules](docs/MOTIF-740.md)

## Lead-track chord replies in 741

Select Pop and turn K2 (Variation) to 100 on the performance page. Press REC, play a phrase and press REC again. After the opening statement, the lead track plays selected accents and endings as two or three simultaneous notes with the same lead patch. Turn down bass, harmony and drums to hear the complete reply on its own. Changing PRESETS on the lead track changes the sound of the entire voicing. The BAND row stacks the pitches at their common onset, and all corresponding keys within the panel range light up.

## 742 · Moon Jam circle of fifths

From PHRASE, press HOME four times. The outer ring follows the transposed chord root; the star travels when it changes. Pink dots follow played keys and dispatched lead notes, including simultaneous replies. The line remembers the six most recent distinct successive melody pitches modulo the octave. The footer follows up to four progression slots at a time. In LOOP it shows the current chord and any queued change. REC works without leaving the wheel.

## 743 · Electronic styles

Turn ALGORITHM past BLUES to find ACID HOUSE, ELECTRO and JUNGLE. Use K1 on the performance page for tempo and SELECT for each style’s six progressions. Try Acid and Electro at 128 BPM for comparison, then Jungle at 172 BPM. During playback, style changes take effect at the next bar.

- **Acid House.** Set Bass to AUTO to hear per-step accents and slides. Consecutive tied notes glide, and accents deepen the filter envelope. Set K2 to 100 on the performance page, press REC, play a phrase and press REC again. Listen for fifths or octaves on lead reply accents.
- **Electro.** Listen for the gaps between the kick, clap and short bass answers. Chordal lead replies double the melody at the octave.
- **Jungle.** The default BREAK 8 kit plays eight slices of an original drum loop. The opening bar keeps the loop in order, then later bars swap the tail and retrigger a slice. Audition the slices on the rightmost eight white keys in DRUMS. Select a conventional drum kit to hear the broken kick, snare and hat pattern instead.

The original fourteen styles retain their track choices when loading a 742 save. Stop playback and press SAVE to store new choices.
