/*
 * stage10_g3.c: stage 10's object kinds $38 to $40 (the objects' overlay at sector 1019, the table at $AB77), written from the reference C
 * (src/rondo: calls_b38.c, check_jump_b.c, calls_b11.c, calls_b23.c, checked_jump_b.c, stage0a_objects_c.c, calls_b10.c, calls_b5.c,
 * calls_b16.c, calls_b30.c, hit_checks_b.c). The kinds the stage puts in the same table with bit 7 set go to the same code: $B7, $BA,
 * $BB, $BE, $BF and $C0 are the entries $37, $3A, $3B, $3E, $3F and $40.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage10_g3_tables.h"
#include "math/math.h"
#include "object/stage10_g3.h"
#include "player/player.h"
#include "system/channels.h"

#define HIT_DEAD 0x80u                  /* hit_status bit 7 */

/* A state or substate the routine has no handler for stops the run with a message. */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u has no handler (the table has entries up to %u)\n", routine, what, value, limit);
    exit(1);
}

/*
 * @routine 101F:6F7 RearmWhenAllStarted101F
 * WHAT IT DOES: Kind $38. In state 0 its record and a wait of 192 frames. After that, whenever its wait is 0, it starts a kind $B7 object
 * at its place in the first empty of the next three slots; when one started the wait is 192 again. A wait left counts down a frame.
 * WAITS: no.
 */
#define REARM_WAIT 0xC0
#define REARM_KIND 0xB7
#define REARM_SLOTS 3u

/* Kind $38's own state: the wait (the original's column $34B8). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;
} Stage10RearmOwn;
OBJECT_OWN_FITS(Stage10RearmOwn);

/*
 * @routine 101F:721 StartInNextThree101F
 * WHAT IT DOES: Starts a kind $B7 object at the object's place in the first empty of the three slots after it, emptied; true when one
 * started.
 * WAITS: no.
 */
static bool start_in_next_three(unsigned slot)
{
    int to = object_find_free(slot + 1u, slot + 1u + REARM_SLOTS);

    if (to < 0)
        return false;
    object_start_at_place(REARM_KIND, slot, (unsigned)to);
    return true;
}

void stage10_kind_38(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10RearmOwn *own = OBJECT_OWN(Stage10RearmOwn, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        own->wait = REARM_WAIT;
        return;
    }
    if (own->wait == 0) {
        if (start_in_next_three(slot)) {
            own->wait = REARM_WAIT;
            return;
        }
    }
    if (own->wait != 0)
        own->wait--;
}

/* Kind $39's own state (and kind $BA's below the same column): the frames left of its last state (the original's column $34B8). */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;
} Stage10FramesOwn;
OBJECT_OWN_FITS(Stage10FramesOwn);

#define SHOT_HIT_FRAME 0xAA             /* the frame it shows when hit */
#define SHOT_HIT_FRAMES 0x40
#define SHOT_HIT_LAST_STATE 3
#define SHOT_NEAR_X 0x70
#define SHOT_NEAR_Y 0x30
#define SHOT_FRAME 0xAB                 /* the frame of its list at which it shoots */
#define SHOT_SOUND 0x27
#define SHOT_KIND 0xBA
#define SPILL_ATTR 0x10
#define SPILL_EVERY 0x0F                /* a piece when the wave counter's low four bits are 0 */
#define SPILL_KIND 0x9C
#define SPILL_SLOTS_FIRST 0x30u         /* FindFreeSlotFrom30: slots $30 to $3F */
#define SPILL_SLOTS_END 0x40u

/*
 * @routine 101D:2A2 HoldWhenHitBit7_101D
 * WHAT IT DOES: In states under 3, once it is dead (bit 7 of its hit status): $40 frames in its count, frame $AA, state 3 and its hit box
 * off.
 * WAITS: no.
 */
static void hold_when_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & HIT_DEAD) == 0 || o->state >= SHOT_HIT_LAST_STATE)
        return;
    OBJECT_OWN(Stage10FramesOwn, o)->frames = SHOT_HIT_FRAMES;
    o->frame = SHOT_HIT_FRAME;
    o->state = SHOT_HIT_LAST_STATE;
    o->hitbox_on = 0;
}

/*
 * @routine 101D:2C3 LoadThenFaceByArg101D
 * WHAT IT DOES: Loads the record; the start argument is the facing.
 * WAITS: no.
 */
