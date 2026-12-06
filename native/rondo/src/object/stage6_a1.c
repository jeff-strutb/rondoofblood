/*
 * stage6_a1.c: zStage 6's kinds of sectors 0A9A and 0A9B that the record's stage06_calls_c.c holds: the ring that kind $2F starts
 * through kind $2A, the pushed block, the light, the arc and the pieces that burst. Kinds $2A, $2F, $48, $4A and $4E.
 *
 * The kinds' own bytes are named in object/stage6.h.
 */
#include "audio/audio.h"
#include "data/stage6_a_tables.h"
#include "object/contact.h"
#include "object/object.h"
#include "object/stage6.h"

#define SOUND_BURST 0x19u
#define SOUND_LIGHT 0x3Au
#define SOUND_SLOT_29_LOW 0x4Eu
#define KIND_RING_SPAWN 0x2Au
#define KIND_RING_PART 0x2Bu
#define KIND_WALKER 0x2Cu
#define KIND_SHARD 0x8Bu
#define KIND_FALLING_PIECE 0x9Bu
#define KIND_BONE_PIECE 0x36u
#define SPAWN_GROUP_FIRST 0x10u         /* kind $2A's three groups of seven slots, from the first slot of the enemies */
#define SPAWN_GROUP_SIZE 7u
#define SPAWN_GROUP_END 0x25u
#define SPAWN_WAIT_FULL 0x40u
#define SPAWN_WAIT_STARTED 0xA0u
#define RING_PARTS 6u
#define RING_LAST_PART 5u
#define RING_PHASE_STEP 4u
#define PARTS_OFFSET_TIMES 4u
#define FREE_FIRST_20 0x20u
#define FREE_FIRST_30 0x30u
#define FREE_END 0x40u
#define FREE_FIRST_38 0x38u
#define SLOT_29 0x29u
#define LINE_29 0xB0u
#define LAST_PART_HIT_REACTION 0x44u
#define LAST_PART_HITBOX 0x02u
#define KIND_BONE_SLOT 0x10u
#define ATTR_LIGHT 0x87u
#define ATTR_SHED 0x10u
#define BOX_PUSHED_WIDTH 0x1Cu
#define BOX_PUSHED_HEIGHT 0x1Au
#define PUSHED_WAIT_FRAMES 5u
#define FRAME_DROP 0x6Bu
#define FRAME_DIRECTION_BASE 0x70u
#define DROP_SPEED_Y 0x17u
#define SHARD_FIVE_HITS 5u
#define LIGHT_FRAME_FIRST 5u
#define BREAKABLE_HALF_HEIGHT 0x10u
#define BREAKABLE_FRAME 0x14u
#define SPRITE_SET_BOSS 6u
#define KNOCK_SPEED_X 0x0180
#define KNOCK_SPEED_Y ((int16_t)0xFC80)
#define KIND_NO_KNOCK 0xCEu
#define LEVEL_Y_STEPS 4u
#define KIND_ARC_SHED KIND_FALLING_PIECE

/*
 * @routine 0A9A:6C4 SpawnKind2AWhenRoom0A9A
 * WHAT IT DOES: State 0 loads the record; then counts its wait down and on zero looks for seven empty slots in a row at $10, $17
 * or $1E: with them, starts a kind $2A in the first and waits $A0 frames; without, waits $40.
 * WAITS: no.
 */
void stage6_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned group;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (SPAWNER_WAIT(o) != 0) {
        SPAWNER_WAIT(o)--;
        return;
    }
    for (group = SPAWN_GROUP_FIRST; ; group += SPAWN_GROUP_SIZE) {
        uint8_t kinds = 0;
        unsigned i;

        for (i = 0; i < SPAWN_GROUP_SIZE; i++)
            kinds |= g.objects[group + i].kind;
        if (kinds == 0)
            break;
        if (group + SPAWN_GROUP_SIZE == SPAWN_GROUP_END) {
            SPAWNER_WAIT(o) = SPAWN_WAIT_FULL;
            return;
        }
    }
    object_clear(group);
    object_start_at_place(KIND_RING_SPAWN, slot, group);
    SPAWNER_WAIT(o) = SPAWN_WAIT_STARTED;
}

/*
 * @routine 0A9A:70B PlaceAndStartSixKind2B0A9A
 * WHAT IT DOES: State 0 puts the object at one of eight places chosen at random, drifts it with the scroll, starts six kind $2B
 * parts in the next six slots (their direction from the place's record, their phase 0, 4 to $14, their number 0 to 5) and loads its
 * record; later it clears itself once the next slot no longer holds kind $2B.
 * WAITS: no.
 */
