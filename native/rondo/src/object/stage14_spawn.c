/*
 * stage14_spawn.c: zStage 14's flying creatures and what they throw (the objects' overlay at sector 1619, kinds $2B to $34), written
 * from the reference C (src/rondo: enemies_l8_st26.c, calls_b27.c, calls_b20.c, calls_b18.c, calls_b4.c, calls_b.c, calls_b2.c,
 * stage0e_objects_c.c, calls_b26.c, calls_b36.c, calls_b32.c, calls_b21.c, calls_b34.c, calls_b5.c, calls_b39.c, hit_checks_b.c).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage14_tables.h"
#include "math/math.h"
#include "object/stage14.h"
#include "object/stage5_level.h"
#include "player/player.h"
#include "system/channels.h"

#define FIRST_SLOT_30 0x30u             /* FindFreeSlotFrom30: slots $30 to $3F */
#define END_SLOT_30 0x40u
#define HIT_DEAD 0x80u                  /* hit_status bit 7 */
#define HIT_BIT(o) (((o)->hit_status & HIT_DEAD) != 0)

/* Table entries counted from the disc (sector 1619): the tables end where the next one or code begins. */
#define FLIER_STATES 3u                 /* $B1D8: $B1DE $B255 $B2A1, then $D220 */
#define RIDER_STATES 3u                 /* $B2F4: $B2FA $B303 $B319, then $D220 */
#define PEST_STATES 5u                  /* $B337: $B37F $B388 $B3B7 $B4BE $B533, then code */
#define HEAD_STATES 4u                  /* $B61D: $B63D $B646 $B68D $B71E, then code */
#define FACINGS 2u                      /* $B58D, $B58F, $B591: a byte a facing, then the next table */
#define PIECE_PICKS 8u                  /* $B773: four bytes a pick, eight picks */

static void stop(const char *where, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: stage14_spawn.c %s: %u is past the %u entries of the table\n", where, value, limit);
    exit(1);
}

/* The first slot from `first` to `end` with no kind, as the original's own scans find it: not emptied. -1 when there is none. */
static int first_empty(unsigned first, unsigned end)
{
    for (unsigned s = first; s < end; s++) {
        if (g.objects[s].kind == 0)
            return (int)s;
    }
    return -1;
}

#define SCREEN_PIXELS 0x0100u

/* @routine 161B:112 CapPlayerXOnScreen1: on the scroll's screen 1 the player's X low byte is kept at $36 or more. */
static void cap_player_x_on_screen_1(void)
{
    Object *p = &g.objects[PLAYER_SLOT];
    uint16_t scroll = scroll_level_x(0);

    if (scroll < SCREEN_PIXELS || scroll >= 2u * SCREEN_PIXELS)     /* the scroll's screen is 1 (enemies_l8_st26.c:246) */
        return;
    if (object_px_x_in_screen(p) >= 0x36)       /* the player's x_lo alone (enemies_l8_st26.c:246-253) */
        return;
    object_set_px_x_in_screen(p, 0x36);
}

/* Kind $2B's own state: the frames it waits before the next, and the number it gives the next it starts. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d) */
    uint8_t count;                      /* place 1 (work_e): counts the objects of kind $2C it has started */
} Stage14SpawnerOwn;
OBJECT_OWN_FITS(Stage14SpawnerOwn);

#define SPAWNER_LIST_CHANNEL 3u
#define SPAWNER_LIST 0x8D
#define PAIR_FIRST 0x1Au                /* the slots a kind $2C is started in: $1A to $1F */
#define SLOTS_END 0x20u
#define FLIER_KIND 0x2C
#define DIVER_FIRST 0x11u               /* the slots a kind $55 is started in: $11 to $1F */
#define DIVER_KIND 0x55
#define DIVER_WAIT 0xD0
#define SCROLL_X_FIRST_FROM 0x01A0u     /* the window of the scroll's X: from screen 1 offset $A0 to screen 9 offset $20 (enemies_l8_st26.c:750-767) */
#define SCROLL_X_LAST_UNTIL 0x0920u
#define SCROLL_X_SCREEN_1 0x0100u       /* and the screens before 1 */
#define SCROLL_Y_UNTIL 0x01D0u          /* the scroll's Y: screens 0 and 1, the offset under $D0 (enemies_l8_st26.c:784-790) */
#define SCROLL_Y_SCREENS_END 0x0200u
#define SCROLL_Y_OFFSET_END 0xD0u

