# Recorded runs

Playthroughs of the original game, recorded in the patched Beetle PCE core with `rondoplay play`. A run is a directory,
`NAME/`, holding **the game as it was played**, written while it was played:

| File | What it is |
|---|---|
| `pads.rec` | the pad and the invincibility switch (key 9) for every video frame, and the backup memory the game started with |
| `trace.gz` | the game by logic frame: each logic frame's pad as the game read it, and the 1,001 traced fields as its logic ended (`trace/rondo_trace.h`) |
| `terrain.gz` | every read of the stage's terrain the logic made: the point, the place of the picture's map it read, the attribute it found |
| `keys.gz` | the keyframes: the game's memory as a logic frame begins, at every change of game mode, sub-mode or stage (the boot, the logo, the menus, each scene, each stage load and its sections) |

Nothing is replayed to make these, so they are the game that was played, over any number of sittings. A port is checked
against them directly ([docs/rondo/VERIFY.md](../../../docs/rondo/VERIFY.md)), and a port can start at any keyframe from the game
state it holds and be checked from there to the next, without playing what came before.

`NAME/state` (the core and the recorder where the last sitting stopped) and `NAME/input` (the pads by logic frame, made by
`runs.py check`) are not stored.

| Run | What it covers |
|---|---|
| `richter` (2026-12-10) | Richter from power-on with no saves, through the ending: stages $00, $02, $82, $04, $84, $06, $86, $08, $88, $0A, $8A, $0C (the boss rush and Shaft), $0E, $8E and $10. 167,867 video frames, 159,703 logic frames, 227 keyframes |

## Recording a run

1. `build/rondo/play/rondoplay play tests/rondo/runs/NAME`, from the checkout, and play (`--sav FILE` to start with that backup
   memory, a file of saves; else none). The same command again goes on where the last sitting stopped. Keys: the arrows, X (I), Z (II), Shift (Select), Return (Run); 9 the invincibility; Tab held to
   run fast; Escape saves and quits. The state is also saved each minute, so a crash loses at most a minute: the next sitting
   goes on from the last save, and the files are cut back to it.
2. `python3 tools/rondo/runs.py check NAME`: the run is whole, its input for ports is written, and it says what it covers.
3. `python3 tools/rondo/runs.py port NAME`: the native port from power-on through the whole run, compared with it.
4. `python3 tools/rondo/runs.py segments NAME`: the native port started at each stage keyframe and run to the next, each segment
   compared with the run (SAME or its first difference; `--from F --to T` for the keyframes at logic frames F up to T). How the
   start works and what it does not set up: [docs/rondo/VERIFY.md](../../../docs/rondo/VERIFY.md) section 5, "Segments".
5. Add it to the table above, with what it covers.

The decomp's checks replay a run's pads from power-on (`runs.py decomp`, VERIFY.md section 4): the original's own play of them,
whatever states it enters.

## Shared by every run

- `fields.csv`: the game state a trace holds each logic frame: each field's name, size, the original's RAM place, and
  what it means. `runs.py header` makes `trace/rondo_trace_fields.h` from it.
- `trace/`: the formats (`rondo_trace.h`), a reader and writer in plain C99 for ports (`rondo_trace.c`), and the
  generated field list.
- `departures/PORT.csv`: the fields a port does not keep as the original does, on purpose, and over which logic
  frames; `runcompare.py --departures` passes over them.
