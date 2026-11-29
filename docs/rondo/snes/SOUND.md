# Rondo of Blood on the SNES: sound

Status, 2026-11-28. The native SPC700 driver plays the game's sound effects and PSG music on bsnes, the
MSU-1 plays the game's CD tracks and its cutscene voice lines, and the in-game ADPCM voices play as BRR
streamed into the SPC700 over the MSU-1's music (Jeff's ruling). Checked on bsnes (below, "What has been
shown"): over 2,033 ticks of a test schedule, every voice's parameters are the same as the decompilation's
own driver gives, tick for tick, and every S-DSP register the output stage writes is what the output law
says; an in-game voice plays its whole clip on voice 6 while the CD track goes on under it at its volume.

The architecture (Jeff's direction): a true native port, nothing imitating the PC Engine. The game's
sound effects and PSG music on a native SPC700 driver; the Red Book CD audio and the cutscene voice lines
on the MSU-1; the in-game ADPCM voices as BRR the S-CPU streams into the SPC700, mixed by the S-DSP over
the MSU-1's music (ruled 2026-11-28); game state behaviour-exact to the C; data transformed at build time
from the disc's bytes.

How this meets it: the SPC700 driver is the game's sound driver written routine for routine in SPC700
code from `src/rondo/audio/sound_driver.c`, and its output is set on the S-DSP's own voices (BRR samples,
pitch, GAIN, VOL). There is no PSG register file, no PSG write protocol and no CD or ADPCM unit model.
The CD tracks and voice lines are PCM made at build time from the disc's sectors; the in-game voices are
BRR made at build time from the disc's ADPCM images, and `SoundStartVoice`'s priorities run on the S-CPU
against the native voice's own state.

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
$4A00-$69A3 the voice ring, $87AC-$B913 and $BD10 the game's tables and sequences **at the driver block's
own addresses**, so every address in them (jumps, calls, the music lists, the effect pointers) is used as
it stands, and $BD20-$FC1F the noise sample. Free: $69A4-$87AB (7.7 KB) and $B914-$BD0F.

Talking to the S-CPU: port 0 a count (1-127), port 1 a command, port 2 flags (bit 7 a tick, bit 0 the
pause bit). A command runs at once and is answered (port 0 the count, port 1: 0 taken, 1 an ADPCM voice
for the S-CPU's voice side, 2 held by music $60); a tick is answered at once and then run. Port 3 $A5 once
running. The voice's stream: port 0 with bit 7 set carries three stream bytes in ports 1-3; port 2 $40
starts a voice (ports 1 and 3 its pitch), $10 keys it on, $08 ends its stream, $04 stops it.

**The in-game voice** plays on S-DSP voice 6 (0-5 are the PSG's) from a ring of 900 BRR blocks at
$4A00-$69A3 (8,100 bytes; sample $FE starts and loops there). The ring's last block has the loop flag, so
the voice goes round it; `RingPut` clears the flags of every header the stream brings and sets them on
that last block; the stream's end sets the end flag, without loop, on its last block, and the voice stops
there. VOL 127, GAIN 127; the PSG's main volume does not touch it, as it does not touch the ADPCM.

## 3. The request path: SA-1 to S-CPU to SPC700 and MSU-1

Only the S-CPU reaches the SPC700's ports and the MSU-1's registers. The game, on the SA-1, posts
requests to a mailbox; the S-CPU drains it once a frame.

### The mailbox (`tools/snes/sound/scpu/mailbox.inc`)

192 bytes at `SND_MBOX`, default $00:3700 (I-RAM, on both buses), and the SA-1's sound model
(`sa1/soundcall.s`) after it at $00:37C0; the runtime's owner places them. A ring of 64 two-byte entries
(kind, value) at +$40 (a frame's burst of commands fits: the random checks send up to 18 in a frame); the SA-1 writes at `MbHead` (+0) and moves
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
| $10 `MB_VOICE` | `AdpcmLoad` (every call, "already there" too) | the image, + $40 on stages $0C up (zStage & $7F), + $80 for zCharacter bit 0 |
| $11 `MB_STREAM` | `AdpcmPlayFromDisc` | the record (0-6) |
| $12 `MB_VOICESTOP` | `ad_stop` | - |
| $13 `MB_STREAMSEEK` | (none: the scene engine's port, at the scene's load) | the record |

The in-game voices themselves are `MB_SOUND` commands $62 up: the driver applies its own checks (the
music-$60 hold, `SoundCommandIn`) and passes the command back, and the S-CPU plays it.

Back from the S-CPU: `MbStatus` (+2: MSU-1 there, audio playing, driver running, fading), `MbVoice` (+3:
the last voice command the driver passed on), `MbDataOwner` (+4), `MbCdTrack` (+5), `MbAudioFrames` (+6,
16-bit: frames since the MSU-1's track started), `MbVoiceMiss` (+8: the last voice command with no clip
for the image loaded).

For the SA-1 side's hooks: the native `SoundCommand`, `SoundFrameTick` and `SoundStopAll` post an entry
and return. What they return to the game must be what the C's wrappers return where a caller reads it
(`sound_command_exit_shim`: A the MPR4 bank restored, X and Y kept, N and Z from A; C and V as the
driver's path left them). A and X/Y are fixed by the wrapper; C and V come from inside the driver and are
not known on the SA-1. `tools/snes/sound/flagreaders.py` follows every path on from the
game's 598 calls (through labels, both ways at branches, into callees and back, and out through returns
to callers four levels up): C as SoundCommand leaves it reaches 26 reading instructions from 32 call
sites, and V reaches 5 (all PHP) from 7 ("Rulings", 6). The CD calls' returns are the BIOS's (`play_track_exit_shim` etc.). The voice
side's state (`SoundVoiceFlags`, `SoundVoicePriority`, `SoundVoiceIndex`) lives on the S-CPU.

### The S-CPU side (`tools/snes/sound/scpu/sound.s`)

`SpcUpload` (the IPL; the image is 41,077 bytes, about 1.9 s on bsnes), `SoundInit`, `VoiceInit` (the
voices' file in ROM), and `SoundService` once a frame: sound commands and ticks to the driver, CD requests
to the MSU-1 (track = game track + 1, volume 128, repeat for mode $41; seek opens the track so its play
starts at once), the fade stepped each frame (linear to 0 over 360 or 150 frames, as the CD unit's fader),
voice lines on tracks 100 + record, and the in-game voice:
- `VoiceStart` is `SoundStartVoice` against the native voice: no priority when nothing plays or waits; the
  second set from $72 on stages $0C up; a voice of lower priority dropped unless the flags are not 0; the
  playing one stopped (`ad_stop`) and the new one played. "Playing" (`ad_stat`) is the clip's frames still
  to play. `VoiceTick` at each tick: while paused, the voice stopped (`SoundCheckPause`, `SoundDriverTick`);
  a waiting voice played when free (natively a play never fails, so none waits).
- The clip: a start item with its pitch, a prefill of four frames' worth of BRR, the key-on, then each
  frame the bytes the S-DSP played that frame (8.8 a frame, from the clip's rate), and the end item when
  the clip runs out. At 16 kHz that is 150 bytes, 50 handshakes, a frame; the ring holds 0.9 s at 16 kHz
  against a lead of four frames, so the APU clock's drift (32,040 against 32,000 Hz) does not matter.

### C and V after SoundCommand (the derivation)

Game code reads the C and V `SoundCommand` returns (section 8, 6), so the native `SoundCommand` must return
the original's. From the decomp's C:

- `SoundCommand` (`sound_calls.c`) taken: `driver_entry_shim` sets C and V from `map_sound_banks`'s add,
  $0D + zRamBaseBank ($68 on the 3.0 card): C 0, V 0. Then `driver_command_exit_shim` (`sound_driver.c`)
  sets them by the path `SoundDriverCommand` took; a flag it does not set keeps the entry's 0. Not taken
  (zSoundBusy bit 7, a command going in when the frame interrupt sends one): C kept, V bit 6 of zSoundBusy
  (0); natively none is dropped (ruled), so this path does not occur.
- The paths, each flag worked out from the shim and the adds it reports:

| Path | C | V |
|---|---|---|
| $FF stop, $FC, held by music $60 | 1 | 0 |
| $FE fade, $FD | 1 | 0 |
| music ($55-$61) | 1 | the overflow of 0 + $B8 + carry: 0 |
| effect taken (single or paired) | 1 | bit 6 of zSoundChannelsOn before it (effect channel 6 on) |
| effect lower than what plays (`DRIVER_EFFECT_LOW`) | 0 | the overflow of (command x 3) >> 8 + $B7: 0 |
| voice dropped | 0 | the table address's add: 0 |
| voice played (or left waiting by the play) | 1 | `ad_play`'s exit: bit 6 of the CD unit's interrupt enables ($1802) before it |
| voice left waiting because the unit still plays after `ad_stop` | 1 | bit 6 of the ADPCM control as `ad_stop` read it |

- **The voice's V.** Bit 6 of $1802 is set by the BIOS only when it starts a CD transfer
  (`cd_irq.c`, `TSB IRQ_PLAY_BITS`) and cleared by the transfer-started interrupt (`OWED_DMA`) and by
  `BUS_ABORT_IRQS`; every load the game makes (`AdpcmLoad`, scene loads) waits until its transfer is
  done, so at a voice command from game code it is clear: V 0. The one way it is not is a voice sent
  while a cutscene's voice line streams from the disc (`ad_cplay`, a transfer every 32 sectors, its
  set and clear in the CD interrupt); the stages play voices from a loaded image, and no case of a voice
  command during a stream is known, but this has not been proven for every scene script. The "unit still plays after `ad_stop`" path is the
  ADPCM hardware's stop latency; natively `ad_stop` stops at once and the path does not occur.
- **What decides the path** is driver state: `SoundCommandIn`; zSoundChannelsOn bits 0, 6 and 7;
  `SoundChannelCommand` and `SoundChannelPriority` of channels 6 and 7; `SoundFading` and `SoundFadeStep`;
  `SoundPaused`; and for voices `SoundVoicePriority`, `SoundVoiceFlags`, whether ADPCM plays, and zStage.
  These change at commands, at each tick's pause (on pausing: effect $53, ADPCM stopped; on going on:
  channels 6 and 7 given back) and fade (channels 0-5 off after 19 steps of 16 ticks), and when a
  channel's sequence ends. A sequence's end comes a fixed number of ticks after its start: measured with
  the decomp's own driver (`ref/psgref`) for all 84 effects from a fresh driver, and again after each of
  the 82 that end, the same every time (0 differ); two loop for ever ($2B, $42). Effect channels count
  every tick, paused or not; music channel 0 only unpaused ticks, and only music $60's matters (115
  ticks), as only `SoundCommandIn` $60 holds commands. Whether ADPCM plays is the clip's frames.
- So the CPU side can work the path out without the SPC700. `flagmodel.py` is the model, and its tables
  are built from the disc and the driver's C (`soundcall.bin`, 14,999 bytes: the effects' priorities and
  durations, music $60's, the voices' priorities, each context's clip frames). Against the decomp's exit
  flags (`ref/psgref`, which now runs `sound_command_exit_shim` and gives the ADPCM unit the clips'
  frames) over 30 random schedules of 400 steps (effects, music, voices of stage 1's image, the controls,
  pause on and off, ticks) it gives the same C and V for all 3,078 commands.
- `sa1/soundcall.s` is the same model in 65816 for the SA-1: `SndCommand`, `SndFrameTick`, `SndStopAll`,
  `SndAdpcmLoad`, `SndModelInit`. It posts to the mailbox and returns C and V from the model; X, Y and A
  are kept (the original's A, and N and Z from it, are the MPR4 bank its wrapper restores, which is the
  runtime's to give). It reads zStage (`SND_ZSTAGE`) for the voices' set, as `SoundStartVoice` does. Run
  on bsnes (`test/flagtest.s`, the same code on the S-CPU) over 8 random schedules, 1,635 commands, its C
  and V are the decomp's for every one (`test/flagcheck.py`).
- Two driver bugs these checks found, both a branch after a store (a store sets no flags, on the SPC700
  and the 65816 alike): the SPC700 driver's `SoundCheckPause` ran its pausing half again on going on, and
  the model's tick did the same; both now test the bit itself. The main test schedule now pauses and goes
  on in the middle of an effect, and still matches the decomp tick for tick.
- Because the native call returns the original's C and V on every path, every reader of them is exact,
  followed to the end by the scanner or not: the 129 C and 576 V paths it could not finish need nothing
  more. What is left outside the model is the two hardware cases above, with the evidence that the game's
  in-game voices do not meet them.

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
- `voices.py` (with `brrenc.c`): the in-game voices as BRR (`voices.bin`), for every voice the game can
  play with each image. Which those are comes from the code. The decomp's code map
  (`tools/rondo/codemap.py`) follows every memory the game builds and knows A where the code calls
  `SoundCommand`. Traced back along each call's routine, the sound at every call in the stages is one of
  (census of the stage memories' call sites): an immediate (3,607); the routine's own entry A, a routine
  that passes its caller's sound on such as `SoundIfOnFirstScreen` or `StageStartSound` (250, and 50 more
  by a PLA of the A it pushed on entry): the A at that routine's own calls, followed on up; a byte of one
  of ten sound tables (185), read over its entries (two for RichterKind18Sounds, MariaCrash1Sounds,
  ContinueVoices, StageSelectVoices and CollectHearts' table, four for StartAtCountWithSound0CAC's, and up
  to the next byte of code for MariaCrashSounds, StrikeSoundsByStep13FB, SegmentDies051B, PickNextAction's
  and StartSoundedPiece's records); zFadeSound (50): every value the memory stores there (and the
  unknown store, `StageStartSound`'s, is the sound that routine sends itself); and three sites where a
  call comes between, none of them a voice (constants $5B and $60, and an overlay's routine at the same
  address). The menus' scene script sends one more, voice $7B (`ScriptSound` in the attract script at
  $8F98, walked command by command); the code the game never loads (the code map's "unloaded" programs)
  is left out. A stage's memory goes with its image (`StageAdpcm`/`StageAdpcmSecret` + character, the
  second set on stages $0C up); the boss's image ($22 + character) goes with the memory of the one stage
  whose code raises the boss event (`ClearUnlessScriptFive12DB`, stage $0C) with the boss scene ($5E)
  loaded over it, as `ModeStage` loads them (13 voices for Richter, 18 for Maria, against every stage's
  before); the menus' ($24) with the menus' memories. Each (image, set, character, command) gives the span
  `SoundStartVoice` plays (the second character's +$3FF6), decoded from the MSM5205's start and encoded as
  BRR at the clip's own rate (no resampling; the S-DSP's pitch gives it), the same clips shared. All of
  them: 50 contexts, 268 clips, 1,602,391 bytes (`voices.json` lists each context's commands). The test
  cart's (image $0A, Richter, first set): 93,570 bytes.
- `flagreaders.py`: the C and V readers after `SoundCommand` (section 3).
- `ref/psgref.c`: the decompilation's own `sound_driver.c` and `sound_calls.c`, linked on the host with a
  memory and a PSG register log, to give the original's voice parameters frame by frame: the check's
  reference, not part of the port.

## 5. MSU-1 files

Beside the ROM, its name the ROM's: `rondo.msu` (the data file) and `rondo-N.pcm`.

| Tracks | What |
|---|---|
| 1-20 | the game's CD tracks 0-19 (`CdTrackTable`), looping at 0 when played repeating |
| 100-106 | the cutscene voice lines (`AdpcmStreamRecords` 0-6), played once |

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
samples scaled to keep the ADPCM's level against the CD's; the in-game voices' BRR at 9.20 x the 12-bit
sample on voice 6 (VOL and GAIN 127 under MVOL 97), the same level against the MSU-1's CD; the waveforms at +-7,168 for the PSG's +-31,
GAIN 127, VOL 85, MVOL 97, which gives a full PSG channel +-3,579 out of the S-DSP, with headroom for six.

## 7. What has been shown (bsnes, `tools/snes/sound/test/`)

The test cart (`test/main.s`, plain LoROM, 256 KB, no SA-1) uploads the driver, posts a schedule to the
mailbox as the SA-1 would, and plays: CD track 7 (stage 1's) repeating from frame 10; stage 1's ADPCM image
for Richter ($10 entry $0A) at 12; effects $01 (a tone), $09 (noise), $1D (notes above 4 kHz), $3D
(paired: noise and a tone); the in-game voice $73 at 600 (5.8 s) over the CD track; $17, music $5D (six
channels), the music's fade, the CD's 2.5 s fade, then voice line 3 opened ahead and played. `soundbox`
runs it on the patched bsnes core and records the S-DSP's own output, the core's mix, every S-DSP register
write, the driver's voices after each tick (on its write of `TickCount`), each item the driver answers,
and the MSU-1's status each frame.

```
tools/snes/sound/build.sh
python3 tools/snes/sound/msu.py --ref <the disc> --base soundtest 7
python3 tools/snes/sound/adpcm.py streams --base soundtest 3
cp build/snes/sound/soundtest.sfc build/snes/sound/msu/
build/snes/sound/soundbox --core <bsnes_libretro.dylib> --rom build/snes/sound/msu/soundtest.sfc --frames 2150 --out DIR
python3 tools/snes/sound/check.py DIR
python3 tools/snes/sound/test/voicecheck.py DIR
```

Results:
- **Voices against the original:** 2,033 ticks, every voice's on/volume, balance, period, noise, waveform
  and waveform loads, and the main volume, the same as `psgref` (the decompilation's C) gives for the
  same schedule: 0 differ.
- **The output law:** 25,098 S-DSP register values (SRCN, pitch, GAIN, VOL) checked: 0 differ.
- **The sound:** effect $01's tone measured at 698.95 Hz in the S-DSP's output, against the PSG's 699.13
  Hz for its period $0A0.
- **MSU-1:** status $32 (playing, repeating) from the CD request; the mix carries track 7 (correlation
  0.998 with the .pcm in a stretch with no S-DSP sound); the 2.5 s fade falls linearly. The voice line:
  status $02 on the seek, $12 (playing once) on the play, correlation 0.9998 with its .pcm, gain 0.5022.
- **The in-game voice:** $73's BRR is 28.2 dB above its error against the ADPCM it came from (the BRR's
  4 bits); on voice 6, keyed on at 11.948 s, the S-DSP's output against that BRR at its pitch correlates
  0.992-1.000 in every half second to the clip's end (gain 0.955-0.997: the interpolation's treble loss),
  so the stream never ran dry; after its end the S-DSP is silent until the next effect.
- **The CD under it:** the MSU-1's status stays $32 throughout; the mix, fitted as a x the CD track + b x
  the S-DSP's output over four one-second stretches of the voice, gives a = 0.5035-0.5072 (the CD at its
  volume, 0.502) and b = 0.989-0.999, with 6.5-15.8% of the mix left over (the core's resampler): the
  music goes on under the voice.
- A bug the first voice run showed, and its cause: the driver read the count's wrap from 127 to 1 as
  stream data (`MOV dp,A` sets no flags on the SPC700, so `BMI` saw the compare's N); it now tests the
  count itself.
- **The pause:** the schedule pauses at frame 1000, in the middle of effect $17, and goes on at 1030; the
  driver's voices still match the decomp's tick for tick (it found the `SoundCheckPause` bug, section 3).
- **C and V:** `test/flagtest.s` runs `sa1/soundcall.s` with random schedules (`test/flagcheck.py`: up to
  18 commands a frame, effects, music, controls, stage 1's voices, pause on and off): 8 schedules, 1,635
  commands, every C and V the decomp's. `flagmodel.py check` (the model in Python against the decomp):
  30 schedules, 3,070 commands, 0 differ.
- Not shown yet: `SoundStopAll`, every effect and piece of music (the schedule has eight), a voice cut off
  by a higher one, the SPC700's time per tick, and anything on hardware.

## 8. Rulings

Ruled (2026-11-28): the in-game voices as BRR streamed into the SPC700 by the S-CPU, over the MSU-1's
music; the noise as a BRR sample of the PSG's own generator; no dropped commands or skipped ticks
natively; the driver's memory in SPC RAM; the levels, the silent tones above 16 kHz and no pre-emphasis.
The record of each:

1. **In-game voices.** The MSU-1 has one audio stream and the in-game voices play while the stage's CD
   track plays (`StageLoad` loads the stage's ADPCM image and seeks its track; the stages' objects send
   voice commands $62 up during play), so they are BRR on S-DSP voice 6 (sections 2-4). The cutscene
   voice lines stay on the MSU-1 (the drive never plays CD audio with them).
2. **Noise as a BRR sample.** PLAN.md section 3 planned the PSG's noise by the DSP's noise; the S-DSP has
   one noise clock and the game plays two noise channels at two rates at once in 3,483 frames. The loop
   is 28,672 shifts (the PSG's repeats after 262,143): at the fastest rates it repeats every 0.26-0.51 s.
3. **The original's timing artifacts.** On the PC Engine a `SoundCommand` is dropped when the frame
   interrupt's own sound call is going in, and a frame's tick is skipped while a command is going in
   (`zSoundBusy`). Natively commands and ticks are queued in order and none is dropped or skipped.
4. **The driver's RAM** leaves the game's RAM ($2050-$205D, $22D0-$25FF) for SPC RAM; nothing outside
   the driver reads it.
5. Levels from mednafen's mix (section 6); tones of 16 kHz and up silent (11 of 42,804 tone frames); no
   pre-emphasis (it doubled the BRR error of the full forms: worst 8.5 steps against 1.1).

Ruled since (2026-11-29), and done:

6. **C and V after `SoundCommand`** (ruled: exact wherever game code reads them). Done: section 3, "C
   and V after SoundCommand". The scanner (`flagreaders.py`) found C read by 26 instructions from 32
   call sites and V by 5 PHPs from 7, and could not finish 129 C and 576 V paths; the native call
   (`sa1/soundcall.s`) now returns the original's C and V on every path, so all of them, followed or not,
   are exact, outside the two hardware cases that section names.
7. **Table-fed voices** (ruled: complete them). Done: section 4, `voices.py`. Every source of the sound at
   every call is resolved; nothing is left to `MbVoiceMiss` but a voice sent with an image whose context
   has no clip for it, which the code does not do.
8. **ROM for the voices** (ruled: restrict the boss context). Done: 1,602,391 bytes for every context,
   against 2,346,336; the boss context is the boss scene's own.

Ruled 2026-11-29 under the native rule (CLAUDE.md), replacing the PSG layer of section 2 and ruling 2:

9. **The driver: hand-port the game's driver.** The game's own sound driver (`src/rondo/audio/sound_driver.c`,
   `asm/rondo/audio/sound_driver.s`) is hand-ported to the SPC700, its sequence and envelope behaviour exact,
   writing the S-DSP directly: no PSG channel parameters (period, control, balance, 5-bit wave) kept and mapped each
   tick, no PSG layer. The music data, the pitch tables and the waveform instruments are converted at build time
   into the driver's SNES form (S-DSP pitches, BRR instruments).
10. **Noise: a recorded sample.** The original's noise as a build-time looping BRR sample (as built: the PSG
    generator's output recorded, 16,128 bytes), played as an instrument, not a generator run at run time.

## Handover

Done: the SPC700 driver (all the original's commands, the pause and fade, the in-game voice's stream on
voice 6), its RAM image, the S-CPU's upload, mailbox, MSU-1 service and voice side, the SA-1's native sound
calls with the original's C and V (`sa1/soundcall.s`, `flagmodel.py`), the converters for the CD tracks,
voice lines and in-game voices (every voice the code can play), the test carts (`test/main.s`,
`test/flagtest.s`), `soundbox`, `check.py`, `voicecheck.py`, `flagcheck.py` and `flagreaders.py`. Commits on
`snes-port`: the driver and test cart, the voice lines, this design, the in-game voices, their design,
then the C and V model, the complete voices and the pause fix.

Hooked into the native cart (2026-11-29; PLAN.md 5.1.5, item 3): `native/snd.s` (the SA-1's calls, the mailbox at
BW-RAM $40:0700, the model at $40:07C0, zStage in the zero page, A after SoundCommand the call site's MPR4 from
native.py), `native/sndscpu.s` (this file's S-CPU side with VOX_MSU: the voices' file in the MSU-1's data file, read
through $2001), the SPC image in ROM. Checked against psgref with the game's own stream over 3,000 frames: 0 differ.

Next (as it was before the hookup):
- The SA-1 runtime's owner: place `SND_MBOX` (192 bytes) and `SND_MODEL` (64), and say where zStage is
  (`SND_ZSTAGE`); call `SndModelInit` at boot, and make the game's `SoundCommand`, `SoundFrameTick`,
  `SoundStopAll` and `AdpcmLoad` (every call, with the $10 value) the native `SndCommand`, `SndFrameTick`,
  `SndStopAll`, `SndAdpcmLoad`, and the CD and ADPCM calls post their entries; link `soundcall.bin`
  (`SndTables`, in one bank). Give A, N and Z after `SndCommand` as the original's wrapper leaves them (the
  MPR4 bank of the call site). On the S-CPU: `SpcUpload`, `SoundInit`, `VoiceInit` at boot (the voices'
  file at a bank's start) and `SoundService` once a frame, outside vertical blank.
- The video side: post `MB_STREAMSEEK` at a scene's load; keep to the data port's half of the MSU-1.
- More checks: every effect and piece of music through `check.py`, `SoundStopAll`, a voice cut off by a
  higher one, the SPC700's time per tick with a voice streaming; a faster upload than the IPL.
