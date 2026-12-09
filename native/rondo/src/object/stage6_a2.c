/*
 * stage6_a2.c: zStage 6's kinds of sectors 0A9C and 0A9D that the record's stage06_calls_c.c holds: the one that steers round a
 * slot, the scroll lock and what it spawns, the one that breaks into a kind, the one that turns when hit, the flier that bobs and
 * the leaper's states. Kinds $21, $23, $27, $29, $3A, $3C and $4B.
 *
 * The kinds' own bytes are named in object/stage6.h.
 */
#include "audio/audio.h"
#include "data/stage6_a_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage5_level.h"
#include "object/stage6.h"
#include "system/fault.h"

#define SOUND_BURST 0x19u
#define SOUND_TURN 0x3Au
#define SOUND_SPAWN_LIST 0xA7u
#define KIND_SHARD 0x8Bu
#define KIND_TURNED_ROW 0x88u
#define FREE_FIRST 0x30u
#define FREE_END 0x40u
#define SPRITE_SET_BOSS 6u
#define PACE_SLOW_BITS 0x78u            /* the bits of the pace byte this kind sets: it keeps its own pace when time slows */
#define STEER_POINTS_ROUND_PLAYER 8u    /* the points round the player come after the eight round a slot */
#define STEER_WAIT_BASE 0x10u
#define STEER_TURN 0x10u
#define STEER_NEAR 0x20u                /* within this of the angle to the point: it speeds up */
#define STEER_SPEED_STEP 0x0020u
#define STEER_SPEED_TOP 0x0410u
#define STEER_SPEED_BOTTOM 0x0050u
#define FIFTH_HIT 5u
#define SPAWN_INVULNERABLE 0x10u
#define SPAWN_ARG 2u
#define FRAME_BROKEN 0x0Du
#define HITBOX_DY_BREAK (-0x30)
#define STEPS_SOUND_FIRST 2u
#define STEPS_SOUND_SECOND 6u
#define TURN_WAIT 0x20u
#define SHARD_NONE 0xFFu
#define STATE_TURNED_WAIT 2u
#define STATE_TURNED_ROW 3u
#define FLIER_BOB_SIZE 0x0240u
#define FLIER_PHASE_STEP 0x0280u
#define FLIER_SPEED 0x0120
#define FLIER_STAGGER_FRAME_STEP 2u
#define FLIER_ROW_OFFSET 0x0Cu
#define FLIER_EDGE_LEFT ((uint16_t)0xFFF0u)
#define FLIER_EDGE_RIGHT 0x0110u
#define FLIER_FAR_LOW 0xC0u
#define FLIER_NEAR_LOW 0x40u
#define FLIER_VARIANT_PICK 0x07u
#define FLIER_VARIANT_RECORD 0x21u
#define FLIER_VARIANT_ATTR 0x8Du
#define LEAPER_STATE_LOAD 0u
#define LEAPER_STATE_FACE 1u
#define LEAPER_STATE_MOVE 2u
#define LEAPER_STATE_CHOOSE 3u
#define LEAPER_STATE_SPEED 4u
#define LEAPER_STATE_FALL 5u
#define LEAPER_ARG_FROM_RIGHT 1u
#define LEAPER_RIGHT_SPEED_X 0x0140
#define LEAPER_RIGHT_SPEED_Y 0x00A0
#define LEAPER_NEAR 0x60u
#define LEAPER_FAR 0x4Cu
#define LEAPER_LINE_SCREEN 0x0Au        /* its stage X must be $0A7C or more before it goes on */
#define LEAPER_LINE_LOW 0x7Cu
#define LEAPER_FALL_HEIGHT 6u
#define LEAPER_ACTION_HIT 2u
#define LEAPER_ACTION_BAND_SHIFT 4u
#define LEAPER_CHOICE_BY_CHANCE 0u
#define LEAPER_CHOICE_BY_FACING 1u
#define LEAPER_CHOICE_LAST 2u

/* The position of the object on the stage's map: its pixel plus the scroll, one 16-bit sum. (The original added the low bytes and then the
   screen bytes with the carry; the 16-bit sum of the whole pixel and the whole scroll has the same low byte and the same high byte, the
   carry going into the high byte, which wraps in 8 bits as the 16 do.) */
static uint16_t map_x(const Object *o)
{
    return (uint16_t)(object_px_x(o) + scroll_level_x(0));
}

/* The angle the flier bobs on: the whole part of its 8.8 phase (256 angles to the turn). */
static uint8_t flier_angle(Object *o)
{
    return (uint8_t)(object_flier_phase(o) >> 8);
}

