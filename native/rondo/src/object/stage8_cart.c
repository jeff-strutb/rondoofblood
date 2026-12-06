/*
 * stage8_cart.c: stage 8's cart (kind $45, which kind $46 starts as $C5: past $80 the dispatch goes round; the record's
 * stage08_more_c.c and stage08_calls_c.c, sector 0D60). A rolling cart the player can ride: it rides the slot its starter named, or
 * rolls along the floor bouncing off walls, falls off ledges, and lands, shaking a moment after a hard landing. Its top is a block
 * whose height follows the player's distance, and it carries him with its speed.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage8_tables.h"
#include "object/stage8.h"
#include "player/player_terrain.h"

#define FREE_ROLLER 0x80u               /* start argument bit 7: not cleared far off screen, no floor or walls read */
#define TURNED 0x01u                    /* start argument bit 0: it rolls left */
#define LOOP_HELD_FAR 0x02u
#define ROLL_SPEED 0x40                 /* its first X speed: $0040 */
#define RIDE_BELOW 8                    /* it rides this far below its owner */
#define TOP_WIDTH 0x17
#define TOP_BASE 0x16
#define NEAREST 6                       /* the player's distance from which its top's height steps */
#define PUSHED_ON_TOP 0x31u             /* player_push bits 0, 4 and 5 */
#define WALL_LOOK_DOWN 0x0E
#define WALL_AHEAD_RIGHT 0x000F         /* the wall probe's X offset moving right, and moving left */
#define WALL_AHEAD_LEFT 0xFFEF
#define FLOOR_LOOK_SIDE 12
#define FLOOR_LOOK_DOWN 9
#define FLOOR_UNDER_CENTRE 0x10
#define FLOOR_BITS 0x21u                /* tile bits: solid, ledge */
#define LEDGE_BIT 0x20u
#define WALL_BIT 0x02u
#define FALL_STEP 0x10
#define FALL_TOP 0x0400
#define HARD_LANDING 2                  /* a landing at this Y speed's whole pixels or more is hard */
#define SHAKE_FRAMES 0x10
#define LANDING_SOUND 0x2C
#define LEAVE_X_SCREEN_LOW 0xF0         /* a free roller past the first screen goes at this X */
#define FREE_ROLLER_STOP_X 0xA2         /* and on the first screen stops rolling free at this X */
#define ROLL_FRAME_TICKS 0x10
#define ROLL_FIRST_FRAME 0x3B
#define ROLL_LAST_FRAME 0x42

/* State 4 follows the floor's end; a hard landing sets it and steps on past it to 5 in the same frame. */
enum { STATE_START, STATE_RIDE, STATE_ROLL, STATE_ROLL_TO_END, STATE_OFF_END, STATE_SHAKE };

static Stage8Cart *cart(Object *o) { return OBJECT_OWN(Stage8Cart, o); }

/* What a read of the floor found: its tile bits $21, and the row into the tile of the last point read. */
typedef struct CartFloor {
    uint8_t bits;
    uint8_t down;
} CartFloor;

static CartFloor floor_at(const Object *o, int dx, unsigned dy)
{
    TerrainPoint point = stage_tile_read((uint16_t)(object_px_x(o) + dx), (uint16_t)(object_px_y(o) + dy));
    CartFloor floor = { (uint8_t)(point.answer & FLOOR_BITS), point.down };

    return floor;
}

/* @routine 0D60:25F FloorUnderCentre0D60: the map 16 pixels below its place. */
static CartFloor floor_under_centre(const Object *o)
{
    return floor_at(o, 0, FLOOR_UNDER_CENTRE);
}

/* @routine 0D60:213 ProbeFloorThreePoints0D60: the map 12 left and 12 right of it, 9 down, then under its centre, to the first floor. */
static CartFloor floor_three_points(const Object *o)
{
    CartFloor floor = floor_at(o, -FLOOR_LOOK_SIDE, FLOOR_LOOK_DOWN);

    if (floor.bits != 0)
        return floor;
    floor = floor_at(o, FLOOR_LOOK_SIDE, FLOOR_LOOK_DOWN);
    if (floor.bits != 0)
        return floor;
    return floor_under_centre(o);
}

/* @routine 0D60:30E RiseByTemp02_0D60: up by the row into the floor's tile, its Y fraction cleared. */
static void rise_by(Object *o, uint8_t down)
{
    object_set_px_y(o, (uint16_t)(object_px_y(o) - down));
    o->y &= ~0xFFu;
}

