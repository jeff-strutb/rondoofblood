/*
 * stage14_walker.c: zStage 14's big walker (kind $47) and what it makes (kinds $48, $49 and $51), the objects' overlay at sector 1619,
 * written from the reference C (src/rondo: checked_jump_b.c, hit_checks_b.c, leaf_b.c, calls_b24.c, calls_b2.c, calls_b8.c, calls_b10.c,
 * calls_b31.c, calls_b12.c, calls_b20.c, calls_b39.c, calls_b40.c, stage0e_objects_c.c).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage14_tables.h"
#include "math/math.h"
#include "object/stage14.h"
#include "player/player.h"

#define FIRST_SLOT_30 0x30u
#define END_SLOT_30 0x40u
#define HIT_DEAD 0x80u
#define DAMAGING_HIT 0x05

/* Table entries counted from the disc (sector 1619): the tables end where the next one or code begins. */
#define WALKER_STATES 8u                /* $BADF: $BB4B $BB90 $BB99 $BC00 $BC1A $BC91 $BCB0 $BDB9, then code */
#define WALKER_SUBSTATES 3u             /* $BCC2: $BCC8 $BCDB $BD5B, then code */
#define WALKER_FACINGS 2u               /* $BBFE, $BC5F, $BE2C: a byte a facing or side */
#define WALKER_ROWS 2u                  /* $BDEE: 05 09 / 00 05, then code */
#define WALKER_HEALTHS 5u               /* $BB8B: 01 01 03 05 07, then code */
#define WALKER_LISTS 2u                 /* $BC61: two list pointers */
#define SHARD_PICKS 9u                  /* $BEB0 and $BF20: nine entries each, then code */

static void stop(const char *where, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: stage14_walker.c %s: %u is past the %u entries of the table\n", where, value, limit);
    exit(1);
}

static unsigned checked(const char *where, unsigned value, unsigned limit)
{
    if (value >= limit)
        stop(where, value, limit);
    return value;
}

/* Kind $47's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames of its stepping before it acts */
    uint8_t side;                       /* the X speed's pick: 1 when it steps right */
    uint8_t alternate;                  /* counts its acts: the low bit picks the act (stage0e_objects_c.c:654) */
    uint8_t frames;                     /* counts every frame */
    uint8_t spat;                       /* what it has spat, counted on; its low three bits are the spit's number (calls_b31.c:139-141) */
    uint8_t turn_wait;                  /* frames before it may turn at the screen's edge */
    uint8_t row;                        /* the row of pieces it starts (0 or 1), and its hit's sound */
} Stage14WalkerOwn;
OBJECT_OWN_FITS(Stage14WalkerOwn);

/* What kind $47 starts in kinds $49: the number of the spit. */
typedef OBJECT_OWN_VIEW {
    uint8_t number;
} Stage14SpitOwn;
OBJECT_OWN_FITS(Stage14SpitOwn);

#define WALKER_STATE_LOAD 0
#define WALKER_STATE_PACE 2
#define WALKER_STATE_TOWARD 4
#define WALKER_STATE_AWAY 5
#define WALKER_STATE_ACT 6
#define WALKER_STATE_ROW 7
#define WALKER_PACE_HEIGHT 0x08
#define WALKER_STEP_HEIGHT 0x0A
#define WALKER_PARTNER_KIND 0x48
#define WALKER_PARTNER(slot) ((slot) + 1u)      /* the kind $48 in the next slot */
#define WALKER_HEALTH_SHIFT 4
#define WALKER_START_WAIT 0x50
#define WALKER_TURN_WAIT 0x10
#define WALKER_NEAR 0x4C
#define WALKER_FAR 0x6C
#define WALKER_STEP_WAIT 0x40
#define WALKER_SPIT_REST 0x20
#define WALKER_STRIKE_SOUND_STEP 9
#define WALKER_STRIKE_SOUND_TIMER 3
#define WALKER_STRIKE_SOUND 0x1A
#define SPIT_SOUND 0x11
#define SPIT_KIND 0x49
#define SPIT_EVERY 0x03
#define ROW_KIND 0x51
#define BOX_LOW_FIRST_FRAME 0x07
#define BOX_LOW_END_FRAME 0x0E

/*
 * @routine 161C:2EF HitToState7_161C
 * WHAT IT DOES: Once hit, under state 7: the sound its place 7 picks (the table at $BB18) when it is on the first screen, its hit box off,
 * its animation restarted, state 7, substate 0.
 * WAITS: no.
 */
