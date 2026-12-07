/*
 * frame_list.h: an animation list, as the tables give one: pairs of how many frames to hold and the frame to show, a hold of 0
 * ending it (StepObjectFrames, object/object.c object_play_list). A FrameList names the list's pairs and their count: the
 * pairs before the end mark (a hold of 0, which the list does not hold: a step on the mark ends the list), as tools/tablegen
 * tg_frame_list prints them. NULL is a list a table has none of.
 */
#ifndef RONDO_FRAME_LIST_H
#define RONDO_FRAME_LIST_H

#include <stddef.h>
#include <stdint.h>

typedef struct FrameHold {
    uint8_t hold;                       /* frames to hold it; 0 ends the list */
    uint8_t frame;
} FrameHold;

/* A list's pairs and their count. The tables hold each as a one-element array of this, so a FrameList (a pointer to it) is what
   an initializer names and a table with no entry for a list holds NULL. */
typedef struct FrameListData {
    const FrameHold *pairs;
    unsigned count;                     /* the pairs before the end mark: a step of this ends the list */
    /* The pairs the original reads after the end mark on a carried step (the stage 4 secret boss's list 0, the stage 14 dragon's fall
       list): step count + 1 + i is past[i]. NULL and 0 for every other list. */
    const FrameHold *past;
    unsigned past_count;
} FrameListData;
typedef const FrameListData *FrameList;

#endif