static void shot_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    o->facing_left = o->start_arg;
}

/*
 * @routine 101D:2CD StateOnWhenClose101D
 * WHAT IT DOES: Counts the state on once the player is under $70 pixels away along X and under $30 along Y.
 * WAITS: no.
 */
static void shot_wait_near(unsigned slot)
{
    if (object_distance_x(slot).distance >= SHOT_NEAR_X)
        return;
    if (object_distance_y(slot).distance >= SHOT_NEAR_Y)
        return;
    g.objects[slot].state++;
}

/*
 * @routine 101D:2DF ShootAtFrameAB_101D
 * WHAT IT DOES: Plays its list; when the list changes its frame to $AB, sound $27 and a kind $BA object, emptied, at its place in the next
 * slot, facing as it does.
 * WAITS: no.
 */
static void shot_fire(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned next = slot + 1u;

    if (object_play_list(slot, stage10_g3_shoot_list()) != FRAME_CHANGED)
        return;
    if (o->frame != SHOT_FRAME)
        return;
    sound_play(SHOT_SOUND);
    object_clear(next);
    object_start_at_place(SHOT_KIND, slot, next);
    g.objects[next].facing_left = o->facing_left;
}

/*
 * @routine 101D:37B SpillThenClear101D
 * WHAT IT DOES: Its attribute $10. Counts its frames down and when they run out it goes. On each 16th wave count it starts a kind $9C
 * piece at its place in a free slot from $30, with X speed (random low four bits) less 8 and Y speed (random low four bits) less $10
 * pixels a frame, moved once by it.
 * WAITS: no.
 */
static void shot_spill(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10FramesOwn *own = OBJECT_OWN(Stage10FramesOwn, o);
    int to;
    Object *piece;

    o->sprite_attr = SPILL_ATTR;
    if (--own->frames == 0) {
        object_clear(slot);
        return;
    }
    if ((g.wave_counter & SPILL_EVERY) != 0)
        return;
    to = object_find_free(SPILL_SLOTS_FIRST, SPILL_SLOTS_END);
    if (to < 0)
        return;
    object_start_at_place(SPILL_KIND, slot, (unsigned)to);
    piece = &g.objects[to];
    piece->vx = (int16_t)(((int)(next_random(&g.random) & 0x0Fu) - 0x08) * 256);     /* object_find_free emptied the slot: fractions 0 */
    piece->vy = (int16_t)(((int)(next_random(&g.random) & 0x0Fu) - 0x10) * 256);
    object_apply_velocity((unsigned)to);
}

/*
 * @routine 101D:285 CheckThenJump101D285
 * WHAT IT DOES: Kind $39. The check at $C2A2 (once dead, held in state 3), then the handler of its state: 0 its record and facing, 1 waits
 * for the player to come near, 2 plays its list and shoots at frame $AB, 3 spills pieces until its count runs out.
 * WAITS: no.
 */
void stage10_kind_39(unsigned slot)
{
    hold_when_hit(slot);
    switch (g.objects[slot].state) {
    case 0: shot_start(slot); break;
    case 1: shot_wait_near(slot); break;
    case 2: shot_fire(slot); break;
    case 3: shot_spill(slot); break;
    default:
        /* CheckThenJump101D285's table at $C29A on the disc: four words (states 0 to 3), then $A0BD, which is not a handler of this kind */
        stop_unhandled("stage10_kind_39", "state", g.objects[slot].state, 3);
    }
}

#define FIRE_VY (-0x0A00)               /* its move's Y: -10 pixels */
#define FIRE_FRAMES 2

/*
 * @routine 101D:3B4 FireWhenFacingPlayer101D
 * WHAT IT DOES: Kind $3A (and $BA, which kind $39 starts). In state 0, unless the player is on the side it faces it goes; else its record,
 * moved once by X $81 (facing right) or $7F (facing left) pixels and Y -10, and two frames to live. In any other state it counts its
 * frames and goes at 0.
 * WAITS: no.
 */
void stage10_kind_3a(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10FramesOwn *own = OBJECT_OWN(Stage10FramesOwn, o);

    if (o->state != 0) {
        if (--own->frames != 0)
            return;
        object_clear(slot);
        return;
    }
    if (object_left_of_player(slot) != o->facing_left) {
        object_clear(slot);
        return;
    }
    (void)object_load_record(slot);
    o->vx = stage10_g3_fire_speed(o->facing_left);        /* state 0, started in an emptied slot: both speeds 0 */
    o->vy = FIRE_VY;
    object_apply_velocity(slot);
    own->frames = FIRE_FRAMES;
}

