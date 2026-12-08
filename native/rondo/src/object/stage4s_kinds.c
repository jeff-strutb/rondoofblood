/*
 * stage4s_kinds.c: stage 4's secret route's smaller kinds (the record's sectors 088A to 088C), written from the overlay's bytes on
 * the disc: the rider of the player's place ($21), the boss's trigger ($22), its aimed shot ($23), the dropper of tile scripts and
 * fallers ($24, $25), the waker that brings the boss ($27) and its shards ($28), the boss's echoes ($26) and hitbox follower ($29),
 * the bobbers ($2B), the thrown pieces ($2C) and the script starter ($2F).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage4s_tables.h"
#include "math/math.h"
#include "object/stage4s.h"
#include "system/channels.h"
#include "system/stage.h"
#include "system/tile_script.h"

#define BOSS 0x10u                      /* the slot the boss (kind $20) is in */
#define KIND_BOSS 0x20
#define FREE_FIRST_SLOT 0x30u
#define FREE_END_SLOT 0x40u
#define LIST_CHANNEL_BOSS 4             /* the list channel and kind kind $27 starts the boss's list on, and the list it starts */
#define LIST_KIND_BOSS LIST_KIND_ONCE
#define LIST_BOSS_START 0x83
#define SCRIPT_SLOT_STAGE_FIVE 5        /* the script slot, kind and script kind $2F starts */
#define SCRIPT_KIND_ONE 1
#define SCRIPT_STAGE_FIVE 0x92

/* The scroll's Y put on screen `screen`: the original writes the scroll's Y high byte of entry 0 alone (088C:43C writes it with a
   store of 1), so the pixel within the screen and the fraction stay. */
static void scroll_y_screen_set(uint8_t screen)
{
    g.scroll_y[0] = scroll_with_screen(g.scroll_y[0], screen);
}

/*
 * @routine 088C:3FB RiderOfSlot0_088C
 * WHAT IT DOES: Kind $21. In state 0 loads its record at the frame its start argument names. With start argument 4 it keeps to the
 * player's place, at frame 4 while he stands between X $70 and $8F (else 0), and is cleared once his attack has marked a hit (the
 * flags exactly 1). Any of them is cleared once the section entry is not 0.
 */
void stage4s_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[0];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = o->start_arg;
    }
    if (o->start_arg == 4) {
        if (g.hit_attack_flags == 1) {
            object_clear(slot);
            return;
        }
        object_set_px_y_in_screen(o, object_px_y_in_screen(player));
        object_set_px_x_in_screen(o, object_px_x_in_screen(player));
        o->frame = (object_px_x_in_screen(o) < 0x90 && object_px_x_in_screen(o) >= 0x70) ? 4u : 0u;
    }
    if (g.section_entry != 0)
        object_clear(slot);
}

/*
 * @routine 088C:43C StartThenWaitForField83
 * WHAT IT DOES: Kind $22. In state 0 loads its record at frame 2 in sprite set 6. In state 1, once the section entry is not 0: the
 * scroll moves to screen 1 down, and it stands at X $80, Y $58 at frame $46 in sprite set 7, and goes on.
 */
void stage4s_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = 2;
        o->sprite_set = 6;
        return;                         /* the original's state test that follows reads A, 6 here: nothing more this frame */
    }
    if (o->state != 1 || g.section_entry == 0)
        return;
    scroll_y_screen_set(1);
    o->frame = 0x46;
    o->sprite_set = 7;
    object_set_px_x_in_screen(o, 0x80);
    object_set_px_y_in_screen(o, 0x58);
    o->state++;
}

/*
 * @routine 088B:665 MoveOrAimShot088B
 * WHAT IT DOES: Kind $23. In state 0 loads its record, aims at the player at a speed of 6 with the frame of its angle's eighth, and
 * plays sound $2E. Then it moves.
 */
void stage4s_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[0];
    uint8_t angle;

    if (o->state != 0) {
        object_apply_velocity(slot);
        return;
    }
    (void)object_load_record(slot);
    angle = angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
    o->frame = (uint8_t)((angle >> 3) + 1u);
    object_set_velocity_from_angle(o, angle, 0x0600);
    sound_play(0x2E);
}

/*
 * @routine 088A:304 JumpByStateTable088A304
 * @routine 088A:31C LoadThenSpeedF0
 * @routine 088A:325 NextStateOnScrollY
 * @routine 088A:32E DrawStepCountThenClear
 * WHAT IT DOES: Kind $24. Its record and an X speed of -16. Once the scroll is below the first screen, every 32 frames: the tile
 * script its start argument names (group 0) is drawn, a kind $25 is dropped at its place, it moves on, and its start argument counts
 * up; after the fourth it is cleared.
 */
