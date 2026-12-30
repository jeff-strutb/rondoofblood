/*
 * maria_air.c: Maria in the air: the jump (states 3, 11 and 12), the fall (state 4), the hard landing (state $0A), her second
 * jump, and how she lands: on a floor, on a marked floor (a mark of bit 2 or bit 5 in a column), or onto a ledge's hold.
 *
 * The twin of player_air.c, with her own numbers: the jump's steps are not a table (she has a plain step 0 and the second
 * jump's step 4), her fall pulls $48, and a landing on a mark takes her onto the hold of the ledge ahead or behind her
 * (states 5 to 8, maria_climb.c) by her own ledge tables.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/maria_tables.h"
#include "player/maria_air.h"
#include "player/maria_e2.h"
#include "player/maria_input.h"
#include "player/maria_internal.h"
#include "player/maria_twins.h"
#include "player/player_camera_internal.h"
#include "world/world.h"

enum {
    ANIM_LANDED = 0x10, ANIM_SECOND_JUMP = 0x0C, ANIM_SECOND_JUMP_UP = 0x14, ANIM_HOVER = 0x11,
    FRAME_CROUCHED = 0x1B,
    HOVER_STEPS = 4,                    /* the hover lasts through the first four steps of its animation */
    STEP_SECOND_JUMP = 4,
    SOUND_LANDED = 2,
    HARD_LANDING_SPEED = 6,             /* Y speed (high byte) from which a landing is hard */
    LANDING_SPEED_FIRST = 0x700,        /* the fastest the fall goes (8.8): the landing on a mark makes a noise at it */
    LANDING_SPEED_END = 0x800,          /* the original tests the speed's high byte for 7: from $0700 to $07FF */
    SECOND_JUMP_VY = -0x300,          /* 8.8 */
    LIGHT_PULL = 0x30, FALL_PULL = 0x48, FALL_TOP_SPEED = 7,
    MARK_FROM_ROW = 0x10,               /* ground under the feet counts once she is this far down the screen */
    MARK_BITS = 0x24, MARK_ALWAYS = 0x20,
    FEET_ROW_LIMIT = 3,                 /* a mark whose read met the tile this far down is landed on; above it she keeps falling */
    FEET_FALL_VY = 0x300,               /* 8.8 */
    LEDGE_BIT = 0x04,
    LEDGE_ACROSS = 8, LEDGE_BACK = 0xF8, LEDGE_NEAR_BELOW = 0x0E, LEDGE_FAR_BELOW = 0x1E, LEDGE_FLOOR_BELOW = 0x16,
    HOLD_STOPPED = 0xFF,                /* the animation timer's value for an animation that has stopped */
    BEHIND_POSES = 2                    /* the ledge behind her has the poses 2 and 3 of the tables */
};

/* The floor her columns stand on, if any: the columns read, a floor found, and not a solid tile $0E below it (the record's
   answer 0 of MariaSolidUnderColumn). *column the column of the floor. */
static bool floor_to_land_on(uint8_t *column)
{
    maria_read_columns();
    if (!maria_floor_check(column))
        return false;
    return !maria_solid_under_column(*column);
}

/* The marked floors: true when she landed on one (the state's frame is over). */
static bool marked_landing(void)
{
    uint8_t row = 0;

    if (maria_on_marked_floor()) {
        maria_land_on_marked();
        return true;
    }
    if (maria_feet_on_marked_floor(&row)) {
        maria_land_on_marked_feet(row);
        return true;
    }
    return false;
}

/*
 * @routine 01DE:1F0 MariaGravityLight
 * WHAT IT DOES: Light gravity: her Y speed $0030 more, held to $07xx on the way down (the low byte cleared there).
 * WAITS: no.
 */
void maria_gravity_light(void)
{
    Object *o = maria();

    object_pull_down(o, LIGHT_PULL, FALL_TOP_SPEED);
}

/*
 * @routine 01DE:241 MariaFeetOnMarkedFloor
 * WHAT IT DOES: Whether her feet land on a marked floor: once she is $10 down the screen, a read under her feet with a mark of
 * bit 5, or of bit 2 with the item direction (down) held, and the read's row in its tile (*row) of 3 or more: true. A row of
 * under 3 starts her falling at $0300 instead, and is false. *row is set only when the read was made.
 * WAITS: no.
 */
