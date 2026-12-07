/*
 * stage12_boss.c: stage 12's kind $28 (the first boss, which flickers in, orbits, dives and throws; slot $10 holds it, and kind $29's
 * bits read its kind and state) and kind $2A (the debris its death spreads). Written from the
 * assembly (asm/rondo/object: checked_jump_b.s, hit_checks_b.s, jump_tables_b.s, calls_b*.s, leaf_b*.s, stage0c_objects_c.s).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage12_more_tables.h"
#include "math/math.h"
#include "object/stage12_more.h"
#include "player/player.h"

#define HIT_DEAD 0x80u                  /* hit_status bit 7: it was hit */
#define FREE_FIRST 0x30u                /* the free slots the kinds start things in: $30 to $3F */
#define FREE_END 0x40u
#define FREE_FIRST_HIGH 0x50u           /* FindFreeSlotFrom50: $50 to $53 */
#define FREE_END_HIGH 0x54u
#define KIND_BIT 0x29u                  /* the homing bit */
#define KIND_PIECE 0x2Bu                /* the piece a drip is */
#define KIND_DEBRIS 0x2Au
#define KIND_THROWN 0x9Eu
#define KIND_SPENT 0x9Cu
#define KIND_FLASH 0x83u                /* what a spent piece leaves at the top */
#define DEBRIS_FIRST_SLOT 0x20u         /* the death's twelve pieces: slots $20 to $2B */
#define DEBRIS_END_SLOT 0x2Cu

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* ---- kind $28: the first boss ---- */

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it flies at while it orbits */
    uint8_t timer;                      /* place 1 (work_e): frames of a wait */
    uint8_t frames;                     /* place 2 (work_f): counts every frame */
    uint8_t shown;                      /* place 3 (work_g): the frame it shows when it is not flickered out */
    uint8_t orbit;                      /* place 4 (work_h): frames of orbit left */
    uint8_t cycle;                      /* place 5 (work_i): its next move's place in the cycle */
} Stage12Boss;
OBJECT_OWN_FITS(Stage12Boss);

/* A piece a drip starts (kind $2B): its number is its first own byte, as stage12_kinds.c's. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;                     /* place 0 (work_d) */
} Stage12DripPiece;
OBJECT_OWN_FITS(Stage12DripPiece);

#define STATE_LOAD 0
#define STATE_FLICKER 1
#define STATE_ORBIT 2
#define STATE_MOVES 3
#define STATE_DEATH 4

#define LOAD_TIMER 0x70u
#define LOAD_ORBIT 0x80u
#define FLICKER_ON_BOX 0x02u
#define ORBIT_SOUND 0x29u
#define ORBIT_SOUND_MASK 0x1Fu
#define ORBIT_SPEED 0x00C0u
#define ORBIT_POINTS 4u
#define ORBIT_RATES 8u
#define SPAWN_SOUND 0x25u
#define SPAWN_FRAMES_WAIT 0x40u
#define RESTART_SOUND 0x75u
#define WIDE_HALF_W 0x08u
#define WIDE_HALF_H 0x2Cu
#define LOW_BOX_HALF_W 0x1Cu
#define LOW_BOX_HALF_H 0x10u
#define RISE_PULL 0x0018u               /* the Y speed's change a frame of the rise and the sinking */
#define RISE_TOP_Y 0x30u                /* it aims at the player's X from here (and from above the screen) */
#define AIM_RISE_Y 0x78u
#define AIM_RISE_SPEED 0x0300u
#define SINK_FLOOR_Y 0xB0u
#define SINK_WAIT 0x20u
#define RASTER_FROM_Y 0x7Eu
#define RASTER_EFFECT 0x0Bu
#define RASTER_LINE 0xC0u
#define DRIP_FROM_Y 0xA4u
#define DRIP_COUNT_MASK 0x03u
#define DRIP_SOUND 0x19u
#define DRIP_PIECE_Y 0xBEu
#define DRIP_NUMBER_MASK 0x0Fu
#define DRIP_AIM_X 0x0080u
#define DRIP_AIM_Y 0x0070u
#define DRIP_AIM_SPEED 0x0280u
#define TOP_Y 0x40u
#define STOP_WAIT 0x40u
#define FALL_FRAME_MASK 0x03u
#define THROW_COUNT_MASK 0x3Fu
#define THROW_ENTRIES 8u

