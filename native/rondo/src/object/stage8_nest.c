/*
 * stage8_nest.c: stage 8's nest (the record's stage08_calls_c.c, stage08_more_c.c and leaf_c.c, sector 0D5C): the nest (kind $25)
 * waits for the player, opens and lets out a whip of six pieces (kind $27) that swings faster and faster about it, and homes on the
 * player; an eye (kind $26) rides it and looks at him. One with a negative start argument comes in from the side and bounces three
 * times first. Hit, it breaks: the eye becomes a piece and the whip's pieces burst one by one.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage8_tables.h"
#include "math/math.h"
#include "object/object_own.h"
#include "object/stage8.h"
#include "player/player.h"

#define FIRST_SCREEN_END 0x0100u        /* a pixel position from here on is off the first screen */
#define KIND_EYE 0x26
#define KIND_WHIP 0x27
#define KIND_PIECE 0x9C
#define KIND_BURST 0x9B
#define KIND_CHAIN_HEAD 0x22
#define PACE_KEPT 0x87u                 /* the pace without bits 3 to 6 */

/* The nest's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t heading;                    /* the angle it moves at */
    uint8_t wait;                       /* its frames once broken */
    uint8_t sway;                       /* the angle of its speed's swing */
    uint8_t bounces;                    /* its bounces coming in from the side */
} Nest;
OBJECT_OWN_FITS(Nest);

/* A whip piece's own state, which the nest sets. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its frames before it lets go */
    uint16_t angle;                     /* its angle, 8.8: the whole part is its heading */
    uint16_t phase;                     /* its swing's phase: the high byte is the angle whose cosine swings it */
    uint8_t step;                       /* its step in its phase's steps */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t nest;                       /* the nest's slot */
    uint8_t number;                     /* its number, 0 to 5 */
    uint8_t burst_wait;                 /* its frames before it bursts, once the nest is broken */
} Whip;
OBJECT_OWN_FITS(Whip);

/* The slot `by` away from `slot`. The reference works these out in a byte and indexes its object arrays with it (stage08_calls_c.c:1137,
   1451, 1456; leaf_c.c:1422-1427): past the last slot it reads other memory, so a slot out of range stops the run. */
static unsigned neighbour(const char *routine, unsigned slot, int by)
{
    unsigned n = slot + (unsigned)by;

    if (n >= OBJECT_SLOTS)
        stage8_stop(routine, "slot", n, OBJECT_SLOTS);
    return n;
}

static Nest *nest_of(Object *o) { return OBJECT_OWN(Nest, o); }
static Whip *whip_of(Object *o) { return OBJECT_OWN(Whip, o); }

/* ---- the nest, kind $25 ---- */

#define NEST_BROKEN_FRAMES 0x60
#define NEST_FIRST_HEADING 0xF0
#define NEST_BOUNCED_HEADING 0x90
#define COMES_FROM_SIDE 0x80u           /* a start argument with this bit comes in from the side */
#define PLAYER_NEAR 0x78
#define OPEN_HITBOX 2
#define OPEN_HEALTH 3
#define WHIP_FIRST_WAIT 3
#define WHIP_WAIT_STEP 8
#define HOME_TURN 1
#define HOME_ABOVE_PLAYER (-0x20)       /* it homes on the point $20 above the player */
#define HOME_SWING 0x00C0u
#define HOME_SPEED 0x0140u
#define LEAVE_ARG 1                     /* with this start argument and a chain's head in slot $10, it leaves upward */
#define LEAVE_SLOT 0x10
#define LEAVE_HEADING 0xC0
#define LEAVE_SLOTS 8                   /* it and the seven after it go */
#define SIDE_TURN_SPEED (-0x20)
#define BOUNCE_FLOOR 0xB8
#define BOUNCES 3

enum { NEST_START, NEST_WAIT_PLAYER, NEST_OPEN, NEST_HOME, NEST_BROKEN, NEST_FROM_SIDE };

/*
 * @routine 0D5C:20E BreakUpWhenHit0D5C
 * WHAT IT DOES: Once hit (hit status bit 7) and not yet broken: the eye becomes a piece; the whip's six pieces take their waits to
 * burst and cannot be hit, their pace's bits 3 to 6 cleared; the nest cannot be hit, shows frame 0 and is broken.
 */
