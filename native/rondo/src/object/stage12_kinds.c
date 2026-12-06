/*
 * stage12_kinds.c: stage 12's own smaller kinds (the objects' overlay at sector 12D9), written from the reference C (src/rondo:
 * calls_b32.c, calls_b40.c, calls_b39.c, calls_b21.c, calls_b22.c, calls_b19.c, calls_b20.c, calls_b35.c, calls_b7.c) and checked
 * against the overlay's bytes on the disc. Kinds $20 and $21 are the secret route's (stage2s_kind_20, stage12s_kind_21), whose
 * code is byte for byte the same.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage12_tables.h"
#include "math/math.h"
#include "object/item_views.h"
#include "object/stage12.h"
#include "player/player.h"

#define LEADER_SLOT 0x10u               /* the boss whose place, facing and frame these follow */
#define SLOT_FREE_FIRST 0x30u           /* the free slots the kinds spawn into: $30 to $3F */
#define SLOT_FREE_END 0x40u
#define KIND_THROWN 0x9Au
#define KIND_ITEM 0x88u
#define KIND_PIECE 0x2Bu
#define KIND_SPENT 0x9Cu

static uint8_t random_byte(void)
{
    return next_random(&g.random);
}

/* ---- kind $22: the spewer ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t direction;                  /* place 0: counts its steps */
} Stage12Spewer;
OBJECT_OWN_FITS(Stage12Spewer);

#define SETTLE_X 0x020Cu                /* the level X it settles at */
#define SETTLE_Y 0xA8u

/*
 * @routine 12DA:66E SpewAndSettle12DA
 * WHAT IT DOES: Kind $22. Its record; then it steps round a ring, a thrown item (kind $9A, number 1, a random row) at each point
 * into every free slot from $30; with none free it becomes an item (kind $88) from its start at the level's X $020C, Y $A8, still.
 * WAITS: no.
 */
void stage12_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12Spewer *s = OBJECT_OWN(Stage12Spewer, o);
    uint16_t x;
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    for (;;) {
        unsigned direction = s->direction & 7u;

        /* Kind $22 is placed by the stream into an emptied slot and writes its speeds only here: their low bytes are 0 throughout. */
        o->vx = stage12_spew_step_x(direction);
        o->vy = stage12_spew_step_y(direction);
        object_apply_velocity(slot);
        s->direction++;
        to = object_find_free(SLOT_FREE_FIRST, SLOT_FREE_END);
        if (to < 0)
            break;
        object_start_at_place(KIND_THROWN, slot, (unsigned)to);
        THROWN_NUMBER(&g.objects[to]) = 1;
        THROWN_ROW(&g.objects[to]) = (uint8_t)(random_byte() & 0x07u);
    }
    o->kind = KIND_ITEM;
    o->state = 0;
    o->vx = 0;                          /* the speeds' low bytes are 0 (see above) */
    o->vy = 0;
    x = (uint16_t)(SETTLE_X - scroll_level_x(0));
    object_set_px_x(o, x);
    /* kind $22 comes only from the tile piece of record $10 (kind $A2 at its one break, no speed applied), placed by the stream at
       Y $B6 on screen 0 with no fraction (camera mode 0: no Y scroll); its ring steps are whole and, from direction 1 (the piece's
       break count), keep it within $1C above that: the low-byte write is the whole Y */
    o->y = (uint32_t)SETTLE_Y << 8;
}

/* ---- kind $26: the splash ---- */

/*
 * @routine 12DB:3FD ListSink12DB
 * WHAT IT DOES: Plays the list at $B411 and moves along Y; it goes at the list's end.
 * WAITS: no.
 */