/* A turn of one object's angle toward another point's: the place of the object `o` and the point, 16 bits each. */
static uint8_t angle_to_point(const Object *o, uint16_t x, uint16_t y)
{
    return angle_between(object_px_x(o), object_px_y(o), x, y);
}

/*
 * @routine 0A9C:01E SteerAroundSlotPoint0A9C
 * WHAT IT DOES: State 0 sets sprite set 6 and its pace bits. Later: waits for or finds its target, plays its list, faces the player,
 * every $10 to $1F frames picks one of eight points around the slot its start argument names (another eight round the player when it
 * is 0), moves at its angle and speed, turns the angle $10 toward the point, and speeds up by $20 to $0410 while within $10 of it or
 * slows by $20 (not below $50) when off.
 * WAITS: no.
 */
void stage6_kind_4b(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *owner;
    Stage6Point offset;
    unsigned point;
    uint16_t speed;
    uint8_t target, heading;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = SPRITE_SET_BOSS;
        o->pace |= PACE_SLOW_BITS;
        return;
    }
    stage6_wait_for_slot_then_find(slot);
    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_STEER));
    o->facing_left = object_left_of_player(slot);
    if (STEER_WAIT(o) == 0) {
        STEER_WAIT(o) = (uint8_t)((next_random(&g.random) & 0x0Fu) + STEER_WAIT_BASE);
        STEER_POINT(o) = next_random(&g.random) & 0x07u;
    }
    STEER_WAIT(o)--;
    object_set_velocity_from_angle(o, STEER_ANGLE(o), object_steer_speed(o));
    object_apply_velocity(slot);

    point = STEER_POINT(o);
    if (o->start_arg == 0)
        point += STEER_POINTS_ROUND_PLAYER;
    owner = &g.objects[o->start_arg];
    offset = stage6_steer_point(point);
    target = angle_to_point(o, (uint16_t)(object_px_x(owner) + offset.x_offset), (uint16_t)(object_px_y(owner) + offset.y_offset));
    heading = turn_angle_toward(STEER_ANGLE(o), target, STEER_TURN) & 0xF0u;
    STEER_ANGLE(o) = heading;

    speed = object_steer_speed(o);
    if ((uint8_t)((uint8_t)(heading - target) + STEER_TURN) < STEER_NEAR) {
        /* Near the point: up to $0410. The original tests the speed's high byte for 4 or more and its low byte for $10 or more, each on
           its own. The speed starts 0 (stream.c empties the slot, and this routine is the only writer of the place) and this routine
           changes it only by $20 steps up (or to $0410 when the test holds) and $20 steps down: it never holds a high byte over 4, and
           with a high byte of 4 its low byte is $00 (the one value under $10), $10 or $20: the one compare agrees with the two. */
        if (speed >= STEER_SPEED_TOP)
            object_set_steer_speed(o, STEER_SPEED_TOP);
        else
            object_set_steer_speed(o, (uint16_t)(speed + STEER_SPEED_STEP));
        return;
    }
    if (speed < STEER_SPEED_BOTTOM)
        return;
    object_set_steer_speed(o, (uint16_t)(speed - STEER_SPEED_STEP));
}

/*
 * @routine 0A9C:190 FlipPlayerBySide0A9C
 * WHAT IT DOES: State 0 loads the record. Later, sets the player's sprite flip by the side the player is on, as the start argument
 * turns it.
 * WAITS: no.
 */
void stage6_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    g.objects[0].sprite_flip = stage6_flip_by_side((object_left_of_player(slot) ^ o->start_arg) & 0x01u);
}

/*
 * @routine 0A9C:1BE LoadAndLockScroll0A9C
 * WHAT IT DOES: State 0 loads the record and sets the scroll's X limit to one screen past the screen the scroll starts on; later
 * states wait for the fifth hit and spawn what follows.
 * WAITS: no.
 */
void stage6_kind_23(unsigned slot)
{
    if (g.objects[slot].state != 0) {
        stage6_wait_for_fifth_hit(slot);
        return;
    }
    (void)object_load_record(slot);
    /* the limit's high byte alone, the start screen plus one (LoadAndLockScroll0A9C, stage06_calls_c.c:1182) */
    g.scroll_x_max = scroll_limit_with_screen(g.scroll_x_max, (uint8_t)(g.scroll_x_min_screen + 1u));
}

/*
 * @routine 0A9C:1CE WaitForFifthHit0A9C
 * WHAT IT DOES: In state 1, once the object has been hit 5 times or more and a slot from $30 is free, keeps the hit count and steps
 * the state on; other states play their list and spawn.
 * WAITS: no.
 */
