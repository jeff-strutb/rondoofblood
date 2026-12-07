/*
 * stage7_knight.c: zStage 7's knight (kind $46, the record's stage07_more_c.c, stage07_calls_c.c and leaf_c.c, sector 0BFE) and its
 * weapon (kind $47, 0BFF): the knight lands, rises, advances on the player and backs off, dodges his attacks, attacks by four phases
 * (a held guard that slides back, a jump, a hop), and when beaten falls, frees its weapon and flies off.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage7_tables.h"
#include "object/stage7.h"
#include "player/player.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the frames of its guard, or of its flight once beaten */
    uint8_t way;                        /* the way it steps: 0 right, 1 left */
    uint8_t phase;                      /* its attacks counted: the low two bits pick the next */
    uint8_t count;                      /* the steps before it attacks */
    int16_t slide;                      /* its slide's speed, 8.8 */
    uint8_t flight;                     /* the angle it flies at once beaten */
} Knight;
OBJECT_OWN_FITS(Knight);

static Knight *knight(Object *o) { return OBJECT_OWN(Knight, o); }

#define KIND_WEAPON 0x47
#define KIND_FREED 0x9C
#define FIRST_COUNT 0x20
#define LAND_HEIGHT 0x0C
#define WAKE_DISTANCE 0x60
#define NEAR 0x54
#define FAR 0x6C
#define GUARD_NEAR 0x30
#define KNIGHT_HITBOX 2
#define SOUND_BEATEN 0x13
#define PLAYER_JUMPING_STATE 3
#define GUARD_FRAME 0x89
#define GUARD_FRAMES 0x28
#define HOP_RISE ((int16_t)0xFB00)
#define BEATEN_FLIGHT 0x40
#define FALLING_ATTRIBUTE 0x10
#define FLIGHT_FRAMES 0x70
#define FLIGHT_SPEED 0x0120
#define FLIGHT_TURN 2
#define FLIGHT_LOWEST 0xE0
#define FLIGHT_HIGHEST 0xA0

enum { STATE_START, STATE_LAND, STATE_RISE, STATE_ADVANCE, STATE_BACK_OFF, STATE_ATTACK, STATE_BEATEN };
enum { ATTACK_PICK, ATTACK_GUARD, ATTACK_HOLD, ATTACK_SLIDE_A, ATTACK_SLIDE_B, ATTACK_JUMP, ATTACK_AIR, ATTACK_RECOVER,
       ATTACK_HOP, ATTACK_HOP_LAND, ATTACK_RECOVER_AFTER_HOP };

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static bool land(unsigned slot)
{
    return (object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) != 0;
}

static bool land_front_column(unsigned slot)
{
    return (object_stop_on_landing(slot, LAND_HEIGHT, true, true) & PROBE_FLOOR) != 0;
}

/*
 * @routine 0BFE:4E2 StepWhileLanded0BFE
 * WHAT IT DOES: Plays its walking list, stepping its way on each new frame, and stays landed.
 */
static void step_while_landed(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage7_knight_list(STAGE7_KNIGHT_WALK)) == FRAME_CHANGED)
        object_set_vx_whole(o, (int8_t)(stage7_knight_step_speed(knight(o)->way) >> 8));   /* the reference stores the speed's high byte only (StepWhileLanded0BFE, WR8 vx_hi): the fraction stays, as the back slide's last speed leaves it */
    (void)land(slot);
    o->vx = 0;
}

/*
 * @routine 0BFE:50F DodgeOrCountToState5_0BFE
 * WHAT IT DOES: When the player jumps toward it (his state 3, his X speed's sign its facing) it hops at him; otherwise it counts
 * its steps down and at 0 attacks.
 */
static void dodge_or_count(Object *o)
{
    const Object *player = &g.objects[PLAYER_SLOT];

    if (player->state == PLAYER_JUMPING_STATE && (player->vx < 0) == (o->facing_left != 0)) {
        restart_animation(o);
        o->state = STATE_ATTACK;
        o->substate = ATTACK_HOP;
        return;
    }
    if (--knight(o)->count == 0) {
        restart_animation(o);
        o->state = STATE_ATTACK;
        o->substate = ATTACK_PICK;
    }
}

