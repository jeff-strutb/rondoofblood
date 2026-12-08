/*
 * stage1_sequence.c: kind $20 of stage 1's overlay: the object that runs the stage's opening, the scroll that follows it and the
 * boss's arrival (the record's ByState025AAEFC and its ten state handlers, in src/rondo/object/enemies_l8_st11.c, enemies_l8_st24.c
 * and enemies_l8_st27.c). Its state picks the handler (table $AF0E, read from the disc: ten entries). It is the object in slot
 * $10 the stage's other objects watch. The scroll bytes it moves are the second entry of the scroll's columns.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage1_boss.h"
#include "system/channels.h"
#include "system/stage.h"

#define SCROLL_B 1u                     /* the second scroll entry (the record's ScrollXLo+1 and the like) */
#define SCROLL_TIMER 5u                 /* the sixth: the byte the piece spawns are masked by */
#define SUB_MODE_BOSS_WAIT 5u
#define STAGE_REQUESTED_BOSS STAGE_ID(0, false, true, true)     /* zStageRequested $C0: the stage asked for as the boss's stage (a restart of the first secret stage) */

/*
 * @routine 025A:722 SetBossFixedFields
 * WHAT IT DOES: Sets the fixed fields of slot 0: the pad frames $10, frame 0 and the pad $40.
 * WAITS: no.
 */
static void set_boss_fixed_fields(void)
{
    PLAYER_PAD_FRAMES(&g.objects[0]) = 0x10;
    g.objects[0].frame = 0;
    PLAYER_PAD(&g.objects[0]) = 0x40;
}

/*
 * @routine 025A:77F SetTimerThenNextState
 * WHAT IT DOES: Sets the object's timer and goes to the next state.
 * WAITS: no.
 */
static void set_timer_then_next_state(Object *o, uint8_t timer)
{
    SEQUENCE_TIMER(o) = timer;
    o->state++;
}

/* A free slot from $30 to $3F, or the end of the range ($40) when there is none: the original starts the object there all the same. */
static unsigned free_slot_30(void)
{
    int slot = object_find_free(0x30, 0x40);

    return slot < 0 ? 0x40u : (unsigned)slot;
}

/*
 * @routine 025A:788 SpawnPiece21UnlessMasked
 * @routine 025A:786 SpawnPiece21Mask1F
 * WHAT IT DOES: When the mask and the scroll byte ScrollXLo+5 have no bit in common, starts an object of kind $21 in a free
 * slot of $30 to $3F at the object's place.
 * WAITS: no.
 */
static void spawn_piece_21(unsigned slot, uint8_t mask)
{
    if ((mask & scroll_px_in_screen(g.scroll_x[SCROLL_TIMER])) != 0)
        return;
    object_start_at_place(0x21, slot, free_slot_30());
}

/*
 * @routine 025B:0F0 StepVerticalScrollTable
 * WHAT IT DOES: While the object's step is not 0, steps through the overlay's table: its fall takes the entry's low byte and the
 * second scroll's Y falls by the entry's word; the step counts up and wraps to 0 at 9. When it is 0 and the scroll byte ScrollXLo+5
 * is 0, a random number with its top bit set starts the table (step 1).
 * WAITS: no.
 */
static void step_vertical_scroll_table(Object *o)
{
    unsigned index = SEQUENCE_STEP(o);

    if (index == 0) {
        if (scroll_px_in_screen(g.scroll_x[SCROLL_TIMER]) != 0)
            return;
        if ((next_random(&g.random) & 0x80) != 0)
            SEQUENCE_STEP(o)++;
        return;
    }
    {
        int16_t step = sequence_scroll_step(index);

        SEQUENCE_FALL(o) = (int8_t)step;    /* the original's fall takes the word's low byte; the steps are -1, 0 and 1 */
        g.scroll_y[SCROLL_B] = scroll_with_px(g.scroll_y[SCROLL_B], (uint16_t)(scroll_px(g.scroll_y[SCROLL_B]) - (uint16_t)step));
    }
    SEQUENCE_STEP(o)++;
    if (index == 9)
        SEQUENCE_STEP(o) = 0;
}

