/*
 * stage5s_boss.c: stage 5's secret route's boss, kind $21 in slot $10 (the record's StepWithHitTable, sectors 09EA and 09EB), written
 * from the overlay's bytes on the disc ($AD47 to $B4FE). It walks, spits and roars on the shore; worn down it drops into the water,
 * swims with its tail (kind $29); then it rises as a wave and sweeps the screen, and dead it sinks, throwing pieces, and leaves the
 * stage's pickup (kind $31 in slot $11).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "data/stage5s_tables.h"
#include "math/math.h"
#include "object/stage5s.h"
#include "object/stage5_level.h"
#include "system/channels.h"
#include "object/stage5_stop.h"

#define FREE_FIRST_SLOT 0x30u
#define FREE_END_SLOT 0x40u
#define PLAYER_PUSH_KEPT 0xF9u          /* player_push without bits 1 and 2 */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t move_wait;                  /* frames to its next move on the shore */
    uint8_t walk_dir;
    uint8_t frames;                     /* counts every frame */
    uint8_t marks_passed;               /* the health thresholds it has passed */
    uint16_t wave_angle;                /* the angle of its swim's bob and its wave's sweep, 8.8 (angle_of, set_angle) */
    uint8_t wave;                       /* the wave it sweeps (0 to 3) */
    uint8_t next_sound;                 /* the angle at which its wave next sounds $A3; 0 none */
} Stage5sBoss;
OBJECT_OWN_FITS(Stage5sBoss);

static Stage5sBoss *own(unsigned slot)
{
    return OBJECT_OWN(Stage5sBoss, &g.objects[slot]);
}

/* The angle is the whole part (the high byte) of the 8.8 wave_angle; setting it keeps the fraction. */
static uint8_t angle_of(const Stage5sBoss *b)
{
    return (uint8_t)(b->wave_angle >> 8);
}

static void set_angle(Stage5sBoss *b, uint8_t angle)
{
    b->wave_angle = (uint16_t)step_with_whole((int16_t)b->wave_angle, (int8_t)angle);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static FrameStep step_list(unsigned slot, Stage5sBossList list)
{
    return object_play_list(slot, stage5s_boss_list(list));
}

static void start_with_facing(uint8_t kind, unsigned slot, unsigned to)
{
    object_start_at_place(kind, slot, to);
    g.objects[to].facing_left = g.objects[slot].facing_left;
}

static void spawn_free(uint8_t kind, unsigned slot, bool facing)
{
    int to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);

    if (to < 0)
        return;
    if (facing)
        start_with_facing(kind, slot, (unsigned)to);
    else
        object_start_at_place(kind, slot, (unsigned)to);
}

static uint8_t back_of_screen_x(void)
{
    return (uint8_t)(0xC0u - scroll_px_in_screen(g.scroll_x[0]));
}

/* ---- on the shore ---- */

/* @routine 09EA:6CC WalkAndTurnAtEdges: it turns round on map page 3 from the low byte $30 on, and on any other page below the low byte $48. */
static void walk_bounds(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t map;
    bool back;

    object_apply_velocity_x(slot);
    /* WalkAndTurnAtEdges (enemies_stage09_temp.c:195-198): the sum's screen byte is 3: the low byte $30 or more; any other: the low byte under $48 (the test is on the byte within every page, not a threshold on the whole sum) */
    map = level_x_of(o);
    back = level_screen(map) == 3 ? level_in_screen(map) >= 0x30 : level_in_screen(map) < 0x48;
    if (!back)
        return;
    object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
}

/* @routine 09EA:6A2: its walk list, at a speed of 1/4 in its walk's direction. */
static void walk(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)step_list(slot, S5B_LIST_WALK);
    o->vx = (int16_t)0xFFC0;
    if (own(slot)->walk_dir != 0)
        object_negate_velocity_x(slot);
    walk_bounds(slot);
}

/* @routine 09EA:6F5: after its wait, a spit (state 3, sound $9E) or a roar (state 4, sound $9D) at random, and a new wait. */
static void next_move(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5sBoss *b = own(slot);
    unsigned pick;

    if (b->move_wait != 0) {
        b->move_wait--;
        return;
    }
    pick = next_random(&g.random) & 0x01u;
    o->state = stage5s_boss_move_state(pick);
    sound_play(stage5s_boss_move_sound(pick));
    restart_list(o);
    b->move_wait = stage5s_boss_move_wait(next_random(&g.random) & 0x03u);
}