#define MARKER_KIND 0xBB
#define MARKER_BEHIND 2u                /* the slots below the gate it lies in */
#define MARKER_LEFT 0x50                /* pixels to the left of the gate */
#define GATE_FRAME 0x12
#define GATE_SHIFTS_DONE 3
#define GATE_DROPPED_SCREEN 2           /* its Y's screen from which it has fallen */

/* Kind $3C's own state: the shifts the row's blocks have made (the original's column $3510, which kind $3B's blocks count). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_d;
    uint8_t shifts;
} Stage10GateOwn;
OBJECT_OWN_FITS(Stage10GateOwn);

/*
 * @routine 101E:7F5 GateStates101E
 * @routine 101F:027 GateLaterStates101F
 * @routine 101F:007 StartMarkerLeft101F
 * WHAT IT DOES: Kind $3C, the gate. State 0: its record and frame $12; unless the slot two below is already a kind $BB, that slot is
 * emptied and made one at the gate's place $50 pixels to the left (StartMarkerLeft101F). State 1: once its shifts are 3, the next state.
 * State 2: falls by gravity, and once its Y is on screen 2 or more, the next state. Other states: nothing (GateLaterStates101F).
 * WAITS: no.
 */
void stage10_kind_3c(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10GateOwn *own = OBJECT_OWN(Stage10GateOwn, o);
    unsigned marker = slot - MARKER_BEHIND;
    Object *m;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = GATE_FRAME;
        if (g.objects[marker].kind == MARKER_KIND)
            return;
        object_clear(marker);
        object_start_at_place(MARKER_KIND, slot, marker);
        m = &g.objects[marker];
        object_set_px_x(m, (uint16_t)(object_px_x(m) - MARKER_LEFT));
        return;
    }
    if (o->state == 1) {
        if (own->shifts != GATE_SHIFTS_DONE)
            return;
        o->state++;
        return;
    }
    if (o->state != 2)
        return;
    object_apply_gravity(slot);
    object_apply_velocity_y(slot);
    if (object_y_screen(o) < GATE_DROPPED_SCREEN)
        return;
    o->state++;
}

/* Kind $3D's own state: the angle it orbits at, the radius (the original's two columns $3510 high and $3568 low), the frames its shove
   lasts and the side of the player it was on (columns $34B8, $3510 and $3568, $35C0, $3618). */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;
    uint16_t radius;
    uint8_t count;
    uint8_t side;
} Stage10MawOwn;
OBJECT_OWN_FITS(Stage10MawOwn);

enum {
    MAW_NEW, MAW_DOOR, MAW_ORBIT, MAW_SHOVE, MAW_SWALLOW, MAW_BURST
};
enum {
    DOOR_START, DOOR_LIST_PLAYING
};

#define MAW_CLOSE_STATE 4               /* the state under which it notices the player coming close */
#define MAW_CLOSE_X 0x08
#define MAW_CLOSE_Y 0x20
#define MAW_CLOSE_SOUND 0xD7
#define MAW_HIT_STATE 5                 /* the state under which a hit takes it on */
#define MAW_HIT_COUNT 0x60
#define MAW_HIT_FRAME 0x01
#define MAW_CENTRE_SLOT 0x1Fu           /* the kind $C0 object it orbits */
#define MAW_CENTRE_KIND 0xC0
#define DOOR_SCREEN 0x07
#define DOOR_LIST_CHANNEL 5u
#define DOOR_LIST_ID 0x86
#define DOOR_SECOND_LIST_CHANNEL 4u     /* for a character other than Richter */
#define DOOR_SECOND_LIST_ID 0x87
#define DOOR_SCRIPT_SLOT 5u
#define DOOR_SCRIPT_ID 0x8A
#define DOOR_HITBOX_ON 2
#define ORBIT_RADIUS_LIMIT 0x7800u      /* the radius stops growing from $78 in its high byte */
#define ORBIT_RADIUS_GROWS 0x40
#define SHOVE_COUNT 0x40
#define SHOVE_HITBOX_ON 2
#define SWALLOW_STEP 0x13
#define SWALLOW_KIND 0xBE
#define SWALLOW_FIRST 0x10u
#define SWALLOW_END 0x19u
#define SWALLOW_START_POSE 2
#define SWALLOW_PAD_FRAMES 3
#define SWALLOW_PLAYER_Y 0x0180u
#define BURST_KIND 0xBF
#define BURST_FIRST 0x20u
#define BURST_END 0x32u

