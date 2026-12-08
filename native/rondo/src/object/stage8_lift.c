/*
 * stage8_lift.c: stage 8's lift room, whose program lies in the stage's bank four (the record's stage08_bank4_objects.c, sectors
 * 0D52 and 0D53; the objects' overlay's stubs at $AC41 to $ACA0 map it and call in). Kind $49 sets the room up: sixteen lifts (kind
 * $47, placed as $C7) that rise, swing across and come back down, the carrier (kind $3F, placed as $BF) and four carts (kind $45,
 * started as $C5) with their riders (kind $2E). A cart left on a lift's path rides it; the carrier takes a cart from the top and sets
 * a new one down. Kind $5D is a block that falls a row at a time once an event is recorded, drawing its tiles where it lands.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage8_tables.h"
#include "math/math.h"
#include "object/stage8.h"
#include "object/terrain_grid.h"
#include "player/player.h"
#include "system/progress.h"
#include "video/video.h"

#define KIND_CART 0xC5                  /* the cart (kind $45) as it is started and searched for here */
#define KIND_RIDER 0x2E
#define KIND_LIFT 0xC7
#define KIND_CARRIER 0xBF
#define CARRIER_SLOT 0x4Bu              /* where the room puts the carrier, which the riders it carries are told */
#define FREE_FIRST_SLOT 0x30u
#define FREE_END_SLOT 0x40u
#define CART_RIDING 1                   /* a cart's state as it rides */
#define RIDER_UNRIDDEN 0x80u            /* a rider's start argument: it is held far off screen */
#define PUSHED_ON_TOP 0x31u

/* The object's Y on the level: its Y plus the scroll's. */
static uint16_t level_y(const Object *o)
{
    return (uint16_t)(object_px_y(o) + scroll_level_y(0));
}

/* A Y on the level as the object's Y on the screen. */
static void set_level_y(Object *o, uint16_t level)
{
    object_set_px_y(o, (uint16_t)(level - scroll_level_y(0)));
}

/*
 * @routine 0D52:617 LoadOwnRecord0D52
 * WHAT IT DOES: Loads the object's fields from this program's own record for its kind (in place of the objects' common record), its
 * hit box centred, and goes on a state.
 */
static void load_own_record(Object *o)
{
    Stage8OwnRecord r = stage8_own_record(o->kind);

    o->touch_hit = r.touch_hit;
    o->touch_value = r.touch_value;
    o->health = r.health;
    o->hitbox_on = r.hitbox_on;
    o->damage_row = r.damage_row;
    o->hitbox_half_w = r.half_w;
    o->hitbox_half_h = r.half_h;
    o->sprite_set = r.sprite_set;
    o->frame = r.frame;
    o->loop_flags = r.loop_flags;
    o->pace = r.pace;
    o->hit_status = r.hit_status;
    o->hit_reaction = r.hit_reaction;
    o->hitbox_dx = 0;
    o->hitbox_dy = 0;
    o->state++;
}

/* A rider (kind $2E) at the cart in `cart`, told its slot, held far off screen. */
static void start_rider(unsigned cart, unsigned to)
{
    object_start_at_place(KIND_RIDER, cart, to);
    OBJECT_OWN(Stage8Rider, &g.objects[to])->owner = (uint8_t)cart;
    g.objects[to].start_arg = RIDER_UNRIDDEN;
}

/* @routine 0D53:214 SpawnPlatformLow0D53: a free-rolling cart at the left edge, $03A0 down the level, with a rider. */
static void start_low_cart(unsigned slot)
{
    int to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
    Object *cart;

    if (to < 0)
        return;
    object_start_at_place(KIND_CART, slot, (unsigned)to);
    cart = &g.objects[to];
    set_level_y(cart, 0x03A0);
    object_set_px_x(cart, 0);
    cart->start_arg = 0x80;
    g.hit_slot = (uint8_t)to;
    to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
    if (to >= 0)
        start_rider(g.hit_slot, (unsigned)to);
}

/* @routine 0D53:255 SpawnPlatformHigh0D53: a free-rolling cart at X $28, $40 down the level; with a rider when `with_rider`. */
static void start_high_cart(unsigned slot, bool with_rider)
{
    int to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
    Object *cart;

    if (to < 0)
        return;
    object_start_at_place(KIND_CART, slot, (unsigned)to);
    cart = &g.objects[to];
    set_level_y(cart, 0x0040);
    object_set_px_x(cart, 0x28);
    cart->start_arg = 0x81;
    g.hit_slot = (uint8_t)to;
    if (!with_rider)
        return;
    to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
    if (to >= 0)
        start_rider(g.hit_slot, (unsigned)to);
}

