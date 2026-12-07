/*
 * stage8_thrower.c: stage 8's thrower (the record's stage08_more_c.c, stage08_calls_c.c and leaf_c.c, sectors 0D5D and 0D5E): the
 * thrower (kind $36) walks toward and away from the player on its pattern of waits, throws axes (kind $37) three ways or strides at
 * him, and carries a part (kind $38) in the slot below it that it kicks about as it moves; beaten, it bounces, throwing pieces, and
 * goes, and its part, worn down, leaps loose and falls.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage8_tables.h"
#include "object/stage8.h"
#include "player/player.h"

#define KIND_AXE 0x37
#define KIND_PART 0x38
#define KIND_PIECE 0x9C
#define SHOT_FIRST_SLOT 0x30
#define SHOT_END_SLOT 0x40
#define LAND_HEIGHT 6
#define FIRST_SCREEN_END 0x100u         /* an X pixel from here on (or negative) is off the first screen across */

/* ---- the thrower, kind $36 ---- */

/* The thrower's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its wait on its pattern; dying, its frames left */
    uint8_t unused;
    uint8_t walk_left;                  /* the way it walks, 0 right or 1 left */
    uint8_t ticks;                      /* frames run, counted up */
    uint8_t bounces;                    /* dying, its bounces */
    uint8_t count;                      /* its step in its patterns */
} Thrower;
OBJECT_OWN_FITS(Thrower);

/* The axe's own state, which the thrower sets (its throw). */
typedef OBJECT_OWN_VIEW {
    uint8_t left;                       /* 1 when thrown left */
    uint8_t throw_kind;                 /* how it was thrown: 0 and 1 straight, 2 a lob */
    uint8_t frames;                     /* its frames of straight flight */
} Axe;
OBJECT_OWN_FITS(Axe);

static Thrower *thrower(Object *o) { return OBJECT_OWN(Thrower, o); }
static Axe *axe_of(Object *o) { return OBJECT_OWN(Axe, o); }
#define FIRST_WAIT 0x40
#define TINTED_ARG 2
#define TINTED_ATTR 0x87
#define NEAR 0x4E
#define FAR 0x64
#define LEVEL_ENOUGH 0x18               /* it picks a move only with the player under this far up or down */
#define WIDE_FRAME 0x2F
#define WIDE_HALF_WIDTH 0x13
#define NARROW_HALF_WIDTH 8
#define THROW_STEP 5                    /* the step of its throw's list that throws */
#define SOUND_THROW 0x06
#define STRIDE_FROM_STEP 2
#define DYING_FRAMES 0x40
#define DYING_RISE ((int16_t)0xFE40)
#define BOUNCE_FRAME 0x38
#define BOUNCES 6
#define SOUND_PIECE 0x15
#define PART_KICKED_BELOW_STATE 2       /* the part is kicked about while in its first two states */

enum { THROWER_START, THROWER_LAND, THROWER_FORWARD, THROWER_BACK, THROWER_MOVE, THROWER_DYING };
enum { MOVE_PICK, MOVE_THROW_A, MOVE_THROW_B, MOVE_THROW_C, MOVE_STRIDE };

/*
 * @routine 0D5D:600 RestartInState3_0D5D
 * WHAT IT DOES: Restarts its animation and walks away again (state 3, substate 0).
 */
static void back_to_walking_away(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = THROWER_BACK;
    o->substate = 0;
}

/*
 * @routine 0D5D:47A StartWithKind38Below0D5D
 * WHAT IT DOES: Loads its record facing the player with its first wait $40 and starts its part in the slot below; with start
 * argument 2 its sprite attributes are $87.
 */