static void walker_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & HIT_DEAD) == 0 || o->state >= WALKER_STATE_ROW)
        return;
    object_sound_if_on_first_screen(stage14_walker_sound(checked("sound by its row", OBJECT_OWN(Stage14WalkerOwn, o)->row, WALKER_FACINGS)), slot);
    o->hitbox_on = 0;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = WALKER_STATE_ROW;
    o->substate = 0;
}

/*
 * @routine 161C:31A HitBoxByFrameRange161C
 * WHAT IT DOES: A low, forward hit box (offset $F1, $0D, half sizes $10 and $0B) while its frame is 7 to 13, else a tall one (offset 0,
 * half sizes $0C and $16).
 * WAITS: no.
 */
static void walker_box(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->frame >= BOX_LOW_FIRST_FRAME && o->frame < BOX_LOW_END_FRAME) {
        o->hitbox_dx = -0x0F;
        o->hitbox_dy = 0x0D;
        o->hitbox_half_w = 0x10;
        o->hitbox_half_h = 0x0B;
        return;
    }
    o->hitbox_dx = 0;
    o->hitbox_dy = 0;
    o->hitbox_half_w = 0x0C;
    o->hitbox_half_h = 0x16;
}

/*
 * @routine 161C:34B LoadWithPartner161C
 * WHAT IT DOES: Kind $47, state 0. Its record; the next slot emptied and a kind $48 started there at its place; it faces the player's side;
 * its wait $50; its health from the table at $BB8B by its start argument's high nibble; with its start argument odd its place 7 is 1,
 * its frame 1 and its state 4.
 * WAITS: no.
 */
static void walker_load(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14WalkerOwn *own = OBJECT_OWN(Stage14WalkerOwn, o);

    (void)object_load_record(slot);
    object_clear(WALKER_PARTNER(slot));
    object_start_at_place(WALKER_PARTNER_KIND, slot, WALKER_PARTNER(slot));
    o->facing_left = object_left_of_player(slot);
    own->wait = WALKER_START_WAIT;
    o->health = stage14_walker_health(checked("health by its start argument", o->start_arg >> WALKER_HEALTH_SHIFT, WALKER_HEALTHS));
    if ((o->start_arg & 0x01u) == 0)
        return;
    own->row = 1;
    o->frame = 1;
    o->state = WALKER_STATE_TOWARD;
}

/*
 * @routine 161C:399 PaceUntilHit161C
 * WHAT IT DOES: Kind $47, state 2. A hit of 5 or more on a start argument with bit 1: its row is 1, its animation restarts, the
 * state goes on. Otherwise its list at $BBEF; its X speed's whole part the table's at $BBFE by its facing; it moves along X and turns at a ledge or a
 * wall (probe height 8); when it did not, with its turn wait running it counts that down and goes no further, and off the first screen it
 * turns too; to turn, its facing flips and its turn wait is $10.
 * WAITS: no.
 */
static void walker_pace(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14WalkerOwn *own = OBJECT_OWN(Stage14WalkerOwn, o);

    if (o->hit_taken >= DAMAGING_HIT && (o->start_arg & 0x02u) != 0) {
        own->row = 1;
        o->anim_step = 0;
        o->anim_timer = 0;
        o->state++;
        return;
    }
    (void)object_play_list(slot, stage14_list(S14_LIST_PACE));
    /* The reference writes the X speed's high byte alone (calls_b24.c:278). */
    object_set_vx_whole(o, (int8_t)(stage14_pace_speed(checked("pace speed by its facing", o->facing_left, WALKER_FACINGS)) >> 8));
    if (!object_bounce_at_walls(slot, WALKER_PACE_HEIGHT)) {
        if (own->turn_wait != 0) {
            own->turn_wait--;
            return;
        }
        if (object_px_x(o) < 0x0100u)       /* x_hi == 0 (calls_b24.c:285) */
            return;
    }
    o->facing_left ^= 1u;
    own->turn_wait = WALKER_TURN_WAIT;
}

/*
 * @routine 161C:437 ListByStateThenProbe161C
 * WHAT IT DOES: The list of its state less 4 (the table at $BC61); on a new frame its X speed's whole part the table's at $BC5F by its side and
 * a step along X that turns at a ledge or a wall (probe height $0A; what it did is not used).
 * WAITS: no.
 */