/*
 * @routine 161B:126 SpawnerWithScrollGates
 * WHAT IT DOES: Kind $2B. State 0: its record. State 1: with a start argument, list $8D on list channel 3; on. After that: with no
 * start argument the player's X is kept at $36 or more on screen 1; its wait counts down; then, if a slot from $1A to $1F has no kind:
 * with no start argument and the scroll's X inside its window (a screen under 9 passes unless it is screen 1 under offset $A0; a
 * screen of 9 or more passes only as screen 9 under offset $20) it starts a kind $2C there, its start argument its count (which counts
 * on), and waits $80 to $BF; with a start argument and the scroll's Y on screen 0 or 1 under offset $D0, it empties the first slot
 * from $11 to $1F with no kind, starts a kind $55 there and waits $D0.
 * WAITS: no.
 */
void stage14_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14SpawnerOwn *own = OBJECT_OWN(Stage14SpawnerOwn, o);
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->state == 1) {
        if (o->start_arg != 0)
            list_channel_start(SPAWNER_LIST_CHANNEL, LIST_KIND_ONCE, SPAWNER_LIST);
        o->state++;
        return;
    }
    if (o->start_arg == 0)
        cap_player_x_on_screen_1();
    if (own->wait != 0) {
        own->wait--;
        return;
    }
    to = first_empty(PAIR_FIRST, SLOTS_END);
    if (to < 0)
        return;
    if (o->start_arg == 0) {
        uint16_t scroll = scroll_level_x(0);

        if (scroll >= SCROLL_X_SCREEN_1 && scroll < SCROLL_X_FIRST_FROM)
            return;
        if (scroll >= SCROLL_X_LAST_UNTIL)
            return;
        object_start_at_place(FLIER_KIND, slot, (unsigned)to);
        g.objects[to].start_arg = own->count;
        own->count++;
        own->wait = (uint8_t)((next_random(&g.random) & 0x3Fu) + 0x80u);
        return;
    }
    {
        uint16_t scroll = scroll_level_y(0);

        if (scroll >= SCROLL_Y_SCREENS_END || level_in_screen(scroll) >= SCROLL_Y_OFFSET_END)
            return;
    }
    to = first_empty(DIVER_FIRST, SLOTS_END);
    if (to < 0)
        return;
    object_clear((unsigned)to);
    object_start_at_place(DIVER_KIND, slot, (unsigned)to);
    own->wait = DIVER_WAIT;
}

/* Kind $2C's own state: the flier that comes in from a side. Its rider (kind $2D) is started with its owner's slot at place 0. */
typedef OBJECT_OWN_VIEW {
    uint8_t phase;                      /* the angle of its bob, 2 more a frame */
    uint8_t wait;                       /* frames it bobs before it goes on */
} Stage14FlierOwn;
OBJECT_OWN_FITS(Stage14FlierOwn);

typedef OBJECT_OWN_VIEW {
    uint8_t owner;                      /* place 0 (work_d): the slot of the flier it rides */
} Stage14RiderOwn;
OBJECT_OWN_FITS(Stage14RiderOwn);

#define FLIER_BOX_DY 0x04
#define FLIER_FROM_LEFT_X ((uint16_t)-0x10)
#define FLIER_FROM_LEFT_VX 0x0010
#define FLIER_FROM_RIGHT_X 0x0110u
#define FLIER_FROM_RIGHT_VX (-0x01C0)
#define FLIER_ABOVE_PLAYER 0x10
#define RIDER_KIND 0x2D
#define BOB_SWING 0x0100u               /* the bob's scale: the cosine of the phase of 1 pixel a frame */
#define BOB_PHASE_STEP 2
#define BOB_WAIT_BASE 0x08

/*
 * @routine 161B:1DE LoadFlyInByArg161B
 * WHAT IT DOES: Kind $2C, state 0. Its record, its box's Y offset 4. With a start argument whose low two bits are 0 it comes in from the
 * left three times in four (a random roll), else from the right: screen 1 offset $10 moving left at $FE40, or screen $FF offset $F0
 * facing left moving right at $0010. 16 pixels above the player. One time in four (a second roll) a rider (kind $2D) is started in
 * a free slot from $30, facing as it does, its place 0 the flier's slot.
 * WAITS: no.
 */
