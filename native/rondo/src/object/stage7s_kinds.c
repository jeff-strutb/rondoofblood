/*
 * stage7s_kinds.c: stage 7's secret route's smaller kinds (the record's sectors 0CAB to 0CAD), written from the overlay's bytes on
 * the disc. Slot $10 holds the boss (kind $24).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage7s_tables.h"
#include "math/math.h"
#include "object/stage7s.h"
#include "object/terrain_grid.h"
#include "system/progress.h"
#include "system/tile_script.h"
#include "video/video.h"

#define BOSS 0x10u
#define MARK_KIND 2                     /* kind $21 waits while the cell of its watched place has this terrain kind: the kind the tile piece 1's scripts 3 and 4 give the cell (tile $43); its last script (5, tile $74) and the stage's own picture there have kind 0 */
#define SHAKE_FROM_SCROLL_X 0x80u       /* kind $22 shakes again once the scroll's pixel X within its screen is this or more */
#define MARKER_SLOT 0x16u               /* the slot kind $2A moves to mark where it heads */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its frames to wait */
} Stage7sWait;
OBJECT_OWN_FITS(Stage7sWait);

/* A speed of whole pixels a frame, 8.8. */
static uint16_t whole_pixels(uint8_t pixels)
{
    return (uint16_t)(pixels * 256u);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static void set_place(Object *o, uint16_t x, uint16_t y)
{
    object_set_px_x(o, x);
    object_set_px_y(o, y);
}

/* @routine 0CAD:165 WatchVramForMark: kind $21. Its record (sprite set 6, frame 7) in state 0; then while the cell it watches holds the
   tile piece's standing script (tile $x43 in the original's picture: written by the piece's scripts 3 and 4 every frame the piece
   lives, replaced by script 5 at its last break) it waits; otherwise its event is recorded and it goes. */
void stage7s_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];
    MapPlace at;
    uint8_t kind;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = 6;
        o->frame = 7;
    }
    at = stage7s_watch_place();

    terrain_anchor_world(terrain_world_x(object_px_x_signed(o)), terrain_world_y(object_px_y_signed(o)));
    kind = terrain_kind_near(at);
    terrain_anchor_clear();
    if (kind == MARK_KIND)
        return;
    (void)record_object_event(slot);
    object_clear(slot);
}

/*
 * @routine 0CAD:0BC ShatterOnHits
 * @routine 0CAD:11F ShatterStartParts0CAD
 * @routine 0CAD:135 ShatterLaterStates0CAD
 * @routine 0CAD:12A StepPartList
 * @routine 0CAD:15F DoNothing
 * WHAT IT DOES: Kind $22. Its record (sprite set 6, frame 1, X speed 4). A hit of 5 or more records its event and turns it into the
 * item the player's stock picks, hopping up, unhittable for $16 frames, with a burst (kind $9B) from slot $50. Else it shakes until
 * the scroll's X passes $80, shakes again, then rolls until it reaches the X of the slot its start argument names or leaves the
 * first screen, when its event is recorded and it goes.
 */
void stage7s_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;
    unsigned stock;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = 6;
        o->frame = 1;
        o->vx = 0x0400;                 /* an emptied slot: vx 0 before */
        return;
    }
    if (o->hit_taken >= 5) {
        (void)record_object_event(slot);
        stock = g.stock < 4 ? g.stock : 4u;
        o->kind = stage7s_cage_item(stock);
        o->state = 0;
        o->vx = 0;
        restart_list(o);
        o->vy = (int16_t)0xFB00;
        o->invuln_timer = 0x16;
        to = object_find_free(0x50u, 0x54u);
        if (to >= 0)
            object_start_at_place(0x9B, slot, (unsigned)to);
        return;
    }
    switch (o->state) {
    case 1:
        (void)object_play_list(slot, stage7s_list(S7_LIST_CAGE_SHAKE));
        if (scroll_px_in_screen(g.scroll_x[0]) < SHAKE_FROM_SCROLL_X)
            break;
        restart_list(o);
        o->state++;
        /* fall through: the original branches on into state 2's step */
    case 2:
        if (object_play_list(slot, stage7s_list(S7_LIST_CAGE_SHAKE)) == FRAME_LIST_ENDED)
            o->state++;
        break;
    default:                            /* the reference's last branch, for every state from 3 on (ShatterLaterStates0CAD, stage_loose_s_c.c:587) */
        (void)object_play_list(slot, stage7s_list(S7_LIST_CAGE_ROLL));
        object_apply_velocity(slot);
        if (object_px_x_in_screen(&g.objects[o->start_arg]) == object_px_x_in_screen(o) || object_x_screen(o) != 0) {
            (void)record_object_event(slot);
            object_clear(slot);
        }
        break;
    }
}

