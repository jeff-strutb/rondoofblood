/*
 * stage2_b_raft.c: stage 2's raft on the water (kind $2B) and what it throws (the record's
 * src/rondo/object/stage02_objects_d.c, 051D:66E to 051D:7CF). It floats and swings, carries the player standing on it, sinks
 * when he steps on, throws a piece (kind $4C) beside it each time, and breaks into six pieces (kind $4D) at the fourth.
 */
#include "audio/audio.h"
#include "data/stage2_b_tables.h"
#include "math/math.h"
#include "object/contact.h"
#include "object/stage2_b.h"

#define SPRITE_SET_RAFT 6u
#define FRAME_RAFT 1u
#define BOX_WIDTH 0x20u                 /* the block the player stands on: 32 by 16 */
#define BOX_HEIGHT 0x10u
#define SWING_SPEED 0x00B0u             /* the cosine's scale: the X speed's greatest, 8.8 */
#define SWING_STEP 0x0180u              /* the swing angle steps by this each frame, 8.8 of a turn (256 steps to the turn) */
#define PIECES_TO_BREAK 4u              /* the pieces thrown before the raft breaks up */
#define BOB_END 0x10u                   /* the bob's last step */
#define PIECE_KIND 0x4Cu                /* thrown beside the raft on each new touch */
#define BREAK_KIND 0x4Du                /* the six pieces it breaks into */
#define BREAK_SLOT_FIRST 0x10u          /* in the slots $10 to $15 */
#define BREAK_SLOT_END 0x16u
#define BREAK_SOUND 0x19u
#define SPAWN_FIRST 0x30u
#define SPAWN_END 0x40u
#define LOOP_CARRIES_PLAYER 0x01u       /* loop_flags bit 0: the raft is moving the player with it */
#define PUSH_CARRIED 0x10u              /* g.player_push bit 4: the player is pushed by the block's speed */

/* A new object of `kind` in slot `to`, at the raft's Y low byte and X (SetKindAndPlaceOfY051B). */
static void start_piece(unsigned slot, unsigned to, uint8_t kind)
{
    g.objects[to].kind = kind;
    g.objects[to].y_lo = g.objects[slot].y_lo;
    g.objects[to].x_lo = g.objects[slot].x_lo;
    g.objects[to].x_hi = g.objects[slot].x_hi;
}

/*
 * @routine 051D:7B7 StartPiece4CBeside051B
 * @routine 051D:7B9 SetKindAndPlaceOfY051B
 * WHAT IT DOES: Gives slot `to` kind $4C (the piece) and this object's Y low and X.
 * WAITS: no.
 */
static void throw_piece(unsigned slot, unsigned to)
{
    start_piece(slot, to, PIECE_KIND);
}

/*
 * @routine 051D:7CF BreakRaftIntoSix051B
 * WHAT IT DOES: Empties slots $10 to $15 and starts a kind $4D piece in each at this place, sound $19, and clears this object.
 * WAITS: no.
 */
static void break_into_six(unsigned slot)
{
    for (unsigned piece = BREAK_SLOT_FIRST; piece < BREAK_SLOT_END; piece++) {
        object_clear(piece);
        start_piece(slot, piece, BREAK_KIND);
    }
    sound_play(BREAK_SOUND);
    object_clear(slot);
}

/*
 * @routine 051D:6DE SwingAndDrift051B
 * WHAT IT DOES: X speed from the cosine of a 16-bit angle (work_e:work_d) times $B0; every full turn corrects X by how far it
 * has drifted from the kept map X (work_g).
 * WAITS: no.
 */