/* ---- kind $3F, the carrier ---- */

/* The carrier's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t cart;                       /* the cart it waits for and takes */
    uint8_t load;                       /* the rider it carries (0 none) */
} Stage8Carrier;
OBJECT_OWN_FITS(Stage8Carrier);

#define CARRIER_SPEED 0x0800            /* nothing else writes its vx: the fraction is 0 */
#define CARRIER_BACK ((int16_t)0xF800)
#define CART_PLACE_X 0xAC               /* where it takes a cart: the X pixel within its screen (the original compares x_lo alone), and above the level Y below */
#define CART_PLACE_ABOVE 0x0062          /* the level Y (screen 0, line $62) it takes a cart above */
#define TAKE_FRAME 0x50
#define SET_DOWN_FRAME 0x4B

/*
 * @routine 0D52:754 CarrierFrames0D52
 * WHAT IT DOES: Steps the list `list` names; its hit box's offsets and its touch by its frame.
 */
static FrameStep carrier_frames(unsigned slot, Object *o, unsigned list)
{
    FrameStep step = object_play_list(slot, stage8_carrier_list(list));
    Stage8CarrierBox box = stage8_carrier_box(o->frame);

    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->touch_hit = box.touch_hit;
    o->touch_value = box.touch_value;
    return step;
}

/* Steps a list, moving along X on each new frame; at its end goes on a state. (CarrierApproach0D52, CarrierWalkAway0D52) */
static void carrier_walk(unsigned slot, Object *o, unsigned list)
{
    FrameStep step = carrier_frames(slot, o, list);

    if (step == FRAME_LIST_ENDED)
        o->state++;
    else if (step == FRAME_CHANGED)
        object_apply_velocity_x(slot);
}

/* @routine 0D52:71D ForgetLostLoad0D52: the load forgotten once its slot no longer holds a rider. */
static void forget_lost_load(Stage8Carrier *c)
{
    if (g.objects[c->load].kind != KIND_RIDER)
        c->load = 0;
}

/*
 * @routine 0D52:5F0 CarrierByState0D52
 * @routine 0D52:60E CarrierStart0D52
 * @routine 0D52:684 CarrierApproach0D52
 * @routine 0D52:68F CarrierWaitForRider0D52
 * @routine 0D52:6CB CarrierPickUp0D52
 * @routine 0D52:70E CarrierWalkAway0D52
 * @routine 0D52:72B CarrierPutDown0D52
 * WHAT IT DOES: Kind $3F. 0: its own record, moving right at 8. 1: walks in (list 0). 2: waits for a riding cart at X $AC above line
 * $62 on the level's first screen. 3: plays list 2, at frame $50 clears the cart and takes its rider as its load (the rider now rides
 * slot $4B); at the end turns back at -8. 4: walks away (list 4). 5: plays list 6, at frame $4B clears its load and sets a new cart
 * down high on the left (with a rider when it had a load); at the end walks in again (state 1, moving right).
 */
void stage8_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Carrier *c = OBJECT_OWN(Stage8Carrier, o);
    FrameStep step;

    switch (o->state) {
    case 0:
        load_own_record(o);
        o->vx = CARRIER_SPEED;
        break;
    case 1:
        carrier_walk(slot, o, 0);
        break;
    case 2:
        for (unsigned other = OBJECT_FIRST_ENEMY; other < OBJECT_END; other++) {
            const Object *p = &g.objects[other];
            uint16_t y;

            if (p->kind != KIND_CART || p->state != CART_RIDING)
                continue;
            y = level_y(p);
            if (y < CART_PLACE_ABOVE && object_px_x_in_screen(p) == CART_PLACE_X) {
                c->cart = (uint8_t)other;
                o->state++;
                return;
            }
        }
        break;
    case 3:
        step = carrier_frames(slot, o, 1);
        if (step == FRAME_LIST_ENDED) {
            o->vx = CARRIER_BACK;
            o->state++;
            break;
        }
        if (step != FRAME_CHANGED || o->frame != TAKE_FRAME)
            break;
        object_clear(c->cart);
        c->load = 0;
        for (unsigned other = OBJECT_FIRST_ENEMY; other < OBJECT_END; other++) {
            Object *p = &g.objects[other];

            if (p->kind != KIND_RIDER || OBJECT_OWN(Stage8Rider, p)->owner != c->cart)
                continue;
            c->load = (uint8_t)other;
            OBJECT_OWN(Stage8Rider, p)->owner = CARRIER_SLOT;
            break;
        }
        break;
    case 4:
        forget_lost_load(c);
        carrier_walk(slot, o, 2);
        break;
    case 5:
        forget_lost_load(c);
        step = carrier_frames(slot, o, 3);
        if (step == FRAME_LIST_ENDED) {
            o->state = 1;
            o->vx = CARRIER_SPEED;
            break;
        }
        if (step != FRAME_CHANGED || o->frame != SET_DOWN_FRAME)
            break;
        if (c->load != 0)
            object_clear(c->load);
        start_high_cart(slot, c->load != 0);
        break;
    default:
        stage8_stop("kind $3F (CarrierByState0D52)", "state", o->state, 6);
    }
}

