/*
 * stage6_a5.c: zStage 6's kinds of sector 0AA0 that the record's stage06_calls_c.c holds: the boss's waits, landing and wipe, the
 * hop of kind $38, the follower of kind $37, the hand's follow and bounce, and the chaser kind $3B. Kinds $37, $38 and $3B, and the
 * wipe of the pattern store's blocks that ends the boss.
 *
 * The kinds' own bytes are named in object/stage6.h.
 */
#include "audio/audio.h"
#include "data/stage6_a_tables.h"
#include "math/math.h"
#include "object/contact.h"
#include "object/object.h"
#include "object/stage5_level.h"
#include "object/stage6.h"
#include "system/fault.h"
#include "video/video.h"

#define KIND_BOSS 0x36u
#define KIND_HAND 0x39u
#define SLOT_ATTACK_FIRST 0x50u
#define SLOT_ATTACK_END 0x54u
#define SLOT_DOOR_WATCHER 0x20u
#define PROBE_HEIGHT_BOSS 0x0Fu
#define PROBE_HEIGHT_BOUNCE 0x00u
#define SOUND_LAND 0x4Au
#define STOP_SCREEN 0x03u               /* it stops across at its stage X $03D0 */
#define STOP_LOW 0xD0u
#define ROUND_RECORD_BYTE 0x02u
#define WIPE_WAIT 0x50u
#define WIPE_STEP_MASK 0x3Fu
#define WIPE_BLOCKS 10u
#define WIPE_WORDS 0x40u
#define WIPE_BITS 16u
#define DOOR_WATCHER_HIT 0xFFu
#define STATE_ARMED 5u
#define STATE_TURN 3u
#define STATE_HIT_TWICE 4u
#define STATE_HAND_HELD 8u
#define STATE_HAND_FREE 2u
#define MIN_INVULNERABLE 3u
#define HAND_LIFE 0xA0u
#define HAND_FRAME_FIRST 0xADu
#define HAND_FRAME_END 0xCDu
#define BOX_HAND_WIDTH 0x11u
#define BOX_HAND_HEIGHT 0x1Du
#define KIND_HOLDER 0x36u
#define FRAME_BOUNCE 0xD6u
#define BOUNCES_LAST 6u
#define HOP_LIFT (-0x3000)              /* 8.8: the Y speed that lifts kind $38 $30 pixels at its start */
#define HOP_SPEED_Y (-0x0400)           /* 8.8 */
#define HOP_BAND_SHIFT 5u
#define CHASE_SPEED_FIRST 0x0180u
#define CHASE_SPEED_STEP 4u
#define CHASE_SPEED_TOP 0x0180u
#define CHASE_BACK_FRAMES 0x14u
#define CHASE_TURN 1u
#define TILE_WORDS_PER_TILE TILE_WORDS

/* The position of the object on the stage's map: its pixel plus the scroll, one 16-bit sum. (The original added the low bytes and then the
   screen bytes with the carry; the 16-bit sum of the whole pixel and the whole scroll has the same low byte and the same high byte, the
   carry going into the high byte, which wraps in 8 bits as the 16 do.) */
static uint16_t map_x(const Object *o)
{
    return (uint16_t)(object_px_x(o) + scroll_level_x(0));
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* The angle from the object to the player (slot 0). */
static uint8_t angle_to_player(const Object *o)
{
    const Object *player = &g.objects[0];

    return angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
}

/*
 * @routine 0AA0:022 WaitFallLand0AA0
 * WHAT IT DOES: Counts its wait down; then plays its list, stops across once its stage X has screen 3 or more and low byte $D0 or
 * more, falls with height $0F, and on landing plays sound $4A, sets its record byte to 2, restarts the animation and steps the
 * substate on.
 * WAITS: no.
 */
void stage6_wait_fall_land(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (BOSS_WAIT(o) != 0) {
        BOSS_WAIT(o)--;
        return;
    }
    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_WAIT_FALL));
    if (level_screen(map_x(o)) >= STOP_SCREEN && level_in_screen(map_x(o)) >= STOP_LOW)
        o->vx = 0;
    if ((object_stop_on_landing(slot, PROBE_HEIGHT_BOSS, true, false) & PROBE_FLOOR) == 0)
        return;
    sound_play(SOUND_LAND);
    o->touch_hit = ROUND_RECORD_BYTE;
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 0AA0:085 PlayListThenNextRound0AA0
 * WHAT IT DOES: Plays its list; when it ends, goes on to the next round.
 * WAITS: no.
 */