void stage6_wait_for_fifth_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 1) {
        stage6_play_list_sound_then_spawn(slot);
        return;
    }
    if (o->hit_taken < FIFTH_HIT)
        return;
    SPAWN_HITS(o) = o->hit_taken;
    if (object_find_free(FREE_FIRST, FREE_END) < 0)
        return;
    stage6_step_state_on(slot);
}

/*
 * @routine 0A9C:1EC StartKindInYGuarded0A9C
 * WHAT IT DOES: Starts an object of kind `kind` in slot `piece` at the object's place, with its invulnerable timer $10 and start
 * argument 2, and steps the object's state on.
 * WAITS: no.
 */
void stage6_start_kind_in_y_guarded(unsigned slot, unsigned piece, uint8_t kind)
{
    object_start_at_place(kind, slot, piece);
    g.objects[piece].invuln_timer = SPAWN_INVULNERABLE;
    g.objects[piece].start_arg = SPAWN_ARG;
    stage6_step_state_on(slot);
}

/*
 * @routine 0A9C:1F9 StepStateOn0A9C
 * WHAT IT DOES: Steps the object's state on.
 * WAITS: no.
 */
void stage6_step_state_on(unsigned slot)
{
    g.objects[slot].state++;
}

/*
 * @routine 0A9C:1FD SpawnNextKind0A9C
 * WHAT IT DOES: With a free slot from $30, puts the object back to state 0 and starts kind $8B there when the hit count it kept is
 * $FF, or a kind chosen at random otherwise.
 * WAITS: no.
 */
void stage6_spawn_next_kind(unsigned slot)
{
    Object *o = &g.objects[slot];
    int piece = object_find_free(FREE_FIRST, FREE_END);

    if (piece < 0)
        return;
    o->state = 0;
    if (SPAWN_HITS(o) != SHARD_NONE) {
        stage6_start_random_kind(slot, (unsigned)piece);
        return;
    }
    stage6_start_kind_in_y_guarded(slot, (unsigned)piece, KIND_SHARD);
}

/*
 * @routine 0A9C:21D PlayListSoundThenSpawn0A9C
 * WHAT IT DOES: Plays the frame list, playing sound $A7 as steps 2 and 6 begin; when the list ends, spawns the next object.
 * WAITS: no.
 */
void stage6_play_list_sound_then_spawn(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage6_a_list(STAGE6_A_LIST_SPAWN_SOUND)) == FRAME_LIST_ENDED) {
        stage6_spawn_next_kind(slot);
        return;
    }
    if (o->anim_timer != 0)
        return;
    if (o->anim_step != STEPS_SOUND_FIRST && o->anim_step != STEPS_SOUND_SECOND)
        return;
    sound_play(SOUND_SPAWN_LIST);
}

/*
 * @routine 0A9C:23F StartRandomKind0A9C
 * WHAT IT DOES: Starts one of eight kinds, chosen at random, in slot `piece`.
 * WAITS: no.
 */
void stage6_start_random_kind(unsigned slot, unsigned piece)
{
    stage6_start_kind_in_y_guarded(slot, piece, stage6_random_kind(next_random(&g.random) & 0x07u));
}

/*
 * @routine 0A9C:26F BreakIntoArgKind0A9C
 * WHAT IT DOES: State 0 loads the record with hit box Y offset $D0; state 1 plays its list and, once hit 5 times or more with a
 * slot from $30 free, starts the kind its start argument names there (invulnerable timer $10), shows frame $0D, steps the state on,
 * starts a debris burst and plays sound $19.
 * WAITS: no.
 */
void stage6_kind_3a(unsigned slot)
{
    Object *o = &g.objects[slot];
    int piece;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->hitbox_dy = HITBOX_DY_BREAK;
        return;
    }
    if (o->state != 1)
        return;
    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_BREAK));
    if (o->hit_taken < FIFTH_HIT)
        return;
    piece = object_find_free(FREE_FIRST, FREE_END);
    if (piece < 0)
        return;
    object_start_at_place(o->start_arg, slot, (unsigned)piece);
    g.objects[piece].invuln_timer = SPAWN_INVULNERABLE;
    o->frame = FRAME_BROKEN;
    o->state++;
    start_debris_burst(slot, 1);
    sound_play(SOUND_BURST);
}

/*
 * @routine 0A9C:2BF TurnOnFifthHit0A9C
 * WHAT IT DOES: State 0 loads the record. State 1: with its start argument set and it and both neighbours facing left, starts a
 * kind $88 (slot from $30, invulnerable timer $10) and puts all three in state 3; else on its fifth hit turns round, waits $20
 * frames in state 2 with sound $3A, then goes back to state 1.
 * WAITS: no.
 */