/*
 * @routine 101D:40F ToState4WhenPlayerClose101D
 * WHAT IT DOES: Under state 4, with the player under 8 pixels away along X and under $20 along Y: sound $D7, its animation restarted,
 * state 4 and substate 0.
 * WAITS: no.
 */
static void maw_close(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state >= MAW_CLOSE_STATE)
        return;
    if (object_distance_x(slot).distance >= MAW_CLOSE_X)
        return;
    if (object_distance_y(slot).distance >= MAW_CLOSE_Y)
        return;
    sound_play(MAW_CLOSE_SOUND);
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = MAW_CLOSE_STATE;
    o->substate = 0;
}

/*
 * @routine 101D:438 HitToState5_101D
 * WHAT IT DOES: Under state 5, once dead (bit 7 of its hit status): its hit box off, 96 in its count, frame 1, state 5 and substate 0.
 * WAITS: no.
 */
static void maw_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state >= MAW_HIT_STATE || (o->hit_status & HIT_DEAD) == 0)
        return;
    o->hitbox_on = 0;
    OBJECT_OWN(Stage10MawOwn, o)->count = MAW_HIT_COUNT;
    o->frame = MAW_HIT_FRAME;
    o->state = MAW_HIT_STATE;
    o->substate = 0;
}

/*
 * @routine 101D:45C LoadAndStartC0_101D
 * WHAT IT DOES: State 0: its record, and a kind $C0 object, emptied, at its place in slot $1F.
 * WAITS: no.
 */
static void maw_start(unsigned slot)
{
    (void)object_load_record(slot);
    object_clear(MAW_CENTRE_SLOT);
    object_start_at_place(MAW_CENTRE_KIND, slot, MAW_CENTRE_SLOT);
}

/*
 * @routine 101D:480 CloseDoorOnScreen7_101D
 * WHAT IT DOES: On screen 7: the scroll's start along X is held there, list $86 starts on channel 5 (and, for a character other than the
 * first, list $87 on channel 4), script $8A in slot 5, the stage's door is held, and the substate counts on.
 * WAITS: no.
 */
static void maw_close_door(unsigned slot)
{
    if (g.x_hi_screen[0] != DOOR_SCREEN)
        return;
    g.scroll_x_min_screen = DOOR_SCREEN;
    list_channel_start(DOOR_LIST_CHANNEL, LIST_KIND_ONCE, DOOR_LIST_ID);
    if (g.character != 0)
        list_channel_start(DOOR_SECOND_LIST_CHANNEL, LIST_KIND_ONCE, DOOR_SECOND_LIST_ID);
    script_slot_start(DOOR_SCRIPT_SLOT, 1, DOOR_SCRIPT_ID);
    g.stage_door_held = 1;
    g.objects[slot].substate++;
}

/*
 * @routine 101D:4B0 ListThenHittable101D
 * WHAT IT DOES: Plays its list; when the list ends its hit box is on (2), the state counts on and the substate is 0.
 * WAITS: no.
 */
static void maw_open(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage10_g3_door_list()) != FRAME_LIST_ENDED)
        return;
    o->hitbox_on = DOOR_HITBOX_ON;
    o->state++;
    o->substate = 0;
}

/*
 * @routine 101D:4E8 OrbitSlot1F_101D
 * WHAT IT DOES: Until its radius reaches $7800 it grows by $40 a frame. Plays its list, takes slot $1F's place, takes the speed along its
 * angle at its radius with its Y speed halved and moves by it (so it circles slot $1F), and turns its angle back one. Once it has taken
 * a damaging hit (5 or more): hit box off, animation restarted, the next state, substate 0.
 * WAITS: no.
 */
