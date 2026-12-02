/*
 * maria_death.c: Maria's death: the leap it starts with, and the frame of her death.
 *
 * Her own object (slot 0) is state 3 in her death. Step 0: she is knocked up and falls to a floor; step 1: the fall's end, her
 * animation runs out and the dissolve is set up; later steps are the stage's point steps (maria_stage_point_frame) until the
 * stage's field 89 says it is over. Richter's death flies apart in pieces (player_death.c); hers does not.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "player/maria_hurt.h"
#include "player/player_internal.h"

#define KNOCK_FORWARD(o) ((o)->work_m)          /* OBJ_KNOCK_FORWARD: 1 when the hit knocks her the way she faces */
#define DISSOLVE_CLOCK(o) ((o)->work_j)         /* OBJ_DISSOLVE_CLOCK_J */
#define DISSOLVE_PHASE(o) ((o)->work_k)         /* OBJ_DISSOLVE_PHASE_K */
#define LEAP_TIMER_FRAMES(o) ((o)->anim_timer)  /* frames of the leap before the fall's script */

enum {
    STATE_DEATH_LEAP = 3, LEAP_TIMER = 6, LEAP_VY_LO = 0xC0, LEAP_VY_HI = 0xFC, ANIMATION_DEATH_LEAP = 0x1E,
    ANIMATION_DEATH_DOWN = 0x25, SCRIPT_DEATH_LEAP = 0x0B, SCRIPT_HELD = 1, SCRIPT_DEATH_FALL = 8, SCRIPT_DEATH_DOWN = 2,
    DEATH_GRAVITY = 0x20, FALL_SPEED_TOP = 7, DEATH_OFF_MAP = 1, TILE_BIT3 = 0x08, DISSOLVE_CLOCK_START = 0x40,
    STEP_FALLING = 0, STEP_FALLEN = 1
};

/*
 * @routine 01E1:484 MariaDeathLeap
 * @routine 01DD:00C MariaVecDeathLeap (her overlay's vector to it: one jump)
 * WHAT IT DOES: The leap her death starts with: the side she is knocked to, lifted three rows, Y speed $FCC0, animation $1E
 * (plus KNOCK_FORWARD), the death's sound, state 3 step 0, timer 6, script $0B, and when held script 1.
 * WAITS: no.
 */
void maria_death_leap(void)
{
    Object *o = richter();

    maria_hurt_side();
    maria_lift_three();
    o->vy_lo = LEAP_VY_LO;
    o->vy_hi = LEAP_VY_HI;
    maria_animation_set((uint8_t)(ANIMATION_DEATH_LEAP + KNOCK_FORWARD(o)));
    maria_death_sound();
    SUBSTATE(o) = 0;
    o->state = STATE_DEATH_LEAP;
    LEAP_TIMER_FRAMES(o) = LEAP_TIMER;
    maria_start_hit_script(SCRIPT_DEATH_LEAP);
    if (g.held != 0)
        maria_start_hit_script(SCRIPT_HELD);
}

/* Her Y speed's 16-bit add of the death's gravity, the fall held at $07xx. */
static void death_gravity(Object *o)
{
    unsigned low = o->vy_lo + DEATH_GRAVITY;

    o->vy_lo = (uint8_t)low;
    o->vy_hi = (uint8_t)(o->vy_hi + (low >> 8));
    if (!(o->vy_hi & 0x80) && o->vy_hi >= FALL_SPEED_TOP)
        o->vy_lo = 0;
}

/*
 * @routine 01E1:3A9 MariaDeathFrame
 * WHAT IT DOES: A frame of her death. Step 0: the leap's timer, and at its end script 8 unless held; her animation and the
 * knock's speed; falling, a floor her column stands on (and which does not read solid) lifts her onto it, stops her,
 * animation $25, step 1, and unless held script 2; else a bit-3 tile under column 0 starts the burst; gravity $0020 held at
 * $07xx; off the bottom of the map (Y high 1), it is over (g.stage_field_89 1). Step 1: the columns, the floor, a landing, and
 * when her animation has stopped, the dissolve set up (phase 0, clock $40) and step 2. Later steps: maria_stage_point_frame.
 * WAITS: no.
 */
void maria_death_frame(void)
{
    Object *o = richter();

    if (SUBSTATE(o) != STEP_FALLING) {
        if (SUBSTATE(o) != STEP_FALLEN) {
            maria_stage_point_frame();
            return;
        }
        maria_read_columns();
        maria_floor_check(NULL);
        maria_land_on_floor();
        if (!maria_animation_ended_after_tick())
            return;
        DISSOLVE_PHASE(o) = 0;
        DISSOLVE_CLOCK(o) = DISSOLVE_CLOCK_START;
        SUBSTATE(o)++;
        return;
    }
    if (LEAP_TIMER_FRAMES(o) != 0 && --LEAP_TIMER_FRAMES(o) == 0 && g.held == 0)
        maria_start_hit_script(SCRIPT_DEATH_FALL);
    maria_animation_tick();
    maria_knock_speed_x();
    if (!(o->vy_hi & 0x80)) {
        uint8_t column;

        maria_read_columns();
        if (maria_floor_check(&column) && !maria_solid_under_column(column)) {
            maria_lift_by_column(column);
            maria_stop_moving();
            maria_animation_set(ANIMATION_DEATH_DOWN);
            SUBSTATE(o)++;
            if (g.held == 0)
                maria_start_hit_script(SCRIPT_DEATH_DOWN);
            return;
        }
        if (g.column_hit[0] & TILE_BIT3)
            maria_bit3_burst();
    }
    death_gravity(o);
    if (o->y_hi != DEATH_OFF_MAP)
        return;
    g.stage_field_89 = 1;               /* the original's branch into the end of MariaStagePointFrame: LDA #1, STA */
}
