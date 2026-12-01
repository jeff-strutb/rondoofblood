/*
 * stream.c: the level's object stream (src/rondo/object/stream.c): records sorted by position along the level, walked forward
 * and back as the screen scrolls, each acted on as it comes into range. The position the stream stands on is
 * g.level_stream (the address of a record in the stream's banks, read through data/object_tables.h).
 */
#include <stdio.h>

#include "data/object_tables.h"
#include "object/object.h"
#include "system/channels.h"

#define RECORD_BYTES 10u                /* a stream record's size, the step from one to the next */
#define AXIS_VERTICAL 1u                /* level_axis: the level runs vertically */
#define AXIS_HEIGHT_FIXED 2u            /* level_axis: horizontal, and its height is fixed */
#define RECORD_MARKED 0x80u             /* flags bit 7: the record's event is marked when the record has been acted on */
#define END_MARK 0xFFFFu                /* the position of the record that ends the stream */
#define WALK_FULL_AHEAD 0x0141u         /* the lines a full walk goes ahead of the scroll, and back */
#define WALK_FULL_BEHIND 0x0041u
#define EDGE_AHEAD 0x0140u              /* a scroll's walk stands this far ahead of the scroll's edge */
#define EDGE_BEHIND 0x0040u             /* and this far behind it */

enum { HANDLER_SPAWN_IF_FREE, HANDLER_START_SCRIPT, HANDLER_START_LIST_KIND2, HANDLER_START_LIST_KIND3,
       HANDLER_CLEAR_OBJECT, HANDLER_SPAWN_IF_OTHER, HANDLER_CALL };

/* The scroll along the level's axis: its low byte, its screen number and the speed this frame. */
typedef struct Axis {
    uint8_t low, screen, speed;
} Axis;

static Axis level_axis_scroll(void)
{
    Axis a;

    if (g.level_axis == AXIS_VERTICAL) {
        a.low = g.scroll_y_lo[0];
        a.screen = g.y_hi_screen[0];
        a.speed = g.speed_y[0];
    } else {
        a.low = g.scroll_x_lo[0];
        a.screen = g.x_hi_screen[0];
        a.speed = g.speed_x[0];
    }
    return a;
}

/* One position take away another as bytes, with the borrow running on: the original works the 16-bit subtract this way. */
static void subtract_into(uint8_t *low, uint8_t *high, uint8_t sub_low, uint8_t sub_high)
{
    unsigned borrow = *low < sub_low ? 1u : 0u;

    *low = (uint8_t)(*low - sub_low);
    *high = (uint8_t)(*high - sub_high - borrow);
}

/*
 * @routine 0047:004 StreamPlaceObject
 * WHAT IT DOES: Fills a slot from the record: the slot is emptied, given its kind, its place less the scroll on the axis the
 * level runs along (the record's position along it, and its two arguments across it), and the record's start argument, flags
 * and event id. On a level of fixed height the across place keeps the scroll's offset only; else the scroll's across
 * position comes off as well.
 * WAITS: no.
 */
static void place_object(const StreamRecord *r)
{
    Object *o;
    uint8_t across_low, across_high;

    object_clear(r->slot);
    o = &g.objects[r->slot];
    o->kind = r->kind;
    if (g.level_axis != AXIS_VERTICAL) {
        o->x_lo = (uint8_t)r->position;
        o->x_hi = (uint8_t)(r->position >> 8);
        subtract_into(&o->x_lo, &o->x_hi, g.scroll_x_lo[0], g.x_hi_screen[0]);
        across_low = r->arg_a;
        across_high = r->arg_b;
        subtract_into(&across_low, &across_high, g.scroll_y_offset, g.y_hi_screen[0]);
        o->y_lo = across_low;
        o->y_hi = across_high;
        if (g.level_axis != AXIS_HEIGHT_FIXED) {
            uint8_t sign = (g.scroll_y_lo[0] & 0x80) ? 0xFFu : 0;

            subtract_into(&o->y_lo, &o->y_hi, g.scroll_y_lo[0], sign);
        }
    } else {
        o->y_lo = (uint8_t)r->position;
        o->y_hi = (uint8_t)(r->position >> 8);
        subtract_into(&o->y_lo, &o->y_hi, g.scroll_y_lo[0], g.y_hi_screen[0]);
        o->x_lo = r->arg_a;
        o->x_hi = r->arg_b;
        subtract_into(&o->x_lo, &o->x_hi, g.scroll_x_lo[0], g.x_hi_screen[0]);
    }
    o->start_arg = r->start_arg;
    o->scroll_band = r->flags;
    o->event_id = r->event;
}