void stage6_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6Place place;
    unsigned number;

    if (o->state != 0) {
        if (g.objects[slot + 1u].kind != KIND_RING_PART)
            object_clear(slot);
        return;
    }
    place = stage6_ring_place(object_player_distance_sum(slot, false) & 0x07u);
    o->x = (o->x & 0xFFu) | (uint32_t)place.x << 8;      /* screen 0, the place's pixel; its fraction stays (live: the stream's place) */
    object_set_px_y(o, place.y);
    stage6_drift_with_scroll_speed(slot);
    for (number = 0; number < RING_PARTS; number++) {
        unsigned part = slot + 1u + number;
        Object *p = &g.objects[part];

        object_clear(part);
        object_start_at_place(KIND_RING_PART, slot, part);
        RING_DIRECTION(p) = place.direction;
        RING_PHASE(p) = (uint8_t)(number * PARTS_OFFSET_TIMES);
        RING_NUMBER(p) = (uint8_t)number;
    }
    (void)object_load_record(slot);
}

/*
 * @routine 0A9A:7D1 LoadAndArmLastPart0A9A
 * WHAT IT DOES: Loads the record; the last part of the ring (number 5) also takes its pick from a table by a random roll, turns its
 * hit box on, takes hit reaction $44 and clears its hit status.
 * WAITS: no.
 */
void stage6_load_and_arm_last_part(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    if (RING_NUMBER(o) != RING_LAST_PART)
        return;
    RING_LAST_PICK(o) = stage6_last_part_pick(object_player_distance_sum(slot, true) & 0x03u);   /* the compare with 5 left the carry set */
    o->hitbox_on = LAST_PART_HITBOX;
    o->hit_reaction = LAST_PART_HIT_REACTION;
    o->hit_status = 0;
}

/*
 * @routine 0A9B:04A FollowPrevThenMove0A9B
 * WHAT IT DOES: Puts the object at the place of the slot before it, then moves it as its direction gives.
 * WAITS: no.
 */
void stage6_follow_prev_then_move(unsigned slot)
{
    object_copy_place(slot - 1u, slot);
    stage6_move_by_direction_frame(slot);
}

/*
 * @routine 0A9B:050 MoveByDirectionFrame0A9B
 * WHAT IT DOES: The last part (number 5) turns and drops at the player instead; the others take the X and Y speeds of the direction
 * (bit 7 reverses both), move, and show frame $70 plus the top four bits of the direction (bit 6 picks the rounding added).
 * WAITS: no.
 */
void stage6_move_by_direction_frame(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t direction;

    if (RING_NUMBER(o) == RING_LAST_PART) {
        stage6_turn_and_drop_at_player(slot);
        return;
    }
    direction = RING_DIRECTION(o);
    o->vx = stage6_direction_speed_x(direction);
    o->vy = stage6_direction_speed_y(direction);
    if (direction & 0x80u) {
        object_negate_velocity_x(slot);
        object_negate_velocity_y(slot);
    }
    object_apply_velocity(slot);
    o->frame = (uint8_t)((uint8_t)(direction + stage6_direction_round((direction >> 6) & 0x01u)) >> 4) + FRAME_DIRECTION_BASE;
}

/*
 * @routine 0A9B:0B7 TurnAndDropAtPlayer0A9B
 * WHAT IT DOES: Shows frame $6B, faces the player, takes the X speed of that facing and a Y speed of $17 down, and moves.
 * WAITS: no.
 */
void stage6_turn_and_drop_at_player(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->frame = FRAME_DROP;
    o->facing_left = object_side_of_player(slot) & 0x01u;
    o->vx = stage6_drop_speed(o->facing_left);      /* object_clear emptied the part's slot and only these writes touch its speeds: the fractions are 0 */
    o->vy = (int16_t)(DROP_SPEED_Y << 8);
    object_apply_velocity(slot);
}

/*
 * @routine 0A9B:327 BecomeKind2CInY0A9B
 * WHAT IT DOES: Starts a kind $2C in slot `part` at the object's place (clearing it again if its X screen is not 0) and removes the
 * object. (The original also gave the object a Y speed of $FC00 just before removing it: nothing reads it.)
 * WAITS: no.
 */
void stage6_become_kind_2c_in_y(unsigned slot, unsigned part)
{
    object_start_at_place(KIND_WALKER, slot, part);
    if (object_x_screen(&g.objects[part]) != 0)
        object_clear(part);
    object_clear(slot);
}