static void flier_load(unsigned slot)
{
    Object *o = &g.objects[slot];
    bool from_left = false;
    int to;

    (void)object_load_record(slot);
    o->hitbox_dy = FLIER_BOX_DY;
    if ((o->start_arg & 0x03u) == 0)
        from_left = (next_random(&g.random) & 0x03u) != 0;
    if (from_left) {
        o->facing_left = 1;
        object_set_px_x(o, FLIER_FROM_LEFT_X);
        o->vx = FLIER_FROM_LEFT_VX;
    } else {
        object_set_px_x(o, FLIER_FROM_RIGHT_X);
        o->vx = FLIER_FROM_RIGHT_VX;
    }
    object_set_px_y(o, (uint16_t)(object_px_y(&g.objects[PLAYER_SLOT]) - FLIER_ABOVE_PLAYER));
    if ((next_random(&g.random) & 0x03u) != 0)
        return;
    to = object_find_free(FIRST_SLOT_30, END_SLOT_30);
    if (to < 0)
        return;
    object_start_at_place(RIDER_KIND, slot, (unsigned)to);
    g.objects[to].facing_left = o->facing_left;
    OBJECT_OWN(Stage14RiderOwn, &g.objects[to])->owner = (uint8_t)slot;
}

/* The bob of both of its waits: its Y speed the cosine of its phase (at 1 pixel), and the phase on by 2. */
static void flier_bob_speed(Object *o, Stage14FlierOwn *own)
{
    o->vy = scale_by_cosine(own->phase, BOB_SWING);
}

/*
 * @routine 161B:255 BobUntilRandom161B
 * WHAT IT DOES: Kind $2C, state 1. Its list at $B298, a bob by the cosine of its phase moving both ways, the phase on by 2; with a
 * roll of 0 (one in 256) a wait of 8 to $27 and the next state.
 * WAITS: no.
 */
static void flier_bob_until_random(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14FlierOwn *own = OBJECT_OWN(Stage14FlierOwn, o);

    (void)object_play_list(slot, stage14_list(S14_LIST_BOB_UNTIL));
    flier_bob_speed(o, own);
    object_apply_velocity(slot);
    own->phase = (uint8_t)(own->phase + BOB_PHASE_STEP);
    if (next_random(&g.random) != 0)
        return;
    own->wait = (uint8_t)((next_random(&g.random) & 0x1Fu) + BOB_WAIT_BASE);
    o->state++;
}

/*
 * @routine 161B:2A1 BobAndCount161B
 * WHAT IT DOES: Kind $2C, state 2. Its list at $B2D9, the bob moving along Y only, the phase on by 2; when its wait has counted
 * down the state goes back one.
 * WAITS: no.
 */
static void flier_bob_and_count(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14FlierOwn *own = OBJECT_OWN(Stage14FlierOwn, o);

    (void)object_play_list(slot, stage14_list(S14_LIST_BOB_COUNT));
    flier_bob_speed(o, own);
    object_apply_velocity_y(slot);
    own->phase = (uint8_t)(own->phase + BOB_PHASE_STEP);
    if (--own->wait != 0)
        return;
    o->state--;
}

/*
 * @routine 161B:1C6 JumpByStateTable161B1C6 (the table at $B1D8: states 0 to 2)
 * WHAT IT DOES: Kind $2C, a flier that comes in from a side, bobs, and waits.
 * WAITS: no.
 */
void stage14_kind_2c(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: flier_load(slot); break;
    case 1: flier_bob_until_random(slot); break;
    case 2: flier_bob_and_count(slot); break;
    default: stop("kind $2C state", g.objects[slot].state, FLIER_STATES);
    }
}

#define RIDER_BOX_DY 0x23
#define RIDER_OWNER_KIND 0x2C           /* its owner still this kind: it keeps riding */

/*
 * @routine 161B:2E2 CheckedJump161B2E2 (the table at $B2F4: states 0 to 2; no check)
 * @routine 161B:2FA LoadThenSet161B_2FA
 * @routine 161B:303 FollowSource161B
 * @routine 161B:319 Fall161B
 * WHAT IT DOES: Kind $2D, the rider of a kind $2C flier. State 0: its record, its box's Y offset $23. State 1: it takes the place of
 * the slot its place 0 names; with that slot empty it goes; once that is no longer kind $2C the state goes on. State 2: gravity and its Y
 * speed.
 * WAITS: no.
 */