/* @routine 09EA:792: at frames 8 and $0A, on the animation timers of its table, script $80 plus the index (kind 4) in slot 5.
   @routine 09EA:7D0 StartCueScript */
static void spit_scripts(unsigned slot)
{
    const Object *o = &g.objects[slot];
    unsigned first, end;

    if (o->frame == 0x08) {
        first = 0;
        end = 0x08;
    } else if (o->frame == 0x0A) {
        first = 0x08;
        end = 0x16;
    } else {
        return;
    }
    for (unsigned i = first; i < end; i++) {
        if (o->anim_timer == stage5s_boss_spit_timer(i)) {
            script_slot_start(5, 4, (uint8_t)(i + 0x80u));
            return;
        }
    }
}

static void at_least_3_frames_unhit(Object *o)
{
    if (o->invuln_timer < 3)
        o->invuln_timer = 3;
}

/* ---- in the water ---- */

/* @routine 09EB:16F InWindowRange: map page 3 or more with the low byte $C0 or more, or page 1 with the low byte under $C0. */
static bool swim_at_edge(const Object *o)
{
    /* InWindowRange (enemies_stage09_temp.c:893-905): the sum's screen byte 3 or more: the byte within it $C0 or more; 1: under $C0; else out */
    uint16_t map = level_x_of(o);
    uint8_t page = level_screen(map);

    if (page >= 3)
        return level_in_screen(map) >= 0xC0;
    return page == 1 && level_in_screen(map) < 0xC0;
}

/* @routine 09EB:14D: at an edge, the next swim step picked at random.
   @routine 09EB:14A MoveThenPick */
static void swim_edge_check(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (swim_at_edge(o))
        o->substate = stage5s_boss_swim_pick(next_random(&g.random) & 0x0Fu);
}

/* @routine 09EB:196, 09EB:1E8: a swim at a speed by the player's distance, at Y $48 or $58, its bob restarted; towards the player. */
static void swim_start(unsigned slot, uint8_t y)
{
    Object *o = &g.objects[slot];

    o->vx = stage5s_boss_swim_vx(object_player_distance_sum(slot) & 0x03u);
    /* its Y's screen is 0 from state 8 on and its bob (at most 53 pixels about $48 or $58) never leaves it: the whole pixel is y */
    object_set_px_y(o, y);
    set_angle(own(slot), 0);
    o->substate++;
    if (object_left_of_player(slot))
        object_negate_velocity_x(slot);
}

/* @routine 09EB:3C4: every 64 frames a kind $30 at its place from slot $30. */
static void every_64(unsigned slot)
{
    if ((own(slot)->frames & 0x3Fu) == 0)
        spawn_free(0x30, slot, false);
}

/* @routine 09EB:3D6: its wave sounds $A3 each quarter turn. */
static void wave_sound(unsigned slot)
{
    Stage5sBoss *b = own(slot);

    if (b->next_sound == 0 || angle_of(b) < b->next_sound)
        return;
    sound_play(0xA3);
    b->next_sound = (uint8_t)(b->next_sound + 0x40u);
}

/* @routine 09EA:51E: the level's Y shakes with the wave counter. */
static void shake(void)
{
    g.level_y_word = stage5s_shake(g.wave_counter & 0x03u);
}

/* @routine 09EB:4AB: at eight frame counts (of 32) a kind $9E from slot $30 with that count's speeds, sound $18, moved once. */
static void throw_on_counts(unsigned slot)
{
    uint8_t now = own(slot)->frames & 0x1Fu;

    for (unsigned n = 0; n < STAGE5S_BOSS_THROWS; n++) {
        Object *piece;
        int to;

        if (now != stage5s_boss_throw_count(n))
            continue;
        to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
        if (to < 0)
            return;
        object_start_at_place(0x9E, slot, (unsigned)to);
        sound_play(0x18);
        piece = &g.objects[to];
        piece->vx = stage5s_boss_throw_vx(n);       /* find_free emptied the slot: the fractions were 0 */
        piece->vy = stage5s_boss_throw_vy(n);
        object_apply_velocity((unsigned)to);
        return;
    }
}

