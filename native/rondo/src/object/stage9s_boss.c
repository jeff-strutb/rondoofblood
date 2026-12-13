/*
 * stage9s_boss.c: stage 9's secret route's boss, kind $28 in slot $50 (the record's BossFrameRoutinesD, sectors 0F6C and 0F6D),
 * written from the overlay's bytes on the disc ($BB9C to $C384, its tables to $C5A4). Once the flyer (kind $27, slot $10) is up it
 * comes on with its partner (kind $2D in slot $51), walks at the player, teases, and when the player touches it takes hold of him:
 * it pulls him in, and while he holds it every sixteenth count takes a heart (sound $0E, kind $2F) until he shakes free with eight
 * presses and it throws him. After the flyer is dead a damaging hit sends it leaping away (kind $30 in slot $11); then it hops at
 * the player, backs off and lunges. Struck it recoils; dead it recoils, burns (sparks and kind $2F) and dissolves the stage's bit
 * rows, then gives the stage's pickup (kind $22 in slot $16).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage9s_tables.h"
#include "math/math.h"
#include "object/stage9s.h"
#include "player/player.h"
#include "player/player_objects.h"
#include "player/player_terrain.h"
#include "system/fault.h"
#include "system/pad.h"

#define FLYER_SLOT 0x10u                /* the flyer, whose health the boss gauge shows */
#define PARTNER_SLOT 0x51u
#define KIND_PARTNER 0xAD
#define LEAPER_SLOT 0x11u
#define KIND_LEAPER 0xB0
#define KIND_HEART 0xAF
#define KIND_SPARK 0x9B
#define PICKUP_SLOT 0x16u
#define KIND_PICKUP 0x22
#define DAMAGING_HIT 5
#define TOUCHED 1                       /* hit_taken: the player walked into it */
#define DEAD_FLAG 0x80u
#define HIT_ON 2
#define PLAYER_FLOOR_Y 0x9A             /* the player's Y standing on the floor */
#define HOLD_PAD_FRAMES 0x40
#define HOLD_PAD 0x10
#define LAND_HEIGHT 4
#define BIT_ROWS_FIRST_TILE 0x3C0u      /* its dissolve: three points apart, the first at the pattern words $3C00 (tile $3C0, word 0) */
#define BIT_ROWS_GAP_TILES 4u           /* $40 words */
#define BIT_ROWS_POINTS 3u

enum {
    STATE_START, STATE_WAIT, STATE_ENTER, STATE_WALK, STATE_ADVANCE, STATE_TEASE, STATE_HOLD, STATE_THROW, STATE_PULL,
    STATE_LEAP, STATE_HOP, STATE_BACK_OFF, STATE_LUNGE, STATE_HURT, STATE_DEAD,
};

enum {
    LIST_WALK = 0x00, LIST_CLOSE_IN = 0x01, LIST_LUNGE = 0x02, LIST_BACK_OFF = 0x03, LIST_RECOIL = 0x05, LIST_RECOIL_LAND = 0x06,
    LIST_BURN = 0x07, LIST_LUNGE_LAND = 0x08, LIST_ENTER = 0x0A, LIST_ADVANCE = 0x0B, LIST_TEASE = 0x0C, LIST_HOP = 0x0E,
    LIST_BACK_OFF_LAND = 0x0F,
};

static Stage9sBoss *own(unsigned slot)
{
    return OBJECT_OWN(Stage9sBoss, &g.objects[slot]);
}

static Object *player(void)
{
    return the_player();
}

/* @routine 0F6D:365: its list stepped. */
static FrameStep step(unsigned slot)
{
    return object_play_list(slot, stage9s_boss_list(own(slot)->list));
}

/* @routine 0F6D:35F: its list from the start, stepped. */
static void restart(unsigned slot)
{
    g.objects[slot].anim_step = 0;
    g.objects[slot].anim_timer = 0;
    (void)step(slot);
}

static void set_list(unsigned slot, uint8_t list)
{
    own(slot)->list = list;
    restart(slot);
}

