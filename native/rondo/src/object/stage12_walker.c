/*
 * stage12_walker.c: stage 12's kinds $31 and $37, the two bosses that walk and strike in turn (each starts its companions at slot $11:
 * kind $31 two arms, kind $37 a shield; both are checked each frame for a hit before their state's handler), in the objects' overlay at
 * sector 12D9. Written from the assembly (asm/rondo/object: checked_jump_b.s, hit_checks_b.s, calls_b*.s, leaf_b4.s,
 * stage0c_objects_c.s, dissolve_b.s) and checked against the overlay's bytes on the disc.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage12_more_tables.h"
#include "math/math.h"
#include "object/stage12_more.h"
#include "player/player.h"
#include "system/channels.h"

#define HIT_DEAD 0x80u                  /* hit_status bit 7: it was hit */
#define FREE_FIRST 0x30u                /* the free slots the kinds start things in: $30 to $3F */
#define FREE_END 0x40u
#define COMPANION_SLOT 0x11u
#define STATE_DYING 5
#define DAMAGING_HIT 5u
#define FACE_MASK 0x03u                 /* it faces the player each fourth frame */

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* ---- kind $31: the walker with the arms ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* place 0 (work_d): counts every frame */
    uint8_t way;                        /* place 1 (work_e): which of the two walk speeds */
    uint8_t rest;                       /* place 2 (work_f): frames of walking before its next move */
    uint8_t unused_3;                   /* place 3 (work_g) */
    uint8_t cycle;                      /* place 4 (work_h): its next move's place in the cycle */
    uint8_t shake;                      /* place 5 (work_i): frames of the shake a hit starts */
} Stage12Walker1;
OBJECT_OWN_FITS(Stage12Walker1);

#define W1_STATE_LOAD 0
#define W1_STATE_ARMS 1
#define W1_STATE_NEAR 2
#define W1_STATE_FAR 3
#define W1_STATE_MOVES 4
#define W1_STATE_SHOOT 5

#define W1_SHAKE_KIND 0x36u
#define W1_SHAKE_FRAMES 8u
#define W1_SHAKE_MASK 0x03u
#define W1_FLOOR_Y 0xA4u
#define W1_ARM_KIND_FIRST 0x32u
#define W1_ARM_KIND_SECOND 0x33u
#define W1_ARM_SLOT_SECOND 0x12u
#define W1_LIST_CHANNEL 5u
#define W1_LIST 0x83u
#define W1_SCRIPT_SLOT 4u
#define W1_SCRIPT 0x8Fu
#define W1_FIRST_REST 0x30u
#define W1_ARMS_DROP_Y 0x50u
#define W1_ARMS_SOUND 0x7Bu
#define W1_ON_BOX 0x02u
#define W1_NEAR_X 0x60u                 /* the player nearer than this across: it stops walking at him (state 3) */
#define W1_FAR_X 0x70u                  /* and at least this far: it walks at him again (state 2) */
#define W1_REST 0x70u
#define W1_ROAR_FRAME 0x48u
#define W1_ROAR_SOUND 0x79u
#define W1_RASTER_EFFECT 0x0Bu
#define W1_RASTER_LINE 0xBFu
#define W1_SPAWN_SMALL_STEP 3u          /* the animation step the three kind $34 start at */
#define W1_SPAWN_BIG_STEP 4u            /* and the sixteen kind $35 */
#define W1_SMALL_KIND 0x34u
#define W1_SMALL_FIRST_SLOT 0x48u
#define W1_SMALL_END_SLOT 0x4Bu
#define W1_BIG_KIND 0x35u
#define W1_BIG_FIRST_SLOT 0x20u
#define W1_BIG_END_SLOT 0x30u
#define W1_SHOT_KIND 0x8Bu
#define W1_SHOT_SLOT 0x30u
#define W1_SHOT_VY_HIGH 0xFCu
#define LEADER_SLOT 0x10u

/* What the walker sets of the objects it starts: a kind $34's mirror (its first own byte) and a kind $35's turn (its sixth), as
   stage12_more.c's views of them. */
typedef OBJECT_OWN_VIEW {
    uint8_t mirrored;                   /* place 0 (work_d) */
} Stage12SmallPlatform;
OBJECT_OWN_FITS(Stage12SmallPlatform);

typedef OBJECT_OWN_VIEW {
    uint8_t unused_0_4[OWN_3670];       /* places 0 to 4 */
    uint8_t turn;                       /* place 5 (work_i) */
} Stage12SpinnerStart;
OBJECT_OWN_FITS(Stage12SpinnerStart);

/*
 * @routine 12DD:37F DropAndShake12DD
 * WHAT IT DOES: While its shake runs, it counts down, and on each fourth frame of its count a kind $36 starts at its place in the first
 * free slot from $30. Else, under state 5, a hit of 5 or more starts the shake (8 frames) and halves its rest.
 * WAITS: no.
 */
