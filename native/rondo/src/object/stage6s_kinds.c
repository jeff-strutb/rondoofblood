/*
 * stage6s_kinds.c: stage 6's secret route's smaller kinds (the record's sectors 0B4A to 0B4D), written from the overlay's bytes on
 * the disc. Slot $10 holds the boss (kind $24).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage6s_tables.h"
#include "math/math.h"
#include "object/item_views.h"
#include "object/stage6s.h"
#include "object/terrain_grid.h"
#include "player/player.h"
#include "system/channels.h"
#include "system/progress.h"
#include "system/tile_script.h"
#include "video/video.h"

#define BOSS 0x10u
#define KIND_BOSS 0x24
#define KIND_THROWN 0x9A                /* the thrown item (the dispatch's entry $1A) */
#define FULL_HEALTH 0x5C
#define STATE_FALL 5u                  /* kind $23: from this state on it is pushed away and falls back */
#define STATE_WAKE 3u                   /* kind $31: from this state on it wakes the slot its start argument names */

static void add_vy(Object *o, int16_t add)
{
    o->vy = (int16_t)(uint16_t)((uint16_t)o->vy + (uint16_t)add);
}

/* ---- what the boss and others send ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t index;                      /* its frame less $12 */
    uint8_t unused;
    int16_t vx;                         /* its speeds after its first step (the original kept them high byte first) */
    int16_t vy;
} Stage6sScatterOwn;
OBJECT_OWN_FITS(Stage6sScatterOwn);

/* @routine 0B4A:39F: up to 24 scatter pieces (kind $28) at its place from slot $20, each with its table entry. */
void stage6s_send_scatter(unsigned slot)
{
    for (unsigned n = 0; n < 0x18u; n++) {
        int to = object_find_free(0x20u, 0x40u);
        Stage6sScatter s;
        Object *p;
        Stage6sScatterOwn *own;

        if (to < 0)
            return;
        object_start_at_place(0x28, slot, (unsigned)to);
        s = stage6s_scatter(n);
        p = &g.objects[to];
        own = OBJECT_OWN(Stage6sScatterOwn, p);
        own->index = s.index;
        p->vx = s.step_vx;              /* find_free emptied the slot: the speeds' fractions were 0 */
        p->vy = s.step_vy;
        own->vx = s.vx;
        own->vy = s.vy;
    }
}

/* @routine 0B4D:BBB: on every fourth count, sound $19 and a thrown item (kind $9A, number 1, a row of its facing plus 0 to 7) at Y $BE
   from slot $30.
   @routine 0B4C:5BB MaybeSound19AndSpawnPiece */
void stage6s_debris_spurt(unsigned slot, uint8_t count)
{
    Object *p;
    int to;

    if ((count & 0x03u) != 0)
        return;
    sound_play(0x19);
    to = object_find_free(0x30u, 0x40u);
    if (to < 0)
        return;
    object_start_at_place(KIND_THROWN, slot, (unsigned)to);
    p = &g.objects[to];
    /* the screen of its Y and its fraction are the slot it starts at's (copied by start_at_place): only the pixel's low byte is set */
    object_set_px_y_in_screen(p, 0xBEu);
    THROWN_NUMBER(p) = 1;
    THROWN_ROW(p) = (uint8_t)((next_random(&g.random) & 0x07u) + g.objects[slot].facing_left);
}

/* @routine 0B4A:4A8 LoadRecordFlingThenFall: kind $28. Its record, its first step, its speeds and frame; then it falls (no limit). */
void stage6s_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6sScatterOwn *own = OBJECT_OWN(Stage6sScatterOwn, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        object_apply_velocity(slot);
        o->vx = own->vx;
        o->vy = own->vy;
        o->frame = (uint8_t)(own->index + 0x12u);
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/* ---- kind $29: the rising column ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t rises;
    int8_t wait;                        /* frames to its next rise, counted down: below 0 once the count has run out */
} Stage6sColumn;
OBJECT_OWN_FITS(Stage6sColumn);

/*
 * @routine 0B4A:4DC JumpByStateTable0B4A4DC
 * @routine 0B4A:4F4 LoadRecordFacingLeftRising
 * @routine 0B4A:507 SoundBAAtScreen2
 * @routine 0B4A:517 PulseWaterLevelAndScatter
 * WHAT IT DOES: Kind $29. Its record (facing left, frame $15, a Y speed of -16). At screen 2, sound $BA. Then, the player held in his
 * starting pose with his pad empty, the level shakes and it spurts debris; every $11 frames sound $19 and it rises a step; after the
 * fourth, tile script 1 is drawn, the shake stops, its event is recorded and it is cleared.
 */
