/*
 * stage5_e.c: zStage 5's drops, doors, lift platform, fish and summoner (the record's stage05_objects_e.c, runs D81C
 * to DDE0): kinds $30 (the platform), $3D (a splash), $3E (a trail), $3F (the drip emitter), $45 (the fish spawner), $46 (the
 * leaping fish), $48 and $49 (the doors), and the summoner's substates, which a kind of another file runs.
 *
 * The kinds' own bytes: work_d the object's wait or the drop it follows or its own state flag (the record's piece_next), work_e
 * a count or pick (piece_place), work_f the minion's slot or the drift's turns (swoop_speed_lo), work_h the fish's paling
 * (fall_lo).
 */
#include "audio/audio.h"
#include "data/stage5_e_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage5.h"

#define NEXT(o) ((o)->work_d)
#define PLACE(o) ((o)->work_e)
#define SWOOP_LO(o) ((o)->work_f)
#define PALE(o) ((o)->work_h)

#define FIND_DROP_FIRST 0x30u           /* the drip emitter's slots $30 to $33 */
#define FIND_DROP_END 0x34u
#define MINION_FIRST 0x34u              /* the summoner's slots $34 to $37 */
#define MINION_END 0x38u
#define DROP_KIND 0x3Cu
#define FISH_KIND 0x46u
#define RIDE_WIDTH 0x30u                /* the platform's contact box, as ContactWithPlayer takes it */
#define RIDE_HEIGHT 0x16u
#define FLOAT_LINE 0x9Cu                /* the platform floats to this Y */
#define PLAYER_SLOT 0u

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* ---- the summoner (substates of a kind of the stage's, by BySubstate0940D81C's table) ---- */

/*
 * @routine 0940:06F EndSummon0940
 * WHAT IT DOES: State 2, substate 0.
 * WAITS: no.
 */
static void end_summon(Object *o)
{
    o->state = 0x02;
    o->substate = 0;
}

/*
 * @routine 0940:01C BySubstate0940D81C
 * WHAT IT DOES: Goes to the substate's handler: 0 picks one of two kinds at random and goes to the next substate; 1 starts the
 * picked kind in an empty slot of $34 to $37 facing this way, each keeping the other's slot (with none, state 2); 2 waits
 * until the minion's slot no longer holds its kind, then state 2.
 * @routine 0940:034 PickMinionKind0940, 0940:040 StartMinion0940, 0940:078 WaitWhileMinionLives0940
 * WAITS: no.
 */
void stage5_by_substate_summon(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned to;

    switch (o->substate) {
    case 0:
        PLACE(o) = (uint8_t)(next_random(g.random) & 0x01u);
        o->substate++;
        break;
    case 1:
        for (to = MINION_FIRST; to < MINION_END; to++)
            if (g.objects[to].kind == 0)
                break;
        if (to == MINION_END) {
            end_summon(o);
            break;
        }
        object_start_at_place(stage5_minion_kind(PLACE(o)), slot, to);
        g.objects[to].facing_left = o->facing_left;
        NEXT(&g.objects[to]) = (uint8_t)slot;
        SWOOP_LO(o) = (uint8_t)to;
        o->substate++;
        break;
    case 2:
        if (g.objects[SWOOP_LO(o)].kind != stage5_minion_kind(PLACE(o)))
            end_summon(o);
        break;
    default:
        break;                                  /* the table has three handlers: a later substate is never reached */
    }
}

/* ---- the drops ---- */

/*
 * @routine 0940:08B DripEmitter0940
 * WHAT IT DOES: State 0 loads it off the right with a wait. Every wait starts a kind $3C drop with a random argument in an empty
 * slot of $30 to $33.
 * WAITS: no.
 */
void stage5_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->x_hi = 0x01;
        o->x_lo = 0x20;
        NEXT(o) = 0x20;
        return;
    }
    if (--NEXT(o) != 0)
        return;
    NEXT(o) = 0xE0;
    for (to = FIND_DROP_FIRST; to < FIND_DROP_END; to++)
        if (g.objects[to].kind == 0)
            break;
    if (to == FIND_DROP_END)
        return;
    object_clear(to);
    object_start_at_place(DROP_KIND, slot, to);
    g.objects[to].start_arg = (uint8_t)(next_random(g.random) & 0x07u);
}

