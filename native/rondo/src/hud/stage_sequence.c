/*
 * stage_sequence.c: the stage's opening sequence (the record's stage_sequence.c): a count stepped each frame that starts
 * the scripts and lists of the stage's opening and the score blend.
 */
#include "data/hud_tables.h"
#include "hud/hud.h"
#include "hud/hud_internal.h"
#include "system/channels.h"

#define SEQUENCE_LAST 0x1A              /* the count at which the sequence starts again */
#define SEQUENCE_ENDING 0x11            /* the count at which the score blends begin */
#define FIRST_SLOT 2                    /* the script slots the sequence's two scripts start in */
#define SECOND_SLOT 0x0B
#define SCRIPT_KIND 4
#define LIST_CHANNEL 2
#define LIST_KIND LIST_KIND_ONCE
#define LIST_ADDS_FLAG 0x80             /* a list with this bit is the base list plus the sequence's flag */
#define LIST_BASE 0x64
#define PAUSED_GAME_BIT 0x01

/*
 * @routine 024E:6ED StepStageSequence
 * WHAT IT DOES: Steps the stage's opening sequence one count: at the last count ($1A) it starts again with the blend
 * flag toggled; on an even count it starts the count's two script slots, sets a sprite frame and starts the count's
 * list; at count $11 it starts the score blends (or, with the flag set, the stock and the score added).
 * HOW: The count is SEQUENCE_COUNT. The tables of scripts, frames and lists are by half the count (hud_tables.h). An odd
 * count other than $11 does nothing.
 */
WaitRun stage_sequence_step(void)
{
    unsigned count = SEQUENCE_COUNT;

    if (count == SEQUENCE_LAST) {
        g.paused &= (uint8_t)~PAUSED_SEQUENCE;
        SEQUENCE_COUNT = 0;
        SEQUENCE_FLAG = !SEQUENCE_FLAG;
        if (SEQUENCE_FLAG)
            g.paused &= (uint8_t)~PAUSED_GAME_BIT;
        return WAIT_DONE;
    }
    SEQUENCE_COUNT++;
    if (count & 1) {
        if (count != SEQUENCE_ENDING)
            return WAIT_DONE;
        if (!SEQUENCE_FLAG) {
            SCORE_BLEND_ON = 1;
            stage_score_state_clear();
            score_blend();
        } else {
            SCORE_BLEND_ON = 0;
            stock_blend();
            score_add_blend();
        }
        return WAIT_DONE;
    }
    {
        unsigned step = count >> 1;
        uint8_t list;

        script_slot_start(FIRST_SLOT, SCRIPT_KIND, hud_sequence_first_script(step));
        script_slot_start(SECOND_SLOT, SCRIPT_KIND, hud_sequence_second_script(step));
        g.objects[FRAME_OBJECT_NEXT].frame = hud_sequence_frame(step);
        list = hud_sequence_list(step);
        if (list == 0)
            return WAIT_DONE;
        if (list & LIST_ADDS_FLAG)
            list = (uint8_t)(LIST_BASE + (SEQUENCE_FLAG ? 1u : 0u));
        list_channel_start(LIST_CHANNEL, LIST_KIND, list);
    }
    return WAIT_DONE;
}
