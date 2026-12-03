/*
 * stage5_b_shared_more.c: four routines zStage 5's piece B kinds call that other record files own (enemies_stage09_temp.c,
 * enemies_unsorted.c, state_countdown.c), converted for them: the mark test, the two counted pairs, the switch into state 4
 * and the step countdown. Their declarations are in object/stage5_b1.h and object/stage5_b2.h.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage5_more_tables.h"
#include "object/object.h"
#include "object/stage5_b1.h"
#include "object/stage5_b2.h"
#include "object/stage5_shared.h"
#include "object/stage5_views.h"

enum {
    STATE_NONE = 0,
    STATE_FOUR = 4,
    STATE_AFTER_TIMER_PAIR = 2,         /* the state a repicked timer pair enters */
    STATE_AFTER_ANGLE_PAIR = 3,         /* the state a repicked angle pair enters */
    TIME_SLOW_TWO = 2,
    WAVE_BEAT_MASK = 7,                 /* the wave counter's three low bits */
    DEAD_BIT = 0x80,                    /* hit_status bit 7: the object is dead */
    PAGE = 0x100                        /* the angle pair counts only on the first screen across (pixel X under $100) */
};

/*
 * @routine 093C:082 TouchesPlayerMark
 * WHAT IT DOES: Whether a mark applies to the object: not when it has no state, is in state 4 or the time-slowing mode is 0;
 * otherwise a table says, by the wave counter's beat (the second table in mode 2).
 * WAITS: no.
 */
bool stage5_touches_player_mark(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (o->state == STATE_NONE || o->state == STATE_FOUR || g.time_slow_mode == 0)
        return false;
    return stage5_more_mark_beat(g.time_slow_mode == TIME_SLOW_TWO, g.wave_counter & WAVE_BEAT_MASK) != 0;
}

/*
 * @routine 093C:068 EnterStateFourOnFlag
 * WHAT IT DOES: An object not yet in state 4 whose hit status has the dead bit set goes into state 4, its animation restarted.
 * WAITS: no.
 */
void stage5_enter_state_four_on_flag(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == STATE_FOUR || !(o->hit_status & DEAD_BIT))
        return;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = STATE_FOUR;
}

/*
 * @routine 093C:1E4 CountTimerPairDownOrRepick
 * WHAT IT DOES: Counts the timer pair down; already at zero it picks new timers at random, stops
 * the animation and enters state 2.
 * WAITS: no.
 */
static void count_timer_pair(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_group_timer(o) == 0) {
        stage5_pick_timers_at_random(slot);
        o->anim_step = 0;
        o->anim_timer = 0;
        o->state = STATE_AFTER_TIMER_PAIR;
        return;
    }
    object_set_group_timer(o, (uint16_t)(object_group_timer(o) - 1u));
}

/*
 * @routine 093C:20D CountAnglePairDownOrRepick
 * WHAT IT DOES: On the first screen across only: counts the angle pair down; already at zero it picks
 * a new angle at random, stops the animation, clears the step and enters state 3.
 * WAITS: no.
 */
static void count_angle_pair(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_px_x(o) >= PAGE)
        return;
    if (object_group_angle_wait(o) == 0) {
        stage5_pick_angle_at_random(slot);
        o->anim_step = 0;
        o->anim_timer = 0;
        o->substate = 0;
        o->state = STATE_AFTER_ANGLE_PAIR;
        return;
    }
    object_set_group_angle_wait(o, (uint16_t)(object_group_angle_wait(o) - 1u));
}

/*
 * @routine 093C:1DD CountBothPairs
 * WHAT IT DOES: Counts the timer pair and then the angle pair (each may repick and change the state; the second runs
 * regardless of the first).
 * WAITS: no.
 */
void stage5_count_both_pairs(unsigned slot)
{
    count_timer_pair(slot);
    count_angle_pair(slot);
}

/*
 * @routine 093D:45E CountdownNextStepB
 * WHAT IT DOES: Counts the hop wait down; at zero the object's step (substate) goes up by one.
 * WAITS: no.
 */
void stage5_countdown_next_step_b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--WALKER_HOP_WAIT(o) == 0)
        o->substate++;
}