/*
 * @routine 12DB:43A HitToState4_12DB
 * WHAT IT DOES: Under state 4, once it is hit it goes to state 4 and substate 0.
 * WAITS: no.
 */
static void boss_hit_to_death(Object *o)
{
    if (o->state >= STATE_DEATH || (o->hit_status & HIT_DEAD) == 0)
        return;
    o->state = STATE_DEATH;
    o->substate = 0;
}

/*
 * @routine 12DB:451 LoadThenWaits12DB
 * WHAT IT DOES: State 0. Its record, a timer of $70 and an orbit of $80 frames.
 * WAITS: no.
 */
static void boss_load(unsigned slot, Object *o)
{
    Stage12Boss *b = OBJECT_OWN(Stage12Boss, o);

    (void)object_load_record(slot);
    b->timer = LOAD_TIMER;
    b->orbit = LOAD_ORBIT;
}

/*
 * @routine 12DB:45F FlickerIn12DB
 * WHAT IT DOES: State 1. Its list plays; the frame it shows is kept and its frame is 0, which it takes back on the frames its flicker
 * mask (by the timer's high nibble, ANDed with its frame count's low three bits) allows, more often as the timer runs down. At the
 * timer's end it is hit-tested ($02) and goes on a state.
 * WAITS: no.
 */
static void boss_flicker(unsigned slot, Object *o)
{
    Stage12Boss *b = OBJECT_OWN(Stage12Boss, o);

    (void)object_play_list(slot, stage12_boss_flash_list());
    if (o->frame != 0)
        b->shown = o->frame;
    o->frame = 0;
    if (((b->frames & 0x07u) & stage12_boss_flicker_mask(b->timer >> 4)) != 0)
        o->frame = b->shown;
    if (--b->timer != 0)
        return;
    o->hitbox_on = FLICKER_ON_BOX;
    o->state++;
}

/*
 * @routine 12DB:4B2 OrbitTowardPoint12DB
 * WHAT IT DOES: State 2. Its list plays; each 32nd frame sound $29. It flies at $00C0 along its angle, and its angle turns toward
 * one of four points picked at random by a rate picked at random (the first pick is made first). After $80 frames it is in state 3,
 * substate 0.
 * WAITS: no.
 */
static void boss_orbit(unsigned slot, Object *o)
{
    Stage12Boss *b = OBJECT_OWN(Stage12Boss, o);
    unsigned point;
    uint8_t toward;
    uint8_t rate;

    (void)object_play_list(slot, stage12_boss_flash_list());
    if ((b->frames & ORBIT_SOUND_MASK) == 0)
        sound_play(ORBIT_SOUND);
    object_set_velocity_from_angle(o, b->angle, ORBIT_SPEED);
    object_apply_velocity(slot);
    point = next_random(&g.random) & (ORBIT_POINTS - 1u);
    toward = angle_between(object_px_x(o), object_px_y(o), stage12_boss_point_x(point), stage12_boss_point_y(point));
    rate = stage12_boss_rate(next_random(&g.random) & (ORBIT_RATES - 1u));
    b->angle = turn_angle_toward(b->angle, toward, rate);
    if (--b->orbit != 0)
        return;
    b->orbit = LOAD_ORBIT;
    o->state = STATE_MOVES;
    o->substate = 0;
}

/*
 * @routine 12DB:559 NextSubstateOrState2_12DB
 * WHAT IT DOES: Substate 0 of state 3. The next move of a cycle of eight (the table, by its cycle count); a 0 in the cycle means state
 * 2 (its substate 0 then).
 * WAITS: no.
 */
static void moves_next(Object *o)
{
    Stage12Boss *b = OBJECT_OWN(Stage12Boss, o);

    o->substate = stage12_boss_cycle(b->cycle & 0x07u);
    if (o->substate == 0)
        o->state = STATE_ORBIT;
    b->cycle++;
}

