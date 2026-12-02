/*
 * maria_items.c: the objects of Maria's items that this file owns. Each item she throws or uses makes an object whose kind is
 * the item's number (she puts it in slot 5, or 8), and some make more objects.
 *
 * Item 3 (kind 3) flies along an angle at a speed that grows, turning a little every eighth frame. Item 4's object (kind 4)
 * is her own hitbox where she stands. Item 6 (kind 6) walks the terrain, then breaks into six pieces (kind 20) that fly out.
 * Item 7's part (kind 7) follows the attack's object. Item 8 is eight objects (kind 8, slots 5 to 12), each circling out
 * along its own angle while it scales its fall by the cosine. Kind 9 is four pieces in slots 5 to 8.
 *
 * Each kind's handler runs the routine its state names (a state past a kind's last does nothing: the original would have run
 * on through the bytes after its table, which no object reaches).
 */
#include "audio/audio.h"
#include "data/maria_d4_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "player/maria_d4.h"

/* Maria is object 0. */
#define MARIA (&g.objects[0])

/* Object columns by their use on these objects. */
#define HIT_KIND(o) ((o)->work_n)           /* the kind of hit the object gives what it strikes */
#define HIT_RESULT(o) ((o)->work_p)         /* what the stage's hit handler made of its strike: 1 hit, 2 deflected */
#define HIT_BY_SLOT(o) ((o)->work_o)        /* the slot of the object whose hit test found this one */
#define ANIMATION(o) ((o)->work_a)          /* the animation in play */
#define ANIMATION_TIMER(o) ((o)->hurt_timer)/* frames left on the animation's step ($FF stopped); the pieces use it as their own timer */
#define FLY_ANGLE(o) ((o)->work_d)          /* items 3 and 8: the angle the velocity is set along */
#define FLY_SPEED_LO(o) ((o)->work_e)       /* item 3: its speed's low byte */
#define FLY_SPEED_HI(o) ((o)->work_f)       /* item 3: its speed's high byte */
#define FALL_LO(o) ((o)->work_h)            /* the pull maria_object_fall_capped adds to the Y speed each frame: low byte */
#define FALL_HI(o) ((o)->work_i)            /* and its high byte */
#define ATTACK_SLOT(o) ((o)->work_d)        /* item 7's part: the slot of the attack's object it follows */

enum {
    SLOT_ITEM = 5,                          /* the slot item objects are made in (item 3, 6, 8 may also use 8) */
    BELOW_SCREEN = 1, ABOVE = 0xFF,         /* Y high bytes */

    /* item 7's part, kind 7 */
    PART_SPRITE_SET = 3, PART_FRAME = 0x13, PART_DOWN = 7, PART_HITBOX_DY = 6, PART_HALF = 8, PART_HIT_KIND = 0x0C,

    /* item 4's object, kind 4 */
    ITEM4_HALF_H = 0x10, ITEM4_HALF_W = 4, ITEM4_HITBOX_DY = 0x0E, ITEM4_HIT_KIND = 0x0D,

    /* kind 9 */
    PIECE9_FIRST = 5, PIECE9_LAST = 8, KIND9 = 9, PIECE9_TIMER = 0x20, PIECE9_FIRST_FRAME = 0x0D, PIECE9_SPRITE_SET = 1,
    PIECE9_PULL = 0x38,

    /* the fall of kind 12's start */
    FALL7_PULL = 0x38, FALL7_ANIMATION = 7,

    /* item 3, kind 3 */
    I3_ACROSS = -0x10, I3_DOWN = -0x10, I3_HITBOX_DY = 4, I3_HITBOX_DX = 5, I3_HALF_H = 0x20, I3_HALF_W = 0x10,
    I3_HIT_KIND = 0x0C, I3_SPEED_HI = 2, I3_ANIMATION = 8, I3_HIT_KIND_LATE = 0x0D, I3_SPEED_STEP = 0x30,
    I3_TURN_EVERY = 7, I3_EDGE_LEFT = 0x30, I3_EDGE_RIGHT = 0xD0,