static void walker_step_list(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14WalkerOwn *own = OBJECT_OWN(Stage14WalkerOwn, o);

    if (object_play_list(slot, stage14_walk_list(checked("walk list by its state", o->state - WALKER_STATE_TOWARD, WALKER_LISTS))) != FRAME_CHANGED)
        return;
    object_set_vx_whole(o, (int8_t)(stage14_walk_speed(checked("walk speed by its side", own->side, WALKER_FACINGS)) >> 8));      /* the high byte alone (calls_b8.c:507) */
    (void)object_bounce_at_walls(slot, WALKER_STEP_HEIGHT);
}

/*
 * @routine 161C:47F CountDownToState6_161C
 * WHAT IT DOES: Its wait counts down; once it is 0 it goes to state 6, substate 0.
 * WAITS: no.
 */
static void walker_count_down(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14WalkerOwn *own = OBJECT_OWN(Stage14WalkerOwn, o);

    if (own->wait != 0) {
        own->wait--;
        return;
    }
    o->state = WALKER_STATE_ACT;
    o->substate = 0;
}

/*
 * @routine 161C:41A StepTowardUntilNear161C
 * WHAT IT DOES: Kind $47, state 4. Its steps (walker_step_list), then it faces the player's side with its place 1 the same; with the player
 * under $4C away it goes to state 5; then its wait counts down.
 * WAITS: no.
 */
static void walker_toward(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t side;

    walker_step_list(slot);
    side = object_left_of_player(slot);
    o->facing_left = side;
    OBJECT_OWN(Stage14WalkerOwn, o)->side = side;
    if (object_distance_x(slot).distance < WALKER_NEAR)
        o->state = WALKER_STATE_AWAY;
    walker_count_down(slot);
}

/*
 * @routine 161C:491 StepAwayUntilFar161C
 * WHAT IT DOES: Kind $47, state 5. Its steps, then it faces the player's side with its place 1 the other; with the player $6C or more
 * away it goes to state 4; then its wait counts down.
 * WAITS: no.
 */
static void walker_away(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t side;

    walker_step_list(slot);
    side = object_left_of_player(slot);
    o->facing_left = side;
    OBJECT_OWN(Stage14WalkerOwn, o)->side = (uint8_t)(side ^ 1u);
    if (object_distance_x(slot).distance >= WALKER_FAR)
        o->state = WALKER_STATE_TOWARD;
    walker_count_down(slot);
}

/*
 * @routine 161C:4DB SoundAtStep9ThenState4_161C
 * WHAT IT DOES: Kind $47, state 6, substate 1. At its step 9 with its timer 3 a sound $1A on the first screen; its list at $BD09; when it
 * ends its wait is $40, state 4, substate 0.
 * WAITS: no.
 */
static void walker_strike(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->anim_step == WALKER_STRIKE_SOUND_STEP && o->anim_timer == WALKER_STRIKE_SOUND_TIMER)
        object_sound_if_on_first_screen(WALKER_STRIKE_SOUND, slot);
    if (object_play_list(slot, stage14_list(S14_LIST_STRIKE)) != FRAME_LIST_ENDED)
        return;
    OBJECT_OWN(Stage14WalkerOwn, o)->wait = WALKER_STEP_WAIT;
    o->state = WALKER_STATE_TOWARD;
    o->substate = 0;
}

/*
 * @routine 161C:55B SpitNumbered161C
 * WHAT IT DOES: Kind $47, state 6, substate 2. Its list at $BD9E; when it ends its wait is $20, state 5, substate 0. Otherwise on each 4th
 * count of its frames, with a free slot from $30: sound $11 and a kind $49 started at its place, its place 0 its spit count's low three
 * bits (which counts on), facing as it does.
 * WAITS: no.
 */
