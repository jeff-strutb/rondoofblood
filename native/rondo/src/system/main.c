/*
 * main.c: Rondo of Blood on NativePCE. update runs 60 times a second, each one a video frame of the original
 * (docs/rondo/native/FRAME.md); draw sends the picture the frame left (video/video.c). The game's own work is in the
 * areas under src/.
 */
#include "audio/audio.h"
#include "data/data.h"
#include "npce/npce.h"
#include "system/dev_log.h"
#include "system/dev_record.h"
#include "system/dev_start.h"
#include "system/dev_state.h"
#include "system/dev_trace.h"
#include "system/frame.h"
#include "system/start.h"
#include "video/view.h"
#include "video/video.h"

static void init(void)
{
    data_load();
    video_init();
    audio_init();
    game_start();
}

static void one_update(const npce_input *input)
{
    static uint32_t updates;

    input = dev_trace_input(input);     /* a recorded run's pads in place of the player's, when RONDO_TRACE_INPUT asks */
    dev_sub_step(++updates);            /* RONDO_DEV_SUB_STEP, a development aid */
    dev_state_update(input);            /* save states (key 1, RONDO_STATE) and invincibility (key 9), a development aid */
    frame_update(input);
    dev_record_frame();                 /* the lockstep record, when RONDO_DEV_RECORD asks for it */
}

static void update(const npce_input *input)
{
    one_update(input);
    if (dev_trace_fast_start())         /* RONDO_TRACE_FAST: a recorded run played as fast as it runs, a development aid */
        while (dev_trace_fast_more())
            one_update(input);
}

static void draw(float between)
{
    (void)between;
    video_draw();
}

int main(int argc, char **argv)
{
    static npce_game game;

    dev_log_open();

    game.title = "Rondo of Blood";
    game.id = "rondo";
    game.update_hz = 60;
    game.window_aspect = (float)VIEW_WINDOW_WIDE / VIEW_WINDOW_HIGH;  /* the joined stages' wide view (video/view.h); the others stand in the middle of it */
    game.init = init;
    game.update = update;
    game.draw = draw;
    game.music = audio_music();
    return npce_run(&game, argc, argv);
}