void stage14_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *source;
    unsigned owner;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->hitbox_dy = RIDER_BOX_DY;
        break;
    case 1:
        owner = OBJECT_OWN(Stage14RiderOwn, o)->owner;
        if (owner >= OBJECT_SLOTS)
            stop("kind $2D owner slot", owner, OBJECT_SLOTS);
        source = &g.objects[owner];
        object_copy_place(owner, slot);
        if (source->kind == 0) {
            object_clear(slot);
            break;
        }
        if (source->kind != RIDER_OWNER_KIND)
            o->state++;
        break;
    case 2:
        object_apply_gravity(slot);
        object_apply_velocity_y(slot);
        break;
    default:
        stop("kind $2D state", o->state, RIDER_STATES);
    }
}

/* Kind $2E's own state: the flying pest that heads for points, spits and drops. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames of the spit's rest, then of its spit */
    uint8_t frames;                     /* place 1 (work_e): counts every frame */
    uint8_t angle;                      /* place 2 (work_f): the heading it flies on */
    uint16_t speed;                     /* 8.8 */
    uint8_t point;                      /* the point it heads for (0 to 7) */
    uint8_t point_wait;                 /* place 6 (work_j): frames before it picks another point */
    uint8_t flight;                     /* place 7 (work_k): frames before it spits */
} Stage14PestOwn;
OBJECT_OWN_FITS(Stage14PestOwn);

#define PEST_FLIGHT_START 0x80
#define PEST_HIT_PIECE_KIND 0x92
#define PEST_HIT_BEFORE_STATE 4
#define PEST_PIECE(slot) ((slot) + 1u)  /* the kind $92 piece goes in the next slot */
#define PEST_HIT_RISE (-0x0400)
#define PEST_HIT_INVULN 0x16
#define PEST_HIT_FRAME 0x09
#define PEST_POINT_PICKS 8
#define PEST_FLIGHT_BASE 0x60
#define PEST_SPIT_STATE_WAIT 0x30
#define PEST_FACE_EVERY 0x1F            /* it faces the player when its frame count's low five bits are 0 */
#define PEST_POINT_WAIT_BASE 0x30
#define PEST_TURN_STEP 2
#define PEST_SPEED_TOP 0x01C0           /* its speed's cap, tested a byte at a time as the reference does (stage0e_objects_c.c:200-207) */
#define PEST_SPEED_STEP 0x10
#define PEST_SPEED_LEAST 0x80           /* it stops slowing under this speed (stage0e_objects_c.c:360) */
#define PEST_NEAR_POINT 0x08            /* its heading within 4 either way of the point's */
#define SPIT_REST_SOUND 0x89
#define SPIT_SOUND 0x07
#define SPIT_KIND 0x2F
#define SPIT_WAIT 0x40
#define SPIT_EVERY 0x07
#define DROP_KIND 0x9D
#define DROP_EVERY 0x03
#define FLOOR_SCREEN 0x01

/*
 * @routine 161B:3B7 HeadForRandomPoint161B
 * WHAT IT DOES: Kind $2E, state 2. Its flight counts down; at 0 it takes $60 to $9F, its wait $30, the next state and substate 0.
 * Otherwise: every 32nd frame it faces the player's side; its list at $B52A; with its point wait at 0 it takes $30 to $6F and a point of
 * the eight at random; it flies along its heading at its speed; turns its heading 2 toward the point (even headings), and when that is
 * within 4 of the point's angle it speeds up by $10 to $01C0, else, unless its speed is under $0080, it slows by $10.
 * WAITS: no.
 */