void stage4s_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->vx = (int16_t)0xF000;        /* whole: a stage row's slot, emptied; nothing wrote its X speed before, the fraction is 0 */
        break;
    case 1:
        if (scroll_screen(g.scroll_y[0]) != 0)
            o->state++;
        break;
    case 2:
        if ((g.wave_counter & 0x1Fu) != 0)
            break;
        draw_tile_script(o, o->start_arg, 0);
        to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
        if (to >= 0)
            object_start_at_place(0x25, slot, (unsigned)to);
        object_apply_velocity(slot);
        if (++o->start_arg >= 4)
            object_clear(slot);
        break;
    /* The original's table has 3 entries (0 to 2), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4s_kind_24: state %u is past its table of 3 entries\n", (unsigned)(o->state));
        exit(1);
    }
}

/* @routine 088A:359 StartThenFallAlongList: kind $25. Its record; then its list plays and it falls (no limit) and moves. */
void stage4s_kind_25(unsigned slot)
{
    if (g.objects[slot].state == 0) {
        (void)object_load_record(slot);
        return;
    }
    (void)object_play_list(slot, stage4s_faller_list());
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/* ---- kind $27: the waker, and its shards (kind $28) ---- */

#define SHARD_SOURCE 0x3Eu              /* the slot whose place the shards start at, and which is then cleared */
#define SHARD_FIRST 0x16u
#define SHARD_END 0x19u
#define KIND_SHARD 0x28
#define SHARD_FRAME 0x47

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t warned;                     /* 1 once its wait ran out and sound $99 played */
} Stage4sWaker;
OBJECT_OWN_FITS(Stage4sWaker);

typedef OBJECT_OWN_VIEW {
    uint8_t n;                          /* its number (0 to 2) */
    uint8_t wait;
} Stage4sShard;
OBJECT_OWN_FITS(Stage4sShard);

/* @routine 088A:4B9: three shards (kind $28, sprite set 7, numbered 0 to 2 at frames $47 on) in slots $16 to $18 at slot $3E's place,
   and slot $3E cleared. */
static void send_shards(void)
{
    for (unsigned to = SHARD_FIRST, n = 0; to < SHARD_END; to++, n++) {
        Object *s = &g.objects[to];

        object_clear(to);
        object_start_at_place(KIND_SHARD, SHARD_SOURCE, to);
        s->sprite_set = 7;
        OBJECT_OWN(Stage4sShard, s)->n = (uint8_t)n;
        s->frame = (uint8_t)(n + SHARD_FRAME);
    }
    object_clear(SHARD_SOURCE);
}

/*
 * @routine 088A:37F JumpByStateTable088A37F
 * @routine 088A:39B FrameBySideThenTimerOnScroll
 * @routine 088A:400 StepListACB2ThenNextOnScreen
 * @routine 088A:41E StartListSoundThenSpawn20
 * @routine 088A:3B8 IntroList088A
 * WHAT IT DOES: Kind $27. Its record; frame 0 (or $25 left of X $C0) until the scroll is below the first screen, then a wait of $C0
 * (every other frame) after which sound $99. Its list plays (another once the boss is beaten); at its end the stage's music plays
 * again, the boss counts as beaten, the shards go out and it rises; above the screen it starts the boss (kind $20 into slot $10, list
 * channel 4 playing list $83) and is cleared.
 */