void stage6s_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6sColumn *c = OBJECT_OWN(Stage6sColumn, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->facing_left = 1;
        o->frame = 0x15;
        o->vy = (int16_t)0xF000;        /* the stream emptied the slot, and nothing else writes this kind's Y speed: the fraction is 0 */
        break;
    case 1:
        if (g.x_hi_screen[0] != 2)
            break;
        sound_play(0xBA);
        o->state++;
        break;
    case 2:
        g.start_pose = 2;
        player_force_pad(3, 0);
        stage6s_debris_spurt(slot, (uint8_t)c->wait);
        if (--c->wait >= 0) {
            g.level_y_word = stage6s_shake(g.wave_counter & 0x03u);
            break;
        }
        c->wait = 0x10;
        sound_play(0x19);
        object_apply_velocity_y(slot);
        if (++c->rises < 4) {
            g.level_y_word = stage6s_shake(g.wave_counter & 0x03u);
            break;
        }
        draw_tile_script(o, 1, 0);
        g.level_y_word = 0;
        (void)record_object_event(slot);
        object_clear(slot);
        break;
    default: stage6s_past_the_table("stage6s_kind_29", (unsigned)o->state, 3); break;
    }
}

/* ---- kind $2A: the cracked wall that holds the meat ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t cracks;
    uint8_t pieces_left;                /* (a thrown piece's) */
} Stage6sWall;
OBJECT_OWN_FITS(Stage6sWall);

/* @routine 0B4A:608: eight wall pieces (thrown items, kind $9A) out to both sides, from its hitbox's height. */
static void wall_pieces(unsigned slot)
{
    Object *o = &g.objects[slot];

    /* its Y pixel's low byte moves by the hitbox offset alone (no carry into the screen); the screen is the stream's: live */
    object_add_px_y_in_screen(o, o->hitbox_dy);
    for (unsigned left = 8; left != 0; left--) {
        int to = object_find_free(0x30u, 0x40u);
        Object *p;

        if (to < 0)
            break;
        object_start_at_place(KIND_THROWN, slot, (unsigned)to);
        p = &g.objects[to];
        p->vx = stage6s_wall_piece_vx(left & 1u);       /* find_free emptied the slot: the fraction was 0 */
        object_apply_velocity_x((unsigned)to);
        THROWN_NUMBER(p) = 1;
        THROWN_ROW(p) = (uint8_t)(left - 1u);
    }
    object_add_px_y_in_screen(o, -(int)o->hitbox_dy);
}

/*
 * @routine 0B4A:573 JumpByStateTable0B4A573
 * @routine 0B4A:58B LoadRecordThenDrawTileScript2
 * @routine 0B4A:650 ClearWhenHurtThenWait
 * WHAT IT DOES: Kind $2A. Gone once the boss is beaten. Its record, a hitbox $18 up, tile script 2. Off the first screen it keeps
 * redrawing its tile script; struck by a hit of 5 exactly it cracks (tile script, sound $19, pieces); the third crack frees what it
 * held. Then a touch (a hit of 1 to 4) gives the player full health and it goes, or, with his health full, it becomes kind $9F.
 */
void stage6s_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6sWall *w = OBJECT_OWN(Stage6sWall, o);

    switch (o->state) {
    case 0:
        if (g.boss_beaten & 0x01u) {
            object_clear(slot);
            break;
        }
        (void)object_load_record(slot);
        o->hitbox_dy = -0x18;
        draw_tile_script(o, 2, 0);
        break;
    case 1:
        if (object_x_screen(o) != 0) {
            draw_tile_script(o, (uint8_t)(2u + w->cracks), 0);
            break;
        }
        if (o->hit_taken != 5)
            break;
        o->invuln_timer = 0x18;
        draw_tile_script(o, (uint8_t)(2u + w->cracks + 1u), 0);
        sound_play(0x19);
        wall_pieces(slot);
        if (++w->cracks < 3) {
            o->hitbox_dy = stage6s_wall_dy(w->cracks);
            o->frame = stage6s_wall_frame(w->cracks);
            break;
        }
        g.boss_beaten = 1;
        o->hitbox_dy = 0;
        o->hitbox_half_w = 0x10;
        o->hitbox_half_h = 0x10;
        o->frame = 0x17;
        o->state++;
        break;
    case 2:
        if (o->hit_taken == 0 || o->hit_taken >= 5)
            break;
        if (g.player_health != FULL_HEALTH) {
            g.player_health = FULL_HEALTH;
            object_clear(slot);
            break;
        }
        sound_play(0x0B);
        o->kind = 0x9F;
        w->cracks = 3;
        o->state = 0;
        break;
    default: stage6s_past_the_table("stage6s_kind_2a", (unsigned)o->state, 3); break;
    }
}