/*
 * @routine 12DB:578 WaitThenSubstate12DB_578
 * WHAT IT DOES: Substate 1. A timer of $40 and on a substate.
 * WAITS: no.
 */
static void moves_wait(Object *o)
{
    OBJECT_OWN(Stage12Boss, o)->timer = SPAWN_FRAMES_WAIT;
    o->substate++;
}

/*
 * @routine 12DB:581 ListCountSoundSpawn12DB
 * WHAT IT DOES: Substate 2. Its list plays while the timer counts down; at zero sound $25 and, in the first free slot from $50, a
 * kind $29 (the homing bit) at its place, and state 2.
 * WAITS: no.
 */
static void moves_spawn(unsigned slot, Object *o)
{
    int to;

    (void)object_play_list(slot, stage12_boss_spawn_list());
    if (--OBJECT_OWN(Stage12Boss, o)->timer != 0)
        return;
    sound_play(SPAWN_SOUND);
    to = object_find_free(FREE_FIRST_HIGH, FREE_END_HIGH);
    if (to < 0)
        return;
    object_start_at_place(KIND_BIT, slot, (unsigned)to);
    o->state = STATE_ORBIT;
}

/*
 * @routine 12DB:5B5 SoundRestartSubstate12DB_5B5
 * WHAT IT DOES: Substate 3. Sound $75, its animation starts over and on a substate.
 * WAITS: no.
 */
static void moves_restart(Object *o)
{
    sound_play(RESTART_SOUND);
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 12DB:5C4 ListThenWideBox12DB
 * WHAT IT DOES: Substate 4. Its list plays; at its end its hit box is $08 by $2C (half sizes), it has no Y speed and on a substate.
 * WAITS: no.
 */
static void moves_widen(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage12_boss_box_list()) != FRAME_LIST_ENDED)
        return;
    o->hitbox_half_w = WIDE_HALF_W;
    o->hitbox_half_h = WIDE_HALF_H;
    o->vy = 0;
    o->substate++;
}

/*
 * @routine 12DB:5F4 RiseThenAim12DB
 * WHAT IT DOES: Substate 5. Its list plays; it moves and its Y speed falls by $18 a frame. Once its Y is off the screen's top or
 * above $30 it flies at $0300 toward the point at the player's X, Y $78, and on a substate.
 * WAITS: no.
 */
/* The object's Y pixel is on the first screen (Y screen 0) and at or below `from`: the original's Y screen byte 0 and Y low byte >= from. */
static bool on_first_screen_from(const Object *o, unsigned from)
{
    return object_px_y(o) >= from && object_px_y(o) < 0x0100u;
}

static void moves_rise(unsigned slot, Object *o)
{
    const Object *player = &g.objects[PLAYER_SLOT];

    (void)object_play_list(slot, stage12_boss_move_list());
    object_apply_velocity(slot);
    o->vy = (int16_t)(o->vy - RISE_PULL);
    if (on_first_screen_from(o, RISE_TOP_Y))
        return;
    object_set_velocity_from_angle(o, angle_between(object_px_x(o), object_px_y(o), object_px_x(player), AIM_RISE_Y), AIM_RISE_SPEED);
    o->substate++;
}

/*
 * @routine 12DB:687 RasterWhenLow12DB
 * WHAT IT DOES: On the first screen from Y $7E down, the raster effect $0B from line $C0; otherwise none.
 * WAITS: no.
 */
static void raster_when_low(const Object *o)
{
    if (on_first_screen_from(o, RASTER_FROM_Y)) {
        g.raster_effect = RASTER_EFFECT;
        g.raster_arg = RASTER_LINE;
        return;
    }
    g.raster_effect = 0;
    g.raster_arg = 0;
}

/*
 * @routine 12DB:6A1 DripWhenLow12DB
 * WHAT IT DOES: On the first screen from Y $A4 down, every fourth frame (its count's low two bits clear), in the first free slot from
 * $30: sound $19 and a kind $2B at its place at Y $BE, its number a random 0 to $0F.
 * WAITS: no.
 */
