/*
 * stage8_section.c: stage 8's stage-flow objects of sector 0D5B (the record's stage08_calls_c.c): kind $56 sets the stage section
 * by the player's side or builds section 2; kind $57 sends leapers (kind $21) while an event is on; kind $58 becomes a hit trigger.
 */
#include <stdint.h>

#include "data/stage8_tables.h"
#include "data/system_tables.h"
#include "math/math.h"
#include "object/stage2.h"
#include "object/stage8.h"
#include "object/terrain_grid.h"

#define SECTION_BUILT 2u
#define EVENT_SENDING 0x04u             /* event flags byte 0, bit 2: the leapers come */
#define EVENT_SENT 0x10u                /* bit 4: they are done */
#define SEND_FRAMES 0x28u               /* frames between two leapers, counted down to 0 and one more */
#define KIND_LEAPER 0x21
#define LEAPER_FIRST_SLOT 0x38u
#define LEAPER_END_SLOT 0x40u
#define TRIGGER_FLAG 0x80u              /* added to the hit box byte */
#define KIND_TRIGGER 0xBB               /* past $80 the dispatch goes round: kind $3B's trigger (stage2_kind_27) */

/* Kind $57's own state: the frames to its next leaper. */
typedef OBJECT_OWN_VIEW { uint8_t wait; } Stage8Sender;
OBJECT_OWN_FITS(Stage8Sender);

/*
 * @routine 0D5B:0E6 BuildSection2AndClear0D5B
 * WHAT IT DOES: The stage section 2, its lists built, kept as the section a restart loads; then the object goes.
 */
static void build_section_2_and_clear(unsigned slot)
{
    g.section_index = SECTION_BUILT;
    terrain_record_load(SECTION_BUILT);
    g.restart_entry = SECTION_BUILT;
    object_clear(slot);
}

/*
 * @routine 0D5B:0CB SetSectionBySide0D5B
 * WHAT IT DOES: Kind $56. In state 0 loads its record; then with no start argument sets the stage section by its side of the player
 * (right or left); with one builds section 2 and goes.
 */
void stage8_kind_56(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->start_arg != 0) {
        build_section_2_and_clear(slot);
        return;
    }
    g.section_index = stage8_section_by_side(object_left_of_player(slot));
}

/*
 * @routine 0D5B:2A4 SpawnKind21WhileFlag0D5B
 * WHAT IT DOES: Kind $57. In state 0 loads its record. While event bit 2 is set: once bit 4 is set too it goes; else every $29
 * frames it starts a leaper (kind $21, start argument 1) at its place in the first free slot of $38 to $3F, moved across by a random
 * step (the random byte as the X speed's whole pixels for one move, then no speed).
 */
void stage8_kind_57(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage8Sender *s = OBJECT_OWN(Stage8Sender, o);
    int free_slot;
    unsigned piece;
    Object *p;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if ((g.event_flags[0] & EVENT_SENDING) == 0)
        return;
    if (g.event_flags[0] & EVENT_SENT) {
        object_clear(slot);
        return;
    }
    if (s->wait != 0) {
        s->wait--;
        return;
    }
    s->wait = SEND_FRAMES;
    free_slot = object_find_free(LEAPER_FIRST_SLOT, LEAPER_END_SLOT);
    if (free_slot < 0)
        return;
    piece = (unsigned)free_slot;
    object_start_at_place(KIND_LEAPER, slot, piece);
    p = &g.objects[piece];
    p->start_arg = 1;
    object_set_vx_whole(p, (int8_t)next_random(&g.random));     /* the random byte as the whole pixels, signed, as the original's vx_hi */
    object_apply_velocity_x(piece);
    object_set_vx_whole(p, 0);
}

/*
 * @routine 0D5B:09B StartFromArgBits0D5B
 * WHAT IT DOES: Kind $58. Loads its record, adds $80 to its hit box byte and becomes a hit trigger (kind $BB): its number the start
 * argument's low four bits plus $10, its count bits 4 and 5, its angle bits 6 and 7.
 */
void stage8_kind_58(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage2Trigger *t = OBJECT_OWN(Stage2Trigger, o);
    uint8_t arg;

    (void)object_load_record(slot);
    o->hitbox_on = (uint8_t)(o->hitbox_on + TRIGGER_FLAG);
    arg = o->start_arg;
    t->number = (uint8_t)((arg & 0x0Fu) | 0x10u);
    t->angle = (uint8_t)(arg >> 6);
    t->count = (uint8_t)((arg >> 4) & 0x03u);
    o->kind = KIND_TRIGGER;
}
