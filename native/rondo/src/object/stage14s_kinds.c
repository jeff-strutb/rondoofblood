/*
 * stage14s_kinds.c: stage 14's secret route's own kinds besides the boss (the overlay at sector 16C9), written from the overlay's
 * bytes on the disc: the spit, the floor's slider, the head with its arm (five segments) and two hands that seize the player, the
 * shards it scatters, the eyes, and a dropper of shards.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage14s_tables.h"
#include "math/math.h"
#include "object/item_views.h"
#include "object/stage14s.h"
#include "player/player.h"

#define HEAD_SLOT 0x16u
#define KIND_HEAD 0x23
#define KIND_SEGMENT 0x24
#define KIND_HAND 0x25
#define KIND_SHARD 0x26
#define KIND_THROWN 0x9A
#define KIND_SPARK 0x9B
#define KIND_PIECE 0x2C
#define FIRST_SEGMENT 0x11u
#define LAST_SEGMENT 0x15u
#define FIRST_HAND 0x17u

static Stage14sArm *arm(unsigned slot)
{
    return OBJECT_OWN(Stage14sArm, &g.objects[slot]);
}

static uint8_t angle_to_player(unsigned slot)
{
    const Object *o = &g.objects[slot];
    const Object *p = &g.objects[PLAYER_SLOT];

    return angle_between(object_px_x(o), object_px_y(o), object_px_x(p), object_px_y(p));
}

/* @routine 16CB:6EC LoadThenScatterAlongList: kind $22. Its record, attribute $10, a random step (8 either way, up to 16 up) and
   random speeds; then its list rising, and it goes at the list's end.
   @routine 16CB:74F StepScatterAlongList */
void stage14s_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_attr = 0x10;
        /* Kind $22 starts only in a slot object_find_free emptied (stage14s_boss.c): both speeds' low bytes are 0. */
        o->vx = (int16_t)((uint16_t)(uint8_t)((next_random(&g.random) & 0x0Fu) - 8u) << 8);
        o->vy = (int16_t)((uint16_t)(uint8_t)((next_random(&g.random) & 0x0Fu) - 0x10u) << 8);
        object_apply_velocity(slot);
        o->vx = stage14s_spit_vx(next_random(&g.random) & 0x03u);
        o->vy = stage14s_spit_vy(next_random(&g.random) & 0x03u);
        o->anim_step = 0;
        o->anim_timer = 0;
        return;
    }
    if (object_play_list(slot, stage14s_list(S14_LIST_SPIT)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity_y(slot);
}

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 */
} Stage14sWait;
OBJECT_OWN_FITS(Stage14sWait);

/* @routine 16CC:02E: every fourth count sound $19 and a thrown item (kind $9A, number 1, a random row) 16 above the floor, with a
   random step along X; with no free slot from $30 it goes into slot $40, as the original's finder left it. */
static void slide_throw(unsigned slot)
{
    Object *t;
    int to;

    if ((OBJECT_OWN(Stage14sWait, &g.objects[slot])->wait & 0x03u) != 0)
        return;
    sound_play(0x19);
    to = object_find_free(0x30, 0x40);
    if (to < 0)
        to = 0x40;
    object_start_at_place(KIND_THROWN, slot, (unsigned)to);
    t = &g.objects[to];
    /* only kind $27 throws, in its state 1, where it stays at the Y its state 0 set whole ($F6 on screen 0): the item took that place,
       so the low-byte write is the whole pixel; the fraction (the boss's, which it started from) stays */
    object_set_px_y(t, 0xC2);
    THROWN_NUMBER(t) = 1;
    THROWN_ROW(t) = (uint8_t)(next_random(&g.random) & 0x07u);
    object_set_vx_whole(t, (uint8_t)((next_random(&g.random) & 0x1Fu) - 8u));
    object_apply_velocity_x((unsigned)to);
    object_set_vx_whole(t, 0);
}

