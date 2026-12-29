/*
 * world_music.h: a joined map's music as he walks from one of its stages into another: one piece goes out before the next comes in, and
 * the stage's track goes on from where he left it when he comes back.
 */
#ifndef RONDO_WORLD_MUSIC_H
#define RONDO_WORLD_MUSIC_H

#include "data/stage_id.h"

/* A stage has begun, and its music with it. */
void world_music_starts(StageId stage);
/* He is in `stage` from here on: its music is what is to be heard. g.cd_track is its track already. */
void world_music_goes_over(StageId stage);
/* A frame of his play. */
void world_music_frame(void);

#endif