/*
 * @routine 0BFE:4C9 AdvanceUntilNear0BFE
 * @routine 0BFE:547 BackOffUntilFar0BFE
 * WHAT IT DOES: Steps toward the player until within $54 (then backs off), or away until $6C off (then advances); otherwise dodges
 * or counts.
 */
static void walk(unsigned slot, Object *o, bool toward)
{
    unsigned distance;

    step_while_landed(slot, o);
    knight(o)->way = toward ? o->facing_left : (uint8_t)(o->facing_left ^ 1u);
    distance = object_distance_x(slot).distance;
    if (toward && distance < NEAR) {
        o->state = STATE_BACK_OFF;
        return;
    }
    if (!toward && distance >= FAR) {
        o->state = STATE_ADVANCE;
        return;
    }
    dodge_or_count(o);
}

/*
 * @routine 0BFE:634 SlideAndSlow0BFE
 * @routine 0BFE:612 BackSlideListA0BFE
 * @routine 0BFE:66A BackSlideListB0BFE
 * WHAT IT DOES: Slides at its slide's speed, landed, the slide slowing each frame; plays its slide list and at its end backs off.
 */
static void back_slide(unsigned slot, Object *o, Stage7KnightList list)
{
    o->vx = knight(o)->slide;
    (void)land(slot);
    if (knight(o)->slide != 0)
        knight(o)->slide = (int16_t)(knight(o)->slide + stage7_knight_slide_slowing(o->facing_left));
    if (object_play_list(slot, stage7_knight_list(list)) == FRAME_LIST_ENDED) {
        o->state = STATE_BACK_OFF;
        o->substate = 0;
    }
}

/* The leap's pose: the guarding frame, on a substate, its X speed turned when it faces left. */
static void start_leap(unsigned slot, Object *o)
{
    o->frame = GUARD_FRAME;
    o->substate++;
    if (o->facing_left)
        object_negate_velocity_x(slot);
}

/*
 * @routine 0BFE:562 AttackBySubstate0BFE
 * @routine 0BFE:58A PickPhaseOfFour0BFE
 * @routine 0BFE:5A8 SetFrame89Wait28_0BFE
 * @routine 0BFE:5B6 HoldFrame89ThenLeapBack0BFE
 * @routine 0BFE:5FB SlideByFacing0BFE
 * @routine 0BFE:690 JumpAtPlayer0BFE
 * @routine 0BFE:6E4 FrameBySignLand0BFE
 * @routine 0BFE:6FF ListThenState3_0BFE
 * @routine 0BFE:724 HopAtPlayer0BFE
 * @routine 0BFE:760 LandFrontColumn0BFE
 * WHAT IT DOES: Attacks: picks the next of four phases (its substate and step count); guards for $28 frames sliding by its facing,
 * and if the player comes within $30 slides back (by bit 1 of its Y, one of two slides); jumps at him by his distance and lands;
 * hops at him by his distance and lands on its front column; then recovers and advances.
 */
