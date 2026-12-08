/*
 * stage2_a_walker.c: stage 2's kind $22 (the walker the spawner $21 starts: the record's 051B:2E7 and the routines its seven
 * states and their phases name) and kind $32 (the block that follows it, 051B:730).
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage2_a_tables.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage2_a.h"
#include "system/progress.h"

#define HEIGHT_PROBE 4u                 /* the probe the walker asks the ground with */
#define HEIGHT_PROBE_BLOCK 6u           /* and the block */
#define STATE_HURT 6u                   /* the state a hit sends it to */
#define SLOT_FIRST_FREE 0x30u
#define SLOT_END_FREE 0x40u

/* Kind $22's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t hurt_count;                 /* state 6: frames to wait before its throwing list */
    uint8_t unused;
    uint8_t clock;                      /* frames it has run, counted up (wraps); its low bits time the walker's looks and turns */
    uint8_t side;                       /* 0 or 1: the side it walks toward or turns to (xor its facing picks the turn's list) */
    uint8_t throw_number;               /* state 6: the thrown object it has thrown so far (the tables' row) */
} Stage2Walker;
OBJECT_OWN_FITS(Stage2Walker);
#define WALK_CLOCK(o) (OBJECT_OWN(Stage2Walker, o)->clock)
#define WALK_SIDE(o) (OBJECT_OWN(Stage2Walker, o)->side)
#define HURT_COUNT(o) (OBJECT_OWN(Stage2Walker, o)->hurt_count)
#define THROW_NUMBER(o) (OBJECT_OWN(Stage2Walker, o)->throw_number)
/* Kind $32's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t bounces;                    /* landings so far, to 5: the table row its speeds are */
    uint8_t count;                      /* frames left once it is hit */
} BouncingBlock;
OBJECT_OWN_FITS(BouncingBlock);
#define BLOCK_BOUNCES(o) (OBJECT_OWN(BouncingBlock, o)->bounces)
#define BLOCK_COUNT(o) (OBJECT_OWN(BouncingBlock, o)->count)

static void reset_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 051B:4BF SetHitBox0C18
 * WHAT IT DOES: Sets the hit box: X offset 0, half width $0C, half height $18.
 * WAITS: no.
 */
static void set_hitbox_half_12_by_24(Object *o)
{
    o->hitbox_dx = 0;
    o->hitbox_half_w = 0x0C;
    o->hitbox_half_h = 0x18;
}

/*
 * @routine 051B:4B0 SetHitBoxByFrame051B
 * @routine 051B:4CD SetHitBoxStretched051B
 * @routine 051B:4E2 SetHitBoxCrouched051B
 * WHAT IT DOES: Sets the hit box by the frame: frames $0A and $0B stretched (offset -8, 4; half size $14 by $14), $0D crouched
 * (offset 9, 2; half size $0C by $17), else the standing box.
 * WAITS: no.
 */
static void set_hitbox_by_frame(Object *o)
{
    if (o->frame == 0x0A || o->frame == 0x0B) {
        o->hitbox_dx = -0x08;
        o->hitbox_dy = 0x04;
        o->hitbox_half_w = 0x14;
        o->hitbox_half_h = 0x14;
    } else if (o->frame == 0x0D) {
        o->hitbox_dx = 0x09;
        o->hitbox_dy = 0x02;
        o->hitbox_half_w = 0x0C;
        o->hitbox_half_h = 0x17;
    } else {
        set_hitbox_half_12_by_24(o);
    }
}

/*
 * @routine 051B:30D StateSixOnStatusBit7
 * WHAT IT DOES: An object in a state under 6 whose hit status has bit 7 set goes to state 6 and clears its substate.
 * WAITS: no.
 */
static void state_six_on_status_bit_7(Object *o)
{
    if (o->state >= STATE_HURT || (o->hit_status & 0x80) == 0)
        return;
    o->state = STATE_HURT;
    o->substate = 0;
}

/*
 * @routine 051B:324 LoadThenStateByKindByte
 * WHAT IT DOES: Loads the record and sets substate 1; then by the start argument: zero leaves it; positive goes to state 5 with
 * substate 0; negative clears the hit box and bit 6 of the loop flags and goes to state 4 with substate 0.
 * WAITS: no.
 */