static void walker_spit(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14WalkerOwn *own = OBJECT_OWN(Stage14WalkerOwn, o);
    int to;

    if (object_play_list(slot, stage14_list(S14_LIST_SPIT_ROW)) == FRAME_LIST_ENDED) {
        own->wait = WALKER_SPIT_REST;
        o->state = WALKER_STATE_AWAY;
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
    OBJECT_OWN(Stage14SpitOwn, &g.objects[to])->number = own->spat & 0x07u;     /* the reference counts on and masks (calls_b31.c:139-141) */
    own->spat++;
    g.objects[to].facing_left = o->facing_left;
}

/*
 * @routine 161C:4B0 JumpByPhaseTable161C4B0 (the table at $BCC2: substates 0 to 2)
 * @routine 161C:4C8 AlternateSubstate1Or2_161C
 * WHAT IT DOES: Kind $47, state 6. Substate 0: its animation restarts and it takes substate 1 or 2 by the low bit of its place 3, which
 * counts on. Substate 1 strikes, substate 2 spits.
 * WAITS: no.
 */
static void walker_act(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14WalkerOwn *own = OBJECT_OWN(Stage14WalkerOwn, o);

    switch (o->substate) {
    case 0:
        o->anim_step = 0;
        o->anim_timer = 0;
        o->substate = (uint8_t)((own->alternate & 0x01u) + 1u);
        own->alternate++;
        break;
    case 1: walker_strike(slot); break;
    case 2: walker_spit(slot); break;
    default: stop("kind $47 substate", o->substate, WALKER_SUBSTATES);
    }
}

/*
 * @routine 161C:5B9 StartRowByWorkK161C
 * WHAT IT DOES: Kind $47, state 7. The next slot emptied; kind $51 started at its place in free slots from $30, facing as it does, their
 * start arguments running through the range its place 7 names in the table at $BDEE (5 to 8, or 0 to 4); then it goes.
 * WAITS: no.
 */
static void walker_start_row(unsigned slot)
{
    const Object *o = &g.objects[slot];
    Stage14Row row = stage14_row(checked("row of pieces", OBJECT_OWN(Stage14WalkerOwn, o)->row, WALKER_ROWS));
    unsigned count = (unsigned)(row.end - row.first);       /* 4 for $05 to $09, 5 for $00 to $05 (the reference's loop runs while the number is under the end, calls_b12.c:664-675) */

    object_clear(WALKER_PARTNER(slot));
    for (unsigned n = 0; n < count; n++) {
        int to = object_find_free(FIRST_SLOT_30, END_SLOT_30);

        if (to < 0)
            break;
        object_start_at_place(ROW_KIND, slot, (unsigned)to);
        g.objects[to].facing_left = o->facing_left;
        g.objects[to].start_arg = (uint8_t)(row.first + n);
    }
    object_clear(slot);
}

/*
 * @routine 161C:2C4 CheckedJump161C2C4 (the table at $BADF: states 0 to 7; its count at place 4 counts on first, then the checks at $BAEF and $BB1A)
 * @routine 161C:390 (state 1's handler: with its X's screen 0 the state goes on)
 * @routine 161C:400 ListThenStep161C_400
 * WHAT IT DOES: Kind $47, a big walker with a partner (kind $48). State 0 loads, 1 waits to come on the first screen, 2 paces until it is
 * hit, 3 plays its list and goes on, 4 and 5 step toward and away from the player, 6 strikes or spits, 7 starts a row of pieces.
 * WAITS: no.
 */
void stage14_kind_47(unsigned slot)
{
    Object *o = &g.objects[slot];

    OBJECT_OWN(Stage14WalkerOwn, o)->frames++;
    walker_hit(slot);
    walker_box(slot);
    switch (o->state) {
    case WALKER_STATE_LOAD: walker_load(slot); break;
    case 1:
        if (object_px_x(o) < 0x0100u)       /* x_hi == 0 */
            o->state++;
        break;
    case WALKER_STATE_PACE: walker_pace(slot); break;
    case 3:
        if (object_play_list(slot, stage14_list(S14_LIST_PACE_WAIT)) == FRAME_LIST_ENDED)
            o->state++;
        break;
    case WALKER_STATE_TOWARD: walker_toward(slot); break;
    case WALKER_STATE_AWAY: walker_away(slot); break;
    case WALKER_STATE_ACT: walker_act(slot); break;
    case WALKER_STATE_ROW: walker_start_row(slot); break;
    default: stop("kind $47 state", o->state, WALKER_STATES);
    }
}

#define PARTNER_FRAME_FIRST 0x10
#define PARTNER_FRAME_END 0x17

/*
 * @routine 161C:732 BoxByPreviousFrame161C
 * WHAT IT DOES: Kind $48, the partner. State 0: its record. Hit-tested (box
 * 2) while the slot before shows frame $10 to $16, standing at its place, facing as it does, its box offset the table's at $BF6F by that
 * frame; otherwise not hit-tested.
 * WAITS: no.
 */
void stage14_kind_48(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *before = &g.objects[slot - 1u];       /* the kind $47 in the slot before */

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (before->frame >= PARTNER_FRAME_FIRST && before->frame < PARTNER_FRAME_END) {
        Stage14Box box = stage14_partner_box((unsigned)(before->frame - PARTNER_FRAME_FIRST));

        o->hitbox_on = 0x02;
        object_copy_place(slot - 1u, slot);
        o->facing_left = before->facing_left;
        o->hitbox_dx = box.dx;
        o->hitbox_dy = box.dy;
        return;
    }
    o->hitbox_on = 0;
}

#define HOP_STEP_UP_WHOLE (-0x10)
#define HOP_RISE_WHOLE (-5)
#define HOP_FALL 0x1Au
#define HOP_PICKS 0x07

/*
 * @routine 161C:5F2 LoadHopScatter161C
 * @routine 161C:63E ListFallMove161C
 * WHAT IT DOES: Kind $49, what the walker spits. State 0: its record; its X speed's whole part by its facing and its Y speed's whole part -16 and a
 * move; an X speed from the table at $BE2E by a roll of 0 to 7 and a Y speed's whole part -5, the X speed negated facing left. After
 * that: its list at $BE5D, $1A a frame on its Y speed and its move.
 * WAITS: no.
 */
void stage14_kind_49(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        (void)object_play_list(slot, stage14_list(S14_LIST_HOP));
        o->vy = (int16_t)((uint16_t)o->vy + HOP_FALL);
        object_apply_velocity(slot);
        return;
    }
    (void)object_load_record(slot);
    /* The reference writes the speeds' high bytes alone first and last, the X speed whole between (calls_b39.c:532-540). */
    object_set_vx_whole(o, (int8_t)(stage14_hop_step(checked("hop step by its facing", o->facing_left, WALKER_FACINGS)) >> 8));
    object_set_vy_whole(o, HOP_STEP_UP_WHOLE);
    object_apply_velocity(slot);
    o->vx = stage14_hop_vx(next_random(&g.random) & HOP_PICKS);
    object_set_vy_whole(o, HOP_RISE_WHOLE);
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
}

