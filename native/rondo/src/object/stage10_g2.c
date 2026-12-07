/*
 * stage10_g2.c: stage 10's kinds $2F (the walking shooter), $30 (its shot), $31 and $32 (the drifting background pieces), $33 (the
 * rising waver), $34 (its starter), $36 (the boss's segments) and $37 (the crossing flyer), the objects' overlay at sector 1019 (the
 * table at $AB77). Written from the reference C (src/rondo/object: checked_jump_b.c, jump_tables_b.c, hit_checks_b.c, calls_b.c,
 * calls_b6.c, calls_b7.c, calls_b10.c, calls_b15.c, calls_b16.c, calls_b20.c, calls_b23.c, calls_b29.c, calls_b31.c, calls_b32.c,
 * calls_b37.c, calls_b40.c, calls_b41.c, stage0a_objects_c.c, leaf_b3.c), and from the overlay's bytes where the reference C has no
 * routine (the walker's BounceAtWalls at $AB3A is the bytes of stage 6's, 0A9A:33A).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage10_g2_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage10_g2.h"
#include "player/player.h"
#include "player/player_terrain.h"

#define HIT_DEAD 0x80u                  /* hit_status bit 7: the object has been hit dead */
#define ATTR_FRONT 0x10u                /* sprite_attr bit 4 */
#define SLOT_FIRST_FREE 0x30u           /* FindFreeSlotFrom30: slots $30 to $3F */
#define SLOT_END_FREE 0x40u

/* A free slot of $30 to $3F, emptied; -1 when there is none. */
static int free_slot(void)
{
    return object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
}

/* A state or substate the routine has no handler for stops the run with a message. */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u has no handler (the table has entries up to %u)\n", routine, what, value, limit);
    exit(1);
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 1020:23E MoveWithScrollY1020
 * WHAT IT DOES: Adds this frame's scroll speed along Y (a signed byte of whole pixels) to the object's Y pixel; the fraction stays.
 * WAITS: no.
 */
static void move_with_scroll_y(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_set_px_y(o, (uint16_t)(object_px_y(o) + g.speed_y[0]));
}

/* ======================================== kind $2F: the walking shooter ======================================== */

/* Kind $2F's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames it waits before it fires (counted down while it stands) */
    uint8_t cycle;                      /* counted on each time it picks its next act, the low three bits the pick */
} Stage10Shooter;
OBJECT_OWN_FITS(Stage10Shooter);

enum ShooterState { SHOOTER_LOAD, SHOOTER_FACE, SHOOTER_WALK, SHOOTER_FIRE, SHOOTER_ROW };
enum ShooterFire { FIRE_PICK, FIRE_TWICE, FIRE_END, FIRE_FRAME };

#define SHOOTER_HIT_SOUND 0xDD
#define SHOOTER_LOAD_WAIT 0x40
#define SHOOTER_FRAME_STAND 0x74
#define SHOOTER_NEAR 0x50u              /* it walks toward the player from this near */
#define SHOOTER_FAR 0x5Cu               /* it stops walking when the player is this far */
#define SHOOTER_STOP_WAIT 0x10
#define SHOOTER_WALK_HEIGHT 6           /* the probe height of its walk */
#define SHOT_KIND 0x30
#define SHOT_SOUND 0x06
#define ROW_KIND 0x25
#define ROW_PIECES 8
#define ROW_FRAME_BASE 0x8C

/* Kind $25's own state, the one place (work_e) this kind sets it: the frame its start argument counts up from. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;
    uint8_t frame_base;                 /* work_e */
} Stage10RowPiece;
OBJECT_OWN_FITS(Stage10RowPiece);

/*
 * @routine 101C:2AE HitSoundToState4_101C
 * WHAT IT DOES: Once hit: sound $DD and state 4.
 * WAITS: no.
 */
static void shooter_hit(Object *o)
{
    if ((o->hit_status & HIT_DEAD) == 0)
        return;
    sound_play(SHOOTER_HIT_SOUND);
    o->state = SHOOTER_ROW;
}

/*
 * @routine 101C:2C0 HitBoxSizeByFrame101C
 * WHAT IT DOES: Gives the object the hit box size of its frame, from $74 on.
 * WAITS: no.
 */