/*
 * @routine 0940:0CB SplashOfDrop0940
 * WHAT IT DOES: State 0 loads it. While its drop (work_d) is kind $3C, steps the splash's list with the frame's X offset; else
 * cleared.
 * WAITS: no.
 */
void stage5_kind_3d(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->hitbox_dy = 0x02;
        return;
    }
    if (g.objects[NEXT(o)].kind != DROP_KIND) {
        object_clear(slot);
        return;
    }
    if (object_step_frames(slot, stage5_splash_list()) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    o->hitbox_dx = stage5_splash_dx((uint8_t)(o->frame - 0x8Au));
}

/*
 * @routine 0940:129 TrailOfDrop0940
 * WHAT IT DOES: As SplashOfDrop0940 with the trail's list and both offsets.
 * WAITS: no.
 */
void stage5_kind_3e(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t row;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (g.objects[NEXT(o)].kind != DROP_KIND) {
        object_clear(slot);
        return;
    }
    if (object_step_frames(slot, stage5_trail_list()) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    row = (uint8_t)((uint8_t)(o->frame - 0x8Eu) << 1);
    o->hitbox_dx = stage5_trail_offset(row, 0);
    o->hitbox_dy = stage5_trail_offset(row, 1);
}

/* ---- the doors ---- */

/*
 * @routine 0940:19C ReadyDoorThenExit0940
 * WHAT IT DOES: Sets the door ready and runs the exit door (ExitWhenDoorHit093A).
 * WAITS: no.
 */
void stage5_kind_49(unsigned slot)
{
    g.door_ready = 0x01;
    stage5_exit_when_door_hit(slot);
}

/*
 * @routine 0940:1A4 ReadyDoorThenTrigger0940
 * WHAT IT DOES: Sets the door ready and runs the stage trigger object (the same bytes as stage 2's).
 * WAITS: no.
 */
void stage5_kind_48(unsigned slot)
{
    g.door_ready = 0x01;
    stage2_kind_28(slot);
}

/* ---- the lift platform (kind $30) ---- */

/*
 * @routine 0940:29A FloatToLine0940
 * WHAT IT DOES: Moves down the Y speed; at or past the line stops there, else eases the speed upward by $40.
 * WAITS: no.
 */
void stage5_float_to_line(uint8_t line, unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t speed;

    object_apply_velocity_y(slot);
    if (o->y_lo > line) {
        speed = o->vy_lo;
        o->vy_lo = (uint8_t)(speed - 0x40u);
        o->vy_hi = (uint8_t)(o->vy_hi - (speed < 0x40u));
        return;
    }
    o->y_lo = line;
    o->vy_hi = 0;
    o->vy_lo = 0;
}

/*
 * @routine 0940:2C6 DriftWithTheCurrent0940
 * WHAT IT DOES: Steps the drift's list (odd numbers' frames 6 on). At the argument's end frame turns back at -$0190; else eases
 * toward rest from the left, and moves sideways.
 * WAITS: no.
 */
static void drift_with_the_current(unsigned slot)
{
    Object *o = &g.objects[slot];
    bool turned = false;
    uint8_t speed;

    if (object_step_frames(slot, stage5_drift_list()) == FRAME_CHANGED) {
        uint8_t arg = o->start_arg;

        if (arg != 0)
            o->frame = (uint8_t)(o->frame + 0x06u);
        if (o->frame == stage5_drift_end_frame(arg)) {
            SWOOP_LO(o)++;
            o->vx_hi = 0xFE;
            o->vx_lo = 0x70;
            turned = true;
        }
    }
    if (!turned) {
        speed = o->vx_lo;
        o->vx_lo = (uint8_t)(speed + 0x04u);
        speed = (uint8_t)(o->vx_hi + (speed >= 0xFCu));
        o->vx_hi = speed;
        if ((speed & 0x80u) == 0) {
            o->vx_hi = 0;
            o->vx_lo = 0;
        }
    }
    object_apply_velocity_x(slot);
}

/*
 * @routine 0940:320 MoveAgainstScrollBand0940
 * WHAT IT DOES: Moves the object against its scroll band's movement this frame, in X and Y: the band's scroll less the main
 * one, subtracted from the position.
 * WAITS: no.
 */
static void move_against_scroll_band(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned band = o->scroll_band & 0x7Fu;
    uint8_t value, step, across_frac, across, down_frac, down, wide;
    bool borrow;
    unsigned sum;

    value = g.scroll_x_frac[band];
    step = g.band_first[band];
    across_frac = (uint8_t)(value - step);
    borrow = value < step;
    value = g.scroll_x_lo[band];
    step = g.band_bgx_lo[band];
    across = (uint8_t)(value - step - borrow);
    value = g.scroll_y_frac[band];
    step = g.band_fourth[band];
    borrow = value < step;
    down_frac = (uint8_t)(value - step);
    if (band < sizeof g.band_y_frac_step)
        g.band_y_frac_step[band] = down_frac;
    value = g.scroll_y_lo[band];
    step = g.band_bgy_lo[band];
    down = (uint8_t)(value - step - borrow);
    wide = (across & 0x80u) ? 0xFF : 0x00;
    value = o->x_frac;
    o->x_frac = (uint8_t)(value - across_frac);
    borrow = value < across_frac;
    value = o->x_lo;
    o->x_lo = (uint8_t)(value - across - borrow);
    sum = (unsigned)across + borrow;
    borrow = value < sum;
    o->x_hi = (uint8_t)(o->x_hi - wide - borrow);
    wide = (down & 0x80u) ? 0xFF : 0x00;
    o->y_frac = (uint8_t)(o->y_frac - down_frac);
    value = o->y_lo;
    o->y_lo = (uint8_t)(value - down);
    borrow = value < down;
    o->y_hi = (uint8_t)(o->y_hi - wide - borrow);
}

/* The player's hold while the platform carries him: state, pose and the platform's own flags. */
static void hold_player_for_ride(unsigned slot, uint8_t place)
{
    Object *o = &g.objects[slot];

    g.objects[PLAYER_SLOT].work_e = place;
    g.start_pose = 0x02;
    g.objects[PLAYER_SLOT].work_f = 0;
    o->loop_flags = (uint8_t)(o->loop_flags | 0x01u);
    o->state++;                                 /* NextStateOfPlatform0940 */
}

/*
 * @routine 0940:1C6 ElevatorWaitForRider0940
 * WHAT IT DOES: A platform: frame 7 for odd numbers. Once the player stands on it, starts a kind $33 below (slot $10) and: even
 * numbers sink at $0140 with a wait; the others hold the player with $40, mark the new object's argument and go on twice.
 * WAITS: no.
 */
static void elevator_wait_for_rider(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->start_arg & 0x01u)
        o->frame = 0x07;
    if (!object_contact_with_player(slot, RIDE_WIDTH, RIDE_HEIGHT))
        return;
    object_clear(0x10);
    object_start_at_place(0x33, slot, 0x10);
    if (o->start_arg & 0x01u) {
        hold_player_for_ride(slot, 0x40);        /* HoldPlayerForOtherRide0940: marks the other object, goes on again */
        g.objects[0x10].start_arg = 0x01;
        o->state++;
        return;
    }
    o->vy_hi = 0x01;
    o->vy_lo = 0x40;
    NEXT(o) = 0x01;
    PLACE(o) = 0x80;
    hold_player_for_ride(slot, 0x80);
}

