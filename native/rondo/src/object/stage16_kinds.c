/*
 * stage16_kinds.c: stage 16's own smaller kinds (the objects' overlay at sector 18D9), written from the reference C (src/rondo:
 * enemies_l8_st26.c, calls_b29.c, calls_b39.c, calls_b40.c, calls_b48.c, calls_b43.c, calls_b30.c, checked_jump_b.c, stage_loose_s_c.c).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage16_tables.h"
#include "math/math.h"
#include "object/stage16.h"
#include "player/player.h"
#include "system/channels.h"

#define LEADER_SLOT 0x10u               /* the boss's slot, which the shields and the orbiters follow */
#define LEADER_KIND 0xA4                /* the boss awake: its kind with bit 7 */
#define CHANNEL_GLOW 5u                 /* the list channel the glows' lists start on */
#define LIST_KIND LIST_KIND_ONCE                    /* the kind the lists start as */
#define FREE_FIRST 0x30u                /* the slots the spawners find a free one in: $30 to $3F */
#define FREE_END 0x40u
#define KIND_SCATTER 0x2A               /* what the emitters send */

/* The entries each table has on the disc (the overlay at sector 18D9, base $A000), where the code or the next table begins. */
#define FACINGS 2u                      /* the tables the facing picks: $BB0B $BB0D $BB6B $BB6F $BC05 $BCDA $BCEC $BED4 $BF39 $BF3B $BF3F */
#define EMITTER_STATES 3u               /* $BAE5: $BAEB $BB0F $BB73, then code */
#define EMITTER_SLOTS 2u                /* $BB0D: two bytes (the slot less $30), then code */
#define SHIELD_BOX_ENTRIES 4u           /* $BAC0: four boxes of four bytes, then code */
#define FLICKER_DELAYS 2u               /* $BE6C: two bytes, then code */
#define GLOW_LIST_NUMBERS 16u           /* $BE1C: sixteen bytes, then the list at $BE2C */
#define WAVER_HEADINGS 16u              /* $BCDC: sixteen bytes, then the aims */
#define DART_ANGLES 8u                  /* $BED6: eight bytes, then code */
#define ORBITERS 4u                     /* $C054, $C058 (X and Y) and $C0C1: four each */
#define BUBBLE_LISTS 4u                 /* $C11D: four list pointers, then the lists */

static void stop(const char *where, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: stage16_kinds.c %s: %u is past the %u entries of the table\n", where, value, limit);
    exit(1);
}

static unsigned checked(const char *where, unsigned value, unsigned limit)
{
    if (value >= limit)
        stop(where, value, limit);
    return value;
}

static unsigned facing_of(const Object *o, const char *where)
{
    return checked(where, o->facing_left, FACINGS);
}

static void add_vx(Object *o, int16_t word)
{
    o->vx = (int16_t)(o->vx + word);
}

/* The first free slot from $30, started as `kind` where `from` is, facing as it faces; -1 when none is free, where the original does
   nothing (calls_b20.c:369-371). */
static int send_from(unsigned from, uint8_t kind)
{
    int to = object_find_free(FREE_FIRST, FREE_END);

    if (to < 0)
        return -1;
    object_start_at_place(kind, from, (unsigned)to);
    g.objects[to].facing_left = g.objects[from].facing_left;
    return to;
}

/*
 * @routine 18DD:260 LoadRecordAtX80
 * WHAT IT DOES: Kind $22. In state 0 its record, and it stands at X $0080 (enemies_l8_st26.c:372-373 writes the low byte $80 and the
 * high byte 0).
 * WAITS: no.
 */
void stage16_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    object_set_px_x(o, 0x0080);
}

/*
 * @routine 18DC:27D ShieldOfLeader18DC
 * WHAT IT DOES: Kind $25. In state 0 its record and the hitbox its start argument picks (four bytes a box). After that it rides the
 * kind $A4 object in slot $10 (its place, its facing and whether it is hit-tested); with no such object it is cleared.
 * WAITS: no.
 */