#define SHARD_SPRITE_SET 0x08
#define SHARD_ATTR 0x10
#define SHARD_FRAME_BASE 0x28
#define SHED_KIND 0x9B
#define SHED_ROLL 0x07
#define SHARD_FALL 0x20u

/*
 * @routine 161C:66E LoadShard161C
 * @routine 161C:6D4 FallShedding161C
 * WHAT IT DOES: Kind $51, a shard the walker's row throws. State 0: its record, sprite set 8, attribute $10, frame $28 plus its start
 * argument, its speeds from the table at $BEB0 by its start argument, its X speed negated facing left. After that: $20 a frame on its Y
 * speed and its move; on a roll of 0 (one in 8), with a free slot from $30, a kind $9B started at its place, facing as it does, its
 * speeds' whole parts from the table at $BF20 by the start argument (X negated facing left), and moved once.
 * WAITS: no.
 */
void stage14_kind_51(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = SHARD_SPRITE_SET;
        o->sprite_attr = SHARD_ATTR;
        o->frame = (uint8_t)(o->start_arg + SHARD_FRAME_BASE);
        o->vx = stage14_shard_vx(checked("shard speeds by its start argument", o->start_arg, SHARD_PICKS));
        o->vy = stage14_shard_vy(o->start_arg);
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        return;
    }
    o->vy = (int16_t)((uint16_t)o->vy + SHARD_FALL);
    object_apply_velocity(slot);
    if ((next_random(&g.random) & SHED_ROLL) != 0)
        return;
    {
        int to = object_find_free(FIRST_SLOT_30, END_SLOT_30);
        Object *piece;

        if (to < 0)
            return;
        object_start_at_place(SHED_KIND, slot, (unsigned)to);
        piece = &g.objects[to];
        piece->facing_left = o->facing_left;
        if (o->start_arg >= SHARD_PICKS)
            stop("shed speeds by its start argument", o->start_arg, SHARD_PICKS);
        /* The reference writes the speeds' high bytes alone (calls_b40.c:538-540). */
        object_set_vx_whole(piece, (int8_t)(stage14_shed_vx(o->start_arg) >> 8));
        object_set_vy_whole(piece, (int8_t)(stage14_shed_vy(o->start_arg) >> 8));
        if (piece->facing_left != 0)
            object_negate_velocity_x((unsigned)to);
        object_apply_velocity((unsigned)to);
    }
}