static void w1_drop_and_shake(unsigned slot, Object *o)
{
    Stage12Walker1 *w = OBJECT_OWN(Stage12Walker1, o);
    int to;

    if (w->shake != 0) {
        w->shake--;
        if ((w->frames & W1_SHAKE_MASK) != 0)
            return;
        to = object_find_free(FREE_FIRST, FREE_END);
        if (to < 0)
            return;
        object_start_at_place(W1_SHAKE_KIND, slot, (unsigned)to);
        return;
    }
    if (o->state >= STATE_DYING || o->hit_taken < DAMAGING_HIT)
        return;
    w->shake = W1_SHAKE_FRAMES;
    w->rest = (uint8_t)(w->rest >> 1);
}

/*
 * @routine 12DD:3AF HitStopAll12DD
 * WHAT IT DOES: Under state 5, once it is hit: slot $11 is cleared, there is no raster effect, no hit box and no speed, its animation
 * starts over, and it is in state 5 (substate 0).
 * WAITS: no.
 */
static void w1_hit_stop(Object *o)
{
    if (o->state >= STATE_DYING || (o->hit_status & HIT_DEAD) == 0)
        return;
    object_clear(COMPANION_SLOT);
    g.raster_effect = 0;
    g.raster_arg = 0;
    o->hitbox_on = 0;
    o->vx = 0;
    o->vy = 0;
    restart_animation(o);
    o->state = STATE_DYING;
    o->substate = 0;
}

/*
 * @routine 12DD:3E4 LoadWithArmsAndScript12DD
 * WHAT IT DOES: State 0. Its record, Y $A4, a kind $32 in slot $11 and a kind $33 in slot $12 (each cleared first) at its place, list
 * $83 as a kind 2 channel 5, script $8F in slot 4 and a rest of $30.
 * WAITS: no.
 */
static void w1_load(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    /* kind $31 is started only by the rush (kind $27) at its place, Y $58 on screen 0 with no fraction (the arena's place from the
       stream; neither moves before, and camera mode 0 never scrolls Y): the low-byte write is the whole Y */
    o->y = (uint32_t)W1_FLOOR_Y << 8;
    object_clear(COMPANION_SLOT);
    object_start_at_place(W1_ARM_KIND_FIRST, slot, COMPANION_SLOT);
    object_clear(W1_ARM_SLOT_SECOND);
    object_start_at_place(W1_ARM_KIND_SECOND, slot, W1_ARM_SLOT_SECOND);
    list_channel_start(W1_LIST_CHANNEL, 2, W1_LIST);
    script_slot_start(W1_SCRIPT_SLOT, 1, W1_SCRIPT);
    OBJECT_OWN(Stage12Walker1, o)->rest = W1_FIRST_REST;
}

/*
 * @routine 12DD:415 WaitForSlot18ThenList12DD
 * WHAT IT DOES: State 1. Substate 0 waits for slot $12 to be on the first screen at Y $50 or lower, then sound $7B and on a substate; the
 * next substate plays its list and at its end it is hit-tested ($02) and in state 2.
 * WAITS: no.
 */
static void w1_wait_arms(unsigned slot, Object *o)
{
    const Object *arm = &g.objects[W1_ARM_SLOT_SECOND];

    if (o->substate == 0) {
        if (object_y_screen(arm) != 0 || object_px_y_in_screen(arm) < W1_ARMS_DROP_Y)
            return;
        sound_play(W1_ARMS_SOUND);
        o->substate++;
        return;
    }
    if (object_play_list(slot, stage12_walker1_arms_list()) != FRAME_LIST_ENDED)
        return;
    o->hitbox_on = W1_ON_BOX;
    o->state++;
}

/*
 * @routine 12DD:4F4 RestThenState4_12DD
 * WHAT IT DOES: When its rest has run out it is $70 again and it is in state 4 (substate 0); else the rest counts down.
 * WAITS: no.
 */
static void w1_rest(Object *o)
{
    Stage12Walker1 *w = OBJECT_OWN(Stage12Walker1, o);

    if (w->rest != 0) {
        w->rest--;
        return;
    }
    w->rest = W1_REST;
    o->state = W1_STATE_MOVES;
    o->substate = 0;
}

/*
 * @routine 12DD:482 WalkByStateList12DD
 * WHAT IT DOES: Its walking list (state 2's or state 3's) plays; on each new frame it moves along X at the speed its way picks and
 * turns at a wall.
 * WAITS: no.
 */
static void w1_walk(unsigned slot, Object *o)
{
    unsigned ahead;

    if (object_play_list(slot, stage12_walker1_walk_list(o->state)) != FRAME_CHANGED)
        return;
    o->vx = stage12_walker1_walk_speed(OBJECT_OWN(Stage12Walker1, o)->way);
    object_apply_velocity_x(slot);
    (void)object_probe_terrain(0x02, slot, 6, PROBE_LOOK_PLAIN);
    ahead = o->vx < 0 ? 0u : 2u;
    if (((g.tile_hit[ahead] | g.tile_hit[ahead + 1u]) & PROBE_WALL) == 0)
        return;
    object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
}

