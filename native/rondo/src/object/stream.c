/*
 * stream.c: the level's object stream (src/rondo/object/stream.c): records sorted by position along the level, walked forward
 * and back as the screen scrolls, each acted on as it comes into range. The position the stream stands on is
 * g.level_stream (the index of a record in the section's records, read through data/object_tables.h; the original held the record's
 * address in the stream's banks, a record ten bytes on). The section is stream_section_number.
 */
#include <stdbool.h>

#include "audio/audio.h"
#include "data/object_tables.h"
#include "object/object.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/progress.h"
#include "video/view.h"
#include "world/place.h"
#include "world/world.h"

#define AXIS_VERTICAL 1u                /* level_axis: the level runs vertically */
#define AXIS_HEIGHT_FIXED 2u            /* level_axis: horizontal, and its height is fixed */
#define NUDGED_PLACE 0x41u              /* stage $0E: the place of the object its stream moves on for Maria */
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

    if (index >= s.count) {     /* the end mark, where the walks turn back (they walk only a section with records) */
        fault("record_at", "stream record", index, s.count);
        return &s.records[s.count - 1u];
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
/* The scroll along X as the stream and the objects' places go by it: in a joined map the camera may stand left of the room's start. */
static uint16_t stream_scroll_x(void)
{
    return world_joined() ? (uint16_t)world_level_x(scroll_level_x(0)) : scroll_level_x(0);
}

#define FAR_LAYERS 3                    /* the scroll entries that are each half as fast as the one before (system/stage_camera_modes.c) */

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
        a.scroll = stream_scroll_x();
        a.speed = g.speed_x[0];
    }
    return a;
}

/* How far along the screen the record's object stands. What is of the far scenery goes at that scenery's pace, half as fast for each layer
   further back: a picture that is wider than the original's sees it earlier, and nearer by all that it is slower. It is told as the layer's own
   scroll is, dot for dot: what stands there is one picture with the background it is before. */
static int along_screen(const StreamRecord *r, int scroll)
{
    int along = (int)r->position - scroll, band = r->flags & OBJ_SCROLL_BAND_MASK, first = VIEW_SCREEN_WIDTH + VIEW_REACH;

    if (!world_joined() || band > FAR_LAYERS || along <= first)
        return along;
    return first + (((int)r->position - first) >> band) - (scroll >> band);
}

/*
 * @routine 0047:004 StreamPlaceObject
 * WHAT IT DOES: Fills a slot from the record: the slot is emptied, given its kind, its place less the scroll on the axis the
 * level runs along (the record's position along it, and its two arguments across it), and the record's start argument, flags
 * and event id. On a level of fixed height the across place keeps the scroll's offset only; else the scroll's across
 * position comes off as well.
 * WAITS: no.
 */
