/*
 * stage1_boss.c: kind $27 of stage 1's overlay: the boss (the record's BossFrameRoutines, 025B:471, and the routines its twelve
 * states name, in src/rondo/object/enemies_l8_st12.c, enemies_l8_st24.c and enemies_l8_st27.c). Its state picks the code of the
 * frame; its tables and animation lists are the overlay's (data/object_tables.h).
 */

#include "audio/audio.h"
#include "data/object_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage1_boss.h"
#include "system/channels.h"
#include "system/fault.h"

#define STATE_ENTERED_WHEN_HIT 0x0Bu    /* the state the object goes to when it is flagged hit */
#define WATCHED_SLOT 0x10u              /* the stage's sequence object (kind $20) */

/*
 * @routine 025B:487 SwingByCosineFromState0B
 * WHAT IT DOES: From state $0B on, sets the Y speed from the cosine of its swing angle scaled by $0040, moves the object in Y and
 * turns the angle on by 2.
 * WAITS: no.
 */
static void swing_by_cosine(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state < STATE_ENTERED_WHEN_HIT)
        return;
    o->vy = scale_by_cosine(BOSS_SWING_ANGLE(o), 0x0040);
    object_apply_velocity_y(slot);
    BOSS_SWING_ANGLE(o) = (uint8_t)(BOSS_SWING_ANGLE(o) + 2);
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
 * WHAT IT DOES: When its scripts flag is set and its clock's low five bits are 0, with a chance of three in eight starts a script from the
 * overlay's table of four as kind 1 in slot 5.
 * WAITS: no.
 */
static void start_random_script_when_flagged(const Object *o)
{
    if (OBJECT_OWN(const Stage1Boss, o)->scripts_on == 0 || (OBJECT_OWN(const Stage1Boss, o)->clock & 0x1F) != 0)
        return;
    if ((next_random(&g.random) & 0x07) >= 3)
        return;
    script_slot_start(5, 1, boss_random_script(next_random(&g.random) & 0x03));
}

/*
 * @routine 025B:4ED PushPlayerWhenFlagged
 * WHAT IT DOES: When its push flag is set, pushes the player: the player push $10 and the push along X $FF60.
 * WAITS: no.
 */
static void push_player_when_flagged(const Object *o)
{
    if (OBJECT_OWN(const Stage1Boss, o)->pushes == 0)
        return;
    g.player_push = 0x10;
    g.push_x = -0x00A0;
}

/*
 * @routine 025B:4FF HitSoundThenSpawnPieces
 * WHAT IT DOES: When the object's hit reaches exactly 5, plays sound $75 and sets its piece count to $10. While that runs it counts down
 * and, whenever the wave counter's low three bits are 0, starts an object of kind $2F in a free slot of $20 to $3F at the
 * object's place with the piece number 1.
 * WAITS: no.
 */
static void hit_sound_then_spawn_pieces(unsigned slot)
{
    Object *o = &g.objects[slot];
    int found;

    if (o->hit_taken == 5) {
        sound_play(0x75);
        BOSS_PIECE_COUNT(o) = 0x10;
    }
    if (BOSS_PIECE_COUNT(o) == 0)
        return;
    BOSS_PIECE_COUNT(o)--;
    if ((g.wave_counter & 0x07) != 0)
        return;
    found = object_find_free(0x20, 0x40);
    if (found < 0)
        return;
    object_start_at_place(0x2F, slot, (unsigned)found);
    PIECE_NUMBER(&g.objects[found]) = 1;
}

/*
 * @routine 025B:6E7 SpinOnCircle
 * WHAT IT DOES: Moves the object on a circle of radius $0180 by its angle, turning on 2 a frame; when the angle wraps to 0 it jumps
 * to X $00D5, Y $002F with the fractions $4C and $83.
 * WAITS: no.
 */
