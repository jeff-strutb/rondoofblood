/*
 * stage8_still.c: stage 8's objects that mostly stand (the record's stage08_more_c.c and stage08_calls_c.c, sectors 0D5C, 0D5D and
 * 0D5F): a still sprite whose frame its start argument names (kinds $20 and $4A), an animated decoration (kind $3C), a sagging
 * plank under another object (kind $3D) and a swaying one (kind $33), and one that only loads its record (kind $48).
 */
#include <stddef.h>
#include <stdint.h>

#include "data/stage8_tables.h"
#include "math/math.h"
#include "system/fault.h"
#include "system/state.h"
#include "object/stage8.h"

#define SPRITE_SET_STAGE 6

/*
 * @routine 0D5F:75D StartWithFrameFromArg0D5F
 * WHAT IT DOES: Kinds $20 and $4A. In state 0 loads its record with its start argument as its frame and sprite set 6.
 */
void stage8_kind_20(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->frame = o->start_arg;
    o->sprite_set = SPRITE_SET_STAGE;
}

/*
 * @routine 0D5C:525 StartAndAnimate0D5C
 * WHAT IT DOES: Kind $3C. In state 0 loads its record with sprite set 6; plays its list every frame.
 */
void stage8_kind_3c(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = SPRITE_SET_STAGE;
    }
    (void)object_play_list(slot, stage8_decoration_list());
}

/* ---- the sagging plank, kind $3D ---- */

#include "object/stage8_still_own.h"   /* its own state's view: Plank */

static Plank *plank_of(Object *o) { return OBJECT_OWN(Plank, o); }

#define PLANK_SAG_START 0x40
#define PLANK_SAG_GAIN 0x10
#define PLANK_SAG_MOST 0x1F
#define PLANK_FRAME 0x33                /* its frame at rest; it shows one less for each step of sag */

/* The block the plank holds (its start argument names it): the event block, kind $35, which lets go once its event is marked. NULL,
   after a fault, when the start argument is not a slot. */
static Object *held_block(const Object *o)
{
    if (o->start_arg >= OBJECT_SLOTS) {
        fault("kind $3D/$33 (held block)", "start argument (slot)", o->start_arg, OBJECT_SLOTS);   /* the stream's records name slots $42 to $4D */
        return NULL;
    }
    return &g.objects[o->start_arg];
}

/*
 * @routine 0D5D:068 SetFrameAndSlotY0D5D
 * WHAT IT DOES: Shows frame $33 less the sag, and puts the held block at its Y at rest plus twice the sag.
 */
static void show_sag(Object *o, uint8_t sag)
{
    Object *held = held_block(o);

    if (held == NULL)
        return;
    o->frame = (uint8_t)(PLANK_FRAME - sag);
    object_set_px_y_in_screen(held, (uint8_t)((sag << 1) + plank_of(o)->held_rest)); /* the held block's screen byte and fraction kept */
}

/*
 * @routine 0D5C:7BB SagUnderSlotArg0D5C
 * WHAT IT DOES: Kind $3D. In state 0 loads its record with sprite set 6 and keeps the held block's Y. In state 1, once the block lets
 * go, goes on a state; until then it counts up and sags: none below $40, then by a speed that gains $10 a frame (kept in its Y speed,
 * which it does not move by) up to $1F, and from $80 back to none; at the count's wrap all starts again.
 */
void stage8_kind_3d(unsigned slot)
{
    Object *o = &g.objects[slot];
    Plank *p = plank_of(o);
    const Object *held;
    uint8_t sag;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = SPRITE_SET_STAGE;
        held = held_block(o);
        if (held != NULL)
            p->held_rest = (uint8_t)object_px_y(held);
        return;
    }
    if (o->state != 1)
        return;
    held = held_block(o);
    if (held == NULL)
        return;
    if (stage8_event_block_let_go(held)) {
        o->state++;
        return;
    }
    if (++p->count == 0) {
        o->vy = 0;
        p->sag = 0;
        sag = 0;
    } else if (p->count >= 0x80u) {
        sag = (uint8_t)((0xFFu - p->count) >> 2);
    } else if (p->count < PLANK_SAG_START) {
        sag = 0;
    } else {
        o->vy = (int16_t)(o->vy + PLANK_SAG_GAIN);
        p->sag = (uint16_t)(p->sag + (uint16_t)o->vy);
        sag = (uint8_t)(p->sag >> 8) < PLANK_SAG_MOST ? (uint8_t)(p->sag >> 8) : PLANK_SAG_MOST;
    }
    show_sag(o, sag);
}

/* ---- the swaying plank, kind $33 ---- */

#define SWAY_SCALE 0x0FFFu
#define SWAY_MIDDLE 0x10

/*
 * @routine 0D5D:02D SwaySlotArgBySine0D5D
 * @routine 0D5D:080 StepStateThenReturn0D5D
 * WHAT IT DOES: Kind $33. In state 0 loads its record with sprite set 6 and keeps the Y of the object its start argument names. In
 * state 1, once the held block lets go, goes on a state; until then it counts up and sags by $10 plus a sine swing (the sine of
 * twice its count, scaled by $FFF), 0 to $1F.
 */
void stage8_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];
    Plank *p = plank_of(o);
    const Object *held;
    uint8_t swing;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = SPRITE_SET_STAGE;
        held = held_block(o);
        if (held != NULL)
            p->held_rest = (uint8_t)object_px_y(held);
        return;
    }
    if (o->state != 1)
        return;
    held = held_block(o);
    if (held == NULL)
        return;
    if (stage8_event_block_let_go(held)) {
        o->state++;
        return;
    }
    p->count++;
    swing = (uint8_t)step_whole(scale_by_sine((uint8_t)(p->count << 1), SWAY_SCALE));
    show_sag(o, (uint8_t)((swing + SWAY_MIDDLE) & PLANK_SAG_MOST));
}

/*
 * @routine 0D5C:51C StartFromRecordInState0_0D5C
 * WHAT IT DOES: Kind $48. In state 0 loads its record.
 */
void stage8_kind_48(unsigned slot)
{
    if (g.objects[slot].state == 0)
        (void)object_load_record(slot);
}
