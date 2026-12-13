/*
 * stage6_a4.c: zStage 6's kinds of sector 0A9F that the record's stage06_calls_c.c holds: the flames (kinds $31, $32, $33 and what
 * they throw), the walker that leaps (kind $34), the rise of kind $35 and the states of the stage's boss (kind $36). Kinds $33 and
 * $35.
 *
 * The kinds' own bytes are named in object/stage6.h.
 */
#include "audio/audio.h"
#include "data/stage6_a_tables.h"
#include "object/contact.h"
#include "object/object.h"
#include "object/stage6.h"

#define KIND_FLAME 0x33u
#define KIND_RISE_SHOT 0x35u
#define KIND_BOSS_PART_FIRST 0x37u
#define KIND_BOSS_PART_SECOND 0x39u
#define KIND_BOSS_THROW 0x38u
#define KIND_DEFAULT_DROP 0x84u
#define SLOT_THROWN_FIRST 0x30u
#define SLOT_THROWN_END 0x40u
#define SLOT_FLAME_FIRST 0x50u
#define SLOT_FLAME_END 0x54u
#define STATE_ARMED_PARENT_DONE 4u
#define STATE_HIT_LIGHT 8u
#define STATE_ROUND_BEGUN 4u
#define STATE_WALK_END 3u
#define STATE_LANDED 2u
#define STATE_STAND 4u
#define SPRITE_SET_FLAME_FIRST 3u
#define FLAME_LIFE 0x28u
#define SHOT_LIFE 0x40u
#define PART_FRAME_FIRST 0x92u
#define PART_BOXED_LIFE_ARMED 0x50u
#define PROBE_HEIGHT_WALKER 0x0Cu
#define PROBE_HEIGHT_BOSS 0x0Fu
#define PROBE_HEIGHT_BOUNCE 0x0Fu
#define FALL_FLAME_GRAVITY 0x0018
#define SOUND_FLAME 0x25u
#define SOUND_DROP 0xA8u
#define SOUND_BOSS_HIT 0xA6u
#define SOUND_THROW 0x1Au
#define SOUND_LEAP 0xA5u
#define SOUND_LAND 0x4Au
#define FRAME_THROW 0xC3u
#define FRAME_CARRY_FIRST 0x9Cu
#define HITBOX_ON 0x02u
#define MAP_SCROLL_STOP_SCREEN 0x03u
#define WALK_PICK_MASK 0x03u
#define WALKER_BEAT_MASK 0x7Fu
#define STAND_STATE_LEAVE 3u
#define WALK_OFF_GROUND_MASK 0x1Fu
#define WALK_CARRY_BIT 0x40u
#define PLAYER_SUBSTATE_RUNNING 1u
#define DEATH_Y_SCREEN 0xFEu
#define RISE_START_LIFT (-0x6000)       /* 8.8: the Y speed that lifts kind $35 $60 pixels at its start */
#define RISE_SHOT_SPEED (-0x0200)       /* 8.8 */
#define RISE_SPEED_FIRST ((int16_t)0xFA00)
#define RISE_SPEED_SECOND ((int16_t)0xFE00)
#define SECOND_RISE_SPEED (-0x0300)     /* 8.8 */
#define LEAP_SPEED_Y ((int16_t)0xFA00)
#define LEAP_WAIT 0x60u
#define ROUND_FRAME_BAND 0x03u
#define ROUND_RECORD_BYTE 0x02u
#define BOSS_WAIT_PARTS 0x50u
#define SPRITE_FLIP_PARTS 0x80u
#define NEAR_RANGE 0x60u
#define BOUNCE_HEIGHT_F 0x0Fu
#define BOUNCE_ONLY_ON_STEP_CHANGED 1u
#define HIT_DEAD 0x80u
#define HIT_LIGHT_MARK_MAX 4u

/* True when the floor goes on ahead of a walker that has moved by its speed row's X speed for its facing, and it has not walled: the
   walk of kinds $34's walk states. A wall or no floor under the side it moves to ends it. */
