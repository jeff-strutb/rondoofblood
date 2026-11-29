# Rondo of Blood on the SNES: sound

Status, 2026-11-29. The game's own sound driver, hand-ported to the SPC700 and writing the S-DSP directly
(ruling 9: no PSG layer), plays the game's sound effects and music on bsnes; the MSU-1 plays the game's CD
tracks and its cutscene voice lines, and the in-game ADPCM voices play as BRR streamed into the SPC700 over
the MSU-1's music (Jeff's ruling). Checked on bsnes (section 7): over the native cart's 3,000-frame stage 0
run (2,924 ticks) and the test cart's schedule (2,046 ticks), the driver's whole state after every tick (all
93 channel fields of 8 channels, its globals) is the decompilation's driver's, and every S-DSP value is the
build-time conversion of the original's own state: 0 differ; an in-game voice plays its whole clip on voice 6
while the CD track goes on under it at its volume.

The architecture (Jeff's direction): a true native port, nothing imitating the PC Engine. The game's
sound effects and PSG music on a native SPC700 driver; the Red Book CD audio and the cutscene voice lines
on the MSU-1; the in-game ADPCM voices as BRR the S-CPU streams into the SPC700, mixed by the S-DSP over
the MSU-1's music (ruled 2026-11-28); game state behaviour-exact to the C; data transformed at build time
from the disc's bytes.

How this meets it: the SPC700 driver is the game's sound driver written routine for routine in SPC700
code from `src/rondo/audio/sound_driver.c`, and where the original writes its chip it writes the S-DSP's own
voices (BRR instruments, S-DSP pitches, GAIN, VOL), from tables converted at build time, with its data at SNES
addresses. There is no PSG register file or parameter set, no PSG write protocol and no CD or ADPCM unit model.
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
- **The S-DSP, written where the original writes its chip** (ruling 9; section 9 has the design and its
  numbers). Each routine of the original that writes the PSG writes S-DSP voice 0-5 itself, at the same point,
  from tables converted at build time; nothing keeps the PSG's registers or values:
  - `SoundSetFrequency`: the pitch from `SPitch` by note plus the fine part's share of `SStep` (the original's own
    step, its low bytes' difference, converted to pitch), in the units of the BRR form the note plays in
    (`SForm`); SRCN the waveform's instrument (`WAVESRC`) in that form. A waveform has six forms: 128 and 64
    samples a cycle (each of its 32 samples held 4 or 2 times, for the low notes, where the pitch register
    needs the long loop for its precision) and 32, 16, 8 and 4 (each holding the harmonics below its own
    Nyquist); each note's form is the longest whose register stays within 4096 over the note's step, so
    nothing aliases. A note of 16 kHz and up plays the silent sample. A form's change takes effect at the
    loop, with no restart.
  - noise (waveform $FF, voices 4 and 5): the recorded noise sample (ruling 10) at `NOISEP`'s pitch for the
    noise frequency (the note less one), so the two noise channels keep their own rates; keyed on when the voice
    changes between tone and noise. On voices 0-3 the original's noise write changes nothing, natively too.
  - `SoundSetControl`: GAIN by the volume (`GAINTAB`, 1.5 dB a step); each side's VOL from `BALVOL` by the
    channel's pan (the balance converted: each side's VOL, and the volume at or below which that side is
    silent, as the original's total attenuation of 31 steps and more is silence).
  - `SoundLoadWave`: GAIN and VOL 0, the instrument the waveform's BRR, keyed on (its first sample, as the
    original's waveform reset).
  - the main volume (only ever $FF or 0): voices 0-5's VOL from the VOL each last set, or 0. MVOL is not used:
    voice 6, the in-game ADPCM voice, does not take the original's main volume.
  - The key-ons of a command or a tick go out in one KON write at its end.
- **The data at SNES addresses.** The game's sequences and the driver's tables are moved at build time
  (`sounddata.py`): the tables from $3600, the sequences from $38B0, every address in them relocated (349: the
  jumps and calls, the music lists, the effect entries and the sequence addresses they point at). The one
  sequence that follows the modulation table in the driver block goes first, right after the table, as the
  table's last word reads its first byte.
- **Timing.** One tick for each `SoundFrameTick` the game makes (the mailbox carries them), so the sound
  keeps the game's frames as the original keeps its frame interrupt.

SPC RAM: $00-$27 direct page, $0200-$04E7 the channels, $0580-$05BF the globals and the voices' S-DSP state,
$0600-$17A6 code (limit $17FF), $1800-$1BFF the tables (`SPitch`, `SStep`, `SForm`, `WAVESRC`, `GAINTAB`,
`NOISEP`, `BALVOL`), $1C00 the loader at boot, $1D00 the sample directory (0 the noise sample, 1 the voice ring,
2 silence, 3 on the waveforms' six forms), $2100-$257B the waveforms' BRR, $3600-$5924 the game's tables and
sequences, $5A00-$79A3 the voice ring, $7A00-$B8FF the noise sample. Free: $B900-$FFBF (18 KB) and smaller gaps.

Talking to the S-CPU: port 0 a count (1-127), port 1 a command, port 2 flags (bit 7 a tick, bit 0 the
pause bit). A command runs at once and is answered (port 0 the count, port 1: 0 taken, 1 an ADPCM voice
for the S-CPU's voice side, 2 held by music $60); a tick is answered at once and then run. Port 3 $A5 once
running. The voice's stream: port 0 with bit 7 set carries three stream bytes in ports 1-3; port 2 $40
starts a voice (ports 1 and 3 its pitch), $10 keys it on, $08 ends its stream, $04 stops it.

**The in-game voice** plays on S-DSP voice 6 (0-5 are the music's and the effects') from a ring of 900 BRR blocks
at $5A00-$79A3 (8,100 bytes; sample 1 starts and loops there). The ring's last block has the loop flag, so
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

| Kind | What the S-CPU is asked | Value | Posted by (SA-1, `native/snd.s`) |
|---|---|---|---|
| $00 `MB_SOUND` | a command to the SPC700's driver | the command | SoundCommand, SoundStopAll ($FF) |
| $01 `MB_TICK` | a tick of the driver | bit 0 of zPaused | SoundFrameTick |
| $02 `MB_MSU_PLAY` | an MSU-1 track played once, full volume | the MSU-1 track | CdPlayOnce |
| $03 `MB_MSU_LOOP` | an MSU-1 track played repeating | the MSU-1 track | CdPlayRepeat, CdPlayAgain |
| $04 `MB_MSU_OPEN` | a track opened ahead (its play starts at once) | the MSU-1 track | CdSearchTrack |
| $05 `MB_MSU_FADE` | the music faded to silence | the fade's frames / 2 | the ported cd_fade callers (sndgame.s) |
| $06 `MB_MSU_STOP` | the music stopped | - | the ported cd_pause callers |
| $07 `MB_LINE_FADE` | the voice line faded | the frames / 2 | (no caller in stage 0) |
| $08 `MB_MSU_FULL` | the music's fade off, full volume | - | StageFadeTimer (the card's cd_fade 0) |
| $10 `MB_VOICE_SET` | the in-game voices' context | bits 0-5 the context ($3F none), 6 the second set, 7 a new image (the voice playing stops) | AdpcmLoad, through `soundcall.s` |
| $11 `MB_LINE_PLAY` | a voice line played once | the MSU-1 track | AdpcmPlayFromDisc |
| $12 `MB_VOICE_STOP` | the in-game voice and a voice line stopped | - | (no caller in stage 0) |
| $13 `MB_LINE_OPEN` | a voice line opened ahead | the MSU-1 track | the scene engine's port, at a scene's load |

The MSU-1 tracks are the build's (`sndgame.py`, from `msu.py`'s and `adpcm.py`'s numbering: the game's track t is
MSU-1 track t + 1 because the converter names its file so, and voice line N is 100 + N); the SA-1 reads them from
the table and the S-CPU plays what it is given (section 10).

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

`SpcUpload` (the IPL, or with FAST_LOAD the loader), `SoundInit`, `VoiceInit` (the voices' file in ROM or the
MSU-1's data file), and `SoundService` once a frame: sound commands and ticks to the driver, the MSU-1 requests as
they come (the track given, volume 128; open selects it so its play starts at once), a fade stepped each frame
(linear to 0 over the frames asked, by the S-CPU's divider: 128 x 128 / (frames / 2) a frame in 8.8, the CD unit's
fader's step), and the in-game voice:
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
  (8,062 bytes) and moves them and the driver's tables to SNES addresses, relocating the 349 addresses in
  them (sections 2 and 9); converts `SoundPeriods` to `SPitch`, `SStep` and `SForm` and `SoundBalances` to
  `BALVOL`; makes each used waveform's six forms as BRR (the four short ones' worst error 0.7-2.1 of the
  waveform's 31 steps, the BRR's 4 bits against the waveform's 5), the noise sample (28,672 samples of the
  generator, recorded, exact as BRR: nibble 7 at shift 10), `NOISEP` and `GAINTAB`. It reports the pitch
  conversion's error over every note and fine part (section 9). `SND_OUT` builds it elsewhere.
- `msu.py`: the twenty game tracks to `rondo-N.pcm` (N = `msu_track(t)`, t + 1): "MSU1", loop point 0, then the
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
  memory and a log of its chip writes, to give the original's state frame by frame (with `PSGREF_RAM` its
  RAM, with `PSGREF_NOTES` the note and fine part behind each period): the check's reference, not part of
  the port.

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

A scene's voice line: when the scene loads, the scene engine's port posts `MB_LINE_OPEN` with the line's MSU-1
track (known from the scene's script at build time), and the S-CPU opens it (the MSU-1's audio busy flag, then
idle). At the script step with PlayAdpcm, AdpcmPlayFromDisc posts `MB_LINE_PLAY`; the S-CPU starts the track on
that frame's service. The line then runs at its own rate while the scene runs by
frames, as on the PC Engine (where no scene waits on the ADPCM after starting it). `MbAudioFrames` counts
frames from the start for anything that wants to check the two against each other. It ends by itself (played
once), or on `MB_VOICE_STOP` (ad_stop), or when a CD track is played (one MSU-1 audio stream, as the drive
plays one thing). `MB_LINE_FADE` fades it.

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

The native cart (stage 0, the game's own stream): a `--diag` build (`tools/snes/ncart.py --diag`) logs the
mailbox's entries as the S-CPU takes them, and `check.py` reads them back from the run's `wram.bin`:

```
build/snes/sound/soundbox --core <bsnes_libretro.dylib> --rom build/snes/native/rondo-native.sfc --frames 3000 --out DIR
python3 tools/snes/sound/check.py DIR --log
```

Results (the hand-ported driver, 2026-11-29; `check.py` RUNDIR, with `--log` for the native cart):
- **The driver's state against the original's:** after every tick, every one of the 93 channel fields of all
  8 channels and the 9 globals and direct page bytes (`check.py`: by name from `ram.h`, the sequence
  addresses through the relocation), against the decompilation's driver's RAM (`psgref`): the test cart's
  schedule, 2,046 ticks, 1,442,430 values, 0 differ; the native cart's stage 0 run, 2,924 ticks, 2,061,420
  values, 0 differ. (The first run found one: `TremoloWait` on channels 6 and 7 counted on from tick 2,684,
  because the new `SoundSetControl` used `zT2`, which `SoundVolumeTick` keeps across its call as "the tremolo
  waits"; the S-DSP routines have their own work byte now.)
- **The S-DSP against the conversion:** SRCN, pitch, GAIN, VOL of voices 0-5 and the waveform loads after
  every tick, against the build-time conversion applied to the original's own state: 57,006 values (test
  cart) and 54,432 (native cart), 0 differ.
- **Pitch:** the S-DSP's pitch against the original's period over the voices that sound: test cart 2,128
  voice-ticks at periods of 28 and up, worst 12.5 cents against the rounded period (the original's own
  whole-period steps) and 1.5 cents against the period before its rounding (the conversion); 47 above 4 kHz,
  worst 0.2. Native cart: 208 voice-ticks, worst 3.6 and 1.3.
- **The sound:** effect $01's tone measured at 699.22 Hz in the S-DSP's output (39 and 100 periods by
  autocorrelation), what its register gives (2,864 in the 32-sample form); the original's period $0A0 is
  699.13 Hz (+0.2 cents). From power-on, every tick where the original sounds nothing (and no in-game voice
  streams) is silent in the recording (rms 0.0: 2,146 ticks of the native cart, 787 of the test cart), and
  every tick where it sounds has sound (207 and 896 ticks). The test cart against the old driver's recording,
  aligned at the first sound: the level in 0.1 s windows median 1.000 of the old (p10 0.93, p90 1.15, the noise
  windows), the tones correlating 0.95-0.99.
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
- Not shown yet: `SoundStopAll`, every effect and piece of music (the schedule has eight, stage 0 four), a
  voice cut off by a higher one, and anything on hardware.

**Every effect and piece of music (2026-11-29: expectations before the run).** `test/cover.py` schedules, on the
test cart: each effect $01-$54 alone until its sequence ends (the loops $2B and $42 for 300 frames, then a stop);
the voices $65 (priority 0) cut off by $64 (16), and $72 (0) dropped while $73 (15) plays; each piece of music
$55-$61 for 30 s, ended by the stop-all, with the second balance table and back in $55, a pause in $56, the fade
in $57: 122 entries, 31,283 frames. Expected: 31,283 ticks, the driver's state and the S-DSP 0 differ, as for the
schedules before (the routines are the same; this reaches every sequence command the game's data uses); the
voice cut off keyed on with $64's pitch 20 frames after $65's, the dropped one not keyed on. The SPC700's longest
tick is not known beforehand: random schedules of many effects and music at once have measured 24.8 ms, and
past the S-CPU's wait for an answer (`SPC_WAIT`, about 20 ms) the S-CPU gives the driver up for good; one
piece of music at a time is expected below that, and the run measures it.

**Measured.** 31,283 ticks: the driver's state 22,054,515 values, 0 differ; the S-DSP 981,332 values, 0 differ;
pitch against the original's period before its rounding worst 2.6 cents (periods of 28 and up) and 7.6 above 4 kHz,
as the conversion's own figures. The voices: $65 keyed on at tick 7153, then at 7173 voice 6 keyed off and on again
for $64, which sounds to 7328 (its 155 frames; $65's 80 would have ended at 7233) and then silence; $73 keyed on at
7353, and $72 at 7383 keys nothing (dropped). Not what was expected: **the first tick of eight of the thirteen
pieces of music takes 19.6-25.2 ms** (all six channels start; $5A 25.2, $5E 23.7, $5D 23.2, $56 23.1, $60 20.9, $57
20.4), longer than the S-CPU waited for an answer: an item that follows such a tick in the same service (a command
the same game frame, the voice's stream) would have had the S-CPU give the driver up, and with it all sound, for
good. That is what silenced the C and V test's random schedule in the build before (24.8 ms at 16.37 s). So
`SPC_WAIT` is now 20,000 tries (about 100 ms, four times the longest tick measured); a driver that answers costs
nothing more. Checked: the same random schedule with the longer wait keeps its driver to the end (ticks to 29.7 s,
not 16.4). The ticks over a frame also mean the driver falls a tick behind the game at a music's start; the
ticks are queued and none is lost, and the C and V model counts the game's ticks, not the driver's.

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

## 9. The hand-ported driver (ruling 9): design, and the numbers expected before it was built

Written 2026-11-29 before the build, from the code and the baseline measured on the old driver (the native cart,
3,000 frames on bsnes, `soundbox`'s new `times.txt` and the S-CPU's diagnosis timing in `scpu/sound.s`).

**What changes.** The routines that decide what sounds (sections 1-2: commands, sequences, envelope, slides,
vibrato, glides, loops, priorities, pause, fade) stay the hand-written SPC700 port of `sound_driver.c` they are.
What goes is the PSG layer: the voices' PSG parameters (`vCtl`, `vBal`, `vFreq`, `vNoise`, `vWave`, `vMain`), the
output stage `OutUpdate` that mapped them to the S-DSP after every command and tick, `PITCHTAB` (the S-DSP pitch by
PSG period), the PSG's nibble law (`ATTNIB`, `VOLTAB`), and the PSG period and balance tables in the running cart.
Each routine of the original that writes the PSG writes the S-DSP itself, at the same point and with values from
tables converted at build time:

| The original's write | The native write |
|---|---|
| `SoundSetFrequency`: the period from `SoundPeriods` by note, less the fine part's share of the step (its low bytes' difference) | the voice's pitch from `SPitch` by note (the S-DSP pitch of that note's period) plus the fine part's share of `SStep` (the pitch the original's own whole step reaches, converted), in the units of the form the note plays in (`SForm`: the waveform's BRR form, and with it SRCN, chosen per note at build time); 16 kHz and up the silent sample |
| noise (waveform $FF, channels 4 and 5): the note less one as the noise frequency | the recorded noise sample (ruling 10) at `NOISEP`'s pitch for that frequency, SRCN to it (and key-on) when the voice changes from tone to noise, and back |
| `SoundSetControl`: control = the volume, balance = `SoundBalances` by pan | GAIN = `GAINTAB` by the volume; VOL L/R from `BALVOL` by pan (the balance converted: each side's VOL and the volume at or below which that side is silent) |
| `SoundLoadWave`: the channel off and the 32 samples loaded | GAIN and VOL 0, SRCN the waveform's BRR instrument (`WAVESRC`) in the voice's form, key-on |
| `SoundSilenceChannel`, `SoundSilenceAll` | GAIN 0 (and VOL 0) |
| the main volume ($FF or 0: `SoundVolumeFull`, `SoundSilenceAll`, a sequence's end while paused, no channel on) | VOL of voices 0-5 from their own VOL (`VolL`/`VolR`, what `SoundSetControl` last set) or 0; MVOL is not used because voice 6 (the in-game ADPCM) does not take the PSG's main volume |

The key-ons a command or a tick makes are written once at its end (one KON write). The game's sequences, the
music and effect tables and the driver's own tables (lengths, offsets, envelope presets, modulation) are moved at
build time to SNES addresses of their own (`sounddata.py` relocates every pointer: the jumps and calls in the
sequences, the music lists, the effect entries and the sequence addresses they point at), not kept at the PC
Engine's addresses. The sample directory is compacted (SRCN 0 the noise, 1 the voice's ring, 2 a silent sample,
3 on the waveforms' forms; as built, six: below).

**What is knowingly not the same.** The original's pitch is an integer PSG period; the native pitch is the S-DSP's
14-bit pitch. At a note (fine 0) the native pitch is the original period's frequency rounded to the S-DSP's step;
between notes the fine part's share is taken on the pitch, where the original takes it on the period and rounds
it to a whole period. Expected difference: under 1.5 cents between two notes from the interpolation, and up to one
period step where the original's periods are small (above 4 kHz, periods under 28: 3.6% and more), where the
original's own pitch moves in whole periods and the native pitch moves smoothly. To be measured over the run (the
largest difference in cents, and the frames where it is over 5 cents).

*Revised before the driver ran (2026-11-29), from the conversion's own numbers:* with the four forms of the old driver
(32, 16, 8, 4 samples a cycle) the pitch register of a low note is small (134 for the lowest note in the 32-sample
form: a step of 13 cents), and the conversion's error measured over every note and fine part was up to 15.5 cents.
So the waveforms get six forms, 128, 64, 32, 16, 8 and 4 samples a cycle (the 128 and 64 hold each of the 32
samples 4 or 2 times: the waveform's own stepped shape), and each note's form is chosen at build time (`SForm`):
the longest whose register stays within 4096 over the note's whole step. Measured by `sounddata.py` over all 128
notes and 256 fine parts: the native pitch against the original's period before its rounding, worst 4.0 cents
(the lowest notes, in the 128-sample form), 1.5-2.3 cents from the note at period 2,154 up (the interpolation on
the pitch), 7.6 cents below period 28; against the original's rounded period, up to 60 cents at periods near 30
(the original's whole-period steps there). This costs 3,672 bytes more of BRR (the upload, below).

**SPC RAM, expected.**

| Range | What | Bytes |
|---|---|---|
| $0000-$002F | direct page | |
| $0100-$01FF | stack | |
| $0200-$04E7 | the channels' 93 fields of 8 | 744 |
| $0580-$0588 | the driver's globals, the main volume, TickCount | |
| $0590-$05BF | the voices' S-DSP state: VolL, VolR, the instrument, the form, tone or noise, loads this tick | 48 |
| $0600-$17FF | the driver's code (limit) | ~4,350 (as built: 4,519) |
| $1800-$1BFF | `SPitch` (256), `SStep` (256), `SForm` (128), `WAVESRC` (152), `GAINTAB` (32), `NOISEP` (64), `BALVOL` (128) | 1,016 |
| $1C00-$1C9D | the loader (boot only) | |
| $1D00-$203B | the sample directory (DIR $1D), 207 entries | 828 |
| $2100-$257B | the waveforms as BRR (34 x 6 forms) and the silent sample | 5,211 |
| $3600-$5924 | the game's tables and sequences, relocated (lengths, offsets, envelope presets, effects, music, modulation, then the sequences: the one after the modulation table first, as the table's last read takes its first byte) | 8,997 |
| $5A00-$79A3 | the in-game voice's ring | 8,100 (not uploaded) |
| $7A00-$B8FF | the noise sample | 16,128 |
| $B900-$FFBF | free | 18,112 |

**Expected numbers** (against the old driver, measured):

| | Old (measured) | Expected |
|---|---|---|
| driver code | 4,504 B | ~4,350 B (OutUpdate's 333 and the parameter routines' 266 out, ~420 of direct S-DSP writes in) |
| image uploaded | 41,158 B (with block headers) | ~32,500 B (`PITCHTAB` 8,192 out); revised with the six forms: 36,751 B as built |
| boot upload (power-on to the driver's start) | 1.351 s, 81 frames (32.8 us a byte) | ~1.07 s, ~64 frames; revised: ~1.21 s, ~72 frames |
| SPC700 time a tick (from its answer to TickCount) | median 719 us (`OutUpdate` on every tick), 90% 719, 99% 3,031, max 9,188 | median ~0.3 ms (a tick with nothing playing no longer runs an output pass); with channels playing ~0.2 ms more than before (the S-DSP written at each write instead of once); 99% ~3.2 ms, max ~9.4 ms |
| S-CPU time a frame (SoundService, lines of 63.6 us) | median 4, 90% 70, 99% 88, max 144; mean 19.9 (1.27 ms) | the same within a line or two: its time is the voice's stream handshakes and the items' answers, which this change does not touch |

**Measured (2026-11-29, as built), against the expectations above:**

| | Old (measured) | Expected | Measured |
|---|---|---|---|
| driver code | 4,504 B | ~4,350 B | 4,482 B ($0600-$1781) |
| image uploaded | 41,158 B | ~32,500 B, revised 36,751 | 36,714 B (36,662 of data in 12 blocks) |
| boot upload (power-on to the driver's start) | 1.351 s, 81 frames | ~1.07 s, revised ~1.21 s, ~72 frames | 1.212 s (S-DSP sample 38,773), 72.8 frames |
| SPC700 time a tick | median 719 us, 99% 3,031, max 9,188 | median ~0.3 ms; 99% ~3.2 ms, max ~9.4 ms | median 438 us, 90% 438, 99% 2,625, max 8,969; tick for tick against the old (aligned at the first long tick), -656 to +250 us, median -281 |
| S-CPU time a frame (SoundService) | lines median 4, 90% 70, 99% 88, max 144; mean 1.27 ms | the same within a line or two | median 4, 90% 70, 99% 88, max 137; mean 18.5 lines (1.17 ms) |

Where it differs from the expectation, and why: the code is 130 bytes over the estimate (the direct S-DSP
writes took about 580 bytes, not 420); the idle tick is 438 us, not ~0.3 ms, because stage 0 is never idle:
effect $42, one of the two that loop for ever, plays on channels 6 and 7 through the run, so the median tick
is that effect's tick (the old driver's 719 us was the same work plus `OutUpdate`); the long ticks (7.4-9.0 ms,
28 of them) are $42's note starts with their glides (the glide's divide and shift loops), as before. The
upload is the revised figure: the six forms' 3,672 bytes more of BRR.

How measured: `soundbox`'s `times.txt` (the S-DSP's sample count at each item the driver answers and at each
tick's `TickCount`; a tick is answered as it starts) and, in a `--diag` cart (`SND_LOG`), the V counter at
`SoundService`'s start and end each frame (`scpu/sound.s`, WRAM $7F:A000, the count of pairs at $7F:9FFE).

**The checks.** (1) The driver's state after every tick, every one of the 93 channel fields of all 8 channels and
its globals and direct page state, equal to the decompilation's driver's RAM ($2050-$205D, $2071, $22D0-$25FF:
`psgref` with `PSGREF_RAM`) over the native cart's 3,000-frame stage 0 run, with the sequence addresses compared
through the relocation; (2) every S-DSP value (SRCN, pitch, GAIN, VOL) each tick leaves, against the conversion
applied to the original's own state (`psgref` with `PSGREF_NOTES`: the note and fine part behind each period);
(3) the recording from power-on (dsp.wav, mix.wav).

## 10. CD audio and voices in SNES terms, with their callers hand-ported (2026-11-29: plan and expectations)

Asked by the coordinating session: the game asks the MSU-1 and the SPC700 directly in SNES terms (MSU-1 track
numbers and the voices' data offsets fixed at build time; no BIOS-shaped calls, no track + 1, no MPR4 in A). Jeff,
typed, when told that the translated game code reads what those calls return: "Port callers too". How this meets
the rule: the calls become SNES requests, and every routine of the game that depends on what the PC Engine calls
returned is hand-ported, so nothing PC Engine-shaped is kept for it.

**What the game reads of what the calls return** (measured before building: `callreaders.py --up 12`, over the
stage 0 cart's program as native.py translates it, every path from each call into callees and out through twelve
levels of returns):

| Call (stage 0 cart) | Call sites | Read afterwards |
|---|---|---|
| SoundCommand | 78 in 61 routines | A (the MPR4 bank) once: RichterInvincibleTick's `cmp #$10` after sound $31 (the bank is never $10, so the second sound never follows the first); N, Z, C, V: no reader on any path in this memory |
| SoundStopAll, StopSound, FadeAndStopSound, SoundIfOnFirstScreen | 5, 2, 1, 2 | nothing |
| cd_pause (the card's $E018) | 2: EnterStageState, StagePauseCdThenStock | A: both loop until the card answers 0 (`tax / bne`) |
| cd_fade ($E02D) | 8 sites in 6 routines (tail jumps counted, found as the build first failed to link): FlyInAndAnnounce025B (stage 0's boss intro), ModeAttractPlay, FadeAndStopSound, StageDoorTouched, StepScrollThenMoveOrFadeOut with $0C (the CD, 2.5 s); StageFadeTimer with $0C and 0 (the fade off) | nothing (the X and Y read after are the callers' own, kept) |
| CdPlayAgain, CdSearchTrack | 3, 3 | nothing |
| AdpcmLoad | 8 in 6 routines | nothing: not A or the flags, not the record pointer it leaves in zTemp00-01, not BiosAdpcmBusy (read by nothing outside the disc routines); zCdTrack and zCdPlayMode are read by nothing outside them either |

Paths still not followed to the end: returns past twelve levels (the mode loop), native routines and the card's
other calls on the way, and five reaching an RTI; the run's RAM check below covers them.

**The design.**
- The mailbox's CD and voice entries become SNES requests: play MSU-1 track T once, or repeating; open track T
  ahead; fade the MSU-1's music, or its voice line, to silence over F frames; stop the music; play the voice line
  on track T; select the in-game voices' context C (its clips in the voices file at an offset fixed at build
  time); stop the voices. The S-CPU does what they say: no track + 1, no cd_fade bit decoding, no image numbers.
- Build-time tables (from the disc, in the sound bank): the MSU-1 track of each of the game's twenty tracks
  (`msu.py`'s numbering), of each voice line (100 + record), and the voices' context of each ADPCM image, set and
  character (`voices.py`).
- The SA-1's native calls: CdPlayOnce, CdPlayRepeat, CdPlayAgain, CdSearchTrack post the MSU-1 track from the
  table (zCdTrack keeps it, for CdPlayAgain); AdpcmLoad keeps the game's zMusicWanted and posts the context;
  AdpcmPlayFromDisc (a stub until now) posts the line's track. SoundCommand and SoundStopAll return no MPR4: A is
  left as it was (the command); native.py no longer gives the copy's MPR4 at the sound calls (`snd_mprs`). C and V
  stay what the original's driver would give (`soundcall.s`'s model of the driver's state): the game's own result
  of the command, read by code in other stages (section 3).
- Hand-ported (new `native/sndgame.s`), behaviour-exact to the decompilation, calling the translated code by its
  exported entries: RichterInvincibleTick (its A read becomes the branch the bank gives), EnterStageState and
  StagePauseCdThenStock (the stop asked once: the MSU-1 answers at once, so the card's retry loop never repeats),
  FlyInAndAnnounce025B (with HoldByWorkD/E025B's return-dropping as the branches they are), ModeAttractPlay,
  FadeAndStopSound and StopSound, StageFadeTimer, StageDoorTouched, StepScrollThenMoveOrFadeOut (the fade asked in
  frames; StageFadeTimer's cd_fade 0 as "the fade off": `MB_MSU_FULL`). Their own callers read only X and Y after
  them (callreaders on the ported routines), which they leave as the originals do. Their tables (FlyInAndAnnounce025B's seven, the
  invincibility's marks and scripts) are taken from the disc at build time into the sound bank.
- AdpcmLoadFixed (the attract's fixed image) is not reached in stage 0; it stays a stub, with its image not yet
  among the voices' contexts.

**Measured (2026-11-29).** The native cart, 3,000 frames, against the build before the change (both `--diag`):
- The game's RAM (zero page and work RAM, `snesbox trace`) after each game frame (the snapshots with the SA-1
  between frames, matched by zFrameTick): 1,677 game frames, nothing differs but zCdTrack (now the MSU-1 track),
  zCdPlayMode (no longer written) and zFrameCount (the vblanks taken: the new build has fewer late frames, so from
  game frame 735 it is up to 3 vblanks earlier). zTemp00-01 and BiosAdpcmBusy never differ at a frame's end.
- The requests (the mailbox's log, the old run's put in the new terms): the same 10, by game frame 0 differ (by
  tick, two are 2 ticks earlier: the late frames, as above); voice 6 keyed on for the same clips at the same game
  frames (5, 0 differ); the MSU-1's state frame by frame the same (opened 23 frames, then playing repeating).
- The driver check (section 7) 0 differ; the SA-1 frames' sound time unchanged.
- The test cart: the music's fade starts on its frame and is silent 150 frames on, the same step as before
  (128 x 128 / 75 = 218 = 128 x 256 / 150 in 8.8); the voice line opens and plays on its frames; the CD under the
  voice at 0.505 of the mix.
- The C and V model (`flagcheck.py`, 8 seeds, 1,647 commands): 0 differ. (The check now runs the test until it has
  made every command: the test's own frames run behind the console's when a frame's sound work takes more than a
  frame, which had left the last commands unmade; the test now says so instead of comparing zeros.)

**Expected:** after the change, over the 3,000-frame run, the game's RAM (its zero page and work RAM) after every
game frame the same as the current build's (0 differ: the ported routines do what the translated ones did); the
same tracks and voice clips started, opened, faded and stopped at the same game frames (0 differ); the driver
check of section 7 still 0 differ; cart code a few hundred bytes larger (the ported routines, ~350 bytes), the
mailbox's entries as many as before.


## 11. The S-CPU never waits on the SPC700 (2026-11-29: plan and expectations)

Asked by the coordinating session after section 7's finding: the S-CPU must not block on the driver. Measured before
(a test cart starting each of the 13 pieces of music, an effect the frame after; `SND_LOG`'s SoundService lines):
a music start's frame 52-53 lines (3.4 ms: the S-CPU waits while the driver starts six channels), the frame after
17-201 lines (up to 12.8 ms: the S-CPU waits for the start's first tick, up to 25.2 ms, to end before the next
item goes); every other frame at most 18 lines, median 4.

**The design.** The S-CPU's items to the driver (commands, ticks, the voice's start, key-on, end and stop) go into a
queue in work RAM. Each frame it sends what the driver takes: an item is written and its answer waited for up to
3 ms (`SPC_QUICK`: an idle driver answers in ~100 us, nine ticks in ten end within 2.4 ms), and all the waiting in
a frame stops at 8 ms (`SPC_FRAME`); unanswered, the item stays the one in flight and the S-CPU goes on with its
frame, and looks again the next frame. An item unanswered for a second gives the driver up. The voice's stream goes only when the queue is empty, within a frame's share. The
driver's answer to a command is no longer needed: whether a command is an in-game voice the driver passes on (not
held by music $60) is what the SA-1's model of the driver already works out for C and V (section 3), so the SA-1
posts the voice to the voice side itself (`MB_VOICE_PLAY`), in the game's order. The driver is not changed: it gets
the same commands and ticks in the same order, a frame or two late at a music start.

**Expected (written before the build):** no frame over the others' most (18 lines) at a music start; ticks held in
the queue at most two frames there; the driver's state and the S-DSP against the decompilation (`cover.py`, section 7) 0 differ, as are the C
and V checks; the in-game voices as before (voicecheck, the native cart's voice starts by game frame).

**Measured (2026-11-29).**
- The music-start cart: the start's frame and the two after it at most 57 lines (3.6 ms), against 201 (12.8 ms)
  before; elsewhere at most 21, median 5 (18 and 4 before). Not the expected 18: an item waits up to 3 ms for the
  driver, and a music's start command keeps the driver 3.4 ms. The first build waited only ~300 us an item and
  starved the voice's stream (its prefill took 52 frames, and $65 never sounded): the waits were set as above.
- The native cart (both builds from the same HEAD, the sound's log on, `SND_VBLANKS`: the vertical blanks each
  SoundService run saw): before, 8 of 2,915 runs crossed a vertical blank, up to 3 frames, every one an in-game
  voice's start (its prefill, 50 handshakes of ~340 us, all waited for); now none of 2,926 (at most 214 lines). The
  game's RAM by game frame the same (2,790 game frames; only the vertical blanks' count differs), the 13 requests the
  same by game frame, the driver check 0 differ. The voices key on 1 tick later than before (the 8 kHz ones) to 4
  (the 16 kHz ones): the prefill now goes within the frame's waits, over two to four frames, where it held the
  S-CPU before; on the test cart the 16 kHz voice $73 keys on at 11.747 s, 17 ms later than before, and plays
  as before (correlation 0.992-1.000 with its BRR to the end).
- Every effect and piece of music (`cover.py`): the driver's state and the S-DSP 0 differ; the C and V checks 0
  differ (8 seeds).

## Handover

Done (2026-11-29): the driver hand-ported under ruling 9 (section 9): the S-DSP written where the original
writes its chip, the notes as S-DSP pitches with six BRR forms chosen per note, the balance as VOL, the recorded
noise sample, the data at SNES addresses; checked against the decompilation's driver by its whole state and its
S-DSP output (section 7). Before that: the SPC700 driver (all the original's commands, the pause and fade, the
in-game voice's stream on voice 6), its RAM image, the S-CPU's upload, mailbox, MSU-1 service and voice side, the SA-1's native sound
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
- The video side: post `MB_LINE_OPEN` at a scene's load; keep to the data port's half of the MSU-1.
- More checks: every effect and piece of music through `check.py` (stage 0 and the test schedule play twelve),
  `SoundStopAll`, a voice cut off by a higher one.
- Done (section 10): the CD and voice calls in SNES terms, their stage 0 callers hand-ported. Left: AdpcmLoadFixed
  (the attract's fixed image, a stub, not among the voices' contexts), and in other stages' memories the same
  analysis (`callreaders.py`) for the routines that read the calls' returns there (C after SoundCommand, read in
  other stages: section 3).