/* @routine 16CB:76A JumpByStateTable16CB76A: kind $27. Its record at X $10, Y $F6 under the raster band; for $40 counts it throws
   items; then it leaps along its list (sound $8E at its fourth pair), falling ($09 a frame), and off the screen the band goes and so
   does it. */
void stage14s_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sWait *w = OBJECT_OWN(Stage14sWait, o);

    switch (o->state) {
    case 0:                             /* @routine 16CB:782 */
        (void)object_load_record(slot);
        g.raster_effect = 0x0B;
        g.raster_arg = 0xBF;
        object_set_px_x(o, 0x0010);     /* X screen 0, low byte $10 */
        object_set_px_y(o, 0x00F6);     /* Y screen 0, low byte $F6 */
        w->wait = 0x40;
        break;
    case 1:                             /* @routine 16CB:7A3 */
        slide_throw(slot);
        if (--w->wait != 0)
            break;
        o->vx = 0x0200;
        o->vy = (int16_t)0xFDC0;
        o->state++;
        break;
    default:                            /* @routine 16CB:7C3 */
        if (object_play_list(slot, stage14s_list(S14_LIST_SLIDE)) == FRAME_CHANGED && o->anim_step == 3)
            sound_play(0x8E);
        object_apply_velocity(slot);
        o->vy = (int16_t)(o->vy + 0x09);
        if (object_y_screen(o) == 0)
            break;
        g.raster_arg = 0;
        g.raster_effect = 0;
        object_clear(slot);
        break;
    }
}

/* @routine 16CC:112: its arm follows it: the last segment at the head (stepped down by the head's frame), each other at the next,
   8 down; each then swings out 6 along its angle (half along X). */
static void arm_follow(void)
{
    for (unsigned s = LAST_SEGMENT; s >= FIRST_SEGMENT; s--) {
        Object *seg = &g.objects[s];

        if (s == LAST_SEGMENT) {
            object_copy_place(HEAD_SLOT, s);
            object_set_vy_whole(seg, stage14s_arm_step((uint8_t)(g.objects[HEAD_SLOT].frame - 0x0Cu)));
        } else {
            object_copy_place(s + 1u, s);
            object_set_vy_whole(seg, 0x08);
        }
        object_apply_velocity_y(s);
        object_set_velocity_from_angle(seg, arm(s)->angle, 0x0600);
        seg->vx = (int16_t)(seg->vx >> 1);
        object_apply_velocity(s);
    }
}

/* @routine 16CC:06E JumpByStateTable16CC06E: kind $23, the head (in slot $16). Its record (counted at the boss's place 8) below the
   screen's top at X $A0, rising $0260; its arm's five segments (kind $24 in slots $11 to $15) and two hands (kind $25 in $17 and
   $18). It rises, slowing, to its stop (sound $8F); then it lunges at the point 64 below the player at $04C0 and either rises off
   ($20 a frame) or, sound $2A, shoots shards (kind $26) every eighth count for $60 counts and then rises off. */