    /* item 6, kind 6, and its pieces, kind 20 */
    I6_ACROSS = 2, I6_DOWN = -2, I6_HALF_H = 8, I6_HALF_W = 5, I6_SPEED_X = 9, I6_SPEED_Y = 7, I6_FALL_LO = 0x24,
    I6_HIT_KIND = 0x0C, I6_SPRITE_SET = 1, I6_FRAME = 0x2D, I6_LAND_ANIMATION = 0x0B, I6_LAND_SPEED_Y = 0x0E,
    I6_LAND_BIT = 0x10, I6_PROBE_DOWN = 8, I6_LAST_PIECE_SLOT = 0x0B, KIND_I6_PIECE = 0x14, I6_BROKEN_FRAME = 0x30,
    I6_BROKEN_TIMER = 0x20,
    P6_FIRST_SLOT = 6, P6_FALL_LO = 0xD0, P6_FALL_HI = 0xFF, P6_HALF_H = 4, P6_HALF_W = 6, P6_DX = 0xFC, P6_HIT_KIND = 5,

    /* item 8, kind 8 */
    KIND8 = 8, I8_LAST_SLOT = 12, I8_SOUND = 0x0A, I8_ACROSS = 2, I8_DOWN = -2, I8_HALF_H = 8, I8_HALF_W = 5, I8_HIT_KIND = 6,
    I8_SPEED_X = 0x0F, I8_SPEED = 0x80, I8_TURN = 4, STRUCK = 2
};

/* ---- kind 9 ---- */

/*
 * @routine 01E1:31D MariaObjectSetFall
 * WHAT IT DOES: Pulls an object down: its Y speed made larger by `pull` (the original took the low byte's sum and its carry
 * separately). The same bytes as Richter's (RichterObjectSetFall).
 * WAITS: no.
 */
static void object_set_fall(unsigned slot, uint8_t pull)
{
    Object *o = &g.objects[slot];
    uint16_t speed = (uint16_t)(o->vy_hi << 8 | o->vy_lo);

    speed = (uint16_t)(speed + pull);
    o->vy_hi = (uint8_t)(speed >> 8);
    o->vy_lo = (uint8_t)speed;
}

/*
 * @routine 01E2:52B MariaObjectKind9
 * WHAT IT DOES: The handler of kind 9, four pieces in slots 5 to 8. State 0: the piece in slot 5 first empties slots 6 to 8
 * and makes them kind 9 too; each starts from her (her facing and flip, then facing right) where she is, with its X speed by
 * slot (the table of four), the even slots also Y speed entry 0, its timer $20, frame $0D on by slot, sprite set 1, state 1.
 * State 1: moves (against the scroll), falls by $38 a frame, and is cleared when its timer runs out.
 * WAITS: no.
 */
void maria_object_kind9(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned piece, index;
    uint16_t speed;

    if (o->state != 0) {
        maria_object_move(slot);
        object_set_fall(slot, PIECE9_PULL);
        if (--ANIMATION_TIMER(o) == 0)
            object_clear(slot);
        return;
    }
    if (slot == PIECE9_FIRST) {
        for (piece = PIECE9_FIRST + 1; piece <= PIECE9_LAST; piece++) {
            object_clear(piece);
            g.objects[piece].kind = KIND9;
        }
    }
    maria_object_from_player(slot);
    o->facing_left = 0;
    maria_object_at_player_place(slot);
    index = slot - PIECE9_FIRST;
    speed = maria_d4_table16(MD4_PIECE_SPEEDS_X, index);
    o->vx_hi = (uint8_t)(speed >> 8);
    o->vx_lo = (uint8_t)speed;
    if ((slot & 1) == 0)
        maria_set_velocity_y_from_table(slot, 0);
    ANIMATION_TIMER(o) = PIECE9_TIMER;
    o->frame = (uint8_t)(index + PIECE9_FIRST_FRAME);
    o->sprite_set = PIECE9_SPRITE_SET;
    maria_object_next_state(slot);
}

/*
 * @routine 01E2:5A1 MariaObjectFallStart7
 * WHAT IT DOES: An object falls by $0038 a frame (the pull its own columns hold), with animation 7 and its next state.
 * WAITS: no.
 */