/*
 * @routine 025A:730 StartBossWhenStageC0OrLoad
 * WHAT IT DOES: Sets the fixed fields. When the requested stage is $C0 it starts list $84 on channel 0 and script $8E in slot 5,
 * empties the enemy slots, clears the frames of slots $56 and $57, starts five objects of kind $2B (start_arg the number)
 * from the slots 0 to 4 into free slots of $30 to $3F, advances the second scroll's X high byte and plays the track again.
 * Otherwise it loads the object's record, sets the timer $80 and advances the second scroll's X high byte.
 * WAITS: no.
 */
static void state_0(unsigned slot)
{
    Object *o = &g.objects[slot];

    set_boss_fixed_fields();
    if (!stage_equal(g.stage_requested, STAGE_REQUESTED_BOSS)) {
        object_load_record(slot);
        SEQUENCE_TIMER(o) = 0x80;
        g.scroll_x[SCROLL_B] = scroll_with_px(g.scroll_x[SCROLL_B], (uint16_t)(scroll_px(g.scroll_x[SCROLL_B]) + 0x100u));    /* one screen on: the pixel's high byte up one wraps in the 16 bits as the byte did */
        return;
    }
    list_channel_start(0, LIST_KIND_ONCE, 0x84);
    script_slot_start(5, 1, 0x8E);
    object_clear_enemies();
    g.objects[0x56].frame = 0;
    g.objects[0x57].frame = 0;
    for (unsigned n = 0; n != 5; n++) {
        unsigned found = free_slot_30();

        object_start_at_place(0x2B, n, found);
        g.objects[found].start_arg = (uint8_t)n;
    }
    g.scroll_x[SCROLL_B] = scroll_with_px(g.scroll_x[SCROLL_B], (uint16_t)(scroll_px(g.scroll_x[SCROLL_B]) + 0x100u));    /* one screen on: the pixel's high byte up one wraps in the 16 bits as the byte did */
    music_track_again();
}

/*
 * @routine 025A:776 CountdownThenNextState
 * WHAT IT DOES: Sets the fixed fields; counts the timer down; at zero clears it and goes to the next state; before that it may
 * spawn a piece (mask $1F).
 * WAITS: no.
 */
static void state_1(unsigned slot)
{
    Object *o = &g.objects[slot];

    set_boss_fixed_fields();
    SEQUENCE_TIMER(o)--;
    if (SEQUENCE_TIMER(o) != 0)
        spawn_piece_21(slot, 0x1F);
    else
        set_timer_then_next_state(o, 0);
}

/*
 * @routine 025A:795 CountdownThenSpawnPieces
 * WHAT IT DOES: Sets the fixed fields and counts the timer down; at zero sets it to $40 and goes to the next state; before that it
 * may spawn a piece (mask $7F) and, when the timer byte masked by $7F is $40 and a random number's low two bits are 0, a second
 * one with start_arg 1.
 * WAITS: no.
 */
static void state_2(unsigned slot)
{
    Object *o = &g.objects[slot];

    set_boss_fixed_fields();
    SEQUENCE_TIMER(o)--;
    if (SEQUENCE_TIMER(o) == 0) {
        set_timer_then_next_state(o, 0x40);
        return;
    }
    spawn_piece_21(slot, 0x7F);
    if ((scroll_px_in_screen(g.scroll_x[SCROLL_TIMER]) & 0x7F) != 0x40)
        return;
    if ((next_random(&g.random) & 0x03) != 0)
        return;
    {
        unsigned found = free_slot_30();

        object_start_at_place(0x21, slot, found);
        g.objects[found].start_arg = 1;
    }
}

/*
 * @routine 025A:7C1 HoldScrollStepThenNextState
 * WHAT IT DOES: Sets the fixed fields, steps the scroll table, clears the second scroll's X step high byte, and when the scroll's
 * high byte is $FF and its low byte $80 sets the timer to $80 and goes to the next state; otherwise lowers the step by 2.
 * WAITS: no.
 */