void stage16_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *leader = &g.objects[LEADER_SLOT];

    if (o->state == 0) {
        Stage16Box box;

        (void)object_load_record(slot);
        box = stage16_shield_box(checked("shield box by its start argument", o->start_arg, SHIELD_BOX_ENTRIES));
        o->hitbox_half_w = box.half_w;
        o->hitbox_half_h = box.half_h;
        o->hitbox_dx = box.dx;
        o->hitbox_dy = box.dy;
        return;
    }
    if (leader->kind != LEADER_KIND) {
        object_clear(slot);
        return;
    }
    object_copy_place(LEADER_SLOT, slot);
    o->facing_left = leader->facing_left;
    o->hitbox_on = leader->hitbox_on;
}

#define FLICKER_SOUND 0x4B
#define FLICKER_FRAME 0x41
#define FLICKER_ATTR 0x10

typedef OBJECT_OWN_VIEW {
    uint8_t delay;                      /* place 0: frames before it flickers */
} Stage16Flicker;
OBJECT_OWN_FITS(Stage16Flicker);

/*
 * @routine 18DC:66E HoldThenFlicker18DC
 * WHAT IT DOES: Its delay counts down; then its sprite attribute is 0 and its list plays; at the list's end it is cleared.
 * WAITS: no.
 */
static void flicker_step(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Flicker *f = OBJECT_OWN(Stage16Flicker, o);

    if (f->delay != 0) {
        f->delay--;
        return;
    }
    o->sprite_attr = 0;
    if (object_play_list(slot, stage16_list(S16_LIST_FLICKER)) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/*
 * @routine 18DC:64B LoadSoundByArg18DC
 * WHAT IT DOES: Kind $26. In state 0 its record, sound $4B, frame $41, sprite attribute $10 and a delay its start argument picks;
 * after that HoldThenFlicker18DC.
 * WAITS: no.
 */
void stage16_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        flicker_step(slot);
        return;
    }
    (void)object_load_record(slot);
    sound_play(FLICKER_SOUND);
    o->frame = FLICKER_FRAME;
    o->sprite_attr = FLICKER_ATTR;
    OBJECT_OWN(Stage16Flicker, o)->delay = stage16_flicker_delay(checked("flicker delay by its start argument", o->start_arg, FLICKER_DELAYS));
}

#define GLOW_LIST_START 0x87            /* list channel 5's list, started each frame by the first glow */
#define GLOW_ATTR 0x10
#define GLOW_FIRST_FRAME 0x73           /* the frame the second glow's list numbers count from */
#define GLOW_BOX_FRAME 0x7F             /* the frame its hitbox starts at */
#define GLOW_BOXES 5u
#define GLOW_HITBOX_ON 0x02
#define GLOW_TOUCH_HIT 0x02
#define GLOW_TOUCH_VALUE 0x14

/*
 * @routine 18DC:5AF ListSecondBeyond18DC
 * WHAT IT DOES: Its list plays (it is cleared at the end), starts on channel 5 the list its frame less $73 gives, and is not
 * hit-tested; on frames $7F to $83 it is, with the hitbox of that frame and a touch of hit 2 and value $14.
 * WAITS: no.
 */