static void place_object(const StreamRecord *r, unsigned slot)
{
    Object *o;
    uint16_t scroll_x, scroll_y;

    if (!world_room_has(g.level_axis == AXIS_VERTICAL ? r->across : r->position))      /* another room's of the same stretch of level */
        return;
    object_clear(slot);
    o = &g.objects[slot];
    o->kind = r->kind;
    scroll_x = stream_scroll_x();
    if (g.level_axis != AXIS_VERTICAL) {
        uint16_t across = (uint16_t)(r->across - scroll_y_offset_level());

        if (g.level_axis != AXIS_HEIGHT_FIXED)
            across = (uint16_t)(across - scroll_px_in_screen_signed(g.scroll_y[0]));
        object_set_px_x(o, (uint16_t)along_screen(r, (int16_t)scroll_x));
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

static bool window_changed;             /* only what stands in the level is placed: what the walk starts has begun already */

#define SLOTS_ALIKE 16u                 /* the slots come in sixteens, by what they are for */
#define KIND_PAIRED 0x24u               /* this one keeps a second object two slots on */

/* Whether nothing is in the slot, nor where the kind keeps its second object. */
static bool slot_free(unsigned slot, uint8_t kind)
{
    return g.objects[slot].kind == 0 && ((kind & 0x7Fu) != KIND_PAIRED || g.objects[slot + 2u].kind == 0);
}

/* The record's object in a joined map: it is there once, and where the slot it is to have is still that of one that the original would have
   let go by now, it has another of the same sixteen. */
static void place_in_map(const StreamRecord *r)
{
    unsigned first = r->slot / SLOTS_ALIKE * SLOTS_ALIKE;

    for (unsigned slot = OBJECT_FIRST_ENEMY; slot < OBJECT_END_ENEMY; slot++)
        if (g.objects[slot].kind != 0 && g.objects[slot].event_id == r->event && g.objects[slot].kind == r->kind)
            return;
    if (g.objects[r->slot].kind == 0) {
        place_object(r, r->slot);
        return;
    }
    for (unsigned slot = first + SLOTS_ALIKE - 3u; slot >= first && slot >= OBJECT_FIRST_ENEMY; slot--)
        if (slot_free(slot, r->kind)) {
            place_object(r, slot);
            return;
        }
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
    if (world_joined() && (r->handler == HANDLER_SPAWN_IF_FREE || r->handler == HANDLER_SPAWN_IF_OTHER)) {
        place_in_map(r);
        return;
    }
    if (window_changed && r->handler != HANDLER_SPAWN_IF_FREE && r->handler != HANDLER_SPAWN_IF_OTHER)
        return;
    switch (r->handler) {
    case HANDLER_SPAWN_IF_FREE:
        if (g.objects[r->slot].kind == 0)
            place_object(r, r->slot);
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
            place_object(r, r->slot);
        break;
    case HANDLER_CALL:
        switch (r->call) {
        case STREAM_CALL_SOUND_58: sound_play(0x58); break;    /* @routine 1018:4D7 PlaySound58A */
        case STREAM_CALL_MUSIC_FADE: sound_fade_music(); break;
        case STREAM_CALL_RASTER_STAGE_1: g.raster_stage = 1; break;    /* @routine 0938:7F2 SelectRasterStage1 */
        case STREAM_CALL_FIELD92_1: g.boss_beaten = 1; break;
        case STREAM_CALL_PLAYER_HITBOX_ON: the_player()->hitbox_on = 1; break;
        case STREAM_CALL_MARIA_NUDGE_41:
            if (g.character != 0)
                object_add_px_x_in_screen(&g.objects[NUDGED_PLACE], 8);
            break;
        case STREAM_CALL_UNKNOWN:       /* no record of handler 6 in the generated sections carries it */
            fault("run_record", "stream call (none named)", r->call, STREAM_CALL_MARIA_NUDGE_41 + 1u);
            return;
        default:
            fault("run_record", "stream call", r->call, STREAM_CALL_MARIA_NUDGE_41 + 1u);
            return;
        }
        record_if_marked(r);
        break;
    default:                            /* the reference's table has the seven handlers 0 to 6; past it the bytes after it run (RunStreamRecord's default) */
        fault("run_record", "handler", r->handler, 7);
        break;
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

static unsigned reach_walked;           /* how far outside the screen the room's objects are in play */
STATE_KEEP(reach_walked);

/* Down a high level the picture is never larger than the original's. */
static unsigned reach_now(void)
{
    return g.level_axis == AXIS_VERTICAL ? VIEW_REACH : (unsigned)view_reach();
}

#define KIND_PICTURE 0xA0u              /* it only stands there, a picture: nothing begins with it */

/* What of the far scenery the picture sees already, though the level is not yet come to its place: a wide picture sees far ahead there. */
static void far_scenery_comes(int scroll)
{
    int edge = VIEW_SCREEN_WIDTH + (int)reach_now();

    if (g.level_axis == AXIS_VERTICAL || !section_has_records())
        return;
    for (unsigned i = 0; record_at(i)->position != END_MARK; i++) {
        const StreamRecord *r = record_at(i);
        int band = r->flags & OBJ_SCROLL_BAND_MASK;

        if (band != 0 && band <= FAR_LAYERS && r->kind == KIND_PICTURE
            && (r->handler == HANDLER_SPAWN_IF_FREE || r->handler == HANDLER_SPAWN_IF_OTHER) && (int)r->position - scroll > edge
            && along_screen(r, scroll) <= edge)
            run_record(r);
    }
}

/* The full walk of a joined map's room: over all that the picture reaches of it, and nothing before its start. */
static void walk_window(int scroll)
{
    int first = scroll < 0 ? 0 : scroll, last = scroll + VIEW_SCREEN_WIDTH + (int)reach_now(), before = scroll - (int)reach_now();

    reach_walked = reach_now();
    if (last >= first)
        walk_lines((uint16_t)first, false, (uint16_t)(last - first + 1));
    if (first > 0)
        walk_lines((uint16_t)first, true, (uint16_t)(first - (before < 0 ? 0 : before) + 1));
    if (before < 0)
        g.level_stream = 0;             /* the first of it is what comes next from the left */
    far_scenery_comes(scroll);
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
    if (world_joined()) {
        walk_window((int16_t)scroll);
    } else {
        walk_lines(scroll, false, WALK_FULL_AHEAD);
        walk_lines(scroll, true, WALK_FULL_BEHIND);
    }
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

    if (world_joined() && reach_walked != reach_now()) {        /* the window has another shape: what it shows more of has what belongs there */
        window_changed = true;
        walk_window((int16_t)scroll);
        window_changed = false;
    }
    if (a.speed == 0)
        return;
    if (world_joined())
        far_scenery_comes((int16_t)scroll);
    if (a.speed >= 0) {
        int16_t edge = (int16_t)(scroll + VIEW_SCREEN_WIDTH + reach_now());

        if (world_joined() && edge < 0)         /* all of the picture is before the level's start */
            return;
        walk_forward((uint16_t)edge, a.speed);
    } else {
        int16_t edge = (int16_t)(scroll - reach_now());

        if (edge < 0) {
            if (world_joined())
                g.level_stream = 0;
            return;
        }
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

/* What of this is a room's own (world/place.h). */
void stream_place_parts(void)
{
    place_part(&stream_section_number, sizeof stream_section_number);
    place_part(&reach_walked, sizeof reach_walked);
}