void stage14s_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sWait *w = OBJECT_OWN(Stage14sWait, o);
    const Object *p = &g.objects[PLAYER_SLOT];
    uint8_t angle;
    int to;

    switch (o->state) {
    case 0:                             /* @routine 16CC:086 */
        (void)object_load_record(slot);
        OBJECT_OWN(Stage14sBoss, &g.objects[STAGE14S_BOSS_SLOT])->heads++;
        object_set_px_x(o, 0x00A0);     /* X screen 0, low byte $A0 */
        object_set_px_y(o, 0xFFA0);     /* Y screen $FF, low byte $A0 */
        o->vy = 0x0260;
        for (unsigned s = FIRST_SEGMENT; s <= LAST_SEGMENT; s++) {
            object_clear(s);
            object_start_at_place(KIND_SEGMENT, slot, s);
        }
        object_clear(FIRST_HAND);
        object_start_at_place(KIND_HAND, slot, FIRST_HAND);
        object_clear(FIRST_HAND + 1u);
        object_start_at_place(KIND_HAND, slot, FIRST_HAND + 1u);
        break;
    case 1:                             /* @routine 16CC:0CA */
        arm_follow();
        (void)object_play_list(slot, stage14s_list(S14_LIST_HEAD));
        object_apply_velocity_y(slot);
        if (object_y_screen(o) != 0)
            break;
        if ((uint16_t)o->vy >= 0x10) {  /* no borrow */
            o->vy = (int16_t)(o->vy - 0x10);
            break;
        }
        o->vy = (int16_t)(o->vy - 0x10);
        sound_play(0x8F);
        w->wait = 0x40;
        o->state++;
        break;
    default:                            /* @routine 16CC:165 */
        arm_follow();
        switch (o->substate) {
        case 0:                         /* @routine 16CC:184 */
            (void)object_play_list(slot, stage14s_list(S14_LIST_HEAD));
            if (--w->wait != 0)
                break;
            angle = angle_between_offset(object_px_x(o), object_px_y(o), object_px_x(p), object_px_y(p), 0x0000, 0x0040);
            object_set_velocity_from_angle(o, angle, 0x04C0);
            w->wait = 0x60;
            o->substate = (uint8_t)((OBJECT_OWN(Stage14sBoss, &g.objects[STAGE14S_BOSS_SLOT])->heads & 0x01u) + 1u);
            break;
        case 2:                         /* @routine 16CC:1FB */
            sound_play(0x2A);
            o->substate++;
            break;
        case 3:                         /* @routine 16CC:204 */
            (void)object_play_list(slot, stage14s_list(S14_LIST_HEAD_RISE));
            if ((w->wait & 0x07u) == 0) {
                to = object_find_free(0x30, 0x40);
                if (to >= 0)
                    object_start_at_place(KIND_SHARD, slot, (unsigned)to);
            }
            if (--w->wait != 0)
                break;
            o->vy = 0;
            o->substate++;
            break;
        default:                        /* @routine 16CC:1BD (1) and 16CC:22F (4): it rises off */
            (void)object_play_list(slot, stage14s_list(o->substate == 1 ? S14_LIST_HEAD_RISE : S14_LIST_HEAD));
            object_apply_velocity(slot);
            o->vy = (int16_t)(o->vy - 0x20);
            if (object_y_screen(o) != 0 && (object_px_y_in_screen(o) & 0x80u) == 0)
                object_clear(slot);
            break;
        }
        break;
    }
}

/* @routine 16CC:2C2: outside the stage's sub-mode 4: not holding, it is hit-tested, and a touch (1 to 4) seizes the player where he
   is from it; holding, it drags him (his pad held, the head's X speed, 1 up), its pull on him easing to nothing, until it nears the
   screen's top or sides. */
static void grab(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sArm *a = arm(slot);
    Object *p = &g.objects[PLAYER_SLOT];

    if (g.game_sub_mode == 4)
        return;
    if (a->holding == 0) {
        o->hitbox_on = 2;
        if (o->hit_taken == 0 || o->hit_taken >= 5)
            return;
        a->pull_x = (uint8_t)(object_px_x_in_screen(p) - object_px_x_in_screen(o));
        a->pull_y = (uint8_t)(object_px_y_in_screen(p) - object_px_y_in_screen(o));
        a->holding = 1;
        return;
    }
    if (object_px_y_in_screen(o) < 0x20 || object_px_x_in_screen(o) < 0x30 || object_px_x_in_screen(o) >= 0xD0) {
        o->hitbox_on = 0;
        a->holding = 0;
        return;
    }
    object_copy_place(slot, PLAYER_SLOT);
    object_set_vx_whole(p, a->pull_x);
    object_set_vy_whole(p, a->pull_y);
    object_apply_velocity(PLAYER_SLOT);
    if (a->pull_x != 0)
        a->pull_x = (uint8_t)(a->pull_x + stage14s_pull_ease(a->pull_x >> 7));
    if (a->pull_y != 0)
        a->pull_y = (uint8_t)(a->pull_y + stage14s_pull_ease(a->pull_y >> 7));
    p->vx = g.objects[HEAD_SLOT].vx;
    p->vy = (int16_t)0xFF00;
    player_force_pad(2, 0);
}

