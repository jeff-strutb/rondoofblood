# The frame and the waits (stage 5, for the whole game)

Settled by the stage 5 core session from PLAN decision 4 ("each wait is an explicit state"), the PLAN's section "How the
conversion is shared" ("each `update` is one video frame of the original; a wait returns from `update`; the routine
resumes from its saved state on the frame its wait runs out") and Aladdin's tasks (`aladdinsvhc/native/aladdin/src/system/task.h`).
Read from `src/rondo/system/interrupt.c` (`FrameInterrupt`, `full_frame`, `LateFrame`) and `video.c`
(`WaitVblankDisplayOff`). Nothing built or run. **Every choice below follows the plan; none departs from it.** Everyone
who converts a routine follows this file.

## 1. What the original does in a frame

The game is not a main loop: `KernelStart` ends in `KernelIdle`, a jump to itself, and the whole game runs inside the
vertical blank interrupt (`interrupt.c:288`). Each vertical blank, if the last frame's logic has finished (`zFrameBusy`
is 0), `full_frame` (`interrupt.c:148`) does, in this order:

1. count the frame (`zFrameCount`), mark the logic busy;
2. **video**: the colour encoder's control from `zVideoMode`, the screen's horizontal timing, the frame's raster effect
   (`RasterStart`: the first compare line and the bands' tables), the display control (with the display-delay count),
   the first band's scroll;
3. **logic**, with interrupts on: the overlay's entry 1 and entry 0 (`$8003`, `$8000`), the sound driver's tick
   (`SoundFrameTick`), the pad (`ex_joysns`), the random numbers (`$5A9A`, which is `NextRandom`), `FrameModeDispatch`
   (one handler for `zGameMode`), and the overlay's entry 0 again;
4. the sprite table's copy is asked for (the DMA that runs at the next blank); the busy mark is cleared.

If the logic is still running when the next blank arrives, `LateFrame` (`interrupt.c:113`) keeps only video and the
sound tick up, and that frame's logic is lost. A routine that waits for the blank (`WaitVblankDisplayOff`, `video.c:139`:
clear the status, spin until the interrupt has seen a blank) is exactly that case: **the spin runs inside the logic of
frame k, the blank of frame k+1 comes, only its video and sound run (`LateFrame`), the spin ends, and the routine goes
on in the rest of frame k's handler.** So a routine that waits for the blank resumes after one frame, and the frame
it waited through has no logic of its own (no dispatch).

354 routines have a `WAITS:` header that is not "no" (`waits.csv`); almost all wait through `ResetGameState` or
`ClearScreenState` (the one blank wait), or on the drive or the ADPCM unit, which the native game does not have (below).

## 2. `update` and `draw`

```c
static void update(const npce_input *input)
{
    frame_start(input);          /* the video half of the interrupt, and the pad  */
    if (frame_waiting())         /* a wait is running: LateFrame's frame            */
        frame_resume();          /*   count it down; on its last frame, go on       */
    else
        frame_logic();           /* overlay entries, FrameModeDispatch, overlay 0   */
    frame_end();                 /* the sprite list is complete                     */
}

static void draw(float between) { video_draw(); }     /* everything the picture is, from g and the video state */
```