static bool walk_on_ground(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->vx = stage6_walk_speed(WALKER_ROW(o), o->facing_left);
    if ((object_move_and_land(slot, PROBE_HEIGHT_WALKER) & PROBE_WALL) != 0)
        return false;
    (void)object_probe_terrain(PROBE_FLOOR, slot, PROBE_HEIGHT_WALKER, PROBE_LOOK_PLAIN);
    return (g.tile_hit[o->vx < 0 ? 1 : 2] & 0x01u) != 0;
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 0A9F:028 SetFlightAndSpawnKind33_0A9F
 * WHAT IT DOES: Loads the record with a life of $28, moves across (its X speed reversed facing left), takes the X and Y speeds of its
 * pick and its facing, and starts a kind $33 (slot from $50) with its owner.
 * WAITS: no.
 */
void stage6_set_flight_and_spawn_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    (void)object_load_record(slot);
    FLAME_WAIT(o) = FLAME_LIFE;
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
    o->vx = stage6_flight_speed_x(FLAME_PICK(o), o->facing_left);
    o->vy = stage6_flight_speed_y(FLAME_PICK(o), o->facing_left);
    to = object_find_free(SLOT_FLAME_FIRST, SLOT_FLAME_END);
    if (to < 0)
        return;
    object_start_at_place(KIND_FLAME, slot, (unsigned)to);
    OWNER_SLOT(&g.objects[to]) = OWNER_SLOT(o);
}

/*
 * @routine 0A9F:085 WaitThenArmFollowY0A9F
 * WHAT IT DOES: Counts its wait down; on zero plays sound $25, turns the hit box on, restarts the animation and steps the state on;
 * then follows its owner's Y.
 * WAITS: no.
 */
void stage6_wait_then_arm_follow_y(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--FLAME_WAIT(o) == 0) {
        sound_play(SOUND_FLAME);
        o->hitbox_on = HITBOX_ON;
        restart_animation(o);
        o->state++;
    }
    stage6_follow_parent_y_or_clear(slot);
}

/*
 * @routine 0A9F:0A0 FollowParentYOrClear0A9F
 * WHAT IT DOES: Takes the Y position (low byte) of its owner's slot, and removes the object once that slot is in state 4.
 * WAITS: no.
 */
void stage6_follow_parent_y_or_clear(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *owner = &g.objects[OWNER_SLOT(o)];

    /* the low byte of the pixel alone: its own screen and fraction stay (live) */
    object_set_px_y_in_screen(o, object_px_y_in_screen(owner));
    if (owner->state == STATE_ARMED_PARENT_DONE)
        object_clear(slot);
}

/*
 * @routine 0A9F:0B4 PlayListMoveFall0A9F
 * WHAT IT DOES: Plays the list its pick chooses and moves; with the pick 1 also adds $18 to the Y speed.
 * WAITS: no.
 */
void stage6_play_list_move_fall(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage6_fall_list(FLAME_PICK(o)));
    object_apply_velocity(slot);
    if (FLAME_PICK(o) != 1)
        return;
    o->vy = (int16_t)(o->vy + FALL_FLAME_GRAVITY);
}

/*
 * @routine 0A9F:10E MoveAndSpawnKind33_0A9F
 * WHAT IT DOES: Loads the record with a life of $40, moves across (its X speed reversed facing left), starts a kind $33 (slot from
 * $50) with pick 1 and its owner, then takes the X speed of its facing and moves across again.
 * WAITS: no.
 */
void stage6_move_and_spawn_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    (void)object_load_record(slot);
    FLAME_WAIT(o) = SHOT_LIFE;
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
    to = object_find_free(SLOT_FLAME_FIRST, SLOT_FLAME_END);
    if (to >= 0) {
        object_start_at_place(KIND_FLAME, slot, (unsigned)to);
        FLAME_PICK(&g.objects[to]) = 1;
        OWNER_SLOT(&g.objects[to]) = OWNER_SLOT(o);
    }
    o->vx = stage6_shot_speed(o->facing_left);      /* state 0 of a started slot: the negate above and the moves left its X speed 0, so the fraction is 0 */
    object_apply_velocity_x(slot);
}

/*
 * @routine 0A9F:15D PlayBoxedListThenClear0A9F
 * WHAT IT DOES: Plays its list with the hit box of each frame, and removes the object when its life runs out.
 * WAITS: no.
 */
void stage6_play_boxed_list_then_clear(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_BOXED));
    stage6_hit_box_from_frame_92(slot);
    if (--FLAME_WAIT(o) == 0)
        object_clear(slot);
}