/*
 * @routine 0A9B:397 SoundWhenSlot29Low0A9B
 * WHAT IT DOES: Once slot $29's Y position is $00B0 or more (and under $0100), plays sound $4E and steps the state on.
 * WAITS: no.
 */
void stage6_sound_when_slot_29_low(unsigned slot)
{
    uint16_t y = object_px_y(&g.objects[SLOT_29]);

    if (y >= 0x100u || y < LINE_29)
        return;
    sound_play(SOUND_SLOT_29_LOW);
    g.objects[slot].state++;
}

/*
 * @routine 0A9B:3AC SetLevelYSteps0A9B
 * WHAT IT DOES: Sets the level's Y word to the value of the step it is at and steps it on; at step 4 removes the object.
 * WAITS: no.
 */
void stage6_set_level_y_steps(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (LEVEL_STEP(o) == LEVEL_Y_STEPS) {
        object_clear(slot);
        return;
    }
    g.level_y_word = stage6_level_y_step(LEVEL_STEP(o));
    LEVEL_STEP(o)++;
}

/*
 * @routine 0A9B:3E8 LoadFrameByArg0A9B
 * WHAT IT DOES: Loads the record and shows frame 1 plus the start argument.
 * WAITS: no.
 */
void stage6_load_frame_by_arg(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    o->frame = (uint8_t)(0x01u + o->start_arg);
}

/*
 * @routine 0A9B:3F5 RecordThenSpeedByArg0A9B
 * WHAT IT DOES: With its X screen 0 and slot $10 not holding kind $36, records the object's event, takes an X speed by the start
 * argument and steps the state on.
 * WAITS: no.
 */
void stage6_record_then_speed_by_arg(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_x_screen(o) != 0)
        return;
    if (g.objects[KIND_BONE_SLOT].kind == KIND_BONE_PIECE)
        return;
    (void)record_object_event(slot);
    o->vx = stage6_start_speed(o->start_arg);       /* the stream emptied the slot and state 2 (gravity on Y) never writes X: the fraction is 0 */
    o->state++;
}

/*
 * @routine 0A9B:433 ContactWhilePlayerMovesY0A9B
 * WHAT IT DOES: Sets sprite attribute $87; when the object touches the player while the player's Y speed has a high byte, keeps the
 * side the player is on, sets its wait to 5 and steps the state on.
 * WAITS: no.
 */
void stage6_contact_while_player_moves_y(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->sprite_attr = ATTR_LIGHT;
    if (!object_contact_with_player(slot, BOX_PUSHED_WIDTH, BOX_PUSHED_HEIGHT))
        return;
    if ((uint8_t)(g.objects[0].vy >> 8) == 0)
        return;
    PUSHED_SIDE(o) = object_side_of_player(slot) & 0x01u;
    PUSHED_WAIT(o) = PUSHED_WAIT_FRAMES;
    o->state++;
}

/*
 * @routine 0A9B:45B ContactThenCountDown0A9B
 * WHAT IT DOES: Lets the player touch the object, counts its wait down and on zero steps the state on.
 * WAITS: no.
 */
void stage6_contact_then_count_down(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_contact_with_player(slot, BOX_PUSHED_WIDTH, BOX_PUSHED_HEIGHT);
    if (--PUSHED_WAIT(o) == 0)
        o->state++;
}

/*
 * @routine 0A9B:46F PlayListByWorkE0A9B
 * WHAT IT DOES: Plays the frame list the side it was pushed from chooses; when it ends, goes to state 1.
 * WAITS: no.
 */
void stage6_play_list_by_pushed_side(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage6_side_list(PUSHED_SIDE(o))) == FRAME_LIST_ENDED)
        o->state = 1;
}

/*
 * @routine 0A9B:52B KnockBackAndBurst0A9B
 * WHAT IT DOES: Runs the wait-to-be-hit step; then, unless the object is kind $CE, gives it a speed of $0180 across and $FC80 up,
 * plays sound $19 and starts a debris burst.
 * WAITS: no.
 */
void stage6_kind_4e(unsigned slot)
{
    Object *o = &g.objects[slot];

    item_step_release_on_hit(slot);
    if (o->kind == KIND_NO_KNOCK)
        return;
    o->vx = KNOCK_SPEED_X;
    o->vy = KNOCK_SPEED_Y;
    sound_play(SOUND_BURST);
    start_debris_burst(slot, 1);
}

/*
 * @routine 0A9B:578 LoadBoxAndWaitByArg0A9B
 * WHAT IT DOES: Loads the record, shows frame 5, and takes its hit box and its wait (for both its counts) by the start argument.
 * WAITS: no.
 */