/* @routine 16CC:23C StateWhileOwner16CC: kind $24, an arm's segment. While the head lives: its record with a wait and frame by its
   slot; then it swings (2 a frame), the first segment seizing as a hand does.
   @routine 16CC:25E LoadByPieceSlot16CC
   @routine 16CC:286 CountThenHold16CC */
void stage14s_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sArm *a = arm(slot);
    unsigned n = (uint8_t)(slot - FIRST_SEGMENT);

    if (g.objects[HEAD_SLOT].kind != KIND_HEAD) {
        object_clear(slot);
        return;
    }
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        a->wait = stage14s_segment_wait(n);
        o->frame = stage14s_segment_frame(n);
        break;
    case 1:
        if (--a->wait == 0)
            o->state++;
        break;
    default:
        a->angle = (uint8_t)(a->angle + 2u);
        if (slot == FIRST_SEGMENT)
            grab(slot);
        break;
    }
}

/* @routine 16CC:297 FollowSlot16ThenHold16CC: kind $25, a hand. While the head lives: its record (35 down); then at the head moved
   by its step, seizing the player. */
void stage14s_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[HEAD_SLOT].kind != KIND_HEAD) {
        object_clear(slot);
        return;
    }
    if (o->state == 0) {
        (void)object_load_record(slot);
        o->vy = 0x2300;                 /* the hand's slot was emptied by the head (object_clear(FIRST_HAND...)): the low byte is 0 */
        return;
    }
    object_copy_place(HEAD_SLOT, slot);
    /* The hand's X speed is written only here, from the emptied slot: its low byte is 0. */
    o->vx = stage14s_hand_step((uint8_t)(slot - FIRST_HAND));
    object_apply_velocity(slot);
    grab(slot);
}

/* @routine 16CC:36D JumpByStateTable16CC36D: kind $26, a shard. Its record at the first segment, a random speed left (up to 3) and
   falling ($02C0); on its list to the floor (Y $B8), where it lies blinking $20 frames, not hit-tested, and goes. */
void stage14s_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sWait *w = OBJECT_OWN(Stage14sWait, o);
    uint8_t high;

    switch (o->state) {
    case 0:                             /* @routine 16CC:385 */
        (void)object_load_record(slot);
        object_copy_place(FIRST_SEGMENT, slot);
        high = (uint8_t)((next_random(&g.random) & 0x03u) + 0xFDu);
        o->vx = (int16_t)(uint16_t)(high << 8 | next_random(&g.random));
        o->vy = 0x02C0;
        break;
    case 1:                             /* @routine 16CC:3A9 */
        (void)object_play_list(slot, stage14s_list(S14_LIST_SHARD));
        object_apply_velocity(slot);
        if (object_px_y_in_screen(o) < 0xB8)
            break;
        /* B: the Y's low byte alone, as the original: the shard took the head segment's place, which comes from the boss's pursuit flight,
           whose Y screen the code does not bound; its screen byte and fraction stay */
        object_set_px_y_in_screen(o, 0xB8);
        (void)next_random(&g.random);
        w->wait = 0x20;
        o->sprite_attr = 0x10;
        o->hitbox_on = 0;
        o->state++;
        break;
    default:                            /* @routine 16CC:3E0 */
        (void)object_play_list(slot, stage14s_list(S14_LIST_SHARD));
        if (--w->wait == 0)
            object_clear(slot);
        break;
    }
}

typedef OBJECT_OWN_VIEW {
    uint16_t speed;                     /* places 0 (high) and 1 (low): 8.8 */
    uint8_t angle;                      /* place 2 */
} Stage14sEye;
OBJECT_OWN_FITS(Stage14sEye);

/* @routine 16CC:3F4 JumpByStateTable16CC3F4: kind $28, an eye. Its record at a random place in the screen's upper part; it opens
   (hittable), then flies at the player speeding up 8 a frame. */