static void splash_sink(unsigned slot)
{
    if (object_play_list(slot, stage12_sink_list()) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity_y(slot);
}

/*
 * @routine 12DB:39F LoadSplash12DB
 * WHAT IT DOES: Kind $26. Its record, then a random first step (X 0 to $1F less $18, Y 0 to $0F less $20), then a random speed pair
 * from two tables and its animation from the start; afterwards it sinks along its list.
 * WAITS: no.
 */
void stage12_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        splash_sink(slot);
        return;
    }
    (void)object_load_record(slot);
    /* Kind $26 starts in a slot object_find_free emptied (the arena's splash): both speeds' low bytes are 0. */
    o->vx = (int16_t)((uint16_t)(uint8_t)((random_byte() & 0x1Fu) - 0x18u) << 8);
    o->vy = (int16_t)((uint16_t)(uint8_t)((random_byte() & 0x0Fu) - 0x20u) << 8);
    object_apply_velocity(slot);
    o->vx = stage12_splash_vx(random_byte() & 0x03u);
    o->vy = stage12_splash_vy(random_byte() & 0x03u);
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* ---- kind $2B: a piece thrown out by the shield's burst ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t number;                     /* place 0: its number (0 to 7), which picks its speeds */
} Stage12Piece;
OBJECT_OWN_FITS(Stage12Piece);

#define PIECE_FRAME 0x17u

/*
 * @routine 12DB:110 FallUnlimitedThenClear12DB
 * WHAT IT DOES: It goes once it is below the screen's first (its Y screen 1 to $7F); else it falls without a limit and moves.
 * WAITS: no.
 */
static void piece_fall(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t screen = object_y_screen(o);

    if (screen != 0 && (screen & 0x80u) == 0) {
        object_clear(slot);
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 12DB:0A4 LoadPieceByWork12DB
 * WHAT IT DOES: Kind $2B. Its record, frame $17 and the speed pair its number gives; afterwards it falls until it is below the screen.
 * WAITS: no.
 */
void stage12_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12Piece *p = OBJECT_OWN(Stage12Piece, o);

    if (o->state != 0) {
        piece_fall(slot);
        return;
    }
    (void)object_load_record(slot);
    o->frame = PIECE_FRAME;
    o->vx = stage12_piece_vx(p->number);
    o->vy = stage12_piece_vy(p->number);
}

/* ---- kind $32: a box that rides slot $10 ---- */

#define BOX_FIRST_FRAME 0x43u           /* slot $10's frames with a box: $43 to $48 */
#define BOX_END_FRAME 0x49u

/*
 * @routine 12DD:69D BoxByLeader12DD
 * WHAT IT DOES: Kind $32. Its record; then, while slot $10's frame is $43 to $48, the box that frame gives, at slot $10's place and
 * facing; otherwise no box.
 * WAITS: no.
 */
void stage12_kind_32(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *leader = &g.objects[LEADER_SLOT];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (leader->frame >= BOX_FIRST_FRAME && leader->frame < BOX_END_FRAME) {
        unsigned row = (unsigned)(leader->frame - BOX_FIRST_FRAME);

        o->hitbox_dx = stage12_box_dx(row);
        o->hitbox_dy = stage12_box_dy(row);
        o->hitbox_half_w = stage12_box_half_w(row);
        o->hitbox_half_h = stage12_box_half_h(row);
        object_copy_place(LEADER_SLOT, slot);
        o->facing_left = leader->facing_left;
        return;
    }
    o->hitbox_half_w = 0;
    o->hitbox_half_h = 0;
}

/* ---- kind $33: the crossing over the water ---- */

#define CROSS_VX 0x04u
#define CROSS_VY 0x03u
#define CROSS_Y 0xFF60u                 /* it starts at this Y pixel (above the screen) */
#define CROSS_RASTER 0x0Bu
#define CROSS_RASTER_LINE 0xBFu
#define CROSS_END_SCREEN 0x02u

/*
 * @routine 12DD:6F9 FlyOverWater12DD
 * WHAT IT DOES: Kind $33. Its record, a step of X by 4, then it crosses down from Y $FF60 at 3 a frame under the raster effect $0B
 * (first line $BF) along its list, and goes with the effect cleared when its Y screen reaches 2.
 * WAITS: no.
 */
void stage12_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->vx = (int16_t)(CROSS_VX << 8);    /* kind $33 is placed by the stream into an emptied slot: the low byte is 0 */
        object_apply_velocity_x(slot);
        object_set_px_y(o, CROSS_Y);
        o->vy = (int16_t)(CROSS_VY << 8);
        g.raster_effect = CROSS_RASTER;
        g.raster_arg = CROSS_RASTER_LINE;
        return;
    }
    (void)object_play_list(slot, stage12_cross_list());
    object_apply_velocity_y(slot);
    if (object_y_screen(o) != CROSS_END_SCREEN)
        return;
    g.raster_effect = 0;
    g.raster_arg = 0;
    object_clear(slot);
}