/*
 * @routine 12DD:45A WalkFaceNearToState3_12DD
 * WHAT IT DOES: State 2. It walks, its way its facing; on each fourth frame it faces the player and, with him nearer than $60 across,
 * is in state 3; otherwise it rests.
 * WAITS: no.
 */
static void w1_near(unsigned slot, Object *o)
{
    Stage12Walker1 *w = OBJECT_OWN(Stage12Walker1, o);

    w1_walk(slot, o);
    w->way = o->facing_left;
    if ((w->frames & FACE_MASK) == 0) {
        o->facing_left = object_side_of_player(slot) & 0x01u;
        if (object_distance_x(slot).distance < W1_NEAR_X) {
            o->state = W1_STATE_FAR;
            return;
        }
    }
    w1_rest(o);
}

/*
 * @routine 12DD:50B WalkThenCheckNear12DD
 * WHAT IT DOES: State 3. It walks, its way the other of its facing; on each fourth frame it faces the player and, with him at least $70
 * across, is in state 2; otherwise it rests.
 * WAITS: no.
 */
static void w1_far(unsigned slot, Object *o)
{
    Stage12Walker1 *w = OBJECT_OWN(Stage12Walker1, o);

    w1_walk(slot, o);
    w->way = (uint8_t)(o->facing_left ^ 0x01u);
    if ((w->frames & FACE_MASK) == 0) {
        o->facing_left = object_side_of_player(slot) & 0x01u;
        if (object_distance_x(slot).distance >= W1_FAR_X) {
            o->state = W1_STATE_NEAR;
            return;
        }
    }
    w1_rest(o);
}

/*
 * @routine 12DD:552 NextOfCycle12DD_552
 * WHAT IT DOES: Substate 0. It faces the player's side, its animation starts over and its substate is the next move of a cycle of eight
 * (the table, by its cycle count), which counts on.
 * WAITS: no.
 */
static void w1_next(unsigned slot, Object *o)
{
    Stage12Walker1 *w = OBJECT_OWN(Stage12Walker1, o);

    o->facing_left = object_side_of_player(slot) & 0x01u;
    restart_animation(o);
    o->substate = stage12_walker1_cycle(w->cycle & 0x07u);
    w->cycle++;
}

/*
 * @routine 12DD:57C ListSoundAt48_12DD
 * WHAT IT DOES: Substate 2. Its list plays; the frame changing to $48 sounds $79; at the list's end it is in state 3 (substate 0).
 * WAITS: no.
 */
static void w1_roar(unsigned slot, Object *o)
{
    FrameStep step = object_play_list(slot, stage12_walker1_roar_list());

    if (step == FRAME_LIST_ENDED) {
        o->state = W1_STATE_FAR;
        o->substate = 0;
        return;
    }
    if (step == FRAME_CHANGED && o->frame == W1_ROAR_FRAME)
        sound_play(W1_ROAR_SOUND);
}

/*
 * @routine 12DD:5C2 RasterFromLineBF_12DD
 * WHAT IT DOES: Substate 3. The raster effect $0B from line $BF and on a substate.
 * WAITS: no.
 */
static void w1_raster(Object *o)
{
    g.raster_effect = W1_RASTER_EFFECT;
    g.raster_arg = W1_RASTER_LINE;
    o->substate++;
}

/*
 * @routine 12DD:5FD StartThreeKind34_12DD
 * WHAT IT DOES: A kind $34 at its place in each of slots $48 to $4A (cleared first), its start argument 0 to 2 and its mirror (its first
 * own byte) this one's facing.
 * WAITS: no.
 */
static void w1_start_small(unsigned slot, const Object *o)
{
    for (unsigned to = W1_SMALL_FIRST_SLOT; to < W1_SMALL_END_SLOT; to++) {
        object_clear(to);
        object_start_at_place(W1_SMALL_KIND, slot, to);
        g.objects[to].start_arg = (uint8_t)(to - W1_SMALL_FIRST_SLOT);
        OBJECT_OWN(Stage12SmallPlatform, &g.objects[to])->mirrored = o->facing_left;
    }
}

/*
 * @routine 12DD:5CE AnimateToStep3Spawn12DD
 * WHAT IT DOES: Substate 4. Its list plays; the frame changing to step 3 starts the three kind $34; at the list's end the raster effect
 * is off and it is in state 2 (substate 0).
 * WAITS: no.
 */
static void w1_small(unsigned slot, Object *o)
{
    FrameStep step = object_play_list(slot, stage12_walker1_small_list());

    if (step == FRAME_LIST_ENDED) {
        g.raster_effect = 0;
        g.raster_arg = 0;
        o->state = W1_STATE_NEAR;
        o->substate = 0;
        return;
    }
    if (step == FRAME_CHANGED && o->anim_step == W1_SPAWN_SMALL_STEP)
        w1_start_small(slot, o);
}

/*
 * @routine 12DD:64B StartSixteenKind35_12DD
 * WHAT IT DOES: A kind $35 at its place in each of slots $20 to $2F (cleared first), its start argument 0 to $0F and its turn (its sixth
 * own byte) slot $10's facing.
 * WAITS: no.
 */