/* @routine 0F6D:377: it turns round. */
static void turn(Object *o)
{
    o->facing_left = (o->facing_left ^ 1u) & 1u;
}

static void face_player(unsigned slot)
{
    g.objects[slot].facing_left = object_left_of_player(slot);
}

/* An X speed, turned for facing left. */
static void set_vx(unsigned slot, int16_t vx)
{
    g.objects[slot].vx = vx;
    if (g.objects[slot].facing_left != 0)
        object_negate_velocity_x(slot);
}

/* @routine 0F6D:32D: a wall in the map at the X offset the table's word `word` (0 to 3) names, $16 below its Y. */
static bool wall_at(unsigned slot, unsigned word)
{
    const Object *o = &g.objects[slot];
    uint16_t x = (uint16_t)((object_px_x(o)) + stage9s_boss_wall_dx(word));
    uint16_t y = (uint16_t)((object_px_y(o)) + 0x16u);

    return (stage_tile_read(x, y).answer & 0x02u) != 0;
}

/* @routine 0F6D:324 (near: 8 ahead) and 0F6D:316 (far: 16 ahead): a wall the way it moves. */
static bool wall_near(unsigned slot)
{
    return wall_at(slot, g.objects[slot].vx < 0 ? 1u : 0u);
}

static bool wall_far(unsigned slot)
{
    return wall_at(slot, g.objects[slot].vx < 0 ? 3u : 2u);
}

/* wall_far, stopping it along X there. */
static void stop_at_far_wall(unsigned slot)
{
    if (wall_far(slot))
        g.objects[slot].vx = 0;
}

/* @routine 0F6D:2F5: it moves, falls ($20 a frame) and lands on the floor (4 high): true when it landed. The original cleared its
   probe scratch ($26FF and $2700) first; the native landing keeps no such scratch. */
static bool land(unsigned slot)
{
    object_apply_velocity(slot);
    g.objects[slot].vy = (int16_t)(g.objects[slot].vy + 0x20);
    return (object_stop_on_landing(slot, LAND_HEIGHT, false, false) & PROBE_FLOOR) != 0;
}

/* Its slide slowed by `slowing`; at a change of direction it stops. */
static void slide(unsigned slot, int16_t slowing)
{
    Object *o = &g.objects[slot];
    bool was_negative = o->vx < 0;

    if (o->vx == 0)
        return;
    o->vx = (int16_t)(o->vx + slowing);
    if (was_negative != (o->vx < 0))
        o->vx = 0;
}

/* ---- every frame ---- */

/* @routine 0F6C:42D: dead outside its death: the gauge its health, not hit-tested, its death. */
static void check_dead(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & DEAD_FLAG) == 0 || o->state == STATE_DEAD)
        return;
    g.objects[FLYER_SLOT].health = o->health;
    o->hitbox_on = 0;
    o->state = STATE_DEAD;
    o->substate = 0;
}

/* @routine 0F6C:3F0: alive in a hittable state: blinking ($10) while it blinks, the gauge its health; a damaging hit sounds $D6,
   quadruples its blink and sends it recoiling (state $0D). */
static void hurt(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & DEAD_FLAG) != 0 || stage9s_boss_hittable(o->state) == 0)
        return;
    o->sprite_attr = 0;
    if (o->invuln_timer != 0)
        o->sprite_attr = 0x10;
    g.objects[FLYER_SLOT].health = o->health;
    if (o->hit_taken < DAMAGING_HIT)
        return;
    sound_play(0xD6);
    o->invuln_timer = (uint8_t)(o->invuln_timer << 2);
    o->state = STATE_HURT;
    o->substate = 0;
}

/* @routine 0F6D:523: its hitbox by its frame. */
static void hitbox(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sBox box = stage9s_boss_box(o->frame);

    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
}

/* ---- its walk ---- */