static void shooter_box(Object *o)
{
    Stage10G2Box box = stage10_g2_shooter_box(o->frame);

    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 101C:374 ToState3_101C
 * WHAT IT DOES: Puts the object in state 3, substate 0.
 * WAITS: no.
 */
static void shooter_to_fire(Object *o)
{
    o->state = SHOOTER_FIRE;
    o->substate = 0;
}

/*
 * @routine 101C:36F CountWorkFThenState3_101C
 * @routine 101C:37D CountDownWorkF101C
 * WHAT IT DOES: Counts its wait down; when it is already 0, state 3.
 * WAITS: no.
 */
static void shooter_count_wait(Object *o, Stage10Shooter *s)
{
    if (s->wait != 0) {
        s->wait--;
        return;
    }
    shooter_to_fire(o);
}

/*
 * @routine 101C:307 LoadThenSet101C_307
 * WHAT IT DOES: State 0: loads its record, then its wait is $40.
 * WAITS: no.
 */
static void shooter_load(unsigned slot, Stage10Shooter *s)
{
    (void)object_load_record(slot);
    s->wait = SHOOTER_LOAD_WAIT;
}

/*
 * @routine 101C:310 FacePlayerNextIfNear101C
 * WHAT IT DOES: State 1: it faces the player (bit 0 of his side); with him less than $50 away along X it goes on to state 2, else
 * its wait counts down and at 0 it goes to state 3.
 * WAITS: no.
 */
static void shooter_face(unsigned slot, Object *o, Stage10Shooter *s)
{
    o->facing_left = object_left_of_player(slot);
    if (object_distance_x(slot).distance >= SHOOTER_NEAR) {
        shooter_count_wait(o, s);
        return;
    }
    o->state++;
}

/*
 * @routine 101C:326 WalkOnFrameChange101C
 * WHAT IT DOES: State 2: plays its walking list; on each new frame takes the X speed its facing gives and moves across, turning at a
 * ledge or wall (the walker's BounceAtWalls, probe height 6), at which it goes to state 3; once the player is $5C or more away it
 * shows frame $74, waits $10 and goes back to state 1.
 * WAITS: no.
 */
static void shooter_walk(unsigned slot, Object *o, Stage10Shooter *s)
{
    if (object_play_list(slot, stage10_g2_shooter_walk_list()) != FRAME_CHANGED)
        return;
    o->vx = stage10_g2_shooter_walk_vx(o->facing_left);
    if (object_bounce_at_walls(slot, SHOOTER_WALK_HEIGHT)) {
        shooter_to_fire(o);
        return;
    }
    if (object_distance_x(slot).distance >= SHOOTER_FAR) {
        o->frame = SHOOTER_FRAME_STAND;
        s->wait = SHOOTER_STOP_WAIT;
        o->state--;
    }
}

/*
 * @routine 101C:44D SpawnAtStep101C
 * WHAT IT DOES: At animation step `step`: sound 6 and a kind $30 object at its place with its facing and start argument `arg`.
 * WAITS: no.
 */
static void shooter_spawn_at_step(unsigned slot, uint8_t step, uint8_t arg)
{
    Object *o = &g.objects[slot];
    int to;

    if (o->anim_step != step)
        return;
    sound_play(SHOT_SOUND);
    to = free_slot();
    if (to < 0)
        return;
    object_start_at_place(SHOT_KIND, slot, (unsigned)to);
    g.objects[to].facing_left = o->facing_left;
    g.objects[to].start_arg = arg;
}

/*
 * @routine 101C:39B PickNextSubstate101C
 * WHAT IT DOES: Fire substate 0: its animation restarts; off the first screen across it goes back to state 1 standing ($BC87); not
 * standing (frame $74) it goes to the next substate; standing, its substate and wait come from the cycle's pick and the cycle counts on.
 * WAITS: no.
 */
static void shooter_pick(Object *o, Stage10Shooter *s)
{
    unsigned pick;

    restart_animation(o);
    if (object_x_screen(o) != 0) {
        o->frame = SHOOTER_FRAME_STAND;
        o->state = SHOOTER_FACE;
        o->substate = 0;
        return;
    }
    if (o->frame != SHOOTER_FRAME_STAND) {
        o->substate++;
        return;
    }
    pick = s->cycle & 0x07u;
    o->substate = stage10_g2_shooter_pick_substate(pick);
    s->wait = stage10_g2_shooter_pick_wait(pick);
    s->cycle++;
}

/*
 * @routine 101C:3DA ListSpawnTwice101C
 * WHAT IT DOES: Fire substate 1: plays its list; on each new frame spawns a shot at step 3 (argument 1) and at step $18 (argument 0).
 * WAITS: no.
 */
static void shooter_fire_twice(unsigned slot)
{
    if (object_play_list(slot, stage10_g2_shooter_fire_twice_list()) != FRAME_CHANGED)
        return;
    shooter_spawn_at_step(slot, 0x03, 0x01);
    shooter_spawn_at_step(slot, 0x18, 0x00);
}

/*
 * @routine 101C:46F ListSpawnOrEnd101C
 * WHAT IT DOES: Fire substate 2: plays its list; at its end frame $74 and state 1 (substate 0); on each new frame a shot at step 8
 * (argument 0).
 * WAITS: no.
 */
static void shooter_fire_end(unsigned slot, Object *o)
{
    FrameStep step = object_play_list(slot, stage10_g2_shooter_fire_end_list());

    if (step == FRAME_LIST_ENDED) {
        o->frame = SHOOTER_FRAME_STAND;
        o->state = SHOOTER_FACE;
        o->substate = 0;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    shooter_spawn_at_step(slot, 0x08, 0x00);
}

/*
 * @routine 101C:4C6 ListSpawnOrFrame101C
 * WHAT IT DOES: Fire substate 3: plays its list; at its end frame $74 and state 1 (substate 0); on each new frame a shot at step 3
 * (argument 1).
 * WAITS: no.
 */
static void shooter_fire_frame(unsigned slot, Object *o)
{
    FrameStep step = object_play_list(slot, stage10_g2_shooter_fire_frame_list());

    if (step == FRAME_LIST_ENDED) {
        o->frame = SHOOTER_FRAME_STAND;
        o->state = SHOOTER_FACE;
        o->substate = 0;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    shooter_spawn_at_step(slot, 0x03, 0x01);
}

/*
 * @routine 101C:504 StartRowThenClear101C
 * WHAT IT DOES: State 4 (once hit): starts eight kind $25 objects at its place, numbered 0 to 7 in their start arguments, with its
 * facing and a frame base of $8C (fewer when no slot is free), then clears itself.
 * WAITS: no.
 */
static void shooter_row(unsigned slot, Object *o)
{
    for (unsigned i = 0; i < ROW_PIECES; i++) {
        int to = free_slot();
        Object *p;

        if (to < 0)
            break;
        object_start_at_place(ROW_KIND, slot, (unsigned)to);
        p = &g.objects[to];
        p->facing_left = o->facing_left;
        p->start_arg = (uint8_t)i;
        OBJECT_OWN(Stage10RowPiece, p)->frame_base = ROW_FRAME_BASE;
    }
    object_clear(slot);
}

/*
 * @routine 101C:289 CheckedJump101C289
 * WHAT IT DOES: Kind $2F. Each frame its count goes on, a hit sends it to state 4, its hit box takes its frame's size, then its state's
 * code: 0 it loads, 1 it faces the player and waits or goes to walk, 2 it walks toward him, 3 it picks and plays a firing act by its
 * substate (0 pick, 1 to 3 the three lists, each starting kind $30 shots), 4 it throws eight kind $25 pieces and goes.
 * WAITS: no.
 */
void stage10_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10Shooter *s = OBJECT_OWN(Stage10Shooter, o);

    shooter_hit(o);
    shooter_box(o);
    switch (o->state) {
    case SHOOTER_LOAD:
        shooter_load(slot, s);
        break;
    case SHOOTER_FACE:
        shooter_face(slot, o, s);
        break;
    case SHOOTER_WALK:
        shooter_walk(slot, o, s);
        break;
    case SHOOTER_FIRE:
        switch (o->substate) {
        case FIRE_PICK:
            shooter_pick(o, s);
            break;
        case FIRE_TWICE:
            shooter_fire_twice(slot);
            break;
        case FIRE_END:
            shooter_fire_end(slot, o);
            break;
        case FIRE_FRAME:
            shooter_fire_frame(slot, o);
            break;
        default:
            /* JumpByPhaseTable101C381's table at $BB93 on the disc: four words ($BB9B $BBDA $BC6F $BCC6, the four handlers), then $089E */
            stop_unhandled("stage10_kind_2f", "fire substate", o->substate, FIRE_FRAME);
        }
        break;
    case SHOOTER_ROW:
        shooter_row(slot, o);
        break;
    default:
        /* CheckedJump101C289's table at $BAA4: five words (states 0 to 4), then $A0BD, which is not a handler of this kind */
        stop_unhandled("stage10_kind_2f", "state", o->state, SHOOTER_ROW);
    }
}

/* ======================================== kind $30: the shot ======================================== */

/* Kind $30's own state (the original's column $34B8). */
typedef OBJECT_OWN_VIEW {
    uint8_t follow;                     /* work_d: frames it follows the player once struck */
} Stage10Shot;
OBJECT_OWN_FITS(Stage10Shot);

enum ShotState { SHOT_LOAD, SHOT_FLY, SHOT_FOLLOW, SHOT_FALL };

#define SHOT_BOX_DX (-0x0C)
#define SHOT_FOLLOW_FRAMES 0x20
#define SHOT_FOLLOW_END_MODE 0x04       /* game sub-mode 4 clears it */
#define SHOT_SCATTER_MASK 0x03   /* it scatters on frames whose wave counter's low two bits are 0 */
#define SHOT_DEBRIS_KIND 0x9B

/*
 * @routine 101C:545 LoadShotByArg101C
 * WHAT IT DOES: State 0: loads its record, hit box X offset $F4; its X speed's high byte by its facing and its Y speed's high byte by
 * its start argument, one step with both, then its X speed by its facing.
 * WAITS: no.
 */
static void shot_load(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    o->hitbox_dx = SHOT_BOX_DX;
    o->vx = stage10_g2_shot_start_vx(o->facing_left);     /* state 0 of a shot started in an emptied slot: both speeds were 0 */
    o->vy = stage10_g2_shot_start_vy(o->start_arg);
    object_apply_velocity(slot);
    o->vx = stage10_g2_shot_vx(o->facing_left);
}

/*
 * @routine 101C:580 FlyUntilHit101C
 * WHAT IT DOES: State 1: it flies along X. Struck dead it takes the X speed its facing gives, no Y speed, its hit box off, in front of
 * the background, and falls (state 3). Hit by the player (a hit taken) its speeds' high bytes are its place less the player's (low
 * bytes), its hit box off, $20 frames to follow him, in front, and the next state.
 * WAITS: no.
 */
static void shot_fly(unsigned slot, Object *o, Stage10Shot *s)
{
    const Object *player = &g.objects[PLAYER_SLOT];

    object_apply_velocity_x(slot);
    if ((o->hit_status & HIT_DEAD) != 0) {
        o->vx = stage10_g2_shot_struck_vx(o->facing_left);
        o->hitbox_on = 0;
        o->vy = 0;
        o->sprite_attr |= ATTR_FRONT;
        o->state = SHOT_FALL;
        return;
    }
    if (o->hit_taken == 0)
        return;
    /* In state 1 the X speed is shot_vx(facing), whose low byte is $80 for both facings ($FA80 and $0580, gen/stage10_g2_data.c shot_vxs[0..1]), and
       the Y speed is the load's whole table step (low byte 0; nothing in state 1 changes it): so both speeds are whole values here. */
    {
        int8_t dx = (int8_t)(object_px_x_in_screen(o) - object_px_x_in_screen(player));
        int8_t dy = (int8_t)(object_px_y_in_screen(o) - object_px_y_in_screen(player));

        o->vx = step_with_fraction(step_with_whole(0, dx), 0x80);
        o->vy = step_with_whole(0, dy);
    }
    o->hitbox_on = 0;
    s->follow = SHOT_FOLLOW_FRAMES;
    o->sprite_attr |= ATTR_FRONT;
    o->state++;
}

/*
 * @routine 101C:5DF FollowSlotZeroFor101C
 * WHAT IT DOES: State 2: in game sub-mode 4 it goes; else it is put where the player is, moves by its speeds and goes when its count
 * of $20 frames runs out.
 * WAITS: no.
 */
static void shot_follow(unsigned slot, Stage10Shot *s)
{
    if (g.game_sub_mode == SHOT_FOLLOW_END_MODE) {
        object_clear(slot);
        return;
    }
    object_copy_place(PLAYER_SLOT, slot);
    object_apply_velocity(slot);
    if (--s->follow != 0)
        return;
    object_clear(slot);
}

/*
 * @routine 101C:5F9 FallAndScatter101C
 * WHAT IT DOES: State 3: it falls (gravity with its limit); on every fourth wave count it starts a kind $9B piece at its place with a
 * random X speed of -8 to 7 (whole pixels) and moves it along X once.
 * WAITS: no.
 */
static void shot_fall(unsigned slot)
{
    int to;
    Object *p;

    object_apply_gravity(slot);
    object_apply_velocity(slot);
    if ((g.wave_counter & SHOT_SCATTER_MASK) != 0)
        return;
    to = free_slot();
    if (to < 0)
        return;
    object_start_at_place(SHOT_DEBRIS_KIND, slot, (unsigned)to);
    p = &g.objects[to];
    p->vx = (int16_t)(((int)(next_random(&g.random) & 0x0Fu) - 0x08) * 256);       /* object_find_free emptied the slot: fraction 0 */
    object_apply_velocity_x((unsigned)to);
}

/*
 * @routine 101C:52B JumpByStateTable101C52B
 * WHAT IT DOES: Kind $30. The state's code: 0 it loads, 1 it flies, 2 it follows the player, 3 it falls and scatters pieces.
 * WAITS: no.
 */
void stage10_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10Shot *s = OBJECT_OWN(Stage10Shot, o);

    switch (o->state) {
    case SHOT_LOAD:
        shot_load(slot, o);
        break;
    case SHOT_FLY:
        shot_fly(slot, o, s);
        break;
    case SHOT_FOLLOW:
        shot_follow(slot, s);
        break;
    case SHOT_FALL:
        shot_fall(slot);
        break;
    default:
        /* JumpByStateTable101C52B's table at $BD3D: four words (states 0 to 3), then $D220, which is not a handler of this kind */
        stop_unhandled("stage10_kind_30", "state", o->state, SHOT_FALL);
    }
}

/* ======================================== kinds $31 and $32: the drifting background pieces ======================================== */

/* Kind $31's own state (the original's column $34B8). */
typedef OBJECT_OWN_VIEW {
    uint8_t pick;                       /* work_d: its slot's low two bits, which pick its X speed */
} Stage10Drifter;
OBJECT_OWN_FITS(Stage10Drifter);

#define DRIFT_ATTR 0x10
#define DRIFT_FLIP 0x80
#define DRIFT_FIRST_SLOT 0x48u          /* the slot its Y table starts at */
#define DRIFT_WRAP_FROM (-0x100)        /* it wraps from X pixel $FF00 (screen $FF) up to $FF7F ... */
#define DRIFT_WRAP_BEFORE (-0x80)       /* ... the low byte under $80 */
#define DRIFT_WRAP_TO 0x01              /* to screen 1 */
#define DRIFT_PIECES 8
#define DRIFT_KIND 0xB1                 /* kind $31 with bit 7 set: the same handler through the table's wrap */
#define DRIFT_START_Y 0x80
#define DRIFT_SCROLL_MASK 0x0Fu

/*
 * @routine 1020:1EA DriftingBackground1020
 * WHAT IT DOES: Kind $31 (and $B1). State 0: its record, attribute $10, flip $80, its pick its slot's low two bits, its Y low byte by
 * its slot less $48. After: with start argument 0 it takes its X speed by its pick and moves along X; it moves with the scroll on Y;
 * at X screen $FF with the low byte under $80 it wraps to screen 1.
 * WAITS: no.
 */
void stage10_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10Drifter *d = OBJECT_OWN(Stage10Drifter, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_attr = DRIFT_ATTR;
        o->sprite_flip = DRIFT_FLIP;
        d->pick = (uint8_t)(slot & 0x03u);
        /* B: the drifter was made by the stream or by kind $32 (screen 0, fraction 0 there); only the place within the screen is set. */
        object_set_px_y_in_screen(o, stage10_g2_drift_y((uint8_t)(slot - DRIFT_FIRST_SLOT)));
        return;
    }
    if (o->start_arg == 0) {
        o->vx = stage10_g2_drift_vx(d->pick);
        object_apply_velocity_x(slot);
    }
    move_with_scroll_y(slot);
    if (object_px_x_signed(o) < DRIFT_WRAP_FROM || object_px_x_signed(o) >= DRIFT_WRAP_BEFORE)
        return;
    object_set_x_screen(o, DRIFT_WRAP_TO);     /* screen $FF becomes screen 1, the place within it and the fraction kept */
}