/* ---- kind $47, the lift ---- */

/* The lift's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* its swing's angle */
    uint8_t playing;                    /* 1 while it plays its list after the swing */
    uint8_t sent;                       /* 1 once it has sent a cart on its way down */
} Stage8Lift;
OBJECT_OWN_FITS(Stage8Lift);

#define LIFT_FRAME 0x39
/* The level Y's (the object's Y plus the scroll's, as one value: screen * $100 + line) its states test. */
#define LIFT_FIRST_SCREEN_END 0x0100    /* the level's first screen ends here */
#define LIFT_TOP_Y 0x004C               /* on the level's first screen it starts its swing at line $4C */
#define LIFT_CALL_Y 0x03B1              /* on the fourth screen down it calls a waiting cart at line $B1 */
#define CART_WAITING_FROM_X 0xA0
#define LIFT_SWING_ANGLE 0xD8
#define LIFT_SWING_SPEED 0x00C0
#define LIFT_SWING_END_X 0xD4
#define LIFT_BOTTOM_SCREEN_Y 0x0400     /* the fifth screen down starts here (the fourth ends) and ends at the next line */
#define LIFT_BOTTOM_SCREEN_END 0x0500
#define LIFT_BOTTOM_Y 0x0438            /* it is back at the bottom at line $38 of the fifth screen */
#define LIFT_START_X 0xAC
#define LIFT_SEND_Y 0x036C              /* on its way down, an odd lift sends a cart past line $6C of the fourth screen */
#define LIFT_WIDTH 0x18
#define LIFT_HEIGHT 0x08

/* @routine 0D53:0AA PlatformSpeedByState0D53: its speeds for its state. The X speed's whole pixels are 0 whenever this runs (nothing
   else writes vx), so the whole speed is the table's. */
static void lift_speeds(Object *o)
{
    Stage8LiftSpeed s = stage8_lift_speed(o->state);

    o->vx = s.vx;
    o->vy = s.vy;
}

/* @routine 0D53:1C5 PlatformCarryPlayer0D53: a player standing on it ($18 by 8) is pushed by its speeds. */
static void lift_carry_player(unsigned slot, const Object *o)
{
    if (!object_contact_with_player(slot, LIFT_WIDTH, LIFT_HEIGHT))
        return;
    g.player_push |= PUSHED_ON_TOP;
    g.push_x = o->vx;
    g.push_y = o->vy;
}

/*
 * @routine 0D53:090 PlatformByState0D53
 * @routine 0D53:0C9 PlatformStart0D53
 * @routine 0D53:0DA PlatformTravel0D53
 * @routine 0D53:13E PlatformSwing0D53
 * @routine 0D53:171 PlatformReturn0D53
 * @routine 0D53:1ED PlatformStepList0D53
 * WHAT IT DOES: Kind $47. 0: its own record, frame $39, the state its start argument names and its speeds. 1: travels carrying the
 * player; on a whole pixel, at line $4C of the level's first screen it starts its swing (angle $D8); at line $B1 of the fourth
 * screen it calls a cart waiting there (not riding, on the first screen across from X $A0) to ride it. 2: swings by the sine of its
 * angle ($C0 tall) carrying the player; at X $D4 it goes on and plays its list. 3: comes back down carrying the player; on a whole
 * pixel at line $38 of the fifth screen it starts again at X $AC (state 1); an odd lift once sends a cart on its way past line $6C of
 * the fourth screen.
 */
