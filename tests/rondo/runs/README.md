# Recorded runs

Playthroughs of the original game, recorded from power-on in the patched Beetle PCE core (`rondoplay play`). A
recording is only the pad and the invincibility switch (key 9) for every video frame, and the backup memory the game
started with. The core is deterministic, so the recording is the whole run: everything else is made from it on demand
(`tools/rondo/runs.py`), and checked against `manifest.csv` so a change in what the original's replay gives is caught.

How the runs are used, by the decomp and by ports: [docs/rondo/VERIFY.md](../../../docs/rondo/VERIFY.md).

| Run | Recording | What it covers |
|---|---|---|
| richter | `richter.rec` | Richter from a fresh start through every stage to the ending, the credits and the game's reset; played invincible (key 9), so few hits are taken. |
| maria | `maria.rec` | Richter from a fresh start through stage 2 and Maria's rescue, then Maria from the menus through stage 3 on to the ending's last scene; hits taken by both characters, Richter's deaths and continues. |

## Files

- `NAME.rec`: the recording (`rondoplay`'s format: `RONDOREC1\n`, the backup memory's length (u32) and bytes, a u16
  for each video frame: the libretro pad bits, bit 15 the invincibility).
- `NAME.input`: the pads by logic frame, made from the recording (`runs.py traces`): what a port feeds. The format is
  in `trace/rondo_trace.h`.
- `manifest.csv`: the SHA-256 of each recording, of its input, and of the original's trace (made in
  `build/rondo/runs/NAME.trace.gz`, not stored: 1,001 values a logic frame), and the count of logic frames.
- `fields.csv`: the game state a trace holds each logic frame: each field's name, size, the original's RAM place, and
  what it means. `runs.py header` makes `trace/rondo_trace_fields.h` from it.
- `trace/`: the formats (`rondo_trace.h`), a reader and writer in plain C99 for ports (`rondo_trace.c`), and the
  generated field list.
- `departures/PORT.csv`: the fields a port does not keep as the original does, on purpose, and over which logic
  frames; `runcompare.py --departures` passes over them.

## Adding a run

1. `build/rondo/play/rondoplay play tests/rondo/runs/NAME.rec` and play (the same command again picks up where it
   stopped; Escape saves and quits). Keys: the arrows, X (I), Z (II), Shift (Select), Return (Run), 9 the
   invincibility, Tab held to run fast.
2. `python3 tools/rondo/runs.py traces --update NAME`: its input, its trace, its line in the manifest.
3. `python3 tools/rondo/runs.py decomp NAME`: the decomp's checks on it.
4. Add it to the table above, with what it covers.

`rondoplay play` leaves `NAME.rec.state` beside the recording (to pick up quickly); it is not stored.