/* @routine 0B4A:679 BlinkThenWakeOther0B4A: kind $31. Its record at frame 0 with a count of 4; woken (state 2) it blinks four frames,
   then puts the slot its start argument names into state 2 and goes. */
void stage6s_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t *count = &OBJECT_OWN(Stage6sWall, o)->cracks;

    if (o->state >= STATE_WAKE) {               /* the reference's last arm takes every state from 3 on */
        if (o->start_arg == 0)
            return;
        g.objects[o->start_arg].state = 2;
        object_clear(slot);
        return;
    }
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->frame = 0;
        *count = 4;
        break;
    case 1:
        break;
    case 2:
        o->frame = (*count & 0x01u) ? 0x00 : 0x05;
        if (--*count == 0)
            o->state++;
        break;
    }
}

/* ---- kind $23: the gate the boss bursts ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t place;                      /* the map row's place byte its burnt floor clears at */
    uint8_t pushed;                     /* 1 once the boss has pushed it */
} Stage6sGate;
OBJECT_OWN_FITS(Stage6sGate);

/* @routine 0B4A:752: four map entries, $10 apart, cleared from its place byte on. */
static void burn_floor(const Object *o, Stage6sGate *gate)
{
    npce_map_entry blank = map_entry(0, 0);

    terrain_anchor_world(terrain_world_x(object_px_x_signed(o)), terrain_world_y(object_px_y_signed(o)));
    for (unsigned n = 0; n < 4; n++) {
        MapPlace at = stage6s_floor_place(gate->place);

        map_put(at.column, at.row, blank);
        terrain_cell(at, stage6s_floor_blank_kind());
        gate->place = (uint8_t)(gate->place + 0x10u);
    }
    terrain_anchor_clear();
}

/*
 * @routine 0B4A:6B6 BossPhasesHurtFallAndTileWrites
 * WHAT IT DOES: Kind $23. Its record. A hit of 1 to 4 records its event and opens it; a hard hit from the player's left side opens
 * it too, but from his right it is pushed away (X speed 4, slowing) and back. Open, it plays its list, list channel 5 clears, a wait;
 * then it sinks a pixel every 8 frames for $40 frames, burning four map entries away each time, and goes.
 */
void stage6s_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6sGate *gate = OBJECT_OWN(Stage6sGate, o);

    if (o->state >= STATE_FALL) {               /* the reference's last arm takes every state from 5 on (enemies_l8_st17.c:1026) */
        object_apply_velocity(slot);
        o->vx = (int16_t)(uint16_t)((uint16_t)o->vx - 0x0034u);
        if (--gate->wait == 0)
            o->state = 2;
        return;
    }
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        if (o->hit_taken == 0)
            break;
        if (o->hit_taken < 5) {
            (void)record_object_event(slot);
            o->state++;
            break;
        }
        if (object_left_of_player(slot)) {
            o->state++;
            break;
        }
        o->vx = 0x0400;                 /* state 1 runs once (state 5 goes on to 2 to 4) and no write of its X speed came before: the fraction was 0 */
        gate->wait = 0x10;
        (void)record_object_event(slot);
        gate->pushed++;
        o->state = 5;
        break;
    case 2:
        if (object_play_list(slot, stage6s_list(S6_LIST_GATE_OPEN)) != FRAME_LIST_ENDED)
            break;
        o->state++;
        gate->wait = 0x10;
        list_channel_start(5, LIST_KIND_COPIES, 0);
        break;
    case 3:
        if (--gate->wait != 0)
            break;
        o->state++;
        gate->wait = 0x40;
        o->frame = 0x0F;
        break;
    case 4:
        if (--gate->wait == 0) {
            object_clear(slot);
            break;
        }
        if ((gate->wait & 0x07u) != 0)
            break;
        object_set_px_y_in_screen(o, (uint8_t)(object_px_y_in_screen(o) + 1u));      /* the low byte alone: live screen */
        gate->place = (uint8_t)((gate->wait >> 3) + 0xC8u);
        burn_floor(o, gate);
        break;
    }
}