static void load_then_state_by_kind_byte(unsigned slot, Object *o)
{
    object_load_record(slot);
    o->substate = 1;
    if (o->start_arg == 0)
        return;
    if (o->start_arg & 0x80) {
        o->hitbox_on = 0;
        o->loop_flags &= 0xBF;
        o->state = 4;
    } else {
        o->state = 5;
    }
    o->substate = 0;
}

/* @routine 051B:368 StepListB37FThenNext: steps the walking list; when it ends the animation restarts and the substate moves on. */
static void step_walk_start(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage2_a_list(S2A_LIST_WALK_START)) != FRAME_LIST_ENDED)
        return;
    reset_animation(o);
    o->substate++;
}

/* @routine 051B:392 StepListB3B8ThenLand: steps the jump's list and stops on landing; landed it takes X speed $FEE0 and moves on. */
static void step_jump_then_land(unsigned slot, Object *o)
{
    object_play_list(slot, stage2_a_list(S2A_LIST_JUMP_LAND));
    if ((object_stop_on_landing(slot, HEIGHT_PROBE, true, false) & PROBE_FLOOR) == 0)
        return;
    o->vx = (int16_t)0xFEE0;
    reset_animation(o);
    o->substate++;
}

/* @routine 051B:3C3 StepListB37FUnlessFar: beyond the first screen, or when the walking list ends, to the next state. */
static void step_walk_unless_far(unsigned slot, Object *o)
{
    if (object_px_x(o) < 0x100 && object_play_list(slot, stage2_a_list(S2A_LIST_WALK_START)) != FRAME_LIST_ENDED)
        return;
    reset_animation(o);
    o->state++;
    o->substate = 0;
}

/*
 * @routine 051B:3E2 WalkTurnOrJumpOnLanding
 * WHAT IT DOES: When WALK_CLOCK's low five bits are zero and the player is within $24 along X and $1C along Y, it faces the player's
 * side (bit 0 of the side of the player) in WALK_SIDE, restarts its animation and goes to state 3. Otherwise it steps its list and,
 * on a changed frame, moves and lands (probe height 4): a wall gives it speeds $FC80 up and $FF00 sideways and state 1; a floor
 * stop clears its speeds; both restart the animation, with substate 0 or 1.
 * WAITS: no.
 */
static void walk_turn_or_jump(unsigned slot, Object *o)
{
    unsigned hits;

    if ((WALK_CLOCK(o) & 0x1F) == 0 && object_distance_x(slot).distance < 0x24 && object_distance_y(slot).distance < 0x1C) {
        WALK_SIDE(o) = object_left_of_player(slot);
        reset_animation(o);
        o->state = 3;
        return;
    }
    if (object_play_list(slot, stage2_a_list(S2A_LIST_WALK_STEP)) != FRAME_CHANGED)
        return;
    hits = object_move_and_land(slot, HEIGHT_PROBE);
    if (hits & PROBE_WALL) {
        o->vy = (int16_t)0xFC80;
        o->vx = (int16_t)0xFF00;
        reset_animation(o);
        o->state = 1;
        o->substate = 0;
        return;
    }
    if (hits & PROBE_FLOOR)
        return;
    o->vx = 0;
    reset_animation(o);
    o->state = 1;
    o->substate = 1;
}

/*
 * @routine 051B:475 TurnListThenState2_051B
 * WHAT IT DOES: Sets the hit box by the frame, steps the list the facing and WALK_SIDE pick and, when it ends, sets the standing box
 * and state 2.
 * WAITS: no.
 */
static void turn_then_state_2(unsigned slot, Object *o)
{
    set_hitbox_by_frame(o);
    if (object_play_list(slot, stage2_a_turn_list(WALK_SIDE(o) ^ o->facing_left)) != FRAME_LIST_ENDED)
        return;
    set_hitbox_half_12_by_24(o);
    o->state = 2;
}