void stage6_play_list_then_next_round(unsigned slot)
{
    if (object_play_list(slot, stage6_a_list(STAGE6_A_LIST_NEXT_ROUND)) == FRAME_LIST_ENDED)
        stage6_next_round_to_state_4(slot);
}

/*
 * @routine 0AA0:0BB QuarterWorkEThenState5_0AA0
 * WHAT IT DOES: Plays its list; when it ends, quarters its round wait, restarts the animation in state 5 and gives it an invulnerable
 * timer of at least 3.
 * WAITS: no.
 */
void stage6_quarter_work_e_then_state_5(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage6_a_list(STAGE6_A_LIST_QUARTER)) != FRAME_LIST_ENDED)
        return;
    BOSS_ROUND_WAIT(o) = (uint8_t)(BOSS_ROUND_WAIT(o) >> 2);
    restart_animation(o);
    o->state = STATE_ARMED;
    if (o->invuln_timer < MIN_INVULNERABLE)
        o->invuln_timer = MIN_INVULNERABLE;
}

/*
 * @routine 0AA0:0ED LandThenWipe0AA0
 * WHAT IT DOES: Falls with height $0F; in substate 0 plays its list and when it ends sets its wait to $50 and steps the substate on;
 * later substates wipe the blocks of tiles a step a frame.
 * WAITS: no.
 */
void stage6_land_then_wipe(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_stop_on_landing(slot, PROBE_HEIGHT_BOSS, true, false);
    if (o->substate != 0) {
        stage6_wipe_step_then_open_doors(slot);
        return;
    }
    if (object_play_list(slot, stage6_a_list(STAGE6_A_LIST_LAND_WIPE)) != FRAME_LIST_ENDED)
        return;
    BOSS_WAIT(o) = WIPE_WAIT;
    o->substate++;
}

/*
 * @routine 0AA0:126 WipeStepThenOpenDoors0AA0
 * WHAT IT DOES: Wipes the blocks of tiles by its wipe step (the low six bits) and steps it on; when its wait runs out, removes the
 * object, sets slot $20's hits taken to $FF and lets the doors open.
 * WAITS: no.
 */
void stage6_wipe_step_then_open_doors(unsigned slot)
{
    Object *o = &g.objects[slot];

    stage6_wipe_vram_blocks((uint8_t)(BOSS_WIPE_STEP(o) & WIPE_STEP_MASK));
    BOSS_WIPE_STEP(o)++;
    if (--BOSS_WAIT(o) != 0)
        return;
    object_clear(slot);
    g.objects[SLOT_DOOR_WATCHER].hit_taken = DOOR_WATCHER_HIT;
    g.stage_door_held = 0;
}

/*
 * @routine 0AA0:142 HopTowardPlayer0AA0
 * WHAT IT DOES: State 0 loads the record, moves by the X speed of its facing and $D0 up, then takes an X speed toward the player
 * that grows with the distance and a Y speed high byte of $FC; later states fly.
 * WAITS: no.
 */
void stage6_kind_38(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        stage6_kind_38_fly_list_with_gravity(slot);
        return;
    }
    (void)object_load_record(slot);
    o->vx = stage6_hop_first_speed(o->facing_left);     /* a fresh slot: the fractions are 0 (the X speed is replaced below) */
    o->vy = HOP_LIFT;
    object_apply_velocity(slot);
    o->vx = stage6_hop_speed(object_distance_x(slot).distance >> HOP_BAND_SHIFT);
    o->vy = HOP_SPEED_Y;                            /* the whole part just written with fraction 0 */
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 0AA0:191 FlyListWithGravity0AA0
 * WHAT IT DOES: Plays its list and moves with gravity.
 * WAITS: no.
 */
void stage6_kind_38_fly_list_with_gravity(unsigned slot)
{
    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_HOP_FLY));
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 0AA0:1BB FollowKind36HitBox0AA0
 * WHAT IT DOES: State 0 loads the record. Later, while the slot before holds kind $36, copies its record bytes, hit box switch,
 * facing and place, and takes the hit box of its frame $AD to $CC (none from $CD); otherwise removes itself.
 * WAITS: no.
 */