bool maria_feet_on_marked_floor(uint8_t *row)
{
    Object *o = maria();
    TerrainPoint under;
    uint8_t marks;

    if (object_px_y_in_screen(o) < MARK_FROM_ROW)
        return false;
    under = maria_read_under_feet();
    *row = under.down;
    marks = (uint8_t)(under.answer & MARK_BITS);
    if (marks == 0)
        return false;
    if (!(marks & MARK_ALWAYS) && !(g.pad_held & PAD_DOWN_HELD))
        return false;
    if (under.down >= FEET_ROW_LIMIT)
        return true;
    o->vy = FEET_FALL_VY;
    return false;
}

/*
 * @routine 01DE:440 MariaJumpGravity
 * WHAT IT DOES: Her jump's gravity, except in the hover: animation $11 on the way down in its first four steps.
 * WAITS: no.
 */
void maria_jump_gravity(void)
{
    Object *o = maria();

    if (o->animation == ANIM_HOVER && o->vy >= 0 && ANIMATION_AT(o) < HOVER_STEPS)
        return;
    maria_fall_gravity();
}

/*
 * @routine 01DE:26A MariaStateJump
 * WHAT IT DOES: States 3, 11 and 12, the jump: a turn in the air until one is counted (g.air_turn_count); on the way down, the
 * landings (a floor, a marked floor, a marked floor under her feet) and the bit-3 burst; the jump's gravity; her animation; the
 * item press noted; the attack button; and in step 0 the jump pressed again is her second jump.
 * WAITS: no.
 */
void maria_state_jump(void)
{
    Object *o = maria();
    uint8_t column;

    if (g.air_turn_count == 0)
        maria_air_turn();
    if (o->vy >= 0) {
        if (floor_to_land_on(&column)) {
            maria_jump_land(column);
            return;
        }
        if (marked_landing())
            return;
        maria_check_bit3_under();
    }
    maria_jump_gravity();
    maria_animation_tick();
    maria_note_item_press();
    if (maria_use_item()) {
        (void)maria_attack();
        return;
    }
    if (SUBSTATE(o) != 0)
        return;
    if (maria_jump_pressed())
        maria_second_jump();
}

/*
 * @routine 01DE:2B8 MariaJumpLand
 * WHAT IT DOES: Lands her on the floor found at `column`: lifted onto it; with a mark above her, the state is set to $0D while
 * the walls to either side push her out (as the record does), then asked again. A soft landing (Y speed under $06xx and no mark
 * left above) stands her; a hard one is state $0A with animation $10, slots 1 and 2 replaced as kind 5, sound 2 and no speed.
 * WAITS: no.
 */
void maria_jump_land(uint8_t column)
{
    Object *o = maria();
    bool hard = false;

    maria_lift_by_column(column);
    if (maria_marked_above()) {
        o->state = MARIA_STATE_SLIDE_HELD;      /* the record's STATE_LANDING_LOW: the wall pushes below act on it */
        (void)player_wall_left();
        (void)player_wall_right();
        hard = maria_marked_above();
    }
    if (!hard && (uint16_t)o->vy < HARD_LANDING_SPEED * 0x100u) {
        maria_stand();
        return;
    }
    maria_pad_forces_off();
    maria_replace_slots_one_two_kind5();
    sound_play(SOUND_LANDED);
    o->state = MARIA_STATE_LANDED;
    SUBSTATE(o) = 0;
    maria_animation_set(ANIM_LANDED);
    maria_stop_moving();
}

/*
 * @routine 01DE:37E MariaLedgeHoldAt
 * WHAT IT DOES: Holds her at the ledge: her animation stopped and step 0 (her Y was moved to the ledge's by the caller, a move of her
 * place on the screen by whole pixels); returns her facing, which the callers pose her by.
 * WAITS: no.
 */
