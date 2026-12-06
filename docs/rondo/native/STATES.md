# Save states: where they are and how to start from one

States let a run start at an exact place in the game, in the port and in the original, without playing up to it. Jeff takes
them while playing (key 1); they are then the starting points for comparison runs. This file is the catalog: every state
kept, what it is, and how to load it. The state files themselves are under `build/` (not committed); this file is.

## Taking states

| Side | Launch | Key 1 | Key 9 |
|---|---|---|---|
| Port | `RONDO_STATE_DIR=$PWD/build/compare/states/port build/native/macos/rondo.app/Contents/MacOS/rondo` (`open` would not pass the variable) | saves `port-<date>-<time>-mode<MM>-stage<SS>.rstate` | invincibility on/off |
| Original | `tools/rondo/pceplay/pceplay.sh` (Beetle PCE, the patched Mednafen core paltrace runs) | saves `pce-<date>-<time>.state` | invincibility on/off |

Both use the same keys: X is I, Z is II, Shift is select, Return is run, the arrows the directions; on a controller the east
and south buttons are I and II, back is select, start (menu) is run.

Invincibility is the same on both sides: the player's hit byte (`$33B0`, slot 0) is cleared as each frame's logic begins
(FrameInterrupt's full frame, 69:41A1), so no hit lands (no damage, no knock-back) and the two still run alike. Falling off the
map still kills.

The original's backup memory is `build/compare/states/pce.sav`: Jeff's 100% save (every stage open), read when pceplay starts
and written back when its window closes. The port uses its own save in its usual save folder unless `PORT_SAVEDIR` names
another (comparison runs always name a scratch folder, so Jeff's save is never touched).

## Where they are

| Directory | What |
|---|---|
| `build/compare/states/port/` | the port's states (`.rstate`) and `INDEX.tsv` |
| `build/compare/states/pce/` | the original's states (`.state`) and `INDEX.tsv` |
| `build/compare/states/*.state` | the original's states from before key 1 existed (below) |
| `~/Library/Logs/Rondo/states/` | the port's states when `RONDO_STATE_DIR` is not set |

Each save adds a line to `INDEX.tsv` beside it: the file, the time, and where the game is, from the same addresses on both
sides (the original's address is in each column's name):

`file  time  mode_2030  sub_mode_2031  sub_step_2038  stage_2081  section_2082  entry_2083  character_209F  health_2098
hearts_2094  x_2B70  y_2C78  frame_tick_2032  cd_track_209C  invincible`

x and y are the player's pixel (slot 0, high and low bytes: `$2B70`/`$2BC8`, `$2C78`/`$2CD0`). Stage is the game's own number
(bit 7 a secret stage). Values are hex except `invincible`.

## Starting from a state

**Port**: `RONDO_STATE=FILE` loads the state as the first update begins (system/dev_state.c). The run log
(`~/Library/Logs/Rondo/`, or `RONDO_LOG_FILE`) says what was taken and anything that was not. A state taken on one build loads
on a later one: each static is kept by name (file, function, name; `STATE_KEEP` lines in the code), a pointer as the named
place it points into, and the sound's part (driver, PSG registers, the voice playing, the CD track's place, the volumes) is
sent again from the state. A static added since the state was taken keeps its start value (the log names it); one whose size
changed is not taken (the log names it).

```bash
RONDO_STATE=$PWD/build/compare/states/port/FILE.rstate PORT_SAVEDIR=/tmp/scratch build/native/macos/rondo.app/Contents/MacOS/rondo
```

Headless with the lockstep record: add `--headless --updates N --input FILE` and `RONDO_DEV_RECORD=FILE` as usual.

**Original**: paltrace's script line `load FILE` (then the rest of the script: `record`, `press`, `wait`, `video`...), or
`tools/rondo/pceplay/pceplay.sh FILE` to play on from it.

```bash
printf 'load %s\nrecord /tmp/orig.rec\n' "$PWD/build/compare/states/pce/FILE.state" > /tmp/s.txt
/tmp/paltrace --core ../rondoofblood/tools/toolchains/pce/mednafen_pce_libretro.dylib \
  --cue "../rondoofblood/references/Akumajou Dracula X - Chi no Rondo (Japan)/Akumajou Dracula X - Chi no Rondo (Japan).cue" \
  --system ../rondoofblood/build/rondo/system --script /tmp/s.txt --frames 600
```

A port state and an original state are not the same moment to the frame: Jeff takes them by hand. To compare at one place,
take the pair from the two indexes (same mode, stage, section and entry, the position close), run each from its state, and
line the two records up by the game's own frame tick and random bytes, as the lockstep tools do.

## Catalog

Jeff names what each state is when he takes it; the line goes here with the index's values.

### The original, before key 1 (build/compare/states/)

Read from each state with paltrace (`load`, then `ram`), 2026-12-05. All are the file menu (mode 4) on Jeff's 100% save,
Richter, health 0 (no stage played yet).

| File | Mode / page | Stage `$2081` | What |
|---|---|---|---|
| `menu.state` | 04 / 01 (PAGE_OPEN) | 02 | the file menu opening |
| `map.state` | 04 / 0C (PAGE_MAP) | 02 | the stage map |
| `menu2.state` | 04 / 07 (PAGE_CHARACTER) | 00 | the character page |
| `s0menu.state` | 04 / 07 (PAGE_CHARACTER) | 00 | the character page |
| `s1menu.state` | 04 / 07 (PAGE_CHARACTER) | 00 | the character page; `pce.sav` (Jeff's 100% save) was dumped from it |

### The port (build/compare/states/port/)

None yet.

### The original (build/compare/states/pce/)

None yet.