static void w1_start_big(unsigned slot)
{
    for (unsigned to = W1_BIG_FIRST_SLOT; to < W1_BIG_END_SLOT; to++) {
        object_clear(to);
        object_start_at_place(W1_BIG_KIND, slot, to);
        g.objects[to].start_arg = (uint8_t)(to - W1_BIG_FIRST_SLOT);
        OBJECT_OWN(Stage12SpinnerStart, &g.objects[to])->turn = g.objects[LEADER_SLOT].facing_left;
    }
}

/*
 * @routine 12DD:61C AnimateToStep4Spawn12DD
 * WHAT IT DOES: Substate 5. Its list plays; the frame changing to step 4 starts the sixteen kind $35; at the list's end it is in state 2
 * (substate 0).
 * WAITS: no.
 */
static void w1_big(unsigned slot, Object *o)
{
    FrameStep step = object_play_list(slot, stage12_walker1_big_list());

    if (step == FRAME_LIST_ENDED) {
        o->state = W1_STATE_NEAR;
        o->substate = 0;
        return;
    }
    if (step == FRAME_CHANGED && o->anim_step == W1_SPAWN_BIG_STEP)
        w1_start_big(slot);
}

/*
 * @routine 12DD:534 JumpByPhaseTable12DD534
 * WHAT IT DOES: State 4: the move for its substate, 0 to 5 (the table at $C546).
 * WAITS: no.
 */
static void w1_moves(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0: w1_next(slot, o); break;
    case 1: o->substate++; break;       /* @routine 12DD:578 SubstateOn12DD */
    case 2: w1_roar(slot, o); break;
    case 3: w1_raster(o); break;
    case 4: w1_small(slot, o); break;
    case 5: w1_big(slot, o); break;
    default: break;
    }
}

/*
 * @routine 12DD:66A ListThenShoot12DD
 * WHAT IT DOES: State 5. Its list plays; at its end a kind $8B in slot $30 (cleared first) at its place rising at $FC whole pixels, and
 * it goes.
 * WAITS: no.
 */
static void w1_shoot(unsigned slot)
{
    if (object_play_list(slot, stage12_walker1_shoot_list()) != FRAME_LIST_ENDED)
        return;
    object_clear(W1_SHOT_SLOT);
    object_start_at_place(W1_SHOT_KIND, slot, W1_SHOT_SLOT);
    g.objects[W1_SHOT_SLOT].vy = (int16_t)(W1_SHOT_VY_HIGH << 8);     /* the slot was emptied just above: the low byte is 0 */
    object_clear(slot);
}

/*
 * @routine 12DD:358 CheckedJump12DD358
 * WHAT IT DOES: Kind $31. It counts its frames; the shake (DropAndShake12DD) and the hit stop (HitStopAll12DD) run; then the handler of
 * its state: 0 loads, 1 waits for its arms, 2 walks at the player, 3 walks away, 4 makes a move, 5 shoots and goes.
 * WAITS: no.
 */
void stage12_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];

    OBJECT_OWN(Stage12Walker1, o)->frames++;
    w1_drop_and_shake(slot, o);
    w1_hit_stop(o);
    switch (o->state) {
    case W1_STATE_LOAD: w1_load(slot, o); break;
    case W1_STATE_ARMS: w1_wait_arms(slot, o); break;
    case W1_STATE_NEAR: w1_near(slot, o); break;
    case W1_STATE_FAR: w1_far(slot, o); break;
    case W1_STATE_MOVES: w1_moves(slot, o); break;
    case W1_STATE_SHOOT: w1_shoot(slot); break;
    default: break;
    }
}

/* ---- kind $37: the walker with the shield ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* place 0 (work_d): counts every frame */
    uint8_t way;                        /* place 1 (work_e): which of the two walk speeds */
    uint8_t rest;                       /* place 2 (work_f): frames of walking before its next move */
    uint8_t wait;                       /* place 3 (work_g): frames of a move */
    uint8_t cycle;                      /* place 4 (work_h): its next move's place in the cycle */
    uint8_t unused_5;                   /* place 5 (work_i) */
    uint8_t drip_at;                    /* place 6 (work_j): which of the sixteen places the next drop falls at */
    uint8_t drip_wait;                  /* place 7 (work_k): frames to the next drop */
    uint8_t dissolve;                   /* place 8 (work_l): its dissolve's step */
} Stage12Walker2;
OBJECT_OWN_FITS(Stage12Walker2);

/* The shield (kind $3B in slot $11) keeps whether it has been struck as its first own byte (stage12_kinds.c's Stage12Shield). */
typedef OBJECT_OWN_VIEW {
    uint8_t struck;                     /* place 0 */
} Stage12ShieldStruck;
OBJECT_OWN_FITS(Stage12ShieldStruck);

#define W2_STATE_LOAD 0
#define W2_STATE_LAND 1
#define W2_STATE_NEAR 2
#define W2_STATE_FAR 3
#define W2_STATE_MOVES 4
#define W2_STATE_DYING 5