static void glow_second(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned box_index;

    if (object_play_list(slot, stage16_list(S16_LIST_GLOW_SECOND)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    /* the table is read at the frame less $73 in a byte (stage_loose_s_c.c:1281-1283) */
    list_channel_start(CHANNEL_GLOW, LIST_KIND,
                       stage16_glow_list_number(checked("glow list by its frame", (uint8_t)(o->frame - GLOW_FIRST_FRAME), GLOW_LIST_NUMBERS)));
    o->hitbox_on = 0;
    /* a frame less $7F of 5 or more (in a byte) leaves the hit box off: the original's own case (stage_loose_s_c.c:1287-1291) */
    box_index = (uint8_t)(o->frame - GLOW_BOX_FRAME);
    if (box_index >= GLOW_BOXES)
        return;
    {
        Stage16Box box = stage16_glow_box(box_index);

        o->hitbox_dx = box.dx;
        o->hitbox_dy = box.dy;
        o->hitbox_half_w = box.half_w;
        o->hitbox_half_h = box.half_h;
    }
    o->hitbox_on = GLOW_HITBOX_ON;
    o->touch_hit = GLOW_TOUCH_HIT;
    o->touch_value = GLOW_TOUCH_VALUE;
}

/*
 * @routine 18DC:576 ListBeyond18DC
 * WHAT IT DOES: Start argument 1: sprite attribute $10, its list plays (it is cleared at the end), and list $87 starts on channel 5
 * each frame. Any other start argument above 0: ListSecondBeyond18DC.
 * WAITS: no.
 */
static void glow_first(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->sprite_attr = GLOW_ATTR;
    if (object_play_list(slot, stage16_list(S16_LIST_GLOW_FIRST)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    list_channel_start(CHANNEL_GLOW, LIST_KIND, GLOW_LIST_START);
}

/*
 * @routine 18DC:54D LoadThenList18DC_54D
 * WHAT IT DOES: Kind $27. In state 0 its record. After that by its start argument: 0 its list plays and at its end it is cleared;
 * 1 ListBeyond18DC; any other ListSecondBeyond18DC.
 * WAITS: no.
 */
void stage16_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    switch (o->start_arg) {
    case 0:
        if (object_play_list(slot, stage16_list(S16_LIST_GLOW)) == FRAME_LIST_ENDED)
            object_clear(slot);
        break;
    case 1:
        glow_first(slot);
        break;
    default:
        glow_second(slot);
        break;
    }
}

#define WAVER_SPEED 0x0240              /* its speed's first value, 8.8 */
#define WAVER_SPEED_GROWS 0x0008
#define WAVER_VY_WHOLE 0x20
#define WAVER_FIRST_SLOT 0x30u
#define WAVER_NEAR 0x30                 /* the player nearer than this across, and his Y low byte $AA (calls_b40.c:1164-1165): heading + 8 */
#define WAVER_PLAYER_Y 0xAA
#define WAVER_NEAR_SKEW 8u
#define WAVER_TURN_EVERY 0x07           /* it turns toward its aim when its count's low three bits are 0 */
#define WAVER_TURN_STEP 1

typedef OBJECT_OWN_VIEW {
    uint8_t heading;                    /* place 0: its angle */
    uint8_t count;                      /* place 1: frames since its start, counted every frame */
    uint16_t speed;                     /* places 2 (high) and 3 (low): 8.8 */
} Stage16Waver;
OBJECT_OWN_FITS(Stage16Waver);

/*
 * @routine 18DC:4EE Waver18DC
 * WHAT IT DOES: Its list plays; it flies along its heading at its speed, which grows by 8 a frame; every eighth frame its heading turns
 * one step toward the aim its facing gives.
 * WAITS: no.
 */
static void waver_fly(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Waver *w = OBJECT_OWN(Stage16Waver, o);

    (void)object_play_list(slot, stage16_list(S16_LIST_WAVER));
    object_set_velocity_from_angle(o, w->heading, w->speed);
    object_apply_velocity(slot);
    w->speed = (uint16_t)(w->speed + WAVER_SPEED_GROWS);
    if ((w->count & WAVER_TURN_EVERY) != 0)
        return;
    w->heading = turn_angle_toward(w->heading, stage16_waver_aim(facing_of(o, "waver aim by its facing")), WAVER_TURN_STEP);
}

/*
 * @routine 18DC:486 LoadWaver18DC
 * WHAT IT DOES: Kind $28. Its count goes up each frame. In state 0 its record, speed $0240, the X speed's high byte its facing gives
 * and the Y speed's $20, a step along them, and a first heading by its slot less $30 and its facing (four on for the second), 8 more
 * when the player is less than $30 across and at Y low $AA. After that Waver18DC.
 * WAITS: no.
 */
void stage16_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Waver *w = OBJECT_OWN(Stage16Waver, o);
    unsigned index;

    w->count++;
    if (o->state != 0) {
        waver_fly(slot);
        return;
    }
    (void)object_load_record(slot);
    w->speed = WAVER_SPEED;
    /* the high bytes of both speeds alone (calls_b40.c:1156-1158) */
    object_set_vx_whole(o, (int8_t)(stage16_waver_first_vx(facing_of(o, "waver step by its facing")) >> 8));
    object_set_vy_whole(o, WAVER_VY_WHOLE);
    object_apply_velocity(slot);
    index = (o->facing_left << 2) + (slot - WAVER_FIRST_SLOT);
    if (object_distance_x(slot).distance < WAVER_NEAR && object_px_y_in_screen(&g.objects[PLAYER_SLOT]) == WAVER_PLAYER_Y)
        index += WAVER_NEAR_SKEW;
    w->heading = stage16_waver_heading(checked("waver heading by its facing and slot", index, WAVER_HEADINGS));
}

#define EMITTER_SOUND 0x4D
#define EMITTER_HITBOX_ON 0x02
#define EMITTER_SEND_EVERY 0x03         /* it sends when its count's low two bits are 0 */

typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* place 0: frames since its start, counted every frame */
} Stage16Emitter;
OBJECT_OWN_FITS(Stage16Emitter);

/*
 * @routine 18DC:2D0 CheckedJump18DC2D0
 * WHAT IT DOES: Kind $29. Its count goes up each frame, then its state's handler (the table at $BAE5, states 0 to 2).
 * State 0 (@routine 18DC:2EB): its record, the X speed's high byte its facing gives, the Y speed's high byte its slot less $30 gives,
 * a step, sound $4D. State 1 (@routine 18DC:30F): its list plays; at its end its X speed is the word its facing gives, its Y speed 0,
 * it is hit-tested (2) and goes on. State 2 (@routine 18DC:373): its list plays, it moves and its X speed grows by the word its
 * facing gives; every fourth frame a kind $2A in a free slot from $30 where it is, facing as it does.
 * WAITS: no.
 */
void stage16_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Emitter *e = OBJECT_OWN(Stage16Emitter, o);

    e->count++;
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        /* the high bytes of both speeds alone (calls_b6.c:582-595) */
        object_set_vx_whole(o, (int8_t)(stage16_emitter_first_vx(facing_of(o, "emitter first step by its facing")) >> 8));
        object_set_vy_whole(o, (int8_t)(stage16_emitter_first_vy(checked("emitter first rise by its slot", slot - FREE_FIRST, EMITTER_SLOTS)) >> 8));
        object_apply_velocity(slot);
        sound_play(EMITTER_SOUND);
        break;
    case 1:
        if (object_play_list(slot, stage16_list(S16_LIST_EMITTER_RISE)) != FRAME_LIST_ENDED)
            break;
        o->vx = stage16_emitter_vx(facing_of(o, "emitter walk by its facing"));      /* both bytes of both speeds (calls_b10.c:436-446) */
        o->vy = 0;
        o->hitbox_on = EMITTER_HITBOX_ON;
        o->state++;
        break;
    case 2:
        (void)object_play_list(slot, stage16_list(S16_LIST_EMITTER_FLY));
        object_apply_velocity(slot);
        add_vx(o, stage16_emitter_pull(facing_of(o, "emitter pull by its facing")));
        if ((e->count & EMITTER_SEND_EVERY) == 0)
            (void)send_from(slot, KIND_SCATTER);
        break;
    default:
        stop("kind $29 state", o->state, EMITTER_STATES);
    }
}