void stage6_kind_37(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *holder = &g.objects[slot - 1u];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (holder->kind != KIND_HOLDER) {
        object_clear(slot);
        return;
    }
    o->touch_hit = holder->touch_hit;
    o->touch_value = holder->touch_value;
    o->hitbox_on = holder->hitbox_on;
    o->facing_left = holder->facing_left;
    object_copy_place(slot - 1u, slot);
    if (holder->frame >= HAND_FRAME_END) {
        o->hitbox_half_w = 0;
        o->hitbox_half_h = 0;
        return;
    }
    {
        Stage6HitBox box = stage6_follow_box(holder->frame);

        o->hitbox_dx = box.x_offset;
        o->hitbox_dy = box.y_offset;
        o->hitbox_half_w = box.half_width;
        o->hitbox_half_h = box.half_height;
    }
}

/*
 * @routine 0AA0:2B4 FollowTwoBackOrHandOff0AA0
 * WHAT IT DOES: When the slot two before is in state 8, starts a kind $39 (slot from $50) in state 2 with a life of $A0 and the
 * object's facing, and removes the object; otherwise, for that slot's frames $AD to $CC, takes its place and facing, moves by the
 * frame's offset (X reversed facing left) and lets the player touch it.
 * WAITS: no.
 */
void stage6_follow_two_back_or_hand_off(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *holder = &g.objects[slot - 2u];
    int16_t offset_x;
    int to;

    if (holder->state == STATE_HAND_HELD) {
        to = object_find_free(SLOT_ATTACK_FIRST, SLOT_ATTACK_END);
        if (to < 0)
            return;
        object_start_at_place(KIND_HAND, slot, (unsigned)to);
        HAND_TIME(&g.objects[to]) = HAND_LIFE;
        g.objects[to].facing_left = o->facing_left;
        g.objects[to].state = STATE_HAND_FREE;
        object_clear(slot);
        return;
    }
    if (holder->frame >= HAND_FRAME_END)
        return;
    offset_x = stage6_hand_offset_x(holder->frame);
    o->facing_left = holder->facing_left;
    /* only these writes touch this follower's speeds (the hand it hands off to is a fresh slot): the fractions are 0. The turned speed is the
       whole speed negated, which is what the byte's two's complement was. */
    o->vx = o->facing_left != 0 ? (int16_t)(0u - (uint16_t)offset_x) : offset_x;
    o->vy = stage6_hand_offset_y(holder->frame);
    object_copy_place(slot - 2u, slot);
    object_apply_velocity(slot);
    (void)object_contact_with_player(slot, BOX_HAND_WIDTH, BOX_HAND_HEIGHT);
}

/*
 * @routine 0AA0:357 BounceToRest0AA0
 * WHAT IT DOES: Shows frame $D6 and counts its time down (on zero steps the state on); falls with height 0 and on each landing
 * bounces with the Y speed of its bounce, counting it on up to 6.
 * WAITS: no.
 */
void stage6_bounce_to_rest(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->frame = FRAME_BOUNCE;
    if (--HAND_TIME(o) == 0) {
        o->state++;
        return;
    }
    if ((object_stop_on_landing(slot, PROBE_HEIGHT_BOUNCE, true, false) & PROBE_FLOOR) == 0)
        return;
    o->vy = stage6_bounce_rest_speed(HAND_BOUNCE(o));
    if (HAND_BOUNCE(o) != BOUNCES_LAST)
        HAND_BOUNCE(o)++;
}

/* The mask and the phase of a wipe step. */
typedef struct WipeMask {
    unsigned phase;                     /* which of every four words it clears a bit of */
    uint16_t mask;                      /* every bit but the one it clears */
} WipeMask;

/*
 * @routine 0AA0:3A3 WipeMaskForStep0AA0
 * WHAT IT DOES: Splits a wipe step into the word of four (from its top four bits) and a mask with every bit set but the one its
 * low four bits name.
 * WAITS: no.
 */
static WipeMask wipe_mask_for_step(uint8_t step)
{
    WipeMask wipe;

    wipe.phase = (unsigned)(step >> 4);
    wipe.mask = (uint16_t)~(1u << (step & 0x0Fu));
    return wipe;
}

/*
 * @routine 0AA0:3F3 MaskVramWords0AA0
 * WHAT IT DOES: ANDs the mask into every fourth of the $40 words of tiles from `block`, the ones whose number's low two bits equal
 * the phase.
 * WAITS: no.
 */
static void mask_vram_words(TileWord block, WipeMask wipe)
{
    unsigned word;

    for (word = 0; word < WIPE_WORDS; word++) {
        unsigned at = block.word + word;
        unsigned tile = block.tile + at / TILE_WORDS_PER_TILE;
        unsigned index = at % TILE_WORDS_PER_TILE;
        uint16_t value;

        if ((word & 0x03u) != wipe.phase)
            continue;
        value = (uint16_t)(tile_word(tile, index) & wipe.mask);
        tile_words_put(tile, index, &value, 1);
    }
}

