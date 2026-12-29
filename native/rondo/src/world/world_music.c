/*
 * world_music.c: the music from stage to stage of a joined map (world_music.h). The original stops one stage's music, loads the next stage
 * and starts its music; here he walks across, may turn round on the way, and hears one piece at a time.
 */
#include "audio/audio.h"
#include "system/dev_state.h"
#include "system/stage.h"
#include "world/world_music.h"

#define OUT_FRAMES 57                   /* a piece is gone in so many: three of the driver's for each step of its fade */
#define NEXT_FRAMES 48                  /* and the next one comes in at its last breath */
#define MS_OF(frames) ((frames) * 1000u / AUDIO_UPDATE_HZ)

static StageId heard, wanted;           /* whose music plays, or is going out; and whose is to */
STATE_KEEP(heard);
STATE_KEEP(wanted);
static uint8_t going_out;               /* the frames until the next one comes in; 0: none is going out */
STATE_KEEP(going_out);
static uint64_t track_left_at;          /* where in its track he left the first stage */
STATE_KEEP(track_left_at);

void world_music_starts(StageId stage)
{
    heard = wanted = stage;
    going_out = 0;
    track_left_at = 0;
}

void world_music_goes_over(StageId stage)
{
    wanted = stage;
}

/* The stages past the first have the sound driver's own music until their fights, the first one a track of the disc. */
static void goes_out(StageId stage)
{
    if (stage.secret) {
        sound_fade_music_in(OUT_FRAMES);
    } else {
        track_left_at = music_track_place();
        music_track_fades(MS_OF(OUT_FRAMES));
    }
}

static void comes_in(StageId stage)
{
    if (stage.secret) {
        stage_music_enter();
    } else {
        music_track_goes_on(track_left_at, MS_OF(OUT_FRAMES));
    }
}

void world_music_frame(void)
{
    if (going_out == 0) {
        if (!stage_equal(heard, wanted)) {
            goes_out(heard);
            going_out = NEXT_FRAMES;
        }
        return;
    }
    if (--going_out == 0) {
        heard = wanted;                 /* he may have turned round meanwhile: then it is the same one again */
        comes_in(heard);
    }
}
