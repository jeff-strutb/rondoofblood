/*
 * gate.c: the stage's gate (kind $19, the record's src/rondo/object/stage00_objects_a.c 0250:1BB, stage_pickups.c 0250:1DB to
 * 0250:2C4 and stage_attack.c 0250:1EF). A door the player goes through: it waits shut (state 1) until he touches it ready, sets the
 * stage's way out, waits for the room (state 2), opens a step every four frames (3), advances (4) and closes (5).
 */

#include "audio/audio.h"
#include "data/gate_tables.h"
#include "object/gate.h"
#include "object/object.h"
#include "system/channels.h"
#include "system/fault.h"
#include "world/world.h"

#define STATE_SHOW 0u
#define STATE_DOOR 1u
#define STATE_WAIT_ROOM 2u
#define STATE_RISE 3u
#define STATE_ADVANCE 4u
#define STATE_FALL 5u
#define STATE_OVER 6u                   /* table entry 6 is $99EA, the handler that only returns (stage00_objects_a.c STAGE_GATE_NOTHING; StageGateByStateAt runs no handler for it) */
#define STEP_FRAMES 4u                  /* frames to a step of the opening */
#define STEPS_OPEN 4u                   /* the opening's steps */
#define GATE_SOUND 0x71u
#define LIST_CHANNEL_GATE 5u            /* the list channel a gate's frames are drawn through */
#define LIST_CHANNEL_DOOR 6u
#define CAMERA_MODE_LOCKED_A 0x01u      /* the camera modes a door ends */
#define CAMERA_MODE_LOCKED_B 0x18u
#define SUB_STEP_LEAVE 3u
#define STAGE_ROOM_READY 2u             /* the stage's step 2: the room is up */

#include "object/gate_own.h"   /* its own state's view: Gate */

#define GATE_WAIT(o) (OBJECT_OWN(Gate, o)->wait)
#define GATE_STEP(o) (OBJECT_OWN(Gate, o)->step)

/*
 * @routine 0250:1DB StageGateShow
 * WHAT IT DOES: Sets a gate up: its object record loaded and its frame by side (the start argument's bit 0).
 * WAITS: no.
 */
static void gate_show(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    o->frame = gate_first_frame(o->start_arg & 0x01u);
}

/*
 * @routine 0250:1EF StageDoorTouched
 * @routine 12D0:501 StruckDoor12D0 (stage 12's copy, state 1 of its kind $19)
 * WHAT IT DOES: A door the player can go through: while he is ready for it and the door is not held, a hit of 1 or 2 takes him:
 * the door's argument gives the stage's way out, the camera modes 1 and $18 reset, sub step 3, the door's opening started; an
 * argument with a high nibble also stops the raster effect and, but for $F0, starts a list on channel 6; one with a zero high
 * nibble and 2 to 5 fades the CD.
 * WAITS: no.
 */
static void gate_door_touched(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t high;

    if (((g.stage_door_held ^ 0x01u) & g.door_ready) == 0)
        return;
    if (o->hit_taken == 0 || o->hit_taken >= 0x03u)
        return;
    g.exit_route = exit_route_door(o->start_arg);
    if (g.camera_mode == CAMERA_MODE_LOCKED_A || g.camera_mode == CAMERA_MODE_LOCKED_B)
        g.camera_mode = 0;
    g.sub_step = SUB_STEP_LEAVE;
    o->state++;
    GATE_STEP(o) = 0;
    GATE_WAIT(o) = STEP_FRAMES;
    high = (uint8_t)(o->start_arg & 0xF0u);
    if (high != 0) {
        g.raster_effect = 0;
        g.camera_mode = 0;
        if (high != 0xF0u)
            list_channel_start(LIST_CHANNEL_DOOR, LIST_KIND_ONCE, (uint8_t)((high >> 4) | 0x80u));
        return;
    }
    if (o->start_arg >= 2 && o->start_arg < 6 && !world_joined())    /* in a joined map the music goes over when he does */
        music_fade(MUSIC_FADE_CD_SHORT);
}

/*
 * @routine 0250:255 StageGateWaitRoom
 * WHAT IT DOES: Waits for the stage's step 2 (the room), then advances the gate's state.
 * WAITS: no.
 */