void stage6_kind_3c(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->state == STATE_TURNED_WAIT) {
        if (--TURNER_WAIT(o) == 0)
            o->state--;
        return;
    }
    if (o->state != 1)
        return;
    if (o->start_arg != 0 && (o->facing_left & g.objects[slot + 1u].facing_left & g.objects[slot - 1u].facing_left) != 0) {
        int piece = object_find_free(FREE_FIRST, FREE_END);

        if (piece >= 0) {
            object_start_at_place(KIND_TURNED_ROW, slot, (unsigned)piece);
            g.objects[piece].invuln_timer = SPAWN_INVULNERABLE;
            g.objects[slot].state = STATE_TURNED_ROW;
            g.objects[slot + 1u].state = STATE_TURNED_ROW;
            g.objects[slot - 1u].state = STATE_TURNED_ROW;
            return;
        }
    }
    if (o->hit_taken != FIFTH_HIT)
        return;
    o->facing_left ^= 0x01u;
    TURNER_WAIT(o) = TURN_WAIT;
    o->state++;
    sound_play(SOUND_TURN);
}

/*
 * @routine 0A9C:45A RandomMinusOneToOne0A9C
 * WHAT IT DOES: Gives a random step of -1, 0 or 1.
 * WAITS: no.
 */
int stage6_random_minus_one_to_one(void)
{
    return (int)((next_random(&g.random) & 0x01u) + (g.wave_counter & 0x01u)) - 1;
}

/*
 * @routine 0A9C:467 SoundOnce0A9C
 * WHAT IT DOES: The first time only (while its sound mark is 0), marks it and plays sound $AB; after that does nothing.
 * WAITS: no.
 */
void stage6_sound_once(unsigned slot)
{
    if (SOUND_MADE(&g.objects[slot]) != 0)
        return;
    stage6_mark_and_sound_ab(slot);
}

/*
 * @routine 0A9C:522 RandomMinusTwoToTwo0A9C
 * WHAT IT DOES: Gives a random step of -2 to 2.
 * WAITS: no.
 */
int stage6_random_minus_two_to_two(void)
{
    return (int)((next_random(&g.random) & 0x03u) + (g.wave_counter & 0x01u)) - 2;
}

/*
 * @routine 0A9D:62E EnterFromScreenEdge0A9D
 * WHAT IT DOES: State 0 loads the record and puts the object $0C below the player at a screen edge: at X -$10 moving right at $0120
 * (facing left set) when the player is at X $C0 or more, or from $40 up facing left; else at X $0110 moving left at $0120, one time
 * in eight with its record byte $21, its variant 1 and sprite attribute $8D. Later states bob along.
 * WAITS: no.
 */
void stage6_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[0];
    uint8_t x;

    if (o->state != 0) {
        stage6_bob_along_cosine(slot);
        return;
    }
    (void)object_load_record(slot);
    object_set_px_y(o, (uint16_t)(object_px_y(player) + FLIER_ROW_OFFSET));
    x = object_px_x_in_screen(player);
    if (!(x < FLIER_NEAR_LOW || (x < FLIER_FAR_LOW && player->facing_left == 0))) {
        o->facing_left = 1;                             /* at the left edge, moving right */
        object_set_px_x(o, FLIER_EDGE_LEFT);
        o->vx = FLIER_SPEED;
        return;
    }
    object_set_px_x(o, FLIER_EDGE_RIGHT);               /* at the right edge, moving left */
    o->vx = -FLIER_SPEED;
    if ((object_player_distance_sum(slot) & FLIER_VARIANT_PICK) == 0) {
        o->touch_hit = FLIER_VARIANT_RECORD;
        FLIER_VARIANT(o) = 1;
        o->sprite_attr = FLIER_VARIANT_ATTR;
    }
}

/*
 * @routine 0A9D:69F BobAlongCosine0A9D
 * WHAT IT DOES: Plays its list (two frames on while rising), moves across by its X speed, and takes its Y speed from the cosine of
 * its angle at an amplitude of $0240, stepping the angle on by $0280 a frame.
 * WAITS: no.
 */
void stage6_bob_along_cosine(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage6_a_list(STAGE6_A_LIST_BOB)) == FRAME_CHANGED && o->vy < 0)
        o->frame = (uint8_t)(o->frame + FLIER_STAGGER_FRAME_STEP);
    object_apply_velocity_x(slot);
    o->vy = scale_by_cosine(flier_angle(o), FLIER_BOB_SIZE);
    object_apply_velocity_y(slot);
    object_set_flier_phase(o, (uint16_t)(object_flier_phase(o) + FLIER_PHASE_STEP));
}