static void maw_orbit(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10MawOwn *own = OBJECT_OWN(Stage10MawOwn, o);

    if (own->radius < ORBIT_RADIUS_LIMIT)
        own->radius = (uint16_t)(own->radius + ORBIT_RADIUS_GROWS);
    (void)object_play_list(slot, stage10_g3_orbit_list());
    object_copy_place(MAW_CENTRE_SLOT, slot);
    object_set_velocity_from_angle(o, own->angle, own->radius);
    o->vy = (int16_t)(o->vy >> 1);
    object_apply_velocity(slot);
    own->angle--;
    if (o->hit_taken < 0x05)
        return;
    o->hitbox_on = 0;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state++;
    o->substate = 0;
}

/*
 * @routine 101D:5BD MoveXAndAccelerate101D
 * WHAT IT DOES: Moves along X and adds to its X speed the step its side of the player gives (back toward him); when its count reaches
 * 0: hit box on (2), animation restarted and the state back one.
 * WAITS: no.
 */
static void maw_shove(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10MawOwn *own = OBJECT_OWN(Stage10MawOwn, o);

    object_apply_velocity_x(slot);
    o->vx = (int16_t)(o->vx + stage10_g3_pull_step(own->side));
    if (--own->count != 0)
        return;
    o->hitbox_on = SHOVE_HITBOX_ON;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state--;
}

/*
 * @routine 101D:58A SetSpeedAwayFromPlayer101D
 * WHAT IT DOES: Plays its list. In substate 0: it keeps which side of the player it is on (bit 0 of the side, 1 when it is left of him),
 * takes an X speed of 4 pixels a frame away from him, 64 in its count and the substate on. In any other substate it moves and
 * slows (MoveXAndAccelerate101D).
 * WAITS: no.
 */
static void maw_shove_away(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10MawOwn *own = OBJECT_OWN(Stage10MawOwn, o);

    (void)object_play_list(slot, stage10_g3_away_list());
    if (o->substate != 0) {
        maw_shove(slot);
        return;
    }
    own->side = object_left_of_player(slot);
    o->vx = stage10_g3_away_speed(own->side);
    own->count = SHOVE_COUNT;
    o->substate++;
}

/*
 * @routine 101D:647 HoldAndSwallow101D
 * WHAT IT DOES: In substate 0, each frame: the player's frame 0, start pose 2, the forced pad 0 for 3 frames and his place the object's.
 * Plays its list; at its end the substate counts on; when it changes at step $13, nine kind $BE objects, emptied, start at its place in
 * slots $10 to $18 and the player's Y is $0180.
 * WAITS: no.
 */
