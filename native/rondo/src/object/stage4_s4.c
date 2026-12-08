/*
 * stage4_s4.c: stage 4's bat swoop and fall, the candle and standing boxes that break, the breakable, the falling spike trap, the
 * torch, the raised and the pictured objects and the exit door (the record's stage04_objects_h.c, runs D029 to D9DC), kinds $32, $38,
 * $3A, $3C, $3D, $40, $46 and $4B, and the dispatch by state of kind $39 (whose states are in stage4_s4_chain.c).
 *
 * The kinds' own bytes are named by use below.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage4_s4_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage4_s3.h"
#include "object/stage4_s4.h"
#include "system/channels.h"
#include "system/progress.h"

/* Kind $3A, the breakable; kind $3D, the falling spike trap; kind $40, the exit door: their own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t first;                      /* the breakable: the wait the argument gives, which a hit not by the player's state 2
                                           restores; the trap: frames to its next step; the door: frames of a wait, counted down */
    uint8_t second;                     /* the breakable: frames left to its next step, counted down; the door: the waits it has
                                           counted out (to four) */
    uint8_t caught;                     /* the door: 1 once a first hit has marked the kind 7 object in slot 5 caught */
} Stage4Fixture;
OBJECT_OWN_FITS(Stage4Fixture);
#define BREAK_RELOAD(o) (OBJECT_OWN(Stage4Fixture, o)->first)
#define BREAK_WAIT(o) (OBJECT_OWN(Stage4Fixture, o)->second)
#define SPIKE_COUNT(o) (OBJECT_OWN(Stage4Fixture, o)->first)
#define DOOR_CAUGHT(o) (OBJECT_OWN(Stage4Fixture, o)->caught)
#define DOOR_WAIT(o) (OBJECT_OWN(Stage4Fixture, o)->first)
#define DOOR_WAITS(o) (OBJECT_OWN(Stage4Fixture, o)->second)

#define SOUND_DEBRIS 0x23u
#define SOUND_BREAKING 0x3Au
#define SOUND_SPIKE 0x4Fu
#define SOUND_EXIT 0x90u
#define KIND_SPARK_UP 0x9Cu
#define KIND_DEBRIS 0x9Bu
#define KIND_RIDER 0xACu                /* the object in slot $4D the box is passed by */
#define SLOT_RIDER 0x4Du
#define SLOT_PLAYER 0u
#define PLAYER_KIND_SEVEN_SLOT 5u       /* the slot whose kind 7 the door waits for */
#define FIND_FIRST 0x50u                /* FindFreeSlotFrom50: slots $50 to $53 */
#define FIND_END 0x54u
#define SCRIPT_KIND_ONE 1u
#define SCRIPT_SPIKES 0x82u
#define PASS_DISTANCE 0x50u
#define BREAK_HITS 0x05u
#define BAT_NEAR 0x60u

/*
 * @routine 07DF:349 RightOfObject4DWithin
 * WHAT IT DOES: True when the object stands to the right of the object in slot $4D by less than `limit`, when slot $4D holds a kind
 * $AC object (the two whole pixels' difference, under `limit`, covers the same 256-pixel column).
 * WAITS: no.
 */
static bool right_of_rider_within(const Object *o, uint8_t limit)
{
    const Object *rider = &g.objects[SLOT_RIDER];

    if (rider->kind != KIND_RIDER)
        return false;
    return (uint16_t)(object_px_x(o) - object_px_x(rider)) < limit;     /* the same column and the low bytes' difference under the limit */
}

/*
 * @routine 07DF:029 BatSwoop07DF
 * WHAT IT DOES: Steps the bat's list, bobbing on the cosine and flying. Within $60 of the player, one time in 128, takes a random
 * dive speed (turned by facing) and goes on.
 * WAITS: no.
 */
void stage4_bat_swoop(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage4Dive dive;

    (void)object_play_list(slot, stage4_s4_list(S4S4_LIST_BAT));
    o->vy = scale_by_cosine(BAT_PHASE(o), 0x0040);
    object_apply_velocity_y(slot);
    BAT_PHASE(o)++;
    object_apply_velocity_x(slot);
    if (object_distance_x(slot).distance >= BAT_NEAR)
        return;
    if (next_random(&g.random) >= 0x02)
        return;
    dive = stage4_dive_speed(next_random(&g.random) & 0x07u);
    o->vx = dive.vx;
    o->vy = dive.vy;
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    o->state++;
}

/*
 * @routine 07DF:0B8 FallBurstAtLine07DF
 * WHAT IT DOES: Steps the bat's list and falls, bursting debris (with its sound) at Y $D0 to $DF.
 * WAITS: no.
 */
