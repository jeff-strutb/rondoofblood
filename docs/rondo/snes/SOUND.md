# Rondo of Blood on the SNES: sound

Status, 2026-11-28. The native SPC700 driver plays the game's sound effects and PSG music on bsnes, and the
MSU-1 plays the game's CD tracks and its cutscene voice lines. Checked on bsnes (below, "What has been
shown"): over 1,786 ticks of a test schedule, every voice's parameters are the same as the decompilation's
own driver gives, tick for tick, and every S-DSP register the output stage writes is what the output law
says. The in-game ADPCM voices are not done: they need Jeff's ruling ("Rulings needed", 1).

The architecture (Jeff's direction): a true native port, nothing imitating the PC Engine. The game's
sound effects and PSG music on a native SPC700 driver; the Red Book CD audio and the ADPCM voices on the
MSU-1; game state behaviour-exact to the C; data transformed at build time from the disc's bytes.

How this meets it: the SPC700 driver is the game's sound driver written routine for routine in SPC700
code from `src/rondo/audio/sound_driver.c`, and its output is set on the S-DSP's own voices (BRR samples,
pitch, GAIN, VOL). There is no PSG register file, no PSG write protocol and no CD or ADPCM unit model.
The CD tracks and voice lines are PCM made at build time from the disc's sectors.

## 1. What the game's sound does (from the decompilation)

### The PSG driver