void stage14s_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sEye *e = OBJECT_OWN(Stage14sEye, o);
    uint8_t first;

    switch (o->state) {
    case 0:                             /* @routine 16CC:40C */
        (void)object_load_record(slot);
        first = (uint8_t)(next_random(&g.random) & 0x7Fu);
        object_set_px_x(o, (uint8_t)((next_random(&g.random) & 0x3Fu) + first + 0x20u));     /* X screen 0 */
        object_set_px_y(o, (uint8_t)((next_random(&g.random) & 0x3Fu) + 0x10u));             /* Y screen 0 */
        break;
    case 1:                             /* @routine 16CC:436 */
        if (object_play_list(slot, stage14s_list(S14_LIST_EYE_OPEN)) != FRAME_LIST_ENDED)
            break;
        o->hitbox_on = 2;
        e->angle = angle_to_player(slot);
        e->speed = 0x0080;
        o->state++;
        break;
    default:                            /* @routine 16CC:46B */
        (void)object_play_list(slot, stage14s_list(S14_LIST_EYE));
        object_set_velocity_from_angle(o, e->angle, e->speed);
        e->speed = (uint16_t)(e->speed + 8u);
        object_apply_velocity(slot);
        break;
    }
}

/* @routine 16CC:4A5 DropThenScatter16CC: kind $2B. Its record, attribute $10, frame $1F; it falls ($18 a frame) to Y $B8, where it
   breaks into six pieces (kind $2C, numbered) in free slots from $30, and goes. */
void stage14s_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_attr = 0x10;
        o->frame = 0x1F;
        return;
    }
    o->vy = (int16_t)(o->vy + 0x18);
    object_apply_velocity_y(slot);
    if (object_px_y_in_screen(o) < 0xB8)
        return;
    /* B: the last drop took the dead boss's place (the pursuit flight, Y screen not bounded): the screen byte and fraction stay */
    object_set_px_y_in_screen(o, 0xB8);
    for (uint8_t n = 0; n < 6; n++) {
        to = object_find_free(0x30, 0x40);
        if (to < 0)
            break;
        object_start_at_place(KIND_PIECE, slot, (unsigned)to);
        g.objects[to].start_arg = n;
    }
    object_clear(slot);
}

/* @routine 16CC:583: now and then a spark (kind $9B) in a free slot from $30. */
static void piece_spark(unsigned slot)
{
    int to;

    if ((next_random(&g.random) & 0x0Fu) != 0)
        return;
    to = object_find_free(0x30, 0x40);
    if (to >= 0)
        object_start_at_place(KIND_SPARK, slot, (unsigned)to);
}

/* @routine 16CC:4F5 LoadByArgTables16CC: kind $2C. Its record, attribute $10, frame and speeds by its start argument; it arcs ($18 a
   frame down) sparking to Y $BC, lies there $40 frames sparking, and goes.
   @routine 16CC:548 SpawnFallThenWait16CC */
void stage14s_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sWait *w = OBJECT_OWN(Stage14sWait, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->sprite_attr = 0x10;
        o->frame = stage14s_shard_frame(o->start_arg);
        o->vx = stage14s_shard_vx(o->start_arg);
        o->vy = stage14s_shard_vy(o->start_arg);
        break;
    case 1:                             /* @routine 16CC:54B */
        piece_spark(slot);
        o->vy = (int16_t)(o->vy + 0x18);
        object_apply_velocity(slot);
        if (object_px_y_in_screen(o) < 0xBC)
            break;
        /* B: the piece started at the last drop's place (see kind $2B's drop): its Y screen byte and fraction are run-time and stay */
        object_set_px_y_in_screen(o, 0xBC);
        w->wait = 0x40;
        o->state++;
        break;
    default:                            /* @routine 16CC:577 */
        piece_spark(slot);
        if (--w->wait == 0)
            object_clear(slot);
        break;
    }
}
