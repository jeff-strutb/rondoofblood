# Singular world format

Build with CMake, C++17 and SDL3 from the repository root with the extracted C tables in native/rondo/gen.
The importer needs the NativePCE headers and the audio mixer uses its source.
The build also expects the extracted CD tracks and ADPCM banks in native/rondo/assets. Set NPCE_ROOT in CMake if the
checkout is outside the default sibling directory.

```sh
cmake -S native/singular -B build/singular
cmake --build build/singular
ctest --test-dir build/singular --output-on-failure
./build/singular/singular
```

The executable loads stage1.world and player.atlas beside the binary.
Use the arrow keys to move, Up and Down at stair marks, Space to jump, X to attack,
Up and X to use the equipped subweapon, C for an item crash, Tab to toggle live overview, R to restart and Esc to quit. The simulation
advances at 60 ticks per second. Play uses 400 by 224 logical pixels and
integer display scaling. Both views sample the same map and actor.

## Sound

The build reads the route keys in disc_data and the CD track manifest.
It packages two FLAC tracks and three ADPCM banks beside the executable.
NativePCE mixes the tracks, synthesized music and sampled effects. Both
views share that mix. The game selects the boss track when the gauge
activates and starts the clear music when the reward appears.
The soundtrack test runs the lower route with a headless mixer and checks
the cue order and PCM output. Individual effects are still being connected.

## Connected Stage 1

stage1.txt compiles to a 4096 by 960 pixel map. Seven stair paths and the
player start are in its event list. The street ends at X 1024 and the town
ends at X 2048. The gate has an open passage under its lintel. Three
town records describe the first corridor objects again. The compiler
checks their translated position and behavior before retaining one set.
The connected map omits the last decorative red tree at the courtyard
entrance and stores 136 source records. The courtyard begins at X 3328.
The compiler draws a 160 by 224 pixel approach to the courtyard with
a low round arch, a grey turret, paving, animated fire and clouds.
The approach shares the corridor fire palette cycle. Beyond the last
visible source column of each courtyard plane, the compiler extends the
sky and wall for widescreen and overview. The original terrain stays in place.
The lower gate leads to the shaft. Rising and falling platforms connect the entrance to the upper bridge. The bridge boss has a 192-frame velocity history shared by 22 segments.
The route test starts in lower town with a fixed inventory and checks
the silent transfer, platform ride, jump, bridge fight and reward collection.
The courtyard test walks from X 3250 through the arena lock, checks the
36 changed cells, exercises live combat and checks restoration on restart.
The boss, its two claws, projectile families and gauge have separate
frame comparisons against the C routines. Five controlled inventory tests
follow the fight through defeat and reward collection using player inputs.

The play loop handles street lights,
candles, item drops, the street walker spawner, town guards and bouncing
blocks. Hold Up during descent to catch ordinary stairs. Down and Jump
on a stair check the ground below for a valid drop. Six town wall
sections use the source tile scripts for intact and broken scenery.
Their collision changes persist until restart. The atlas compiler resolves
the original character and town uploads. The atlas includes RGB palette
cycles for hit reactions and invincibility. All actors share the map
camera. The logical gameplay scroll controls activation even in overview.

When a fall crosses a former room boundary, the camera follows the
player at the bottom of the view. The raft test checks visibility, camera
displacement and foreground priority through the fall into lower town.

The traversal test uses movement and attack inputs to cross both joins in both
directions. The combat test checks attack timing, damage, collection,
backtracking and zoom. These are integration checks. Stage 1 still needs gameplay validation.

## Frame comparisons with the original game