static void start(unsigned slot, Object *o)
{
    unsigned part = slot - 1u;

    if (slot == 0)
        stage8_stop("kind $36 (StartWithKind38Below0D5D)", "slot (no slot below)", slot, 1);

    (void)object_load_record(slot);
    o->facing_left = object_left_of_player(slot);
    thrower(o)->wait = FIRST_WAIT;
    object_clear(part);
    object_start_at_place(KIND_PART, slot, part);
    if (o->start_arg == TINTED_ARG)
        o->sprite_attr = TINTED_ATTR;
}

/*
 * @routine 0D5D:4C8 WalkBySpeedIndex0D5D
 * WHAT IT DOES: Plays its walk and walks the way it last chose, turning round at walls.
 */
static void walk(unsigned slot, Object *o)
{
    (void)object_play_list(slot, stage8_thrower_list(STAGE8_THROWER_WALK));
    o->vx = stage8_thrower_walk_speed(thrower(o)->walk_left);
    (void)object_bounce_at_walls(slot, LAND_HEIGHT);
}

/*
 * @routine 0D5D:4FD WaitThenStepPattern0D5D
 * WHAT IT DOES: Counts its wait down (false); at 0 takes its next wait from its pattern and goes to pick a move, its animation
 * restarted (true).
 */
static bool wait_then_move(Object *o)
{
    if (thrower(o)->wait != 0) {
        thrower(o)->wait--;
        return false;
    }
    thrower(o)->wait = stage8_thrower_wait(o->start_arg, thrower(o)->count);
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = THROWER_MOVE;
    o->substate = MOVE_PICK;
    return true;
}

/*
 * @routine 0D5D:57F PickMoveByPattern0D5D
 * WHAT IT DOES: On its first screen across with the player under $18 pixels up or down, takes its move from its pattern; else
 * every fourth count strides, and otherwise it walks away.
 */
static void pick_move(unsigned slot, Object *o)
{
    if (object_px_x(o) >= FIRST_SCREEN_END) {
        o->state = THROWER_BACK;
        return;
    }
    if (object_distance_y(slot).distance < LEVEL_ENOUGH) {
        o->substate = stage8_thrower_move(o->start_arg, thrower(o)->count);
        thrower(o)->count++;
        return;
    }
    thrower(o)->count++;
    if ((thrower(o)->count & 3u) == 0)
        o->substate = MOVE_THROW_C;
    else
        o->state = THROWER_BACK;
}

/*
 * @routine 0D5D:5ED PlayListC60FAndShoot0D5D
 * @routine 0D5D:640 PlayListC653AndShoot0D5D
 * @routine 0D5D:65E PlayListC671AndShoot0D5D
 * @routine 0D5D:61C ShootKind37AtStep5_0D5D
 * WHAT IT DOES: Plays its throw's list, walking away again at its end; as its list reaches step 5 it sounds and throws an axe its
 * way, the throw's number (0 to 2) telling the axe how to fly.
 */
static void throw_axe(unsigned slot, Object *o, Stage8ThrowerList list)
{
    unsigned step = object_play_list(slot, stage8_thrower_list(list));
    int axe;

    if (step == FRAME_LIST_ENDED) {
        back_to_walking_away(o);
        return;
    }
    if (step != FRAME_CHANGED || o->anim_step != THROW_STEP)
        return;
    sound_play(SOUND_THROW);
    axe = object_find_free(SHOT_FIRST_SLOT, SHOT_END_SLOT);
    if (axe < 0)
        return;
    object_start_at_place(KIND_AXE, slot, (unsigned)axe);
    g.objects[axe].facing_left = o->facing_left;
    axe_of(&g.objects[axe])->throw_kind = (uint8_t)(o->substate - 1u);
}

/*
 * @routine 0D5D:680 WalkByFacing0D5D
 * WHAT IT DOES: Plays its stride, walking away again at its end; strides its way from the list's step 2, turning round at walls.
 */
static void stride(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage8_thrower_list(STAGE8_THROWER_STRIDE)) == FRAME_LIST_ENDED) {
        back_to_walking_away(o);
        return;
    }
    o->vx = stage8_thrower_stride_speed(o->facing_left);
    if (o->anim_step < STRIDE_FROM_STEP)
        return;
    (void)object_bounce_at_walls(slot, LAND_HEIGHT);
}