static void attack(unsigned slot, Object *o)
{
    Stage7Launch jump;

    switch (o->substate) {
    case ATTACK_PICK:
        o->substate = stage7_knight_phase_substate(knight(o)->phase);
        knight(o)->count = stage7_knight_phase_count(knight(o)->phase);
        knight(o)->phase++;
        break;
    case ATTACK_GUARD:
        knight(o)->wait = GUARD_FRAMES;
        o->frame = GUARD_FRAME;
        o->substate++;
        break;
    case ATTACK_HOLD:
        o->frame = GUARD_FRAME;
        o->vx = stage7_knight_slide_speed(o->facing_left);
        (void)land(slot);
        o->vx = 0;
        if (--knight(o)->wait == 0) {
            o->state = STATE_ADVANCE;
            o->substate = 0;
            break;
        }
        if (object_distance_x(slot).distance >= GUARD_NEAR)
            break;
        knight(o)->slide = stage7_knight_slide_speed(o->facing_left);
        o->substate = (uint8_t)(((object_px_y_in_screen(o) >> 1) & 1u) + ATTACK_SLIDE_A);
        break;
    case ATTACK_SLIDE_A: back_slide(slot, o, STAGE7_KNIGHT_SLIDE_A); break;
    case ATTACK_SLIDE_B: back_slide(slot, o, STAGE7_KNIGHT_SLIDE_B); break;
    case ATTACK_JUMP:
        jump = stage7_knight_jump(object_distance_x(slot).distance);
        o->vx = jump.vx;
        o->vy = jump.vy;
        start_leap(slot, o);
        break;
    case ATTACK_AIR:
        o->frame = stage7_knight_air_frame(o->vy < 0);
        if (land_front_column(slot))
            o->substate++;
        break;
    case ATTACK_RECOVER:
    case ATTACK_RECOVER_AFTER_HOP:
        if (object_play_list(slot, stage7_knight_list(STAGE7_KNIGHT_RECOVER)) == FRAME_LIST_ENDED) {
            restart_animation(o);
            o->state = STATE_ADVANCE;
            o->substate = 0;
        }
        break;
    case ATTACK_HOP:
        o->vx = stage7_knight_hop_speed(object_distance_x(slot).distance);
        o->vy = HOP_RISE;               /* vy is 0: the walk's landing zeroed it */
        start_leap(slot, o);
        break;
    case ATTACK_HOP_LAND:
        if (land_front_column(slot))
            o->substate++;
        break;
    default:
        stage7_past_the_table("knight attack", o->substate, 11);   /* the table at $CD74 has 11 entries (substates 0 to 10) */
        break;
    }
}

/* Counts its flight down (going at 0) and flies at its angle; false when it went. */
static bool fly_on(unsigned slot, Object *o)
{
    if (--knight(o)->wait == 0) {
        object_clear(slot);
        return false;
    }
    object_set_velocity_from_angle(o, knight(o)->flight, FLIGHT_SPEED);
    object_apply_velocity(slot);
    return true;
}

/*
 * @routine 0BFE:76B WakeTurnBySubstate0BFE
 * @routine 0BFE:785 HitBoxOffWait40_0BFE
 * @routine 0BFE:791 LandListThenWakeNext0BFE
 * @routine 0BFE:7CD TurnDownTimed0BFE
 * @routine 0BFE:7FC TurnUpTimed0BFE
 * WHAT IT DOES: Beaten: it cannot be hit; it lands and plays its falling list, then frees its weapon (the next slot becomes kind
 * $9C afresh), flickers and flies off for $70 frames, weaving down and up.
 */
static void beaten(unsigned slot, Object *o)
{
    Object *weapon = &g.objects[stage7_slot(slot + 1u)];

    switch (o->substate) {
    case 0:
        o->hitbox_on = 0;
        knight(o)->flight = BEATEN_FLIGHT;
        o->substate++;
        break;
    case 1:
        (void)land(slot);
        if (object_play_list(slot, stage7_knight_list(STAGE7_KNIGHT_FALL)) != FRAME_LIST_ENDED)
            break;
        weapon->kind = KIND_FREED;
        weapon->state = 0;
        o->sprite_attr |= FALLING_ATTRIBUTE;
        knight(o)->wait = FLIGHT_FRAMES;
        o->substate++;
        break;
    case 2:
        if (!fly_on(slot, o))
            break;
        knight(o)->flight = (uint8_t)(knight(o)->flight - FLIGHT_TURN);
        if (knight(o)->flight == FLIGHT_LOWEST) {
            knight(o)->flight = BEATEN_FLIGHT;
            o->substate++;
        }
        break;
    case 3:
        if (!fly_on(slot, o))
            break;
        knight(o)->flight = (uint8_t)(knight(o)->flight + FLIGHT_TURN);
        if (knight(o)->flight == FLIGHT_HIGHEST) {
            knight(o)->flight = BEATEN_FLIGHT;
            o->substate--;
        }
        break;
    default:
        stage7_past_the_table("knight beaten", o->substate, 4);   /* the table at $CF7D has 4 entries (substates 0 to 3) */
        break;
    }
}