/*
 * @routine 0047:095 RecordIfMarked
 * WHAT IT DOES: The end of the record handlers that do not spawn: if the record's flags ask for it (bit 7), marks its event.
 * WAITS: no.
 */
static void record_if_marked(const StreamRecord *r)
{
    if (r->flags & RECORD_MARKED)
        record_event(r->event);
}

/*
 * @routine 0046:7A5 RunStreamRecord
 * @routine 0046:7F9 StreamSpawnIfFree
 * @routine 0047:08C StreamStartScript
 * @routine 0047:09F StreamStartListKind2
 * @routine 0047:0B0 StreamStartListKind3
 * @routine 0047:0BB StreamClearObject
 * @routine 0047:0C4 StreamSpawnIfOther
 * @routine 0047:0DB StreamCallOverlay
 * WHAT IT DOES: Acts on the record, unless its event has already happened (its bit in the event flags). The handler picks the
 * action: 0 puts the object in the record's slot if the slot is empty; 1 starts a script slot (script, slot from the
 * arguments); 2 starts a list channel as kind 2, only during a full walk; 3 starts one as kind 3; 4 empties the object slot the
 * first argument names; 5 puts the object in unless the slot already holds the object of this same event; 6 calls the code
 * the arguments point to (stage 1's stream has none). Handlers 1 to 4 and 6 then mark the event when the record asks.
 * WAITS: it can wait where a handler's code does; no handler used here does.
 */
static void run_record(const StreamRecord *r)
{
    const Object *at;

    if (g.event_flags[r->event >> 3] & (1u << (r->event & 7)))
        return;
    switch (r->handler) {
    case HANDLER_SPAWN_IF_FREE:
        if (g.objects[r->slot].kind == 0)
            place_object(r);
        break;
    case HANDLER_START_SCRIPT:
        script_slot_start(r->arg_b, 1, r->arg_a);
        record_if_marked(r);
        break;
    case HANDLER_START_LIST_KIND2:
        if (g.level_full_walk) {
            list_channel_start(r->arg_b, 2, r->arg_a);
            record_if_marked(r);
        }
        break;
    case HANDLER_START_LIST_KIND3:
        list_channel_start(r->arg_b, 3, r->arg_a);
        record_if_marked(r);
        break;
    case HANDLER_CLEAR_OBJECT:
        object_clear(r->arg_a);
        record_if_marked(r);
        break;
    case HANDLER_SPAWN_IF_OTHER:
        at = &g.objects[r->slot];
        if (at->kind == 0 || at->event_id != r->event)
            place_object(r);
        break;
    case HANDLER_CALL:
        fprintf(stderr, "rondo: a stream record calls overlay code ($%02X%02X): not converted yet\n", r->arg_b, r->arg_a);
        record_if_marked(r);
        break;
    default:
        fprintf(stderr, "rondo: a stream record names handler %u, which the stream's table does not have\n", r->handler);
        break;
    }
}

/* |position - walk| as a 16-bit distance (StreamDistance). */
static uint16_t distance(uint16_t position, uint16_t walk)
{
    return position >= walk ? (uint16_t)(position - walk) : (uint16_t)(walk - position);
}

/*
 * @routine 0046:6CC StreamWalkForward
 * WHAT IT DOES: Walks the stream forward from the record it stands on: acts on each record whose distance from the walk's
 * position is under the range, skips those behind it, stops at the first too far ahead or at the end mark, where the stream
 * position stays on the last real record.
 * WAITS: it can wait where a handler's code does.
 */
static void walk_forward(uint16_t walk, uint8_t range)
{
    for (;;) {
        StreamRecord r = stream_record(g.level_stream);
        uint16_t gap = distance(r.position, walk);

        if (gap < range) {                      /* the distance's high byte is zero and its low byte under the range */
            run_record(&r);
        } else {
            if (r.position == END_MARK) {
                g.level_stream = (uint16_t)(g.level_stream - RECORD_BYTES);
                return;
            }
            if (r.position >= walk)
                return;
        }
        g.level_stream = (uint16_t)(g.level_stream + RECORD_BYTES);
    }
}