static void swing_and_drift(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint32_t product = scale_by_cosine(o->work_e, SWING_SPEED);
    unsigned angle = (unsigned)(o->work_e << 8 | o->work_d) + SWING_STEP;
    uint8_t map_x;

    o->vx_hi = (uint8_t)(product >> 16);
    o->vx_lo = (uint8_t)(product >> 8);
    o->work_d = (uint8_t)angle;
    o->work_e = (uint8_t)(angle >> 8);
    if (angle <= 0xFFFFu)
        return;
    o->work_d = 0;
    o->work_e = 0;
    o->x_frac = 0;
    map_x = (uint8_t)(g.scroll_x_lo[0] + o->x_lo);
    o->vx_hi = (uint8_t)(0u - (uint8_t)(map_x - o->work_g));
    o->vx_lo = 0;
}

/*
 * @routine 051D:736 CarryTouchingPlayer051B
 * WHAT IT DOES: With the player touching (a box $20 by $10): marks it in work_i (and work_l on a column hit) and, the player
 * standing still, pushes him by the object's X speed and sets loop flag bit 0; else clears that bit.
 * WAITS: no.
 */
static void carry_touching_player(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->work_i = 0;
    if (!object_contact_with_player(slot, BOX_WIDTH, BOX_HEIGHT)) {
        o->loop_flags &= (uint8_t)~LOOP_CARRIES_PLAYER;
        return;
    }
    if ((g.column_hit[0] | g.column_hit[1] | g.column_hit[2]) != 0)
        o->work_l = 1;
    o->work_i = 1;
    if ((g.objects[0].vx_lo | g.objects[0].vx_hi) != 0) {
        o->loop_flags &= (uint8_t)~LOOP_CARRIES_PLAYER;
        return;
    }
    g.player_push |= PUSH_CARRIED;
    g.push_x = (uint16_t)(o->vx_hi << 8 | o->vx_lo);
    o->loop_flags |= LOOP_CARRIES_PLAYER;
}

/*
 * @routine 051D:781 SinkAndThrowOnTouch051B
 * WHAT IT DOES: On a new touch, starts a bob (work_j) and, a free slot found, throws a piece, counting up to four in work_m;
 * while bobbing, takes Y from the table at $C7E6.
 * WAITS: no.
 */
static void sink_and_throw_on_touch(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    if (o->work_j != 0) {
        if (o->work_j == BOB_END) {
            o->work_j = 0;
            return;
        }
        o->y_lo = raft_bob_y(o->work_j);
        o->work_j++;
        return;
    }
    if (o->work_k == 0)
        return;
    o->work_j++;
    o->anim_step = 1;
    o->work_m++;
    to = object_find_free(SPAWN_FIRST, SPAWN_END);
    if (to < 0) {
        o->work_m--;
        return;
    }
    throw_piece(slot, (unsigned)to);
}

/*
 * @routine 051D:66E RaftOnWater051B
 * WHAT IT DOES: A floating platform. State 0 loads the record as sprite set 6 frame 1 and keeps its map X. After: steps the list
 * once started; at four in work_m breaks up; else swings, moves sideways unless holding the player while the screen scrolls,
 * checks for the player and sinks on a new touch (work_k marks a touch that began this frame).
 * WAITS: no.
 */
void stage2_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned map_x;

    if (object_load_if_new(slot)) {
        o->sprite_set = SPRITE_SET_RAFT;
        o->frame = FRAME_RAFT;
        map_x = (unsigned)g.scroll_x_lo[0] + o->x_lo;
        o->work_g = (uint8_t)map_x;
        o->work_f = (uint8_t)(g.x_hi_screen[0] + o->x_hi + (map_x > 0xFFu));
        return;
    }
    if (o->anim_step != 0)
        (void)object_step_frames(slot, raft_list());
    if (o->work_m >= PIECES_TO_BREAK) {
        break_into_six(slot);
        return;
    }
    swing_and_drift(slot);
    if ((o->loop_flags & LOOP_CARRIES_PLAYER) == 0 || (g.step_x_lo[0] | g.step_x_hi[0]) == 0)
        object_apply_velocity_x(slot);
    o->work_k = 0;
    o->work_l = o->work_i;
    carry_touching_player(slot);
    o->work_k = (uint8_t)((o->work_l ^ o->work_i) & o->work_i);
    sink_and_throw_on_touch(slot);
}