void maria_object_fall_start7(unsigned slot)
{
    Object *o = &g.objects[slot];

    FALL_LO(o) = FALL7_PULL;
    FALL_HI(o) = 0;
    maria_object_start_animation(slot, FALL7_ANIMATION);
}

/* ---- item 7's part, item 4's object ---- */

/*
 * @routine 01E2:497 MariaItem7Part
 * WHAT IT DOES: The handler of kind 7, item 7's part. While the attack's object (the slot in its work_d) is out, it sits 7
 * rows below it, with its facing and flip, sprite set 3 frame $13, an 8 by 8 hitbox 6 down, live, hit kind $0C. When the
 * attack's object is gone it makes sure her kind-3 companion is out (maria_claim_kind3_slot) and is cleared, unless
 * g.kind7_caught is set: then (the stage's object has caught it) it is cleared at once without that, and the item in hand is
 * taken away. g.kind7_caught is cleared in every case it was read as set.
 * WAITS: no.
 */
void maria_item7_part(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *attack = &g.objects[ATTACK_SLOT(o)];
    uint16_t y;

    if (attack->kind == 0) {
        if (g.kind7_caught == 0) {
            maria_claim_kind3_slot();
        } else {
            g.kind7_caught = 0;
            g.stage_field_93 = 0;           /* the item in hand (zField93) */
        }
        object_clear(slot);
        return;
    }
    o->sprite_set = PART_SPRITE_SET;
    o->frame = PART_FRAME;
    o->x_lo = attack->x_lo;
    o->x_hi = attack->x_hi;
    y = (uint16_t)((attack->y_hi << 8 | attack->y_lo) + PART_DOWN);
    o->y_hi = (uint8_t)(y >> 8);
    o->y_lo = (uint8_t)y;
    o->sprite_flip = attack->sprite_flip;
    o->facing_left = attack->facing_left;
    o->hitbox_dy = PART_HITBOX_DY;
    o->hitbox_half_h = PART_HALF;
    o->hitbox_half_w = PART_HALF;
    o->hitbox_on = 1;
    HIT_KIND(o) = PART_HIT_KIND;
    if (g.kind7_caught != 0) {
        g.kind7_caught = 0;
        g.stage_field_93 = 0;
        object_clear(slot);
    }
}

/*
 * @routine 01E2:509 MariaItem4Object
 * WHAT IT DOES: The handler of kind 4, item 4's object: where she is, with a hitbox $10 high, 4 wide and $0E down, hit kind
 * $0D; cleared once her Y's high byte is 1 (she is below the first screen).
 * WAITS: no.
 */
void maria_item4_object(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (MARIA->y_hi == BELOW_SCREEN) {
        object_clear(slot);
        return;
    }
    o->hitbox_half_h = ITEM4_HALF_H;
    o->hitbox_half_w = ITEM4_HALF_W;
    o->hitbox_dy = ITEM4_HITBOX_DY;
    HIT_KIND(o) = ITEM4_HIT_KIND;
    maria_object_at_player_place(slot);
}

/* ---- item 3, kind 3 ---- */

/*
 * @routine 01E2:747 MariaItem3Start
 * WHAT IT DOES: State 0 of item 3's object: her facing and flip; $10 back and $10 up from her; a hitbox $20 by $40 (half
 * sizes $20 high and $10 wide) at 5 across and 4 down, live, hit kind $0C; its angle by facing (the angles table), speed
 * $0200; then animation 8 and its next state.
 * WAITS: no.
 */
static void item3_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_from_player(slot);
    maria_object_at_player(slot, I3_ACROSS, I3_DOWN);
    o->hitbox_dy = I3_HITBOX_DY;
    o->hitbox_dx = I3_HITBOX_DX;
    o->hitbox_half_h = I3_HALF_H;
    o->hitbox_half_w = I3_HALF_W;
    o->hitbox_on = 1;
    HIT_KIND(o) = I3_HIT_KIND;
    FLY_ANGLE(o) = maria_d4_table8(MD4_ITEM3_ANGLES, o->facing_left);
    FLY_SPEED_LO(o) = 0;
    FLY_SPEED_HI(o) = I3_SPEED_HI;
    maria_object_start_animation(slot, I3_ANIMATION);
}