#define SCATTER_X_MASK 0x0F             /* the second step: a random X speed's high byte of 0 to $0F less 8 */
#define SCATTER_X_LESS 0x08
#define SCATTER_Y_MASK_WIDE 0x3F        /* a random Y speed's high byte, with a start argument: 0 to $3F less $20 */
#define SCATTER_Y_LESS_WIDE 0x20
#define SCATTER_Y_MASK 0x1F             /* and without: 0 to $1F less $10 */
#define SCATTER_Y_LESS 0x10

/*
 * @routine 18DC:407 FlightBeyond18DC, @routine 18DC:44D FlightSecondBeyond18DC
 * WHAT IT DOES: A start argument of 0: its list plays (it is cleared at the end), it moves along X, and its X speed grows by the word
 * the emitter's table gives by its facing. Any other: the same with the second list and the word at $BF3F.
 * WAITS: no.
 */
static void scatter_flight(unsigned slot)
{
    Object *o = &g.objects[slot];
    bool second = o->start_arg != 0;
    FrameList list = stage16_list(second ? S16_LIST_FLIGHT_SECOND : S16_LIST_FLIGHT);

    if (object_play_list(slot, list) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity_x(slot);
    add_vx(o, second ? stage16_flight_second_pull(facing_of(o, "flight pull by its facing")) : stage16_emitter_pull(facing_of(o, "flight pull by its facing")));
}

/*
 * @routine 18DC:3C2 LoadScatterByArg18DC
 * WHAT IT DOES: Kind $2A. After state 0 FlightBeyond18DC. In state 0 its record, a step along X at the high byte its facing gives, an
 * X speed of a random 0 to $0F less 8 and a Y speed (by its start argument: 0 to $3F less $20, or 0 to $1F less $10) both whole
 * parts, a step along both, and an X speed whole part of 0 (its fraction stays).
 * WAITS: no.
 */
void stage16_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        scatter_flight(slot);
        return;
    }
    (void)object_load_record(slot);
    /* only the high bytes of the speeds are written, each a signed whole (calls_b48.c:548-563) */
    object_set_vx_whole(o, (int8_t)(stage16_scatter_first_vx(facing_of(o, "scatter first step by its facing")) >> 8));
    object_apply_velocity_x(slot);
    object_set_vx_whole(o, (int8_t)((next_random(&g.random) & SCATTER_X_MASK) - SCATTER_X_LESS));
    if (o->start_arg != 0)
        object_set_vy_whole(o, (int8_t)((next_random(&g.random) & SCATTER_Y_MASK_WIDE) - SCATTER_Y_LESS_WIDE));
    else
        object_set_vy_whole(o, (int8_t)((next_random(&g.random) & SCATTER_Y_MASK) - SCATTER_Y_LESS));
    object_apply_velocity(slot);
    object_set_vx_whole(o, 0);
}