/*
 * @routine 1020:190 StartSixDrifting1020
 * WHAT IT DOES: Kind $32. Empties its slot and the seven after it and starts a kind $B1 piece in each at Y low $80, the X place the
 * table gives for it (a word each) less the scroll's X low nibble (the low byte alone), with its own start argument; its own slot is
 * the last, and it runs that piece at once.
 * WAITS: no.
 */
void stage10_kind_32(unsigned slot)
{
    uint8_t arg = g.objects[slot].start_arg;
    unsigned scroll_low = scroll_px_in_screen(g.scroll_x[0]) & DRIFT_SCROLL_MASK;

    for (int i = DRIFT_PIECES - 1; i >= 0; i--) {
        unsigned piece = slot + (unsigned)i;
        Object *p;

        object_clear(piece);
        p = &g.objects[piece];
        p->kind = DRIFT_KIND;
        object_set_px_y(p, DRIFT_START_Y);      /* the slot was just emptied: Y screen 0 and fraction 0 */
        object_set_px_x(p, stage10_g2_drift_place((unsigned)i));
        p->start_arg = arg;
        /* B: the piece's X was just set whole from the table's place; the scroll's low nibble comes off its place within that place's screen (a wrap stays in the screen). */
        object_add_px_x_in_screen(p, -(int)scroll_low);
    }
    stage10_kind_31(slot);
}

