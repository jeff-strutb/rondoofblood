/*
 * stage8_roamer.c: stage 8's roamer (kind $4F, the record's stage08_more_c.c and stage08_calls_c.c, sectors 0D5E and 0D5F) and its
 * seven trailing parts (kind $50). The roamer flies at a steady speed along an angle it turns, a step a frame, toward one of eight
 * points near the player, and keeps its last 64 speeds; each part moves by the speed the roamer had some frames before, so the
 * parts trail it like a tail. When the roamer is gone the parts fall away one after another and become debris (kind $9B).
 */
#include <stdint.h>
#include <string.h>

#include "audio/audio.h"
#include "data/stage8_tables.h"
#include "math/math.h"
#include "object/stage8.h"

#define KIND_ROAMER 0x4F
#define KIND_PART 0x50
#define KIND_DEBRIS 0x9B
#define START_X 0x0080                  /* where a roamer without bit 7 in its start argument starts: */
#define START_Y 0xFFC0                  /* above the top of the first screen */
#define PLACED 0x80u                    /* start argument bit 7: it keeps the place it was started at */
#define FIRST_ANGLE 0x40
#define SPEED 0x0100                    /* 8.8 pixels a frame along its angle */
#define FRAME_BASE 0x80                 /* its frame: this plus its angle's top three bits */
#define TURN_STEP 1
#define CHASE_FRAMES_BASE 0x40          /* it keeps a point for $40 to $5F frames */
#define HISTORY 64
#define PART_WAIT_BASE 0x10             /* a part falls away this many frames, plus four a part, after the roamer goes */
#define PART_WAIT_STEP 4
#define FALL_SOUND 0x11

/* The roamer's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;
    uint8_t point;                      /* which of the eight points near the player it turns toward */
    uint8_t frames;                     /* frames before it picks another */
} Stage8Roamer;
OBJECT_OWN_FITS(Stage8Roamer);

/* A part's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t part;                       /* 0 to 6 */
    uint8_t owner;                      /* the roamer's slot */
    uint8_t wait;                       /* frames before it falls away, once the roamer is gone */
} Stage8RoamerPart;
OBJECT_OWN_FITS(Stage8RoamerPart);

/* The history a roamer keeps, by its start argument. The original had two 64-byte windows, one for each start argument: 0 and 1, the
   only ones the roamer is given (its sender stage8_kind_51 sets 0 or 1, and the stream's kind $4F record has $80, which start_roamer
   drops to 0). */
static void check_window(uint8_t arg)
{
    if (arg >= 2)
        stage8_stop("kind $4F (speed history)", "start argument", arg, 2);
}
static int16_t *vx_history(uint8_t arg) { check_window(arg); return g.roamer_vx_history[arg]; }
static int16_t *vy_history(uint8_t arg) { check_window(arg); return g.roamer_vy_history[arg]; }

/*
 * @routine 0D5E:77E StartOrRoamNearPlayer0D5E (state 0)
 * WHAT IT DOES: Loads its record; unless its start argument has bit 7 it starts at X $0080, Y -$40; the bit is dropped; its angle
 * $40; its history cleared; seven parts (kind $50) started at its place in the slots after it, numbered 0 to 6, each with its slot.
 */
static void start_roamer(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    if ((o->start_arg & PLACED) == 0) {
        object_set_px_x(o, START_X);
        object_set_px_y(o, START_Y);
    }
    o->start_arg &= (uint8_t)~PLACED;
    OBJECT_OWN(Stage8Roamer, o)->angle = FIRST_ANGLE;
    memset(vx_history(o->start_arg), 0, HISTORY * sizeof(int16_t));
    memset(vy_history(o->start_arg), 0, HISTORY * sizeof(int16_t));
    for (unsigned part = 0; part < STAGE8_ROAMER_PARTS; part++) {
        unsigned to = slot + 1u + part;

        object_clear(to);
        object_start_at_place(KIND_PART, slot, to);
        OBJECT_OWN(Stage8RoamerPart, &g.objects[to])->part = (uint8_t)part;
        OBJECT_OWN(Stage8RoamerPart, &g.objects[to])->owner = (uint8_t)slot;
    }
}