#define W2_FLOOR_Y 0x93u
#define W2_LAND_HEIGHT 0x0Au
#define W2_LAND_REQUEST 0x22u
#define W2_SHIELD_KIND 0x3Bu
#define W2_LIST_CHANNEL 5u
#define W2_LIST 0x84u
#define W2_SCRIPT_SLOT 4u
#define W2_SCRIPT 0x8Fu
#define W2_FIRST_REST 0xB0u
#define W2_ON_BOX 0x02u
#define W2_NEAR_X 0x48u
#define W2_FAR_X 0x70u
#define W2_REST 0xA0u
#define W2_CHASE_WAIT 0x28u
#define W2_CHASE_NEAR 0x30u
#define W2_CYCLE_SOUND 0x7Cu
#define W2_STRIKE_STEP 4u
#define W2_STRIKE_SOUND 0x1Au
#define W2_STRIKE_FRAME 0x75u
#define W2_LEAP_VY 0xFB20u
#define W2_CRASH_PULL 0x0018u
#define W2_CRASH_SOUNDS_FIRST 0x4Au
#define W2_CRASH_SOUNDS_SECOND 0x7Du
#define W2_DRIP_STEPS 4u
#define W2_DRIP_EVERY 5u
#define W2_DRIP_KIND 0x39u
#define W2_DRIP_PLACES_MASK 0x0Fu
#define W2_SHOOT_SOUND 0x21u
#define W2_SHOOT_SLOT 0x13u
#define W2_SHOOT_KIND 0x3Au
#define W2_DEATH_WAIT 0x80u
#define W2_DISSOLVE_STEP 0x11u
#define W2_DISSOLVE_MASK 0x3Fu
#define W2_FIRST_PATTERNS_END 4u        /* patterns 0 to 3, then 4 to $11 */
#define W2_LAST_PATTERNS_END 0x12u

/*
 * @routine 12DE:273 HalveWhenHit12DE
 * WHAT IT DOES: Under state 5, a hit of 5 or more halves its rest.
 * WAITS: no.
 */
static void w2_halve_when_hit(Object *o)
{
    Stage12Walker2 *w = OBJECT_OWN(Stage12Walker2, o);

    if (o->state >= W2_STATE_DYING || o->hit_taken < DAMAGING_HIT)
        return;
    w->rest = (uint8_t)(w->rest >> 1);
}

/*
 * @routine 12DE:285 HitStopAll12DE
 * WHAT IT DOES: Under state 5, once it is hit: slot $11 is cleared, it has no hit box and no speed, its animation starts over, the
 * level's Y word (the water line) is 0, and it is in state 5 (substate 0).
 * WAITS: no.
 */
static void w2_hit_stop(Object *o)
{
    if (o->state >= W2_STATE_DYING || (o->hit_status & HIT_DEAD) == 0)
        return;
    object_clear(COMPANION_SLOT);
    o->hitbox_on = 0;
    o->vx = 0;
    o->vy = 0;
    restart_animation(o);
    g.level_y_word = 0;
    o->state = W2_STATE_DYING;
    o->substate = 0;
}

/*
 * @routine 12DE:2BC LoadWithCompanions12DE
 * WHAT IT DOES: State 0. Its record, a kind $3B (the shield) in slot $11 (cleared first) at its place, list $84 as a kind 2 channel 5,
 * script $8F in slot 4 and a rest of $B0.
 * WAITS: no.
 */
static void w2_load(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    object_clear(COMPANION_SLOT);
    object_start_at_place(W2_SHIELD_KIND, slot, COMPANION_SLOT);
    list_channel_start(W2_LIST_CHANNEL, 2, W2_LIST);
    script_slot_start(W2_SCRIPT_SLOT, 1, W2_SCRIPT);
    OBJECT_OWN(Stage12Walker2, o)->rest = W2_FIRST_REST;
}

/*
 * @routine 12DE:2F4 FallToFloor93_12DE
 * WHAT IT DOES: It asks the terrain (floor and wall pushes, height $0A), moves, and gravity pulls; at Y $93 or below (the low byte) it is
 * held at $93: true.
 * WAITS: no.
 */
static bool w2_fall_to_floor(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_probe_terrain(W2_LAND_REQUEST, slot, W2_LAND_HEIGHT, PROBE_LOOK_PLAIN);
    object_apply_velocity(slot);
    object_apply_gravity(slot);
    if (object_px_y_in_screen(o) < W2_FLOOR_Y)
        return false;
    /* kind $37 starts at the rush's place, Y $58 on screen 0 (no Y scroll in camera mode 0), falls to $93 and leaps only from there
       ($FB20 up with $20 a frame back: at most $62 pixels up, to $31): its Y screen is 0 here, so the low-byte write is the whole
       pixel; the fraction stays */
    object_set_px_y(o, W2_FLOOR_Y);
    return true;
}

/*
 * @routine 12DE:2DF LandThenHittable12DE
 * WHAT IT DOES: State 1. On each fourth frame of its count it falls to the floor, and on landing it is hit-tested ($02) and in state 2.
 * WAITS: no.
 */