void stage4_fall_burst_at_line(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage4_s4_list(S4S4_LIST_BAT));
    if ((object_px_y_in_screen(o) & 0xF0u) == 0xD0u) {
        object_sound_if_on_first_screen(SOUND_DEBRIS, slot);
        start_debris_burst(slot, 0);
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 07DF:2FD BreakWhenHitOrPassed07DF
 * WHAT IT DOES: Passed by the object in slot $4D within $50, or five hits taken: records the event, becomes the kind start_arg holds,
 * and starts in a free slot from $50 a kind $9C rising (when it was kind $38) or a kind $9B.
 * WAITS: no.
 */
static void break_when_hit_or_passed(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t was = o->kind;
    int found;

    if (!right_of_rider_within(o, PASS_DISTANCE) && o->hit_taken < BREAK_HITS)
        return;
    (void)record_object_event(slot);
    o->kind = o->start_arg;
    o->invuln_timer = 0x10;
    o->state = 0;
    found = object_find_free(FIND_FIRST, FIND_END);
    if (found < 0)
        return;
    if (was == 0x38) {
        /* @routine 07DF:331 StartTypeAndLaunchUp: a kind $9C where this one is, moved once up by -$10 pixels */
        object_start_at_place(KIND_SPARK_UP, slot, (unsigned)found);
        g.objects[found].vy = (int16_t)0xF000;      /* a slot just emptied: the fraction is zero */
        object_apply_velocity_y((unsigned)found);
        g.objects[found].vy = 0;
        return;
    }
    object_start_at_place(KIND_DEBRIS, slot, (unsigned)found);
}

/*
 * @routine 07DF:2E4 CandleBox07DF
 * WHAT IT DOES: State 0 loads the record as frame 1; later steps the list and checks for breaking.
 * WAITS: no.
 */
void stage4_kind_46(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = 0x01;
        return;
    }
    (void)object_play_list(slot, stage4_s4_list(S4S4_LIST_CANDLE));
    break_when_hit_or_passed(slot);
}

/*
 * @routine 07DF:36D StandWithBox07DF
 * WHAT IT DOES: State 0 loads the record as sprite set 6, half height $14; later steps the list and checks for breaking.
 * WAITS: no.
 */
void stage4_kind_38(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = 0x06;
        o->hitbox_half_h = 0x14;
        return;
    }
    (void)object_play_list(slot, stage4_s4_list(S4S4_LIST_STAND_WITH_BOX));
    break_when_hit_or_passed(slot);
}

/*
 * @routine 07DF:41A LoadBreakable07DF
 * WHAT IT DOES: Loads the record as frame 5, the hit box and wait the argument picks.
 * WAITS: no.
 */
static void load_breakable(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage4BreakBox size = stage4_break_size(o->start_arg);
    Stage4BreakOffset offset = stage4_break_offset(o->start_arg);
    uint8_t wait;

    (void)object_load_record(slot);
    o->frame = 0x05;
    o->hitbox_half_w = size.half_w;
    o->hitbox_half_h = size.half_h;
    o->hitbox_dx = offset.dx;
    o->hitbox_dy = offset.dy;
    wait = stage4_break_load_wait(o->start_arg);
    BREAK_RELOAD(o) = wait;
    BREAK_WAIT(o) = wait;
}

/*
 * @routine 07DF:4E1 TakeHitByArgument07DF, 07DF:501 PlayerInState2_07DF
 * WHAT IT DOES: Clears the invulnerability; a hit of 1 to 4 asks (both arguments alike) whether the player is in state 2.
 * WAITS: no.
 */
static bool take_hit_by_argument(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->invuln_timer = 0;
    if (o->hit_taken == 0 || o->hit_taken >= 0x05)
        return false;
    return g.objects[SLOT_PLAYER].state == 0x02;
}

/*
 * @routine 07DF:44C CountWhileHit07DF
 * WHAT IT DOES: While hit (the player in state 2), counts the wait down and at zero goes on; otherwise reloads it.
 * WAITS: no.
 */
static void count_while_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (!take_hit_by_argument(slot)) {
        BREAK_WAIT(o) = BREAK_RELOAD(o);
        return;
    }
    if (BREAK_WAIT(o) != 0) {
        BREAK_WAIT(o)--;
        return;
    }
    o->state++;
}

/*
 * @routine 07DF:48D StartBreakingByArgument07DF
 * WHAT IT DOES: The frame and wait the argument picks, sound $3A, next substate.
 * WAITS: no.
 */
static void start_breaking(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->frame = stage4_break_frame(o->start_arg);
    BREAK_WAIT(o) = stage4_break_wait(o->start_arg);
    sound_play(SOUND_BREAKING);
    o->substate++;
}