/*
 * @routine 0940:224 FloatThenNext0940
 * WHAT IT DOES: With the player's weight, floats to Y $9C; the wait over, on.
 * WAITS: no.
 */
static void float_then_next(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_contact_with_player(slot, RIDE_WIDTH, RIDE_HEIGHT);
    stage5_float_to_line(FLOAT_LINE, slot);
    if (--PLACE(o) == 0)
        o->state++;
}

/*
 * @routine 0940:23D RideAndCarryPlayer0940
 * WHAT IT DOES: Follows the scroll bands, floats to Y $9C and drifts. After its wait, a standing player is pushed along, with a
 * dip as they step on.
 * WAITS: no.
 */
static void ride_and_carry_player(unsigned slot)
{
    Object *o = &g.objects[slot];

    move_against_scroll_band(slot);
    stage5_float_to_line(FLOAT_LINE, slot);
    drift_with_the_current(slot);
    if (PLACE(o) != 0) {
        PLACE(o)--;
        return;
    }
    if (!object_contact_with_player(slot, RIDE_WIDTH, RIDE_HEIGHT)) {
        if (NEXT(o) != 0)
            PLACE(o) = 0x08;
        NEXT(o) = 0;
        return;
    }
    g.player_push = (uint8_t)((g.player_push | 0x10u) & 0xF9u);
    g.push_x = (uint16_t)(o->vx_hi << 8 | o->vx_lo);
    if (NEXT(o) == 0 && o->y_lo == FLOAT_LINE) {
        o->vy_hi = 0x01;
        o->vy_lo = 0x40;
    }
    NEXT(o) = 0x01;
}