static void state_3(unsigned slot)
{
    Object *o = &g.objects[slot];

    set_boss_fixed_fields();
    step_vertical_scroll_table(o);
    g.step_x[SCROLL_B] = step_with_whole(g.step_x[SCROLL_B], 0);     /* the whole part dropped, the fraction kept */
    if (scroll_px(g.scroll_x[SCROLL_B]) == 0xFF80) {
        set_timer_then_next_state(o, 0x80);
        return;
    }
    g.step_x[SCROLL_B] = step_with_whole(g.step_x[SCROLL_B], -2);   /* two pixels a frame less: the whole part was just made 0, so it is -2 (the original's two decrements of the byte) */
}

/*
 * @routine 025B:09F SpawnRowsWhenScrollAtZero
 * WHAT IT DOES: Sets the fixed fields and steps the scroll table; when the second scroll's X high and low bytes are both 0 it
 * sets the game's sub-mode 5, counts slot 0's pad frames down, sets the player's start-pose byte to 1, clears bit 0 of the stage's
 * flags, spawns the stage's rows 3 and 4 (the stage start's pair, which runs because that bit was just cleared, and leaves 2
 * for the timer) and goes on to the next state; otherwise it sets the X step high byte to 1.
 * WAITS: no.
 */
static void state_4(unsigned slot)
{
    Object *o = &g.objects[slot];

    set_boss_fixed_fields();
    step_vertical_scroll_table(o);
    g.step_x[SCROLL_B] = step_with_whole(g.step_x[SCROLL_B], 0);     /* the whole part dropped, the fraction kept */
    if (scroll_px(g.scroll_x[SCROLL_B]) != 0) {
        g.step_x[SCROLL_B] = step_with_whole(g.step_x[SCROLL_B], 1);   /* a pixel a frame: the whole part was just made 0, so it is 1 */
        return;
    }
    g.game_sub_mode = SUB_MODE_BOSS_WAIT;
    PLAYER_PAD_FRAMES(&g.objects[0])--;
    g.start_pose = 1;
    g.stage_flags &= 0xFE;
    stage_spawn_rows_34();
    set_timer_then_next_state(o, 2);
}

/*
 * @routine 025B:0CA StartChannel81OnceThenStepScrollTable
 * WHAT IT DOES: When the arrival has not begun and the game's sub-mode is not 5 sets it 1 and starts list $81 on channel 5; then runs
 * SetBossFixedFields and the scroll table.
 * WAITS: no.
 */
static void state_5(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (SEQUENCE_ARRIVED(o) == 0 && g.game_sub_mode != SUB_MODE_BOSS_WAIT) {
        SEQUENCE_ARRIVED(o)++;
        list_channel_start(5, LIST_KIND_ONCE, 0x81);
    }
    set_boss_fixed_fields();
    step_vertical_scroll_table(o);
}

/*
 * @routine 025B:0E7 NextStateThenStepScrollTable
 * WHAT IT DOES: Goes to the next state and runs the scroll table.
 * WAITS: no.
 */
static void state_6(unsigned slot)
{
    g.objects[slot].state++;
    step_vertical_scroll_table(&g.objects[slot]);
}

/*
 * @routine 025B:0ED StageScrollTableVector
 * WHAT IT DOES: Goes to the scroll table.
 * WAITS: no.
 */
static void state_7(unsigned slot)
{
    step_vertical_scroll_table(&g.objects[slot]);
}

/*
 * @routine 025A:7DE StepScrollThenMoveOrFadeOut
 * WHAT IT DOES: Runs the scroll table. When slot 0's state, its sub-state and its Y speed high byte are all 0 and the player's
 * first column attribute is not 0 it acts by the arrival: at 0 it speeds up the object start_arg names by $0010, sets the second
 * scroll's X step high byte to the negative of that object's X speed high byte, sets slot 0's pad frames $10, pad 0 and the
 * start-pose byte 2, hands slot 0's sprite set, frame and facing to that object and clears slot 0's frame; when the second
 * scroll's X high byte is $FE it then sets the timer $40 and goes to the next state. At 1 it clears the arrival, empties the object
 * start_arg names, makes it kind $31, sets slot 0's pad frames $10, pad 0 and start pose 2 and fades the CD with type $0C.
 * WAITS: no.
 */