/*
 * @routine 01E2:78F MariaItem3Fly
 * WHAT IT DOES: State 1 of item 3's object: it moves (against the scroll). While its animation runs its angle turns by the
 * turns table's entry for the way it faces and its velocity follows. When the animation has stopped: hit kind $0D, the next
 * animation (the one after the one that ran) and its next state.
 * WAITS: no.
 */
static void item3_fly(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_move(slot);
    if (maria_object_animation_ended_after_tick(slot)) {
        HIT_KIND(o) = I3_HIT_KIND_LATE;
        maria_object_set_animation(slot, (uint8_t)(ANIMATION(o) + 1));
        maria_object_next_state(slot);
        return;
    }
    FLY_ANGLE(o) = (uint8_t)(FLY_ANGLE(o) + maria_d4_table8(MD4_ITEM3_TURNS, o->facing_left));
    maria_object_velocity_from_work(slot);
}

/*
 * @routine 01E2:7CA MariaItem3Rush
 * WHAT IT DOES: State 2 of item 3's object: it animates; its speed grows by $0030 a frame; every eighth frame (g.wave_counter)
 * its angle turns by the turns table's second pair (entry facing + 2); its velocity follows and it moves (against the scroll).
 * On a screen past the first (X high byte not 0) with its X low byte from $30 to $CF it is cleared.
 * WAITS: no.
 */
static void item3_rush(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    maria_object_animation_tick(slot);
    speed = (uint16_t)((FLY_SPEED_HI(o) << 8 | FLY_SPEED_LO(o)) + I3_SPEED_STEP);
    FLY_SPEED_HI(o) = (uint8_t)(speed >> 8);
    FLY_SPEED_LO(o) = (uint8_t)speed;
    if ((g.wave_counter & I3_TURN_EVERY) == 0)
        FLY_ANGLE(o) = (uint8_t)(FLY_ANGLE(o) + maria_d4_table8(MD4_ITEM3_TURNS, o->facing_left + 2u));
    maria_object_velocity_from_work(slot);
    maria_object_move(slot);
    if (o->x_hi != 0 && o->x_lo >= I3_EDGE_LEFT && o->x_lo < I3_EDGE_RIGHT)
        object_clear(slot);
}

/*
 * @routine 01E2:73B MariaItem3
 * WHAT IT DOES: The handler of item 3's object (kind 3): runs its state's routine (start, fly, rush).
 * WAITS: no.
 */
void maria_item3(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: item3_start(slot); break;
    case 1: item3_fly(slot); break;
    case 2: item3_rush(slot); break;
    default: break;
    }
}

/* ---- item 6, kind 6, and its pieces, kind 20 ---- */

/*
 * @routine 01E3:138 MariaItem6PieceHitbox
 * WHAT IT DOES: An item piece's hitbox: $08 high, $0C wide (half sizes 4 and 6), 4 to the left, live; hit kind 5; animation 0
 * and its next state.
 * WAITS: no.
 */
void maria_item6_piece_hitbox(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->hitbox_half_h = P6_HALF_H;
    o->hitbox_half_w = P6_HALF_W;
    o->hitbox_dx = P6_DX;
    o->hitbox_on = 1;
    HIT_KIND(o) = P6_HIT_KIND;
    maria_object_start_animation(slot, 0);
}

/*
 * @routine 01E3:156 MariaItem6PieceFly
 * WHAT IT DOES: An item 6 piece after its start: it animates, moves (against the scroll) and falls (its own pull, held at
 * $0700), and is cleared above the screen.
 * WAITS: no.
 */
static void item6_piece_fly(unsigned slot)
{
    maria_object_animation_tick(slot);
    maria_object_move(slot);
    maria_object_fall_capped(slot);
    if (g.objects[slot].y_hi == ABOVE)
        object_clear(slot);
}

/*
 * @routine 01E3:107 MariaItem6Piece
 * WHAT IT DOES: The handler of kind 20, one of item 6's pieces (slots 6 to 11). State 0: its facing, Y speed and X speed entry
 * by its slot less 6 (the tables of six), a fall of $FFD0 a frame (rising), then its hitbox (maria_item6_piece_hitbox). Later
 * states: it flies.
 * WAITS: no.
 */
