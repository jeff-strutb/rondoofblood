/*
 * stage1_boss.c: kind $27 of stage 1's overlay: the boss (the record's BossFrameRoutines, 025B:471, and the routines its twelve
 * states name, in src/rondo/object/enemies_l8_st12.c, enemies_l8_st24.c and enemies_l8_st27.c). Its state picks the code of the
 * frame; its tables and animation lists are the overlay's (data/object_tables.h).
 */
#include <stdio.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "system/channels.h"

#define STATE_ENTERED_WHEN_HIT 0x0Bu    /* the state the object goes to when it is flagged hit */
#define WATCHED_SLOT 0x10u              /* the stage's sequence object (kind $20) */

/* SetVelocityFromAngle: the object's velocity along an angle at a speed (8.8). */
static void set_velocity_from_angle(Object *o, uint8_t angle, uint16_t speed)
{
    AngleVelocity v = velocity_from_angle(angle, speed);

    o->vx_hi = (uint8_t)(v.x >> 8);
    o->vx_lo = (uint8_t)v.x;
    o->vy_hi = (uint8_t)(v.y >> 8);
    o->vy_lo = (uint8_t)v.y;
}

/*
 * @routine 025B:487 SwingByCosineFromState0B
 * WHAT IT DOES: From state $0B on, sets the Y speed from the cosine of work_h scaled by $0040, moves the object in Y and turns
 * work_h on by 2.
 * WAITS: no.
 */
static void swing_by_cosine(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint32_t product;

    if (o->state < STATE_ENTERED_WHEN_HIT)
        return;
    product = scale_by_cosine(o->work_h, 0x0040);
    o->vy_hi = (uint8_t)(product >> 16);
    o->vy_lo = (uint8_t)(product >> 8);
    object_apply_velocity_y(slot);
    o->work_h = (uint8_t)(o->work_h + 2);
}

/*
 * @routine 025B:52E EnterState0BWhenFlagged
 * WHAT IT DOES: When bit 7 of hit_status is set and the state is below $0B, sets the state $0B and the sub-state 0.
 * WAITS: no.
 */
static void enter_state_0b_when_flagged(Object *o)
{
    if ((o->hit_status & 0x80) != 0 && o->state < STATE_ENTERED_WHEN_HIT) {
        o->state = STATE_ENTERED_WHEN_HIT;
        o->substate = 0;
    }
}

/*
 * @routine 025B:4B3 StartRandomScriptWhenFlagged
 * WHAT IT DOES: When work_k is set and work_f's low five bits are 0, with a chance of three in eight starts a script from the
 * overlay's table of four as kind 1 in slot 5.
 * WAITS: no.
 */
static void start_random_script_when_flagged(const Object *o)
{
    if (o->work_k == 0 || (o->work_f & 0x1F) != 0)
        return;
    if ((next_random(g.random) & 0x07) >= 3)
        return;
    script_slot_start(5, 1, boss_random_script(next_random(g.random) & 0x03));
}

/*
 * @routine 025B:4ED PushPlayerWhenFlagged
 * WHAT IT DOES: When work_l is set, pushes the player: the player push $10 and the push along X $FF60.
 * WAITS: no.
 */
static void push_player_when_flagged(const Object *o)
{
    if (o->work_l == 0)
        return;
    g.player_push = 0x10;
    g.push_x = 0xFF60;
}

/*
 * @routine 025B:4FF HitSoundThenSpawnPieces
 * WHAT IT DOES: When the object's hit reaches exactly 5, plays sound $75 and sets work_n to $10. While work_n runs it counts down
 * and, whenever the wave counter's low three bits are 0, starts an object of kind $2F in a free slot of $20 to $3F at the
 * object's place with work_d 1.
 * WAITS: no.
 */