void stage8_kind_47(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Lift *l = OBJECT_OWN(Stage8Lift, o);
    uint16_t y;

    switch (o->state) {
    case 0:
        load_own_record(o);
        o->frame = LIFT_FRAME;
        o->state = o->start_arg;
        lift_speeds(o);
        break;
    case 1:
        object_apply_velocity(slot);
        lift_carry_player(slot, o);
        if (object_y_fraction(o) != 0)
            break;
        y = level_y(o);
        if (y < LIFT_FIRST_SCREEN_END) {
            if (y == LIFT_TOP_Y) {
                o->state++;
                l->angle = LIFT_SWING_ANGLE;
                lift_speeds(o);
            }
            break;
        }
        if (y != LIFT_CALL_Y)
            break;
        for (unsigned other = OBJECT_FIRST_ENEMY; other < OBJECT_END; other++) {
            Object *p = &g.objects[other];

            if (p->kind == KIND_CART && p->state != CART_RIDING && object_px_x(p) >= CART_WAITING_FROM_X && object_px_x(p) < LIFT_FIRST_SCREEN_END) {
                OBJECT_OWN(Stage8Cart, p)->owner = (uint8_t)slot;
                p->state = CART_RIDING;
                break;
            }
        }
        break;
    case 2:
        l->angle++;
        o->vy = scale_by_sine(l->angle, LIFT_SWING_SPEED);
        object_apply_velocity(slot);
        lift_carry_player(slot, o);
        if (object_px_x_in_screen(o) != LIFT_SWING_END_X)
            break;
        object_set_y_fraction(o, 0);
        o->state++;
        l->playing++;
        lift_speeds(o);
        break;
    case 3:
        object_apply_velocity(slot);
        lift_carry_player(slot, o);
        if (l->playing != 0 && object_play_list(slot, stage8_lift_list()) == FRAME_LIST_ENDED)
            l->playing = 0;
        if (object_y_fraction(o) != 0)
            break;
        y = level_y(o);
        if (y >= LIFT_BOTTOM_SCREEN_Y && y < LIFT_BOTTOM_SCREEN_END) {
            if (y != LIFT_BOTTOM_Y)
                break;
            /* PlatformReturn0D53 writes the X's pixel byte alone (x_lo = $AC): its screen and fraction stay */
            object_set_px_x_in_screen(o, LIFT_START_X);
            o->state = 1;
            l->playing = 0;
            l->sent = 0;
            lift_speeds(o);
            break;
        }
        if (y < LIFT_SEND_Y || y >= LIFT_BOTTOM_SCREEN_Y || l->sent != 0 || (slot & 1u) == 0)
            break;
        l->sent++;
        start_low_cart(slot);
        break;
    default:
        stage8_stop("kind $47 (PlatformByState0D53)", "state", o->state, 4);
    }
}

/* ---- kind $49, the lift room ---- */

#define ROOM_LIFTS_FIRST 0x10u
#define ROOM_LIFTS_END 0x20u
#define CARRIER_X 0x70
#define CARRIER_LEVEL_Y 0x0050
#define ROOM_CARTS 4

/*
 * @routine 0D52:7D7 SetUpLiftRoom0D52
 * WHAT IT DOES: Kind $49, in state 0 only: its own record; sixteen lifts (kind $C7) in slots $10 to $1F at the places and states its
 * table gives; the carrier (kind $BF) in slot $4B at X $70, $50 down the level; four carts with riders started from the carrier's
 * place; the carts in slots $30, $32 and $34 ride the lifts in slots $11, $13 and $15, and the one in $36 is moved to X $76.
 */
void stage8_kind_49(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *carrier = &g.objects[CARRIER_SLOT];

    if (o->state != 0)
        return;
    load_own_record(o);
    for (unsigned lift = ROOM_LIFTS_FIRST; lift < ROOM_LIFTS_END; lift++) {
        Stage8LiftPiece piece = stage8_lift_room_piece(lift);
        Object *p = &g.objects[lift];

        object_clear(lift);
        p->kind = KIND_LIFT;
        object_set_px_x(p, piece.x_in_screen);    /* object_clear emptied the slot: screen 0 */
        set_level_y(p, piece.level_y);
        p->start_arg = piece.arg;
    }
    object_clear(CARRIER_SLOT);
    carrier->kind = KIND_CARRIER;
    object_set_px_x(carrier, CARRIER_X);   /* object_clear emptied the slot: screen 0 */
    set_level_y(carrier, CARRIER_LEVEL_Y);
    for (unsigned i = 0; i < ROOM_CARTS; i++)
        start_low_cart(CARRIER_SLOT);
    OBJECT_OWN(Stage8Cart, &g.objects[0x30])->owner = 0x11;
    OBJECT_OWN(Stage8Cart, &g.objects[0x32])->owner = 0x13;
    OBJECT_OWN(Stage8Cart, &g.objects[0x34])->owner = 0x15;
    object_set_px_x(&g.objects[0x36], 0x76);   /* the cart there was set to X 0 above (screen 0) */
}

/* ---- kind $5D, the falling block ---- */

/* The block's own state: the frames before it falls again. */
typedef OBJECT_OWN_VIEW { uint8_t wait; } Stage8Block;
OBJECT_OWN_FITS(Stage8Block);