static void pest_head_for_random_point(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14PestOwn *own = OBJECT_OWN(Stage14PestOwn, o);
    uint8_t aim, now;

    if (--own->flight == 0) {
        own->flight = (uint8_t)((next_random(&g.random) & 0x3Fu) + PEST_FLIGHT_BASE);
        own->wait = PEST_SPIT_STATE_WAIT;
        o->state++;
        o->substate = 0;
        return;
    }
    if ((own->frames & PEST_FACE_EVERY) == 0)
        o->facing_left = object_left_of_player(slot);
    (void)object_play_list(slot, stage14_list(S14_LIST_HEAD_POINT));
    if (own->point_wait == 0) {
        own->point_wait = (uint8_t)((next_random(&g.random) & 0x3Fu) + PEST_POINT_WAIT_BASE);
        own->point = next_random(&g.random) & 0x07u;
    }
    own->point_wait--;
    object_set_velocity_from_angle(o, own->angle, own->speed);
    object_apply_velocity(slot);
    aim = angle_between(object_px_x(o), object_px_y(o), stage14_point_x(own->point), stage14_point_y(own->point));
    now = (uint8_t)(turn_angle_toward(own->angle, aim, PEST_TURN_STEP) & 0xFEu);
    own->angle = now;
    if ((uint8_t)(now - aim + 4u) < PEST_NEAR_POINT) {
        if ((uint8_t)step_whole((int16_t)own->speed) >= (uint8_t)step_whole((int16_t)PEST_SPEED_TOP) && step_fraction((int16_t)own->speed) >= step_fraction((int16_t)PEST_SPEED_TOP))
            own->speed = PEST_SPEED_TOP;
        else
            own->speed = (uint16_t)(own->speed + PEST_SPEED_STEP);
        return;
    }
    if (own->speed < PEST_SPEED_LEAST)
        return;
    own->speed = (uint16_t)(own->speed - PEST_SPEED_STEP);
}

/*
 * @routine 161B:4BE SpitThenRest161B
 * WHAT IT DOES: Kind $2E, state 3. Substate 0: every 32nd frame it faces the player's side; its list at $B3AE; its wait counts down,
 * and at 0 sound $89, its list from the start, a wait of $40 and substate 1. Substate 1: its list; its wait counts down, and at 0 the
 * state goes back one, substate 0; on each 8th frame, with a free slot from $30, sound 7 and a kind $2F spat there facing as it does.
 * WAITS: no.
 */
static void pest_spit_then_rest(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14PestOwn *own = OBJECT_OWN(Stage14PestOwn, o);
    int to;

    if (o->substate == 0) {
        if ((own->frames & PEST_FACE_EVERY) == 0)
            o->facing_left = object_left_of_player(slot);
        (void)object_play_list(slot, stage14_list(S14_LIST_SPIT));
        if (--own->wait != 0)
            return;
        sound_play(SPIT_REST_SOUND);
        o->anim_step = 0;
        o->anim_timer = 0;
        own->wait = SPIT_WAIT;
        o->substate++;
        return;
    }
    (void)object_play_list(slot, stage14_list(S14_LIST_SPIT));
    if (--own->wait == 0) {
        o->state--;
        o->substate = 0;
        return;
    }
    if ((own->frames & SPIT_EVERY) != 0)
        return;
    to = object_find_free(FIRST_SLOT_30, END_SLOT_30);
    if (to < 0)
        return;
    sound_play(SPIT_SOUND);
    object_start_at_place(SPIT_KIND, slot, (unsigned)to);
    g.objects[to].facing_left = o->facing_left;
}

/*
 * @routine 161B:533 FallToFloorOne161B
 * WHAT IT DOES: Kind $2E, state 4. Gravity and its Y speed; it goes once its Y's screen is 1; on each 4th frame, with a free slot from
 * $30, a kind $9D is started at its place.
 * WAITS: no.
 */
static void pest_fall(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14PestOwn *own = OBJECT_OWN(Stage14PestOwn, o);
    int to;

    object_apply_gravity(slot);
    object_apply_velocity_y(slot);
    if (object_px_y(o) >= FLOOR_SCREEN * SCREEN_PIXELS && object_px_y(o) < (FLOOR_SCREEN + 1u) * SCREEN_PIXELS) {     /* y_hi == 1 (calls_b36.c:405) */
        object_clear(slot);
        return;
    }
    if ((own->frames & DROP_EVERY) != 0)
        return;
    to = object_find_free(FIRST_SLOT_30, END_SLOT_30);
    if (to < 0)
        return;
    object_start_at_place(DROP_KIND, slot, (unsigned)to);
}

/*
 * @routine 161B:341 HitSpawn92_161B
 * WHAT IT DOES: Under state 4, once hit: the next slot emptied and a kind $92 started there at this place, rising at $FC00, safe for $16
 * frames; this one takes frame 9, no speed, state 4, substate 0 and no hit box.
 * WAITS: no.
 */