`src/rondo/audio/sound_driver.c` (`asm/rondo/audio/sound_driver.s`): loaded with the kernel's second
block, sectors $4D-$56 of the data track, at $8000-$CFFF (banks $75-$77), mapped only while the kernel
calls it. Three entries (`sound_calls.c`): `SoundCommand` (A a command), `SoundFrameTick` (each frame, from
the frame interrupt), `SoundStopAll`. Its work RAM is $2050-$205D and $22D0-$25FF of the game's RAM;
nothing outside the driver reads it (every use of a `Sound*` name outside `src/rondo/audio` is a call of
those entries, or an address that another overlay's symbol shares).

- **Eight channels.** 0-5 are the music's, one for each PSG channel; 6 and 7 are the effects', on PSG
  channels 4 and 5. While an effect plays on 6 or 7, music channel 4 or 5 runs on but leaves its PSG
  channel alone (`effect_holds`); when the effect ends, the music's waveform goes back on it.
- **Commands** (`SoundDriverCommand`): $FF stop all, $FE fade the music, $FD/$FC the second or first
  balance table, $55-$61 music (13 pieces, `SoundMusicTable`: six sequences each), $62 up an ADPCM voice
  (below), $01-$3C an effect on channel 7 or 6, $3D-$54 an effect on both (`SoundEffectTable`: a
  priority and a pointer to the sequence's address, or to two). An effect starts only if its priority
  is at least what plays there. Nothing starts while music $60 plays on channel 0 (except $61 and the
  four controls).
- **Sequences**: notes $00-$5F (a length; with bit 7, the channel's default length), $60-$6F the gate,
  $70-$7F the volume, $E0 rest, $E1 length and gate, and $E2-$FF: waveform, pan, vibrato (delay, speed,
  depth growing by $F9's rate), a modulation table, two loops that add volume and detune each pass, tempo
  and tempo slides, transpose, tremolo, volume and volume slides, glides (from the last note, from below,
  or $F3 seen ahead), fine tune, a repeat section, pan slides, an envelope (attack from 16 presets, decay
  and release from ten rates, sustain), a ramp, jump, call (one level) and return/end.
- **Per frame** (`SoundChannelTick`): the tempo added to a phase; a carry is a tick, on which the note
  counts down and the sequence is read on; between ticks the volume and pitch run (`SoundVolumeTick`,
  `SoundPitchTickPlain`).
- **Volume** (`SoundApplyVolume`): the note's volume ($10 + 0-15) less the envelope, the slide, the ramp,
  the tremolo and the fade, plus the loops' additions, clamped to 0-31; the balance from
  `SoundBalances` by the channel's pan. **Pitch** (`SoundSetFrequency`): the PSG period from
  `SoundPeriods` by note, less the fine part's share of the step to the next note; noise (waveform $FF)
  as the note less one.
- **Pause** (`SoundCheckPause`, bit 0 of zPaused): the PSG silenced, ADPCM stopped and effect $53
  played; only channels 6 and 7 run. **Fade** (`$FE`): one more step of attenuation every 16 frames on
  channels 0-5; after 19 steps they are silenced.

Used, measured with `ref/psgref` over every effect and music: 34 of the waveforms (32 samples of 5 bits
each, from $BD11); noise at all 32 rates; in 3,483 frames two noise channels at two different rates at
once; 2,690 of 42,804 sounding tone frames above 4 kHz (periods under 28), 11 at 18.6 kHz and up.

### CD audio

`CdPlayOnce` / `CdPlayRepeat` / `CdPlayAgain` (`src/rondo/system/disc_load.c`) play a game track:
`CdTrackTable` ($7250 in the kernel, six bytes) gives its start and end in BCD minutes, seconds and frames,
played once (mode $42) or repeating from the start (mode $41), and always followed by `cd_fade(0)`.
`CdSearchTrack` seeks ahead. The twenty game tracks are the disc's twenty audio tracks (track 1, 3-21),
each whole (the table, read from the disc, ends each a few sectors before the next). Where they play:
`StageTrack` ($7115, by stage: 7, 0, 1, 0, 2, 4, 5, 6, 8, $F, $B, $11, none, 0, $C, 0, $10),
`StageTrackSecret` ($7126), and the scene scripts' CdPlay command (`scene_engine.c`, `attract.c`).
`cd_fade` (bit 3 on; bit 2 2.5 s else 6.0 s; bit 1 the ADPCM's, else the CD's): the CD unit's fader takes
the volume linearly to 0 (mednafen `pcecd.cpp`). `FadeAndStopSound` fades the CD and stops the sound;
`cd_pause` stops it.

### ADPCM voices

Two kinds:
- **In-game voices**: sound commands $62 up (`SoundStartVoice`). `StageLoad` loads, for each stage and
  character, a 64 KB ADPCM image (`AdpcmLoad`, `StageAdpcm` + zCharacter, `AdpcmRecords`: 54 images of 32
  sectors), and a voice is a span of it: `SoundVoicesFirst` (commands $62-$E9) or `SoundVoicesSecond`
  ($72-$93 on stages $0C up), six bytes each: priority, address, length, rate. A voice of lower priority
  than the one playing is dropped; otherwise it is played, or kept waiting while the unit is busy; the
  second character's start 10 bytes earlier. These play **while the stage's CD track plays**: the same
  `StageLoad` loads the image and seeks the track, and the stages' objects send the voice commands.
- **Cutscene voice lines**: `AdpcmPlayFromDisc` (the scene scripts' PlayAdpcm command), streamed from the
  disc by the BIOS's `ad_cplay` at rate $0E (16,043.75 Hz): 7 records (`AdpcmStreamRecords`, $720D), 37 to
  82 s each. While the drive streams ADPCM it plays no CD audio, so a voice line and a CD track are never
  heard together. No scene polls the ADPCM's status afterwards: a line is started at a script step and
  runs on its own while the script runs by frames.

## 2. The native SPC700 driver

`tools/snes/sound/spc/driver.asm` (asar 1.91, `arch spc700`; asar because ca65 2.18 has no SPC700).

- **The same driver.** Every routine of the original that decides what sounds is here, in the same order,
  with the same values: the channel fields (93 arrays of 8 at $0200), the command handlers (a table of 30),
  the envelope, slides, vibrato, tremolo, modulation, glides (the divide with the original's borrow
  quirk), loops, repeats, priorities, the $60 hold, the pause and the fade. Where the 6502 code multiplies
  by shift and add, the SPC700's MUL gives the same product. Quirks are kept: the release that counts on
  without end, the glide lookahead whose place is not saved, an index that reads past a table, a tempo
  phase of 0 that would hang the glide's shift loop as it hangs the original.
- **The voices.** Where the original sets a PSG channel's volume, balance, frequency, noise or waveform,
  the driver sets that voice's parameters (`vCtl`, `vBal`, `vFreq`, `vNoise`, `vWave`, `vMain`), as the
  values the routine computes. After each command and each tick, `OutUpdate` sets S-DSP voices 0-5:
  - a waveform is a BRR loop, in one of four forms (32, 16, 8 or 4 samples a cycle, each holding the
    harmonics below its own Nyquist) chosen so its sample rate stays within the S-DSP's 32 kHz and nothing
    aliases (`PITCHTAB`, by the 12-bit period: the form and the pitch, P = S x 14318.18 / period); a tone
    the S-DSP cannot carry (16 kHz and up: periods 6 and under) is silent;
  - noise (voices 4 and 5, waveform $FF) is a BRR sample of the PSG's own noise, its 18-bit LFSR, played
    at the rate the noise frequency gives (`NOISEP`), so the two noise channels have their own rates;
  - GAIN carries the channel volume's attenuation and VOL each side's balance and main volume, in the
    PSG's 1.5 dB steps (balance and main through the PSG's nibble scale); 31 steps or more is silence;
  - a voice is keyed on when a waveform was loaded (the PSG's waveform reset) or it changes between
    waveform and noise; a change of form takes effect at the loop, with no restart.
- **Timing.** One tick for each `SoundFrameTick` the game makes (the mailbox carries them), so the sound
  keeps the game's frames as the original keeps its frame interrupt.

SPC RAM: $00-$22 direct page, $0200-$05D7 the channels and voices, $0600-$16A0 code (limit $1DFF), $1E00
the output tables, $2000 the sample directory, $2400-$43FF `PITCHTAB`, $4400 the waveforms (1.5 KB),
$87AC-$B913 and $BD10 the game's tables and sequences **at the driver block's own addresses**, so every
address in them (jumps, calls, the music lists, the effect pointers) is used as it stands, and $BD20-$FC1F
the noise sample. Free: $4A00-$87AB (15.8 KB) and $B914-$BD0F.

Talking to the S-CPU: port 0 a count, port 1 a command, port 2 flags (bit 7 a tick, bit 0 the pause bit).
A command runs at once and is answered (port 0 the count, port 1: 0 taken, 1 an ADPCM voice for the voice
side, 2 held by music $60); a tick is answered at once and then run. Port 3 $A5 once running.

## 3. The request path: SA-1 to S-CPU to SPC700 and MSU-1

Only the S-CPU reaches the SPC700's ports and the MSU-1's registers. The game, on the SA-1, posts
requests to a mailbox; the S-CPU drains it once a frame.

### The mailbox (`tools/snes/sound/scpu/mailbox.inc`)

64 bytes at `SND_MBOX`, default $00:37C0 (the last 64 bytes of I-RAM, on both buses); the runtime's owner
places it. A ring of 16 two-byte entries (kind, value) at +$10; the SA-1 writes at `MbHead` (+0) and moves
it on, the S-CPU reads from `MbTail` (+1); each writes only its own index; full, the SA-1 waits. One ring
for everything keeps the game's order (a command, a tick, a CD play).

| Kind | The game's call | Value |
|---|---|---|
| $00 `MB_SOUND` | `SoundCommand` (and `SoundStopAll` as $FF) | the command |
| $01 `MB_TICK` | `SoundFrameTick` | bit 0 of zPaused |
| $02 `MB_CDONCE` | `CdPlayOnce` | the game's track |
| $03 `MB_CDREPEAT` | `CdPlayRepeat`, `CdPlayAgain` (zCdTrack) | the game's track |
| $04 `MB_CDSEEK` | `CdSearchTrack` | the game's track |
| $05 `MB_CDFADE` | `cd_fade` | its argument |
| $06 `MB_CDSTOP` | `cd_pause` | - |
| $10 `MB_VOICE` | an in-game voice | reserved: pending the ruling |
| $11 `MB_STREAM` | `AdpcmPlayFromDisc` | the record (0-6) |
| $12 `MB_VOICESTOP` | `ad_stop` | - |
| $13 `MB_STREAMSEEK` | (none: the scene engine's port, at the scene's load) | the record |

Back from the S-CPU: `MbStatus` (+2: MSU-1 there, audio playing, driver running, fading), `MbVoice` (+3:
the last voice command the driver passed on), `MbDataOwner` (+4), `MbCdTrack` (+5), `MbAudioFrames` (+6,
16-bit: frames since the MSU-1's track started).

For the SA-1 side's hooks: the native `SoundCommand`, `SoundFrameTick` and `SoundStopAll` post an entry
and return. What they return to the game must be what the C's wrappers return where a caller reads it
(`sound_command_exit_shim`: A the MPR4 bank restored, X and Y kept, N and Z from A; C and V as the
driver's path left them). A and X/Y are fixed by the wrapper; C and V come from inside the driver and are
not known on the SA-1. A static look over the 296 `jsr SoundCommand` sites found branches on C after
them, but on paths that pass a label or another call first; this is not settled and is the SA-1 side's
to check site by site. The CD calls' returns are the BIOS's (`play_track_exit_shim` etc.). The voice
side's state (`SoundVoiceFlags`, `SoundVoicePriority`) is the voice ruling's.

### The S-CPU side (`tools/snes/sound/scpu/sound.s`)

`SpcUpload` (the IPL; the image is 40,834 bytes, about 1.9 s on bsnes), `SoundInit`, and `SoundService`
once a frame: sound commands and ticks to the driver, CD requests to the MSU-1 (track = game track + 1,
volume 128, repeat for mode $41; seek opens the track so its play starts at once), the fade stepped each
frame (linear to 0 over 360 or 150 frames, as the CD unit's fader), voice lines on tracks 100 + record.

## 4. Build-time conversions (`tools/snes/sound/`)

All from the disc (`build/rondo/disc/track02.bin` from `tools/rondo/disc.py`, and the Redump .bin files for
the audio), all into `build/snes/sound/`; nothing of the game is in the repository.

- `sounddata.py`: SPC RAM (`spc.img`, `spc.json`). It walks every sequence the effects and the music reach
  (8,062 bytes), keeps those and the driver's tables at their own addresses, makes each used waveform's
  four forms as BRR (worst error 0.7-2.1 of the PSG's 31 steps, the BRR's 4 bits against the waveform's
  5), the noise sample (28,672 samples of the LFSR, exact as BRR: nibble 7 at shift 10), `PITCHTAB`,
  `NOISEP` and the volume tables.
- `msu.py`: the twenty game tracks to `rondo-N.pcm` (N = track + 1): "MSU1", loop point 0, then the
  disc's audio sectors for the track's span, byte for byte (Red Book is the MSU-1's format).
- `adpcm.py streams`: the seven voice lines to `rondo-(100+N).pcm`: the MSM5205's decoding (high nibble
  first, 12 bits from $800, the DAC's 10 bits), resampled to 44.1 kHz by a windowed sinc (a 1 kHz test
  tone comes through within 0.05%). `adpcm.py voices` measures the in-game voices.
- `ref/psgref.c`: the decompilation's own `sound_driver.c` and `sound_calls.c`, linked on the host with a
  memory and a PSG register log, to give the original's voice parameters frame by frame: the check's
  reference, not part of the port.

## 5. MSU-1 files

Beside the ROM, its name the ROM's: `rondo.msu` (the data file) and `rondo-N.pcm`.

| Tracks | What |
|---|---|
| 1-20 | the game's CD tracks 0-19 (`CdTrackTable`), looping at 0 when played repeating |
| 100-106 | the cutscene voice lines (`AdpcmStreamRecords` 0-6), played once |
| (pending) | the in-game voices, if the ruling puts them on the MSU-1 |

`rondo.msu`'s contents are the video side's (the scenes' pictures, streamed through the data port); the
sound uses none of it. An MSU-1 needs the file to be enabled (bsnes, sd2snes), so the build writes an empty
one when there is none.

### Cutscene voices

A scene's voice line: when the scene loads, the scene engine's port posts `MB_STREAMSEEK` with the line's
record (known from the scene's script at build time), and the S-CPU opens track 100 + record (the MSU-1's
audio busy flag, then idle). At the script step with PlayAdpcm, the port posts `MB_STREAM`; the S-CPU
starts the track on that frame's service. The line then runs at its own rate while the scene runs by
frames, as on the PC Engine (where no scene waits on the ADPCM after starting it). `MbAudioFrames` counts
frames from the start for anything that wants to check the two against each other. It ends by itself (played
once), or on `MB_VOICESTOP` (ad_stop), or when a CD track is played (one MSU-1 audio stream, as the drive
plays one thing). `cd_fade` with bit 1 fades it.

### The data port and the audio together

The MSU-1's data port ($2000-$2003 written to seek, $2001 read) and its audio ($2004-$2007) are separate
in the chip: each has its own busy flag in $2000 (bit 7 data, bit 6 audio), and reading data does not
stop or move the audio. Both are S-CPU registers, so both sides' code runs on the S-CPU, one after the
other in its frame. Agreed use: the video side alone writes $2000-$2003 and reads $2001, and waits on bit
7 after its seeks; the sound side alone writes $2004-$2007 and waits on bit 6 after a track select;
either may read $2000. `MbDataOwner` says who streams (1 video). Open question for hardware: the FXPak
streams both from its SD card, and heavy data reads during audio are not measured.

## 6. Levels

The PC Engine's mix, from Beetle PCE (mednafen, the project's reference emulator): a PSG channel at full
volume swings +-3,587 (the PSG at 0.678 with CD), CD audio at 0.5 of full scale, ADPCM at 0.42735 x its
12-bit sample. On the SNES: the MSU-1 at volume 128 (0.502) for CD tracks and voice lines, the voice lines'
samples scaled to keep the ADPCM's level against the CD's; the waveforms at +-7,168 for the PSG's +-31,
GAIN 127, VOL 85, MVOL 97, which gives a full PSG channel +-3,579 out of the S-DSP, with headroom for six.

## 7. What has been shown (bsnes, `tools/snes/sound/test/`)

The test cart (`test/main.s`, plain LoROM, no SA-1) uploads the driver, posts a schedule to the mailbox
as the SA-1 would, and plays: CD track 7 (stage 1's) repeating from frame 10, effects $01 (a tone), $09
(noise), $1D (notes above 4 kHz), $3D (paired: noise and a tone), $17, music $5D (six channels), the
music's fade, the CD's 2.5 s fade, then voice line 3 opened ahead and played. `soundbox` runs it on the
patched bsnes core and records the S-DSP's own output, the core's mix, every S-DSP register write, the
driver's voices after each tick (on its write of `TickCount`) and the MSU-1's status each frame.

```
tools/snes/sound/build.sh
python3 tools/snes/sound/msu.py --ref <the disc> --base soundtest 7
python3 tools/snes/sound/adpcm.py streams --base soundtest 3
cp build/snes/sound/soundtest.sfc build/snes/sound/msu/
build/snes/sound/soundbox --core <bsnes_libretro.dylib> --rom build/snes/sound/msu/soundtest.sfc --frames 1900 --out DIR
python3 tools/snes/sound/check.py DIR
```

Results:
- **Voices against the original:** 1,786 ticks, every voice's on/volume, balance, period, noise, waveform
  and waveform loads, and the main volume, the same as `psgref` (the decompilation's C) gives for the
  same schedule: 0 differ.
- **The output law:** 23,616 S-DSP register values (SRCN, pitch, GAIN, VOL) checked: 0 differ.
- **The sound:** effect $01's tone measured at 698.95 Hz in the S-DSP's output, against the PSG's 699.13
  Hz for its period $0A0.
- **MSU-1:** status $32 (playing, repeating) from the CD request; the mix carries track 7 (correlation
  0.94 with the .pcm, through the core's resampler and the S-DSP's sound on top; gain 0.5008 for volume
  128/255 = 0.5020); the 2.5 s fade falls linearly (0.50, 0.43, 0.38, 0.33, 0.28 of the track at 0.25 s
  steps). The voice line: status $02 on the seek, $12 (playing once) on the play, correlation 0.9998 with
  its .pcm, gain 0.5022.
- Not shown yet: the pause, `SoundStopAll`, every effect and piece of music (the schedule has seven),
  the SPC700's time per tick, and anything on hardware.

## 8. Rulings needed

1. **In-game ADPCM voices with the CD track.** Jeff's direction puts the ADPCM voices on the MSU-1, but
   the MSU-1 has one audio stream, and the in-game voices play while the stage's CD track plays (evidence:
   `StageLoad` loads the stage's ADPCM image and seeks its track; the stages' objects send voice commands
   $62 up during play). Putting a voice on the MSU-1 would stop the music. Measured: 170 voice entries,
   807,210 ADPCM bytes in all (1.6 M samples; 908 KB as BRR); a stage's image is 64 KB of ADPCM (73,728
   bytes as BRR, more than the 15.8 KB of SPC RAM free). Ways that keep both, for the ruling, none built:
   (a) the voices as BRR streamed into the SPC700 by the S-CPU while they play (about 9 KB/s at 16 kHz),
   mixed by the S-DSP with the PSG voices on voices 6-7; (b) the same with the BRR read from the MSU-1's
   data port, which the video side also uses; (c) MSU-1 voices that interrupt the stage music (not the
   same sound). The cutscene voice lines are not affected (the drive never plays CD audio with them) and
   are done on the MSU-1.
2. **Noise as a BRR sample, not the S-DSP's noise.** PLAN.md section 3 planned the PSG's noise "by the
   DSP's noise". The S-DSP has one noise clock for all voices; the game plays two noise channels at two
   rates at once in 3,483 frames. The driver plays the PSG's own LFSR as a BRR sample on each voice
   instead, at each channel's rate. The loop is 28,672 shifts (the PSG's repeats after 262,143), so at the
   fastest rates it repeats every 0.26-0.51 s. Please confirm.
3. **The original's timing artifacts.** On the PC Engine a `SoundCommand` is dropped when the frame
   interrupt's own sound call is going in, and a frame's tick is skipped while a command is going in
   (`zSoundBusy`). Natively commands and ticks are queued in order and none is dropped or skipped.
4. **The driver's RAM.** Its work RAM leaves the game's RAM ($2050-$205D, $22D0-$25FF) for SPC RAM.
   Nothing outside the driver reads it (section 1); if game RAM must still hold it byte for byte, the
   SA-1 side would have to keep a copy the sound never uses.
5. **Choices made on evidence, to confirm.** Levels from mednafen's mix (section 6). Tones the S-DSP's
   32 kHz output cannot carry (16 kHz and up, 11 of 42,804 tone frames) are silent, and the band-limited
   forms drop harmonics above 16 kHz. No pre-emphasis against the S-DSP's interpolation: tried in the
   converter, it doubled the BRR error of the full forms (worst 8.5 steps against 1.1), so it is off.

## Handover

Done: the SPC700 driver (all the original's commands, the pause and fade), its RAM image, the S-CPU's
upload, mailbox and MSU-1 service, the CD track and voice line converters, the test cart, `soundbox` and
`check.py`. Commits on `snes-port`: the driver and test cart, then the voice lines.

Next:
- The SA-1 runtime's owner: place `SND_MBOX`; hook `SoundCommand`, `SoundFrameTick`, `SoundStopAll`,
  `CdPlayOnce`/`Repeat`/`Again`, `CdSearchTrack`, `cd_fade`, `cd_pause`, `AdpcmPlayFromDisc`, `ad_stop`
  to post entries; call `SpcUpload` at boot and `SoundService` once a frame on the S-CPU; check the
  callers that read C or V after `SoundCommand` (section 3).
- The video side: post `MB_STREAMSEEK` at a scene's load; keep to the data port's half of the MSU-1.
- After the ruling on in-game voices: the voice side (`SoundStartVoice`'s priority and waiting, on the
  S-CPU), and its converter.
- More checks: every effect and piece of music through `check.py` (extend the schedule), the pause,
  `SoundStopAll`, the SPC700's time per tick; a faster upload than the IPL (1.9 s).