/* @routine 0D60:27E FallFasterTo4_0D60: $10 more Y speed, held at 4 pixels a frame (compared as a byte without sign). */
static void fall_faster(Object *o)
{
    uint16_t vy = (uint16_t)((uint16_t)o->vy + FALL_STEP);

    if ((vy >> 8) >= 4)
        vy = FALL_TOP;
    o->vy = (int16_t)vy;
}

/*
 * @routine 0D60:323 CarryPlayerByHeightTable0D60
 * WHAT IT DOES: Its top is a block $17 wide, its height above $16 by the player's distance less 6 (0 to 15). With the player on it,
 * he is pushed (bits 0, 4 and 5) by its Y speed, and by one and a half times its X speed as the original's bytes made it: the
 * speed plus its half (shifted right keeping the sign), but with the low add's carry dropped and the speed's sign taken as the
 * high add's carry instead. As one 16-bit expression (checked equal to the original's byte steps over all 65536 speeds):
 * (v + (v >> 1)) - (carry out of the low bytes' add) + (the sign of v), each a $100.
 */
static void carry_player(unsigned slot, Object *o)
{
    unsigned distance = object_distance_x(slot).distance;
    unsigned step = distance < NEAREST ? 0 : distance - NEAREST;
    int16_t half = (int16_t)(o->vx >> 1);

    if (step > 0x0F)
        step = 0x0F;
    if (!object_contact_with_player(slot, TOP_WIDTH, (uint8_t)(stage8_cart_height(step) + TOP_BASE)))
        return;
    g.player_push |= PUSHED_ON_TOP;
    g.push_y = (uint16_t)o->vy;
    g.push_x = (uint16_t)((uint16_t)(o->vx + half)
                          - ((uint16_t)(((uint16_t)o->vx & 0x00FFu) + ((uint16_t)half & 0x00FFu)) & 0x0100u)
                          + (((uint16_t)o->vx & 0x8000u) ? 0x0100u : 0u));
}

/*
 * @routine 0D60:29E MoveXAndBounceOffWalls0D60
 * WHAT IT DOES: Moves along X. Unless it is a free roller it reads the map ahead on the side it moves to ($0F right, $11 left) and
 * $0E down; at a wall (bit 1) it moves back out of the tile (moving right, back by the pixel into the tile; left, on by the push for
 * it: its X low byte alone) and turns its X speed round.
 */
static void move_and_bounce(unsigned slot, Object *o)
{
    TerrainPoint point;
    bool left;

    object_apply_velocity_x(slot);
    if (o->start_arg & FREE_ROLLER)
        return;
    left = o->vx < 0;
    point = stage_tile_read((uint16_t)(object_px_x(o) + (left ? WALL_AHEAD_LEFT : WALL_AHEAD_RIGHT)),
                            (uint16_t)(object_px_y(o) + WALL_LOOK_DOWN));
    if ((point.answer & WALL_BIT) == 0)
        return;
    if (!left)
        object_add_px_x_in_screen(o, -(int)point.across);
    else
        object_add_px_x_in_screen(o, stage8_cart_wall_push(point.across));
    object_negate_velocity_x(slot);
}

/* @routine 0D60:4CB RollFrames0D60: every $10 frames its frame steps through $3B to $42, up rolling left and down rolling right. */
static void roll_frames(Object *o)
{
    if (++o->anim_timer != ROLL_FRAME_TICKS)
        return;
    o->anim_timer = 0;
    if (o->vx < 0) {
        if (++o->frame == ROLL_LAST_FRAME + 1)
            o->frame = ROLL_FIRST_FRAME;
        return;
    }
    if (--o->frame == ROLL_FIRST_FRAME - 1)
        o->frame = ROLL_LAST_FRAME;
}

/*
 * @routine 0D60:384 StartDrifting0D60
 * WHAT IT DOES: Loads its record, on to state 1 (it rides); a free roller is held far off screen and rolls (state 2), unless it has
 * an owner. Its X speed $0040, turned round with start argument bit 0.
 */
static void start(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    o->state++;
    if (o->start_arg & FREE_ROLLER) {
        o->loop_flags |= LOOP_HELD_FAR;
        o->state++;
        if (cart(o)->owner != 0)
            o->state = STATE_RIDE;
    }
    o->vx = ROLL_SPEED;                 /* the slot started empty (vx 0): the speed is the low byte alone */
    if (o->start_arg & TURNED)
        object_negate_velocity_x(slot);
}

/*
 * @routine 0D60:3B3 RideSlotAndCarryPlayer0D60
 * WHAT IT DOES: Rides 8 pixels below its owner (its X fraction its own), its speed the move that made; carries the player.
 */