/*
 * @routine 0AA0:3CE WipeVramBlock0AA0
 * WHAT IT DOES: Takes block `block` of tiles and wipes its $40 words with the mask.
 * WAITS: no.
 */
static void wipe_vram_block(unsigned block, WipeMask wipe)
{
    mask_vram_words(stage6_wipe_block(block), wipe);
}

/*
 * @routine 0AA0:394 WipeVramBlocks0AA0
 * WHAT IT DOES: Clears one bit, in one of every four words, of each of ten blocks of $40 words of tiles, as the step chooses.
 * WAITS: no.
 */
void stage6_wipe_vram_blocks(uint8_t step)
{
    WipeMask wipe = wipe_mask_for_step(step);
    unsigned block;

    for (block = 0; block < WIPE_BLOCKS; block++)
        wipe_vram_block(block, wipe);
}

/*
 * @routine 0AA0:4BD HitCheckThenRunState0AA0
 * WHAT IT DOES: Goes to state 4 when hit twice or more, then runs the routine of the object's state (load; on at its column; play
 * and arm; turn toward the player and speed up; back away).
 * WAITS: no.
 */
void stage6_kind_3b(unsigned slot)
{
    stage6_state_4_when_hit_twice(slot);
    switch (g.objects[slot].state) {
    case 0: (void)object_load_record(slot); break;
    case 1: stage6_state_on_at_column(slot); break;
    case 2: stage6_play_list_then_arm(slot); break;
    case 3: stage6_turn_toward_player_speed_up(slot); break;
    case 4: stage6_back_away_from_player(slot); break;
    default: fault("stage6_kind_3b", "state", (unsigned)g.objects[slot].state, 5); break;
    }
}

/*
 * @routine 0AA0:506 PlayListThenArm0AA0
 * WHAT IT DOES: Plays its list; when it ends, turns the hit box on, restarts the animation and steps the state on.
 * WAITS: no.
 */
void stage6_play_list_then_arm(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage6_a_list(STAGE6_A_LIST_ARM)) != FRAME_LIST_ENDED)
        return;
    o->hitbox_on = 0x02u;
    restart_animation(o);
    o->state++;
}

/*
 * @routine 0AA0:52D TurnTowardPlayerSpeedUp0AA0
 * WHAT IT DOES: Plays its list, faces the player, turns its angle one step toward the player, speeds up by 4 a frame to $0180 and
 * moves.
 * WAITS: no.
 */
void stage6_turn_toward_player_speed_up(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    (void)object_play_list(slot, stage6_a_list(STAGE6_A_LIST_TURN_CHASE));
    o->facing_left = object_left_of_player(slot);
    CHASE_ANGLE(o) = turn_angle_toward(CHASE_ANGLE(o), angle_to_player(o), CHASE_TURN);
    speed = object_chase_speed(o);
    /* The original tests the speed's high byte for under 1 or its low byte for under $80, each on its own. The speed is 0 whenever this
       state is entered (the stream empties the slot; state 4 leaves it 0 as it goes to state 3) and grows here by 4: it reaches $0180
       exactly and stops, so it never holds a value over $0180 and the one compare against $0180 agrees with the two. */
    if (speed < CHASE_SPEED_TOP) {
        speed = (uint16_t)(speed + CHASE_SPEED_STEP);
        object_set_chase_speed(o, speed);
    }
    object_set_velocity_from_angle(o, CHASE_ANGLE(o), speed);
    object_apply_velocity(slot);
}

/*
 * @routine 0AA0:592 BackAwayFromPlayer0AA0
 * WHAT IT DOES: Substate 0 aims away from the player at a speed of $0180 for $14 frames and steps the substate on; later moves that
 * way and, when the count runs out, goes to state 3 with the speed 0.
 * WAITS: no.
 */
void stage6_back_away_from_player(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->substate == 0) {
        CHASE_ANGLE(o) = (uint8_t)(angle_to_player(o) + 0x80u);
        object_set_chase_speed(o, CHASE_SPEED_FIRST);
        CHASE_FRAMES(o) = CHASE_BACK_FRAMES;
        o->substate++;
        return;
    }
    object_set_velocity_from_angle(o, CHASE_ANGLE(o), object_chase_speed(o));
    object_apply_velocity(slot);
    if (--CHASE_FRAMES(o) != 0)
        return;
    o->state = STATE_TURN;
    object_set_chase_speed(o, 0);
}