void maria_item6_piece(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned index = slot - P6_FIRST_SLOT;

    if (o->state != 0) {
        item6_piece_fly(slot);
        return;
    }
    o->facing_left = maria_d4_table8(MD4_PIECE_FACINGS, index);
    FALL_LO(o) = P6_FALL_LO;
    FALL_HI(o) = P6_FALL_HI;
    o->vy_lo = maria_d4_table8(MD4_PIECE_VY_LO, index);
    o->vy_hi = maria_d4_table8(MD4_PIECE_VY_HI, index);
    maria_set_velocity_x_from_table(slot, maria_d4_table8(MD4_PIECE_VX, index));
    maria_object_facing_velocity(slot);
    maria_item6_piece_hitbox(slot);
}

/*
 * @routine 01E3:00A MariaItem6
 * WHAT IT DOES: The handler of item 6's object (kind 6), by state. 0: her facing and flip, 2 across and 2 up from her, a
 * hitbox $10 by $0A (half sizes 8 and 5), live; X speed entry 9 the way it faces, Y speed entry 7, a fall of $0024, hit kind
 * $0C, sprite set 1, frame $2D, its next state. 1: it moves and falls (held at $0700); below the screen it is cleared; on the
 * way down (not rising, not above the map) with solid ground 8 rows below and none at its feet it lands: its Y up by how far
 * into the tile the ground is, stopped, its Y fraction cleared, Y speed entry $0E when the ground is the kind with bit 4,
 * animation $0B. With something of bit 1 ahead (across by the wall table, by facing) it stops along X. 2: it moves; when its
 * animation has ended, slots 6 to $0B are emptied and become pieces of kind 20 at slot 5's place and flip, and it shows frame
 * $30 for $20 frames. 3 on: it moves until that timer runs out, then is cleared.
 * WAITS: no.
 */
void maria_item6(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *lead = &g.objects[SLOT_ITEM];
    uint8_t found, depth;
    unsigned piece;

    switch (o->state) {
    case 0:
        maria_object_from_player(slot);
        maria_object_at_player(slot, I6_ACROSS, I6_DOWN);
        o->hitbox_half_h = I6_HALF_H;
        o->hitbox_half_w = I6_HALF_W;
        o->hitbox_on = 1;
        maria_set_velocity_x_from_table(slot, I6_SPEED_X);
        maria_object_facing_velocity(slot);
        maria_set_velocity_y_from_table(slot, I6_SPEED_Y);
        FALL_LO(o) = I6_FALL_LO;
        FALL_HI(o) = 0;
        HIT_KIND(o) = I6_HIT_KIND;
        o->sprite_set = I6_SPRITE_SET;
        o->frame = I6_FRAME;
        maria_object_next_state(slot);
        return;
    case 1:
        maria_object_move(slot);
        maria_object_fall_capped(slot);
        if (o->y_hi == BELOW_SCREEN) {
            object_clear(slot);             /* the record goes through MariaKind2Clear, which is only ClearObject */
            return;
        }
        if (o->y_hi != ABOVE && !(o->vy_hi & 0x80)) {
            found = maria_object_probe_below_any(slot, I6_PROBE_DOWN, &depth);
            if (found != 0 && maria_object_probe_below(slot, 0) == 0) {
                found = maria_object_probe_below_any(slot, I6_PROBE_DOWN, &depth);
                o->y_lo = (uint8_t)(o->y_lo - depth);
                maria_object_stop(slot);
                o->y_frac = 0;
                if (found & I6_LAND_BIT)
                    maria_set_velocity_y_from_table(slot, I6_LAND_SPEED_Y);
                maria_object_start_animation(slot, I6_LAND_ANIMATION);
                return;
            }
        }
        if (maria_object_probe_at_bit1(slot, (int8_t)maria_d4_table8(MD4_KIND2_WALL_AHEAD, o->facing_left), 0) != 0)
            maria_object_stop_x(slot);
        return;
    case 2:
        maria_object_move(slot);
        if (!maria_object_animation_ended_after_tick(slot))
            return;
        for (piece = slot + 1;; piece++) {
            Object *p = &g.objects[piece];

            object_clear(piece);
            p->x_lo = lead->x_lo;
            p->x_hi = lead->x_hi;
            p->y_lo = lead->y_lo;
            p->y_hi = lead->y_hi;
            p->kind = KIND_I6_PIECE;
            p->sprite_flip = lead->sprite_flip;
            if (piece == I6_LAST_PIECE_SLOT)
                break;
        }
        o->frame = I6_BROKEN_FRAME;
        ANIMATION_TIMER(o) = I6_BROKEN_TIMER;
        maria_object_next_state(slot);
        return;
    default:
        maria_object_move(slot);
        if (--ANIMATION_TIMER(o) == 0)
            object_clear(slot);
        return;
    }
}