/* ======================================== kinds $33 and $34: the rising waver and its starter ======================================== */

/* Kind $33's own state (the original's columns $34B8 to $36C8). Kind $34 sets `pick` and `mode` when it starts one. */
typedef OBJECT_OWN_VIEW {
    uint16_t angle;                     /* work_d (high) and work_e (low): the angle its X speed waves by */
    uint8_t list;                       /* work_f: the number of its frame list */
    uint8_t pick;                       /* work_g: the starter's count, its low three bits pick its list, place and angle step */
    uint8_t mode;                       /* work_h: the starter's low nibble; 0 it clears itself on a solid tile; bit 0 it waits to rise past Y $58 */
    uint16_t step;                      /* work_i (low) and work_j (high): the angle's step */
} Stage10Waver;
OBJECT_OWN_FITS(Stage10Waver);

#define WAVER_FLIP 0x80
#define WAVER_Y 0xDC
#define WAVER_TILE_BELOW 0x10u          /* the tile it reads is this far under its Y low byte */
#define WAVER_RISE_Y 0x58u              /* bit 0 of its mode ends when it is above this */
#define WAVER_CLEAR_FROM 0x30u          /* on a screen past the first it goes with its X low byte from $30 to $CF */
#define WAVER_CLEAR_TO 0xD0u
#define WAVER_VX (-0x0140)
#define WAVER_VY (-0x01C0)
#define WAVER_SWAY 0x0020u              /* its sway's amplitude: $20 times the angle's sine, in 8.8 */