#define BLOCK_EVENT 0x7B
#define BLOCK_SPRITE_SET 6
#define BLOCK_FRAME 0x63
#define LOOP_HELD_FAR 0x02u
#define PLAYER_HELD_FRAMES 0xA0         /* when the block starts, the player's pad is forced to $10 for $A0 frames */
#define PLAYER_HELD_PAD 0x10
#define THUD 0x4A
#define BLOCK_STEP_BACK ((int16_t)0xF800)   /* nothing else writes the block's vx: the fraction is 0 */
#define BLOCK_TOP 0xFFF0                /* it rises above the screen for the next fall */
#define BLOCK_TILE_A 0x01CF             /* the two map words it draws where it lands */
#define BLOCK_TILE_B 0x017E
#define BLOCK_DONE_ROW 3u               /* the stage's screen map entry it sets when its last row is down (the original's buffer byte $34) */
#define BLOCK_DONE_COLUMN 4u
#define BLOCK_DONE_VALUE 8

/* @routine 0D53:358 BlockDrawTiles0D53: its two tiles drawn at the map place its number names. */
static void draw_block_tiles(uint8_t number)
{
    MapPlace place = stage8_block_tiles_place(number);
    npce_map_entry entries[2] = { map_entry(BLOCK_TILE_A & 0x0FFFu, BLOCK_TILE_A >> 12), map_entry(BLOCK_TILE_B & 0x0FFFu, BLOCK_TILE_B >> 12) };

    map_put_row(place.column, place.row, entries, 2);
    {
        uint8_t kinds[2] = { stage8_block_tile_kind(0), stage8_block_tile_kind(1) };

        terrain_anchor_screen_of(BLOCK_DONE_ROW, BLOCK_DONE_COLUMN);        /* the lift room's screen: the one its done byte names */
        terrain_cells(place, kinds, 2);
        terrain_anchor_clear();
    }
}

/*
 * @routine 0D53:29C BlockByState0D53
 * @routine 0D53:2B6 BlockStart0D53
 * @routine 0D53:2C9 BlockWaitForEvent0D53
 * @routine 0D53:2E1 BlockFall0D53
 * @routine 0D53:357 BlockDone0D53
 * WHAT IT DOES: Kind $5D. 0: held far off screen, sprite set 6, frame $63. 1: once event $7B is recorded the player's pad is forced
 * to $10 for $A0 frames and it goes on. 2: after its wait it falls under gravity to the line its number names on the first screen,
 * thuds ($4A), draws its two tiles there and its number steps down; past 0 it sets the stage's buffer byte $34 to 8, records its event
 * and goes; else it waits as its number says, moves 8 left and starts again above the screen. 3: nothing.
 */
void stage8_kind_5d(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Block *b = OBJECT_OWN(Stage8Block, o);
    uint8_t number;

    switch (o->state) {
    case 0:
        o->loop_flags = LOOP_HELD_FAR;
        o->sprite_set = BLOCK_SPRITE_SET;
        o->frame = BLOCK_FRAME;
        o->state++;
        break;
    case 1:
        if (!event_recorded(BLOCK_EVENT))
            break;
        player_force_pad(PLAYER_HELD_FRAMES, PLAYER_HELD_PAD);
        o->state++;
        break;
    case 2:
        if (b->wait != 0) {
            b->wait--;
            break;
        }
        object_apply_velocity_y(slot);
        object_apply_gravity(slot);
        number = o->start_arg;
        if (object_px_y(o) < stage8_block_line(number) || object_px_y(o) >= LIFT_FIRST_SCREEN_END)
            break;
        o->y = (uint32_t)stage8_block_line(number) << 8;   /* its Y screen is 0 here (tested above); the fraction is cleared */
        sound_play(THUD);
        draw_block_tiles(number);
        if ((int8_t)--o->start_arg < 0) {
            g.screen_map[BLOCK_DONE_ROW][BLOCK_DONE_COLUMN] = BLOCK_DONE_VALUE;
            terrain_screen_set(BLOCK_DONE_ROW, BLOCK_DONE_COLUMN, BLOCK_DONE_VALUE);
            (void)record_object_event(slot);
            object_clear(slot);
            break;
        }
        b->wait = stage8_block_wait(o->start_arg);
        o->vx = BLOCK_STEP_BACK;
        object_apply_velocity_x(slot);
        object_set_px_y(o, BLOCK_TOP);
        break;
    case 3:                             /* BlockDone0D53: nothing */
        break;
    default:
        stage8_stop("kind $5D (BlockByState0D53)", "state", o->state, 4);
    }
}
