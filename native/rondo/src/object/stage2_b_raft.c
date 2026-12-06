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

/* The raft's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t swing_angle;               /* the swing's angle (a turn is $10000) */
    uint16_t kept_x;                    /* its map X pixel, kept from its start: the swing's drift is corrected to it (its low byte alone is read) */
    uint8_t unused;
    uint8_t touching;                   /* 1 while the player touches it */
    uint8_t bob;                        /* the step of the bob it sinks by (0 not bobbing, to BOB_END) */
    uint8_t touch_began;                /* 1 for the frame a touch began */
    uint8_t touched_before;             /* the touch of the frame before, or 1 on a column hit */
    uint8_t pieces;                     /* the pieces thrown so far */
} Raft;
OBJECT_OWN_FITS(Raft);
#define RAFT_KEPT_X(o) (OBJECT_OWN(Raft, o)->kept_x)
#define RAFT_TOUCHING(o) (OBJECT_OWN(Raft, o)->touching)
#define RAFT_TOUCHED_BEFORE(o) (OBJECT_OWN(Raft, o)->touched_before)
#define RAFT_TOUCH_BEGAN(o) (OBJECT_OWN(Raft, o)->touch_began)
#define RAFT_BOB(o) (OBJECT_OWN(Raft, o)->bob)
#define RAFT_PIECES(o) (OBJECT_OWN(Raft, o)->pieces)
static inline uint16_t raft_swing_angle(const Object *o) { return OBJECT_OWN(const Raft, o)->swing_angle; }
static inline void raft_set_swing_angle(Object *o, uint16_t angle) { OBJECT_OWN(Raft, o)->swing_angle = angle; }

/* A new object of `kind` in slot `to`, at the raft's Y low byte and X (SetKindAndPlaceOfY051B). */
static void start_piece(unsigned slot, unsigned to, uint8_t kind)
{
    g.objects[to].kind = kind;
    g.objects[to].y = (uint32_t)object_px_y_in_screen(&g.objects[slot]) << 8;    /* whole: both callers emptied the slot, so the screen and the fraction are 0 */
    object_set_px_x(&g.objects[to], object_px_x(&g.objects[slot]));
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
 * WHAT IT DOES: X speed from the cosine of a 16-bit angle (raft_swing_angle) times $B0; every full turn corrects X by how far it
 * has drifted from the kept map X (RAFT_KEPT_X).
 * WAITS: no.
 */
static void swing_and_drift(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint32_t product = scale_by_cosine((uint8_t)(raft_swing_angle(o) >> 8), SWING_SPEED);
    unsigned angle = raft_swing_angle(o) + SWING_STEP;
    uint8_t map_x;

    o->vx = (int16_t)(product >> 8);
    raft_set_swing_angle(o, (uint16_t)angle);
    if (angle <= 0xFFFFu)
        return;
    raft_set_swing_angle(o, 0);
    o->x = (uint32_t)object_px_x(o) << 8;       /* the fraction is dropped */
    map_x = (uint8_t)(scroll_px_in_screen(g.scroll_x[0]) + object_px_x_in_screen(o));
    o->vx = (int16_t)(uint16_t)((0u - (unsigned)(map_x - RAFT_KEPT_X(o))) << 8);  /* the negated difference's low 8 bits as the whole speed: only the kept pixel's low part is read */
}

/*
 * @routine 051D:736 CarryTouchingPlayer051B
 * WHAT IT DOES: With the player touching (a box $20 by $10): marks it in RAFT_TOUCHING (and RAFT_TOUCHED_BEFORE on a column hit) and, the player
 * standing still, pushes him by the object's X speed and sets loop flag bit 0; else clears that bit.
 * WAITS: no.
 */
static void carry_touching_player(unsigned slot)
{
    Object *o = &g.objects[slot];

    RAFT_TOUCHING(o) = 0;
    if (!object_contact_with_player(slot, BOX_WIDTH, BOX_HEIGHT)) {
        o->loop_flags &= (uint8_t)~LOOP_CARRIES_PLAYER;
        return;
    }
    if ((g.column_hit[0] | g.column_hit[1] | g.column_hit[2]) != 0)
        RAFT_TOUCHED_BEFORE(o) = 1;
    RAFT_TOUCHING(o) = 1;
    if (g.objects[0].vx != 0) {
        o->loop_flags &= (uint8_t)~LOOP_CARRIES_PLAYER;
        return;
    }
    g.player_push |= PUSH_CARRIED;
    g.push_x = (uint16_t)o->vx;
    o->loop_flags |= LOOP_CARRIES_PLAYER;
}

/*
 * @routine 051D:781 SinkAndThrowOnTouch051B
 * WHAT IT DOES: On a new touch, starts a bob (RAFT_BOB) and, a free slot found, throws a piece, counting up to four in RAFT_PIECES;
 * while bobbing, takes Y from the table at $C7E6.
 * WAITS: no.
 */
static void sink_and_throw_on_touch(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    if (RAFT_BOB(o) != 0) {
        if (RAFT_BOB(o) == BOB_END) {
            RAFT_BOB(o) = 0;
            return;
        }
        object_set_px_y_in_screen(o, raft_bob_y(RAFT_BOB(o)));
        RAFT_BOB(o)++;
        return;
    }
    if (RAFT_TOUCH_BEGAN(o) == 0)
        return;
    RAFT_BOB(o)++;
    o->anim_step = 1;
    RAFT_PIECES(o)++;
    to = object_find_free(SPAWN_FIRST, SPAWN_END);
    if (to < 0) {
        RAFT_PIECES(o)--;
        return;
    }
    throw_piece(slot, (unsigned)to);
}

/*
 * @routine 051D:66E RaftOnWater051B
 * WHAT IT DOES: A floating platform. State 0 loads the record as sprite set 6 frame 1 and keeps its map X. After: steps the list
 * once started; at four in RAFT_PIECES breaks up; else swings, moves sideways unless holding the player while the screen scrolls,
 * checks for the player and sinks on a new touch (RAFT_TOUCH_BEGAN marks a touch that began this frame).
 * WAITS: no.
 */
void stage2_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned map_x;

    if (object_load_if_new(slot)) {
        o->sprite_set = SPRITE_SET_RAFT;
        o->frame = FRAME_RAFT;
        map_x = (unsigned)scroll_px_in_screen(g.scroll_x[0]) + object_px_x_in_screen(o);
        /* the map X as one word: the screens added over the pixel bytes added, the carry into the screen, wrapping in sixteen bits */
        RAFT_KEPT_X(o) = (uint16_t)(((g.x_hi_screen[0] + object_x_screen(o)) << 8) + map_x);
        return;
    }
    if (o->anim_step != 0)
        (void)object_play_list(slot, raft_list());
    if (RAFT_PIECES(o) >= PIECES_TO_BREAK) {
        break_into_six(slot);
        return;
    }
    swing_and_drift(slot);
    if ((o->loop_flags & LOOP_CARRIES_PLAYER) == 0 || g.step_x[0] == 0)
        object_apply_velocity_x(slot);
    RAFT_TOUCH_BEGAN(o) = 0;
    RAFT_TOUCHED_BEFORE(o) = RAFT_TOUCHING(o);
    carry_touching_player(slot);
    RAFT_TOUCH_BEGAN(o) = (uint8_t)((RAFT_TOUCHED_BEFORE(o) ^ RAFT_TOUCHING(o)) & RAFT_TOUCHING(o));
    sink_and_throw_on_touch(slot);
}