/*
 * @routine 09EB:449 SoundA0AndSink09EB
 * @routine 09EB:465 RideWaterThrowing09EB
 * @routine 09EA:630 JumpByStateTableF
 * @routine 09EB:21A MaybeShootAhead
 */
static void run_state(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5sBoss *b = own(slot);
    FrameStep step;

    switch (o->state) {
    case 0:                             /* @routine 09EA:664: its record, the gauge, kind $22 in slot $11 and $27 in slot $12 */
        (void)object_load_record(slot);
        b->marks_passed = 0;
        b->move_wait = 0x60;
        g.stage_flags |= 0x04u;
        object_clear(0x11);
        object_start_at_place(0x22, slot, 0x11);
        object_clear(0x12);
        object_start_at_place(0x27, slot, 0x12);
        break;
    case 1:                             /* @routine 09EA:689: walks towards the player; near him, state 2 */
        next_move(slot);
        walk(slot);
        b->walk_dir = o->facing_left;
        if (object_distance_x(slot).distance < 0x40)
            o->state = 2;
        break;
    case 2:                             /* @routine 09EA:72C: walks away; far off, state 1 */
        walk(slot);
        b->walk_dir = (uint8_t)(o->facing_left ^ 1u);
        if (object_distance_x(slot).distance >= 0x80)
            o->state = 1;
        next_move(slot);
        break;
    case 3:                             /* @routine 09EA:746: the spit (sound $26 at step 3), a kind $24 every 8 frames at frame $0A */
        step = step_list(slot, S5B_LIST_SPIT);
        if (step == FRAME_LIST_ENDED) {
            o->state = 2;
            break;
        }
        if (step == FRAME_CHANGED && o->anim_step == 3)
            sound_play(0x26);
        spit_scripts(slot);
        if (o->frame == 0x0A && (b->frames & 0x07u) == 0)
            spawn_free(0x24, slot, true);
        break;
    case 4:                             /* @routine 09EA:7DC: the roar (sound $1A at step $1A) */
        step = step_list(slot, S5B_LIST_ROAR);
        if (step == FRAME_LIST_ENDED) {
            o->state = 2;
            break;
        }
        if (step == FRAME_CHANGED && o->anim_step == 0x1A)
            sound_play(0x1A);
        break;
    case 5:                             /* @routine 09EB:03B: hurt; its next move comes sooner */
        if (step_list(slot, S5B_LIST_HURT) != FRAME_LIST_ENDED)
            break;
        b->move_wait >>= 2;
        o->state = 2;
        at_least_3_frames_unhit(o);
        break;
    case 6:                             /* @routine 09EB:067: its helpers gone, the drops (kind $28) in slots $18 to $27, it goes above */
        object_clear(0x11);
        object_clear(0x12);
        for (unsigned t = 0x18u; t < 0x28u; t++) {
            object_clear(t);
            start_with_facing(0x28, slot, t);
        }
        restart_list(o);
        object_set_px_x(o, back_of_screen_x());        /* screen 0, pixel back_of_screen_x; its fraction stays */
        object_set_px_y(o, 0xFFC0);
        o->vy = 0;
        o->frame = 0;
        o->state++;
        break;
    case 7:                             /* @routine 09EB:0AE: waits for slot $26 to empty */
        if (g.objects[0x26].kind == 0)
            o->state++;
        break;
    case 8:                             /* @routine 09EB:0B7: drops in; in the water, sound $A1, its tail (kind $29) in slots $12 to $19 */
        (void)step_list(slot, S5B_LIST_DROP);
        object_apply_gravity_unlimited(slot);
        object_apply_velocity_y(slot);
        if (object_y_screen(o) != 0 || object_px_y_in_screen(o) < 0x40)
            break;
        sound_play(0xA1);
        (void)script_slot_start_sole(3, 0);
        for (unsigned t = 0x12u; t < 0x1Au; t++)
            object_start_at_place(0x29, slot, t);
        o->vx = 0x0140;
        restart_list(o);
        o->state++;
        break;
    case 9:                             /* @routine 09EB:108: swims */
        (void)step_list(slot, S5B_LIST_SWIM);
        o->facing_left = o->vx < 0 ? 0u : 1u;
        switch (o->substate) {
        case 0:
            object_apply_velocity_x(slot);
            swim_edge_check(slot);
            break;
        case 1:
            swim_start(slot, 0x48);
            break;
        case 2:                         /* @routine 09EB:1C7: bobs */
            o->vy = scale_by_cosine(angle_of(b), 0x0150);
            object_apply_velocity(slot);
            b->wave_angle = (uint16_t)(b->wave_angle + 0x0100u);
            swim_edge_check(slot);
            break;
        case 3:
            swim_start(slot, 0x58);
            break;
        case 4:                         /* @routine 09EB:211: every 32 frames, three times in four, a kind $2A */
            if ((b->frames & 0x1Fu) == 0 && (next_random(&g.random) & 0x03u) != 0)
                spawn_free(0x2A, slot, true);
            object_apply_velocity_x(slot);
            swim_edge_check(slot);
            break;
        default:
            stage5_stop("StepFacingAndJump", "substate", (unsigned)(o->substate), 5u);
            break;
        }
        break;
    case 0x0A:                          /* @routine 09EB:239: kinds $2B in slots $20 to $24, $2C in $25 to $2C; it waits below */
        for (unsigned t = 0x20u; t < 0x25u; t++) {
            object_clear(t);
            start_with_facing(0x2B, slot, t);
        }
        for (unsigned t = 0x25u; t < 0x2Du; t++) {
            object_clear(t);
            object_start_at_place(0x2C, slot, t);
        }
        restart_list(o);
        object_set_px_x(o, back_of_screen_x());        /* screen 0, pixel back_of_screen_x; its fraction stays */
        object_set_px_y(o, 0x0180);
        b->wait = 0xE0;
        o->state++;
        break;
    case 0x0B:                          /* @routine 09EB:280: kind $2E in slot $11, sound $A2, it rises with the raster effect $0B */
        if (--b->wait != 0)
            break;
        object_clear(0x11);
        object_start_at_place(0x2E, slot, 0x11);
        sound_play(0xA2);
        o->vy = (int16_t)0xFF80;
        o->frame = 0;
        g.raster_effect = 0x0B;
        g.raster_arg = 0xC0;
        o->state++;
        break;
    case 0x0C:                          /* @routine 09EB:2AD: the wave rises, lifting the player on it */
        if (object_contact_with_player(slot, 0x20, 0x2C))
            /* the player's Y pixel low byte alone, no borrow into its screen (live) */
            object_add_px_y_in_screen(&g.objects[0], -2);
        g.player_push &= PLAYER_PUSH_KEPT;
        shake();
        (void)step_list(slot, S5B_LIST_RISE);
        every_64(slot);
        object_apply_velocity_y(slot);
        if ((b->frames & 0x01u) == 0)
            spawn_free(0x2F, slot, false);
        if (object_y_screen(o) != 0 || object_px_y_in_screen(o) >= 0xA4)
            break;
        b->next_sound = 0x40;
        sound_play(0xA3);
        object_set_px_y(o, 0xA4);    /* the test just above left only with its Y screen 0; its fraction stays */
        o->touch_hit = 3;
        g.level_y_word = 0;
        g.raster_effect = 0;
        g.raster_arg = 0;
        set_angle(b, 0);
        o->state++;
        break;
    case 0x0D: {                        /* @routine 09EB:32B: the wave sweeps by the cosine of its angle */
        Stage5sBoss *w = b;
        uint16_t before;

        (void)step_list(slot, S5B_LIST_RISE);
        object_set_px_y(o, 0xA4);    /* state $0D is entered with its Y screen 0 and nothing moves it in Y here; its fraction stays */
        (void)object_contact_with_player(slot, 0x20, 0x2C);
        g.player_push &= PLAYER_PUSH_KEPT;
        every_64(slot);
        o->vx = scale_by_cosine(angle_of(w), stage5s_boss_wave_speed(w->wave));
        object_apply_velocity_x(slot);
        before = w->wave_angle;
        w->wave_angle = (uint16_t)(before + stage5s_boss_wave_step(w->wave));
        wave_sound(slot);
        if (w->wave_angle >= before)        /* the angle went all the way round when the sum is below what it was */
            break;
        w->next_sound = 0x40;
        sound_play(0xA3);
        w->wave_angle = 0;
        object_set_px_x(o, back_of_screen_x());        /* screen 0, pixel back_of_screen_x; its fraction stays */
        w->wave = (uint8_t)((w->wave + 1u) & 0x03u);
        break;
    }
    case 0x0E:                          /* @routine 09EB:3F2: struck as a wave */
        (void)object_contact_with_player(slot, 0x20, 0x2C);
        if (step_list(slot, S5B_LIST_STRUCK) != FRAME_LIST_ENDED)
            break;
        o->state = 0x0D;
        at_least_3_frames_unhit(o);
        break;
    case 0x0F:                          /* @routine 09EB:431: dead */
        switch (o->substate) {
        case 0:
            sound_play(0xA0);
            o->hitbox_on = 0;
            o->vy = 0x0080;
            g.raster_effect = 0x0B;
            g.raster_arg = 0xC0;
            o->substate++;
            break;
        case 1:                         /* sinks throwing pieces; under the screen, the pickup in slot $11 */
            o->sprite_attr = 0x8D;
            (void)step_list(slot, S5B_LIST_RISE);
            (void)object_contact_with_player(slot, 0x20, 0x2C);
            g.player_push &= PLAYER_PUSH_KEPT;
            shake();
            throw_on_counts(slot);
            every_64(slot);
            object_apply_velocity_y(slot);
            if (object_y_screen(o) == 0)
                break;
            object_clear(0x11);
            object_start_at_place(0x31, slot, 0x11);
            g.level_y_word = 0;
            object_clear(slot);
            break;
        case 2:                         /* the table's third word is $B4AA, an RTS (the last byte of RideWaterThrowing09EB, enemies_stage09_temp.s 09EB:465): nothing */
            break;
        default:
            stage5_stop("JumpByPhaseTable09EB431", "substate", (unsigned)(o->substate), 3u);
            break;
        }
        break;
    case 0x10:                          /* the table's 17th word is $AEA1, an RTS (the last byte of WalkTowardPlayer, 09EA:689): nothing */
        break;
    default:
        stage5_stop("JumpByStateTableF", "state", (unsigned)(o->state), 17u);
        break;
    }
}