/*
 * @routine 1020:0BD DriftUpWavingUntilTile1020
 * WHAT IT DOES: With its mode 0 it clears itself when the map $10 under it (its X low byte, its Y low byte plus $10, the Y screen
 * 0 only) is not 0; with mode bit 0 set and its Y above $58 on the first screen down, its mode is 0 and its flip $80. It clears itself
 * at a negative Y, or at an X screen past the first with the low byte $30 to $CF. Else it plays its list, moves along X by $FEC0 and
 * with the scroll on Y, then by an X speed of $20 times the sine of the angle's high byte and a Y speed of $FE40, and the angle
 * takes its step.
 * WAITS: no.
 */
static void waver_drift(unsigned slot, Object *o, Stage10Waver *w)
{
    if (w->mode == 0) {
        uint16_t below = (uint16_t)(object_px_y(o) + WAVER_TILE_BELOW);

        /* the reference (1020:0BD) adds $10 to Y's low byte and the carry to its high byte, and reads the tile only when that sum is 0:
           that is the 16-bit Y plus $10 being under $100, and the tile row is the low byte of the sum */
        if (below < 0x100u && stage_tile_read(object_px_x_in_screen(o), below).answer != 0) {
            object_clear(slot);
            return;
        }
    }
    if ((w->mode & 0x01u) != 0 && object_y_screen(o) == 0 && object_px_y_in_screen(o) < WAVER_RISE_Y) {
        w->mode = 0;
        o->sprite_flip = WAVER_FLIP;
    }
    if (object_above_screen(o)) {
        object_clear(slot);
        return;
    }
    if (object_px_x(o) >= 0x100u && object_px_x_in_screen(o) < WAVER_CLEAR_TO && object_px_x_in_screen(o) >= WAVER_CLEAR_FROM) {
        object_clear(slot);
        return;
    }
    (void)object_play_list(slot, stage10_g2_waver_list(w->list));
    o->vx = WAVER_VX;
    object_apply_velocity_x(slot);
    move_with_scroll_y(slot);
    o->vx = scale_by_sine((uint8_t)step_whole((int16_t)w->angle), WAVER_SWAY);
    o->vy = WAVER_VY;
    object_apply_velocity(slot);
    w->angle = (uint16_t)(w->angle + w->step);
}

/*
 * @routine 1020:063 StartAtOffsetByWorkG1020
 * WHAT IT DOES: Kind $33 (and $B3). State 0: its record, flip $80 when its mode's bit 0 is clear; by the low three bits of its pick its
 * list number, its Y low byte $DC, an X offset added to its place and its angle's step from the tables; then a step of its list
 * (no drift that frame). Other states: its drift.
 * WAITS: no.
 */
void stage10_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10Waver *w = OBJECT_OWN(Stage10Waver, o);
    unsigned pick;

    if (o->state != 0) {
        waver_drift(slot, o, w);
        return;
    }
    (void)object_load_record(slot);
    if ((w->mode & 0x01u) == 0)
        o->sprite_flip = WAVER_FLIP;
    pick = w->pick & 0x07u;
    w->list = stage10_g2_waver_list_number(pick);
    /* B: the stream gave its Y screen (kept); only the place within it is set; its fraction is the stream's 0. */
    object_set_px_y_in_screen(o, WAVER_Y);
    object_set_px_x(o, (uint16_t)(object_px_x(o) + (uint16_t)stage10_g2_waver_offset(pick)));
    w->step = stage10_g2_waver_step(pick);
    (void)object_play_list(slot, stage10_g2_waver_list(w->list));     /* JSR $40A8, RTS (1020:0B8): its list only, no drift */
}

/* Kind $34's own state (the original's columns $34B8 to $3568). */
typedef OBJECT_OWN_VIEW {
    uint8_t delay;                      /* work_d: frames before it starts the next piece */
    uint8_t mode;                       /* work_e: the start argument's low nibble, which the pieces take */
    uint8_t started;                    /* work_f: pieces started, which the pieces take */
} Stage10Starter;
OBJECT_OWN_FITS(Stage10Starter);

#define STARTER_SUB_MODE 0x03           /* in this game sub-mode it does nothing */
#define STARTER_PIECE_KIND 0xB3         /* kind $33 with bit 7 set */
#define STARTER_DELAY_BASE 0x10

/*
 * @routine 1020:047 StartCopyOfWorks1020_047
 * WHAT IT DOES: Starts a kind $B3 object at its place in a free slot from $30 (emptied), its pick its started count and its mode its
 * mode. True when it did.
 * WAITS: no.
 */
static bool starter_start_piece(unsigned slot, const Stage10Starter *r)
{
    int to = free_slot();
    Stage10Waver *w;

    if (to < 0)
        return false;
    object_start_at_place(STARTER_PIECE_KIND, slot, (unsigned)to);
    w = OBJECT_OWN(Stage10Waver, &g.objects[to]);
    w->pick = r->started;
    w->mode = r->mode;
    return true;
}