/*
 * @routine 0940:1AC ByState0940D9AC
 * WHAT IT DOES: Goes to the state's handler: 0 loads the record, 1 waits for the rider, 2 floats and counts, 3 carries the player
 * (the table has no more).
 * WAITS: no.
 */
void stage5_kind_30(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: (void)object_load_record(slot); break;
    case 1: elevator_wait_for_rider(slot); break;
    case 2: float_then_next(slot); break;
    case 3: ride_and_carry_player(slot); break;
    default: break;                             /* the original would jump into what follows the table: never reached */
    }
}

/* ---- the fish ---- */

/*
 * @routine 0940:4C6 SpawnAtScreensEnds0940
 * WHAT IT DOES: On map screens other than 0 and 3, every wait starts a kind $46 object in a free slot from $20; the next wait is
 * this one's argument, or $20 before screen 3.
 * WAITS: no.
 */
void stage5_kind_45(unsigned slot)
{
    Object *o = &g.objects[slot];
    int found;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (g.x_hi_screen[0] == 0 || g.x_hi_screen[0] == 0x03)
        return;
    if (NEXT(o) != 0) {
        NEXT(o)--;
        return;
    }
    found = object_find_free(0x20, 0x40);
    if (found < 0)
        return;
    g.objects[found].kind = FISH_KIND;
    NEXT(o) = o->start_arg;
    if (g.x_hi_screen[0] >= 0x03)
        return;
    NEXT(o) = 0x20;
}

/*
 * @routine 0940:5C0 FishSink0940
 * WHAT IT DOES: Palette $8B, moves down and is cleared when the sinking list ends.
 * WAITS: no.
 */
static void fish_sink(unsigned slot)
{
    g.objects[slot].sprite_attr = 0x8B;
    object_apply_velocity_y(slot);
    if (object_step_frames(slot, stage5_fish_sink_list()) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/*
 * @routine 0940:54A FishFlight0940
 * WHAT IT DOES: State 1: a hit turns it into sprite set 3 rising slowly; else its paling counts out, at Y $A0 to $AF bursting
 * debris, moving and falling while the flight list steps. Later states sink.
 * WAITS: no.
 */
static void fish_flight(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 1) {
        fish_sink(slot);
        return;
    }
    if (o->hit_status & 0x80u) {
        restart_animation(o);
        o->hitbox_on = 0;
        o->sprite_set = 0x03;
        o->frame = 0;
        o->vy_hi = 0xFE;
        o->vy_lo = 0x80;
        o->state++;
        return;
    }
    if (PALE(o) != 0) {
        o->sprite_attr = (uint8_t)((PALE(o) >> 4) + 0x8C);
        PALE(o)--;
    }
    if ((o->y_lo & 0xF0u) == 0xA0) {
        sound_play(0x23);
        start_debris_burst(slot, 0);
        o->sprite_attr = 0x8F;
    }
    object_apply_velocity(slot);
    object_apply_gravity(slot);
    (void)object_step_frames(slot, stage5_fish_flight_list());
}

/*
 * @routine 0940:4FD FishLeapOut0940
 * WHAT IT DOES: State 0: loads it with attribute $8F at a random place, facing the player, leaping at -$0A with sound $98. Later
 * states fly.
 * WAITS: no.
 */
void stage5_kind_46(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        fish_flight(slot);
        return;
    }
    (void)object_load_record(slot);
    o->sprite_attr = 0x8F;
    o->y_lo = stage5_fish_y((uint8_t)(next_random(g.random) & 0x03u));
    o->x_lo = stage5_fish_x((uint8_t)(next_random(g.random) & 0x07u));
    o->facing_left = (uint8_t)(object_side_of_player(slot) & 0x01u);
    o->vy_hi = 0xF6;
    o->vy_lo = 0x80;
    PALE(o) = 0x40;
    sound_play(0x98);
}
