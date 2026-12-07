/*
 * stream.c: the level's object stream (src/rondo/object/stream.c): records sorted by position along the level, walked forward
 * and back as the screen scrolls, each acted on as it comes into range. The position the stream stands on is
 * g.level_stream (the index of a record in the section's records, read through data/object_tables.h; the original held the record's
 * address in the stream's banks, a record ten bytes on). The section is stream_section_number.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "object/object.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "system/progress.h"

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

/* The section the stream is walked in: its records are g.level_stream's index's. */
static unsigned stream_section_number;
STATE_KEEP(stream_section_number);

/* The record at the stream's index. The walks stay on the section's records, its end mark included (the end mark is where they turn
   back); a step onto a record after the end mark is one the walks do not make (a record whose position is within the range of the
   level's end could only be the end mark, and a walk back starts on a real record), and the original read the bytes after it. */
static const StreamRecord *record_at(unsigned index)
{
    StreamSection s = stream_section(stream_section_number);

    if (index >= s.count) {
        fprintf(stderr, "rondo: the object stream of section %u has no record %u (it ends at %u)\n", stream_section_number, index,
                s.count);
        exit(1);
    }
    return &s.records[index];
}

/* A section the stage has no stream for (the table's filler record, pointer $FFFF, which the generator keeps as no records): the
   original's walks over it read machine registers and place nothing (tools/tablegen/gen_object.c, sections), so the walks here do
   nothing. */
static bool section_has_records(void)
{
    return stream_section(stream_section_number).count != 0;
}

/* The scroll along the level's axis (the level position) and the speed this frame. */
typedef struct Axis {
    uint16_t scroll;
    int8_t speed;
} Axis;

static Axis level_axis_scroll(void)
{
    Axis a;

    if (g.level_axis == AXIS_VERTICAL) {
        a.scroll = scroll_level_y(0);
        a.speed = g.speed_y[0];
    } else {
        a.scroll = scroll_level_x(0);
        a.speed = g.speed_x[0];
    }
    return a;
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
    uint16_t scroll_x, scroll_y;

    object_clear(r->slot);
    o = &g.objects[r->slot];
    o->kind = r->kind;
    scroll_x = scroll_level_x(0);
    if (g.level_axis != AXIS_VERTICAL) {
        uint16_t across = (uint16_t)(r->across - scroll_y_offset_level());

        if (g.level_axis != AXIS_HEIGHT_FIXED)
            across = (uint16_t)(across - scroll_px_in_screen_signed(g.scroll_y[0]));
        object_set_px_x(o, (uint16_t)(r->position - scroll_x));
        object_set_px_y(o, across);
    } else {
        scroll_y = scroll_level_y(0);
        object_set_px_y(o, (uint16_t)(r->position - scroll_y));
        object_set_px_x(o, (uint16_t)(r->across - scroll_x));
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
 * @routine 0047:08A StreamSpawnEnd
 * @routine 0047:0E3 JumpThroughRecord
 * WHAT IT DOES: Acts on the record, unless its event has already happened (its bit in the event flags). The handler picks the
 * action: 0 puts the object in the record's slot if the slot is empty; 1 starts a script slot (script, slot from the
 * arguments); 2 starts a list channel as kind 2, only during a full walk; 3 starts one as kind 3; 4 empties the object slot the
 * first argument names; 5 puts the object in unless the slot already holds the object of this same event; 6 calls the code
 * the arguments point to. Handlers 1 to 4 and 6 then mark the event when the record asks.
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
        script_slot_start(r->target, 1, r->number);
        record_if_marked(r);
        break;
    case HANDLER_START_LIST_KIND2:
        if (g.level_full_walk) {
            list_channel_start(r->target, LIST_KIND_ONCE, r->number);
            record_if_marked(r);
        }
        break;
    case HANDLER_START_LIST_KIND3:
        list_channel_start(r->target, LIST_KIND_COPIES, r->number);
        record_if_marked(r);
        break;
    case HANDLER_CLEAR_OBJECT:
        object_clear(r->number);
        record_if_marked(r);
        break;
    case HANDLER_SPAWN_IF_OTHER:
        at = &g.objects[r->slot];
        if (at->kind == 0 || at->event_id != r->event)
            place_object(r);
        break;
    case HANDLER_CALL:
        switch (r->call) {
        case STREAM_CALL_SOUND_58: sound_play(0x58); break;    /* @routine 1018:4D7 PlaySound58A */
        case STREAM_CALL_MUSIC_FADE: sound_fade_music(); break;
        case STREAM_CALL_RASTER_STAGE_1: g.raster_stage = 1; break;    /* @routine 0938:7F2 SelectRasterStage1 */
        case STREAM_CALL_FIELD92_1: g.boss_beaten = 1; break;
        case STREAM_CALL_PLAYER_HITBOX_ON: g.objects[0].hitbox_on = 1; break;
        case STREAM_CALL_MARIA_NUDGE_41:
            if (g.character != 0)
                object_add_px_x_in_screen(&g.objects[0x41], 8);
            break;
        case STREAM_CALL_UNKNOWN:       /* no record of handler 6 in the generated sections carries it */
            fprintf(stderr, "rondo: run_record: a stream record of handler 6 names no call\n");
            exit(1);
        default:
            fprintf(stderr, "rondo: run_record: stream call %u is past the last (%u)\n", (unsigned)r->call,
                    (unsigned)STREAM_CALL_MARIA_NUDGE_41);
            exit(1);
        }
        record_if_marked(r);
        break;
    default:                            /* the reference's table has the seven handlers 0 to 6; past it the bytes after it run (RunStreamRecord's default) */
        fprintf(stderr, "rondo: run_record: a stream record names handler %u (the table has 0 to 6)\n", r->handler);
        exit(1);
    }
}