/*
 * @routine 0A9F:1D5 TimedListFollowParent0A9F
 * WHAT IT DOES: State 0 loads the record with sprite set its pick plus 3 and a life of $28; later plays the list its pick chooses,
 * follows its owner's Y, and is removed when its life runs out.
 * WAITS: no.
 */
void stage6_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = (uint8_t)(FLAME_PICK(o) + SPRITE_SET_FLAME_FIRST);
        FLAME_WAIT(o) = FLAME_LIFE;
        return;
    }
    (void)object_play_list(slot, stage6_timed_list(FLAME_PICK(o)));
    if (--FLAME_WAIT(o) == 0) {
        object_clear(slot);
        return;
    }
    stage6_follow_parent_y_or_clear(slot);
}

/*
 * @routine 0A9F:24D CarrySlotInWorkE0A9F
 * WHAT IT DOES: Carries the object in the slot it holds: puts it at the walker's place, moves it by the offset of the walker's frame
 * (X reversed facing left), stops it and clears its hits, and puts it back to state 2 when it is in state 2 or more. (The original
 * left the carry set when it did, and the roll of the routine after it took the carry in; here that roll takes none.)
 * WAITS: no.
 */
void stage6_carry_held_slot(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *held;
    unsigned carried = WALKER_CARRIED(o);
    uint8_t frame = o->frame;
    int8_t offset;

    if (carried == 0)
        return;
    held = &g.objects[carried];
    object_copy_place(slot, carried);
    offset = stage6_carry_offset_x(frame);
    /* only the whole parts of the held object's speeds are set: its fractions are what its own kind's steps left since the last carry
       (they are cleared just below each time, and its gravity or record may add some between), and move it this once */
    object_set_vx_whole(held, (int8_t)(o->facing_left != 0 ? -offset : offset));      /* the negation wraps in a byte: -(-128) is -128 */
    object_set_vy_whole(held, stage6_carry_offset_y(frame));
    object_apply_velocity(carried);                     /* the carried object moved by the offset, then stopped */
    held->vx = 0;
    held->vy = 0;
    held->hit_taken = 0;
    if (held->state < STATE_LANDED)
        return;
    held->state = STATE_LANDED;
}

/*
 * @routine 0A9F:2C0 RandomWorkDOnZeroG0A9F
 * WHAT IT DOES: When the walker's beat has its low seven bits 0, picks its walk row at random, 0 to 3.
 * WAITS: no.
 */
void stage6_random_work_d_on_zero_g(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((WALKER_BEAT(o) & WALKER_BEAT_MASK) != 0)
        return;
    WALKER_ROW(o) = object_player_distance_sum(slot) & WALK_PICK_MASK;
}

/*
 * @routine 0A9F:2FF SpawnDropByField93_0A9F
 * WHAT IT DOES: Starts kind $84, or with an item in hand the kind it chooses (setting the item's first use and clearing the item in
 * hand; kind 0 starts nothing), in a slot from $30, keeps that slot in its carried slot and plays sound $A8.
 * WAITS: no.
 */
void stage6_spawn_drop_by_field_93(unsigned slot)
{
    uint8_t kind = KIND_DEFAULT_DROP;
    int piece;

    if (g.item_in_hand != 0) {
        g.item_first_use = 1;
        kind = stage6_drop_kind(g.item_in_hand);
        g.item_in_hand = 0;
        if (kind == 0)
            return;
    }
    piece = object_find_free(SLOT_THROWN_FIRST, SLOT_THROWN_END);
    if (piece < 0)
        return;
    object_start_at_place(kind, slot, (unsigned)piece);
    WALKER_CARRIED(&g.objects[slot]) = (uint8_t)piece;
    sound_play(SOUND_DROP);
}

/*
 * @routine 0A9F:337 LandThenStateOn0A9F
 * WHAT IT DOES: Falls with height $0C and on landing steps the state on.
 * WAITS: no.
 */
void stage6_land_then_state_on(unsigned slot)
{
    if ((object_stop_on_landing(slot, PROBE_HEIGHT_WALKER, true, false) & PROBE_FLOOR) != 0)
        g.objects[slot].state++;
}

/*
 * @routine 0A9F:342 PlayFaceThenWalk0A9F
 * WHAT IT DOES: Plays its list, faces the player, and walks.
 * WAITS: no.
 */