/* @routine 051B:6ED StartFourPiecesWithCount: starts up to four kind $33 objects at its place, each in a free slot from $30, numbered 0 to 3 (PIECE_NUMBER). */
void stage2_start_four_pieces(unsigned slot)
{
    for (unsigned count = 0; count < 4; count++) {
        int found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);

        if (found < 0)
            return;
        object_start_at_place(0x33, slot, (unsigned)found);
        PIECE_NUMBER(&g.objects[found]) = (uint8_t)count;
    }
}

/*
 * @routine 051B:678 BySubstate051B678
 * @routine 051B:690 DrawTileScriptByHighBits
 * @routine 051B:6A1 BreakWhenCameraReaches051B
 * @routine 051B:707 LandThenFaceAndRun
 * WHAT IT DOES: State 4 (the walker waiting as a scenery piece): substate 0 draws the tile script bits 4 to 6 of its start argument
 * name; substate 1, once the camera has brought it to the column in the argument's low digit, draws the next script, clears the
 * next slot, starts four pieces, records its event, plays sound $81, and takes a hit box; substate 2 lands (probe height 4) and
 * then faces the player, takes an X speed by its side, and goes to state 2. The substate is 0 on entering the state and rises by one in
 * cases 0 and 1; case 2 leaves the state.
 * WAITS: no.
 */
static void state_4(unsigned slot, Object *o)
{
    unsigned bits;

    switch (o->substate) {
    case 0:
        draw_tile_script(o, (uint8_t)((o->start_arg & 0x70u) >> 4), 0);
        o->substate++;
        break;
    case 1:
        if (object_px_x(o) >= 0x100 || (uint8_t)(object_px_x_in_screen(o) >> 4) >= (uint8_t)(o->start_arg & 0x0Fu))
            break;
        draw_tile_script(o, (uint8_t)(((o->start_arg & 0x70u) >> 4) + 1u), 0);
        object_clear(slot + 1u);
        stage2_start_four_pieces(slot);
        record_object_event(slot);
        sound_play(0x81);
        o->hitbox_on = 2;
        o->loop_flags |= 0x40;
        o->frame = 0x0E;
        o->substate++;
        break;
    case 2:
        if ((object_stop_on_landing(slot, HEIGHT_PROBE, true, false) & PROBE_FLOOR) == 0)
            break;
        bits = object_left_of_player(slot);
        o->facing_left = (uint8_t)bits;
        o->vx = stage2_a_side_speed(bits);
        WALK_SIDE(o) = 0;
        o->state = 2;
        o->substate = 0;
        break;
    default:
        fprintf(stderr, "rondo: state_4 (kind $22): sub-state %u is outside 0 to 2\n", (unsigned)(o->substate));
        exit(1);
    }
}

/*
 * @routine 051B:5B5 JumpByPhaseTable051B5B5
 * @routine 051B:5CD StartPieceAtNextSlot
 * @routine 051B:5DC WalkWhileNearPlayer
 * @routine 051B:648 StepListB66BToState2
 * WHAT IT DOES: State 5 (the walker on guard): substate 0 starts a kind $32 piece in the next slot; substate 1 walks, back and forth
 * by WALK_SIDE, until the player is within $60 along X and $20 along Y or the start argument counts down; substate 2 steps its
 * list and then runs off ($FEE0 sideways) into state 2. The substate is 0 on entering the state and rises by one in cases 0 and 1; case 2
 * leaves the state.
 * WAITS: no.
 */
static void state_5(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0:
        object_clear(slot + 1u);
        object_start_at_place(0x32, slot, slot + 1u);
        o->substate++;
        break;
    case 1: {
        bool end = false;

        if (object_distance_x(slot).distance < 0x60)
            end = object_distance_y(slot).distance < 0x20;
        if (!end && (WALK_CLOCK(o) & 0x0F) == 0)
            end = --o->start_arg == 0;
        if (end) {
            reset_animation(o);
            o->substate++;
            break;
        }
        if (WALK_CLOCK(o) == 0)
            WALK_SIDE(o) ^= 0x01;
        if (object_play_list(slot, stage2_a_list(S2A_LIST_WALK_NEAR)) != FRAME_CHANGED)
            break;
        o->vx = stage2_a_walk_near_speed(WALK_SIDE(o));
        object_apply_velocity_x(slot);
        break;
    }
    case 2:
        if (object_play_list(slot, stage2_a_list(S2A_LIST_TO_STATE_2)) != FRAME_LIST_ENDED)
            break;
        o->vx = (int16_t)0xFEE0;
        WALK_SIDE(o) = 0;
        o->state = 2;
        o->substate = 0;
        break;
    default:
        fprintf(stderr, "rondo: state_5 (kind $22): sub-state %u is outside 0 to 2\n", (unsigned)(o->substate));
        exit(1);
    }
}