/*
 * @routine 0D5E:77E StartOrRoamNearPlayer0D5E
 * @routine 0D5F:02B TurnTowardPlayerOffset0D5F
 * WHAT IT DOES: In state 0 starts. Later: its frame by its angle; when its frames for a point are out it picks another of the eight
 * at random for $40 to $5F frames; it moves at speed $100 along its angle and turns the angle a step toward the player's place plus
 * the point's offset.
 */
static void roam(unsigned slot, Object *o)
{
    Stage8Roamer *r = OBJECT_OWN(Stage8Roamer, o);
    const Object *player = &g.objects[0];
    Stage8Offset offset;
    uint8_t target;

    if (o->state == 0) {
        start_roamer(slot, o);
        return;
    }
    o->frame = (uint8_t)((r->angle >> 5) + FRAME_BASE);
    if (r->frames == 0) {
        r->frames = (uint8_t)((next_random(&g.random) & 0x1Fu) + CHASE_FRAMES_BASE);
        r->point = (uint8_t)(next_random(&g.random) & 0x07u);
    }
    r->frames--;
    object_set_velocity_from_angle(o, r->angle, SPEED);
    object_apply_velocity(slot);
    offset = stage8_roamer_offset(r->point);
    target = angle_between_offset(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player), offset.x, offset.y);
    r->angle = turn_angle_toward(r->angle, target, TURN_STEP);
}

/*
 * @routine 0D5E:72E RoamAndKeepSpeedHistory0D5E
 * WHAT IT DOES: Kind $4F. Roams, then its history moves on a frame (the oldest speed dropped) and its speeds now go first.
 */
void stage8_kind_4f(unsigned slot)
{
    Object *o = &g.objects[slot];
    int16_t *vx, *vy;

    roam(slot, o);
    vx = vx_history(o->start_arg);
    vy = vy_history(o->start_arg);
    memmove(vx + 1, vx, (HISTORY - 1) * sizeof(int16_t));
    memmove(vy + 1, vy, (HISTORY - 1) * sizeof(int16_t));
    vx[0] = o->vx;
    vy[0] = o->vy;
}

/*
 * @routine 0D5F:083 ActByState0D5F_083
 * @routine 0D5F:09B MoveByOwnerBuffers0D5F
 * @routine 0D5F:0EF CountThenKind9B0D5F
 * WHAT IT DOES: Kind $50. State 0 loads its record. State 1: while its roamer's slot holds a roamer it moves by the speeds the roamer
 * had the frames before its part's delay gives; once the roamer is gone its wait is $10 plus four a part, its hit box goes off and
 * it goes on. State 2: when its wait runs out it sounds $11 and becomes debris (kind $9B, state 0).
 */
void stage8_kind_50(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8RoamerPart *p = OBJECT_OWN(Stage8RoamerPart, o);
    const Object *owner;
    unsigned age;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        owner = &g.objects[p->owner];
        if (owner->kind != KIND_ROAMER) {
            p->wait = (uint8_t)((uint8_t)(p->part * PART_WAIT_STEP) + PART_WAIT_BASE);
            o->hitbox_on = 0;
            o->state++;
            break;
        }
        age = stage8_roamer_part_delay(p->part);
        o->vx = vx_history(owner->start_arg)[age];
        o->vy = vy_history(owner->start_arg)[age];
        object_apply_velocity(slot);
        break;
    case 2:
        if (--p->wait != 0)
            break;
        sound_play(FALL_SOUND);
        o->kind = KIND_DEBRIS;
        o->state = 0;
        break;
    default:
        stage8_stop("kind $50 (ActByState0D5F_083)", "state", o->state, 3);
    }
}