/*
 * @routine 0D5D:724 ShootKind9COnCount0D5D
 * WHAT IT DOES: On each of its eight counts, starts a piece (kind $9C) at its place, sounds if on the first screen, and kicks the
 * piece by that count's speeds.
 */
static void piece_on_count(unsigned slot, Object *o)
{
    for (unsigned index = 0; index < STAGE8_DYING_PIECES; index++) {
        int piece;
        Stage8Kick kick;

        if (thrower(o)->wait != stage8_thrower_piece_count(index))
            continue;
        piece = object_find_free(SHOT_FIRST_SLOT, SHOT_END_SLOT);
        if (piece < 0)
            return;
        object_start_at_place(KIND_PIECE, slot, (unsigned)piece);
        object_sound_if_on_first_screen(SOUND_PIECE, slot);
        kick = stage8_thrower_piece_kick(index);
        g.objects[piece].vx = kick.vx;  /* the slot was emptied by object_find_free: both speeds were 0 */
        g.objects[piece].vy = kick.vy;
        object_apply_velocity((unsigned)piece);
        return;
    }
}

/*
 * @routine 0D5D:6CD BounceAndShootThenClear0D5D
 * WHAT IT DOES: Dying: plays its list and counts its frames, going at 0; throws pieces on its counts; falls, and on landing in
 * frame $38 bounces by its bounce's speed, up to its sixth.
 */
static void dying(unsigned slot, Object *o)
{
    (void)object_play_list(slot, stage8_thrower_list(STAGE8_THROWER_DYING));
    if (--thrower(o)->wait == 0) {
        object_clear(slot);
        return;
    }
    piece_on_count(slot, o);
    if ((object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) == 0)
        return;
    if (o->frame != BOUNCE_FRAME)
        return;
    o->vy = stage8_thrower_bounce(thrower(o)->bounces);
    if (thrower(o)->bounces != BOUNCES)
        thrower(o)->bounces++;
}

/*
 * @routine 0D5D:412 StartDeathFall0D5D
 * WHAT IT DOES: Once beaten (hit status bit 7) and not yet dying: cannot be hit, its part goes, its animation restarts, and it is
 * thrown up at -$1C0 for $40 frames of dying.
 */
static void start_dying(unsigned slot, Object *o)
{
    if (o->state == THROWER_DYING || (o->hit_status & 0x80u) == 0)
        return;
    o->hitbox_on = 0;
    object_clear(slot - 1u);
    o->anim_step = 0;
    o->anim_timer = 0;
    o->vx = 0;
    o->vy = DYING_RISE;
    thrower(o)->wait = DYING_FRAMES;
    o->state = THROWER_DYING;
}

/*
 * @routine 0D5D:3A9 ActAndThrowPartBelow0D5D
 * @routine 0D5D:3FB FacePlayerInStates0D5D
 * @routine 0D5D:44A HitBoxWidthByFrame0D5D
 * @routine 0D5D:45C ActByState0D5D_45C
 * @routine 0D5D:4A2 LandThenNextState0D5D
 * @routine 0D5D:4AD WalkForwardUntilNear0D5D
 * @routine 0D5D:546 WalkBackUntilFar0D5D
 * @routine 0D5D:563 ActBySubstate0D5D
 * WHAT IT DOES: Kind $36. Counts a tick; faces the player in the states that do; starts dying when beaten; its hit box is wide in
 * frame $2F. By state: 0 starts, 1 lands, 2 walks toward the player (to state 3 under $4E away) and 3 away (to state 2 at $64), each
 * until its wait is out; 4 picks and makes a move; 5 is dying. Then, while its part is in its first two states, it puts the part at
 * its place facing its way, kicked by its frame's speeds.
 */