/* |position - walk| as a 16-bit distance (StreamDistance).
   @routine 0046:723 StreamDistance */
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
    if (!section_has_records())
        return;
    for (;;) {
        StreamRecord r = *record_at(g.level_stream);
        uint16_t gap = distance(r.position, walk);

        if (gap < range) {                      /* the distance's high byte is zero and its low byte under the range */
            run_record(&r);
        } else {
            if (r.position == END_MARK) {
                g.level_stream = (uint16_t)(g.level_stream - 1u);
                return;
            }
            if (r.position >= walk)
                return;
        }
        g.level_stream = (uint16_t)(g.level_stream + 1u);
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
    if (!section_has_records())
        return;
    for (;;) {
        StreamRecord r = *record_at(g.level_stream);
        uint16_t gap = distance(r.position, walk);
        uint16_t before;
        int16_t previous;

        if (gap < range) {
            run_record(&r);
        } else {
            if (r.position == END_MARK) {
                g.level_stream = (uint16_t)(g.level_stream + 1u);
                return;
            }
            if (r.position < walk)
                return;
        }
        /* Before the section's first record lies the previous stream's end mark, whose position has the top bit set (tools/tablegen
           gen_object.c checks it for every section): the walk stops there with the position where it is. */
        if (g.level_stream == 0)
            return;
        before = (uint16_t)(g.level_stream - 1u);
        previous = (int16_t)record_at(before)->position;
        if (previous < 0)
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
static void walk_lines(uint16_t walk, bool back, uint16_t lines)
{
    do {
        if (back) {
            walk_back(walk, 1);
            walk = (uint16_t)(walk - 1u);
        } else {
            walk_forward(walk, 1);
            walk = (uint16_t)(walk + 1u);
        }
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
    uint16_t scroll = level_axis_scroll().scroll;

    g.level_full_walk = 1;
    walk_lines(scroll, false, WALK_FULL_AHEAD);
    walk_lines(scroll, true, WALK_FULL_BEHIND);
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
    uint16_t scroll = a.scroll;

    if (a.speed == 0)
        return;
    if (a.speed >= 0) {
        walk_forward((uint16_t)(scroll + EDGE_AHEAD), a.speed);
    } else {
        int16_t edge = (int16_t)(scroll - EDGE_BEHIND);

        if (edge < 0)
            return;
        walk_back((uint16_t)edge, (uint8_t)-a.speed);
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

    stream_section_number = section;
    g.level_stream = 0;
    g.level_axis = s.axis;
    if (s.clear_event_flags)
        for (unsigned i = 0; i < sizeof g.event_flags; i++)
            g.event_flags[i] = 0;
}