static void pest_hit(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *piece = &g.objects[PEST_PIECE(slot)];

    if (o->state >= PEST_HIT_BEFORE_STATE || !HIT_BIT(o))
        return;
    object_clear(PEST_PIECE(slot));
    object_start_at_place(PEST_HIT_PIECE_KIND, slot, PEST_PIECE(slot));
    piece->vy = PEST_HIT_RISE;
    piece->invuln_timer = PEST_HIT_INVULN;
    o->frame = PEST_HIT_FRAME;
    o->vy = 0;
    o->state = PEST_HIT_BEFORE_STATE;
    o->substate = 0;
    o->hitbox_on = 0;
}

/*
 * @routine 161B:31F CheckedJump161B31F (the table at $B337: states 0 to 4; its count at place 1 counts on first, then the check at $B341)
 * @routine 161B:37F LoadThenSet161B_37F
 * @routine 161B:388 ListThenStep161B_388
 * WHAT IT DOES: Kind $2E, a flying pest. Each frame its frame count counts on and, in a state under 4, a hit turns it into a kind $92
 * piece and a falling pest; then by state: 0 its record, a flight of $80; 1 its list at $B399 and, when it ends, the next state; 2 it
 * flies to random points; 3 it spits; 4 it falls.
 * WAITS: no.
 */
void stage14_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14PestOwn *own = OBJECT_OWN(Stage14PestOwn, o);

    own->frames++;
    pest_hit(slot);
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        own->flight = PEST_FLIGHT_START;
        break;
    case 1:
        if (object_play_list(slot, stage14_list(S14_LIST_WAIT_STEP)) == FRAME_LIST_ENDED)
            o->state++;
        break;
    case 2: pest_head_for_random_point(slot); break;
    case 3: pest_spit_then_rest(slot); break;
    case 4: pest_fall(slot); break;
    default: stop("kind $2E state", o->state, PEST_STATES);
    }
}

#define SCATTER_SPEED_MASK 0x1F
#define SCATTER_WHOLE 0x0100u           /* a whole pixel a frame */
#define SCATTER_SPEED_AWAY 0x0400u

/*
 * @routine 161B:555 ScatterByFacing161B
 * @routine 161B:593 ListAndMove161B
 * WHAT IT DOES: Kind $2F, what the pest spits. State 0: its record; its X speed's high byte a step by its facing and a move along X;
 * a speed of 0 to 31 along an angle by its facing and a move; then a speed of 4 along a heading by its facing. After that: its list
 * at $B5A2 and its move.
 * WAITS: no.
 */
void stage14_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        (void)object_play_list(slot, stage14_list(S14_LIST_SCATTER));
        object_apply_velocity(slot);
        return;
    }
    (void)object_load_record(slot);
    if (o->facing_left >= FACINGS)
        stop("kind $2F scatter by its facing", o->facing_left, FACINGS);
    /* The reference writes the X speed's high byte alone (calls_b36.c:443). */
    object_set_vx_whole(o, (int8_t)(stage14_scatter_step(o->facing_left) >> 8));
    object_apply_velocity_x(slot);
    object_set_velocity_from_angle(o, stage14_scatter_angle(o->facing_left),
                                   (uint16_t)((next_random(&g.random) & SCATTER_SPEED_MASK) * SCATTER_WHOLE));
    object_apply_velocity(slot);
    object_set_velocity_from_angle(o, stage14_scatter_heading(o->facing_left), SCATTER_SPEED_AWAY);
}

/* Kind $31's own state: its wait, one 16-bit count. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;
} Stage14DripOwn;
OBJECT_OWN_FITS(Stage14DripOwn);

#define DRIP_FIRST 0x1Cu
#define DRIP_KIND 0x32
#define DRIP_WAIT_MASK 0x3F
#define DRIP_WAIT_BASE 0x40
#define DRIP_AGAIN 0x0100u              /* what a drip's wait is made of besides its roll */

static uint8_t drip_random_wait(void)
{
    return (uint8_t)((next_random(&g.random) & DRIP_WAIT_MASK) + DRIP_WAIT_BASE);
}

/*
 * @routine 161B:5A7 DripSpawner161B
 * WHAT IT DOES: Kind $31. State 0: its record, a wait of $40 to $7F. After that, on the first screen down: its 16-bit wait counts
 * down; at 0 it starts a kind $32 at its place in the first slot from $1C to $1F with no kind (and a wait of 0 to $3F with 256 added),
 * or, with none free, takes a wait of $40 to $7F.
 * HOW: The wait's high byte (place 0) and low byte (place 1) are one 16-bit count, down by 1 with the borrow.
 * WAITS: no.
 */