#define DART_VY_WHOLE 0x04
#define DART_SPEED 0x0700               /* the speed its angle gives it, 8.8 */
#define DART_LIST_FIRST_FRAME 0x6B
#define DART_LIST_START 0x88

/*
 * @routine 18DC:6A2 LoadAngleByArg18DC
 * @routine 18DC:6DE ListMoveChannel18DC
 * WHAT IT DOES: Kind $2C. In state 0 its record, the X speed's high byte its facing gives and a Y speed's of 4, a step, and then its
 * velocity along the angle its facing (four on for the second) and start argument give at speed $0700. After that its list plays, it
 * moves, and list channel 5 starts the list its frame less $6B gives, a quarter, from $88.
 * WAITS: no.
 */
void stage16_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        unsigned index;

        (void)object_load_record(slot);
        /* the high bytes of both speeds alone (calls_b39.c:672-675) */
        object_set_vx_whole(o, (int8_t)(stage16_dart_first_vx(facing_of(o, "dart step by its facing")) >> 8));
        object_set_vy_whole(o, DART_VY_WHOLE);
        object_apply_velocity(slot);
        index = (o->facing_left << 2) + o->start_arg;
        object_set_velocity_from_angle(o, stage16_dart_angle(checked("dart angle by its facing and start argument", index, DART_ANGLES)), DART_SPEED);
        return;
    }
    (void)object_play_list(slot, stage16_list(S16_LIST_DART));
    object_apply_velocity(slot);
    /* the list number is the reference's own sum of the frame (calls_b39.c:703) */
    list_channel_start(CHANNEL_GLOW, LIST_KIND, (uint8_t)((uint8_t)(o->frame - DART_LIST_FIRST_FRAME) / 4u + DART_LIST_START));
}

#define HOPPER_LIST_START 0x8E
#define HOPPER_SEND_EVERY 0x01          /* it sends when its count's low bit is 0 */
#define HOPPER_SENT_ARG 1               /* the kind $2A it sends takes the second list */

typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* place 0: frames since its start, counted every frame */
} Stage16Hopper;
OBJECT_OWN_FITS(Stage16Hopper);

/*
 * @routine 18DC:710 LoadAimByFacing18DC
 * @routine 18DC:743 FlyAccelDropping18DC
 * WHAT IT DOES: Kind $2D. Its count goes up each frame. In state 0 its record, a step along X at the high byte its facing gives, and
 * the X speed the word its facing gives. After that its list plays, it moves, its X speed grows by the word at $BF3F, list $8E starts
 * on channel 5, and every other frame a kind $2A with start argument 1 in a free slot from $30 where it is, facing as it does.
 * WAITS: no.
 */
void stage16_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Hopper *h = OBJECT_OWN(Stage16Hopper, o);

    h->count++;
    if (o->state == 0) {
        (void)object_load_record(slot);
        object_set_vx_whole(o, (int8_t)(stage16_hopper_first_vx(facing_of(o, "hopper first step by its facing")) >> 8));      /* the high byte alone (calls_b43.c:918-919) */
        object_apply_velocity_x(slot);
        o->vx = stage16_hopper_vx(facing_of(o, "hopper speed by its facing"));      /* both bytes (calls_b43.c:921-926) */
        return;
    }
    (void)object_play_list(slot, stage16_list(S16_LIST_HOPPER));
    object_apply_velocity(slot);
    add_vx(o, stage16_flight_second_pull(facing_of(o, "hopper pull by its facing")));
    list_channel_start(CHANNEL_GLOW, LIST_KIND, HOPPER_LIST_START);
    if ((h->count & HOPPER_SEND_EVERY) != 0)
        return;
    {
        int to = send_from(slot, KIND_SCATTER);

        if (to >= 0)
            g.objects[to].start_arg = HOPPER_SENT_ARG;
    }
}

#define SPURT_X_MASK 0x3F               /* a random X speed's high byte of 0 to $3F less $20 */
#define SPURT_X_LESS 0x20
#define SPURT_FIRST_VY_WHOLE (-0x20)
#define SPURT_VY_WHOLE 0x0C
#define SPURT_PICK_MASK 0x03
#define SPURT_FACING_SHIFT 2            /* four words of the table for each facing */
#define SPURT_RISE 0x0100               /* its Y speed falls by this a frame */

/*
 * @routine 18DC:794 LoadRandomUp18DC
 * @routine 18DC:7E5 ListMoveSlowing18DC
 * WHAT IT DOES: Kind $2E. In state 0 its record, a random X speed's high byte and a Y speed's of $E0, a step, then an X speed from
 * the table by its facing and a random pick, and a Y speed's high byte of $0C. After that its list plays (it is cleared at the end),
 * it moves, and its Y speed drops by $0100 a frame.
 * WAITS: no.
 */
void stage16_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        unsigned index;

        (void)object_load_record(slot);
        /* the high bytes of the speeds alone (calls_b39.c:806-820) */
        object_set_vx_whole(o, (int8_t)((next_random(&g.random) & SPURT_X_MASK) - SPURT_X_LESS));
        object_set_vy_whole(o, SPURT_FIRST_VY_WHOLE);
        object_apply_velocity(slot);
        /* an entry of eight words: the facing (0 or 1) times 4 and a pick of 0 to 3, of the 16 bytes at $BFD5 */
        index = (facing_of(o, "spurt speed by its facing") << SPURT_FACING_SHIFT) + (next_random(&g.random) & SPURT_PICK_MASK);
        o->vx = stage16_spurt_vx(index);        /* both bytes */
        object_set_vy_whole(o, SPURT_VY_WHOLE);
        return;
    }
    if (object_play_list(slot, stage16_list(S16_LIST_SPURT)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity(slot);
    o->vy = (int16_t)(o->vy - SPURT_RISE);
}

#define ORBITER_FIRST_SLOT 0x11u
#define ORBITER_ATTR 0x10
#define ORBITER_FRAME 0x12
#define ORBITER_SPEED_GROWS 0x0008
#define ORBITER_AIM_MASK 0xF8u          /* the angle to the leader, kept to eighths */
#define ORBITER_TURN_STEP 8

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0: its heading */
    uint16_t speed;                     /* places 1 (high) and 2 (low): 8.8 */
} Stage16Orbiter;
OBJECT_OWN_FITS(Stage16Orbiter);

