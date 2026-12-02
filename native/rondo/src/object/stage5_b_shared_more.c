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

enum {
    STATE_NONE = 0,
    STATE_FOUR = 4,
    STATE_AFTER_TIMER_PAIR = 2,         /* the state a repicked timer pair enters */
    STATE_AFTER_ANGLE_PAIR = 3,         /* the state a repicked angle pair enters */
    TIME_SLOW_TWO = 2,
    WAVE_BEAT_MASK = 7,                 /* the wave counter's three low bits */
    DEAD_BIT = 0x80,                    /* hit_status bit 7: the object is dead */
    FIRST_SCREEN_ACROSS = 0             /* the angle pair counts only on the first screen across (X high byte 0) */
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

/* A sixteen bit value (high byte, low byte) taken down by one. */
static void count_down(uint8_t *high, uint8_t *low)
{
    unsigned value = ((unsigned)*high << 8 | *low) - 1u;

    *high = (uint8_t)(value >> 8);
    *low = (uint8_t)value;
}

/*
 * @routine 093C:1E4 CountTimerPairDownOrRepick
 * WHAT IT DOES: Counts the timer pair (work_e low, work_d high) down; already at zero it picks new timers at random, stops
 * the animation and enters state 2.
 * WAITS: no.
 */
static void count_timer_pair(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->work_d == 0 && o->work_e == 0) {
        stage5_pick_timers_at_random(slot);
        o->anim_step = 0;
        o->anim_timer = 0;
        o->state = STATE_AFTER_TIMER_PAIR;
        return;
    }
    count_down(&o->work_d, &o->work_e);
}

/*
 * @routine 093C:20D CountAnglePairDownOrRepick
 * WHAT IT DOES: On the first screen across only: counts the angle pair (work_g low, work_f high) down; already at zero it picks
 * a new angle at random, stops the animation, clears the step and enters state 3.
 * WAITS: no.
 */
static void count_angle_pair(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->x_hi != FIRST_SCREEN_ACROSS)
        return;
    if (o->work_f == 0 && o->work_g == 0) {
        stage5_pick_angle_at_random(slot);
        o->anim_step = 0;
        o->anim_timer = 0;
        o->substate = 0;
        o->state = STATE_AFTER_ANGLE_PAIR;
        return;
    }
    count_down(&o->work_f, &o->work_g);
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
 * WHAT IT DOES: Counts work_g down; at zero the object's step (substate) goes up by one.
 * WAITS: no.
 */
void stage5_countdown_next_step_b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--o->work_g == 0)
        o->substate++;
}