/* ---- item 8, kind 8 ---- */

/*
 * @routine 01E3:182 MariaItem8
 * WHAT IT DOES: The handler of item 8's objects (kind 8, slots 5 to 12). State 0: the one in slot 5 makes slots 6 to 12 kind
 * 8 as well and sounds $0A; each starts from her (her facing and flip, 2 across and 2 up), a hitbox $10 by $0A (half sizes 8
 * and 5), live, hit kind 6, X speed entry $0F the way it faces, then facing right, with its own angle, delay and animation by
 * slot less 5 (the three tables of eight). Later: while its delay runs it shows no frame and moves against the scroll; then
 * its Y speed is $0080 scaled by the cosine of its angle (the angle then turns by 4 a frame) and it moves. Struck by an object
 * whose hitbox is 2 (striking) with its hit result 1 or 2, it ends next frame (animation timer 1, hit result and hitbox
 * cleared). When its animation has ended, the item's first use is due again and it is cleared.
 * The record also adds a table byte (by slot) to $80 and leaves the sum unused; that add is not made here.
 * WAITS: no.
 */
void maria_item8(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned index = slot - SLOT_ITEM;
    unsigned other;
    uint16_t vy;

    if (o->state == 0) {
        if (slot == SLOT_ITEM) {
            for (other = SLOT_ITEM + 1; other <= I8_LAST_SLOT; other++)
                g.objects[other].kind = KIND8;
            sound_play(I8_SOUND);
        }
        maria_object_from_player(slot);
        maria_object_at_player(slot, I8_ACROSS, I8_DOWN);
        o->hitbox_half_h = I8_HALF_H;
        o->hitbox_half_w = I8_HALF_W;
        o->hitbox_on = 1;
        HIT_KIND(o) = I8_HIT_KIND;
        maria_set_velocity_x_from_table(slot, I8_SPEED_X);
        maria_object_facing_velocity(slot);
        FLY_ANGLE(o) = maria_d4_table8(MD4_ITEM8_ANGLES, index);
        o->anim_timer = maria_d4_table8(MD4_ITEM8_TIMERS, index);
        o->facing_left = 0;
        maria_object_start_animation(slot, maria_d4_table8(MD4_ITEM8_ANIMATIONS, index));
        return;
    }
    if (o->anim_timer != 0) {
        o->frame = 0;
        o->anim_timer--;
        maria_object_against_scroll(slot);
        return;
    }
    vy = (uint16_t)(scale_by_cosine(FLY_ANGLE(o), I8_SPEED) >> 8);
    FLY_ANGLE(o) = (uint8_t)(FLY_ANGLE(o) + I8_TURN);
    o->vy_hi = (uint8_t)(vy >> 8);
    o->vy_lo = (uint8_t)vy;
    maria_object_move(slot);
    if (g.objects[HIT_BY_SLOT(o)].hitbox_on == STRUCK && (HIT_RESULT(o) == 1 || HIT_RESULT(o) == 2)) {
        ANIMATION_TIMER(o) = 1;
        HIT_RESULT(o) = 0;
        o->hitbox_on = 0;
        return;
    }
    if (!maria_object_animation_ended_after_tick(slot))
        return;
    g.item_first_use = 1;
    object_clear(slot);
}