void stage14_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14DripOwn *own = OBJECT_OWN(Stage14DripOwn, o);
    int drip;

    if (o->state == 0) {
        (void)object_load_record(slot);
        own->wait = drip_random_wait();
        return;
    }
    if (object_px_y(o) >= SCREEN_PIXELS)        /* y_hi != 0 (calls_b32.c:199) */
        return;
    if (own->wait != 0) {
        own->wait--;
        return;
    }
    drip = first_empty(DRIP_FIRST, SLOTS_END);
    if (drip < 0) {
        own->wait = drip_random_wait();
        return;
    }
    object_start_at_place(DRIP_KIND, slot, (unsigned)drip);
    own->wait = (uint16_t)(DRIP_AGAIN + (next_random(&g.random) & DRIP_WAIT_MASK));
}

/* Kind $32's own state: the drip that becomes a homing head (the kind $2C, $2E and $34 fall about it). */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the heading it homes on */
    uint16_t speed;                     /* 8.8 */
    uint8_t wait;                       /* frames it is shown or held */
    uint8_t frames;                     /* counts every frame */
} Stage14HeadOwn;
OBJECT_OWN_FITS(Stage14HeadOwn);

#define HEAD_WAIT_LOAD 0x40
#define HEAD_WAIT_HIT 0x20
#define HEAD_WAIT_SHOWN 0x20
#define HEAD_SHOWN_FRAME 0x0E
#define HEAD_SHOWN_ATTR 0x10
#define HEAD_BOX_ON 0x02
#define HEAD_PIECE_KIND 0x34
#define HEAD_PIECE_PICKS 0x07
#define HEAD_PIECES 5
#define HEAD_TOP_SCREEN_LOW 0x20        /* cleared once it is this far below the screen (its Y screen positive) */
#define HEAD_BOTTOM_SCREEN_LOW 0xE0     /* or this far above it (its Y screen negative) */
#define HEAD_TURN_STEP 1
#define HEAD_SPEED_STEP 0x02
#define HEAD_SPEED_TOP 0xA0
#define HEAD_FRAME_STATE_HIT 3

/*
 * @routine 161B:646 SpawnWhileWaiting161B
 * WHAT IT DOES: Kind $32, state 1. Substate 0: on each 8th count of its wait, with a free slot from $30, a kind $34 is started at its
 * place, its start argument a roll of 0 to 7; when the wait is out it takes a wait of $20, frame $0E, attribute $10 and substate 1.
 * Substate 1: when the wait is out its box is on (2), its attribute 0 and the next state.
 * WAITS: no.
 */
static void head_spawn_while_waiting(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14HeadOwn *own = OBJECT_OWN(Stage14HeadOwn, o);
    int to;

    if (o->substate != 0) {
        if (--own->wait != 0)
            return;
        o->hitbox_on = HEAD_BOX_ON;
        o->sprite_attr = 0;
        o->state++;
        return;
    }
    if ((own->wait & 0x07u) == 0) {
        to = object_find_free(FIRST_SLOT_30, END_SLOT_30);
        if (to >= 0) {
            object_start_at_place(HEAD_PIECE_KIND, slot, (unsigned)to);
            g.objects[to].start_arg = next_random(&g.random) & HEAD_PIECE_PICKS;
        }
    }
    if (--own->wait != 0)
        return;
    own->wait = HEAD_WAIT_SHOWN;
    o->frame = HEAD_SHOWN_FRAME;
    o->sprite_attr = HEAD_SHOWN_ATTR;
    o->substate++;
}

/*
 * @routine 161B:68D HomingHead161B
 * WHAT IT DOES: Kind $32, state 2. It goes once its Y is a screen away (a positive screen from offset $20, a negative one before $E0);
 * its list at $B70D; it faces the player's side; every other frame its heading turns 1 toward the player; its speed's low byte
 * grows by 2 while under $A0; it moves along its heading at its speed.
 * WAITS: no.
 */