void stage4s_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage4sWaker *w = OBJECT_OWN(Stage4sWaker, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        o->frame = 0;
        if (object_px_x_in_screen(o) < 0xC0)
            o->frame = 0x25;
        if (scroll_screen(g.scroll_y[0]) == 0)
            break;
        w->wait = 0xC0;
        o->state++;
        break;
    case 2:
        if (((g.wave_counter & 0x01u) | w->warned) == 0 && --w->wait == 0) {
            w->warned = 1;
            sound_play(0x99);
        }
        if (object_play_list(slot, stage4s_waker_list(g.boss_beaten != 0)) != FRAME_LIST_ENDED)
            break;
        g.stage_flags &= (uint8_t)~0x18u;
        music_track_again();
        g.boss_beaten = 1;
        send_shards();
        o->vy = (int16_t)0xFC00;        /* whole: the waker's Y speed was never written before, the fraction is 0 */
        o->state++;
        break;
    case 3:
        (void)object_play_list(slot, stage4s_waker_fall_list());
        object_apply_velocity_y(slot);
        if (object_y_screen(o) != 0 && object_px_y_in_screen(o) < 0xC0)
            o->state++;
        break;
    case 4:
        list_channel_start(LIST_CHANNEL_BOSS, LIST_KIND_BOSS, LIST_BOSS_START);
        object_start_at_place(KIND_BOSS, slot, BOSS);
        object_clear(slot);
        break;
    /* The original's table has 5 entries (0 to 4), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4s_kind_27: state %u is past its table of 5 entries\n", (unsigned)(o->state));
        exit(1);
    }
}

/*
 * @routine 088A:4E4 JumpByStateTable088A4E4
 * @routine 088A:4FC LoadThenSpeedFromTable
 * @routine 088A:52D CountThenNextStateF3510
 * @routine 088A:53B FallAndBlinkThenClear
 * WHAT IT DOES: Kind $28. Its record, its number's X speed, wait and frame; after the wait, $30 frames of falling (gaining 8 a frame)
 * and moving, shown every other frame, then cleared.
 */
void stage4s_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage4sShard *s = OBJECT_OWN(Stage4sShard, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->vx = stage4s_shard_vx(s->n);
        s->wait = stage4s_shard_wait(s->n);
        o->frame = (uint8_t)(s->n + SHARD_FRAME);
        break;
    case 1:
        if (--s->wait != 0)
            break;
        s->wait = 0x30;
        o->state++;
        break;
    case 2:
        o->vy = (int16_t)(uint16_t)((uint16_t)o->vy + 0x0008u);
        object_apply_velocity(slot);
        o->frame = 0;
        if (g.wave_counter & 0x01u)
            o->frame = (uint8_t)(s->n + SHARD_FRAME);
        if (--s->wait == 0)
            object_clear(slot);
        break;
    /* The original's table has 3 entries (0 to 2), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4s_kind_28: state %u is past its table of 3 entries\n", (unsigned)(o->state));
        exit(1);
    }
}

/* ---- kind $26: the boss's echoes ---- */

/*
 * @routine 088B:68F LoadThenByWorkOverOrigin088B
 * @routine 088B:6C5 ClearFrame
 * @routine 088B:6C9 PlaceFromTableCopySlot10
 * @routine 088B:705 PlaceFromTableThenStepList
 * WHAT IT DOES: Kind $26. Its record and its number (its slot less $12). Then, kept on the first screen: while the boss is off it,
 * frame 0; else by its mode (the boss sets it): hidden, standing where the boss was some frames ago in the boss's sprite set, frame
 * and facing (attribute $10), or standing further back in sprite set 7 playing its own list.
 */
void stage4s_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage4sEcho *e = OBJECT_OWN(Stage4sEcho, o);
    const Object *boss = &g.objects[BOSS];
    uint8_t lag;

    if (o->state == 0) {
        (void)object_load_record(slot);
        e->n = (uint8_t)(slot - STAGE4S_ECHO_FIRST);
        return;
    }
    object_set_x_screen(o, 0);                          /* the original sets x_hi and y_hi to 0: the place within each screen and the fractions stay */
    object_set_y_screen(o, 0);                          /* the Y screen to 0 */
    if ((object_x_screen(boss) | object_y_screen(boss)) != 0) {
        o->frame = 0;
        return;
    }
    switch (e->mode) {
    case STAGE4S_ECHO_HIDDEN:
        o->frame = 0;
        break;
    case STAGE4S_ECHO_COPY:
        lag = stage4s_echo_lag(e->n);
        object_set_px_x(o, g.trail_x_history[lag]);     /* the whole pixel: both screens were just made 0 above; the fractions stay */
        object_set_px_y(o, g.trail_y_history[lag]);
        o->sprite_set = boss->sprite_set;
        o->frame = boss->frame;
        o->facing_left = boss->facing_left;
        o->sprite_attr = 0x10;
        break;
    case STAGE4S_ECHO_SHADOW:
        lag = stage4s_echo_lag_shadow(e->n);
        object_set_px_x(o, g.trail_x_history[lag]);     /* the whole pixel: both screens were just made 0 above; the fractions stay */
        object_set_px_y(o, g.trail_y_history[lag]);
        o->sprite_set = 7;
        o->facing_left = boss->facing_left;
        (void)object_play_list(slot, stage4s_echo_list(e->n));
        break;
    /* The original's table by this value (088B:6BF) has 3 entries (0 to 2), each named by a case above; a mode past them indexes code
     * bytes there, so the original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4s_kind_26: echo mode %u is past its table of 3 entries\n", (unsigned)e->mode);
        exit(1);
    }
}

/*
 * @routine 088B:7AF FollowSlot10WithHitBox
 * WHAT IT DOES: Kind $29. Its record; then it stands at the boss's place with a hitbox by the boss's frame, the boss's facing and its
 * hit-testing (none where the hitbox has no size); cleared once slot $10 is no longer the boss.
 */
void stage4s_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *boss = &g.objects[BOSS];
    Stage4sHitbox box;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    /* The original copies the place, reads the hit box row of slot $10's frame, then clears this object when slot $10 is no longer
     * kind $20 (@routine 088B:7AF). Clearing empties the whole slot, so what the copy and the row set is lost; with the boss gone its
     * frame is 0 (the slot was cleared), which names a row past the follower's table. The clear is done first so no row is read then. */
    if (boss->kind != KIND_BOSS) {
        object_clear(slot);
        return;
    }
    object_copy_place(BOSS, slot);
    box = stage4s_follower_hitbox((uint8_t)(boss->frame - 1u));
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    o->facing_left = boss->facing_left;
    o->hitbox_on = boss->hitbox_on;
    if ((o->hitbox_half_w | o->hitbox_half_h) == 0)
        o->hitbox_on = 0;
}

/* ---- kind $2B: the bobbers ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t n;                          /* its number, which its sender sets */
    uint8_t angle;
    uint8_t wait;
} Stage4sBobber;
OBJECT_OWN_FITS(Stage4sBobber);

/*
 * @routine 088B:7FF JumpByStateTable088B7FF
 * @routine 088C:035 CountDown088C_035
 * @routine 088C:017 LoadSpeedByWorkD088C
 * @routine 088C:043 BobThenClear088C
 * WHAT IT DOES: Kind $2B. Its record, its number's X speed (moved once along X) and wait; after the wait, $20 frames bobbing: a Y
 * speed of $20 times the cosine of its angle, which turns $20 a frame; then cleared.
 */
void stage4s_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage4sBobber *b = OBJECT_OWN(Stage4sBobber, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->vx = stage4s_bobber_vx(b->n);    /* whole: send_numbered started it in a slot object_find_free emptied (with none free the original's finder leaves slot $40 and the sender starts it there, as stage4s_boss.c's send_numbered does: 0047:3C8 FindFreeSlotFrom30) */
        b->wait = stage4s_bobber_wait(b->n);
        object_apply_velocity_x(slot);
        break;
    case 1:
        if (--b->wait != 0)
            break;
        b->wait = 0x20;
        o->state++;
        break;
    case 2:
        o->vy = scale_by_cosine(b->angle, 0x2000);
        object_apply_velocity_y(slot);
        b->angle = (uint8_t)(b->angle + 0x20u);
        if (--b->wait == 0)
            object_clear(slot);
        break;
    /* The original's table has 3 entries (0 to 2), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4s_kind_2b: state %u is past its table of 3 entries\n", (unsigned)(o->state));
        exit(1);
    }
}

typedef OBJECT_OWN_VIEW {
    uint8_t n;                          /* its number, which its sender sets */
} Stage4sThrown;
OBJECT_OWN_FITS(Stage4sThrown);

/* @routine 088C:070 LoadSpeedThenFall088C: kind $2C. Its record and the speeds its number gives; then its list plays and it falls
   (no limit) and moves. */
void stage4s_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        Stage4sSpeed speed;

        (void)object_load_record(slot);
        speed = stage4s_thrown_speed(OBJECT_OWN(Stage4sThrown, o)->n);
        o->vx = speed.vx;
        o->vy = speed.vy;
        return;
    }
    (void)object_play_list(slot, stage4s_thrown_list());
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/* @routine 088C:3E6 LoadScriptInStageFiveClear088C: kind $2F. Its record; script $92 in script slot 5 when the stage asked for is 5;
   then cleared. */
void stage4s_kind_2f(unsigned slot)
{
    (void)object_load_record(slot);
    if (stage_equal(g.stage_requested, STAGE_ID(2, true, false, false)))      /* stage 5 asked for */
        script_slot_start(SCRIPT_SLOT_STAGE_FIVE, SCRIPT_KIND_ONE, SCRIPT_STAGE_FIVE);
    object_clear(slot);
}