static void w2_land(unsigned slot, Object *o)
{
    if ((OBJECT_OWN(Stage12Walker2, o)->frames & FACE_MASK) != 0)
        return;
    if (!w2_fall_to_floor(slot))
        return;
    o->hitbox_on = W2_ON_BOX;
    o->state++;
}

/*
 * @routine 12DE:348 MoveBounceByTable12DE
 * WHAT IT DOES: It moves along X at the speed its way picks (the table's, 0 or 1), turning at a wall (the probe's height $0A).
 * WAITS: no.
 */
static void w2_move_bounce(unsigned slot, Object *o)
{
    unsigned ahead;

    o->vx = stage12_walker2_walk_speed(OBJECT_OWN(Stage12Walker2, o)->way);
    object_apply_velocity_x(slot);
    (void)object_probe_terrain(0x02, slot, W2_LAND_HEIGHT, PROBE_LOOK_PLAIN);
    ahead = o->vx < 0 ? 0u : 2u;
    if (((g.tile_hit[ahead] | g.tile_hit[ahead + 1u]) & PROBE_WALL) == 0)
        return;
    object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
}

/*
 * @routine 12DE:33B WalkByTable12DE
 * WHAT IT DOES: Its walking list plays; on each new frame it moves (MoveBounceByTable12DE).
 * WAITS: no.
 */
static void w2_walk(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage12_walker2_walk_list()) != FRAME_CHANGED)
        return;
    w2_move_bounce(slot, o);
}

/*
 * @routine 12DE:392 RestThenState4_12DE
 * WHAT IT DOES: When its rest has run out it is $A0 again and it is in state 4 (substate 0); else the rest counts down.
 * WAITS: no.
 */
static void w2_rest(Object *o)
{
    Stage12Walker2 *w = OBJECT_OWN(Stage12Walker2, o);

    if (w->rest != 0) {
        w->rest--;
        return;
    }
    w->rest = W2_REST;
    o->state = W2_STATE_MOVES;
    o->substate = 0;
}

/*
 * @routine 12DE:313 WalkFaceNearToState3_12DE
 * WHAT IT DOES: State 2. It walks, its way its facing; on each fourth frame it faces the player and, with him nearer than $48 across,
 * is in state 3; otherwise it rests.
 * WAITS: no.
 */
static void w2_near(unsigned slot, Object *o)
{
    Stage12Walker2 *w = OBJECT_OWN(Stage12Walker2, o);

    w2_walk(slot, o);
    w->way = o->facing_left;
    if ((w->frames & FACE_MASK) == 0) {
        o->facing_left = object_side_of_player(slot) & 0x01u;
        if (object_distance_x(slot).distance < W2_NEAR_X) {
            o->state = W2_STATE_FAR;
            return;
        }
    }
    w2_rest(o);
}

/*
 * @routine 12DE:3A9 WalkThenCheckNear12DE
 * WHAT IT DOES: State 3. It walks, its way the other of its facing; on each fourth frame it faces the player and, with him at least $70
 * across, is in state 2; otherwise it rests.
 * WAITS: no.
 */
static void w2_far(unsigned slot, Object *o)
{
    Stage12Walker2 *w = OBJECT_OWN(Stage12Walker2, o);

    w2_walk(slot, o);
    w->way = (uint8_t)(o->facing_left ^ 0x01u);
    if ((w->frames & FACE_MASK) == 0) {
        o->facing_left = object_side_of_player(slot) & 0x01u;
        if (object_distance_x(slot).distance >= W2_FAR_X) {
            o->state = W2_STATE_NEAR;
            return;
        }
    }
    w2_rest(o);
}

/*
 * @routine 12DE:3F2 SoundAndNextOfCycle12DE
 * WHAT IT DOES: Substate 0. Sound $7C, its animation starts over, its wait is $28 and its substate is the next move of a cycle of eight
 * (the table, by its cycle count), which counts on.
 * WAITS: no.
 */
static void w2_next(Object *o)
{
    Stage12Walker2 *w = OBJECT_OWN(Stage12Walker2, o);

    sound_play(W2_CYCLE_SOUND);
    restart_animation(o);
    w->wait = W2_CHASE_WAIT;
    o->substate = stage12_walker2_cycle(w->cycle & 0x07u);
    w->cycle++;
}

/*
 * @routine 12DE:41A ChaseTillNear12DE
 * WHAT IT DOES: Substate 1. The wait counts down; while it lasts its list plays and, on each new frame, it moves (as when it walks),
 * faces the player, its way its facing, and stops chasing when he is nearer than $30 across. When the wait ends, or it stops, its
 * animation starts over and it is on a substate.
 * WAITS: no.
 */