/*
 * @routine 051B:4F7 LandThenBySubstate051B
 * @routine 051B:514 ResetAnimThenNextPhase
 * @routine 051B:526 CountdownNextStepA
 * @routine 051B:52F ThrowOnAnimation051B
 * WHAT IT DOES: State 6 (hurt): stops on landing (probe height 4), then by substate: 0 no hit box, animation from the start, a count
 * of 4; 1 counts it out; 2 steps the throwing list and clears the object when it ends, and at frame $1D or later of a changed
 * step starts a thrown object (the kind and speeds THROW_NUMBER counts through) in a free slot from $30, with sound $15. The substate is
 * 0 on entering the state (the hit sets it) and rises by one in cases 0 and 1; case 2 ends in clearing the object.
 * WAITS: no.
 */
static void state_6(unsigned slot, Object *o)
{
    int to;
    unsigned throw_number;
    FrameStep step;

    object_stop_on_landing(slot, HEIGHT_PROBE, true, false);
    switch (o->substate) {
    case 0:
        o->hitbox_on = 0;
        reset_animation(o);
        HURT_COUNT(o) = 4;
        o->substate++;
        break;
    case 1:
        if (--HURT_COUNT(o) == 0)
            o->substate++;
        break;
    case 2:
        step = object_play_list(slot, stage2_a_list(S2A_LIST_THROW));
        if (step == FRAME_LIST_ENDED) {
            object_clear(slot);
            break;
        }
        if (step == FRAME_HELD || o->frame < 0x1D)
            break;
        to = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
        if (to < 0)
            break;
        sound_play(0x15);
        throw_number = THROW_NUMBER(o);
        object_start_at_place(stage2_a_throw_kind(throw_number), slot, (unsigned)to);
        /* the thrown object is new: its speeds are whole pixels, the table's bytes */
        g.objects[to].vx = (int16_t)(stage2_a_throw_speed(throw_number).x << 8);
        g.objects[to].vy = (int16_t)(stage2_a_throw_speed(throw_number).y << 8);
        object_apply_velocity((unsigned)to);
        THROW_NUMBER(o)++;
        break;
    default:
        fprintf(stderr, "rondo: state_6 (kind $22): sub-state %u is outside 0 to 2\n", (unsigned)(o->substate));
        exit(1);
    }
}

/*
 * @routine 051B:2E7 CountCheckThenByState051B
 * @routine 051B:350 JumpByPhaseTable051B350
 * WHAT IT DOES: Counts WALK_CLOCK up, sends a hit object to state 6, and runs the handler of the object's state: 0 start, 1 walking
 * (by phase), 2 walk or jump, 3 turn, 4 waiting as scenery, 5 on guard, 6 hurt. The state is 0 to 6: the record's load makes 0 into
 * 1 and sets 4 or 5; the walk raises 1 to 2; the hit sets 6 and nothing raises it.
 * WAITS: no.
 */
void stage2_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];

    WALK_CLOCK(o)++;
    state_six_on_status_bit_7(o);
    switch (o->state) {
    case 0: load_then_state_by_kind_byte(slot, o); break;
    case 1:                                     /* 051B:350 JumpByPhaseTable051B350 */
        if (o->substate == 0) step_walk_start(slot, o);
        else if (o->substate == 1) step_jump_then_land(slot, o);
        else if (o->substate == 2) step_walk_unless_far(slot, o);
        break;
    case 2: walk_turn_or_jump(slot, o); break;
    case 3: turn_then_state_2(slot, o); break;
    case 4: state_4(slot, o); break;
    case 5: state_5(slot, o); break;
    case 6: state_6(slot, o); break;
    default:
        fprintf(stderr, "rondo: stage2_kind_22: state %u is outside 0 to 6\n", (unsigned)(o->state));
        exit(1);
    }
}

