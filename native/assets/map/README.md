# The castle map

Every room of the game on one map, as one castle: a picture of where Richter is at every point from the Prologue to
Dracula's throne room. It is a study for a map screen; the game does not use it.

| File | What it is |
|---|---|
| `castle.webp` | the painted map, a third of full size (12,966 x 3,133) |
| `castle_route.webp` | the same with the way through and the stage names: gold for stages 1 to 8, blue for 2' to 5' |
| `layout.png` | the rooms alone on a plain ground, with the links between stages |
| `layout_castle.png` | the castle's end of that |
| `tools/` | what makes them |

The rooms are the game's own art, unchanged. Everything round them (sky, moon, mountains, woods, cliff, sea, castle) is
painted by `tools/paint.c`. At full size, one pixel is one pixel of the game and the map is 38,900 x 9,400; that picture
is about 90 MB, so it is made, not stored.

## Making it again

It needs the native game's assets (`native/rondo/tools/extract_assets.py`), NativePCE beside this checkout, CMake, Ninja
and a C compiler, and Python 3 with numpy, scipy, Pillow and OpenCV. The names are set in Luminari, which macOS has.
From `native/assets/map/tools`:

```sh
NPCE_ROOT=../../../../../nativepce python3 dump_rooms.py    # the rooms, from a patched copy of the game
python3 make.py layout                                      # the rooms alone
python3 make.py scenery                                     # the painting, full size and a third
python3 make.py look 5 18200 -3800 9600 5200 route          # one view at a fifth, in map coordinates
python3 doors.py                                            # where every stair, pit, door and gate leads
python3 place.py                                            # where every room is, and which overlap
```

Everything goes to `build/rondo/map/`. Stored pictures are copied from there by hand. `layout.png` is the arrangement as
it was settled: the same as `make.py layout` gives but for a few specks of cloud over the bridges of 5', since cleared.

| Tool | What it holds |
|---|---|
| `rooms.py` | the list of rooms, how to read them, and how the rooms of one stage fit together |
| `prepare.py` | each room made ready: backdrops completed, skies and sea cleared so that the painting shows through |
| `place.py` | **where each stage is on the map** |
| `layout.py`, `route.py` | the plain picture; the route, its arrows and the names |
| `scene.py`, `castle_parts.py` | the land's outline, and every wall, tower, stair, bridge and tree, with coordinates |
| `paint.c` | how each of those is painted, a pixel at a time, with the moon as the light |

To move a stage, change `place.py` and look at `make.py layout` first. Then the pieces of `castle_parts.py` near it have
to follow: the passages take their ends from the rooms, the walls and towers have fixed coordinates.

## Reading the rooms

- **Do not stitch screenshots.** A room is a grid of screens, each 32 x 32 cells, and the native game holds the whole grid,
  the tiles and the colours once the room is loaded. `mapdump.c` writes those out from one drawn picture, so a room comes
  out whole, exact, and without sprites or the status bar. The development starts (`RONDO_START_STAGE`, `_SECTION`,
  `_ENTRY`) reach any room without playing to it.
- **Wait for the fade.** The colours are black at first. The 200th picture is late enough in every room.
- **Some sections load only part of their colours** and rely on what the section before left. `palettes()` in `rooms.py`
  says whose to take for the six rooms this concerns.
- **A room is not a section.** One section's screen map holds several rooms that are not next to each other in the game.
  The entries (first screen, camera limits) say which screens make one room.
- **Backdrops are short.** The game repeats them by scrolling, so on the stored map some run out part way along a room;
  `prepare.py` repeats them by hand, room by room.
- **The pink cell in 4' is right:** it is the game's, not a wrong colour.

## Where rooms lead

- Inside a stage the placement list says it all: the stairs, pits, doors and gates are objects, and their argument is the
  entry they lead to. With both ends known, two rooms can be set against each other to the pixel. `doors.py` lists them.
- **Between stages the game says nothing.** There is a cut. What it does give is which way Richter faces when a stage opens:
  **5, 7, 8 and the bosses of 5 and 7 open facing left, every other stage facing right.** An arrangement that ignores this has him
  walking out of one side of a room and in at the wrong side of the next.
- 5 and 5' open on the same harbour (same camera mode, same raster effect), one walking left and one right.

## The arrangement

| From | To | How |
|---|---|---|
| Prologue | 1 | the road into the town |
| 1 | 2 | the road over the valley to the castle; 2 opens in its gardens, so 2 is the way in, level with the town |
| 2 | 3 | stairs down from the boss, then under the first hall of 3, which is entered from its left |
| 3 | 4 | both ways out lead to the one boss: a stair and a tunnel from the far left of the candle hall, a stair from the right |
| 4 | 5 | along to the sea tower, down it, out along the harbour wall past the ship, up to the pier at its bow |
| 5 | 6 | back off the ship by the quay, and up the same tower |
| 6 | 7 | over the roof of 6 and onto the ramparts: 6 ends on its right, 7 opens facing left |
| 7 | 8 | straight on, left, to the throne room at the top of the castle |
| 1 | 2' | down under the town, then the boss |
| 2', 3' | 3', 4' | straight on each time: aqueduct, caves, rapids, all inside the cliff under the road |
| 4' | 5' | steps down to the docks at the cliff's foot |
| 5' | 6 | the tall tower from the water to the top |

**The links between stages are made up**: the road, the stairs, the tunnel, the harbour wall, the quay, the towers, and the
outside of the castle. Everything inside a stage is as the game has it. Exits that cross to the other route's boss or
stage have only a written sign, because drawn lines for them cross everything else.

What made it work, after two arrangements that did not:

- **Settle the rooms alone first.** With nothing painted, a link that makes no sense shows at once, and moving a stage costs
  nothing. Painting before that meant painting twice.
- **One castle, stacked.** Stages laid out in a line in play order are easy to follow but make two castles joined by long
  invented corridors. Stacked and folded back on itself, the route stays short, and its lines cross only inside
  the sea tower, which both ways climb.
- **Put each stage where its picture says it is.** The ship has to have open sea round it and nothing over it. The gardens are
  in front of the castle. The clock tower and the throne room are the top.
- **The alternate route sets the width.** Laid end to end under the road it is as long as the country between town and castle.
- **A link should be a thing:** a stair, a bridge, a quay. Where a line had to pass the ship, a lamplit harbour wall reads better
  than a tunnel under the sea.

## The painting

- **Do not fill the world with the game's tiles.** The first filled map did, and repeated itself everywhere: the tiles are made
  for one screen, and the map is 150 screens wide.
- **What matches the game's art is flat steps of tone**, not smooth shading: noise and light give one number, and that
  picks from a ramp of seven to nine colours. Clouds, rock, water and stone all work this way.
- **One light.** Every wall, roof and crack takes its bright side from where the moon is. Most of the unity comes from that.
- **Each region has one colour** so that a small copy still reads: red over the burning town, green valley, violet keep, grey
  cliff castle, purple sea.
- **The rooms stay the brightest and sharpest things.** A dark edge round each, stone for built rooms and shadow for caves,
  sets them into the wall. Rooms open to the sky have their own sky cleared, and their ends faded.
- **Painting by position, not by brush,** means any view can be made at any size in a second or two, and the whole in under a
  minute. Look at small views, then at 1:1; mistakes that a small copy hides (a stair ending in the air, a roof half behind
  a room) are plain at 1:1.
- **Sort anything that comes from a Python `set`** before drawing it. The order changes from run to run and, where two edges
  overlap, so does the picture.