static void w2_chase(unsigned slot, Object *o)
{
    Stage12Walker2 *w = OBJECT_OWN(Stage12Walker2, o);

    if (--w->wait != 0) {
        if (object_play_list(slot, stage12_walker2_chase_list()) != FRAME_CHANGED)
            return;
        w2_move_bounce(slot, o);
        o->facing_left = object_side_of_player(slot) & 0x01u;
        w->way = o->facing_left;
        if (object_distance_x(slot).distance >= W2_CHASE_NEAR)
            return;
    }
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 12DE:458 StrikeList12DE
 * WHAT IT DOES: Substate 2. Its list plays; the frame changing to step 4 sounds $1A; the frame changing to $75 with the shield (slot $11)
 * not struck ends it as the list's end does: its animation starts over and it is in state 3 (substate 0).
 * WAITS: no.
 */
static void w2_strike(unsigned slot, Object *o)
{
    FrameStep step = object_play_list(slot, stage12_walker2_strike_list());

    if (step != FRAME_LIST_ENDED) {
        if (step != FRAME_CHANGED)
            return;
        if (o->anim_step == W2_STRIKE_STEP) {
            sound_play(W2_STRIKE_SOUND);
            return;
        }
        if (o->frame != W2_STRIKE_FRAME)
            return;
        if (OBJECT_OWN(Stage12ShieldStruck, &g.objects[COMPANION_SLOT])->struck != 0)
            return;
    }
    restart_animation(o);
    o->state = W2_STATE_FAR;
    o->substate = 0;
}

/*
 * @routine 12DE:4AC ListThenLeap12DE
 * WHAT IT DOES: Substate 3. Its list plays; at its end it has no X speed, a Y speed of $FB20 (it leaps straight up) and is on a substate.
 * WAITS: no.
 */
static void w2_leap(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage12_walker2_leap_list()) != FRAME_LIST_ENDED)
        return;
    o->vx = 0;
    o->vy = (int16_t)W2_LEAP_VY;
    o->substate++;
}

/*
 * @routine 12DE:4D6 ListFallThenCrash12DE
 * WHAT IT DOES: Substate 4. Its list plays and it falls to the floor; until it lands its Y speed falls by $18 a frame. On landing, sounds
 * $4A and $7D, its animation starts over, its drop count is 1 and it is on a substate.
 * WAITS: no.
 */
static void w2_crash(unsigned slot, Object *o)
{
    (void)object_play_list(slot, stage12_walker2_crash_list());
    if (!w2_fall_to_floor(slot)) {
        o->vy = (int16_t)(o->vy - W2_CRASH_PULL);
        return;
    }
    sound_play(W2_CRASH_SOUNDS_FIRST);
    sound_play(W2_CRASH_SOUNDS_SECOND);
    restart_animation(o);
    OBJECT_OWN(Stage12Walker2, o)->drip_wait = 1;
    o->substate++;
}

/*
 * @routine 12DE:569 DripWhileEarly12DE
 * WHAT IT DOES: In the first four animation steps, on each fifth call a kind $39 in the first free slot from $30 at its place, its X's low
 * byte the next of sixteen places.
 * WAITS: no.
 */
static void w2_drip(unsigned slot, Object *o)
{
    Stage12Walker2 *w = OBJECT_OWN(Stage12Walker2, o);
    int to;

    if (o->anim_step >= W2_DRIP_STEPS)
        return;
    if (--w->drip_wait != 0)
        return;
    w->drip_wait = W2_DRIP_EVERY;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    object_start_at_place(W2_DRIP_KIND, slot, (unsigned)to);
    /* B: the X's low byte alone, as the original. The piece took this walker's place, whose X screen byte moves with the X scroll (loop flags
       bit 0 clear, scroll free between 0 and 380), so the screen byte and fraction stay the walker's */
    object_set_px_x_in_screen(&g.objects[to], stage12_walker2_drip_place(w->drip_at & W2_DRIP_PLACES_MASK));
    w->drip_at++;
}

/*
 * @routine 12DE:545 LevelYWordByWorkD12DE
 * WHAT IT DOES: The level's Y word (which the scroll takes, and the water line) is the table's word for its count's low three bits.
 * WAITS: no.
 */
static void w2_level_y(Object *o)
{
    g.level_y_word = stage12_walker2_level_y(OBJECT_OWN(Stage12Walker2, o)->frames & 0x07u);
}

/*
 * @routine 12DE:51A DripLevelYThenState3_12DE
 * WHAT IT DOES: Substate 5. It drips and shakes the level while its list plays; at the list's end the level's Y word is 0 and it is in
 * state 3 (substate 0).
 * WAITS: no.
 */
static void w2_quake(unsigned slot, Object *o)
{
    w2_drip(slot, o);
    w2_level_y(o);
    if (object_play_list(slot, stage12_walker2_quake_list()) != FRAME_LIST_ENDED)
        return;
    g.level_y_word = 0;
    o->state = W2_STATE_FAR;
    o->substate = 0;
}

/*
 * @routine 12DE:5A6 ListThenShoot13_12DE
 * WHAT IT DOES: Substate 6. Its list plays; at its end sound $21, a kind $3A in slot $13 (cleared first) at its place and state 3
 * (substate 0).
 * WAITS: no.
 */