/* ---- kind $36: a pop that rises ---- */

#define POP_SPRITE_ATTR 0x8Cu

/*
 * @routine 12DE:1E5 PopThenRise12DE
 * WHAT IT DOES: Kind $36. Its record, a random step of Y (0 to $0F less $1C), then a rise of $FE80; afterwards its attribute $8C, it
 * rises along its list and goes at the list's end.
 * WAITS: no.
 */
void stage12_kind_36(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        /* Kind $36 is placed by the stream into an emptied slot: the Y speed's low byte is 0 at the first write. */
        o->vy = (int16_t)((uint16_t)(uint8_t)((random_byte() & 0x0Fu) - 0x1Cu) << 8);
        object_apply_velocity_y(slot);
        o->vy = (int16_t)0xFE80;
        return;
    }
    o->sprite_attr = POP_SPRITE_ATTR;
    object_apply_velocity_y(slot);
    if (object_play_list(slot, stage12_pop_list()) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/* ---- kind $39: a bit that falls ---- */

#define FALL_FIRST_FRAME 0x8Du          /* its frame is $8D or $8E */
#define FALL_Y 0xFFF0u                  /* it starts above the screen at X 0 */
#define FALL_PULL 0x0018u
#define FALL_END_SCREEN 0x01u

/*
 * @routine 12DE:743 FallingBit12DE
 * WHAT IT DOES: Kind $39. Its record, X screen 0, Y $FFF0 and one of two frames at random; afterwards it falls ($18 a frame more
 * each frame) and goes when its Y screen reaches 1.
 * WAITS: no.
 */
void stage12_kind_39(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        object_set_x_screen(o, 0);
        object_set_px_y(o, FALL_Y);
        o->frame = (uint8_t)((random_byte() & 0x01u) + FALL_FIRST_FRAME);
        return;
    }
    o->vy = (int16_t)(o->vy + FALL_PULL);
    object_apply_velocity_y(slot);
    if (object_y_screen(o) != FALL_END_SCREEN)
        return;
    object_clear(slot);
}

/* ---- kind $3A: the aimed bit that bursts ---- */

#define BURST_SOUND 0x19u
#define BURST_COUNT 8u
#define BURST_Y 0xBEu
#define BURST_FLOOR 0xC0u               /* it bursts from this Y on the first screen */
#define AIM_SPEED 0x0600u
#define AIM_BELOW 0x0014u               /* the point it aims at: 20 on from the player's Y */
#define AIM_FALL_VY_HIGH 0xE0u

/*
 * @routine 12DE:71E StartEightAtBE_12DE
 * WHAT IT DOES: Sound $19 and eight pieces (kind $2B), numbered 0 to 7, at the object's place with Y $BE, in the free slots from $30
 * (it stops when there is none).
 * WAITS: no.
 */
static void start_eight(unsigned slot)
{
    sound_play(BURST_SOUND);
    for (unsigned number = 0; number < BURST_COUNT; number++) {
        int to = object_find_free(SLOT_FREE_FIRST, SLOT_FREE_END);

        if (to < 0)
            return;
        object_start_at_place(KIND_PIECE, slot, (unsigned)to);
        object_set_px_y(&g.objects[to], BURST_Y);      /* the burst object's Y screen is 0 (fall_then_burst tests it), which the piece took */
        OBJECT_OWN(Stage12Piece, &g.objects[to])->number = (uint8_t)number;
    }
}

/*
 * @routine 12DE:6EC FallThenBurst12DE
 * WHAT IT DOES: Plays its list and moves; on the first screen from Y $C0 it starts the eight pieces and goes.
 * WAITS: no.
 */
static void fall_then_burst(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage12_burst_list());
    object_apply_velocity(slot);
    if (object_y_screen(o) != 0)
        return;
    if (object_px_y_in_screen(o) < BURST_FLOOR)
        return;
    start_eight(slot);
    object_clear(slot);
}