static void state_8(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *player = &g.objects[0];

    step_vertical_scroll_table(o);
    if ((player->state | player->substate) != 0 || step_whole(player->vy) != 0 || g.column_hit[0] == 0)
        return;
    if (SEQUENCE_ARRIVED(o) == 0) {
        Object *target = &g.objects[o->start_arg];

        target->vx = (int16_t)(target->vx + 0x0010);
        /* the step's whole part becomes the target's whole speed negated (0 less it, wrapping in 8 bits as the original's byte), its fraction kept */
        g.step_x[SCROLL_B] = step_with_whole(g.step_x[SCROLL_B], (int8_t)(0 - step_whole(target->vx)));
        PLAYER_PAD_FRAMES(player) = 0x10;
        g.start_pose = 2;
        PLAYER_PAD(player) = 0;
        target->sprite_set = player->sprite_set;
        target->frame = player->frame;
        target->facing_left = player->facing_left;
        player->frame = 0;
        if (scroll_px(g.scroll_x[SCROLL_B]) >= 0xFE00 && scroll_px(g.scroll_x[SCROLL_B]) < 0xFF00)   /* the screen is $FE */
            set_timer_then_next_state(o, 0x40);
        return;
    }
    SEQUENCE_ARRIVED(o) = 0;
    {
        unsigned target = o->start_arg;

        object_clear(target);
        g.objects[target].kind = 0x31;
    }
    PLAYER_PAD_FRAMES(player) = 0x10;
    g.start_pose = 2;
    PLAYER_PAD(player) = 0;
    music_fade(MUSIC_FADE_CD_SHORT);
}

/*
 * @routine 025B:068 CountdownThenStartScript80
 * WHAT IT DOES: Sets fixed fields (slot 0's pad frames $10, the start-pose byte 2, slot 0's pad and frame 0, the second scroll's
 * X low byte 0 and high byte 1); counts the timer down; at $3F starts script $80 as kind 2 in slot 5; at 0 sets the sub-step 3
 * and the stage's route byte $83.
 * WAITS: no.
 */
static void state_9(unsigned slot)
{
    Object *o = &g.objects[slot];

    PLAYER_PAD_FRAMES(&g.objects[0]) = 0x10;
    g.start_pose = 2;
    PLAYER_PAD(&g.objects[0]) = 0;
    g.objects[0].frame = 0;
    g.scroll_x[SCROLL_B] = scroll_with_px(g.scroll_x[SCROLL_B], 0x0100);
    SEQUENCE_TIMER(o)--;
    if (SEQUENCE_TIMER(o) == 0) {
        g.sub_step = 0x03;
        g.exit_route = exit_route_arrived_number(3);
        return;
    }
    if (SEQUENCE_TIMER(o) == 0x3F)
        script_slot_start(5, 2, 0x80);
}

/*
 * @routine 025A:6FC ByState025AAEFC
 * WHAT IT DOES: Goes to the state's handler (the overlay's table of ten). The state is 0 at the start and rises by one only: the
 * handlers 0 to 4, 6 and 8 raise it themselves; 5 and 7 are left only by the boss's raise (stage1_boss.c state_4, once) and by the
 * end of its death (stage1_boss_death.c sub_11, once), so the state never passes 9, which does not raise it.
 * WAITS: no.
 */
void object_kind_20(unsigned slot)
{
    static void (*const handlers[10])(unsigned) = {
        state_0, state_1, state_2, state_3, state_4, state_5, state_6, state_7, state_8, state_9
    };
    if (g.objects[slot].state >= 10) {
        fprintf(stderr, "rondo: object_kind_20 (sequence): state %u is past its table of 10\n", (unsigned)(g.objects[slot].state));
        exit(1);
    }
    handlers[g.objects[slot].state](slot);
}