/*
 * @routine 18DD:017 LoadOrbiter18DD
 * @routine 18DD:0C5 LeftOfSlot16_18DD
 * @routine 18DD:060 OrbitSlot16_18DD
 * WHAT IT DOES: Kind $2F. In state 0 its record, its heading, X and Y by its slot less $11 (both screens 0), speed 0, sprite attribute
 * $10, frame $12. After that it flies along its heading at its speed, which grows by 8 a frame; its heading turns 8 toward the angle
 * to the object in slot $10 (in eighths); and it is cleared unless it is on the side of that object's X low byte its slot gives
 * (slots $11 and $12 left of it, $13 and $14 not).
 * WAITS: no.
 */
void stage16_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Orbiter *r = OBJECT_OWN(Stage16Orbiter, o);
    const Object *leader = &g.objects[LEADER_SLOT];
    unsigned index = checked("orbiter table by its slot", slot - ORBITER_FIRST_SLOT, ORBITERS);
    uint8_t aim;

    if (o->state == 0) {
        (void)object_load_record(slot);
        r->angle = stage16_orbiter_angle(index);
        object_set_px_x(o, stage16_orbiter_x(index));   /* the original writes the low byte and a high byte of 0 (calls_b43.c:1371-1382) */
        object_set_px_y(o, stage16_orbiter_y(index));
        r->speed = 0;
        o->sprite_attr = ORBITER_ATTR;
        o->frame = ORBITER_FRAME;
        return;
    }
    object_set_velocity_from_angle(o, r->angle, r->speed);
    object_apply_velocity(slot);
    r->speed = (uint16_t)(r->speed + ORBITER_SPEED_GROWS);
    aim = (uint8_t)(angle_between(object_px_x(o), object_px_y(o), object_px_x(leader), object_px_y(leader)) & ORBITER_AIM_MASK);
    r->angle = turn_angle_toward(r->angle, aim, ORBITER_TURN_STEP);
    /* the X low bytes are compared (leaf_b4.c:616-622), the answer against the side byte of the table (calls_b43.c:1438) */
    if ((object_px_x_in_screen(o) < object_px_x_in_screen(leader) ? 1u : 0u) != stage16_orbiter_side(index))
        object_clear(slot);
}

#define BUBBLE_SPRITES 0x06
#define BUBBLE_Y_LOW 0x78
#define BUBBLE_PICKS 0x03               /* its start argument: a random 0 to 3, which picks its list */
#define BUBBLE_X_MASK 0x1F
#define BUBBLE_X_BASE 0x10

/*
 * @routine 18DD:0D1 BubbleAtRandom18DD
 * WHAT IT DOES: Kind $32. In state 0 its record, sprite set 6, a start argument of 0 to 3 at random, both screens 0, Y low $78 and X
 * low a random byte less a random 0 to $1F, plus $10. After that the list its start argument names plays, and at its end it is cleared.
 * WAITS: no.
 */
void stage16_kind_32(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        uint8_t less;

        (void)object_load_record(slot);
        o->sprite_set = BUBBLE_SPRITES;
        o->start_arg = (uint8_t)(next_random(&g.random) & BUBBLE_PICKS);
        object_set_px_y(o, BUBBLE_Y_LOW);
        less = (uint8_t)(next_random(&g.random) & BUBBLE_X_MASK);
        /* a byte sum, the original's own (calls_b30.c:80-85): the high byte of X is written 0 after it */
        object_set_px_x(o, (uint8_t)(next_random(&g.random) - less + BUBBLE_X_BASE));
        return;
    }
    if (object_play_list(slot, stage16_bubble_list(checked("bubble list by its start argument", o->start_arg, BUBBLE_LISTS))) == FRAME_LIST_ENDED)
        object_clear(slot);
}
