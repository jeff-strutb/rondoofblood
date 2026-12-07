/*
 * stage11_more_walker.c: stage 11's walker (kind $2B: it waits for a hit or the player, walks to and from him, hops, leaps, throws pieces
 * off itself, launches at him when hurt hard and shatters into eight pieces when it is dead). The objects' overlay at sector 1179, its check at
 * $BE53 (the table at $BE74: states 0 to 7). Written from the reference's typed C (src/rondo/object: checked_jump_b.c, stage0b_objects_c.c,
 * jump_tables_b.c and the calls files the routine tags name) and the overlay's bytes where the reference has no routine ($C18B).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage11_more_tables.h"
#include "math/math.h"
#include "object/stage11.h"
#include "object/stage11_more.h"
#include "player/player.h"

/* The walker's own state, at the original's places (work_d to work_i). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames before it stops walking (set to $50, then from the table at $C093) */
    uint8_t side;                       /* place 1 (work_e): the side it walks to (0 or 1: the index of its speed and of the wall it probes) */
    uint8_t cycle;                      /* place 2 (work_f): counted on at each of its random moves; its low two bits pick the wait */
    uint8_t count;                      /* place 3 (work_g): frames of the step it is in */
    uint8_t ticks;                      /* place 4 (work_h): frames it has run (counted on; nothing reads it) */
    uint8_t armed;                      /* place 5 (work_i): 1 once it has been hit or the player was near: a hard hit then sends it to state 6 */
} Stage11Walker;
OBJECT_OWN_FITS(Stage11Walker);

/* The pieces it shatters into (kind $2D: stage11_misc.c's view of them) and the one it drops (kind $2E). */
typedef OBJECT_OWN_VIEW {
    uint8_t picture;                    /* place 0 (work_d): its frame's entry */
    uint8_t life;                       /* place 1 (work_e): frames before it becomes debris */
} Stage11Piece;
OBJECT_OWN_FITS(Stage11Piece);

enum WalkerState { WALKER_START, WALKER_WAIT, WALKER_FORWARD, WALKER_BACK, WALKER_HOP, WALKER_MOVE, WALKER_LAUNCH, WALKER_SHATTER };
enum HopStep { HOP_LAUNCH, HOP_RISE, HOP_FALL, HOP_STAND };
enum MoveStep { MOVE_PICK, MOVE_WALK, MOVE_LEAP, MOVE_CROUCH, MOVE_LAND, MOVE_STAND };

#define HIT_DEAD 0x80u
#define NEIGHBOUR_KIND 0x2Cu
#define WAIT_START 0x50u
#define NEAR_X 0x68u                    /* it wakes with the player nearer than this along X and $18 along Y */
#define NEAR_Y 0x18u
#define WALK_FORWARD_NEAR 0x4Cu         /* it stops walking toward him nearer than this... */
#define WALK_BACK_FAR 0x6Cu             /* ...and walks back till farther than this */
#define WALK_HEIGHT 0x0Cu
#define FLOOR_REQUEST (PROBE_FLOOR | PROBE_FLOOR_PUSH)
#define WALL_REQUEST (PROBE_WALL | PROBE_WALL_PUSH)
#define STOP_STATE_HOP 4u
#define HARD_HIT 5u
#define HOP_FRAME 0x38u
#define HOP_VY (-0x0300)                /* the hop's Y speed, whole (the fraction is 0) */
#define HOP_WAIT 0x08u
#define LANDED_FRAME 0x3Bu
#define LANDED_WAIT_HOP 0x0Cu
#define LANDED_WAIT_MOVE 0x18u
#define LANDED_SOUND 0x02u
#define STEP_SOUND 0x46u
#define STEP_SOUND_FRAME 0x2Du
#define DROP_KIND 0x2Eu
#define DROP_FROM_FRAME 0x2Du
#define FREE_FIRST 0x30u
#define FREE_END 0x40u
#define LEAP_VY (-0x0480)
#define LAUNCH_VY (-0x0300)
#define SHATTER_KIND 0x2Du
#define SHATTER_PIECES 8u
#define GONE_KIND 0x9Cu
#define FLOOR_COLUMNS_ALL 0x01u
#define WALL_BITS 0x02u
#define FRAME_BASE 0x29u                /* its hit box's row is by its frame less this */