/*
 * @routine 0B4A:79D LoadRecordThenWatchThenDropTwice
 * WHAT IT DOES: Kind $2B. Its record; it waits until a boss (kind $24, in slots $10 to $2E) stands at frame $11 at X $B8 or more on
 * the first screen while the player is at X $C0 or more; then it falls ($20 a frame) to Y $BC, bounces up (sound $2C) and falls off.
 */
void stage6s_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        for (unsigned t = 0x10u; t < 0x2Fu; t++) {
            const Object *b = &g.objects[t];

            if (b->kind != KIND_BOSS)
                continue;
            if (b->frame == 0x11 && object_px_x_in_screen(b) >= 0xB8 && object_x_screen(b) == 0
                && object_px_x_in_screen(&g.objects[0]) >= 0xC0)
                o->state++;
            break;
        }
        break;
    case 2:
        add_vy(o, 0x0020);
        object_apply_velocity(slot);
        if (object_px_y_in_screen(o) < 0xBC)
            break;
        o->vy = (int16_t)0xFE00;
        sound_play(0x2C);
        o->state++;
        break;
    case 3:
        add_vy(o, 0x0020);
        object_apply_velocity(slot);
        if (object_y_screen(o) != 0)
            o->state++;
        break;
    default:
        break;                                  /* state 4 and on: the reference returns at once (enemies_l8_st17.c:777) */
    }
}

/* @routine 0B4C:70C FlyFromSlot10_0B4C: kind $25. Its record; then its list, at the boss's place moved on by a step of its facing
   and 8 down, its half size by its frame. */
void stage6s_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    (void)object_play_list(slot, stage6s_list(S6_LIST_FLAME));
    object_copy_place(BOSS, slot);
    /* the original writes the whole parts alone. Slot $51 holds in this overlay only this flame, kind $2D after the boss's death (the slot
       emptied first) and the released marker $9B (an emptied slot, Y speed $FF00, no X speed): the stream puts nothing there, the
       free-slot searches stop below it but the release's ($50 to $53), and the flame's record (hit status 0) never turns it into
       debris. No occupant ever has a speed fraction, so the fractions are 0 and the speeds are written whole. */
    o->vx = stage6s_flame_vx(o->facing_left);      /* a whole-pixel speed (table values have no fraction) */
    o->vy = 0x0800;
    object_apply_velocity(slot);
    o->hitbox_half_w = stage6s_flame_half_w((uint8_t)(o->frame - 1u));
    o->hitbox_half_h = stage6s_flame_half_h((uint8_t)(o->frame - 1u));
}

/* @routine 0B4C:7B1 FollowObject10HitBoxByFrame: kind $26. Counts its frames; its record; then while the boss shows its hitbox
   (its own place 5) it stands at the boss's place with a hitbox by the boss's frame and the boss's facing, else none; cleared once
   slot $10 is no longer the boss. */
void stage6s_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *boss = &g.objects[BOSS];
    Stage6sHitbox box;

    OBJECT_OWN(Stage6sColumn, o)->rises++;
    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (stage6s_boss_shows_hitbox() == 0) {
        o->hitbox_half_w = 0;
        o->hitbox_half_h = 0;
        return;
    }
    object_copy_place(BOSS, slot);
    box = stage6s_follower_hitbox((uint8_t)(boss->frame - 1u));
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    o->facing_left = boss->facing_left;
    if (boss->kind != KIND_BOSS)
        object_clear(slot);
}

/* @routine 0B4C:755 LoadRecordLeapByNumberThenFall: kind $27. Its record, a first step of its facing and 32 up, then the speeds its
   number gives (turned for facing left); then it falls (no limit). */
void stage6s_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        Stage6sSpeed s;

        (void)object_load_record(slot);
        o->vx = stage6s_leap_vx(o->facing_left);        /* a fresh slot: the fractions are 0 (the speeds are replaced below) */
        o->vy = (int16_t)0xE000;
        object_apply_velocity(slot);
        s = stage6s_leap_speed(OBJECT_OWN(Stage6sLeaper, o)->number);
        o->vx = s.vx;
        o->vy = s.vy;
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/* @routine 0B4C:7FF LoadFrame4OrFall0B4C: kind $2D. Its record at frame 4; then it falls (no limit) and moves down. */
void stage6s_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = 4;
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity_y(slot);
}