static void w2_shoot(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage12_walker2_shoot_list()) != FRAME_LIST_ENDED)
        return;
    sound_play(W2_SHOOT_SOUND);
    object_clear(W2_SHOOT_SLOT);
    object_start_at_place(W2_SHOOT_KIND, slot, W2_SHOOT_SLOT);
    o->state = W2_STATE_FAR;
    o->substate = 0;
}

/*
 * @routine 12DE:3D2 JumpByPhaseTable12DE3D2
 * WHAT IT DOES: State 4: the move for its substate, 0 to 6 (the table at $CBE4).
 * WAITS: no.
 */
static void w2_moves(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0: w2_next(o); break;
    case 1: w2_chase(slot, o); break;
    case 2: w2_strike(slot, o); break;
    case 3: w2_leap(slot, o); break;
    case 4: w2_crash(slot, o); break;
    case 5: w2_quake(slot, o); break;
    case 6: w2_shoot(slot, o); break;
    default: break;
    }
}

/*
 * @routine 12DE:65E DissolveStep12DE65E
 * WHAT IT DOES: On every other frame of its count, the dissolve step (its own, from 0) is applied to patterns `first` up to `end` less one
 * and goes on by $11 (to $3F).
 * WAITS: no.
 */
static void w2_dissolve(Object *o, unsigned first, unsigned end)
{
    Stage12Walker2 *w = OBJECT_OWN(Stage12Walker2, o);

    if ((w->frames & 0x01u) != 0)
        return;
    stage12_dissolve_step(stage12_walker2_pattern_word, first, end, w->dissolve);
    w->dissolve = (uint8_t)((w->dissolve + W2_DISSOLVE_STEP) & W2_DISSOLVE_MASK);
}

/*
 * @routine 12DE:600 FallListThenWait12DE
 * WHAT IT DOES: Substate 0 of state 5. It falls to the floor and its list plays; at the list's end its wait is $80 and it is on a
 * substate.
 * WAITS: no.
 */
static void w2_dead_fall(unsigned slot, Object *o)
{
    (void)w2_fall_to_floor(slot);
    if (object_play_list(slot, stage12_walker2_fall_list()) != FRAME_LIST_ENDED)
        return;
    OBJECT_OWN(Stage12Walker2, o)->wait = W2_DEATH_WAIT;
    o->substate++;
}

/*
 * @routine 12DE:62A DissolveThenWait12DE
 * WHAT IT DOES: Substate 1. It dissolves patterns 0 to 3 while its wait counts down; at zero its wait is $80, its dissolve starts over
 * from 0 and it is on a substate.
 * WAITS: no.
 */
static void w2_dead_dissolve_first(Object *o)
{
    Stage12Walker2 *w = OBJECT_OWN(Stage12Walker2, o);

    w2_dissolve(o, 0, W2_FIRST_PATTERNS_END);
    if (--w->wait != 0)
        return;
    w->wait = W2_DEATH_WAIT;
    w->dissolve = 0;
    o->substate++;
}

/*
 * @routine 12DE:648 RunThenCountClear12DE
 * WHAT IT DOES: Substate 2. It dissolves patterns 4 to $11 while its wait counts down; at zero it goes.
 * WAITS: no.
 */
static void w2_dead_dissolve_last(unsigned slot, Object *o)
{
    w2_dissolve(o, W2_FIRST_PATTERNS_END, W2_LAST_PATTERNS_END);
    if (--OBJECT_OWN(Stage12Walker2, o)->wait == 0)
        object_clear(slot);
}

/*
 * @routine 12DE:5E8 JumpByPhaseTable12DE5E8
 * WHAT IT DOES: State 5: the handler for its substate, 0 to 2 (the table at $CDFA).
 * WAITS: no.
 */
static void w2_dying(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0: w2_dead_fall(slot, o); break;
    case 1: w2_dead_dissolve_first(o); break;
    case 2: w2_dead_dissolve_last(slot, o); break;
    default: break;
    }
}

/*
 * @routine 12DE:24C CheckedJump12DE24C
 * WHAT IT DOES: Kind $37. It counts its frames; the halving (HalveWhenHit12DE) and the hit stop (HitStopAll12DE) run; then the handler of
 * its state: 0 loads, 1 lands, 2 walks at the player, 3 walks away, 4 makes a move, 5 dies.
 * WAITS: no.
 */
void stage12_kind_37(unsigned slot)
{
    Object *o = &g.objects[slot];

    OBJECT_OWN(Stage12Walker2, o)->frames++;
    w2_halve_when_hit(o);
    w2_hit_stop(o);
    switch (o->state) {
    case W2_STATE_LOAD: w2_load(slot, o); break;
    case W2_STATE_LAND: w2_land(slot, o); break;
    case W2_STATE_NEAR: w2_near(slot, o); break;
    case W2_STATE_FAR: w2_far(slot, o); break;
    case W2_STATE_MOVES: w2_moves(slot, o); break;
    case W2_STATE_DYING: w2_dying(slot, o); break;
    default: break;
    }
}