/* A state or substate the routine has no handler for stops the run with a message. */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u has no handler (the table has entries up to %u)\n", routine, what, value, limit);
    exit(1);
}

static Stage11Walker *walker_of(Object *o)
{
    return OBJECT_OWN(Stage11Walker, o);
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 117C:73A WalkWhileFrameChangesD
 * WHAT IT DOES: It steps the list the table at $BF56 gives by `which` (0 or 1); on a frame that changes its X speed's high byte is the one the table
 * at $BF5A gives by its side and it moves along X.
 * WAITS: no.
 */
static void walk_while_frame_changes(unsigned slot, Object *o, unsigned which)
{
    if (object_play_list(slot, stage11_walker_list(which)) != FRAME_CHANGED)
        return;
    object_set_vx_whole(o, (int8_t)(stage11_walker_speed(walker_of(o)->side) >> 8));   /* the reference stores the high byte only: the fraction stays */
    object_apply_velocity_x(slot);
}

/*
 * @routine 117C:775 StopAtEdgeOrWall117C
 * WHAT IT DOES: Probes the floor (height $0C): unless all three columns under it are floor, and then the wall on its side, it restarts its animation
 * in state 4, substate 0. Otherwise its wait counts down and at 0 it restarts its animation in state 5, substate 0.
 * WAITS: no.
 */
static void stop_at_edge_or_wall(unsigned slot, Object *o)
{
    Stage11Walker *w = walker_of(o);
    unsigned side = (unsigned)w->side << 1;

    (void)object_probe_terrain(FLOOR_REQUEST, slot, WALK_HEIGHT, PROBE_LOOK_PLAIN);
    if ((g.tile_hit[0] & g.tile_hit[1] & g.tile_hit[2] & FLOOR_COLUMNS_ALL) != 0) {
        (void)object_probe_terrain(WALL_REQUEST, slot, WALK_HEIGHT, PROBE_LOOK_PLAIN);
        if (((g.tile_hit[side] | g.tile_hit[side + 1u]) & WALL_BITS) == 0) {
            if (--w->wait != 0)
                return;
            restart_animation(o);
            o->state = WALKER_MOVE;
            o->substate = 0;
            return;
        }
    }
    restart_animation(o);
    o->state = WALKER_HOP;
    o->substate = 0;
}

/*
 * @routine 117C:6F1 StartAndMakeNeighbourB
 * WHAT IT DOES: State 0. Its record, the next slot emptied and a kind $2C object started there at its place, its wait $50.
 * WAITS: no.
 */
static void start_and_make_neighbour(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    object_clear(slot + 1u);
    object_start_at_place(NEIGHBOUR_KIND, slot, slot + 1u);
    walker_of(o)->wait = WAIT_START;
}

/*
 * @routine 117C:705 EnterNextStateWhenHitOrPlayerNear
 * WHAT IT DOES: State 1. When it has taken a hit, or the player is within $68 along X and $18 along Y, it is armed and enters the next state.
 * WAITS: no.
 */
static void enter_next_state_when_hit_or_near(unsigned slot, Object *o)
{
    if (o->hit_taken == 0 && (object_distance_x(slot).distance >= NEAR_X || object_distance_y(slot).distance >= NEAR_Y))
        return;
    walker_of(o)->armed = 1;
    o->state++;
}

/*
 * @routine 117C:721 WalkForwardUntilNear117C
 * WHAT IT DOES: State 2. It walks with the first list, its side its facing; with the player less than $4C away along X it enters state 3. Then StopAtEdgeOrWall117C.
 * WAITS: no.
 */
static void walk_forward_until_near(unsigned slot, Object *o)
{
    walk_while_frame_changes(slot, o, 0);
    walker_of(o)->side = o->facing_left;
    if (object_distance_x(slot).distance < WALK_FORWARD_NEAR)
        o->state = WALKER_BACK;
    stop_at_edge_or_wall(slot, o);
}

/*
 * @routine 117C:7C6 WalkBackUntilFar117C
 * @routine 117C:7C5 NoOpStateB (the RTS before it, the early return here)
 * WHAT IT DOES: State 3. It walks with the second list, its side its facing turned round; with the player $6C or more away along X it enters state 2.
 * Then StopAtEdgeOrWall117C.
 * WAITS: no.
 */
static void walk_back_until_far(unsigned slot, Object *o)
{
    walk_while_frame_changes(slot, o, 1);
    walker_of(o)->side = (uint8_t)(o->facing_left ^ 0x01u);
    if (object_distance_x(slot).distance >= WALK_BACK_FAR)
        o->state = WALKER_FORWARD;
    stop_at_edge_or_wall(slot, o);
}

/* ---- state 4: the hop ---- */

/*
 * @routine 117C:7FC LaunchHopByFacing
 * WHAT IT DOES: Hop substate 0. Its X speed's high byte is the one the table at $C01E gives by its facing, its Y speed's high byte $FD, the
 * fractions 0, frame $38, a count of 8, and the substate goes on.
 * WAITS: no.
 */
static void launch_hop_by_facing(Object *o)
{
    o->vx = 0;
    o->vy = 0;
    o->vx = stage11_walker_hop_speed(o->facing_left);      /* both speeds were just zeroed above: the fractions are 0 */
    o->vy = HOP_VY;
    o->frame = HOP_FRAME;
    walker_of(o)->count = HOP_WAIT;
    o->substate++;
}

/*
 * @routine 117D:020 CountdownNextStepC
 * WHAT IT DOES: Hop substate 1. Its count goes down; at zero the substate goes on.
 * WAITS: no.
 */
static void countdown_next_step(Object *o)
{
    if (--walker_of(o)->count == 0)
        o->substate++;
}

/*
 * @routine 117D:029 LandInFront117D
 * WHAT IT DOES: Hop substate 2. On the row $D0 to $DF it lands with sound and debris (LandOnRowThenDebris117C); it falls and stops dead on landing (probe height $0C,
 * the first column of floor only), when it lands its count is $0C, its frame $3B and the substate goes on.
 * WAITS: no.
 */
static void land_in_front(unsigned slot, Object *o)
{
    stage11_land_on_row_then_debris(slot);
    if ((object_stop_on_landing(slot, WALK_HEIGHT, true, true) & PROBE_FLOOR) == 0)
        return;
    walker_of(o)->count = LANDED_WAIT_HOP;
    o->frame = LANDED_FRAME;
    o->substate++;
}

/*
 * @routine 117D:041 CountdownStopThenState2
 * WHAT IT DOES: Hop substate 3. Its count goes down; at zero its animation stops and it enters state 2.
 * WAITS: no.
 */
static void countdown_stop_then_state_2(Object *o)
{
    if (--walker_of(o)->count != 0)
        return;
    restart_animation(o);
    o->state = WALKER_FORWARD;
}

/* ---- state 5: its random moves ---- */

/*
 * @routine 117D:070 NextRandomMove117D
 * WHAT IT DOES: Move substate 0. Its cycle counts on and its wait is the one the table at $C093 gives by its low two bits; its side is the player's;
 * the substate is 1 or 2 at random.
 * WAITS: no.
 */
static void next_random_move(unsigned slot, Object *o)
{
    Stage11Walker *w = walker_of(o);

    w->cycle++;
    w->wait = stage11_walker_count(w->cycle);
    w->side = object_left_of_player(slot);
    o->substate = (uint8_t)((next_random(&g.random) & 0x01u) + 1u);
}

/*
 * @routine 117D:0E4 DropOnFrame117D
 * WHAT IT DOES: From frame $2D on it starts a kind $2E piece at its place in a free slot from $30, facing as it does, with its frame as the piece's.
 * WAITS: no.
 */
static void drop_on_frame(unsigned slot, Object *o)
{
    int to;

    if (o->frame < DROP_FROM_FRAME)
        return;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    object_start_at_place(DROP_KIND, slot, (unsigned)to);
    g.objects[to].facing_left = o->facing_left;
    OBJECT_OWN(Stage11Piece, &g.objects[to])->picture = o->frame;
}

/*
 * @routine 117D:097 WalkByList117D
 * WHAT IT DOES: Move substate 1. It is no longer armed and steps the list at $C0D1; at its end it is armed and enters state 3. On a new frame (sound $46 at
 * frame $2D) its X speed's high byte is the one the table at $C0CF gives by its side and it moves, turning round at an edge or a wall with height $0C
 * (BounceAtWalls); having turned, it drops a piece (DropOnFrame117D).
 * WAITS: no.
 */
static void walk_by_list(unsigned slot, Object *o)
{
    Stage11Walker *w = walker_of(o);
    FrameStep step;

    w->armed = 0;
    step = object_play_list(slot, stage11_walker_step_list());
    if (step == FRAME_LIST_ENDED) {
        w->armed = 1;
        o->state = WALKER_BACK;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    if (o->frame == STEP_SOUND_FRAME)
        sound_play(STEP_SOUND);
    object_set_vx_whole(o, (int8_t)(stage11_walker_step_speed(w->side) >> 8));   /* the reference stores the high byte only: the fraction stays */
    if (object_bounce_at_walls(slot, WALK_HEIGHT))
        drop_on_frame(slot, o);
}

/*
 * @routine 117D:102 LeapByDistance117D
 * WHAT IT DOES: Move substate 2. The substate goes on; its X speed is the word the table at $C12E gives by the player's distance over 32, turned round when its
 * side is 1; its Y speed is -$0480.
 * WAITS: no.
 */
static void leap_by_distance(unsigned slot, Object *o)
{
    unsigned reach = object_distance_x(slot).distance >> 5;

    o->substate++;
    o->vx = stage11_walker_leap(reach);
    o->vy = LEAP_VY;
    if (walker_of(o)->side != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 117D:13E ListThenSubstate117D
 * WHAT IT DOES: Move substate 3. It steps the list at $C155; when it ends its animation restarts and the substate goes on.
 * WAITS: no.
 */
static void list_then_substate(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage11_walker_crouch_list()) != FRAME_LIST_ENDED)
        return;
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 117D:15A ListLandThen117D
 * WHAT IT DOES: Move substate 4. It steps the list at $C182 and lands as in LandInFront117D; on landing sound 2, a count of $18, frame $3B and the substate goes on.
 * WAITS: no.
 */
static void list_land_then(unsigned slot, Object *o)
{
    (void)object_play_list(slot, stage11_walker_land_list());
    stage11_land_on_row_then_debris(slot);
    if ((object_stop_on_landing(slot, WALK_HEIGHT, true, true) & PROBE_FLOOR) == 0)
        return;
    sound_play(LANDED_SOUND);
    walker_of(o)->count = LANDED_WAIT_MOVE;
    o->frame = LANDED_FRAME;
    o->substate++;
}

/*
 * (the overlay's code at $C18B, the table at $C064's last entry: no routine of its own in the reference. Its disc bytes, sector 117D
 * offset $18B: DEC $35C0,X; BNE to the RTS; STZ $3408,X; STZ $3460,X; LDA #3; STA $27A8,X; RTS.)
 * WHAT IT DOES: Move substate 5. Its count goes down; at zero its animation stops and it enters state 3.
 * WAITS: no.
 */
static void countdown_stop_then_state_3(Object *o)
{
    if (--walker_of(o)->count != 0)
        return;
    restart_animation(o);
    o->state = WALKER_BACK;
}

/* ---- state 6: the launch, state 7: the shatter ---- */

/*
 * @routine 117D:19C LaunchAtPlayerSide117D
 * @routine 117D:1CE LandThenState3_117D
 * WHAT IT DOES: State 6. Its first substate: its X speed is the word the table at $C1CA gives by the player's side, its Y speed -$0300, frame $38, and the
 * substate goes on. After that it lands on the row $D0 to $DF with sound and debris, falls and stops dead on landing (probe height $0C, first column only);
 * landed, its animation restarts and it enters state 3.
 * WAITS: no.
 */
static void launch_at_player_side(unsigned slot, Object *o)
{
    if (o->substate == 0) {
        o->vx = stage11_walker_side_speed(object_left_of_player(slot));
        o->vy = LAUNCH_VY;
        o->frame = HOP_FRAME;
        o->substate++;
        return;
    }
    stage11_land_on_row_then_debris(slot);
    if ((object_stop_on_landing(slot, WALK_HEIGHT, true, true) & PROBE_FLOOR) == 0)
        return;
    restart_animation(o);
    o->state = WALKER_BACK;
}

/*
 * @routine 117D:1E4 ShatterEight117D
 * WHAT IT DOES: State 7. The next slot is emptied; with its Y screen not 0 it is gone. Otherwise up to eight kind $2D pieces are started at its place in free
 * slots from $30, facing as it does, each with its picture, life and speeds from a row of six of the table at $C247 (the speeds' high byte first); it stops when no
 * slot is free; then it becomes kind $9C, state 0.
 * WAITS: no.
 */
static void shatter_eight(unsigned slot, Object *o)
{
    object_clear(slot + 1u);
    if (object_y_screen(o) != 0) {
        object_clear(slot);
        return;
    }
    for (unsigned i = 0; i < SHATTER_PIECES; i++) {
        Stage11WalkerPiece row = stage11_walker_piece(i);
        int to = object_find_free(FREE_FIRST, FREE_END);
        Object *piece;

        if (to < 0)
            break;
        object_start_at_place(SHATTER_KIND, slot, (unsigned)to);
        piece = &g.objects[to];
        piece->facing_left = o->facing_left;
        OBJECT_OWN(Stage11Piece, piece)->picture = row.picture;
        OBJECT_OWN(Stage11Piece, piece)->life = row.life;
        piece->vx = row.vx;
        piece->vy = row.vy;
    }
    o->kind = GONE_KIND;
    o->state = 0;
}

/* ---- the checks the kind runs before its state ---- */

/*
 * @routine 117C:684 FaceThePlayerInSomeStatesB
 * WHAT IT DOES: In the states the table at $BE95 marks (2 and 3) it faces the player.
 * WAITS: no.
 */
static void face_the_player_in_some_states(unsigned slot, Object *o)
{
    if (stage11_walker_faces(o->state) != 0)
        o->facing_left = object_left_of_player(slot);
}

/*
 * @routine 117C:69D EnterState6WhenHitHard
 * WHAT IT DOES: Armed, in a state below 6 and hit by 5 or more, it enters state 6, substate 0.
 * WAITS: no.
 */
static void enter_state_6_when_hit_hard(Object *o)
{
    if (walker_of(o)->armed == 0 || o->state >= WALKER_LAUNCH || o->hit_taken < HARD_HIT)
        return;
    o->state = WALKER_LAUNCH;
    o->substate = 0;
}

/*
 * @routine 117C:6B9 EnterState7IfYHighOrFlagged
 * WHAT IT DOES: With its Y screen not 0, or bit 7 of its hit status set, it enters state 7.
 * WAITS: no.
 */
static void enter_state_7_if_gone_or_dead(Object *o)
{
    if (object_y_screen(o) != 0 || (o->hit_status & HIT_DEAD) != 0)
        o->state = WALKER_SHATTER;
}

/*
 * @routine 117C:6CB SetHitboxFromFrameRowsC
 * WHAT IT DOES: Its hit box is the row of the table at $C2D2 the byte of the table at $C2B9 gives by its frame less $29: X offset, Y offset, half width, half height.
 * WAITS: no.
 */
static void set_hitbox_from_frame_rows(Object *o)
{
    Stage11Box box = stage11_walker_box((uint8_t)(o->frame - FRAME_BASE));

    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 117C:653 CheckedJump117C653 (the table at $BE74: states 0 to 7)
 * @routine 117D:052 JumpByPhaseTable117D052 (the table at $C064: state 5's substates 0 to 5)
 * @routine 117C:7E2 JumpByPhaseTable117C7E2 (the table at $BFF4: state 4's substates 0 to 3)
 * @routine 117C:76E ProbeHeight12Tail117C
 * WHAT IT DOES: Kind $2B. Counts its ticks, then runs the checks FaceThePlayerInSomeStatesB, EnterState6WhenHitHard, EnterState7IfYHighOrFlagged and
 * SetHitboxFromFrameRowsC, then the handler of its state: 0 starts and makes its neighbour, 1 waits for a hit or the player, 2 walks toward him, 3 walks
 * back, 4 hops (by substate), 5 makes a random move (by substate), 6 launches at him, 7 shatters.
 * WAITS: no.
 */
void stage11_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];

    walker_of(o)->ticks++;
    face_the_player_in_some_states(slot, o);
    enter_state_6_when_hit_hard(o);
    enter_state_7_if_gone_or_dead(o);
    set_hitbox_from_frame_rows(o);
    switch (o->state) {
    case WALKER_START: start_and_make_neighbour(slot, o); break;
    case WALKER_WAIT: enter_next_state_when_hit_or_near(slot, o); break;
    case WALKER_FORWARD: walk_forward_until_near(slot, o); break;
    case WALKER_BACK: walk_back_until_far(slot, o); break;
    case WALKER_HOP:
        switch (o->substate) {
        case HOP_LAUNCH: launch_hop_by_facing(o); break;
        case HOP_RISE: countdown_next_step(o); break;
        case HOP_FALL: land_in_front(slot, o); break;
        case HOP_STAND: countdown_stop_then_state_2(o); break;
        default:
            /* JumpByPhaseTable117C7E2's table at $BFF4 on the disc (sector $1179): four words ($BFFC $C020 $C029 $C041), then code */
            stop_unhandled("stage11_kind_2b", "hop substate", o->substate, HOP_STAND);
        }
        break;
    case WALKER_MOVE:
        switch (o->substate) {
        case MOVE_PICK: next_random_move(slot, o); break;
        case MOVE_WALK: walk_by_list(slot, o); break;
        case MOVE_LEAP: leap_by_distance(slot, o); break;
        case MOVE_CROUCH: list_then_substate(slot, o); break;
        case MOVE_LAND: list_land_then(slot, o); break;
        case MOVE_STAND: countdown_stop_then_state_3(o); break;
        default:
            /* JumpByPhaseTable117D052's table at $C064 on the disc (sector $1179): six words ($C070 $C097 $C102 $C13E $C15A $C18B), then code */
            stop_unhandled("stage11_kind_2b", "move substate", o->substate, MOVE_STAND);
        }
        break;
    case WALKER_LAUNCH: launch_at_player_side(slot, o); break;
    case WALKER_SHATTER: shatter_eight(slot, o); break;
    default:
        /* CheckedJump117C653's table at $BE74 on the disc (sector $1179): eight words ($BEF1 .. $C1E4), then code */
        stop_unhandled("stage11_kind_2b", "state", o->state, WALKER_SHATTER);
    }
}
