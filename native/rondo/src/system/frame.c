/*
 * frame.c: the frame (src/rondo/system/interrupt.c FrameInterrupt, full_frame and LateFrame) and the waits (FRAME.md).
 * The vertical blank's game work runs at the start of update; the logic after it; a wait saves its count and the
 * update it runs out in goes on with the logic chain from where it stopped.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "math/math.h"
#include "system/dev_log.h"
#include "system/dev_start.h"
#include "system/dev_state.h"
#include "system/dev_trace.h"
#include "system/fault.h"
#include "system/overlay.h"
#include "system/frame.h"
#include "system/mode.h"
#include "system/pad.h"
#include "system/start.h"
#include "system/state.h"
#include "system/wait.h"
#include "video/object_sprites.h"
#include "video/video.h"
#include "world/world.h"

static unsigned wait_left;              /* the updates the running wait still has to go (0: none running) */
STATE_KEEP(wait_left);
static uint8_t logic_at;                /* where the logic chain stopped (0 on a fresh frame) */
STATE_KEEP(logic_at);
static bool random_done;                /* this frame's random step has run */
STATE_KEEP(random_done);
static bool in_logic;                   /* a frame's logic has begun and not yet ended (the original's zFrameBusy) */
STATE_KEEP(in_logic);

WaitRun wait_frames(unsigned frames)
{
    wait_left = frames ? frames : 1;
    return WAIT_ON;
}

/*
 * @routine 0043:177 FrameInterrupt
 * WHAT IT DOES: A vertical blank. The count of blanks goes up and, with the pad read, the video is kept up: the
 * screen's timing, the frame's raster effect, the first band's scroll.
 * HOW: g.frame_count counts the blank as zFrameCount did; the pad is read from the game's input (system/pad.c) where
 * ex_joysns read it; the video half is video_frame_start. The sound tick is the audio thread's (audio.h).
 */
void frame_start(const npce_input *input)
{
    g.frame_count++;
    pad_read(input);
    video_view_latch();
    video_frame_start();
    world_picture_starts();             /* only here: another room's frame starts its own picture, not the joined one */
}

/*
 * @routine 0043:177 FrameInterrupt
 * WHAT IT DOES: The frame's logic, in the original's order: the overlay's entries 1 and 0, the random numbers, the game
 * mode's handler (FrameModeDispatch), and the overlay's entry 0 again. Each step is a place the chain can wait in.
 */
/* The random numbers' step, which the original made once a frame between the pad and the mode's handler. */
static void random_step(void)
{
    (void)next_random(&g.random);
}

static WaitRun frame_logic(void)
{
    WaitRun run;

    switch (logic_at) {
    case 0:
        run = overlay_per_frame(0);
        if (run == WAIT_ON)
            return run;
        logic_at = 1;
        /* fall through */
    case 1:
        run = overlay_per_frame(1);
        if (run == WAIT_ON)
            return run;
        logic_at = 2;
        /* fall through */
    case 2:
        if (!random_done) {
            if (g.game_mode == MODE_STAGE)
                dev_start_random();     /* a development start's seed, as the first stage frame begins (off unless RONDO_START_RANDOM is set) */
            random_step();              /* once a frame, between the overlay's entries and the mode's handler */
            random_done = true;
        }
        run = mode_run();
        if (run == WAIT_ON)
            return run;
        logic_at = 3;
        /* fall through */
    case 3:
        object_sprites_write();         /* the frame's last call: the sprite writer's bank is mapped for it, in every scene and stage */
        world_rooms_frame();            /* the joined map's other rooms in sight */
        break;
    default:
        /* `logic_at` is this function's own resume point (0 to 3, set above); the original has no table for it. Past 3 the frame's
           logic ends here, as after the sprites, and the next frame starts at resume point 0. */
        fault("frame_logic", "resume point", logic_at, 4);
        break;
    }
    logic_at = 0;
    random_done = false;
    return WAIT_DONE;
}

void frame_update(const npce_input *input)
{
    frame_start(input);
    if (pad_soft_reset()) {
        game_start();                   /* select newly pressed with run held: the card's soft reset, a game action */
        dev_log_frame(logic_at, wait_left);
        return;
    }
    if (wait_left != 0 && --wait_left != 0) {
        audio_update();
        dev_log_frame(logic_at, wait_left);
        return;                         /* a wait goes on: this frame's logic is lost, as LateFrame's was */
    }
    if (!in_logic) {
        in_logic = true;
        display_delay_count();          /* the display delay counts the game's frames, not a wait's updates */
        dev_trace_logic_begins();       /* the recorded run's test mode (off unless RONDO_TRACE_INPUT is set) */
    }
    if (frame_logic() == WAIT_DONE) {
        in_logic = false;
        dev_trace_logic_ends();
        dev_walk((uint32_t)npce_updates());
    }
    audio_update();
    dev_log_frame(logic_at, wait_left);
}

/* Power-on and the soft reset: no wait is running and the logic starts a frame afresh. */
void frame_reset(void)
{
    wait_left = 0;
    logic_at = 0;
    random_done = false;
    in_logic = false;
}