/* @routine 0CAB:12F: kind $23. Its record and its wait by its start argument (the first draws tile script 6); after the wait tile
   script 7 plus its start argument, and it falls (no limit) through its list.
   @routine 0CAB:147 StartTileScriptByKind
   @routine 0CAB:161 CountThenTileScript
   @routine 0CAB:175 FallingWithGravity */
void stage7s_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sWait *w = OBJECT_OWN(Stage7sWait, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        w->wait = stage7s_block_wait(o->start_arg);
        if (o->start_arg == 0)
            draw_tile_script(o, 6, 0);
        break;
    case 1:
        if (--w->wait != 0)
            break;
        draw_tile_script(o, (uint8_t)(o->start_arg + 7u), 0);
        o->state++;
        break;
    case 2:
        (void)object_play_list(slot, stage7s_list(S7_LIST_BLOCK));
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        break;
    default:                            /* the table at $B141 has 3 entries */
        stage7s_past_the_table("stage7s_kind_23", o->state, 3);
        break;
    }
}

/* @routine 0CAB:882 FollowAndFacePlayer: kind $25. Its record; then hidden, or, at the boss's frames that show it, at the boss's
   place in the boss's attribute looking at the player (frames $29 to $30 by the angle's eighth).
   @routine 0CAC:282 FollowAndFacePlayer */
void stage7s_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[0];
    uint8_t angle;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    o->frame = 0;
    if (stage7s_eye_shows(g.objects[BOSS].frame) == 0)
        return;
    o->sprite_attr = g.objects[BOSS].sprite_attr;
    object_copy_place(BOSS, slot);
    angle = angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
    o->frame = (uint8_t)((angle >> 5) + 0x29u);
}

/* @routine 0CAB:94E StartSideDrifter: kind $26. Its record, a step of its facing, the speeds its number gives (turned for facing
   left); then its list and it moves.
   @routine 0CAC:34E StartSideDrifter
   @routine 0CAC:397 StepListAndMove */
void stage7s_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned n = OBJECT_OWN(Stage7sNumbered, o)->number;

    if (o->state == 0) {
        Stage7sSpeed s;

        (void)object_load_record(slot);
        o->vx = stage7s_drifter_vx(o->facing_left);   /* a state-0 start of an emptied slot: vx 0 before */
        object_apply_velocity_x(slot);
        s = stage7s_drifter_speed(n);
        o->vx = s.vx;
        o->vy = s.vy;
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        return;
    }
    (void)object_play_list(slot, stage7s_drifter_list(n));
    object_apply_velocity(slot);
}

/*
 * @routine 0CAC:47A JumpByStateTable0CAC47A
 * @routine 0CAC:492 StartThrownPiece
 * @routine 0CAC:4EB BounceSparkOffWalls
 * @routine 0CAC:57C StepCountClear
 * WHAT IT DOES: Kind $27. Its record, hittable (bit 7), a step of its facing and 24 down, a random speed along the angle its start
 * argument names (turned for facing left). It bounces through its list (its half height by its frame), falling 8 a frame: off a wall
 * its X speed halves and turns, on a floor it stops for $40 frames and goes; off the first screen it goes.
 */
void stage7s_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sWait *w = OBJECT_OWN(Stage7sWait, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->hitbox_on |= 0x80u;
        o->vx = stage7s_bouncer_vx(o->facing_left);   /* a state-0 start of an emptied slot: vx 0 before */
        o->vy = 0x1800;
        object_apply_velocity(slot);
        object_set_velocity_from_angle(o, stage7s_bouncer_angle(o->start_arg), stage7s_bouncer_speed(next_random(&g.random) & 0x07u));
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        break;
    case 1:
        (void)object_play_list(slot, stage7s_list(S7_LIST_BOUNCER));
        if (object_y_screen(o) != 0) {
            object_clear(slot);
            break;
        }
        o->hitbox_half_h = stage7s_bouncer_half_h((uint8_t)(o->frame - 0x17u));
        object_apply_velocity(slot);
        o->vy = (int16_t)(uint16_t)((uint16_t)o->vy + 0x0008u);
        if (object_probe_terrain(0x22, slot, 4, PROBE_LOOK_PLAIN) & 0x02u) {
            o->vx = (int16_t)(o->vx >> 1);
            object_negate_velocity_x(slot);
            break;
        }
        if ((object_probe_terrain(0x09, slot, 4, PROBE_LOOK_PLAIN) & 0x01u) == 0)
            break;
        o->vx = 0;
        w->wait = 0x40;
        o->state++;
        break;
    case 2:
        (void)object_play_list(slot, stage7s_list(S7_LIST_BOUNCER));
        if (--w->wait == 0) {
            object_clear(slot);
            break;
        }
        o->hitbox_half_h = stage7s_bouncer_half_h((uint8_t)(o->frame - 0x17u));
        break;
    default:                            /* the table at $BC8C has 3 entries */
        stage7s_past_the_table("stage7s_kind_27", o->state, 3);
        break;
    }
}