void stage6_play_face_then_walk(unsigned slot)
{
    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_FACE_WALK));
    g.objects[slot].facing_left = object_left_of_player(slot);
    stage6_walk_until_edge(slot);
}

/*
 * @routine 0A9F:358 WalkUntilEdge0A9F
 * WHAT IT DOES: Walks at the speed of its row and its facing; goes to state 3, substate 0 when the move stops it, when there is no
 * floor on the side it moves to, one time in 32, or while the player is in substate 1.
 * WAITS: no.
 */
void stage6_walk_until_edge(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (walk_on_ground(slot)) {
        /* the roll carries in bit 6 of the X speed's high byte, as the original's rotates left it (reference stage06_calls_c.c:3099) */
        unsigned roll = object_player_distance_sum_far_from(
            slot, ((o->vx >> 8) & WALK_CARRY_BIT) != 0 ? OBJECT_FAR_AWAY_CARRIED : OBJECT_FAR_AWAY);

        if ((roll & WALK_OFF_GROUND_MASK) != 0 && the_player()->substate != PLAYER_SUBSTATE_RUNNING)
            return;
    }
    o->state = STAND_STATE_LEAVE;
    o->substate = 0;
}

/*
 * @routine 0A9F:3C3 JumpAtRandomThenLand0A9F
 * WHAT IT DOES: Substate 0 takes one of four X and Y speeds at random (X reversed facing left), restarts the animation and steps the
 * substate on; later ones land.
 * WAITS: no.
 */
void stage6_jump_at_random_then_land(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned pick;

    if (o->substate != 0) {
        stage6_play_list_until_landed(slot);
        return;
    }
    pick = object_player_distance_sum(slot) & WALK_PICK_MASK;
    o->vx = stage6_jump_speed_x(pick);
    o->vy = stage6_jump_speed_y(pick);
    restart_animation(o);
    o->substate++;
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 0A9F:40A PlayListUntilLanded0A9F
 * WHAT IT DOES: Plays its list and falls with height $0C reading only the first column of floor; on landing restarts the animation
 * in state 2, substate 0, with its round cleared.
 * WAITS: no.
 */
void stage6_play_list_until_landed(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_UNTIL_LANDED));
    if ((object_stop_on_landing(slot, PROBE_HEIGHT_WALKER, true, true) & PROBE_FLOOR) == 0)
        return;
    restart_animation(o);
    o->state = STATE_LANDED;
    o->substate = 0;
    WALKER_ROUND(o) = 0;
}

/*
 * @routine 0A9F:436 WalkRightCounted0A9F
 * WHAT IT DOES: Plays its list facing right and walks at the speed of its row; steps the state on (substate 0, animation restarted)
 * when the move stops it, when there is no floor ahead, or when its steps count out.
 * WAITS: no.
 */
void stage6_walk_right_counted(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_WALK_RIGHT));
    o->facing_left = 0;
    if (walk_on_ground(slot) && --WALKER_STEPS(o) != 0)
        return;
    restart_animation(o);
    o->state++;
    o->substate = 0;
}

/*
 * @routine 0A9F:4B2 PlayListThenRise0A9F_4B2
 * WHAT IT DOES: Plays its list; when it ends, stops across, takes a Y speed of $FA00, restarts the animation and steps the substate
 * on.
 * WAITS: no.
 */
void stage6_kind_34_play_list_then_rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage6_a_list(STAGE6_A_LIST_RISE_FIRST)) != FRAME_LIST_ENDED)
        return;
    o->vx = 0;
    o->vy = RISE_SPEED_FIRST;
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 0A9F:4D7 FlyListThenSpawnKind35_0A9F
 * WHAT IT DOES: Moves with gravity and plays its list; when it ends, starts a kind $35 (slot from $30), takes a Y speed of $FE00,
 * restarts the animation and steps the substate on.
 * WAITS: no.
 */
void stage6_fly_list_then_spawn_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    object_apply_gravity(slot);
    object_apply_velocity(slot);
    if (object_play_list(slot, stage6_a_list(STAGE6_A_LIST_FLY_SPAWN)) != FRAME_LIST_ENDED)
        return;
    to = object_find_free(SLOT_THROWN_FIRST, SLOT_THROWN_END);
    if (to < 0)
        return;
    object_start_at_place(KIND_RISE_SHOT, slot, (unsigned)to);
    o->vy = RISE_SPEED_SECOND;
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 0A9F:506 PlayListMoveYClear0A9F
 * WHAT IT DOES: Plays its list, then moves up or down and is removed at Y screen $FE.
 * WAITS: no.
 */