static void head_home(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14HeadOwn *own = OBJECT_OWN(Stage14HeadOwn, o);
    const Object *player = &g.objects[PLAYER_SLOT];
    uint8_t screen = (uint8_t)(object_px_y(o) >> 8);        /* y_hi, then y_lo apart: the reference's own test (calls_b34.c:924-932) */

    if (screen != 0) {
        if ((screen & 0x80u) == 0) {
            if (object_px_y_in_screen(o) >= HEAD_TOP_SCREEN_LOW) {
                object_clear(slot);
                return;
            }
        } else if (object_px_y_in_screen(o) < HEAD_BOTTOM_SCREEN_LOW) {
            object_clear(slot);
            return;
        }
    }
    (void)object_play_list(slot, stage14_list(S14_LIST_HEAD));
    o->facing_left = object_left_of_player(slot);
    if ((own->frames & 1u) == 0) {
        uint8_t aim = angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));

        own->angle = turn_angle_toward(own->angle, aim, HEAD_TURN_STEP);
    }
    if (step_fraction((int16_t)own->speed) < HEAD_SPEED_TOP)      /* the speed's low byte alone (calls_b34.c:951) */
        own->speed = (uint16_t)(own->speed + HEAD_SPEED_STEP);
    object_set_velocity_from_angle(o, own->angle, own->speed);
    object_apply_velocity(slot);
}

/*
 * @routine 161B:71E BreakIntoFive161B
 * WHAT IT DOES: Kind $32, state 3. Up to five kind $34 started at its place in free slots from $30, their start arguments 5 down to 1,
 * then it goes.
 * WAITS: no.
 */
static void head_break_into_five(unsigned slot)
{
    for (unsigned count = HEAD_PIECES; count != 0; count--) {
        int to = object_find_free(FIRST_SLOT_30, END_SLOT_30);

        if (to < 0)
            break;
        object_start_at_place(HEAD_PIECE_KIND, slot, (unsigned)to);
        g.objects[to].start_arg = (uint8_t)count;
    }
    object_clear(slot);
}

/*
 * @routine 161B:625 HitHold32_161B
 * WHAT IT DOES: Kind $32's check, each frame in any state: once hit, its box off, its wait $20, frame 0 and state 3.
 * WAITS: no.
 */
static void head_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (!HIT_BIT(o))
        return;
    o->hitbox_on = 0;
    OBJECT_OWN(Stage14HeadOwn, o)->wait = HEAD_WAIT_HIT;
    o->frame = 0;
    o->state = HEAD_FRAME_STATE_HIT;
}

/*
 * @routine 161B:605 CheckedJump161B605 (the table at $B61D: states 0 to 3; its count at place 5 counts on first, then the check at $B625)
 * @routine 161B:63D LoadThenSet161B_63D
 * WHAT IT DOES: Kind $32, a head that drips from the ceiling, is shown, homes on the player, and breaks into five pieces when hit.
 * State 0: its record, its wait $40.
 * WAITS: no.
 */
void stage14_kind_32(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14HeadOwn *own = OBJECT_OWN(Stage14HeadOwn, o);

    own->frames++;
    head_hit(slot);
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        own->wait = HEAD_WAIT_LOAD;
        break;
    case 1: head_spawn_while_waiting(slot); break;
    case 2: head_home(slot); break;
    case 3: head_break_into_five(slot); break;
    default: stop("kind $32 state", o->state, HEAD_STATES);
    }
}

#define PIECE_FRAME_BASE 0x13
#define PIECE_FRAME_MASK 0x03

/*
 * @routine 161B:741 LoadRandomPiece161B
 * @routine 161B:793 FallUnlimitedThenClear161B
 * WHAT IT DOES: Kind $34, a piece of a head. State 0: its record, frame $13 to $16 at random, its speeds from the table at $B773 by its
 * start argument. After that: it goes once its Y's screen is positive; else gravity without a limit and its move.
 * WAITS: no.
 */
void stage14_kind_34(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        if (object_px_y_signed(o) >= 0x100) {      /* y_hi from 1 to $7F (calls_b39.c:114) */
            object_clear(slot);
            return;
        }
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        return;
    }
    (void)object_load_record(slot);
    o->frame = (uint8_t)((next_random(&g.random) & PIECE_FRAME_MASK) + PIECE_FRAME_BASE);
    if (o->start_arg >= PIECE_PICKS)
        stop("kind $34 speeds by its start argument", o->start_arg, PIECE_PICKS);
    o->vx = stage14_piece_vx(o->start_arg);
    o->vy = stage14_piece_vy(o->start_arg);
}