uint8_t maria_ledge_hold_at(void)
{
    Object *o = maria();

    ANIMATION_TIMER(o) = HOLD_STOPPED;
    SUBSTATE(o) = 0;
    return o->facing_left;
}

/*
 * @routine 01DE:36B MariaLedgePose
 * WHAT IT DOES: Gives her the hold on a ledge for a pose: frame, state and animation from her ledge tables (the pose is her
 * facing, plus 2 for the ledge behind her).
 * WAITS: no.
 */
void maria_ledge_pose(uint8_t pose)
{
    Object *o = maria();

    o->frame = maria_ledge_frame(pose);
    o->state = maria_ledge_state(pose);
    o->animation = maria_ledge_animation(pose);
}

/*
 * @routine 01DE:3E2 MariaLedgeFloorBelow
 * WHAT IT DOES: Reads the terrain at her X, $16 rows below her, and gives its bit 2 (0 or 4).
 * WAITS: no.
 */
uint8_t maria_ledge_floor_below(void)
{
    Object *o = maria();

    return (uint8_t)(maria_read_below(object_px_x_in_screen(o), LEDGE_FLOOR_BELOW).answer & LEDGE_BIT);
}

/* The hold on a ledge by tables of nudges: X and Y moved by the entries of the pixel across column 0's tile, her pose by her
   facing plus `pose_base`, and her Y moved back when no ledge lies under the nudge. */
static void ledge_hold(int8_t (*nudge_x)(unsigned), int8_t (*nudge_y)(unsigned), uint8_t pose_base)
{
    Object *o = maria();
    uint8_t column = g.column_x[0];
    uint8_t pose;

    object_add_px_x_in_screen(o, nudge_x(column));
    world_player_moves_y(o, nudge_y(column));     /* the original set the Y low byte to its sum with the table's byte */
    pose = maria_ledge_hold_at();
    maria_ledge_pose((uint8_t)(pose + pose_base));
    if (maria_ledge_floor_below() != 0)
        return;
    world_player_moves_y(o, -nudge_y(column));
}

/* The ledge ahead: nudged by the pixel column 0 read across its tile, held, posed, and set back when nothing is below. */
static void ledge_ahead(void)
{
    ledge_hold(maria_ledge_nudge_x, maria_ledge_nudge_y, 0);
}

/* A read of the ledge's edge behind her (8 pixels back), `below` rows down: its bit 2. */
static bool edge_behind(uint8_t below)
{
    return (maria_read_below((uint8_t)(object_px_x_in_screen(maria()) + LEDGE_BACK), below).answer & LEDGE_BIT) != 0;
}

/*
 * @routine 01DE:38D MariaLandOnMarkedBack
 * WHAT IT DOES: The landing on a mark when nothing is 8 across from her: where the point 8 back and $0E below reads bit 2 she
 * takes the hold behind her; where it does not and the point 8 back and $1E below does, the hold of the ledge ahead; else the
 * hold behind her (poses 2 and 3 of the tables, maria_ledge_nudge_x_behind and maria_ledge_nudge_y_behind).
 * WAITS: no.
 */
void maria_land_on_marked_back(void)
{
    if (!edge_behind(LEDGE_NEAR_BELOW) && edge_behind(LEDGE_FAR_BELOW)) {
        ledge_ahead();
        return;
    }
    ledge_hold(maria_ledge_nudge_x_behind, maria_ledge_nudge_y_behind, BEHIND_POSES);
}

/* What both landings on a mark do once her Y is set: at the fastest fall the landing's sound and slots 1 and 2 replaced; she may
   go above the map, she stops; the mark 8 across and $0E below is the ledge ahead, otherwise the ledge behind. */
static void land_on_mark(void)
{
    Object *o = maria();

    if (o->vy >= LANDING_SPEED_FIRST && o->vy < LANDING_SPEED_END) {      /* the Y speed's high byte is 7 */
        maria_replace_slots_one_two_kind5();
        sound_play(SOUND_LANDED);
    }
    g.may_leave_top = 1;
    maria_stop_moving();
    maria_whole_pixel_x(o);
    maria_whole_pixel_y(o);
    if (maria_read_below((uint8_t)(object_px_x_in_screen(o) + LEDGE_ACROSS), LEDGE_NEAR_BELOW).answer & LEDGE_BIT) {
        ledge_ahead();
        return;
    }
    maria_land_on_marked_back();
}