/* @routine 0F6C:484: walking (state 3) slowly the way it faces, list 0. */
static void walk_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->state = STATE_WALK;
    set_list(slot, LIST_WALK);
    set_vx(slot, (int16_t)0xFF60);
}

/* @routine 0F6C:530: it teases (state 5, list $0C). */
static void tease_start(unsigned slot)
{
    set_list(slot, LIST_TEASE);
    g.objects[slot].state = STATE_TEASE;
}

/* @routine 0F6C:5B6: it holds the player (state 6, frame 3); eight presses free him. */
static void hold_start(unsigned slot)
{
    own(slot)->escape = 8;
    g.objects[slot].state = STATE_HOLD;
    g.objects[slot].frame = 3;
}

/* @routine 0F6C:580: the player walked into it (not standing on the floor's Y, not in his states from $10): it takes hold of his
   pad and pulls him in (state 8): true. */
static bool grab(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->hit_taken != TOUCHED || object_px_y_in_screen(the_player()) == PLAYER_FLOOR_Y || the_player()->state >= 0x10)
        return false;
    o->hit_taken = 0;
    o->hitbox_on = 0;
    player_force_pad(HOLD_PAD_FRAMES, HOLD_PAD);
    set_list(slot, LIST_ADVANCE);
    o->state = STATE_PULL;
    return true;
}

/* @routine 0F6C:6F7: once the flyer is dead, a damaging hit sends a leaper (kind $30) from slot $11 8 higher, and it leaps away
   (state 9, list $0E): true. */
static bool leap_away(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (own(slot)->may_leap == 0 || o->hit_taken < DAMAGING_HIT)
        return false;
    object_clear(LEAPER_SLOT);
    object_start_at_place(KIND_LEAPER, slot, LEAPER_SLOT);
    object_set_vy_whole(o, -8);        /* kept, live: the boss lands under gravity ($20 a frame), so its Y fraction is run-time state */
    object_apply_velocity_y(slot);
    o->hit_taken = 0;
    o->hitbox_on = 0;
    set_list(slot, LIST_HOP);
    o->vy = (int16_t)0xFC80;
    set_vx(slot, 0x0140);
    o->state = STATE_LEAP;
    return true;
}

/* @routine 0F6C:470: at the end of its entry list its partner (kind $2D) in slot $51, and hittable it walks. */
static void enter(unsigned slot)
{
    if (step(slot) != FRAME_LIST_ENDED)
        return;
    object_clear(PARTNER_SLOT);
    object_start_at_place(KIND_PARTNER, slot, PARTNER_SLOT);
    g.objects[slot].hitbox_on = HIT_ON;
    walk_start(slot);
}

/* @routine 0F6C:4A4: it walks; $40 or more from the player (or with him on the floor) it turns at walls; nearer it advances on him
   faster (state 4, list $0B).
   @routine 0F6C:4D3 BackAwayFromPlayer0F6C */
static void walk(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (leap_away(slot) || grab(slot))
        return;
    (void)step(slot);
    object_apply_velocity_x(slot);
    if (object_distance_x(slot).distance >= 0x40 || object_px_y_in_screen(the_player()) == PLAYER_FLOOR_Y) {
        if (wall_near(slot)) {
            turn(o);
            object_negate_velocity_x(slot);
        }
        return;
    }
    face_player(slot);
    set_list(slot, LIST_ADVANCE);
    o->state = STATE_ADVANCE;
    set_vx(slot, (int16_t)0xFEC0);
}

/* @routine 0F6C:4FA: it advances; $60 or more away with its back to the player it teases; at a wall it teases when he is on the
   floor, else turns. */
static void advance(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (leap_away(slot) || grab(slot))
        return;
    (void)step(slot);
    object_apply_velocity_x(slot);
    if (object_distance_x(slot).distance >= 0x60 && (object_left_of_player(slot) ^ o->facing_left) != 0) {
        tease_start(slot);
        return;
    }
    if (!wall_near(slot))
        return;
    if (object_px_y_in_screen(the_player()) == PLAYER_FLOOR_Y) {
        tease_start(slot);
        return;
    }
    turn(o);
    object_negate_velocity_x(slot);
}