void stage6_load_box_and_wait_by_arg(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6HitBox box;

    (void)object_load_record(slot);
    o->frame = LIGHT_FRAME_FIRST;
    box = stage6_light_box(o->start_arg);
    o->hitbox_half_w = box.half_width;
    o->hitbox_half_h = box.half_height;
    o->hitbox_dx = box.x_offset;
    o->hitbox_dy = box.y_offset;
    LIGHT_HOLD(o) = stage6_light_wait(o->start_arg);
    LIGHT_RISE(o) = LIGHT_HOLD(o);
}

/*
 * @routine 0A9B:5EB FrameAndWaitByArg0A9B
 * WHAT IT DOES: Takes a frame and the rise by the start argument, plays sound $3A and steps the substate on.
 * WAITS: no.
 */
void stage6_frame_and_wait_by_arg(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->frame = stage6_light_frame(o->start_arg);
    LIGHT_RISE(o) = stage6_light_frame_wait(o->start_arg);
    sound_play(SOUND_LIGHT);
    o->substate++;
}

/*
 * @routine 0A9B:603 RiseThenBecomeKind0A9B
 * WHAT IT DOES: Moves the object up a pixel a frame while its rise counts down; on zero records its event and turns it into the
 * kind the start argument chooses, in state 0 with its hit box offsets and Y speed cleared.
 * WAITS: no.
 */
void stage6_rise_then_become_kind(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_set_px_y(o, (uint16_t)((object_px_y(o) & 0xFF00u) | (uint8_t)(object_px_y_in_screen(o) - 1)));      /* the low byte alone: no borrow into its screen (live) */
    if (--LIGHT_RISE(o) != 0)
        return;
    (void)record_object_event(slot);
    o->kind = stage6_light_become_kind(o->start_arg);
    o->state = 0;
    o->substate = 0;
    o->hitbox_dx = 0;
    o->hitbox_dy = 0;
    o->vy = 0;
}

/*
 * @routine 0A9B:6E7 BreakAfterFiveHits0A9B
 * WHAT IT DOES: State 0 loads the record with half height $10, sprite set 6 and frame $14; later, once hit 5 times or more, records
 * its event, becomes kind $8B in state 0, plays sound $19 and starts a debris burst.
 * WAITS: no.
 */
void stage6_kind_48(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->hitbox_half_h = BREAKABLE_HALF_HEIGHT;
        o->sprite_set = SPRITE_SET_BOSS;
        o->frame = BREAKABLE_FRAME;
        return;
    }
    if (o->hit_taken < SHARD_FIVE_HITS)
        return;
    (void)record_object_event(slot);
    o->kind = KIND_SHARD;
    o->state = 0;
    sound_play(SOUND_BURST);
    start_debris_burst(slot, 1);
}

/*
 * @routine 0A9B:738 PlayFixedList0A9B
 * WHAT IT DOES: Plays the frame list of the piece that waits to break.
 * WAITS: no.
 */
void stage6_play_fixed_list(unsigned slot)
{
    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_FIXED));
}

/*
 * @routine 0A9B:7A5 FreeSlotFrom38_0A9B
 * WHAT IT DOES: Finds the first empty slot from $38 to $3F and clears it. Returns it, or -1 when none is empty.
 * WAITS: no.
 */
int stage6_free_slot_from_38(void)
{
    return object_find_free(FREE_FIRST_38, FREE_END);
}

/*
 * @routine 0A9B:7BD ArcAndShedKind9B0A9B
 * WHAT IT DOES: State 0 loads the record with sprite set 6 and the frame and X and Y speeds its pick chooses; later moves it with
 * gravity and every fourth frame starts a kind $9B (slot from $20) with sprite attribute $10.
 * WAITS: no.
 */
void stage6_kind_4a(unsigned slot)
{
    Object *o = &g.objects[slot];
    int piece;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = SPRITE_SET_BOSS;
        o->frame = stage6_arc_frame(ARC_PICK(o));
        o->vx = stage6_arc_speed_x(ARC_PICK(o));
        o->vy = stage6_arc_speed_y(ARC_PICK(o));
        return;
    }
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
    object_apply_gravity(slot);
    if ((g.wave_counter & 0x03u) != 0)
        return;
    piece = object_find_free(FREE_FIRST_20, FREE_END);
    if (piece < 0)
        return;
    object_start_at_place(KIND_ARC_SHED, slot, (unsigned)piece);
    g.objects[piece].sprite_attr = ATTR_SHED;
}