void stage6_play_list_move_y_clear(unsigned slot)
{
    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_MOVE_Y));
    stage6_move_y_clear_at_fe(slot);
}

/*
 * @routine 0A9F:511 MoveYClearAtFE0A9F
 * WHAT IT DOES: Moves by its Y speed and removes the object once its Y screen byte is $FE.
 * WAITS: no.
 */
void stage6_move_y_clear_at_fe(unsigned slot)
{
    object_apply_velocity_y(slot);
    if (object_y_screen(&g.objects[slot]) == DEATH_Y_SCREEN)
        object_clear(slot);
}

/*
 * @routine 0A9F:536 StartHighThenRise0A9F
 * WHAT IT DOES: State 0 loads the record, moves the object up by $60 and leaves it a Y speed of $FE00; later states move it and
 * remove it at Y screen $FE.
 * WAITS: no.
 */
void stage6_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        stage6_move_y_clear_at_fe(slot);
        return;
    }
    (void)object_load_record(slot);
    o->vy = RISE_START_LIFT;                        /* a fresh slot: the fraction is 0 */
    object_apply_velocity_y(slot);
    o->vy = RISE_SHOT_SPEED;                        /* the whole part just written with fraction 0 */
}

/*
 * @routine 0A9F:57F FacePlayerEvery16_0A9F
 * WHAT IT DOES: In the states a table marks, faces the player when its beat's low four bits are 0.
 * WAITS: no.
 */
void stage6_face_player_every_16(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (stage6_faces_player_in_state(o->state) == 0)
        return;
    if ((BOSS_BEAT(o) & 0x0Fu) != 0)
        return;
    o->facing_left = object_left_of_player(slot);
}

/*
 * @routine 0A9F:5D2 State8WhenHit0A9F
 * WHAT IT DOES: Below state 8, when bit 7 of its hit status is set, plays sound $A6 (on the first screen), restarts the animation
 * and goes to state 8, substate 0.
 * WAITS: no.
 */
void stage6_state_8_when_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state >= STATE_HIT_LIGHT)
        return;
    if ((o->hit_status & HIT_DEAD) == 0)
        return;
    object_sound_if_on_first_screen(SOUND_BOSS_HIT, slot);
    restart_animation(o);
    o->state = STATE_HIT_LIGHT;
    o->substate = 0;
}

/*
 * @routine 0A9F:621 StartPartsHoldDoors0A9F
 * WHAT IT DOES: Loads the record with a round wait of $50 and sprite flip $80, holds the stage's doors shut, and starts kinds $37
 * and $39 in the next two slots.
 * WAITS: no.
 */
void stage6_start_parts_hold_doors(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    BOSS_ROUND_WAIT(o) = BOSS_WAIT_PARTS;
    g.stage_door_held = 1;
    o->sprite_flip = SPRITE_FLIP_PARTS;
    object_clear(slot + 1u);
    object_start_at_place(KIND_BOSS_PART_FIRST, slot, slot + 1u);
    object_clear(slot + 2u);
    object_start_at_place(KIND_BOSS_PART_SECOND, slot, slot + 2u);
}

/*
 * @routine 0A9F:647 StateOnWhenNear60_0A9F
 * WHAT IT DOES: Steps the state on when the player is less than $60 away across.
 * WAITS: no.
 */
void stage6_state_on_when_near_60(unsigned slot)
{
    if (object_distance_x(slot).distance < NEAR_RANGE)
        g.objects[slot].state++;
}

/*
 * @routine 0A9F:652 PlayListThenRise0A9F_652
 * WHAT IT DOES: Plays its list; when it ends, clears the sprite flip, takes a Y speed high byte of $FD and steps the state on.
 * WAITS: no.
 */
void stage6_kind_36_play_list_then_rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage6_a_list(STAGE6_A_LIST_RISE_SECOND)) != FRAME_LIST_ENDED)
        return;
    o->sprite_flip = 0;
    o->vy = SECOND_RISE_SPEED;                           /* state 2 runs once and no write of this kind's Y speed came before it: the fraction is 0 */
    o->state++;
}