static void ride(unsigned slot, Object *o)
{
    const Object *owner = &g.objects[cart(o)->owner];
    uint16_t x_before = (uint16_t)o->x, y_before = (uint16_t)o->y;   /* pixel low byte and fraction */

    o->x = (owner->x & 0xFFFF00u) | (o->x & 0xFFu);
    o->y = (uint32_t)(uint16_t)(object_px_y(owner) + RIDE_BELOW) << 8 | (owner->y & 0xFFu);
    o->vx = (int16_t)(uint16_t)((uint16_t)o->x - x_before);
    o->vy = (int16_t)(uint16_t)((uint16_t)o->y - y_before);
    carry_player(slot, o);
}

/*
 * @routine 0D60:41A RollAndLandOnFloor0D60
 * WHAT IT DOES: Carries the player, moves along X bouncing off walls and along Y. With no floor under it (a free roller never finds
 * one) it falls faster. On a floor: a hard landing on the first screen shakes it ($10 frames, sound $2C); a hard landing on a ledge
 * turns its X speed round; it sits on the floor with no Y speed and goes on. It rolls its frames.
 */
static void roll_and_land(unsigned slot, Object *o)
{
    CartFloor floor = { 0, 0 };
    bool hard;

    carry_player(slot, o);
    move_and_bounce(slot, o);
    object_apply_velocity_y(slot);
    if ((o->start_arg & FREE_ROLLER) == 0)
        floor = floor_three_points(o);
    if (floor.bits == 0) {
        fall_faster(o);
        roll_frames(o);
        return;
    }
    hard = (uint8_t)((uint16_t)o->vy >> 8) >= HARD_LANDING;
    if (hard && object_x_screen(o) == 0 && object_y_screen(o) == 0) {
        o->state = STATE_OFF_END;
        cart(o)->shake = SHAKE_FRAMES;
        sound_play(LANDING_SOUND);
    }
    if ((floor.bits & LEDGE_BIT) && hard)
        object_negate_velocity_x(slot);
    rise_by(o, floor.down);
    o->vy = 0;
    o->state++;
    roll_frames(o);
}

/*
 * @routine 0D60:470 RollUntilFloorEnds0D60
 * WHAT IT DOES: Carries the player and moves along X bouncing off walls. On a floor under its centre it keeps to it; a free roller
 * goes on until X $A2 on the first screen (past it, it goes at X low byte $F0). Off the floor's end it keeps its X speed's whole
 * pixels and goes on (state 4). It rolls its frames.
 */
static void roll_to_end(unsigned slot, Object *o)
{
    carry_player(slot, o);
    move_and_bounce(slot, o);
    if ((o->start_arg & FREE_ROLLER) == 0) {
        CartFloor floor = floor_under_centre(o);

        if (floor.bits != 0) {
            rise_by(o, floor.down);
            roll_frames(o);
            return;
        }
    } else if (object_x_screen(o) != 0) {
        if (object_px_x_in_screen(o) != LEAVE_X_SCREEN_LOW) {
            roll_frames(o);
            return;
        }
        object_clear(slot);
        return;
    } else if (object_px_x_in_screen(o) != FREE_ROLLER_STOP_X) {
        roll_frames(o);
        return;
    }
    cart(o)->ended[0] = 0;
    cart(o)->ended[1] = 0;
    cart(o)->end_speed = (uint8_t)((uint16_t)o->vx >> 8);
    o->state++;
    roll_frames(o);
}

/*
 * @routine 0D60:1F5 ActByState0D60
 * @routine 0D60:4B2 CarryThenState2_0D60
 * @routine 0D60:4BD CarryAndCountToState3_0D60
 * WHAT IT DOES: Kind $45 by state: 0 starts, 1 rides, 2 rolls and lands, 3 rolls to the floor's end, 4 carries the player and rolls
 * again (state 2), 5 carries him while it shakes, then rolls to the floor's end (state 3).
 */
void stage8_kind_45(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case STATE_START: start(slot, o); break;
    case STATE_RIDE: ride(slot, o); break;
    case STATE_ROLL: roll_and_land(slot, o); break;
    case STATE_ROLL_TO_END: roll_to_end(slot, o); break;
    case STATE_OFF_END:
        carry_player(slot, o);
        o->state = STATE_ROLL;
        roll_frames(o);
        break;
    case STATE_SHAKE:
        carry_player(slot, o);
        if (--cart(o)->shake == 0)
            o->state = STATE_ROLL_TO_END;
        break;
    default:
        break;
    }
}