/*
 * @routine 0046:744 StreamWalkBack
 * WHAT IT DOES: Walks the stream backward from the record it stands on, as StreamWalkForward does forward: acts on records in
 * range, stops at the first record behind the walk's position, at the end mark (the position then goes one record on), or
 * before the stream's start, where a record's position has its top bit set (the position stays).
 * WAITS: it can wait where a handler's code does.
 */
static void walk_back(uint16_t walk, uint8_t range)
{
    for (;;) {
        StreamRecord r = stream_record(g.level_stream);
        uint16_t gap = distance(r.position, walk);
        uint16_t before;

        if (gap < range) {
            run_record(&r);
        } else {
            if (r.position == END_MARK) {
                g.level_stream = (uint16_t)(g.level_stream + RECORD_BYTES);
                return;
            }
            if (r.position < walk)
                return;
        }
        before = (uint16_t)(g.level_stream - RECORD_BYTES);
        if (stream_record(before).position & 0x8000u)
            return;
        g.level_stream = before;
    }
}

/*
 * @routine 0046:5E7 StreamWalkLines
 * WHAT IT DOES: Walks the stream line by line across a span, a walk at every step: forward or back by the step's sign, with
 * a range of 1, the walk's position moving by the step each line, for `lines` lines.
 * WAITS: it can wait where a handler's code does.
 */
static void walk_lines(uint16_t walk, uint16_t step, uint16_t lines)
{
    do {
        if (step & 0x80)
            walk_back(walk, 1);
        else
            walk_forward(walk, 1);
        walk = (uint16_t)(walk + step);
        lines--;
    } while (lines != 0);
}

/*
 * @routine 0046:53E StreamFullWalk
 * WHAT IT DOES: Walks the stream across the screen and back when a level section is entered, so everything that belongs on
 * screen comes into being, with the full-walk flag up for handlers that act only then: a forward walk of $141 lines and a
 * backward walk of $41 from the scroll on the axis the level runs along.
 * WAITS: it can wait where a handler's code does.
 */
void object_stream_full_walk(void)
{
    Axis a = level_axis_scroll();
    uint16_t scroll = (uint16_t)(a.low | a.screen << 8);

    g.level_full_walk = 1;
    walk_lines(scroll, 0x0001, WALK_FULL_AHEAD);
    walk_lines(scroll, 0xFFFF, WALK_FULL_BEHIND);
    g.level_full_walk = 0;
}

/*
 * @routine 0046:62E StreamScrollStep
 * @routine 0046:664 StreamEdgeRight
 * @routine 0046:67B StreamEdgeLeft
 * @routine 0046:698 StreamEdgeDown
 * @routine 0046:6AF StreamEdgeUp
 * WHAT IT DOES: Each frame, walks the stream at whichever screen edge the scroll moved toward along the level's axis; no
 * speed, nothing. Right and down: from the scroll plus $140, the speed as the range, forward. Left and up: from the scroll
 * less $40, the speed negated as the range, back, unless that lies before the level's start.
 * WAITS: it can wait where a handler's code does.
 */
void object_stream_scroll_step(void)
{
    Axis a = level_axis_scroll();
    uint16_t scroll = (uint16_t)(a.low | a.screen << 8);

    if (a.speed == 0)
        return;
    if ((a.speed & 0x80) == 0) {
        walk_forward((uint16_t)(scroll + EDGE_AHEAD), a.speed);
    } else {
        uint16_t edge = (uint16_t)(scroll - EDGE_BEHIND);

        if (edge & 0x8000u)
            return;
        walk_back(edge, (uint8_t)(0u - a.speed));
    }
}

/*
 * @routine 024E:25F SetUpStageObjects (its record part: the section's stream position, axis and event flags)
 * WHAT IT DOES: Places the stream at the section's record: the position the record names, the axis, and the event flags
 * cleared when the record says so. The stage start then walks it (object_stream_full_walk).
 * WAITS: no.
 */
void object_stream_section(unsigned section)
{
    StreamSection s = stream_section(section);

    g.level_stream = s.pointer;
    g.level_axis = s.axis;
    if (s.clear_event_flags)
        for (unsigned i = 0; i < sizeof g.event_flags; i++)
            g.event_flags[i] = 0;
}