/*
 * @routine 0BFE:422 FaceHitThenByState0BFE
 * @routine 0BFE:44B FacePlayerInStates0BFE
 * @routine 0BFE:464 State6SoundWhenHit0BFE
 * @routine 0BFE:486 StartKind47Next0BFE
 * @routine 0BFE:49A LandThenNearPlayer0BFE
 * @routine 0BFE:4AA ListThenBoxOn0BFE
 * WHAT IT DOES: Kind $46. Faces the player in the states its table marks; once beaten (hit status bit 7) sounds
 * and is beaten; then by state: 0 its record and its weapon in the next slot, 1 lands and waits for the player within $60, 2 rises
 * and can be hit, 3 advances, 4 backs off, 5 attacks, 6 beaten.
 */
void stage7_kind_46(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned next = stage7_slot(slot + 1u);

    if (stage7_knight_faces_player(o->state))
        o->facing_left = object_left_of_player(slot);
    if ((o->hit_status & 0x80u) && o->state < STATE_BEATEN) {
        sound_play(SOUND_BEATEN);
        restart_animation(o);
        o->state = STATE_BEATEN;
        o->substate = 0;
    }
    switch (o->state) {
    case STATE_START:
        (void)object_load_record(slot);
        object_clear(next);
        object_start_at_place(KIND_WEAPON, slot, next);
        knight(o)->count = FIRST_COUNT;
        break;
    case STATE_LAND:
        (void)land(slot);
        if (object_distance_x(slot).distance < WAKE_DISTANCE)
            o->state++;
        break;
    case STATE_RISE:
        if (object_play_list(slot, stage7_knight_list(STAGE7_KNIGHT_RISE)) == FRAME_LIST_ENDED) {
            o->hitbox_on = KNIGHT_HITBOX;
            o->state++;
        }
        break;
    case STATE_ADVANCE: walk(slot, o, true); break;
    case STATE_BACK_OFF: walk(slot, o, false); break;
    case STATE_ATTACK: attack(slot, o); break;
    case STATE_BEATEN: beaten(slot, o); break;
    default: stage7_past_the_table("stage7_kind_46", o->state, 7); break;   /* the table at $CC3D has 7 entries (states 0 to 6) */
    }
}

/* ---- kind $47: the knight's weapon ---- */

#define WEAPON_FRAME_A 0x86             /* the knight's frames the weapon has a hit box in, by row */
#define WEAPON_FRAME_B 0x8A
#define WEAPON_FRAME_C 0x8B

/*
 * @routine 0BFF:02B FollowPrevBoxByFrame0BFF
 * WHAT IT DOES: Kind $47. In state 0 loads the record; then takes the place and facing of the knight in the slot before it, with
 * the hit box of the knight's frame ($86, $8A or $8B), or none in any other frame.
 */
void stage7_kind_47(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned knight = stage7_slot(slot - 1u);
    Stage7Box box;
    unsigned row;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    object_copy_place(knight, slot);
    o->facing_left = g.objects[knight].facing_left;
    switch (g.objects[knight].frame) {
    case WEAPON_FRAME_A: row = 0; break;
    case WEAPON_FRAME_B: row = 1; break;
    case WEAPON_FRAME_C: row = 2; break;
    default:                            /* the reference's compare chain ends here: any other frame sets no hit box (stage07_calls_c.c:3431-3439) */
        o->hitbox_half_w = 0;
        o->hitbox_half_h = 0;
        return;
    }
    box = stage7_knight_weapon_box(row);
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}