/*
 * @routine 12DE:6B6 LoadAimFromAbove12DE
 * @routine 12DF:016 Slot16FrameIn74To76_12DF
 * WHAT IT DOES: Kind $3A. Its record, a step of X by slot $10's facing and $E0 of Y, then a speed of $0600 at the angle to the point
 * 20 on from the player's Y; afterwards it falls and bursts.
 * WAITS: no.
 */
void stage12_kind_3a(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *p = &g.objects[PLAYER_SLOT];
    uint8_t angle;

    if (o->state != 0) {
        fall_then_burst(slot);
        return;
    }
    (void)object_load_record(slot);
    /* Kind $3A starts in slot $13 emptied by object_clear (the walker's w2_shoot): its speeds' low bytes are 0. */
    o->vx = stage12_above_step(g.objects[LEADER_SLOT].facing_left);
    o->vy = (int16_t)(AIM_FALL_VY_HIGH << 8);
    object_apply_velocity(slot);
    angle = angle_between_offset(object_px_x(o), object_px_y(o), object_px_x(p), object_px_y(p), 0x0000, AIM_BELOW);
    object_set_velocity_from_angle(o, angle, AIM_SPEED);
}

/* ---- kind $3B: the shield on slot $10 ---- */

#define SHIELD_FIRST_FRAME 0x74u        /* slot $10's frames with the shield: $74 to $76 */
#define SHIELD_END_FRAME 0x77u
#define SHIELD_BOX_ON 0x82u
#define SHIELD_STRUCK_BELOW 0x05u       /* a hit of 1 to 4 sets it off */
#define SUB_MODE_OFF 0x04u
#define BOUNCE_VY 0xFE00u               /* the player's Y speed when it throws him */
#define BOUNCE_PAD_FRAMES 2u

typedef OBJECT_OWN_VIEW {
    uint8_t struck;                     /* place 0: 1 once struck lightly */
} Stage12Shield;
OBJECT_OWN_FITS(Stage12Shield);

/*
 * @routine 12DE:783 ShieldOnSlot10_12DE
 * WHAT IT DOES: Kind $3B. Its record with the box on. Unless the sub-mode is 4 and slot $10's frame is $74 to $76, it has no box and is
 * not struck. Otherwise it is at slot $10's place and facing with a box and offsets by the frame; a light hit (1 to 4) sets it off,
 * and once off it moves at the offsets as a speed, takes the player to its place, throws him up ($FE00) and holds his pad for 2
 * frames.
 * WAITS: no.
 */
void stage12_kind_3b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage12Shield *s = OBJECT_OWN(Stage12Shield, o);
    const Object *leader = &g.objects[LEADER_SLOT];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->hitbox_on |= 0x80u;
        return;
    }
    if (g.game_sub_mode != SUB_MODE_OFF) {
        object_copy_place(LEADER_SLOT, slot);
        if (leader->frame >= SHIELD_FIRST_FRAME && leader->frame < SHIELD_END_FRAME) {
            unsigned row = (unsigned)(leader->frame - SHIELD_FIRST_FRAME);

            o->facing_left = leader->facing_left;
            o->hitbox_on = SHIELD_BOX_ON;
            o->hitbox_dx = stage12_shield_dx(row);
            o->hitbox_dy = stage12_shield_dy(row);
            if (s->struck == 0) {
                if (o->hit_taken != 0 && o->hit_taken < SHIELD_STRUCK_BELOW)
                    s->struck = 1;
                return;
            }
            /* The shield's slot was emptied by object_clear (w2_load) and its speeds are written only here, high bytes alone (negation
               keeps a low byte of 0): both low bytes are 0. */
            o->vx = (int16_t)((uint16_t)o->hitbox_dx << 8);
            o->vy = (int16_t)((uint16_t)o->hitbox_dy << 8);
            if (o->facing_left != 0)
                object_negate_velocity_x(slot);
            object_apply_velocity(slot);
            object_copy_place(slot, PLAYER_SLOT);
            object_copy_place(LEADER_SLOT, slot);
            g.objects[PLAYER_SLOT].vy = (int16_t)BOUNCE_VY;
            player_force_pad(BOUNCE_PAD_FRAMES, 0);
            return;
        }
    }
    o->hitbox_on = 0;
    s->struck = 0;
}