void stage8_kind_36(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned at = slot - 1u;
    Object *part;
    Stage8Kick kick;

    if (slot == 0)
        stage8_stop("kind $36 (ActAndThrowPartBelow0D5D)", "slot (no slot below)", slot, 1);
    part = &g.objects[at];

    thrower(o)->ticks++;
    if (stage8_thrower_faces_in_state(o->state))
        o->facing_left = object_left_of_player(slot);
    start_dying(slot, o);
    o->hitbox_half_w = o->frame == WIDE_FRAME ? WIDE_HALF_WIDTH : NARROW_HALF_WIDTH;
    switch (o->state) {
    case THROWER_START: start(slot, o); break;
    case THROWER_LAND:
        if (object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR)
            o->state++;
        break;
    case THROWER_FORWARD:
        walk(slot, o);
        thrower(o)->walk_left = o->facing_left;
        if (!wait_then_move(o) && object_distance_x(slot).distance < NEAR)
            o->state = THROWER_BACK;
        break;
    case THROWER_BACK:
        walk(slot, o);
        thrower(o)->walk_left = o->facing_left ^ 1u;
        if (!wait_then_move(o) && object_distance_x(slot).distance >= FAR)
            o->state = THROWER_FORWARD;
        break;
    case THROWER_MOVE:
        switch (o->substate) {
        case MOVE_PICK: pick_move(slot, o); break;
        case MOVE_THROW_A: throw_axe(slot, o, STAGE8_THROWER_THROW_A); break;
        case MOVE_THROW_B: throw_axe(slot, o, STAGE8_THROWER_THROW_B); break;
        case MOVE_THROW_C: throw_axe(slot, o, STAGE8_THROWER_THROW_C); break;
        case MOVE_STRIDE: stride(slot, o); break;
        default: stage8_stop("kind $36 (ActBySubstate0D5D)", "substate", o->substate, MOVE_STRIDE + 1u); break;
        }
        break;
    case THROWER_DYING: dying(slot, o); break;
    default: stage8_stop("kind $36 (ActByState0D5D_45C)", "state", o->state, THROWER_DYING + 1u); break;
    }
    if (part->kind != KIND_PART || part->state >= PART_KICKED_BELOW_STATE)
        return;
    object_copy_place(slot, at);
    kick = stage8_thrower_part_kick(o->frame);
    /* The part's speeds are written only here while it is in its first two states (no gravity yet), and whole: their fractions are 0. */
    part->vx = kick.vx;
    part->vy = kick.vy;
    part->facing_left = o->facing_left;
    if (o->facing_left)
        part->vx = (int16_t)-kick.vx;
    object_apply_velocity(at);
}

/* ---- the axe, kind $37 ---- */

#define AXE_FLIGHT 0x48
#define AXE_LOB 2
#define AXE_LOB_RISE ((int16_t)0xFB00)
#define AXE_LOB_PULL 0x1C

/*
 * @routine 0D5D:790 StartWithSpeedByWorkE0D5D
 * @routine 0D5D:7F5 MoveByDirectionIndex0D5D
 * WHAT IT DOES: Loads its record and moves once by its throw's first speeds (turned round when thrown left); flies $48 frames at its
 * throw's X speed, or a lob is thrown up at the X speed the player's distance picks; thrown left, its X speed is turned round.
 */
static void start_axe(unsigned slot, Object *o)
{
    Stage8Kick kick = stage8_axe_first_kick(axe_of(o)->throw_kind);

    (void)object_load_record(slot);
    o->vx = kick.vx;                    /* the slot started empty: both speeds were 0 */
    o->vy = kick.vy;
    if (o->facing_left)
        object_negate_velocity_x(slot);
    object_apply_velocity(slot);
    axe_of(o)->frames = AXE_FLIGHT;
    if (axe_of(o)->throw_kind == AXE_LOB) {
        o->vx = stage8_axe_lob_speed(object_distance_x(slot).distance >> 5);
        o->vy = AXE_LOB_RISE;           /* vy was the first kick's whole speed (fraction 0) */
    } else {
        o->vx = stage8_axe_speed(axe_of(o)->throw_kind);
        o->vy = 0;
    }
    if (o->facing_left) {
        object_negate_velocity_x(slot);
        axe_of(o)->left = 1;
    }
}