static void spin_on_circle(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_set_velocity_from_angle(o, BOSS_ANGLE(o), 0x0180);
    object_apply_velocity(slot);
    BOSS_ANGLE(o) = (uint8_t)(BOSS_ANGLE(o) + 2);
    if (BOSS_ANGLE(o) == 0) {
        /* The original writes the pixel within the screen ($D5, $2F) and the fractions ($4C, $83); the screens are the piece's own
           (copied from the boss's place by object_start_at_place, moved by the circle only within the screen), so they are kept. */
        object_set_px_x_in_screen(o, 0xD5);
        object_set_x_fraction(o, 0x4C);
        object_set_px_y_in_screen(o, 0x2F);
        object_set_y_fraction(o, 0x83);
    }
}

/*
 * @routine 025B:617 StartScriptAtTimerMarks
 * WHAT IT DOES: When its count is 0 sets its scripts flag. Otherwise counts it down, and when it equals one of the eight marks of the
 * overlay's table starts the script of the same index (the overlay's second table) as kind 1 in slot 5.
 * WAITS: no.
 */
static void start_script_at_timer_marks(Object *o)
{
    if (BOSS_COUNT(o) == 0) {
        BOSS_SCRIPTS_ON(o) = 1;
        return;
    }
    for (unsigned i = 0; i < 8; i++) {
        if (BOSS_COUNT(o) == boss_mark(i)) {
            script_slot_start(5, 1, boss_mark_script(i));
            break;
        }
    }
    BOSS_COUNT(o)--;
}

/*
 * @routine 025B:56F StartPieceAtTopLeft
 * WHAT IT DOES: Loads the object's record, empties slot $18, starts an object of kind $28 there at the object's place, then moves
 * the object to X $003C, Y $0030 with X speed low byte $80, the timer's high byte 4 and the scripts flag 1.
 * WAITS: no.
 */
static void state_0(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_load_record(slot);
    object_clear(0x18);
    object_start_at_place(0x28, slot, 0x18);
    object_set_px_x(o, 0x3C);
    object_set_px_y(o, 0x30);
    o->vx = 0x0080;                                 /* whole: the slot was emptied, the speed's whole part is 0 (the original wrote the low byte alone) */
    boss_set_timer(o, 0x0400);                      /* whole: the slot was emptied, the count (the low byte) is 0 (the original wrote the high byte alone) */
    BOSS_SCRIPTS_ON(o) = 1;
}

/*
 * @routine 025B:59C CountDownThenStartScripts
 * WHAT IT DOES: Counts the 16-bit timer down; at zero starts scripts $84 (slot 5) and $86 (slot 4) as kind 1,
 * clears the scripts flag, sets the count $60 and goes to the next state.
 * WAITS: no.
 */
static void state_1(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t timer = (uint16_t)(boss_timer(o) - 1);

    boss_set_timer(o, timer);
    if (timer != 0)
        return;
    script_slot_start(5, 1, 0x84);
    script_slot_start(4, 1, 0x86);
    BOSS_SCRIPTS_ON(o) = 0;
    BOSS_COUNT(o) = 0x60;
    o->state++;
}

/*
 * @routine 025B:5CE CountDownWithSound77
 * WHAT IT DOES: Counts its count down; at $35 plays sound $77; at zero sets the count $80 and goes to the next state.
 * WAITS: no.
 */
static void state_2(unsigned slot)
{
    Object *o = &g.objects[slot];

    BOSS_COUNT(o)--;
    if (BOSS_COUNT(o) == 0) {
        BOSS_COUNT(o) = 0x80;
        o->state++;
    } else if (BOSS_COUNT(o) == 0x35) {
        sound_play(0x77);
    }
}

/*
 * @routine 025B:5E9 StepListMarksThenSound74AtC8
 * WHAT IT DOES: Steps the animation list, moves, runs StartScriptAtTimerMarks; when the object's pixel X low byte is $C8 plays sound
 * $74, clears the animation and goes to the next state.
 * WAITS: no.
 */