static void maw_swallow(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *player = &g.objects[PLAYER_SLOT];
    FrameStep step;

    if (o->substate != 0)
        return;
    player->frame = 0;
    g.start_pose = SWALLOW_START_POSE;
    player_force_pad(SWALLOW_PAD_FRAMES, 0);
    object_copy_place(slot, PLAYER_SLOT);
    step = object_play_list(slot, stage10_g3_swallow_list());
    if (step == FRAME_LIST_ENDED) {
        o->substate++;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    if (o->anim_step != SWALLOW_STEP)
        return;
    for (unsigned part = SWALLOW_FIRST; part < SWALLOW_END; part++) {
        object_clear(part);
        object_start_at_place(SWALLOW_KIND, slot, part);
    }
    object_set_px_y(player, SWALLOW_PLAYER_Y);
}

/*
 * @routine 101D:6D6 BurstThenClearPair101D
 * WHAT IT DOES: Counts its count down; at 0, kind $BF objects, emptied, start at its place in slots $20 to $31, and it and the next slot
 * go.
 * WAITS: no.
 */
static void maw_burst(unsigned slot)
{
    Stage10MawOwn *own = OBJECT_OWN(Stage10MawOwn, &g.objects[slot]);

    if (--own->count != 0)
        return;
    for (unsigned part = BURST_FIRST; part < BURST_END; part++) {
        object_clear(part);
        object_start_at_place(BURST_KIND, slot, part);
    }
    object_clear(slot);
    object_clear(slot + 1u);
}

/*
 * @routine 101D:3EB CheckedJump101D3EB
 * WHAT IT DOES: Kind $3D. The checks at $C40F and $C438 (the player close, then a hit), then the handler of its state: 0 its record and
 * the kind $C0 object in slot $1F, 1 by substate (0 holds the door shut on screen 7, 1 plays the list and ends hittable), 2 orbits slot
 * $1F, 3 shoves away from the player, 4 swallows the player, 5 bursts into pieces.
 * WAITS: no.
 */
void stage10_kind_3d(unsigned slot)
{
    Object *o = &g.objects[slot];

    maw_close(slot);
    maw_hit(slot);
    switch (o->state) {
    case MAW_NEW: maw_start(slot); break;
    case MAW_DOOR:
        if (o->substate == DOOR_START)
            maw_close_door(slot);
        else if (o->substate == DOOR_LIST_PLAYING)
            maw_open(slot);
        else
            stop_unhandled("stage10_kind_3d", "state 1 substate", o->substate, DOOR_LIST_PLAYING);   /* JumpByPhaseTable101D46A: $C47C, two words */
        break;
    case MAW_ORBIT: maw_orbit(slot); break;
    case MAW_SHOVE: maw_shove_away(slot); break;
    case MAW_SWALLOW: maw_swallow(slot); break;
    case MAW_BURST: maw_burst(slot); break;
    default:
        /* CheckedJump101D3EB's table at $C403: six words (states 0 to 5), then $A8BD, which is not a handler of this kind */
        stop_unhandled("stage10_kind_3d", "state", o->state, MAW_BURST);
    }
}

#define FALL_FIRST_SLOT 0x10u           /* the nine slots $10 to $18 take a place in the square */

/*
 * @routine 101D:781 PlayC792AndFall101D
 * WHAT IT DOES: Plays its list, then falls under gravity and moves.
 * WAITS: no.
 */
static void play_and_fall(unsigned slot)
{
    (void)object_play_list(slot, stage10_g3_fall_list());
    object_apply_gravity(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 101D:6F3 StartBySlotThenFall101D
 * WHAT IT DOES: Kind $3E (and $BE, which kind $3D starts in slots $10 to $18). State 0: its record; it moves once by the offset its slot
 * gives (X -6, 0 or 6 and Y -8, 0 or 8 pixels: the nine slots lie in a three by three square), then takes the speed its slot gives. Any
 * other state: its list, gravity and its move.
 * WAITS: no.
 */
void stage10_kind_3e(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned index;

    if (o->state != 0) {
        play_and_fall(slot);
        return;
    }
    (void)object_load_record(slot);
    index = slot - FALL_FIRST_SLOT;
    o->vx = stage10_g3_start_move(index, 0);
    o->vy = stage10_g3_start_move(index, 1);
    object_apply_velocity(slot);
    o->vx = stage10_g3_start_speed(index, 0);
    o->vy = stage10_g3_start_speed(index, 1);
}

#define SEGMENT_FIRST_SLOT 0x20u        /* the slots $20 on are the row's pieces */
#define SEGMENT_WAIT_PER 8
#define SEGMENT_WAIT_FROM 0x10
#define SEGMENT_FRAME_FROM 0x29

/* Kind $3F's own state: the frames it waits before it falls (the original's column $34B8). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;
} Stage10SegmentOwn;
OBJECT_OWN_FITS(Stage10SegmentOwn);

/*
 * @routine 101D:7A3 SegmentBySlot101D
 * WHAT IT DOES: Kind $3F (and $BF, which kind $3D starts in slots $20 to $31). State 0: its record, a wait of eight frames a slot after
 * $20 and $10 more, and frame $29 plus its number in the row. After that it waits, then falls under gravity and moves along Y.
 * WAITS: no.
 */
void stage10_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10SegmentOwn *own = OBJECT_OWN(Stage10SegmentOwn, o);
    uint8_t segment;

    if (o->state == 0) {
        (void)object_load_record(slot);
        segment = (uint8_t)(slot - SEGMENT_FIRST_SLOT);
        own->wait = (uint8_t)(segment * SEGMENT_WAIT_PER + SEGMENT_WAIT_FROM);
        o->frame = (uint8_t)(segment + SEGMENT_FRAME_FROM);
        return;
    }
    if (own->wait != 0) {
        own->wait--;
        return;
    }
    object_apply_gravity(slot);
    object_apply_velocity_y(slot);
}

/*
 * @routine 101D:7D1 StartInState0_101D
 * WHAT IT DOES: Kind $40 (and $C0, which kind $3D starts in slot $1F). In state 0 its record; otherwise nothing.
 * WAITS: no.
 */
void stage10_kind_40(unsigned slot)
{
    if (g.objects[slot].state == 0)
        (void)object_load_record(slot);
}