/* @routine 051B:76E FollowBlockWhileState5: follows the walker before it while that is in state 5; else it is hit at once. */
static void follow_block(unsigned slot, Object *o)
{
    const Object *before = &g.objects[slot - 1u];

    if (before->state != 5) {
        o->hit_status |= 0x80;
        return;
    }
    object_copy_place(slot - 1u, slot);
    /* In state 1 its speeds are zero (they are first set in state 2), so the move is the whole of what the speeds do: the
       place goes 12 right and 28 up, or at the walker's frame $15, 10 left and 36 up (and the next state). */
    if (before->frame == 0x15) {
        o->x = (o->x - (10u << 8)) & OBJ_POS_MASK;
        o->y = (o->y - (36u << 8)) & OBJ_POS_MASK;
        o->state++;
    } else {
        o->x = (o->x + (12u << 8)) & OBJ_POS_MASK;
        o->y = (o->y - (28u << 8)) & OBJ_POS_MASK;
    }
}

/*
 * @routine 051B:7CF LandWithSpeedsB7CF
 * WHAT IT DOES: Stops on landing (probe height 6). Against a wall it sets bit 7 of its hit status. On landing it takes the speeds of
 * the row of four BLOCK_BOUNCES picks and, while that is under 5, counts it up (with sound $2C the first time).
 * WAITS: no.
 */
static void land_with_speeds(unsigned slot, Object *o)
{
    unsigned hits = object_stop_on_landing(slot, HEIGHT_PROBE_BLOCK, true, false);
    Stage2ASpeed speed;

    if (hits & PROBE_WALL) {
        o->hit_status |= 0x80;
        return;
    }
    if ((hits & PROBE_FLOOR) == 0)
        return;
    speed = stage2_a_land_speed(BLOCK_BOUNCES(o));
    o->vx = speed.vx;
    o->vy = speed.vy;
    if (BLOCK_BOUNCES(o) >= 5)
        return;
    if (BLOCK_BOUNCES(o) == 0)
        sound_play(0x2C);
    BLOCK_BOUNCES(o)++;
}

/*
 * @routine 051B:730 HitThenByState051B730
 * @routine 051B:76A LoadRecordB04
 * @routine 051B:7AC StartJumpUpLeft
 * @routine 051B:7C4 StepListB819
 * @routine 051C:052 StepThenCountOutOrLand051B
 * WHAT IT DOES: Under state 4, a hit restarts its animation, sets BLOCK_COUNT $20 and state 4; then the handler of its state: 0 loads the
 * record, 1 follows the walker, 2 jumps up and left ($FE80, $FC80), 3 steps and lands, 4 steps, counts BLOCK_COUNT out and lands. The state
 * is 0 to 4: the load makes 0 into 1, follow_block and case 2 raise it by one, the hit sets 4, and case 4 ends in clearing the object.
 * WAITS: no.
 */
void stage2_kind_32(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state < 4 && (o->hit_status & 0x80) != 0) {
        reset_animation(o);
        BLOCK_COUNT(o) = 0x20;
        o->state = 4;
    }
    switch (o->state) {
    case 0: object_load_record(slot); break;
    case 1: follow_block(slot, o); break;
    case 2:
        o->vx = (int16_t)0xFE80;
        o->vy = (int16_t)0xFC80;
        o->state++;
        break;
    case 3:
        object_play_list(slot, stage2_a_list(S2A_LIST_FOLLOW));
        land_with_speeds(slot, o);
        break;
    case 4:
        o->hitbox_on = 0;
        object_play_list(slot, stage2_a_list(S2A_LIST_COUNT_OUT));
        if (--BLOCK_COUNT(o) == 0) {
            object_clear(slot);
            break;
        }
        land_with_speeds(slot, o);
        break;
    default:
        fprintf(stderr, "rondo: stage2_kind_32: state %u is outside 0 to 4\n", (unsigned)(o->state));
        exit(1);
    }
}