static void state_3(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, boss_list(BOSS_LIST_MARKS_STEP));
    object_apply_velocity(slot);
    start_script_at_timer_marks(o);
    if (object_px_x_in_screen(o) != 0xC8)
        return;
    sound_play(0x74);
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state++;
}

/*
 * @routine 025B:652 SpinOutThenLeave
 * WHAT IT DOES: Moves the object on a circle of radius $0200 by its angle (turning on 4 a frame) while it steps its animation list;
 * when the list ends it starts the next phase: the stage object's state up, the push flag 1, hitbox_on 2, slot 0's pad frames 2, the start
 * pose 2, slot 0's pad 0, the angle $C0, the count $20, the mode 1 and the next state.
 * WAITS: no.
 */
static void state_4(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_set_velocity_from_angle(o, BOSS_ANGLE(o), 0x0200);
    object_apply_velocity(slot);
    BOSS_ANGLE(o) = (uint8_t)(BOSS_ANGLE(o) + 4);
    if (object_play_list(slot, boss_list(BOSS_LIST_SPIN_OUT_STEP)) != FRAME_LIST_ENDED)
        return;
    g.objects[WATCHED_SLOT].state++;
    BOSS_PUSHES(o) = 1;
    o->hitbox_on = 2;
    PLAYER_PAD_FRAMES(&g.objects[0]) = 2;
    g.start_pose = 2;
    PLAYER_PAD(&g.objects[0]) = 0;
    BOSS_ANGLE(o) = 0xC0;
    BOSS_COUNT(o) = 0x20;
    BOSS_MODE(o) = 1;
    o->state++;
}

/* The start of the three spin states: the list stepped, the player's fixed bytes, the circle. */
static void spin_start(unsigned slot, bool player_fixed)
{
    (void)object_play_list(slot, boss_list(BOSS_LIST_SPIN_STEP));
    if (player_fixed) {
        PLAYER_PAD_FRAMES(&g.objects[0]) = 2;
        PLAYER_PAD(&g.objects[0]) = 0;
    }
    spin_on_circle(slot);
}

/*
 * @routine 025B:6B1 SpinThenCountDownToState
 * WHAT IT DOES: Steps the animation list, sets slot 0's pad frames 2 and pad 0, spins and counts its count down; at zero sets the count
 * $40 and the mode 2 and goes to the next state.
 * WAITS: no.
 */
static void state_5(unsigned slot)
{
    Object *o = &g.objects[slot];

    spin_start(slot, true);
    BOSS_COUNT(o)--;
    if (BOSS_COUNT(o) != 0)
        return;
    BOSS_COUNT(o) = 0x40;
    BOSS_MODE(o) = 2;
    o->state++;
}

/*
 * @routine 025B:718 SpinThenCountDownToPhase80
 * WHAT IT DOES: As state 5, but at zero it sets the phase count $80 and goes to the next state.
 * WAITS: no.
 */
static void state_6(unsigned slot)
{
    Object *o = &g.objects[slot];

    spin_start(slot, true);
    BOSS_COUNT(o)--;
    if (BOSS_COUNT(o) != 0)
        return;
    BOSS_PHASE_COUNT(o) = 0x80;
    o->state++;
}

/*
 * @routine 025B:73C SpinThenCountPhaseDown
 * WHAT IT DOES: Steps the animation list, spins, sets the mode 2 and counts the phase count down; at zero clears the animation and the mode and
 * goes to the next state.
 * WAITS: no.
 */
static void state_7(unsigned slot)
{
    Object *o = &g.objects[slot];

    spin_start(slot, false);
    BOSS_MODE(o) = 2;
    BOSS_PHASE_COUNT(o)--;
    if (BOSS_PHASE_COUNT(o) != 0)
        return;
    o->anim_step = 0;
    o->anim_timer = 0;
    BOSS_MODE(o) = 0;
    o->state++;
}

