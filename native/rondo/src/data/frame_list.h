/*
 * frame_list.h: an animation list, as the tables give one: pairs of how many frames to hold and the frame to show, a hold of 0
 * ending it (StepObjectFrames, object/object.c object_play_list). A list from the stage's banks holds the 128 pairs the original
 * could read from its start (its step is read at twice the step, in a byte), past its end mark too; one from an overlay image holds
 * the pairs to its mark (tools/tablegen tg_frame_list).
 */
#ifndef RONDO_FRAME_LIST_H
#define RONDO_FRAME_LIST_H

#include <stdint.h>

typedef struct FrameHold {
    uint8_t hold;                       /* frames to hold it; 0 ends the list */
    uint8_t frame;
} FrameHold;
typedef const FrameHold *FrameList;

#endif