CTest runs the original C game headlessly, then feeds the same inputs to
the connected map. Each line of a tests/*.pads file gives a decimal tick
count and a hexadecimal controller mask. The first tick is the first
controllable frame. The connected simulation advances its population and
random sequence through the original opening timing before that tick.
Only the test harness selects the original town entrance.

Eleven runs cover 3,989 frames across the street and town. They exercise
idle movement, wall contact, three random seeds for street combat, an
extended fight, stair traversal and the hidden town trigger. The checks
include Richter's fixed-point position and velocity, state, pose, whip,
inventory, score, random sequence, sound commands and selected objects.
The town run requires a thrown block to cross into the street. Once the
original room runs out of terrain, the comparison uses the original C
block routine on the connected grid to check vertical motion. The secret
run requires the hidden animation to appear and compares its position,
frame, step and timer.

Three stair runs check catching the stairs mid-attack, reversing after
landing and falling through when Up is released. The fall checks six
debris pieces against the original frame trace. On the final tick,
Richter reaches the lower town floor. The test uses the C camera routine
with the connected terrain for that vertical correction.

These scripts do not cover an uninterrupted Stage 1 clear, every object
handler or rendered pixels. The town camera can move across the former
boundary, and lights can remain active beyond the original removal range.
The two bosses keep independent encounter state. The overlap test checks
that activating another encounter preserves the first.

## Original routine comparisons

Run `(cd build/singular && ./compare)` from the repository root. This test links the
native C routines into a separate executable and compares their outputs
with the new simulation. It covers sampled button presses, jump entry,
air control, animation ticks, random number updates, walker slot selection,
all three Stage 1 breakable types, their debris, visible walkers, guards,
blocks, both heart sizes, score pickups and subweapon exchanges.
A set of 1,408 seeded input sequences checks fixed-point movement on
flat ground, near walls and ledges, and around a platform. Each comparison
runs for up to 512 ticks within the reference camera bounds.
Additional cases exercise floor and wall probes, crouching and turning,
whip frames, charge palettes, hit sparks, walker contact reactions and
the three concealed window encounters. The corridor tests cover the
multipart enemy, its three projectile paths, the flyer spawner, flight
motion and the delay between a whip hit and the first debris frame. The stair cases compare the original climb
handlers on all seven paths, including reversals, pauses, attacks, drop
checks and airborne landings with and without a whip swing. Knockback
landings use the original hurt routine. Drop tests sweep every pixel of
the seven stairs at three camera heights against the uncropped source.
Another 1,080 input sequences compare stair catches, jumps, drops and
whip timing frame by frame. The town tests strike each of
six breakable sections on the compiled terrain with other spawns disabled.
Three need two strikes. The tests check the intermediate opening and restart.
The middle-town tests compare the flying head's orbit, attack response,
damage, drops of liquid and fall with the source. The atlas resolves distinct
uploads for the roof, middle town and lower town before drawing any actors.
The lower-town tests compare all eight segments, their attack changes,
projectile trajectories and staggered deaths against the original routines.
A play test fights through both attack patterns using movement and whip inputs.
Raft comparisons cover contact boundaries, swing, bobbing, blocked piece
slots and all seven falling piece trajectories. The traversal test isolates
the raft on the compiled map and uses jumps to break it and land below.
The hidden Up interaction is checked at the edges of its activation range
and through its animation and input release.
The single-hit wall tests check tile changes, debris velocities, reward kind and
pickup delay. Food pickup tests cover every positive health value.
The potion tests cover all four frame phases through expiration. Colour
tests check each of seven player scripts for 1,024 ticks. Contact and whip
damage tests compare health, hit pause, immunity, flash and score for
walkers, barrels, serpents and large guards. Extra-life tests cover stock
values from 0 through 99. Ambient emitter tests check both directions
of scroll, timing and simultaneous particles.
The item selection comparisons cover all nine inventory values, heart
counts from 0 through 99, first use, occupied throw slots and stair input.
All seven ordinary subweapons use the source attack and animation tables.
Crash tests compare the player and active projectile positions for every
inventory value. Stopwatch comparisons cover the skip tables, the twelve
pieces with and without targets, and the end of both slowdown modes.
The arcing throw tests compare
the release, interrupted throws, repeated throws, deflection, flight and
expiration with the original routines. A separate street test starts
with the item equipped and breaks the first light on the descending arc.
Pickup comparisons run the original item and hit-test routines with
a controlled player hitbox. They cover motion, landing, pickup delay,
contact on both axes, translated coordinates, the heart cap, flicker and
expiry. Score tests include the floating marker, point limits and extra
lives. Exchanges cover both facing directions and all nine initial inventory
values. The HUD comparison checks the panel’s low bit plane and item selection
against the original stage tick for 600 frames. It covers all heart counts,
health changes and six-step score rolls. The C comparison captures sound commands before mixing. The walker
and block tests use a shared test floor and wall with controlled player
positions and hits. These checks cannot establish that
the full game issues the same inputs or events on the same frames.

Open verification work includes full movement and combat sequences,
camera movement, activation and the order of random
draws. Other enemies, hazards, secret routes, bosses, sound effects,
crash interactions with moving targets and finished joins are still pending.

## Source fixture

The build runs `mapc stage1-test.txt stage1-test.world`. This fixture packs
the three source rectangles side by side to test indexing. It does not
define playable connections. All six unique Stage 1 object streams are included. The nine source entries
share three of those streams in pairs. The 99 records cover 90 placed
objects (including 16 candle records), six scripts and three list actions.
Items spawned later by object code are not separate stream records.
World loading uses a seekable binary stream. The simulation reads generated gameplay tables.

## Compiler input

One directive per line, decimal fields, # comments.

- `size columns rows` sets the dimensions in 8-pixel tiles.
- `place level alternate secret layout column row resource first_id` translates the
  top left of a source bounding box to a world tile. Every cell in the
  rectangle is written, including empty source screens. Overlaps fail.
  Resource IDs are nonzero 24-bit keys for pattern and palette lookup.
  A nonzero first_id imports object streams for that placement. Zero
  requests geometry only. IDs increase in source order within a placement.
  The compiler subtracts the source box origin before translating to world
  pixels. Scripts and list actions span only their 256-pixel source row.
- `strip` takes the same fields as place followed by source tile X and Y,
  width in tiles and number of screen rows. It keeps 224 pixels per row,
  translating the terrain and stream coordinates with the background.
- `passage x y width height bank pattern` opens solid tiles matching the
  expected artwork. All four geometry fields use tile units.
- `start id x y` sets the player’s feet in world pixels.
- `stairs first_id` follows diagonal stair marks from each upper landing
  to its lower floor during compilation.
- `event id type x y width height behavior argument` adds a world event.
  Bounds are half-open pixel rectangles. A point occupies one pixel.
  Type values follow the Type enum in world.hpp.

## Binary version 11

All fields are unsigned little-endian 32-bit integers. The header holds
the four bytes SSGL, version, tile width, tile height, event count and graphics bank count.
Two row-major grids follow, each with width times height records.

1. Background cells hold resource, pattern, palette. Zero resource means
   unassigned. Pattern and palette index the resource’s graphics bank.
2. Terrain cells hold material, initial collision attribute, visible rows remaining
   and the result of a stair probe past the last visible row. Material
   combines the resource key in the high 24 bits with the original terrain
   kind in the low byte to retain independently mutable terrain.
   On cropped strips the row count includes the current tile. The probe
   result records whether the hidden rows block descent, require checking
   the last visible tile, or allow descent. Probes always read live
   terrain for visible tiles, independently of camera movement.

The next array holds events in order. Each record contains ID, type,
x, y, width, height, behavior, argument, resource, handler, slot, flags
progress, and the start and end of the logical scroll range for a
screen-bound spawner or water effect, followed by the world Y origin for
vertically wrapping effects and the source object family. The next four fields are
the destination X, feet, camera left and camera top for a silent door
transfer. All four are zero for ordinary events. Three counted lists of cell changes follow each
record. Each change stores the destination grid index, three background
fields and two terrain fields. The first list restores the concealed
scenery. Later lists apply successive breaks or the opening of a concealed window. Imported objects preserve the dispatch kind and start
argument. Script triggers preserve script number and target. Slot and
progress are source metadata, independent of runtime entity identity.
The file contains no source placement instructions.


Each graphics bank stores its ID, a counted RGB888 colour table and 2,048 patterns of
eight packed rows each, then counted lists of scroll bands, palette bands and tracks.
A scroll band stores left, exclusive right, top, exclusive bottom, repeat width,
maximum camera travel, rate in eighths, automatic speed in 1/256 pixels
per tick and eight wave offsets stored with a bias of 32768. The bands
end at the silhouette of the turret and the broken wall. Distances
are in pixels.
The importer converts source colours to RGB at build time. The renderer
draws the full actor list. Tests exercise 1,024 distinct colours and 1,024
actors on adjacent scanlines.
Each band contains its top and exclusive bottom in world pixels, first colour
index, count and colours. Backgrounds sample by row and sprites by anchor Y. A row contains
eight four-bit indices with the leftmost in the low nibble. Each track
contains target, index, ticks per step, sample count and samples. Colour and pattern
tracks use simulation ticks. Wave tracks use the supplied water phase. Vertical tracks select one of 16 pattern rows using the shaft scroll position.
World::animate updates the banks independently of visibility. The play loop
supplies the water phase from logical scroll, independent of zoom.

## Rendering

From the build directory, render the entire fixture or a world rectangle
to a binary RGB PPM file. The rectangle uses pixel coordinates followed
by output width and height. Optional final arguments set tick, water
phase and the logical play camera X. The default camera centres the
original 256-pixel view within the requested rectangle. The preview executable links only the world library.

```sh
./preview stage1-test.world full.ppm
./preview stage1-test.world opening.ppm 0 0 400 224 400 224 0 15 0
./preview stage1.world courtyard.ppm 3060 200 400 224 400 224 192 15 3132
```

The preview tool samples the background grid without actors. The source rectangles
include repeated scenery and offscreen material used for raster effects.
They are test inputs, not a connected playable layout. The game renders Richter in the same coordinate transform as the map.
The connected street uses the source skyline and riverbank scroll rates.
The panorama repeats the painted portion of each band beyond its original
viewing range. Zoom retains the play camera’s scroll sample. The HUD stays
in the play view while its counters continue to advance in overview.

## Activation

Activation indexes the loaded event array by X. Keep the array stable for
the lifetime of the session. Advance it using the logical gameplay scroll
once per simulation tick. The initial search includes 64 pixels behind
and 320 ahead. Returning to a position does not issue an active ID again.
Retire an ID only when it can become eligible on a later approach.

This produces candidate IDs. Remaining object behavior, progress flags, conditional
spawns and original full-walk-only list effects still need dispatch.
The Y interval currently assumes horizontal travel and a 256-pixel source
row. The fixture tests coordinate translation and activation independently
of a final traversable layout or renderer.