/*
 * @routine 09EA:547 StepWithHitTable
 * WHAT IT DOES: Kind $21. Counts its frames; while the scroll is still, in some states it faces the player; in some states a hit that
 * does damage changes its state (sound $9F); its health passing a threshold changes its state (past the second, it no longer runs at
 * its own pace when time is slowed); its hitbox by its frame; its state.
 */
void stage5s_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5sBoss *b = own(slot);
    uint8_t row;
    Stage5sHitbox box;

    b->frames++;
    if (g.speed_x[0] == 0 && stage5s_boss_faces(o->state))                       /* @routine 09EA:55A */
        o->facing_left = object_left_of_player(slot);
    row = stage5s_boss_hit_row(o->state);                                       /* @routine 09EA:588 */
    if (row != 0 && hit_damage(OBJECT_TABLES_STAGE5S, o->damage_row, o->hit_taken) != 0) {
        o->state = stage5s_boss_hit_state(row);
        sound_play(0x9F);
        o->substate = 0;
        restart_list(o);
    }
    if (o->state != 0) {                                                        /* @routine 09EA:5CB */
        bool passed = b->marks_passed == 2 ? object_health_none(o)
                                            : o->health < stage5s_boss_health_mark(b->marks_passed);

        if (passed) {
            o->state = stage5s_boss_health_state(b->marks_passed);
            b->marks_passed++;
            restart_list(o);
            o->substate = 0;
            if (b->marks_passed >= 2)
                o->pace &= 0x87u;
        }
    }
    box = stage5s_boss_hitbox((uint8_t)(o->frame - 5u));                       /* @routine 09EA:60E */
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    run_state(slot);
}