/*
 * @routine 025B:761 StepListThenBurstAtFrame18
 * WHAT IT DOES: Steps the animation list. When the graphic changes and the frame is $18, plays sound $42, empties slot $50 and
 * starts an object of kind $29 there at the object's place. When the list ends it sets the timer $0180, the mode 3 and goes
 * to the next state.
 * WAITS: no.
 */
static void state_8(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, boss_list(BOSS_LIST_BURST_STEP));

    if (step == FRAME_LIST_ENDED) {
        boss_set_timer(o, 0x0180);
        BOSS_MODE(o) = 3;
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
 * WHAT IT DOES: Steps the animation list, spins and counts the 16-bit timer down; at zero clears hitbox_on, goes to
 * the next state and clears the sub-state.
 * WAITS: no.
 */
static void state_9(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t timer;

    spin_start(slot, false);
    timer = (uint16_t)(boss_timer(o) - 1);
    boss_set_timer(o, timer);
    if (timer != 0)
        return;
    o->hitbox_on = 0;
    o->state++;
    o->substate = 0;
}

/*
 * @routine 025B:7F5 HomeOnPointThenRingAndSound
 * WHAT IT DOES: Steps the animation list while it flies toward the point X $00E0, Y $0030 at speed $0100; once on it (within 3
 * pixels on each axis, both on the first screen) plays sound $73, sets the mode 4 and the count $B0, starts list $83 on channel 5, restarts the
 * animation and goes to state $0B with sub-state 2.
 * WAITS: no.
 */
static void state_10(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t angle;
    int dx, dy;

    (void)object_play_list(slot, boss_list(BOSS_LIST_SPIN_STEP));
    angle = angle_between(object_px_x(o), object_px_y(o), 0x00E0, 0x0030);
    object_set_velocity_from_angle(o, angle, 0x0100);
    object_apply_velocity(slot);
    if ((object_px_x(o) | object_px_y(o)) >= 0x100)
        return;
    /* the original's test is the byte (pixel - target + 4) below 8: the pixel from 4 below the target to 3 above it (both pixels are
       under $100 here, so the byte does not wrap) */
    dx = (int)object_px_x(o) - 0xE0;
    dy = (int)object_px_y(o) - 0x30;
    if (dx < -4 || dx >= 4 || dy < -4 || dy >= 4)
        return;
    sound_play(0x73);
    BOSS_MODE(o) = 4;
    BOSS_COUNT(o) = 0xB0;
    list_channel_start(5, LIST_KIND_ONCE, 0x83);
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = STATE_ENTERED_WHEN_HIT;
    o->substate = 2;
}


/*
 * @routine 025B:471 BossFrameRoutines
 * @routine 025B:545 JumpByStateTable025B545
 * WHAT IT DOES: One frame of the boss: counts its clock up, then runs SwingByCosineFromState0B, EnterState0BWhenFlagged,
 * StartRandomScriptWhenFlagged, PushPlayerWhenFlagged and HitSoundThenSpawnPieces, and the code the state's table of twelve names
 * (the state starts at 0, goes up by one in the states' own code to $0B and stays there: only the table's twelve are reached).
 * WAITS: no.
 */
void object_kind_27(unsigned slot)
{
    static void (*const states[12])(unsigned) = {
        state_0, state_1, state_2, state_3, state_4, state_5, state_6, state_7, state_8, state_9, state_10, boss_substate
    };
    Object *o = &g.objects[slot];

    BOSS_CLOCK(o)++;
    swing_by_cosine(slot);
    enter_state_0b_when_flagged(o);
    start_random_script_when_flagged(o);
    push_player_when_flagged(o);
    hit_sound_then_spawn_pieces(slot);
    if (o->state >= 12) {
        fault("object_kind_27", "state", o->state, 12);
        return;
    }
    states[o->state](slot);
}
