# The live castle

The whole castle running at once, and a zoom from Richter out to all of it. It is a proof of concept for Rondo of Blood
Remastered, kept apart from it: `build.py` patches a copy of `native/rondo` under `build/`, and the game itself is not
changed. The painting round the rooms is [the castle map](../assets/map/README.md), and is a work in progress.

[`teaser/rondo_teaser_720p.mp4`](teaser/rondo_teaser_720p.mp4) shows it in 22 seconds.

## What it does

- **Tab** (or the right stick pressed, the right trigger, or the pad's top button) zooms out a step: the rooms around, a
  few dozen rooms, the castle from top to bottom. A fourth press goes back. **Esc** (or the left trigger) goes back at once.
- **P** lets the game go on while it is seen from afar; otherwise it waits and the arrows or sticks pan. The wheel zooms.
- **In normal play the window is full**: the game's own scenery and enemies out to 64 pixels past each side, then the castle
  past the room's walls. Menus and scenes keep their black bars.
- **483 screens in 87 rooms run all the time**, at 60 a second, whether Richter is there or not. Rooms of bosses stay empty.

## How

| File | What it holds |
|---|---|
| `build.py` | the patched copy, built twice: the game, and the helper it starts |
| `world.c` | the view and the zoom, the painting at seven sizes, the live rooms put on it, the picture to the window |
| `world_worker.c` | a helper: eight processes, each running about 60 screens' objects through the game's own code |
| `world.h` | what the game and its helpers share: each screen's objects as small pictures |
| `world_video.inc` | the game's picture drawn in software, so that it can be zoomed and go past its sides |
| `world_raster.inc`, `world_stream.inc` | the per-line effects and the streamed map, for that |
| `world_horse.inc` | the half of the stage 1 horses that the original never shows |
| `gen_rooms.py`, `gen_levels.py` | the list of rooms, from the castle map's tools; the painting at each size |
| `dev_start.c` | starts in any room (`RONDO_START_STAGE`, `_SECTION`, `_ENTRY`) |

## Building it

It needs what the castle map needs, and its full-size painting:

```sh
(cd native/assets/map/tools && python3 make.py scenery)    # build/rondo/map/castle_full.png
python3 native/world/build.py                               # build/rondo/world/app/rondo.app
```

It has been built and run on macOS only. The painting at its seven sizes takes 1.4 GB on disk.

## Checks

| | |
|---|---|
| `checks/same.py OUT STAGE ...` | the software picture against the engine's, pixel for pixel: 700 of 700 the same in stages 0, 2, 8 and 10 |
| `checks/fit.py` | every room started, and its live picture compared with the map at the same place |
| `checks/record.sh`, `looks.py`, `one_room.py` | unattended recordings; pictures of places; a room zoomed out |

The recorded run `richter` plays through it the same as through the port: its trace of 159,703 logic frames is byte for byte
the port's.

## Known limits

- The enemies seen from afar are the helpers' copies, not the ones Richter meets: a kill near him does not show in them.
- In the Prologue's first second the wagon's tail shows at the right edge.
- The pad, the wheel and panning have not been tried by hand.

## The teaser

```sh
python3 tools/rondo/runs.py check richter                   # the recorded run's pads
native/world/teaser/film.sh FILM                            # the shots, about 9 GB
cd native/world/teaser
python3 teaser.py FILM MASTER.mkv                           # captions and cuts
python3 sound.py SOUND.wav
./export.sh MASTER.mkv SOUND.wav                            # 1080p, and 720p under 10 MB
```

The footage is the recorded run; the bytes, assembly and C on screen are `RichterClimbAttack` and `RichterClimbStepSpeed`,
read from the disc and the sources as it renders. Filmed again it comes out the same, but for where the
enemies of the far rooms stand: the helpers run free until a shot starts. The music is stage 1's own track, 140 beats a minute, with the cuts on its
bars. The captions are set in Cinzel and Montserrat, which have to be installed in `~/Library/Fonts`.