/*
 * @routine 101F:7FF RearmInPlay101F
 * WHAT IT DOES: Kind $34. Not in game sub-mode 3. State 0: its record, its delay the start argument's high nibble and its mode its low
 * nibble. After: it moves with the scroll on Y; with its delay 0 it starts a piece and, if it did, its delay is $10 to $1F, its started
 * count goes on and it is done for the frame; else a delay above 0 counts down.
 * WAITS: no.
 */
void stage10_kind_34(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10Starter *r = OBJECT_OWN(Stage10Starter, o);

    if (g.game_sub_mode == STARTER_SUB_MODE)
        return;
    if (o->state == 0) {
        (void)object_load_record(slot);
        r->delay = (uint8_t)(o->start_arg & 0xF0u);
        r->mode = (uint8_t)(o->start_arg & 0x0Fu);
        return;
    }
    move_with_scroll_y(slot);
    if (r->delay == 0 && starter_start_piece(slot, r)) {
        r->delay = (uint8_t)((next_random(&g.random) & 0x0Fu) + STARTER_DELAY_BASE);
        r->started++;
        return;
    }
    if (r->delay != 0)
        r->delay--;
}

/* ======================================== kind $37: the crossing flyer ======================================== */

/* Kind $37's own state (the original's columns $34B8 and $3568). */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* work_d: crossings to make before it goes on ($10 to $13) */
    uint8_t unused_1;
    uint8_t list;                       /* work_f: the number of its frame list */
} Stage10Crosser;
OBJECT_OWN_FITS(Stage10Crosser);

enum CrosserState { CROSS_LOAD, CROSS_RUN, CROSS_TURN };

#define CROSS_FLIP 0x80
#define CROSS_COUNT_BASE 0x10u
#define CROSS_Y_BASE 0x99u              /* its Y low byte: a random 0 to $3F added to $99 */
#define CROSS_SPRITES 0x06

/*
 * @routine 101F:73E CrossFromRandomSide101F
 * WHAT IT DOES: Kind $37. State 0: its record, flip $80; three random bytes: its count $10 to $13, its substate 0 to 3 and its Y low
 * byte $99 to $D8; its facing the substate's bit 0, the X place and X speed that facing gives, sprite set 6; it plays its list. State 1:
 * it plays its list and, each time the list ends with substate bit 1 set, counts down and at 0 its list number and its state go on;
 * it moves along X and with the scroll. State 2: it plays its list; when it ends, its substate's bit 0 and its facing flip, its list
 * is 0 and it goes back a state; else its X speed takes the step the substate's bit 0 gives, and it moves along X and with the scroll.
 * WAITS: no.
 */
void stage10_kind_37(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10Crosser *c = OBJECT_OWN(Stage10Crosser, o);
    FrameStep step;

    if (o->state == CROSS_LOAD) {
        unsigned side;

        (void)object_load_record(slot);
        o->sprite_flip = CROSS_FLIP;
        c->count = (uint8_t)((next_random(&g.random) & 0x03u) + CROSS_COUNT_BASE);
        o->substate = (uint8_t)(next_random(&g.random) & 0x03u);
        /* B: the stream gave its Y screen (kept); only the place within it is set; its fraction is the stream's 0. */
        object_set_px_y_in_screen(o, (uint8_t)((next_random(&g.random) & 0x3Fu) + CROSS_Y_BASE));
        side = o->substate & 0x01u;
        o->facing_left = (uint8_t)side;
        object_set_px_x(o, stage10_g2_cross_x(side));
        o->vx = stage10_g2_cross_vx(side);
        o->sprite_set = CROSS_SPRITES;
        (void)object_play_list(slot, stage10_g2_waver_list(c->list));
        return;
    }
    step = object_play_list(slot, stage10_g2_waver_list(c->list));
    if (o->state == CROSS_RUN) {
        if (step == FRAME_LIST_ENDED && (o->substate & 0x02u) != 0) {
            if (--c->count == 0) {
                c->list++;
                o->state++;
            }
        }
        object_apply_velocity_x(slot);
        move_with_scroll_y(slot);
        return;
    }
    if (step == FRAME_LIST_ENDED) {
        o->substate = (uint8_t)((o->substate ^ 0x01u) & 0x01u);
        o->facing_left ^= 0x01u;
        c->list = 0;
        o->state--;
        return;
    }
    o->vx = (int16_t)((uint16_t)o->vx + (uint16_t)stage10_g2_cross_step(o->substate & 0x01u));
    object_apply_velocity_x(slot);
    move_with_scroll_y(slot);
}

/* ======================================== kind $36: the boss's segments ======================================== */

/* Kind $36's own state (the original's columns $34B8 to $3828). Slot $11 is the master: it signals which segment (by start
   argument) is to come down; the others carry out the signal. */
typedef OBJECT_OWN_VIEW {
    uint8_t heading;                    /* work_d: the angle it flies along */
    uint16_t speed;                     /* work_e (high) and work_f (low): its speed while it homes */
    uint8_t point;                      /* work_g: which of eight points it circles toward */
    uint8_t count;                      /* work_h: frames left on the point it circles toward */
    uint8_t timer;                      /* work_i: the master's frames to its next signal */
    uint8_t wait;                       /* work_j: frames left of its gate's shutting or its homing */
    uint8_t swell;                      /* work_k: the phase its circling speed swells by */
    uint8_t step;                       /* work_l: the master's step in the signal table */
    int8_t signal;                      /* work_m: the master's signal (-1 none, else the start argument that is to come down) */
    uint8_t brought_down;               /* work_n: 1 once the master is hit: it rises instead of falling */
} Stage10Segment;
OBJECT_OWN_FITS(Stage10Segment);

enum SegmentState { SEG_LOAD, SEG_GATE, SEG_CIRCLE, SEG_HOME, SEG_FALL };