static void hit_sound_then_spawn_pieces(unsigned slot)
{
    Object *o = &g.objects[slot];
    int found;

    if (o->hit_taken == 5) {
        sound_play(0x75);
        o->work_n = 0x10;
    }
    if (o->work_n == 0)
        return;
    o->work_n--;
    if ((g.wave_counter & 0x07) != 0)
        return;
    found = object_find_free(0x20, 0x40);
    if (found < 0)
        return;
    object_start_at_place(0x2F, slot, (unsigned)found);
    g.objects[found].work_d = 1;
}

/*
 * @routine 025B:6E7 SpinOnCircle
 * WHAT IT DOES: Moves the object on a circle of radius $0180 by work_g, turning on 2 a frame; when the angle wraps to 0 it jumps
 * to X $00D5, Y $002F with the fractions $4C and $83.
 * WAITS: no.
 */
static void spin_on_circle(unsigned slot)
{
    Object *o = &g.objects[slot];

    set_velocity_from_angle(o, o->work_g, 0x0180);
    object_apply_velocity(slot);
    o->work_g = (uint8_t)(o->work_g + 2);
    if (o->work_g == 0) {
        o->x_lo = 0xD5;
        o->x_frac = 0x4C;
        o->y_lo = 0x2F;
        o->y_frac = 0x83;
    }
}

/*
 * @routine 025B:617 StartScriptAtTimerMarks
 * WHAT IT DOES: When work_e is 0 sets work_k. Otherwise counts it down, and when it equals one of the eight marks of the
 * overlay's table starts the script of the same index (the overlay's second table) as kind 1 in slot 5.
 * WAITS: no.
 */
static void start_script_at_timer_marks(Object *o)
{
    if (o->work_e == 0) {
        o->work_k = 1;
        return;
    }
    for (unsigned i = 0; i < 8; i++) {
        if (o->work_e == boss_mark(i)) {
            script_slot_start(5, 1, boss_mark_script(i));
            break;
        }
    }
    o->work_e--;
}

/*
 * @routine 025B:56F StartPieceAtTopLeft
 * WHAT IT DOES: Loads the object's record, empties slot $18, starts an object of kind $28 there at the object's place, then moves
 * the object to X $003C, Y $0030 with X speed low byte $80, work_d 4 and work_k 1.
 * WAITS: no.
 */
static void state_0(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_load_record(slot);
    object_clear(0x18);
    object_start_at_place(0x28, slot, 0x18);
    o->x_hi = 0;
    o->x_lo = 0x3C;
    o->y_hi = 0;
    o->y_lo = 0x30;
    o->vx_lo = 0x80;
    o->work_d = 4;
    o->work_k = 1;
}

/*
 * @routine 025B:59C CountDownThenStartScripts
 * WHAT IT DOES: Counts the 16-bit timer work_d:work_e down; at zero starts scripts $84 (slot 5) and $86 (slot 4) as kind 1,
 * clears work_k, sets work_e $60 and goes to the next state.
 * WAITS: no.
 */
static void state_1(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t timer = (uint16_t)((o->work_d << 8 | o->work_e) - 1);

    o->work_e = (uint8_t)timer;
    o->work_d = (uint8_t)(timer >> 8);
    if (timer != 0)
        return;
    script_slot_start(5, 1, 0x84);
    script_slot_start(4, 1, 0x86);
    o->work_k = 0;
    o->work_e = 0x60;
    o->state++;
}

/*
 * @routine 025B:5CE CountDownWithSound77
 * WHAT IT DOES: Counts work_e down; at $35 plays sound $77; at zero sets work_e $80 and goes to the next state.
 * WAITS: no.
 */
static void state_2(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->work_e--;
    if (o->work_e == 0) {
        o->work_e = 0x80;
        o->state++;
    } else if (o->work_e == 0x35) {
        sound_play(0x77);
    }
}

/*
 * @routine 025B:5E9 StepListMarksThenSound74AtC8
 * WHAT IT DOES: Steps the animation list, moves, runs StartScriptAtTimerMarks; when the object's X low byte is $C8 plays sound
 * $74, clears the animation and goes to the next state.
 * WAITS: no.
 */