static void break_when_hit(unsigned slot, Object *o)
{
    Object *eye = &g.objects[neighbour("BreakUpWhenHit0D5C", slot, 1)];

    if ((o->hit_status & 0x80u) == 0 || o->state == NEST_BROKEN)
        return;
    eye->kind = KIND_PIECE;
    eye->state = 0;
    for (unsigned piece = 0; piece < STAGE8_WHIP_PIECES; piece++) {
        Object *whip = &g.objects[neighbour("BreakUpWhenHit0D5C", slot, 2 + (int)piece)];

        whip_of(whip)->burst_wait = stage8_nest_burst_wait(piece);
        whip->hitbox_on = 0;
        whip->pace &= PACE_KEPT;
    }
    o->hitbox_on = 0;
    o->frame = 0;
    o->state = NEST_BROKEN;
}

/*
 * @routine 0D5C:252 StartWithKind26Partner0D5C
 * WHAT IT DOES: Loads its record, waits $60 once broken, starts its eye in the next slot and heads at $F0; one with a negative start
 * argument comes in from the side.
 */
static void start(unsigned slot, Object *o, Nest *n)
{
    unsigned eye = neighbour("StartWithKind26Partner0D5C", slot, 1);

    (void)object_load_record(slot);
    n->wait = NEST_BROKEN_FRAMES;
    object_clear(eye);
    object_start_at_place(KIND_EYE, slot, eye);
    n->heading = NEST_FIRST_HEADING;
    if (o->start_arg & COMES_FROM_SIDE)
        o->state = NEST_FROM_SIDE;
}

/*
 * @routine 0D5C:2FE SpawnSixKind27AfterAnim0D5C
 * WHAT IT DOES: Plays its opening list; when it ends, can be hit with health 3 and starts its whip's six pieces in the slots two to
 * seven after it, each with the nest, its number and its wait before it lets go ($03, $0B, $13 and so on).
 */
static void open(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage8_nest_open_list()) != FRAME_LIST_ENDED)
        return;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state++;
    o->hitbox_on = OPEN_HITBOX;
    o->health = OPEN_HEALTH;
    for (unsigned piece = 0; piece < STAGE8_WHIP_PIECES; piece++) {
        unsigned at = neighbour("SpawnSixKind27AfterAnim0D5C", slot, 2 + (int)piece);
        Whip *w;

        object_clear(at);
        object_start_at_place(KIND_WHIP, slot, at);
        w = whip_of(&g.objects[at]);
        w->nest = (uint8_t)slot;
        w->wait = (uint8_t)(WHIP_FIRST_WAIT + piece * WHIP_WAIT_STEP);
        w->number = (uint8_t)piece;
    }
}

/*
 * @routine 0D5C:35C HomeOnPlayerWavering0D5C
 * WHAT IT DOES: Plays its list and turns its heading by 1 toward the point $20 above the player; one with start argument 1 while a
 * chain's head is in slot $10 turns toward $C0 instead, and once off its first screen down goes with the seven slots after it. It
 * moves at its heading at $140 plus a cosine swing of $C0, whose angle steps by 2.
 */
static void home(unsigned slot, Object *o, Nest *n)
{
    const Object *player = &g.objects[PLAYER_SLOT];
    uint8_t target;
    uint16_t swing;

    (void)object_play_list(slot, stage8_nest_home_list());
    if (o->start_arg == LEAVE_ARG && g.objects[LEAVE_SLOT].kind == KIND_CHAIN_HEAD) {
        if (object_px_y(o) >= FIRST_SCREEN_END) {   /* y_hi not 0: stage08_calls_c.c:1286 */
            for (unsigned k = 0; k < LEAVE_SLOTS; k++)
                object_clear(neighbour("HomeOnPlayerWavering0D5C", slot, (int)k));
            return;
        }
        target = LEAVE_HEADING;
    } else {
        target = angle_between_offset(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player), 0x0000,
                                      HOME_ABOVE_PLAYER);
    }
    n->heading = turn_angle_toward(n->heading, target, HOME_TURN);
    swing = (uint16_t)scale_by_cosine(n->sway, HOME_SWING);
    n->sway = (uint8_t)(n->sway + 2u);
    object_set_velocity_from_angle(o, n->heading, (uint16_t)(swing + HOME_SPEED));
    object_apply_velocity(slot);
}