#define SEG_MASTER 0x11u
#define SEG_LAST_BROUGHT 0x1Eu          /* one past the last slot the master brings down: $12 to $1D */
#define SEG_KIND 0x36
#define SEG_TIMER_FIRST 0xA0
#define SEG_TIMER_CYCLE 0xE0
#define SEG_SIGNALS 0x0Eu               /* its signal table's length */
#define SEG_NO_SIGNAL (-1)
#define SEG_MASTER_DAMAGE_ROW 0x03
#define SEG_HIT_SOUND 0xDE
#define SEG_GATE_SCREEN 0x04
#define SEG_GATE_SOUND 0x57
#define SEG_GATE_FRAME 0x9C
#define SEG_GATE_WAIT 0x20
#define SEG_GATE_HITBOX 0x02
#define SEG_SIGNAL_Y 0x40               /* it goes on when above this Y low byte (or off the top) */
#define SEG_CIRCLE_SPEED 0x00C0u        /* its circling speed's base (times the cosine of the swell), and what is added */
#define SEG_CIRCLE_ADD 0x0120u
#define SEG_CIRCLE_TURN 0x02
#define SEG_CIRCLE_COUNT_BASE 0x40u
#define SEG_HOME_START_SPEED 0x0100u
#define SEG_HOME_SPEED_STEP 0x0006u
#define SEG_HOME_WAIT 0x60
#define SEG_HOME_TURN 0x01
#define SEG_HOME_OFFSET_Y 0x0010u
#define SEG_FALL_STEP 0x0020u
#define SEG_FALL_SCREEN 6u              /* the scroll limit's screen along X when the master falls off */
#define SEG_PIECE_KIND_ARG 0x9B
#define SEG_PIECE_KIND_MASTER 0x9C

/*
 * @routine 101C:790 CycleWhileUnderState2_101C
 * WHAT IT DOES: The master (start argument 0), from state 2: its signal is $FF; every $E0 frames it names the next of 14 segments from
 * the table (at once again, in 1 frame, when slot $11 plus that number is not kind $36), its step wrapping at $0E.
 * WAITS: no.
 */
static void segment_cycle(Object *o, Stage10Segment *s)
{
    uint8_t which;

    if (o->start_arg != 0 || o->state < SEG_CIRCLE)
        return;
    s->signal = SEG_NO_SIGNAL;
    if (--s->timer != 0)
        return;
    s->timer = SEG_TIMER_CYCLE;
    which = stage10_g2_signal_slot(s->step);
    s->signal = which;
    if (g.objects[(uint8_t)(which + SEG_MASTER)].kind != SEG_KIND)
        s->timer = 1;
    s->step++;
    if (s->step >= SEG_SIGNALS)
        s->step = 0;
}

/*
 * @routine 101C:7E0 HitBringDownSlots101C
 * WHAT IT DOES: Under state 4, once hit: slot $11 plays sound $DE and the music fades ($FE) and marks slots $12 to $1D hit (a hit
 * taken of 5, brought down 1); the object stops, its hit box off, state 4.
 * WAITS: no.
 */
static void segment_hit(unsigned slot, Object *o)
{
    if (o->state >= SEG_FALL || (o->hit_status & HIT_DEAD) == 0)
        return;
    if (slot == SEG_MASTER) {
        sound_play(SEG_HIT_SOUND);
        sound_fade_music();
        for (unsigned other = SEG_MASTER + 1u; other != SEG_LAST_BROUGHT; other++) {
            g.objects[other].hit_taken = 0x05;
            OBJECT_OWN(Stage10Segment, &g.objects[other])->brought_down = 1;
        }
    }
    o->hitbox_on = 0;
    o->vx = 0;
    o->vy = 0;
    o->state = SEG_FALL;
    o->substate = 0;
}

/*
 * @routine 101D:025 LoadSegmentByArg101D
 * WHAT IT DOES: State 0: with the object left of the player it goes (it is for one side only); else its record, its swell its start
 * argument times 16, its timer $A0, its hit box from the table by its start argument, and slot $11's damage row 3.
 * WAITS: no.
 */
static void segment_load(unsigned slot, Object *o, Stage10Segment *s)
{
    Stage10G2SegmentBox box;

    if (object_left_of_player(slot) != 0) {
        object_clear(slot);
        return;
    }
    (void)object_load_record(slot);
    s->swell = (uint8_t)(o->start_arg << 4);
    s->timer = SEG_TIMER_FIRST;
    box = stage10_g2_segment_box(o->start_arg);
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    g.objects[SEG_MASTER].damage_row = SEG_MASTER_DAMAGE_ROW;
}

/*
 * @routine 101D:09D GateOnScreen4_101D
 * WHAT IT DOES: State 1. Substate 0: waits for the scroll to be on screen 4, then shuts the way behind (sound $57, the scroll's start
 * screen 4), shows frame $9C plus its start argument in front and waits $20. Then: when the wait ends its hit box is 2, its attribute 0
 * and state 2.
 * WAITS: no.
 */
static void segment_gate(Object *o, Stage10Segment *s)
{
    if (o->substate == 0) {
        if (g.x_hi_screen[0] != SEG_GATE_SCREEN)
            return;
        sound_play(SEG_GATE_SOUND);
        g.scroll_x_min_screen = SEG_GATE_SCREEN;
        o->frame = (uint8_t)(o->start_arg + SEG_GATE_FRAME);
        o->sprite_attr |= ATTR_FRONT;
        s->wait = SEG_GATE_WAIT;
        o->substate++;
        return;
    }
    if (--s->wait != 0)
        return;
    o->hitbox_on = SEG_GATE_HITBOX;
    o->sprite_attr = 0;
    o->state++;
    o->substate = 0;
}

/*
 * @routine 101D:0E1 CircleUntilSignal101D
 * WHAT IT DOES: State 2: when the master's signal (slot $11, work $FF none) is its start argument and it is above Y $40 (or off the
 * top), it goes on to state 3. Else, its count run out, it picks a count of $40 to $7F and one of eight points (two random bytes); it
 * flies along its heading at a speed that swells by the cosine of its swell (the base $C0 times it, plus $0120), its swell counting on,
 * and turns its heading by 2 toward the point, the low bit dropped.
 * WAITS: no.
 */