/*
 * @routine 0A9D:716 FlipThenRunState0A9D
 * WHAT IT DOES: Sets the sprite flip by place, then runs the routine of the object's state (load; play and face until the player is
 * near; move until far and past; choose by distance; set the speed by facing; fall and land).
 * WAITS: no.
 */
void stage6_kind_29(unsigned slot)
{
    stage6_flip_below_row_50_at_right(slot);
    switch (g.objects[slot].state) {
    case LEAPER_STATE_LOAD: stage6_load_then_state_by_arg(slot); break;
    case LEAPER_STATE_FACE: stage6_play_face_until_near(slot); break;
    case LEAPER_STATE_MOVE: stage6_move_until_far_and_past(slot); break;
    case LEAPER_STATE_CHOOSE: stage6_face_player_then_choose(slot); break;
    case LEAPER_STATE_SPEED: stage6_set_speed_by_facing_and_step(slot); break;
    case LEAPER_STATE_FALL: stage6_fall_frame_then_land(slot); break;
    default: fault("stage6_kind_29", "state", (unsigned)g.objects[slot].state, 6); break;
    }
}

/*
 * @routine 0A9D:76D LoadThenStateByArg0A9D
 * WHAT IT DOES: Loads the record; with the start argument 1 faces left and goes to state 2 with speeds $0140 across and $00A0 down;
 * with any other nonzero start argument goes to state 5.
 * WAITS: no.
 */
void stage6_load_then_state_by_arg(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    if (o->start_arg == 0)
        return;
    if (o->start_arg != LEAPER_ARG_FROM_RIGHT) {
        o->state = LEAPER_STATE_FALL;
        return;
    }
    o->facing_left = 1;
    o->vx = LEAPER_RIGHT_SPEED_X;
    o->vy = LEAPER_RIGHT_SPEED_Y;
    o->state = LEAPER_STATE_MOVE;
}

/*
 * @routine 0A9D:79E PlayFaceUntilNear0A9D
 * WHAT IT DOES: Plays its list, faces the player, and goes to state 3 when the player is less than $60 away across.
 * WAITS: no.
 */
void stage6_play_face_until_near(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_FACE_UNTIL_NEAR));
    o->facing_left = object_left_of_player(slot);
    if (object_distance_x(slot).distance < LEAPER_NEAR)
        o->state = LEAPER_STATE_CHOOSE;
}

/*
 * @routine 0A9D:7C3 MoveUntilFarAndPast0A9D
 * WHAT IT DOES: Moves; when the player is $4C or more away across and the object's stage X has screen byte $0A or more and low byte
 * $7C or more, steps the state on.
 * WAITS: no.
 */
void stage6_move_until_far_and_past(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_apply_velocity(slot);
    if (object_distance_x(slot).distance >= LEAPER_FAR) {
        if (level_screen(map_x(o)) < LEAPER_LINE_SCREEN)
            return;
        if (level_in_screen(map_x(o)) < LEAPER_LINE_LOW)
            return;
    }
    o->state++;
}

/*
 * @routine 0A9D:7FE ChooseByPlayerDistance0A9D
 * WHAT IT DOES: Hit 1 to 4 times, sets its action 2; otherwise runs the choice made for the player's distance across, in bands of
 * 16 pixels.
 * WAITS: no.
 */
void stage6_choose_by_player_distance(unsigned slot)
{
    uint8_t hit = g.objects[slot].hit_taken;

    if (hit != 0 && hit < FIFTH_HIT) {
        stage6_pick_action_2(slot);
        return;
    }
    unsigned choice = stage6_action_by_distance(object_distance_x(slot).distance >> LEAPER_ACTION_BAND_SHIFT);

    switch (choice) {
    case LEAPER_CHOICE_BY_CHANCE: stage6_pick_action_by_chance(slot); break;
    case LEAPER_CHOICE_BY_FACING: stage6_pick_action_by_chance_and_facing(slot); break;
    case LEAPER_CHOICE_LAST: stage6_set_work_d4(slot); break;
    default: fault("stage6_choose_by_player_distance", "choice", choice, 3); break;      /* the table holds only these three */
    }
}

/*
 * @routine 0A9C:31D FillSevenWithThreeThenClear0A9C
 * WHAT IT DOES: Removes the object. (The original first stored 3 into seven bytes of memory from $7E1A on, which no code the game
 * reaches reads.)
 * WAITS: no.
 */
void stage6_kind_41(unsigned slot)
{
    object_clear(slot);
}