/*
 * @routine 0D5C:275 ActBySubstate0D5C_275
 * @routine 0D5C:28B TurnBackPastColumn0D5C
 * @routine 0D5C:2B0 BounceThreeTimes0D5C
 * WHAT IT DOES: Coming in from the side: on its first screen across, once its X reaches the column picked by the start argument of
 * slot 0 (the slot the original's substate jump leaves in Y), it moves left at $20; then falls, stopping at Y $B8 on its first
 * screen down, and bounces three times by its bounce speeds; then heads at $90 and opens.
 */
static void from_side(unsigned slot, Object *o, Nest *n)
{
    switch (o->substate) {
    case 0:                             /* TurnBackPastColumn0D5C: leaf_c.c:1459-1470 */
        if (object_px_x(o) >= FIRST_SCREEN_END)
            break;
        if (object_px_x(o) >= stage8_nest_turn_column(g.objects[PLAYER_SLOT].start_arg)) {
            o->vx = SIDE_TURN_SPEED;
            o->substate++;
        }
        break;
    case 1:                             /* BounceThreeTimes0D5C: stage08_calls_c.c:1171-1196 */
        object_apply_gravity(slot);
        object_apply_velocity(slot);
        if (object_px_y(o) >= FIRST_SCREEN_END || object_px_y(o) < BOUNCE_FLOOR)
            break;
        object_set_px_y(o, BOUNCE_FLOOR);   /* its Y pixel, the fraction kept */
        if (n->bounces >= BOUNCES) {
            n->heading = NEST_BOUNCED_HEADING;
            o->state = NEST_OPEN;
            break;
        }
        o->vy = stage8_nest_bounce(n->bounces);
        n->bounces++;
        break;
    default:                            /* the table ActBySubstate0D5C_275Jumps $BA87 holds 2 words, to the routine at $BA8B */
        stage8_stop("kind $25 (ActBySubstate0D5C_275)", "substate", o->substate, 2);
    }
}

/*
 * @routine 0D5C:1ED ActByStateAfterHitCheck0D5C
 * @routine 0D5C:2F3 StateOnPlayerNear0D5C
 * WHAT IT DOES: Kind $25. Breaks when hit; then by state: 0 starts, 1 waits for the player under $78 pixels away, 2 opens, 3 homes,
 * 4 broken waits its frames and goes, 5 comes in from the side.
 */
void stage8_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];
    Nest *n = nest_of(o);

    break_when_hit(slot, o);
    switch (o->state) {
    case NEST_START: start(slot, o, n); break;
    case NEST_WAIT_PLAYER:
        if (object_distance_x(slot).distance < PLAYER_NEAR)
            o->state++;
        break;
    case NEST_OPEN: open(slot, o); break;
    case NEST_HOME: home(slot, o, n); break;
    case NEST_BROKEN:
        if (--n->wait == 0)
            object_clear(slot);
        break;
    case NEST_FROM_SIDE: from_side(slot, o, n); break;
    default:                            /* the table ActByStateAfterHitCheck0D5CJumps $BA02 to the next routine at $BA0E holds 6 words */
        stage8_stop("kind $25 (ActByStateAfterHitCheck0D5C)", "state", o->state, 6);
    }
}

/* ---- the eye, kind $26 ---- */

#define EYE_FIRST_FRAME 0x13            /* the frames $13 to $1A look at the player, an eighth of a turn each */

/*
 * @routine 0D5C:4F1 FaceTowardPlayer0D5C
 * WHAT IT DOES: Kind $26. State 0 loads its record; then it takes the sprite attributes and place of the nest below it and the frame
 * that looks toward the player.
 */
void stage8_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[PLAYER_SLOT];
    unsigned nest;
    uint8_t angle;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    nest = neighbour("FaceTowardPlayer0D5C", slot, -1);
    o->sprite_attr = g.objects[nest].sprite_attr;
    object_copy_place(nest, slot);
    angle = angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
    o->frame = (uint8_t)(((uint8_t)(angle + 0x10) >> 5) + EYE_FIRST_FRAME);
}

/* ---- the whip's pieces, kind $27 ---- */

#define WHIP_ANGLE_START 0x40
#define WHIP_TOP_SPEED 0x0600u
#define WHIP_SPEED_STEP 8
#define WHIP_SWING 0x0400u
#define WHIP_BELOW_NEST 0x0400u         /* the first piece hangs 4 pixels below the nest */
#define NEST_HOMING 3                   /* the nest's state from which its pieces count to let go */
#define SOUND_BURST 0x10