static void state_3(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_step_frames(slot, boss_list(BOSS_LIST_MARKS_STEP));
    object_apply_velocity(slot);
    start_script_at_timer_marks(o);
    if (o->x_lo != 0xC8)
        return;
    sound_play(0x74);
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state++;
}

/*
 * @routine 025B:652 SpinOutThenLeave
 * WHAT IT DOES: Moves the object on a circle of radius $0200 by work_g (turning on 4 a frame) while it steps its animation list;
 * when the list ends it starts the next phase: the stage object's state up, work_l 1, hitbox_on 2, slot 0's work_e 2, the start
 * pose 2, slot 0's work_f 0, work_g $C0, work_e $20, work_i 1 and the next state.
 * WAITS: no.
 */
static void state_4(unsigned slot)
{
    Object *o = &g.objects[slot];

    set_velocity_from_angle(o, o->work_g, 0x0200);
    object_apply_velocity(slot);
    o->work_g = (uint8_t)(o->work_g + 4);
    if (object_step_frames(slot, boss_list(BOSS_LIST_SPIN_OUT_STEP)) != FRAME_LIST_ENDED)
        return;
    g.objects[WATCHED_SLOT].state++;
    o->work_l = 1;
    o->hitbox_on = 2;
    g.objects[0].work_e = 2;
    g.start_pose = 2;
    g.objects[0].work_f = 0;
    o->work_g = 0xC0;
    o->work_e = 0x20;
    o->work_i = 1;
    o->state++;
}

/* The start of the three spin states: the list stepped, the player's fixed bytes, the circle. */
static void spin_start(unsigned slot, bool player_fixed)
{
    (void)object_step_frames(slot, boss_list(BOSS_LIST_SPIN_STEP));
    if (player_fixed) {
        g.objects[0].work_e = 2;
        g.objects[0].work_f = 0;
    }
    spin_on_circle(slot);
}

/*
 * @routine 025B:6B1 SpinThenCountDownToState
 * WHAT IT DOES: Steps the animation list, sets slot 0's work_e 2 and work_f 0, spins and counts work_e down; at zero sets work_e
 * $40 and work_i 2 and goes to the next state.
 * WAITS: no.
 */
static void state_5(unsigned slot)
{
    Object *o = &g.objects[slot];

    spin_start(slot, true);
    o->work_e--;
    if (o->work_e != 0)
        return;
    o->work_e = 0x40;
    o->work_i = 2;
    o->state++;
}

/*
 * @routine 025B:718 SpinThenCountDownToPhase80
 * WHAT IT DOES: As state 5, but at zero it sets work_j $80 and goes to the next state.
 * WAITS: no.
 */
static void state_6(unsigned slot)
{
    Object *o = &g.objects[slot];

    spin_start(slot, true);
    o->work_e--;
    if (o->work_e != 0)
        return;
    o->work_j = 0x80;
    o->state++;
}

/*
 * @routine 025B:73C SpinThenCountPhaseDown
 * WHAT IT DOES: Steps the animation list, spins, sets work_i 2 and counts work_j down; at zero clears the animation and work_i and
 * goes to the next state.
 * WAITS: no.
 */
static void state_7(unsigned slot)
{
    Object *o = &g.objects[slot];

    spin_start(slot, false);
    o->work_i = 2;
    o->work_j--;
    if (o->work_j != 0)
        return;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->work_i = 0;
    o->state++;
}

/*
 * @routine 025B:761 StepListThenBurstAtFrame18
 * WHAT IT DOES: Steps the animation list. When the graphic changes and the frame is $18, plays sound $42, empties slot $50 and
 * starts an object of kind $29 there at the object's place. When the list ends it sets work_d 1, work_e $80, work_i 3 and goes
 * to the next state.
 * WAITS: no.
 */