static void drip_when_low(unsigned slot, Object *o)
{
    const Stage12Boss *b = OBJECT_OWN(Stage12Boss, o);
    int to;

    if (!on_first_screen_from(o, DRIP_FROM_Y))
        return;
    if ((b->frames & DRIP_COUNT_MASK) != 0)
        return;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    sound_play(DRIP_SOUND);
    object_start_at_place(KIND_PIECE, slot, (unsigned)to);
    object_set_px_y_in_screen(&g.objects[to], DRIP_PIECE_Y);   /* the original writes the Y's low byte alone (calls_b11.c) */
    OBJECT_OWN(Stage12DripPiece, &g.objects[to])->number = (uint8_t)(next_random(&g.random) & DRIP_NUMBER_MASK);
}

/*
 * @routine 12DB:643 SinkToB0_12DB
 * WHAT IT DOES: Substate 6. Its list plays; it moves, rasters and drips, and its Y speed grows by $18 a frame. Once it is on the first
 * screen at Y $B0 or lower it stops at $B0, its timer is $20 and on a substate.
 * WAITS: no.
 */
static void moves_sink(unsigned slot, Object *o)
{
    (void)object_play_list(slot, stage12_boss_move_list());
    object_apply_velocity(slot);
    raster_when_low(o);
    drip_when_low(slot, o);
    o->vy = (int16_t)(o->vy + RISE_PULL);
    if (!on_first_screen_from(o, SINK_FLOOR_Y))
        return;
    object_set_px_y_in_screen(o, SINK_FLOOR_Y);         /* the original writes the Y's low byte alone (calls_b20.c) */
    OBJECT_OWN(Stage12Boss, o)->timer = SINK_WAIT;
    o->substate++;
}

/*
 * @routine 12DB:6D1 DripThenAim12DB
 * WHAT IT DOES: Substate 7. Its list plays; it rasters and drips; when the timer counts out it flies at $0280 toward the point
 * ($80, $70) and on a substate.
 * WAITS: no.
 */
static void moves_drip(unsigned slot, Object *o)
{
    (void)object_play_list(slot, stage12_boss_move_list());
    raster_when_low(o);
    drip_when_low(slot, o);
    if (--OBJECT_OWN(Stage12Boss, o)->timer != 0)
        return;
    object_set_velocity_from_angle(o, angle_between(object_px_x(o), object_px_y(o), DRIP_AIM_X, DRIP_AIM_Y), DRIP_AIM_SPEED);
    o->substate++;
}

/*
 * @routine 12DB:70B RiseToTop12DB
 * WHAT IT DOES: Substate 8. Its list plays; it moves, rasters and drips, and its Y speed falls by $18 a frame. Once its Y's low byte
 * is under $40 it stops there, its animation starts over and on a substate.
 * WAITS: no.
 */
static void moves_top(unsigned slot, Object *o)
{
    (void)object_play_list(slot, stage12_boss_move_list());
    object_apply_velocity(slot);
    raster_when_low(o);
    drip_when_low(slot, o);
    o->vy = (int16_t)(o->vy - RISE_PULL);
    /* the original tests and writes the Y's low byte alone, whatever the screen byte (calls_b19.c: y_lo >= $40, then y_lo = $40) */
    if (object_px_y_in_screen(o) >= TOP_Y)
        return;
    object_set_px_y_in_screen(o, TOP_Y);
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 12DB:746 ListThenBox12DB
 * WHAT IT DOES: Substate 9. Its list plays; at its end its hit box is $1C by $10 (half sizes) and state 2.
 * WAITS: no.
 */
static void moves_end(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage12_boss_end_list()) != FRAME_LIST_ENDED)
        return;
    o->hitbox_half_w = LOW_BOX_HALF_W;
    o->hitbox_half_h = LOW_BOX_HALF_H;
    o->state = STATE_ORBIT;
}

/*
 * @routine 12DB:533 JumpByPhaseTable12DB533
 * WHAT IT DOES: State 3: the move for its substate, 0 to 9 (the table at $B545).
 * WAITS: no.
 */