/* @routine 0CAB:8EF StartSoundedPiece: kind $28. Its record, the sound its number gives, a step of its facing (then facing right);
   then its number's list, cleared at its end.
   @routine 0CAC:2EF StartSoundedPiece
   @routine 0CAC:315 StepOrClearByKind */
void stage7s_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned n = OBJECT_OWN(Stage7sNumbered, o)->number;

    if (o->state == 0) {
        (void)object_load_record(slot);
        sound_play(stage7s_sounded_sound(n));
        o->vx = stage7s_sounded_vx(o->facing_left);   /* a state-0 start of an emptied slot: vx 0 before */
        object_apply_velocity_x(slot);
        o->facing_left = 0;
        return;
    }
    if (object_play_list(slot, stage7s_sounded_list(n)) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/* @routine 0CAC:3C1 StartScatteringPiece: kind $29. Its record, a random first step, then random speeds; then its list (cleared at
   its end) and it moves.
   @routine 0CAC:45C StepMoveOrClear */
void stage7s_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->vx = stage7s_shard_step(next_random(&g.random) & 0x07u);
        o->vy = stage7s_shard_step(next_random(&g.random) & 0x07u);
        object_apply_velocity(slot);
        o->vx = stage7s_shard_vx(next_random(&g.random) & 0x07u);
        o->vy = stage7s_shard_vy(next_random(&g.random) & 0x07u);
        return;
    }
    if (object_play_list(slot, stage7s_list(S7_LIST_SHARD)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity(slot);
}

/* ---- kind $2A: the hunter ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;
    uint8_t angle;                      /* the angle it orbits the boss at */
    uint8_t turn;                       /* its angle's step */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t latched;                    /* 1 once it has met its mark */
} Stage7sHunter;
OBJECT_OWN_FITS(Stage7sHunter);

/* @routine 0CAC:60A: slot $16 is put $30 out from the boss along its angle. Latched, or once within 8 pixels of it, it orbits there
   (its touch hurts: 2, worth $12, damage row 1); else it heads for it. */
static void hunter_step(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sHunter *h = OBJECT_OWN(Stage7sHunter, o);
    Object *mark = &g.objects[MARKER_SLOT];
    bool near = false;

    object_copy_place(BOSS, MARKER_SLOT);
    object_set_velocity_from_angle(mark, h->angle, 0x3000);
    object_apply_velocity(MARKER_SLOT);
    if (h->latched == 0) {
        uint16_t dx = (uint16_t)(object_px_x(o) - object_px_x(mark) + 8u);
        uint16_t dy = (uint16_t)(object_px_y(o) - object_px_y(mark) + 8u);

        near = dx < 0x10u && dy < 0x10u;
    }
    if (h->latched != 0 || near) {
        o->touch_hit = 2;
        o->touch_value = 0x12;
        o->damage_row = 1;
        h->latched = 1;
        object_copy_place(BOSS, slot);
        object_set_velocity_from_angle(o, h->angle, 0x3000);
        object_apply_velocity(slot);
        return;
    }
    object_set_velocity_from_angle(o, angle_between(object_px_x(o), object_px_y(o), object_px_x(mark), object_px_y(mark)),
                                   h->speed);
    object_apply_velocity(slot);
}

/* @routine 0CAC:59D JumpByStateTable0CAC59D: kind $2A. Its record, a random angle and turn, at a random X below the screen, a wait of
   $C0; it hunts its mark, turning; after the wait it flies at the player and goes on.
   @routine 0CAC:5B5 StartFallingSpark
   @routine 0CAC:5E5 TrackThenAimAtPlayer */
void stage7s_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sHunter *h = OBJECT_OWN(Stage7sHunter, o);
    const Object *player = &g.objects[0];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        h->angle = next_random(&g.random);
        h->turn = stage7s_hunter_turn(next_random(&g.random) & 0x03u);
        h->speed = whole_pixels(h->turn);     /* the table's byte is both its angle step and its whole pixels a frame */
        object_set_px_x(o, next_random(&g.random));    /* screen 0, then the low byte: the whole pixel */
        object_set_px_y(o, 0x0100);
        h->wait = 0xC0;
        break;
    case 1:
        hunter_step(slot);
        h->angle = (uint8_t)(h->angle + h->turn);
        if (--h->wait != 0)
            break;
        object_set_velocity_from_angle(o, angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player)),
                                       h->speed);
        o->state++;
        break;
    case 2:
        object_apply_velocity(slot);
        break;
    default:                            /* the table at $BDAF has 3 entries */
        stage7s_past_the_table("stage7s_kind_2a", o->state, 3);
        break;
    }
}