- **`frame_start`** is the vertical blank's game work, at the start of `update`: the frame count, the video half of
  `full_frame` (its values go into the video state that `draw` reads: the screen's width and borders from `zVideoMode`,
  the display-delay count and so whether the display is on, the raster effect's line arrays, band 0's scroll), then the
  pad: `g.pad_held` and `g.pad_pressed` from the `npce_input` (`ex_joysns`'s result, converted once, in `system/pad.c`).
  The sound driver's tick is **not** here: the driver is music code on the audio thread (`audio/audio.h`), as its own
  header says; `audio_update()` is called once at the end of `update`.
- **`frame_logic`** is steps 3 of section 1 minus the sound tick, the pad and the random numbers: the scene or stage
  overlay's two entries (as the functions of the code that owns the scene or stage), `frame_mode_run()` (the dispatch),
  and the overlay's entry 0 again. `NextRandom` is not a frame step in the native game: it is called where the game wants
  a number, and `random[]` is advanced once per frame in `frame_logic` as the original does (`g.random`), because the
  game's own routines read the generator's state.
- **`draw`** only reads. It sends, in this order: `npce_screen_set`, the palette's changed entries (`npce_palette_write`),
  the changed tile and map ranges of video memory (`npce_tiles_write`, `npce_map_write_pce`), `npce_layer_set(0)` with the
  scroll of band 0 and the layer on or off, the raster arrays (`npce_lines`), and `npce_sprites_set(0)` from the sprite
  list. `between` is not used (the game draws no interpolated frame).
- The sprite list `frame_logic` builds in update k is the one `draw` k shows, together with the scroll of update k: the
  same pairing the original has (its list is copied at the end of frame k and shown from blank k+1, with the scroll
  written at the start of frame k+1).

**The order of the work inside `update` is the original's order and is kept**; the audio and the picture are the
engine's threads.

## 3. Waits

A wait is an explicit state. There is **one logic thread** (the mode handler: nothing else in Rondo is a task), so there is
one wait at a time and the state is small.

```c
typedef enum { WAIT_DONE, WAIT_ON } WaitRun;     /* system/wait.h */

WaitRun wait_frames(unsigned frames);   /* the running routine waits `frames` updates (1 is the blank wait) */
```

- **Shape of a routine that waits**: it keeps where it stopped in a `static` resume point of its own file
  (`static uint8_t at;`, 0 on entry), never in locals across a wait, and returns `WAIT_ON` to its caller when its wait
  has begun or is running; its caller returns `WAIT_ON` too, up to the mode handler. When the wait runs out the next
  `update` calls the mode handler again; each routine on the chain is entered from its top and goes on from its own
  `at` (as Aladdin's `task_enter`).

```c
WaitRun ResetGameState(void)       /* @routine 0046:375 ResetGameState */
{
    switch (at) {
    case 0:
        display_off();                       /* what WaitVblankDisplayOff did before the spin */
        at = 1;
        return wait_frames(1);               /* the blank wait */
    case 1:
        at = 0;
        /* the rest, once the blank has come */
        return WAIT_DONE;
    }
}
```

- **What `wait_frames(n)` does**: marks the thread waiting for `n` more updates. In each of those updates `frame_start` runs
  (video and pad) and `frame_logic` does not (the original's `LateFrame`); in the last one the waiting chain is resumed
  by calling the mode handler, which runs to its end or to the next wait; that update runs no other dispatch. So a
  1-frame wait costs: the call's update (up to the wait), then one update that resumes it. This is the original's
  count.
- **Drive time** (reads, seeks, CD cues) is not waited for: a load is done when its call returns (NativePCE decision B).
  The routines that spun on the drive (`cd_read`, `cd_play`'s retries) have no wait.
- **The ADPCM unit**: a wait for the unit to finish is `adpcm_playing()` (`audio/audio.h`), the game's own count of the
  play's length in updates; the routine polls it each update through the same `at` and returns `WAIT_ON` while it plays
  (conversion guide section 6).
- **Waits of the game's own** (`g.wait_timer[]`, fade counters, a scene's frame counter): ordinary state counted in
  `frame_logic`; not kernel waits, nothing special.
- **`KernelIdle`, `wait_interrupt`** (a wait for any interrupt): gone, `update` is the interrupt.
- A routine in a native file that **calls** a waiting routine takes `WAIT_ON` and returns it after saving its own `at`;
  no routine keeps a wait in a local or on the stack.

## 4. What is gone, and why it does not change the game

- **Slowdown**: the original drops a frame's logic when the logic is longer than a frame (`LateFrame`). The native
  `update` always finishes in its frame, so the game never slows (PLAN section 1.4); nothing measures where the original did.
- **Raster interrupts**: the compare lines and the per-band writes are arrays filled in `frame_start` (and by the effect
  routines as they run each frame) and sent in `draw` with `npce_lines`; the line is the compare less 64 (`api.md` 3.6).
  One effect that changes its table in the middle of a frame by the line the beam is at is a design question for its
  converter; none is found on the way to the title.
- **The mapper and the overlay's banks**: each scene's and stage's code is a function; "the overlay mapped at `$8000`" is a
  table of function pointers chosen by the scene or stage (PLAN section 3).
- **The video controller's read side** (`MARR`, the status's overflow and collision bits): the game's own copy of video
  memory (`video/vram.c`) answers reads; `npce_sprites_events` where the status was used (none on the way to the title).

## 5. Video, in one page (`src/video/video.h`)

- **Video memory is the game's own array** of 32,768 words (`vram`), the original's layout (map words from word 0, tiles
  from word `$1000`; the sprite cells above). The routines that wrote it by address write it by address:
  `vram_write(addr, words, n)`, `vram_fill(addr, word, n)`, `vram_read(addr)`; each marks the written range changed.
  `draw` turns each changed range into `npce_tiles_write(tiles, addr/16, ..., PLANAR)` and `npce_tiles_write(cells, addr/64,
  ...)` (both views of the same words), and the map words into `npce_map_write_pce`. The layer is 64 x 64 words
  (`ClearScreenState` fills `$1000` words with tile `$110`).
- **The palette** is a 512-entry shadow; `palette_write(first, count, words)` marks it; `draw` sends the changed runs.
- **The sprite list** is `sprite_list[64]` (`satb_*`), sent whole with `npce_sprites_set(0, list, n)`.
- **Screen**: width from the timing registers of `zVideoMode` (256, 341 or 512 pixel clock; width as `HDR` says), 240
  lines, the display-delay blank.

## 6. The harness and waits

The harness's waiting-routine check ("from wait to wait") is not built (README, "Not done"); for a waiting routine the
case runs the routine's pieces between waits: the native routine is driven with `wait_frames` answered, one call per
resume, and the case compares at each return. The adapter says so in its header.