static void boss_moves(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0: moves_next(o); break;
    case 1: moves_wait(o); break;
    case 2: moves_spawn(slot, o); break;
    case 3: moves_restart(o); break;
    case 4: moves_widen(slot, o); break;
    case 5: moves_rise(slot, o); break;
    case 6: moves_sink(slot, o); break;
    case 7: moves_drip(slot, o); break;
    case 8: moves_top(slot, o); break;
    case 9: moves_end(slot, o); break;
    default: stage12_stop_unhandled("stage12 boss moves (JumpByPhaseTable12DB533)", "substate", o->substate, 9);
    }
}

/*
 * @routine 12DB:7DF ThrowOnCounts12DB
 * WHAT IT DOES: When its frame count's low six bits are the first of the table's eight counts they equal, a kind $9E in the first
 * free slot from $30 at its place, its speeds' high bytes the table's pair for that count, moved by.
 * WAITS: no.
 */
static void death_throw(unsigned slot, Object *o)
{
    const Stage12Boss *b = OBJECT_OWN(Stage12Boss, o);
    unsigned entry;
    int to;

    for (entry = 0; entry < THROW_ENTRIES; entry++) {
        if ((b->frames & THROW_COUNT_MASK) == stage12_boss_throw_count(entry))
            break;
    }
    if (entry == THROW_ENTRIES)
        return;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    object_start_at_place(KIND_THROWN, slot, (unsigned)to);
    g.objects[to].vx = stage12_boss_throw_vx(entry);
    g.objects[to].vy = stage12_boss_throw_vy(entry);
    object_apply_velocity((unsigned)to);
}

/*
 * @routine 12DB:788 StopAndClearRaster12DB
 * WHAT IT DOES: Substate 0 of state 4. No raster effect, no hit box, its animation starts over, no speed, a timer of $40 and on a
 * substate.
 * WAITS: no.
 */
static void death_stop(Object *o)
{
    g.raster_effect = 0;
    g.raster_arg = 0;
    o->hitbox_on = 0;
    restart_animation(o);
    o->vx = 0;
    o->vy = 0;
    OBJECT_OWN(Stage12Boss, o)->timer = STOP_WAIT;
    o->substate++;
}

/*
 * @routine 12DC:02E StartKind2AIn32To43_12DC
 * WHAT IT DOES: A kind $2A at its place in each of slots $20 to $2B (cleared first).
 * WAITS: no.
 */
static void death_spread(unsigned slot)
{
    for (unsigned to = DEBRIS_FIRST_SLOT; to < DEBRIS_END_SLOT; to++) {
        object_clear(to);
        object_start_at_place(KIND_DEBRIS, slot, to);
    }
}

/*
 * @routine 12DB:7AA FallBurstsThenKind2A12DB
 * WHAT IT DOES: Substate 1 of state 4. It throws on its counts; the timer counts down and at zero the twelve pieces start and it goes.
 * Otherwise, on every fourth frame, its list plays, it moves and its Y speed grows by $18.
 * WAITS: no.
 */
static void death_fall(unsigned slot, Object *o)
{
    Stage12Boss *b = OBJECT_OWN(Stage12Boss, o);

    death_throw(slot, o);
    if (--b->timer == 0) {
        death_spread(slot);
        object_clear(slot);
        return;
    }
    if ((b->frames & FALL_FRAME_MASK) != 0)
        return;
    (void)object_play_list(slot, stage12_boss_flash_list());
    object_apply_velocity(slot);
    o->vy = (int16_t)(o->vy + RISE_PULL);
}

/*
 * @routine 12DB:772 JumpByPhaseTable12DB772
 * WHAT IT DOES: State 4: the move for its substate, 0 stops it and 1 lets it fall and throw.
 * WAITS: no.
 */
static void boss_death(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0: death_stop(o); break;
    case 1: death_fall(slot, o); break;
    default: stage12_stop_unhandled("stage12 boss death (JumpByPhaseTable12DB772)", "substate", o->substate, 1);
    }
}

/*
 * @routine 12DB:418 CheckedJump12DB418
 * WHAT IT DOES: Kind $28. It counts its frames; under state 4, once hit, it goes to state 4 (substate 0); then the handler of its state:
 * 0 loads, 1 flickers in, 2 orbits, 3 makes its moves, 4 dies.
 * WAITS: no.
 */