/*
 * @routine 0A9F:67E LandSoundArm0A9F
 * WHAT IT DOES: Falls with height $0F; on landing plays sound $4A (on the first screen), turns the hit box on and steps the state
 * on.
 * WAITS: no.
 */
void stage6_land_sound_arm(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((object_stop_on_landing(slot, PROBE_HEIGHT_BOSS, true, false) & PROBE_FLOOR) == 0)
        return;
    object_sound_if_on_first_screen(SOUND_LAND, slot);
    o->hitbox_on = HITBOX_ON;
    o->state++;
}

/*
 * @routine 0A9F:6AC BounceByListStep0A9F
 * WHAT IT DOES: Plays its list; as each step begins, takes the X speed its side picks and moves across, bouncing at walls.
 * WAITS: no.
 */
void stage6_bounce_by_list_step(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage6_a_list(STAGE6_A_LIST_BOUNCE)) != FRAME_CHANGED)
        return;
    o->vx = stage6_bounce_speed(BOSS_BOUNCE_SIDE(o));       /* this kind's X speeds are all whole parts (and its negates keep them so): the fraction is 0 */
    stage6_bounce_at_walls_height_f(slot);
}

/*
 * @routine 0A9F:6C2 BounceAtWallsHeightF0A9F
 * WHAT IT DOES: Moves across and bounces at walls with a probe height of $0F.
 * WAITS: no.
 */
void stage6_bounce_at_walls_height_f(unsigned slot)
{
    (void)object_bounce_at_walls(slot, BOUNCE_HEIGHT_F);
}

/*
 * @routine 0A9F:750 ThrowKind38AtFrameC3_0A9F
 * WHAT IT DOES: Plays its list; as frame $C3 begins, plays sound $1A and starts a kind $38 (slot from $30) with the object's
 * facing; when the list ends, goes on to the next round.
 * WAITS: no.
 */
void stage6_throw_kind_38_at_frame_c3(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, stage6_a_list(STAGE6_A_LIST_THROW_FRAME));
    int to;

    if (step == FRAME_LIST_ENDED) {
        stage6_next_round_to_state_4(slot);
        return;
    }
    if (step != FRAME_CHANGED || o->frame != FRAME_THROW)
        return;
    sound_play(SOUND_THROW);
    to = object_find_free(SLOT_THROWN_FIRST, SLOT_THROWN_END);
    if (to < 0)
        return;
    object_start_at_place(KIND_BOSS_THROW, slot, (unsigned)to);
    g.objects[to].facing_left = o->facing_left;
}

/*
 * @routine 0A9F:78D NextRoundToState4_0A9F
 * WHAT IT DOES: Restarts the animation in state 4, counts its rounds on, takes the round's wait and sets its record byte to 2.
 * WAITS: no.
 */
void stage6_next_round_to_state_4(unsigned slot)
{
    Object *o = &g.objects[slot];

    restart_animation(o);
    o->state = STATE_ROUND_BEGUN;
    BOSS_ROUND(o)++;
    BOSS_ROUND_WAIT(o) = stage6_round_wait(BOSS_ROUND(o) & ROUND_FRAME_BAND);
    o->touch_hit = ROUND_RECORD_BYTE;
}

/*
 * @routine 0A9F:7B1 SoundA5ThenSubstateOn0A9F
 * WHAT IT DOES: Plays sound $A5 and steps the substate on.
 * WAITS: no.
 */
void stage6_sound_a5_then_substate_on(unsigned slot)
{
    sound_play(SOUND_LEAP);
    g.objects[slot].substate++;
}

/*
 * @routine 0A9F:7FE LeapByFacingWithSound0A9F
 * WHAT IT DOES: Plays sound $A5, takes the X speed of its facing and a Y speed of $FA00, sets its wait to $60 and steps the substate
 * on.
 * WAITS: no.
 */
void stage6_leap_by_facing_with_sound(unsigned slot)
{
    Object *o = &g.objects[slot];

    sound_play(SOUND_LEAP);
    o->vx = stage6_leap_facing_speed(o->facing_left);
    o->vy = LEAP_SPEED_Y;
    BOSS_WAIT(o) = LEAP_WAIT;
    o->substate++;
}