static void segment_circle(unsigned slot, Object *o, Stage10Segment *s)
{
    const Object *master = &g.objects[SEG_MASTER];
    int8_t signal = OBJECT_OWN(Stage10Segment, master)->signal;
    Stage10G2Point point;
    uint16_t speed;
    uint8_t aim;

    if (signal >= 0 && signal == o->start_arg) {
        if (object_above_screen(o) || object_px_y_in_screen(o) < SEG_SIGNAL_Y) {
            o->state++;
            o->substate = 0;
            return;
        }
    }
    if (s->count == 0) {
        s->count = (uint8_t)((next_random(&g.random) & 0x3Fu) + SEG_CIRCLE_COUNT_BASE);
        s->point = (uint8_t)(next_random(&g.random) & 0x07u);
    }
    s->count--;
    speed = (uint16_t)(scale_by_cosine(s->swell, SEG_CIRCLE_SPEED) + SEG_CIRCLE_ADD);
    object_set_velocity_from_angle(o, s->heading, speed);
    object_apply_velocity(slot);
    s->swell++;
    point = stage10_g2_signal_point(s->point);
    aim = angle_between(object_px_x(o), object_px_y(o), point.x, point.y);
    s->heading = (uint8_t)(turn_angle_toward(s->heading, aim, SEG_CIRCLE_TURN) & 0xFEu);
}

/*
 * @routine 101D:18F HomeForAWhile101D
 * WHAT IT DOES: State 3. Substate 0: its heading is the angle to the player, its speed 1.0, its wait $60. Then: it flies along its
 * heading at its speed and moves; its heading turns by 1 toward a point beside the player (an X offset by its start argument's bit 0, 16
 * below him); its speed grows by 6; when its wait ends it goes back a state.
 * WAITS: no.
 */
static void segment_home(unsigned slot, Object *o, Stage10Segment *s)
{
    const Object *player = &g.objects[PLAYER_SLOT];
    uint8_t aim;

    if (o->substate == 0) {
        s->heading = angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
        s->speed = SEG_HOME_START_SPEED;
        s->wait = SEG_HOME_WAIT;
        o->substate++;
        return;
    }
    object_set_velocity_from_angle(o, s->heading, s->speed);
    object_apply_velocity(slot);
    aim = angle_between_offset(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player),
                               stage10_g2_homing_offset(o->start_arg), SEG_HOME_OFFSET_Y);
    s->heading = turn_angle_toward(s->heading, aim, SEG_HOME_TURN);
    s->speed = (uint16_t)(s->speed + SEG_HOME_SPEED_STEP);
    if (--s->wait != 0)
        return;
    o->state--;
}

/*
 * @routine 101D:207 FallShedByArg101D
 * WHAT IT DOES: State 4. In front of the background. Off the first screen down it goes (the master, start argument 0, first sets the
 * scroll's limit to screen 6). Brought down it rises, its Y speed less $20 a frame; else it falls, its Y speed plus $20, and on the
 * frames whose wave count's low two bits are its start argument's it starts a piece (kind $9B, the master's $9C) with a random X speed
 * of -8 to 7 and moves it along X once.
 * WAITS: no.
 */
static void segment_fall(unsigned slot, Object *o, Stage10Segment *s)
{
    int to;
    Object *p;

    o->sprite_attr |= ATTR_FRONT;
    if (object_y_screen(o) != 0) {
        if (o->start_arg == 0)
            g.scroll_x_max = scroll_limit_with_screen(g.scroll_x_max, SEG_FALL_SCREEN);       /* the limit's high byte alone (FallShedByArg101D, calls_b40.c:1034) */
        object_clear(slot);
        return;
    }
    if (s->brought_down != 0) {
        o->vy = (int16_t)((uint16_t)o->vy - SEG_FALL_STEP);
        object_apply_velocity_y(slot);
        return;
    }
    o->vy = (int16_t)((uint16_t)o->vy + SEG_FALL_STEP);
    object_apply_velocity_y(slot);
    if ((o->start_arg & 0x03u) != (g.wave_counter & 0x03u))
        return;
    to = free_slot();
    if (to < 0)
        return;
    object_start_at_place(o->start_arg != 0 ? SEG_PIECE_KIND_ARG : SEG_PIECE_KIND_MASTER, slot, (unsigned)to);
    p = &g.objects[to];
    p->vx = (int16_t)(((int)(next_random(&g.random) & 0x0Fu) - 0x08) * 256);       /* object_find_free emptied the slot: fraction 0 */
    object_apply_velocity_x((unsigned)to);
}

/*
 * @routine 101C:76E CheckedJump101C76E
 * WHAT IT DOES: Kind $36. Each frame the master's signal cycle runs, a hit brings the segments down, then its state's code: 0 it loads,
 * 1 the gate, 2 it circles until the master signals it, 3 it homes on the player for a while, 4 it falls (or rises) shedding pieces.
 * WAITS: no.
 */
void stage10_kind_36(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10Segment *s = OBJECT_OWN(Stage10Segment, o);

    segment_cycle(o, s);
    segment_hit(slot, o);
    switch (o->state) {
    case SEG_LOAD:
        segment_load(slot, o, s);
        break;
    case SEG_GATE:
        segment_gate(o, s);
        break;
    case SEG_CIRCLE:
        segment_circle(slot, o, s);
        break;
    case SEG_HOME:
        segment_home(slot, o, s);
        break;
    case SEG_FALL:
        segment_fall(slot, o, s);
        break;
    default:
        /* CheckedJump101C76E's table at $BF86: five words (states 0 to 4), then $40BD, which is not a handler of this kind */
        stop_unhandled("stage10_kind_36", "state", o->state, SEG_FALL);
    }
}