/*
 * @routine 0D5C:409 RideLeaderThenRelease0D5C
 * WHAT IT DOES: Rides at the nest's place; once the nest homes, counts its wait and at 0 takes its number's frame, its heading $40,
 * and lets go.
 */
static void ride_nest(unsigned slot, Object *o, Whip *w)
{
    unsigned nest = w->nest;

    if (nest >= OBJECT_SLOTS)           /* the reference's work byte L, read as a slot: RideLeaderThenRelease0D5C stage08_calls_c.c:1346 */
        stage8_stop("RideLeaderThenRelease0D5C", "nest slot", nest, OBJECT_SLOTS);
    object_copy_place(nest, slot);
    if (g.objects[nest].state < NEST_HOMING)
        return;
    if (--w->wait != 0)
        return;
    o->frame = stage8_whip_frame(w->number);
    w->angle = (uint16_t)(WHIP_ANGLE_START << 8);   /* the whip's own angle is first written here: its fraction was 0 */
    o->state++;
}

/*
 * @routine 0D5C:4BE FollowAndMoveAtAngle0D5C
 * WHAT IT DOES: Takes the place of the piece before it (the first, of the nest, 4 pixels lower), and moves at its heading and speed.
 */
static void follow_and_move(unsigned slot, Object *o, const Whip *w)
{
    if (w->number != 0) {
        object_copy_place(neighbour("FollowAndMoveAtAngle0D5C", slot, -1), slot);
    } else {
        object_copy_place(neighbour("FollowAndMoveAtAngle0D5C", slot, -2), slot);
        o->y = (o->y + WHIP_BELOW_NEST) & OBJ_POS_MASK;
    }
    object_set_velocity_from_angle(o, (uint8_t)(w->angle >> 8), w->speed);
    object_apply_velocity(slot);
}

/*
 * @routine 0D5C:433 SwingAndSpeedUp0D5C
 * WHAT IT DOES: Takes the nest's sprite attributes, follows and moves; once the nest is broken, counts its wait and at 0 bursts
 * (kind $9B) with a sound. Otherwise speeds up by 8 a frame to $600, swings its angle by the cosine of its phase scaled by $400, and
 * steps its phase by its step's amount; when the phase wraps its angle goes back to $40 and the next step is taken.
 */
static void swing(unsigned slot, Object *o, Whip *w)
{
    unsigned room;

    if (w->nest >= OBJECT_SLOTS)        /* work byte L as a slot: SwingAndSpeedUp0D5C stage08_calls_c.c:1385 */
        stage8_stop("SwingAndSpeedUp0D5C", "nest slot", w->nest, OBJECT_SLOTS);
    o->sprite_attr = g.objects[w->nest].sprite_attr;
    follow_and_move(slot, o, w);
    if (w->burst_wait != 0 && --w->burst_wait == 0) {
        sound_play(SOUND_BURST);
        o->kind = KIND_BURST;
        o->state = 0;
        return;
    }
    if (w->speed < WHIP_TOP_SPEED)
        w->speed = (uint16_t)(w->speed + WHIP_SPEED_STEP);
    w->angle = (uint16_t)(w->angle + scale_by_cosine((uint8_t)(w->phase >> 8), WHIP_SWING));
    room = 0xFFFFu - w->phase;          /* the reference's add of the step carries (and the angle goes back) when the step is more than this */
    w->phase = (uint16_t)(w->phase + stage8_whip_phase_step(w->step));
    if (stage8_whip_phase_step(w->step) > room) {
        w->angle = (uint16_t)(WHIP_ANGLE_START << 8);
        w->step++;
    }
}

/*
 * @routine 0D5C:3ED ActByState0D5C_3ED
 * @routine 0D5C:405 StartFromRecord0D5C
 * WHAT IT DOES: Kind $27. By state: 0 loads its record, 1 rides the nest, 2 swings.
 */
void stage8_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    Whip *w = whip_of(o);

    switch (o->state) {
    case 0: (void)object_load_record(slot); break;
    case 1: ride_nest(slot, o, w); break;
    case 2: swing(slot, o, w); break;
    default:                            /* the table ActByState0D5C_3EDJumps $BBFF to the routine at $BC05 holds 3 words */
        stage8_stop("kind $27 (ActByState0D5C_3ED)", "state", o->state, 3);
    }
}