/* @routine 0F6C:53E: its tease's list, turning at the steps its table names; at its end it walks. */
static void tease(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep s;

    if (leap_away(slot) || grab(slot))
        return;
    s = step(slot);
    if (s == FRAME_LIST_ENDED) {
        walk_start(slot);
        return;
    }
    if (s == FRAME_CHANGED && stage9s_boss_turns_at(o->anim_step) != 0)
        turn(o);
}

/* ---- the hold ---- */

/* @routine 0F6C:5C6: it holds him; a press (not select) counts toward his escape: at the eighth his pad goes, he is thrown (his own
   place 0 $0D) and it slides (state 7). Held, his pad stays taken, and every sixteenth count a heart goes (sound $0E, kind $2F in a
   free slot from $20). */
static void hold(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    if ((pad_pressed(0) & 0xEFu) != 0 && --own(slot)->escape == 0) {
        player_own()->pad_force_frames = 1;
        player_own()->fall_drift_delay = 0x0D;
        restart(slot);
        o->state = STATE_THROW;
        set_vx(slot, 0x0180);
        return;
    }
    player_force_pad(HOLD_PAD_FRAMES, HOLD_PAD);
    if ((g.wave_counter & 0x0Fu) != 0 || g.hearts == 0)
        return;
    to = object_find_free(0x20, 0x40);
    if (to < 0)
        return;
    sound_play(0x0E);
    object_start_at_place(KIND_HEART, slot, (unsigned)to);
    g.hearts--;                                 /* one less (it is not 0 here) */
}

/* @routine 0F6C:622: it slides back from the throw, slowing; at its list's end, a wall or a stop, it teases, hittable. */
static void throw_slide(unsigned slot)
{
    Object *o = &g.objects[slot];
    bool was_negative;

    object_apply_velocity_x(slot);
    if (step(slot) != FRAME_LIST_ENDED && !wall_near(slot)) {
        was_negative = o->vx < 0;
        o->vx = (int16_t)(o->vx + stage9s_boss_throw_slowing(o->facing_left));
        if (was_negative == (o->vx < 0))
            return;
    }
    o->vx = 0;
    o->hitbox_on = HIT_ON;
    tease_start(slot);
}

/* @routine 0F6C:6CF: not to the floor's Y: when he stands, his facing turns. */
static void pulled_into_wall(void)
{
    if (the_player()->state == 0)
        the_player()->facing_left = (the_player()->facing_left ^ 1u) & 1u;
}

/* @routine 0F6C:665: it pulls him in to 8 pixels before him (a pixel a frame, stopped by walls); there, with him standing, it holds
   him. With him out of health, or standing on the floor, it lets go and walks. */
static void pull(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *p = the_player();
    uint8_t target;
    bool right;

    if (g.player_health == 0 || (object_px_y_in_screen(p) == PLAYER_FLOOR_Y && p->state == 0)) {
        player_own()->pad_force_frames = 1;
        o->hitbox_on = HIT_ON;
        turn(o);
        walk_start(slot);
        return;
    }
    (void)step(slot);
    player_force_pad(HOLD_PAD_FRAMES, HOLD_PAD);
    if (p->facing_left == 0) {
        target = (uint8_t)(object_px_x_in_screen(p) + 8u);
        if (target == object_px_x_in_screen(o)) {
            if (p->state != 0)
                return;
            o->facing_left = 0;
            hold_start(slot);
            return;
        }
        right = target > object_px_x_in_screen(o);
    } else {
        target = (uint8_t)(object_px_x_in_screen(p) + 0xF8u);
        if (target == object_px_x_in_screen(o)) {
            if (p->state != 0)
                return;
            o->facing_left = 1;
            hold_start(slot);
            return;
        }
        right = target >= object_px_x_in_screen(o);
    }
    if (right) {
        o->facing_left = 1;
        if (wall_at(slot, 0)) {
            pulled_into_wall();
            return;
        }
        /* B: the boss's X screen and fraction are run-time state (the stream's screen, its own speeds' fractions); it steps 1 within the screen. */
        object_add_px_x_in_screen(o, 1);
    } else {
        o->facing_left = 0;
        if (wall_at(slot, 1)) {
            pulled_into_wall();
            return;
        }
        object_add_px_x_in_screen(o, -1);
    }
}