static void state_8(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_step_frames(slot, boss_list(BOSS_LIST_BURST_STEP));

    if (step == FRAME_LIST_ENDED) {
        o->work_d = 1;
        o->work_e = 0x80;
        o->work_i = 3;
        o->state++;
        return;
    }
    if (step != FRAME_CHANGED || o->frame != 0x18)
        return;
    sound_play(0x42);
    object_clear(0x50);
    object_start_at_place(0x29, slot, 0x50);
}

/*
 * @routine 025B:7C7 SpinThenCountWordDown
 * WHAT IT DOES: Steps the animation list, spins and counts the 16-bit timer work_d:work_e down; at zero clears hitbox_on, goes to
 * the next state and clears the sub-state.
 * WAITS: no.
 */
static void state_9(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t timer;

    spin_start(slot, false);
    timer = (uint16_t)((o->work_d << 8 | o->work_e) - 1);
    o->work_e = (uint8_t)timer;
    o->work_d = (uint8_t)(timer >> 8);
    if (timer != 0)
        return;
    o->hitbox_on = 0;
    o->state++;
    o->substate = 0;
}

/*
 * @routine 025B:7F5 HomeOnPointThenRingAndSound
 * WHAT IT DOES: Steps the animation list while it flies toward the point X $00E0, Y $0030 at speed $0100; once on it (within 3
 * pixels on each axis, both high bytes 0) plays sound $73, sets work_i 4 and work_e $B0, starts list $83 on channel 5, restarts the
 * animation and goes to state $0B with sub-state 2.
 * WAITS: no.
 */
static void state_10(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t angle;

    (void)object_step_frames(slot, boss_list(BOSS_LIST_SPIN_STEP));
    angle = angle_between((uint16_t)(o->x_hi << 8 | o->x_lo), (uint16_t)(o->y_hi << 8 | o->y_lo), 0x00E0, 0x0030);
    set_velocity_from_angle(o, angle, 0x0100);
    object_apply_velocity(slot);
    if ((o->x_hi | o->y_hi) != 0)
        return;
    if ((uint8_t)((uint8_t)(o->x_lo - 0xE0) + 4) >= 8 || (uint8_t)((uint8_t)(o->y_lo - 0x30) + 4) >= 8)
        return;
    sound_play(0x73);
    o->work_i = 4;
    o->work_e = 0xB0;
    list_channel_start(5, 2, 0x83);
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = STATE_ENTERED_WHEN_HIT;
    o->substate = 2;
}

/*
 * @routine 025C:068 JumpByPhaseTable025C068
 * WHAT IT DOES: The boss's last state goes to the code a table of the overlay names for the object's sub-state. Not converted:
 * the sub-state handlers are not read yet.
 * WAITS: no.
 */
static void state_11(unsigned slot)
{
    static unsigned seen;

    (void)slot;
    if (!seen++)
        fprintf(stderr, "rondo: the boss's state $0B (sub-state table of 025C:068) is not converted yet\n");
}

/*
 * @routine 025B:471 BossFrameRoutines
 * @routine 025B:545 JumpByStateTable025B545
 * WHAT IT DOES: One frame of the boss: counts work_f up, then runs SwingByCosineFromState0B, EnterState0BWhenFlagged,
 * StartRandomScriptWhenFlagged, PushPlayerWhenFlagged and HitSoundThenSpawnPieces, and the code the state's table of twelve names
 * (a state past them would run bytes that are code, and does nothing here).
 * WAITS: no.
 */
void object_kind_27(unsigned slot)
{
    static void (*const states[12])(unsigned) = {
        state_0, state_1, state_2, state_3, state_4, state_5, state_6, state_7, state_8, state_9, state_10, state_11
    };
    Object *o = &g.objects[slot];

    o->work_f++;
    swing_by_cosine(slot);
    enter_state_0b_when_flagged(o);
    start_random_script_when_flagged(o);
    push_player_when_flagged(o);
    hit_sound_then_spawn_pieces(slot);
    if (o->state < 12)
        states[o->state](slot);
}
