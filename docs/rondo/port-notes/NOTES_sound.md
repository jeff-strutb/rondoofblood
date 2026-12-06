# NOTES: sound (worktree rondo-wt/sound). Resume from here after a restart.

Scope: snes/sound/**, snes/engine/spc*, msu*, tools/snes/sound/**, sound builders in tools/snes/engine.

## Verification tools (mine, tools/snes/sound/; built into build/snes/sndtools/ by sndcmp.py)
- pce_audio.c  the original on the PCE core (Mednafen) with audio capture. Script: wait/press/hold/run/call/mark/save/load.
  `call ADDR A X Y` runs a routine of the original from KernelIdle (69:4174), e.g. `call 4393 13` = SoundCommand $13,
  `call E018` = cd_pause, `call 6F43 TRACK` = CdPlayOnce (logical addresses with the card's MPRs).
  Logs: audio.raw (44.1 kHz s16 stereo), marks.csv, psg.csv (every PSG port write with frame), sound.csv (SoundCommand calls), cd.csv.
- sndbox.c  snesbox plus `post KIND VAL` (what SndPost does into SND_BLOCK $40:7200), `msupost CMD A B` (MsuPost, MSU_BLOCK $40:7400),
  `mark NAME` (frame and audio position), `poke`, `peek`. --audio = 48 kHz s16 stereo.
- audiocmp.c  item-by-item comparison of two recordings: audible length, RMS, 10 ms envelope correlation (with lag), long-term 1/6-octave
  spectrum correlation, optional pitch track.
- sndcmp.py   `prep` makes the file-menu save states (both machines: file menu is quiet, no game-timed sound); `run NAME CMDS` plays
  commands from that state on both and writes build/snes/sndruns/NAME/report.txt.
- ppm2png.py  look at a shot.
Both machines start from the same file-menu state: PCE (RUN, 7280 frames, RUN, 300); SNES (8420 frames, hold START 20, 400).

## Findings log (evidence first)
(see below, appended as work proceeds)

## RESUME STATE (clean stop; build.py --game passed: build4, EXIT 0; menu boot checked: file menu reached, EngHalt 0, SB_READY 1)
Stage 0 was NOT reached by my boot script (file menu/name entry only); the lead should boot-check it.

### Done this session (all measured on PCE core vs bsnes; runs in build/snes/sndruns/NAME/report.txt)
- In-game voices STREAMED (were: only the first sample set of a context played; sets 1-2 were never loaded). Now each voice clip
  (spc_msu.bin, MSU-1 data) is sent to one SPC buffer (SET_BASE=$7500, sample VOICE_FIRST) in 64-handshake chunks (192 B, ~4 ms
  S-CPU est., NOT measured) by StreamTick once per SpcService call, play begun after the first chunk, sending kept ahead of the
  S-DSP by EngNmiCount. No set loading remains (SetContext/LoadCtxSet/SendClips removed; SoundLoadSet is a no-op; SK_LOAD_SET ignored).
  New SPC items $30 chunk, $31 new clip. Tables moved up $100 (CODE_END $1900). Lead's request (SpcService stalled ~110 frames
  loading a voice set at mode 3): that load is gone; per call the work is at most STREAM_MAX=6 chunks, usually 0-1. The stall time
  was NOT re-measured in the scenes' cold-boot run: please re-run it. SpcInit's boot load (core, ~0.7 s, display off) is unchanged.
  Original timing: the original's voice starts at once; here it starts ~1-2 frames after the command (first chunk).
- Voice levels/spectrum: AC-coupling (17 Hz high-pass + decay tail) and pre-emphasis for the S-DSP gaussian added in spc_voices.py.
  14 clips compared (run v4): level within 1.3 dB, env corr 0.94-0.996 (v00_62 0.83), length within the 0.15-0.2 s tail artefact.
  NOT matched: the staircase images above half the clip's sample rate (PCE has them; 1.6 kHz octave -12 dB, 3.2 kHz+ -25..-45 dB).
- Effects levels: root cause of the typical -3.1 dB: VOL_FULL 85 / MVOL 97 gave 3579 peak vs the core's 5290; now VOL 96, MVOL 127
  (5293). Waveform DC removed (PCE output AC-coupled). Run all2 (all 97 commands): most items now within +-0.5 dB, BUT a cluster
  is now +3 dB (c3A,3B,3C,40..., 5A,5B,5F,60,61 etc.; they were 0 dB before): UNEXPLAINED, c3A first (single full-volume wave,
  fast period changes); c12 -9.8 dB (wave 75, form bandwidth: its k=4 harmonic is at the S-DSP form's Nyquist; open).
  Envelope outliers (10 ms env corr < 0.9): c12 .39, c17 .88, c3D .88, c3E .88, c42 .72, c4B .84, c57 .82, c59 .58, c5A .68, c5B .43,
  c5C .82: not root-caused (5B/59: long music, 10 ms metric is noise-sensitive).
- Priorities: 16 pairs (run pri1; effect over effect, paired channels): audible length equal within 0.02 s on all but 4C->4D (0.1 s).
  Not tested: music $60 hold, $FE fade, $FF mid-effect, pause $53.
- All 256 commands posted to the driver: all taken, no hang (READY 1, INFL 0, DEAD 0). Unresolved names of the build (17) are none of sound.
- CD: 20 tracks start level within 0.2 dB, spectrum 1.000 (first 10 s). Repeat period vs MSU length: 17 of 20 within 10 ms;
  t00 -0.15 s, t01 -0.03 s, t06 +0.32 s unexplained (cdloopall.txt). cd_fade ($0C/$08) NOT compared (tool `sndcmp.py fade` written, not run).
- Enumeration: snes/sound/COMMANDS.md (tools/snes/sound/enumerate.py): static call sites, the 19 dynamic ones, CD calls and fades.

### Next steps
1. Explain the +3 dB cluster (c3A: compare PSG writes/wave with the DSP trace; check whether the PCE reduces it) before keeping VOL 96/MVOL 127.
2. Re-run the scenes cold boot to measure SpcService time; time-slice further if a frame is lost.
3. Wave bandwidth for c12 (per-wave form limit) needs Jeff's call on the form design. 4. Run `sndcmp.py fade`, music $60/$FE/$FF/pause tests.
5. ADPCM speech streams (tracks 100-106) and second-character voices not compared.
Leftovers to consider: pce_audio.c has a PCE_TRACE debug line.