/* ---- its hops ---- */

/* @routine 0F6C:797: a hop's X speed by the player's distance. */
static void hop_vx(unsigned slot)
{
    uint8_t distance = object_distance_x(slot).distance;
    unsigned band = distance < 0x48 ? 0u : distance < 0x58 ? 1u : distance < 0x68 ? 2u : 3u;

    set_vx(slot, stage9s_boss_hop_vx(band));
}

/* @routine 0F6C:77B: a hop (state $0A, list $0E). */
static void hop(unsigned slot)
{
    g.objects[slot].vy = (int16_t)0xFD80;
    hop_vx(slot);
    set_list(slot, LIST_HOP);
    g.objects[slot].state = STATE_HOP;
}

/* @routine 0F6C:770: its touch carries $0C; it faces the player and hops, the first of three. */
static void hops_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->touch_value = 0x0C;
    face_player(slot);
    o->substate = 0;
    hop(slot);
}

/* @routine 0F6C:7FD: near, it closes in on him (state $0C, list 1). */
static void close_in(unsigned slot)
{
    Object *o = &g.objects[slot];

    face_player(slot);
    set_list(slot, LIST_CLOSE_IN);
    o->state = STATE_LUNGE;
    o->substate = 0;
}

/* @routine 0F6D:016: far, it backs off in a high jump (state $0B, list 3).
   @routine 0F6C:816 LeapBack0F6C */
static void back_off(unsigned slot)
{
    Object *o = &g.objects[slot];

    face_player(slot);
    set_vx(slot, (int16_t)0xFDD0);
    o->vy = (int16_t)0xFA80;
    set_list(slot, LIST_BACK_OFF);
    o->state = STATE_BACK_OFF;
    o->substate = 0;
}

/* @routine 0F6D:08F: the lunge: sound $D4, 4 up, a leap at him (list 2). */
static void lunge(unsigned slot)
{
    Object *o = &g.objects[slot];

    sound_play(0xD4);
    object_set_vy_whole(o, -4);        /* kept, live: as above */
    object_apply_velocity_y(slot);
    set_vx(slot, (int16_t)0xFD40);
    o->vy = (int16_t)0xFE00;
    set_list(slot, LIST_LUNGE);
    o->substate++;
}

/* After a lunge or a recoil: far, it hops; near, it closes in and lunges. */
static void after_landing(unsigned slot)
{
    if (object_distance_x(slot).distance >= 0x50) {
        hops_start(slot);
        return;
    }
    close_in(slot);
    lunge(slot);
}

/* @routine 0F6C:748: it leaps away to the floor; landed it is hittable ($32), its touch hurts 2, its health the gauge's; then it
   hops. */
static void leap(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)step(slot);
    stop_at_far_wall(slot);
    if (!land(slot))
        return;
    o->hitbox_on = 0x32;
    o->touch_hit = 2;
    o->health = g.objects[FLYER_SLOT].health;
    hops_start(slot);
}

/* @routine 0F6C:7CA: its hops: near the player it closes in; after three (or stopped along X) far ones it backs off. */
static void hops(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)step(slot);
    stop_at_far_wall(slot);
    if (!land(slot))
        return;
    if (object_distance_x(slot).distance < 0x58) {
        close_in(slot);
        return;
    }
    if (o->vx >= 0 && o->vx < 0x0100) {
        back_off(slot);
        return;
    }
    if (++o->substate < 3) {
        o->vy = (int16_t)0xFD80;
        hop_vx(slot);
        set_list(slot, LIST_HOP);
        o->state = STATE_HOP;
        return;
    }
    if (object_distance_x(slot).distance >= 0x68)
        back_off(slot);
    else
        close_in(slot);
}