/* @routine 0B4D:013 JumpByStateTable0B4D013: kind $2E. Its record; at the boss's frame $39 a count of $2E; then it stands 128 above
   the boss, blinking, the level shaking, until its count runs out.
   @routine 0B4D:02B StartOnSlot16Frame0B4D
   @routine 0B4D:03B WaterByLeader0B4D */
void stage6s_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t *count = &OBJECT_OWN(Stage6sWall, o)->cracks;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        if (g.objects[BOSS].frame != 0x39)
            break;
        *count = 0x2E;
        o->state++;
        break;
    case 2:
        object_copy_place(BOSS, slot);
        object_set_px_y(o, (uint16_t)(object_px_y(o) - 0x80u));
        o->facing_left = g.objects[BOSS].facing_left;
        o->frame = stage6s_column_frame(*count & 0x01u);
        g.level_y_word = stage6s_column_shake(*count & 0x03u);
        if (--*count != 0)
            break;
        g.level_y_word = 0;
        object_clear(slot);
        break;
    default: stage6s_past_the_table("stage6s_kind_2e", (unsigned)o->state, 3); break;
    }
}

/* @routine 0B4D:08F JumpByStateTable0B4D08F: kind $2C. Its record; once the boss is in state $0F its event is recorded and it waits
   by its start argument; then at frame 5 it draws tile script 6 plus its start argument and falls through its list.
   @routine 0B4D:0CD CountThenDraw0B4D
   @routine 0B4D:0A9 RecordEventWhenSlot10InState0F
   @routine 0B4D:0E5 ListFallMove0B4D */
void stage6s_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t *wait = &OBJECT_OWN(Stage6sWall, o)->cracks;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        if (g.objects[BOSS].state != 0x0F)
            break;
        (void)record_object_event(slot);
        *wait = stage6s_block_wait(o->start_arg);
        o->state++;
        break;
    case 2:
        if (--*wait != 0)
            break;
        o->frame = 5;
        draw_tile_script(o, (uint8_t)(o->start_arg + 6u), 0);
        o->state++;
        break;
    case 3:
        (void)object_play_list(slot, stage6s_list(S6_LIST_FALLING_BLOCK));
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        break;
    default: stage6s_past_the_table("stage6s_kind_2c", (unsigned)o->state, 4); break;
    }
}

/* ---- kind $30: the boss's remains ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t dissolve;
} Stage6sRemains;
OBJECT_OWN_FITS(Stage6sRemains);

/* @routine 0B4D:164 (and 0B4D:173, 0B4D:19E, 0B4D:1BD): of each of its seven patterns' 64 words, every fourth from the row the step's
   high bits name loses the bit its low bits name. */
static void dissolve(uint8_t step)
{
    unsigned row = step >> 4;
    uint16_t mask = (uint16_t)~(1u << (step & 0x0Fu));

    for (unsigned pattern = 0; pattern < STAGE6S_DISSOLVE_PATTERNS; pattern++) {
        for (unsigned n = 0; n < STAGE6S_DISSOLVE_WORDS; n++) {
            TileWord at;
            uint16_t word;

            if ((n & 3u) != row)
                continue;
            at = stage6s_dissolve_word(pattern, n);
            word = (uint16_t)(tile_word(at.tile, at.word) & mask);
            tile_words_put(at.tile, at.word, &word, 1);
        }
    }
}

/* @routine 0B4D:0FF JumpByStateTable0B4D0FF: kind $30. Its record at frame $4D with a wait of $C0; every other frame it dissolves a
   step; at the wait's end the pickup (kind $21) starts in slot $11 and it goes.
   @routine 0B4D:115 LoadFrame4DWait0B4D_115
   @routine 0B4D:13F CountThenStart21_0B4D */
void stage6s_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6sRemains *r = OBJECT_OWN(Stage6sRemains, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->frame = 0x4D;
        r->wait = 0xC0;
        break;
    case 1:
        if (--r->wait == 0) {
            object_start_at_place(0x21, slot, 0x11);
            object_clear(slot);
            break;
        }
        if ((r->wait & 0x01u) != 0)
            break;
        r->dissolve = (uint8_t)((r->dissolve + 0x13u) & 0x3Fu);
        dissolve(r->dissolve);
        break;
    default: stage6s_past_the_table("stage6s_kind_30", (unsigned)o->state, 2); break;
    }
}