/*
 * @routine 07DF:4A5 RiseThenBecomeByArgument07DF
 * WHAT IT DOES: Kind $88 results step the rise list. Rises a dot a frame while the wait counts, then records the event and becomes the
 * kind the argument picks, at rest.
 * WAITS: no.
 */
static void rise_then_become(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (stage4_break_become_kind(o->start_arg) == 0x88)
        (void)object_play_list(slot, stage4_s4_list(S4S4_LIST_RISE));
    object_add_px_y_in_screen(o, -1);   /* the original takes one off Y's low byte: the screen and the fraction stay */
    if (--BREAK_WAIT(o) != 0)
        return;
    (void)record_object_event(slot);
    o->kind = stage4_break_become_kind(o->start_arg);
    o->state = 0;
    o->substate = 0;
    o->hitbox_dx = 0;
    o->hitbox_dy = 0;
    o->vy = 0;
}

/*
 * @routine 07DF:465 ByArgument07DFD465, 07DF:477 BySubstate07DFD477
 * WHAT IT DOES: The handler of the argument (both arguments run the same) goes by substate: 0 starts breaking, 1 rises and becomes
 * (the table has no more).
 * WAITS: no.
 */
static void by_argument(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: start_breaking(slot); break;
    case 1: rise_then_become(slot); break;
    /* The original's table has 2 entries (0 to 1), each named by a case above; a substate past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: by_argument: substate %u is past its table of 2 entries\n", (unsigned)(g.objects[slot].substate));
        exit(1);
    }
}

/*
 * @routine 07DF:402 ByState07DFD402
 * WHAT IT DOES: Goes to the breakable's state handler: 0 loads, 1 counts while hit, 2 goes by argument (the table has three).
 * WAITS: no.
 */
void stage4_kind_3a(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: load_breakable(slot); break;
    case 1: count_while_hit(slot); break;
    case 2: by_argument(slot); break;
    /* The original's table has 3 entries (0 to 2), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_3a: state %u is past its table of 3 entries\n", (unsigned)(g.objects[slot].state));
        exit(1);
    }
}

/*
 * @routine 07DF:52D ByState07DFD52D
 * WHAT IT DOES: Goes to the state's handler of the chain's object: 0 loads the record, 1 waits for the end of the stage and for the room to be
 * cleared, 2 sets the chain up, 3 swings, 4 shakes the anchor (the table has five).
 * WAITS: no.
 */
void stage4_kind_39(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: (void)object_load_record(slot); break;      /* the table's first word is $40D2, LoadObjectRecord (07DF:53F on the disc) */
    case 1: stage4_chain_leave_when_cleared(slot); break;
    case 2: stage4_chain_set_up(slot); break;
    case 3: stage4_chain_swing(slot); break;
    case 4: stage4_chain_shake(slot); break;
    /* The original's table has 5 entries (0 to 4), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_39: state %u is past its table of 5 entries\n", (unsigned)(g.objects[slot].state));
        exit(1);
    }
}

/*
 * @routine 07E0:065 FallingSpikeTrap07E0
 * WHAT IT DOES: State 0 loads the record. State 1 waits for the camera, then counts $20-$3F; state 2 counts and starts script $82 in the
 * slot start_arg names with a count of $10; state 3 counts back to state 1 with sound $4F.
 * WAITS: no.
 */
void stage4_kind_3d(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->state == 1) {
        if (object_px_x_in_screen(o) != 0)
            return;
        SPIKE_COUNT(o) = (uint8_t)((g.wave_counter & 0x1Fu) + 0x20u);
        o->state++;
        return;
    }
    if (o->state == 2) {
        if (--SPIKE_COUNT(o) != 0)
            return;
        script_slot_start(o->start_arg, SCRIPT_KIND_ONE, SCRIPT_SPIKES);
        SPIKE_COUNT(o) = 0x10;
        o->state++;
        return;
    }
    /* every state from 3 on, as the original's last branch */
    if (--SPIKE_COUNT(o) != 0)
        return;
    o->state = 0x01;
    sound_play(SOUND_SPIKE);
}

/*
 * @routine 07E0:0AE FlickeringTorch07E0
 * WHAT IT DOES: State 0 loads the record as sprite set 6. Then keeps the script of its slot (start_arg) running (one of two by the wave
 * counter) and steps the torch's list.
 * WAITS: no.
 */
void stage4_kind_32(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = 0x06;
        return;
    }
    if (g.script_slots[o->start_arg].kind == 0)
        script_slot_start(o->start_arg, SCRIPT_KIND_ONE, stage4_torch_script((g.wave_counter >> 2) & 0x01u));
    (void)object_play_list(slot, stage4_s4_list(S4S4_LIST_TORCH));
}

/*
 * @routine 07E0:0EC RaisedWhenFlag07E0
 * WHAT IT DOES: State 0 loads the record as sprite set 6, frame $1D. Once the stage's field $8C is set, rises 2 a frame until off the
 * top.
 * WAITS: no.
 */
void stage4_kind_4b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = 0x06;
        o->frame = 0x1D;
        return;
    }
    if (o->state == 1) {
        if (exit_route_asked(g.exit_route))
            o->state++;
        return;
    }
    object_add_px_y_in_screen(o, -2);   /* rises 2 a frame: the original takes two off Y's low byte, the screen and the fraction stay */
    if (object_px_y_in_screen(o) < 0x80u)
        return;                         /* cleared once the low byte has wrapped below 0 */
    object_clear(slot);
}