/* @routine 0F6D:04C: its back-off jump, landed list $0F; at its end it hops when far, else lunges. */
static void backing_off(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->substate == 0) {
        (void)step(slot);
        stop_at_far_wall(slot);
        if (!land(slot))
            return;
        set_list(slot, LIST_BACK_OFF_LAND);
        o->substate++;
        return;
    }
    if (step(slot) != FRAME_LIST_ENDED)
        return;
    after_landing(slot);
}

/* @routine 0F6D:085: it closes in (list 1), lunges (sound 7 at the leap's fifth step), lands (list 8) sliding, slowing. */
static void lunging(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->substate) {
    case 0:
        if (step(slot) == FRAME_LIST_ENDED)
            lunge(slot);
        break;
    case 1:
        if (o->anim_timer == 1 && o->anim_step == 5)
            sound_play(0x07);
        (void)step(slot);
        stop_at_far_wall(slot);
        if (!land(slot))
            break;
        set_list(slot, LIST_LUNGE_LAND);
        set_vx(slot, (int16_t)0xFE80);
        o->substate++;
        break;
    default:                            /* the reference's compare chain ends in this branch, for every substate past the ones above (0F6D:085 (calls_b47.c:559-)) */
        if (step(slot) == FRAME_LIST_ENDED) {
            after_landing(slot);
            break;
        }
        object_apply_velocity_x(slot);
        stop_at_far_wall(slot);
        slide(slot, stage9s_boss_lunge_slowing(o->facing_left));
        break;
    }
}

/* ---- struck and dead ---- */

/* @routine 0F6D:169: it recoils from the player, blinking: list 5, up and back. */
static void recoil_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->sprite_attr = 0x10;
    face_player(slot);
    set_list(slot, LIST_RECOIL);
    o->vy = (int16_t)0xFDC0;
    set_vx(slot, 0x0140);
    o->substate++;
}

/* The recoil's fall: true when it landed. */
static bool recoil_fall(unsigned slot)
{
    (void)step(slot);
    stop_at_far_wall(slot);
    return land(slot);
}

/* @routine 0F6D:164: struck: it recoils, lands sliding (list 6), and at its list's end blinks $60 frames and hops. */
static void struck(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->substate) {
    case 0:
        recoil_start(slot);
        break;
    case 1:
        if (!recoil_fall(slot))
            break;
        set_list(slot, LIST_RECOIL_LAND);
        set_vx(slot, 0x0140);
        o->substate++;
        break;
    default:                            /* the reference's compare chain ends in this branch, for every substate past the ones above (0F6D:164 (calls_b48.c:181-)) */
        if (step(slot) == FRAME_LIST_ENDED) {
            o->sprite_attr = 0;
            o->invuln_timer = 0x60;
            hops_start(slot);
            break;
        }
        object_apply_velocity_x(slot);
        stop_at_far_wall(slot);
        slide(slot, stage9s_boss_hurt_slowing(o->facing_left));
        break;
    }
}

/* @routine 0F6D:2E4 (three times from 0F6D:2B5): its dissolve through the stage's bit rows (the stage's $8009), three points $40
   apart from $3C00, each from its progress; the last's is kept. */
static void dissolve_rows(Stage9sBoss *b)
{
    TileWord place = { BIT_ROWS_FIRST_TILE, 0 };
    uint8_t progress = b->dissolve_progress;

    for (unsigned n = BIT_ROWS_POINTS; n != 0; n--) {
        progress = stage_clear_bit_rows_at(place, b->dissolve_progress);
        place.tile += BIT_ROWS_GAP_TILES;
    }
    b->dissolve_progress = progress;
}