void stage12_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];

    OBJECT_OWN(Stage12Boss, o)->frames++;
    boss_hit_to_death(o);
    switch (o->state) {
    case STATE_LOAD: boss_load(slot, o); break;
    case STATE_FLICKER: boss_flicker(slot, o); break;
    case STATE_ORBIT: boss_orbit(slot, o); break;
    case STATE_MOVES: boss_moves(slot, o); break;
    case STATE_DEATH: boss_death(slot, o); break;
    default: stage12_stop_unhandled("stage12_kind_28 (CheckedJump12DB418)", "state", o->state, 4);
    }
}

/* ---- kind $2A: the debris ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t age;                        /* place 0 (work_d): counts every frame */
    uint8_t wait;                       /* place 1 (work_e): frames it flies for */
} Stage12Debris;
OBJECT_OWN_FITS(Stage12Debris);

#define DEBRIS_TOP_Y 0x18u              /* it ends at or above this Y on the first screen */

/*
 * @routine 12DC:0E1 LoadSpreadBySlot12DC
 * WHAT IT DOES: State 0. Its record; by its slot less $20: its wait, its first step (the table's pair of whole speeds, moved by), no X
 * speed and the Y speed the table gives.
 * WAITS: no.
 */
static void debris_load(unsigned slot, Object *o)
{
    unsigned number = (uint8_t)(slot - DEBRIS_FIRST_SLOT);

    (void)object_load_record(slot);
    OBJECT_OWN(Stage12Debris, o)->wait = stage12_debris_wait(number);
    o->vx = stage12_debris_step_x(number);
    o->vy = stage12_debris_step_y(number);
    object_apply_velocity(slot);
    o->vx = 0;
    o->vy = stage12_debris_vy(number);
}

/*
 * @routine 12DC:16F DebrisFallThenGround12DC
 * WHAT IT DOES: State 1. Its list plays and its wait counts down. While time is left, it is not above the screen and, on the first
 * screen, is at Y $18 or lower, on every other frame (its age's bit 0 clear) it moves and its X speed takes the table's word for its
 * slot and its Y speed falls by the table's byte. Else it becomes kind $9C (state 0) and, if a slot is free from $30, a kind $83 starts
 * at its place there (its Y held to $18 at the top).
 * WAITS: no.
 */
static void debris_fall(unsigned slot, Object *o)
{
    Stage12Debris *d = OBJECT_OWN(Stage12Debris, o);
    unsigned number = (uint8_t)(slot - DEBRIS_FIRST_SLOT);
    int to;

    (void)object_play_list(slot, stage12_debris_list());
    /* continues while the signed whole Y is at or below $18 (calls_b27.c: a negative Y screen, or screen 0 with the low byte under $18, grounds it) */
    if (--d->wait != 0 && object_px_y_signed(o) >= (int16_t)DEBRIS_TOP_Y) {
        if ((d->age & 0x01u) != 0)
            return;
        object_apply_velocity(slot);
        o->vx = (int16_t)(o->vx + stage12_debris_step(number));
        o->vy = (int16_t)(o->vy - stage12_debris_lift(number));
        return;
    }
    o->kind = KIND_SPENT;
    o->state = 0;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    /* the original writes both the Y screen byte (0) and the low byte here (calls_b27.c:DebrisFallThenGround12DC), so the whole pixel */
    if (!on_first_screen_from(o, DEBRIS_TOP_Y))
        object_set_px_y(o, DEBRIS_TOP_Y);
    object_start_at_place(KIND_FLASH, slot, (unsigned)to);
}

/*
 * @routine 12DC:0C8 CheckedJump12DC0C8
 * WHAT IT DOES: Kind $2A. It counts its age; then the handler of its state: 0 loads, 1 flies and falls.
 * WAITS: no.
 */
void stage12_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];

    OBJECT_OWN(Stage12Debris, o)->age++;
    switch (o->state) {
    case 0: debris_load(slot, o); break;
    case 1: debris_fall(slot, o); break;
    default: stage12_stop_unhandled("stage12_kind_2a (CheckedJump12DC0C8)", "state", o->state, 1);
    }
}