/*
 * @routine 01DE:2F7 MariaLandOnMarkedFeet
 * WHAT IT DOES: Lands her on the marked floor under her feet: her Y moved by 8 less `row` (the row the feet's read left), then
 * onto a ledge's hold.
 * WAITS: no.
 */
void maria_land_on_marked_feet(uint8_t row)
{
    Object *o = maria();

    world_player_moves_y(o, (int)(8 - row));
    land_on_mark();
}

/*
 * @routine 01DE:305 MariaLandOnMarked
 * WHAT IT DOES: Lands her on a marked floor: her Y up by column 0's row in its tile, then onto a ledge's hold.
 * WAITS: no.
 */
void maria_land_on_marked(void)
{
    Object *o = maria();

    world_player_moves_y(o, -(int)g.column_row[0]);
    land_on_mark();
}

/*
 * @routine 01DE:41F MariaStateLanded
 * WHAT IT DOES: State $0A, after a hard landing: the columns under her; with no footing she falls; a floor lifts her; while her
 * animation runs nothing more; when it has stopped she crouches (state 2, step 0, frame $1B).
 * WAITS: no.
 */
void maria_state_landed(void)
{
    Object *o = maria();

    maria_read_columns();
    if (maria_has_no_footing()) {
        maria_to_fall();
        return;
    }
    (void)maria_land_on_floor();
    if (!maria_animation_wait())
        return;
    o->frame = FRAME_CROUCHED;
    o->state = MARIA_STATE_CROUCH;
    SUBSTATE(o) = 0;
}

/*
 * @routine 01DE:457 MariaSecondJump
 * WHAT IT DOES: Her second jump in the air: slots 11 to 14 claimed, the turn count cleared, state 3 at step 4, no speed, Y speed
 * $FD00 up, animation $0C; with right or left held she faces that way and takes the walking speed, else animation $14.
 * WAITS: no.
 */
void maria_second_jump(void)
{
    Object *o = maria();
    uint8_t facing;

    maria_claim_slots_b();
    g.air_turn_count = 0;
    o->state = MARIA_STATE_JUMP;
    SUBSTATE(o) = STEP_SECOND_JUMP;
    maria_stop_moving();
    o->vy = SECOND_JUMP_VY;
    maria_animation_set(ANIM_SECOND_JUMP);
    if (g.pad_held & PAD_RIGHT_BIT) {
        facing = 0;
    } else if (g.pad_held & PAD_LEFT_BIT) {
        facing = 1;
    } else {
        maria_animation_set(ANIM_SECOND_JUMP_UP);
        return;
    }
    o->facing_left = facing;
    maria_speed_walk();
}

/*
 * @routine 01DE:4A0 MariaStateFall
 * WHAT IT DOES: State 4, the fall: a floor her columns stand on lands her; when the drift delay (FALL_DRIFT_DELAY) runs out she
 * takes the drift's speed by facing; the marked-floor landings and the bit-3 burst; gravity $0048 a frame, held at $07xx; her
 * animation; in step 0 the item press, the attack button and the second jump.
 * WAITS: no.
 */
void maria_state_fall(void)
{
    Object *o = maria();
    uint8_t column;
    int16_t speed;

    if (floor_to_land_on(&column)) {
        maria_jump_land(column);
        return;
    }
    if (FALL_DRIFT_DELAY(o) != 0 && --FALL_DRIFT_DELAY(o) == 0) {
        speed = maria_fall_drift_speed(o->facing_left);
        o->vx = speed;
    }
    if (marked_landing())
        return;
    maria_check_bit3_under();
    object_pull_down(o, FALL_PULL, FALL_TOP_SPEED);
    maria_animation_tick();
    if (SUBSTATE(o) != 0)
        return;
    maria_note_item_press();
    if (maria_use_item()) {
        (void)maria_attack();
        return;
    }
    if (maria_jump_pressed())
        maria_second_jump();
}