/* @routine 0F6D:226: dead: it recoils, lands (list 7, sound $D5) and burns, every fourth count a spark at random speeds and a heart's
   kind $2F; then $40 frames of dissolve (a kind $2F every sixteenth count while $10 or more are left) and the stage's pickup (kind
   $22 in slot $16) in its place. */
static void dead(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sBoss *b = own(slot);
    Object *s;
    int to;

    switch (o->substate) {
    case 0:
        recoil_start(slot);
        break;
    case 1:
        if (!recoil_fall(slot))
            break;
        set_list(slot, LIST_BURN);
        o->substate++;
        sound_play(0xD5);
        break;
    case 2:
        if (step(slot) == FRAME_LIST_ENDED) {
            b->dissolve_progress = 0;
            b->dissolve_count = 0x40;
            o->substate++;
            break;
        }
        if ((g.wave_counter & 0x03u) != 0)
            break;
        to = object_find_free(0x20, 0x40);
        if (to < 0)
            break;
        object_start_at_place(KIND_SPARK, slot, (unsigned)to);
        s = &g.objects[to];
        s->vx = (int16_t)(((next_random(&g.random) & 0x0F) - 7) * 256);    /* started in an emptied slot: both fractions 0 */
        object_apply_velocity_x((unsigned)to);
        s->vy = (int16_t)((next_random(&g.random) & 0x0F) * 256);
        object_apply_velocity_y((unsigned)to);
        to = object_find_free(0x30, 0x40);
        if (to >= 0)
            object_start_at_place(KIND_HEART, slot, (unsigned)to);
        break;
    default:                            /* the reference's compare chain ends in this branch, for every substate past the ones above (0F6D:226 (calls_b48.c:251-)) */
        if (b->dissolve_count >= 0x10 && (g.wave_counter & 0x0Fu) == 0) {
            to = object_find_free(0x20, 0x40);
            if (to >= 0)
                object_start_at_place(KIND_HEART, slot, (unsigned)to);
        }
        dissolve_rows(b);
        if (--b->dissolve_count != 0)
            break;
        object_clear(PICKUP_SLOT);
        object_start_at_place(KIND_PICKUP, slot, PICKUP_SLOT);
        object_clear(slot);
        break;
    }
}

/*
 * @routine 0F6C:39C BossFrameRoutinesD
 * @routine 0F6C:3C0 JumpByStateTable0F6C3C0
 * WHAT IT DOES: Its death and hurt checks, its state (the table at $BBD2), then in its hittable states its hitbox by its frame.
 * WAITS: no.
 */
void stage9s_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];

    check_dead(slot);
    hurt(slot);
    switch (o->state) {
    case STATE_START:                   /* @routine 0F6C:44D: its record, frame $24, not hit-tested */
        (void)object_load_record(slot);
        o->frame = 0x24;
        o->hitbox_on = 0;
        break;
    case STATE_WAIT:                    /* @routine 0F6C:459: the flyer up (its state 5 on) and struck: its entry list */
        if (g.objects[FLYER_SLOT].state >= 5 && g.objects[FLYER_SLOT].health != 0x5C) {
            own(slot)->list = LIST_ENTER;
            o->state++;
        }
        break;
    case STATE_ENTER: enter(slot); break;
    case STATE_WALK: walk(slot); break;
    case STATE_ADVANCE: advance(slot); break;
    case STATE_TEASE: tease(slot); break;
    case STATE_HOLD: hold(slot); break;
    case STATE_THROW: throw_slide(slot); break;
    case STATE_PULL: pull(slot); break;
    case STATE_LEAP: leap(slot); break;
    case STATE_HOP: hops(slot); break;
    case STATE_BACK_OFF: backing_off(slot); break;
    case STATE_LUNGE: lunging(slot); break;
    case STATE_HURT: struck(slot); break;
    case STATE_DEAD: dead(slot); break;
    default: fault("stage9s_kind_28", "state", o->state, 15); return;   /* the table at $BBD2 has 15 entries */
    }
    if (stage9s_boss_hittable(o->state) != 0)
        hitbox(slot);
}