/* ---- kinds $2B and $2C: the rings about the screen's middle ---- */

#define RING_LEAVES_AT_SPEED 0x5000u    /* kind $2B flies off once its speed (8.8) is this or more */

typedef OBJECT_OWN_VIEW {
    uint16_t speed;                     /* 8.8 */
    uint8_t angle;
    uint8_t wait;
} Stage7sRing;
OBJECT_OWN_FITS(Stage7sRing);

/* @routine 0CAC:6C3 JumpByStateTable0CAC6C3: kind $2B. Its record, a wait of $80 and an angle by its start argument; then from X
   $80, Y $70 it spirals out, its speed growing $80 a frame and its angle turning one, until its speed passes $50, when it flies off
   at 4 along its angle turned half round.
   @routine 0CAC:6DD StartFromTable
   @routine 0CAC:703 OrbitThenLeave
   @routine 0CAC:6FA CountdownNextStateD */
void stage7s_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sRing *r = OBJECT_OWN(Stage7sRing, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        r->wait = 0x80;
        r->angle = (uint8_t)(stage7s_ring_angle(o->start_arg) - 0xA0u);
        break;
    case 1:
        if (--r->wait == 0)
            o->state++;
        break;
    case 2:
        (void)object_play_list(slot, stage7s_ring_list(o->start_arg));
        set_place(o, 0x0080, 0x0070);
        object_set_velocity_from_angle(o, r->angle, r->speed);
        object_apply_velocity(slot);
        r->speed = (uint16_t)(r->speed + 0x0080u);
        r->angle++;
        if (r->speed < RING_LEAVES_AT_SPEED)
            break;
        object_set_velocity_from_angle(o, (uint8_t)(r->angle + 0x80u), 0x0400);
        o->state++;
        break;
    case 3:
        object_apply_velocity(slot);
        break;
    default:                            /* the table at $BED5 has 4 entries */
        stage7s_past_the_table("stage7s_kind_2b", o->state, 4);
        break;
    }
}

/* @routine 0CAC:7BE JumpByStateTable0CAC7BE: kind $2C. Its record, $50 out from X $80, Y $70 along the angle its number gives; it plays
   its list until the boss's step is 4; then it spirals in, its distance falling and its angle turning one a frame, and goes.
   @routine 0CAD:00D ListByWorkDThenSlot16_0CAD
   @routine 0CAD:03A CircleFromCentre0CAD
   @routine 0CAC:7D6 LoadOnCircle0CAC */
void stage7s_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage7sOrbiter *r = OBJECT_OWN(Stage7sOrbiter, o);
    unsigned n = r->number;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        set_place(o, 0x0080, 0x0070);
        r->angle = stage7s_orbit_angle(n);
        r->wait = 0x50;
        object_set_velocity_from_angle(o, r->angle, 0x5000);
        object_apply_velocity(slot);
        break;
    case 1:
        (void)object_play_list(slot, stage7s_orbit_list(n));
        if (g.objects[BOSS].substate == 4)
            o->state++;
        break;
    case 2:
        set_place(o, 0x0080, 0x0070);
        object_set_velocity_from_angle(o, r->angle, whole_pixels(r->wait));
        object_apply_velocity(slot);
        r->angle++;
        if (--r->wait == 0)
            object_clear(slot);
        break;
    default:                            /* the table at $BFD0 has 3 entries */
        stage7s_past_the_table("stage7s_kind_2c", o->state, 3);
        break;
    }
}

/* @routine 0CAD:066 SparkPop0CAD: kind $2D. Its record and a random step, then a Y speed of -2; its list, moving up, cleared at its
   end. */
void stage7s_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        /* an emptied slot: both speeds 0 before; a step of ((random & $1F) - $10) whole pixels each */
        o->vx = (int16_t)(((next_random(&g.random) & 0x1Fu) - 0x10u) * 0x100);
        o->vy = (int16_t)(((next_random(&g.random) & 0x1Fu) - 0x10u) * 0x100);
        object_apply_velocity(slot);
        o->vy = (int16_t)0xFE00;
        return;
    }
    if (object_play_list(slot, stage7s_list(S7_LIST_SPARK)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity_y(slot);
}