/*
 * @routine 07E0:115 PictureByArgument07E0
 * WHAT IT DOES: State 0 loads the record with the frame start_arg, sprite set 6.
 * WAITS: no.
 */
void stage4_kind_3c(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->frame = o->start_arg;
    o->sprite_set = 0x06;
}

/*
 * @routine 07E0:147 ExitDoorWhenHit07E0
 * WHAT IT DOES: A first hit with kind 7 in slot 5 marks it caught. With the door ready and not held, a hit of 1 or 2 takes the exit
 * start_arg's low digit plus one: sub-step 3, sound $90, a count of 4.
 * WAITS: no.
 */
static void exit_door_when_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (DOOR_CAUGHT(o) == 0) {
        if (o->hit_taken == 0 || g.objects[PLAYER_KIND_SEVEN_SLOT].kind != 0x07)
            return;
        g.kind7_caught = 0x01;
        DOOR_CAUGHT(o)++;
    }
    if (((g.stage_door_held ^ 0x01u) & g.door_ready) == 0)
        return;
    if (o->hit_taken == 0 || o->hit_taken >= 0x03)
        return;
    g.exit_route = exit_route_door(o->start_arg);
    g.sub_step = 0x03;
    sound_play(SOUND_EXIT);
    o->state++;
    DOOR_WAITS(o) = 0;
    DOOR_WAIT(o) = 0x04;
}

/*
 * @routine 07E0:190 NextWhenPart2_07E0
 * WHAT IT DOES: Goes on once the stage's field $85 is 2.
 * WAITS: no.
 */
static void next_when_part_2(unsigned slot)
{
    if (g.exit_step == 0x02)
        g.objects[slot].state++;
}

/*
 * @routine 07E0:19A FlagAfterFourWaits07E0
 * WHAT IT DOES: After four waits of DOOR_WAIT, goes on and sets bit 7 of the stage's field $8C.
 * WAITS: no.
 */
static void flag_after_four_waits(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--DOOR_WAIT(o) != 0)
        return;
    DOOR_WAITS(o)++;
    if (DOOR_WAITS(o) != 0x04) {
        DOOR_WAIT(o) = 0x04;
        return;
    }
    o->state++;
    exit_route_arrive(&g.exit_route);
}

/*
 * @routine 07E0:1B9 SetExitWhenFlagCleared07E0
 * WHAT IT DOES: Once bit 7 of the stage's field $8C is clear, goes on; Richter's progress bit 0 sets this argument's high digit to $A.
 * Field $8C becomes the argument plus one.
 * WAITS: no.
 */
static void set_exit_when_flag_cleared(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (exit_route_arrived_test(g.exit_route))
        return;
    o->state++;
    DOOR_WAIT(o) = 0x04;
    if ((g.progress_character & 0x01u) != 0)
        o->start_arg = (uint8_t)((o->start_arg & 0x0Fu) | 0xA0u);
    g.exit_route = exit_route_section_door(o->start_arg);
}

/*
 * @routine 07E0:129 ByState07E0D929
 * WHAT IT DOES: Goes to the exit door's state handler: 0 loads the record, 1 waits for a hit, 2 for the stage's part 2, 3 for the waits, 4 sets
 * the exit, 5 does nothing (the table has six).
 * WAITS: no.
 */
void stage4_kind_40(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: (void)object_load_record(slot); break;      /* the table's first word is $40D2, LoadObjectRecord (07E0:13B on the disc) */
    case 1: exit_door_when_hit(slot); break;
    case 2: next_when_part_2(slot); break;
    case 3: flag_after_four_waits(slot); break;
    case 4: set_exit_when_flag_cleared(slot); break;
    case 5: break;                      /* the table's sixth entry is the routine at 07E0:1DD, a bare RTS (stage04_objects_h.c: ByState07E0D929, table $D93B) */
    /* The original's table has 6 entries (0 to 5), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_40: state %u is past its table of 6 entries\n", (unsigned)(g.objects[slot].state));
        exit(1);
    }
}