/*
 * @routine 0D5D:776 ActByState0D5D_776
 * @routine 0D5E:017 FlyListOrFall0D5E
 * @routine 0D5E:058 SpeedXToTarget0D5E
 * @routine 0D5E:098 FlyWithList0D5E
 * WHAT IT DOES: Kind $37. By state: 0 starts; 1 spins and flies, a lob falling ($1C a frame), a straight throw for its frames; 2
 * spins and flies, its X speed easing back toward its return speed, and goes on when it reaches it; 3 spins and flies.
 */
void stage8_kind_37(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Ease ease;

    if (o->state == 0) {
        start_axe(slot, o);
        return;
    }
    (void)object_play_list(slot, stage8_thrower_list(STAGE8_AXE_SPIN));
    object_apply_velocity(slot);
    switch (o->state) {
    case 1:
        if (axe_of(o)->throw_kind == AXE_LOB)
            o->vy = (int16_t)(o->vy + AXE_LOB_PULL);
        else if (--axe_of(o)->frames == 0)
            o->state++;
        break;
    case 2:
        ease = stage8_axe_return(axe_of(o)->left);
        o->vx = (int16_t)(o->vx + ease.step);
        if (o->vx == ease.target)
            o->state++;
        break;
    case 3:                             /* FlyWithList0D5E ($C898): only the list and move done above (table word [3]) */
        break;
    default:
        stage8_stop("kind $37 (ActByState0D5D_776)", "state", o->state, 4);
    }
}

/* ---- the part, kind $38 ---- */

#define WORN_HEALTH 8                   /* the thrower's health under which the part leaps loose */
#define PACE_KEPT_WORN 0xFCu
#define LOOP_HELD_FAR 0x02u
#define PART_LEAP_RISE ((int16_t)0xFE00)

/*
 * @routine 0D5E:0A6 ActByState0D5E_0A6
 * @routine 0D5E:0C0 (no record routine: read from the overlay's bytes) its state 1
 * @routine 0D5E:112 LeapByNextFacing0D5E
 * @routine 0D5E:126 FallUnderGravity0D5E
 * WHAT IT DOES: Kind $38, the thrower's part in the slot above it. By state: 0 loads its record; 1 takes the thrower's sprite
 * attributes, and once the thrower's health is under 8, clears the thrower's pace bits 0 and 1, may be cleared far off, shows no
 * attributes and goes on; 2 leaps up at -$2xx, its X speed by the thrower's facing; 3 falls.
 */
void stage8_kind_38(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *thrower;

    if (slot + 1u >= OBJECT_SLOTS)
        stage8_stop("kind $38 (ActByState0D5E_0A6)", "slot above", slot + 1u, OBJECT_SLOTS);
    thrower = &g.objects[slot + 1u];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        o->sprite_attr = thrower->sprite_attr;
        if (thrower->health >= WORN_HEALTH)
            break;
        thrower->pace &= PACE_KEPT_WORN;
        o->loop_flags &= (uint8_t)~LOOP_HELD_FAR;
        o->sprite_attr = 0;
        o->state++;
        break;
    case 2:
        o->vy = PART_LEAP_RISE;         /* the part was kicked by whole speeds only: fractions 0 */
        o->vx = stage8_part_leap_speed(thrower->facing_left);
        o->state++;
        break;
    case 3:
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        break;
    default:
        stage8_stop("kind $38 (ActByState0D5E_0A6)", "state", o->state, 4);
    }
}