static void gate_wait_room(unsigned slot)
{
    if (g.exit_step == STAGE_ROOM_READY)
        g.objects[slot].state++;
}

/* A gate's frame by its side and step, and that frame's list started on channel 5: the next step waits four frames. */
static void gate_frame(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned side = o->start_arg & 0x01u;

    GATE_WAIT(o) = STEP_FRAMES;
    o->frame = (uint8_t)(gate_first_frame(side) + GATE_STEP(o));
    list_channel_start(LIST_CHANNEL_GATE, LIST_KIND_ONCE, (uint8_t)(o->frame + gate_list_offset(side)));
}

/*
 * @routine 0250:25F StageGateRise
 * WHAT IT DOES: Opens a gate a step every four frames; at the fourth step the gate's state advances, bit 7 of the stage's way out is
 * set and the sound $71 goes out.
 * WAITS: no.
 */
static void gate_rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--GATE_WAIT(o) != 0)
        return;
    if (++GATE_STEP(o) != STEPS_OPEN) {
        gate_frame(slot);
        return;
    }
    o->state++;
    exit_route_arrive(&g.exit_route);
    sound_play(GATE_SOUND);
}

/*
 * @routine 0250:29D StageGateAdvance
 * WHAT IT DOES: Unless the stage's way out is negative, advances the object's state with 4 in its wait, twice for the start
 * arguments whose low nibble is 2 to 5, $0A or $0B.
 * WAITS: no.
 */
static void gate_advance(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t nibble;

    if (exit_route_arrived_test(g.exit_route))
        return;
    o->state++;
    GATE_WAIT(o) = STEP_FRAMES;
    nibble = (uint8_t)(o->start_arg & 0x0Fu);
    if ((nibble >= 2 && nibble < 6) || nibble == 0x0A || nibble == 0x0B)
        o->state++;
}

/*
 * @routine 0250:2C4 StageGateFall
 * WHAT IT DOES: Closes a gate a step every four frames; past step 0 the gate's state advances with the sound $71.
 * WAITS: no.
 */
static void gate_fall(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--GATE_WAIT(o) != 0)
        return;
    if (--GATE_STEP(o) >= 0) {
        gate_frame(slot);
        return;
    }
    o->state++;
    sound_play(GATE_SOUND);
}

/*
 * @routine 0250:1BB StageGateByState
 * WHAT IT DOES: Goes to the state's handler of the gate (the table at $99CD has seven words, read from the stage overlay: 99DB show, 99EF door, 9A55 wait for the
 * room, 9A5F rise, 9A9D advance, 9AC4 fall, 99EA a bare return (state 6). The eighth word read is the bytes of
 * StageGateShow's code at $99DB, so states 7 and up have no entry).
 * WAITS: no.
 */
void object_kind_19(unsigned slot)
{
    switch (g.objects[slot].state) {
    case STATE_SHOW: gate_show(slot); break;
    case STATE_DOOR: gate_door_touched(slot); break;
    case STATE_WAIT_ROOM: gate_wait_room(slot); break;
    case STATE_RISE: gate_rise(slot); break;
    case STATE_ADVANCE: gate_advance(slot); break;
    case STATE_FALL: gate_fall(slot); break;
    case STATE_OVER: break;                 /* entry 6 is STAGE_GATE_NOTHING: StageGateByStateAt (stage00_objects_a.c:51-70) runs no handler */
    default:
        fault("object_kind_19", "gate state", g.objects[slot].state, STATE_OVER + 1u);
        break;
    }
}

bool gate_is_open(const Object *gate)
{
    return gate->state == STATE_ADVANCE;
}

void gate_stays_open(Object *gate)
{
    unsigned side = gate->start_arg & 0x01u;

    if (gate->state == STATE_OVER)
        return;
    gate->state = STATE_OVER;
    GATE_STEP(gate) = STEPS_OPEN - 1;
    gate->frame = (uint8_t)(gate_first_frame(side) + STEPS_OPEN - 1);
}

void gate_shuts(Object *gate)
{
    gate->state = STATE_FALL;
    GATE_STEP(gate) = STEPS_OPEN;
    GATE_WAIT(gate) = STEP_FRAMES;
}

void gate_opens_for_return(Object *gate)
{
    gate->state = STATE_RISE;
    GATE_STEP(gate) = 0;
    GATE_WAIT(gate) = 1;
}
