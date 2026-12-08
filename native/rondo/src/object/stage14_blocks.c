/*
 * stage14_blocks.c: zStage 14's sinking blocks, lifts and small objects of the middle of the overlay (the objects' overlay at sector
 * 1619, kinds $21, $22, $3F, $40, $42, $45, $4E, $4F, $53 and $55), written from the reference C (src/rondo: stage0e_objects_c.c,
 * jump_tables_b.c, calls_b3.c, calls_b7.c, calls_b8.c, calls_b17.c, calls_b23.c, calls_b25.c, calls_b33.c, calls_b34.c, calls_b35.c,
 * calls_b37.c, calls_b38.c, calls_b41.c, enemies_l8_st26.c).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage14_tables.h"
#include "math/math.h"
#include "object/stage14.h"
#include "object/terrain_grid.h"
#include "player/player.h"
#include "system/channels.h"
#include "system/progress.h"
#include "system/save.h"
#include "system/tile_script.h"
#include "video/video.h"

#define FIRST_SLOT_30 0x30u
#define END_SLOT_30 0x40u
#define BLOCK_MAP_ROW 16u               /* the original's video memory word $0400: the map's row 16, 64 entries a row */
#define BLOCK_MAP_ROWS 4u
#define BLOCK_MAP_COLUMNS 4u
#define BLOCK_PICK_MASK 0x0Fu
#define BLOCK_PICK_BASE 5u
#define BLANK_ENTRY_ATTR 0x01           /* tile $0110: the blank tile */
#define BLANK_ENTRY_TILE 0x10
#define COLUMN_LEFT_EDGE 0xFF80u        /* the column is drawn once its X is off the left edge: screen $FF with bit 7 of its low byte set */
#define PARTNER_BOXES 8u                /* the partner box table's entries ($C8B5, then a pointer word) */
#define BLOCK_HEIGHTS 5u                /* the shed heights' entries ($CBD4, then code) */

static void stop(const char *where, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: stage14_blocks.c %s: %u is past the %u entries of the table\n", where, value, limit);
    exit(1);
}

/* Kind $21's own state: a column of four blocks (kinds $21 and $A1 in four slots) that sinks one after the other. */
typedef OBJECT_OWN_VIEW {
    uint8_t picture;                    /* its place in the column (0 to 3) */
    int8_t count;                       /* the count that goes down through 0 in states 2 and 5 (and its 0 / 1 flag in state 3) */
    uint8_t clock;                      /* the frames counted up in states 4 and 6 */
    uint8_t argument;                   /* its start argument as it was given (its low nibble kept in the start argument) */
    uint8_t started;                    /* 1 once its first frames have run */
    uint8_t drawn;                      /* 1 once its column has been drawn in this life (the original's mark $13 in the column's first cell) */
} Stage14BlockOwn;
OBJECT_OWN_FITS(Stage14BlockOwn);

static Stage14BlockOwn *block_own(unsigned slot)
{
    return OBJECT_OWN(Stage14BlockOwn, &g.objects[slot]);
}

/* The map cell of its four-by-four picture: its start argument picks the column (4 wide each, from 5 down), the picture starts at
   row 16 (@routine 161E:5A9 VramWriteByArg161E, 161E:5AE VramReadByArg161E: the video memory address from $0400 by the start argument). */
static MapPlace block_cell(unsigned slot, unsigned row, unsigned across)
{
    MapPlace at = { (((BLOCK_PICK_BASE - g.objects[slot].start_arg) & BLOCK_PICK_MASK) * BLOCK_MAP_COLUMNS) + across, BLOCK_MAP_ROW + row };

    return at;
}

/* The block's own place in the world: its picture stands over it (the stream puts the object at the picture's foot: the records'
   Y is the row under the picture's four rows, its X inside its column). */
static void block_anchor(unsigned slot)
{
    const Object *o = &g.objects[slot];

    terrain_anchor_world(terrain_world_x(object_px_x_signed(o)), terrain_world_y(object_px_y_signed(o)));
}

/* @routine 161E:53C FillFourColumns161E: four rows of four cells of tile $0110 (blank). */
static void block_fill(unsigned slot)
{
    for (unsigned row = 0; row < BLOCK_MAP_ROWS; row++) {
        for (unsigned across = 0; across < BLOCK_MAP_COLUMNS; across++) {
            MapPlace at = block_cell(slot, row, across);

            block_anchor(slot);
            map_put(at.column, at.row, map_entry_of(BLANK_ENTRY_ATTR, BLANK_ENTRY_TILE));
            terrain_cell(at, stage14_blank_entry_kind());
        }
    }
    terrain_anchor_clear();
}

#define COLUMN_ATTR 0xB1                /* the palette $B and the tile's high bits 1 */

/*
 * @routine 161E:55A DrawColumnWhenReady161E
 * WHAT IT DOES: Once, while not yet drawn, and off the left edge of the first screen (X's screen $FF with bit 7 of its low byte set):
 * four rows of four cells of the picture its place 0 picks, tiles from the lists at $CDC5, $CDC9 and $CDD1, palette $B. The original
 * asks whether the column's first cell already holds the tile $13 (the first tile of every picture: the column list's row starts all
 * lead to its entry 0, $13; calls_b41.c:221-224), which only this column's draw puts there (the stage's own picture holds the blank
 * tile $110 at these cells, and the block's own blank fill the same). Here the fact is the block's own, set by the draw: a block that
 * lives again after the camera has painted its cells over draws again, as the original does when the mark is gone.
 * WAITS: no.
 */
static void block_draw_column(unsigned slot)
{
    const Object *o = &g.objects[slot];
    unsigned row = stage14_column_first(block_own(slot)->picture);

    if (block_own(slot)->drawn != 0)
        return;
    if (object_px_x(o) < COLUMN_LEFT_EDGE)
        return;
    block_own(slot)->drawn = 1;
    for (unsigned r = 0; r < BLOCK_MAP_ROWS; r++) {
        unsigned tile = stage14_column_row((uint8_t)(row + r));

        for (unsigned across = 0; across < BLOCK_MAP_COLUMNS; across++) {
            MapPlace at = block_cell(slot, r, across);

            block_anchor(slot);
            map_put(at.column, at.row, map_entry_of(COLUMN_ATTR, stage14_column_tile((uint8_t)(tile + across))));
            terrain_cell(at, stage14_column_tile_kind((uint8_t)(tile + across)));
        }
    }
    terrain_anchor_clear();
}

#define BLOCK_PIECES_FIRST_SLOT_STEP 1u
#define BLOCK_PIECE_KIND 0xA1
#define BLOCK_PIECES 3u
#define BLOCK_PIECE_SPACING 0x20
#define BLOCK_LAST_PICTURE 3
#define BLOCK_LAST_FRAME 4
#define BLOCK_SHED_KIND 0xA2
#define BLOCK_NEAR 0x24
#define BLOCK_COUNT_START 0x21
#define BLOCK_STATE_WAIT 1
#define BLOCK_STATE_COUNT 2
#define BLOCK_STATE_RECORD 3
#define BLOCK_STATE_SINK 4
#define BLOCK_STATE_SPAWN 5
#define BLOCK_STATE_SPAWN_SINK 6

/*
 * @routine 161E:33B LoadColumnOfFour161E
 * WHAT IT DOES: Kind $21, state 0. Its record; its start argument kept whole at place 3 and cut to its low nibble; its place 0 the low
 * two bits of that. The first of four (place 0 = 0) starts three more (kind $A1) in the slots after it, 32 pixels apart to the left, each
 * with the start argument one more than the one before's (as it was given). The fourth (place 0 = 3) shows frame 4.
 * WAITS: no.
 */
static void block_load(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14BlockOwn *own = block_own(slot);

    (void)object_load_record(slot);
    own->argument = o->start_arg;
    o->start_arg = (uint8_t)(o->start_arg & BLOCK_PICK_MASK);
    own->picture = (uint8_t)(o->start_arg & 0x03u);
    if (own->picture == 0) {
        for (unsigned to = slot + 1u; to <= slot + BLOCK_PIECES; to++) {
            Object *t = &g.objects[to];
            uint8_t next = (uint8_t)(block_own(to - 1u)->argument + 1u);

            object_clear(to);
            object_start_at_place(BLOCK_PIECE_KIND, slot, to);
            t->start_arg = next;
            block_own(to)->argument = next;
            object_set_px_x(t, (uint16_t)(object_px_x(&g.objects[to - 1u]) - BLOCK_PIECE_SPACING));
        }
    }
    if (own->picture != BLOCK_LAST_PICTURE)
        return;
    o->frame = BLOCK_LAST_FRAME;
}

/*
 * @routine 161E:38C WaitPlayerNearThenCount161E
 * WHAT IT DOES: Kind $21, state 1. It draws its column when ready; the third of the four (place 0 = 2), with the player under $24 away
 * along X: its count $21 and the next state.
 * WAITS: no.
 */
static void block_wait_player(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14BlockOwn *own = block_own(slot);

    block_draw_column(slot);
    if (own->picture != 2)
        return;
    if (object_distance_x(slot).distance < BLOCK_NEAR) {
        own->count = BLOCK_COUNT_START;
        o->state++;
    }
}

/*
 * @routine 161E:289 StartKindA2AtCountHeight161E
 * WHAT IT DOES: A kind $A2 started at its place in a free slot from $30, its Y low byte from the table at $CBD4 by its count over 8.
 * WAITS: no.
 */
static void block_shed(unsigned slot)
{
    int to = object_find_free(FIRST_SLOT_30, END_SLOT_30);

    if (to < 0)
        return;
    object_start_at_place(BLOCK_SHED_KIND, slot, (unsigned)to);
    if ((unsigned)(block_own(slot)->count >> 3) >= BLOCK_HEIGHTS)
        stop("shed height by its count", (unsigned)(block_own(slot)->count >> 3), BLOCK_HEIGHTS);
    object_set_px_y_in_screen(&g.objects[to], stage14_block_height((unsigned)(block_own(slot)->count >> 3)));    /* y_lo alone (stage0e_objects_c.c:1313) */
}

/*
 * @routine 161E:3A6 CountDownThenSpreadStates161E
 * WHAT IT DOES: Kind $21, state 2. Its count goes down; on each 8th count of it block_shed; when it runs out the four blocks take their
 * states: this one and the slot two before it state 3 (count 0), the slot before it state 4 (count 0), the slot after it state 5 (count
 * $40).
 * WAITS: no.
 */
static void block_count_down(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14BlockOwn *own = block_own(slot);

    own->count--;
    if (own->count >= 0) {
        if ((own->count & 0x07) != 0)
            return;
        block_shed(slot);
        return;
    }
    o->state = BLOCK_STATE_RECORD;
    g.objects[slot - 2u].state = BLOCK_STATE_RECORD;
    own->count = 0;
    block_own(slot - 2u)->count = 0;
    g.objects[slot - 1u].state = BLOCK_STATE_SINK;
    block_own(slot - 1u)->count = 0;
    g.objects[slot + 1u].state = BLOCK_STATE_SPAWN;
    block_own(slot + 1u)->count = 0x40;
}

/*
 * @routine 161E:3D9 RecordThenClear161E
 * WHAT IT DOES: Kind $21, state 3. The first frame only counts; the next records its event and it goes.
 * WAITS: no.
 */
static void block_record(unsigned slot)
{
    Stage14BlockOwn *own = block_own(slot);

    if (own->count == 0) {
        own->count++;
        return;
    }
    (void)record_object_event(slot);
    object_clear(slot);
}

#define SINK_PULL 0x0002u
#define SINK_FRAME_EVERY 0x3F
#define SINK_LIST_CHANNEL 1u
#define SINK_LIST_BASE 0x85
#define SINK_SOUND 0x86
#define SINK_Y_LOW 0x9A
#define SINK_ARG_NEGATIVE 0x80
#define SINK_BOX_SLOPED_DX 0x07
#define SINK_BOX_DX 0x04
#define SINK_LAST_FRAME 0x0B
#define SINK_MID_FRAME 0x0A
#define SINK_STEP_A 0x04
#define SINK_STEP_B 0x18
#define PUSH_SIDE_BITS 0xF9u            /* player_push without its bits 1 and 2 */

/* How many times 5 can be taken away from `rest` (stage0e_objects_c.c:233-245: the original's loop of borrowing subtracts, whose first
   take borrows 1 when its carry is clear: the caller gives the value less that borrow). The loop takes 5 while the value is 5 or more, so
   the count is rest / 5 for a rest of 0 or more; a rest of -1 (value 0 with the borrow) takes none. */
static uint8_t fifths(int rest)
{
    return rest >= 5 ? (uint8_t)(rest / 5) : 0;
}

/* The player's hold the block lets go of: his push without its side bits and no depth. */
static void block_release_sides(void)
{
    g.player_push &= PUSH_SIDE_BITS;
    g.player_push_depth = 0;
}

/*
 * @routine 161E:3E8 SinkAsSlopedBlock161E
 * WHAT IT DOES: Kind $21, state 4. On its first frames (while its place 4 is 0): with its count 0 its Y low is $9A, it moves 1 left, its
 * frame is 9, list $85 plus bits 2 and 3 of its start argument starts on list channel 1, sound $86, and with its place 3 negative the
 * backup file's bytes $6B to $6E are cleared; with its count 1 its place 4 counts on. Each frame: its count on; $02 more on its Y speed
 * and its move down; every 64th count its frame on (at $0A its Y low 4 more, at $0B $18 more); past frame $0B it goes. As a block the
 * player can stand on, its height following its distance from the player by a slope its frame sets (a step at frame $0B, a ramp at $0A and a
 * gentler one before), with the player's side push let go.
 * WAITS: no.
 */
static void block_sink(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14BlockOwn *own = block_own(slot);
    uint8_t width, height;
    bool left_of_him;
    unsigned away;

    if (own->started == 0) {
        if (own->clock == 0) {
            object_set_px_y_in_screen(o, SINK_Y_LOW);       /* y_lo alone (stage0e_objects_c.c:1444) */
            object_add_px_x_in_screen(o, -1);               /* x_lo one down, in its screen (stage0e_objects_c.c:1445) */
            o->frame = 0x09;
            list_channel_anchor(SINK_LIST_CHANNEL, terrain_world_x(object_px_x_signed(o)), terrain_world_y(object_px_y_signed(o)));
            list_channel_start(SINK_LIST_CHANNEL, LIST_KIND_ONCE, (uint8_t)(((o->start_arg >> 2) & 0x03u) + SINK_LIST_BASE));
            sound_play(SINK_SOUND);
            if ((own->argument & SINK_ARG_NEGATIVE) != 0) {
                {
                    static const uint8_t cleared[4] = { 0, 0, 0, 0 };

                    terrain_rewrite(TERRAIN_REWRITE_STAGE14_BLOCKS, cleared, sizeof cleared);   /* the attribute buffer's bytes $6B to $6E */
                }
            }
        }
        if (own->clock == 1)
            own->started++;
    }
    own->clock++;
    o->vy = (int16_t)((uint16_t)o->vy + SINK_PULL);
    object_apply_velocity_y(slot);
    if ((own->clock & SINK_FRAME_EVERY) == 0) {
        o->frame++;
        if (o->frame == SINK_MID_FRAME)
            object_add_px_y_in_screen(o, SINK_STEP_A);      /* y_lo alone (stage0e_objects_c.c:1472-1474) */
        else if (o->frame == SINK_LAST_FRAME)
            object_add_px_y_in_screen(o, SINK_STEP_B);
    }
    away = object_distance_x(slot).distance;
    left_of_him = object_left_of_player(slot) != 0;
    if (o->frame > SINK_LAST_FRAME) {
        object_clear(slot);
        return;
    }
    if (o->frame == SINK_LAST_FRAME) {
        int offset;

        o->hitbox_dx = SINK_BOX_SLOPED_DX;
        if (left_of_him) {
            offset = -(int)away;
        } else {
            /* The original takes the byte 0x2C - away from 0x16 up: from 0x16 to 0x2C that is 0x2C - away, and past 0x2C it wraps to
               0x12C - away, which is at least 0x2D; every value of 8 or more then becomes 8 below, so the wrapped values are 8. */
            if (away >= 0x16)
                away = away <= 0x2C ? 0x2C - away : 0x08;
            if (away >= 0x08)
                away = 0x08;
            offset = (int)away;
        }
        height = (uint8_t)(offset + 0x3D);
        width = 0x36;
    } else if (o->frame == SINK_MID_FRAME) {
        int offset, sum;

        o->hitbox_dx = SINK_BOX_SLOPED_DX;
        if (away >= 0x20)
            away = 0x20;
        offset = left_of_him ? -(int)away : (int)away;
        sum = offset + 0x3D;        /* away is at most $20 here, so this is $1D to $5D: under $80, the doubled byte's shift carry is clear and the divide's borrow is 1 */
        height = (uint8_t)(fifths(sum * 2 - 1) + 0x0E);
        width = 0x36;
    } else {
        unsigned place, sum;

        o->hitbox_dx = SINK_BOX_DX;
        /* The mirrored distance is 0x100 - away (0 stays 0), added to 0x3C as the whole sum. The original's add carry is set exactly when the
           sum is 0x100 or more, and that carry goes into the divide: set, the divide starts from the sum less 0x100 with no borrow; clear, from
           the sum with the borrow of 1. */
        place = (left_of_him && away != 0) ? 0x100u - away : away;
        sum = place + 0x3Cu;
        height = (uint8_t)(fifths(sum >= 0x100u ? (int)(sum - 0x100u) : (int)sum - 1) + 0x1B);
        width = 0x38;
    }
    (void)object_contact_with_player(slot, width, height);
    block_release_sides();
}

/*
 * @routine 161E:277 CountDownSpawning161E
 * @routine 161E:2A3 Frame5NextState161E
 * WHAT IT DOES: Kind $21, state 5. Its count goes down; when it passes 0 its frame is 5, the state goes on and its count is 0; from $20
 * down, on each 8th count, block_shed.
 * WAITS: no.
 */
static void block_spawn(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14BlockOwn *own = block_own(slot);

    own->count--;
    if (own->count < 0) {
        o->frame = 5;
        o->state++;
        own->count = 0;
        return;
    }
    if (own->count >= 0x21 || (own->count & 0x07) != 0)
        return;
    block_shed(slot);
}

#define SPAWN_SINK_PULL 0x0002u
#define SPAWN_SINK_FRAME_EVERY 0x3F
#define SPAWN_SINK_LAST_FRAME 0x08
#define SPAWN_SINK_WIDTH 0x19
#define SPAWN_SINK_HEIGHT 0x36
#define SPAWN_SHED_ACROSS 0x08
#define SPAWN_SHED_DOWN 0x18

/*
 * @routine 161E:2AF SinkSpawningKindA2_161E
 * WHAT IT DOES: Kind $21, state 6. With its count 0 its picture is blanked (four rows of four cells of tile $0110). Each frame: $02 more
 * on its Y speed and its move down; its count on; every 64th count its frame on to at most 7; a block $19 wide and $36 high the player can
 * stand on; on each 8th count, with a free slot from $30, a kind $A2 at its place, 8 to $17 across and $18 to $27 down at random; it goes
 * once its Y's screen is not 0.
 * WAITS: no.
 */
static void block_spawn_sink(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14BlockOwn *own = block_own(slot);

    if (own->clock == 0)
        block_fill(slot);
    o->vy = (int16_t)((uint16_t)o->vy + SPAWN_SINK_PULL);
    object_apply_velocity_y(slot);
    own->clock++;
    if ((own->clock & SPAWN_SINK_FRAME_EVERY) == 0) {
        o->frame++;
        if (o->frame == SPAWN_SINK_LAST_FRAME)
            o->frame--;
    }
    (void)object_contact_with_player(slot, SPAWN_SINK_WIDTH, SPAWN_SINK_HEIGHT);
    if ((own->clock & 0x07u) == 0) {
        int to = object_find_free(FIRST_SLOT_30, END_SLOT_30);

        if (to >= 0) {
            Object *t = &g.objects[to];
            uint8_t across, down;

            object_start_at_place(BLOCK_SHED_KIND, slot, (unsigned)to);
            across = (uint8_t)((next_random(&g.random) & 0x0Fu) + SPAWN_SHED_ACROSS);
            down = (uint8_t)((next_random(&g.random) & 0x0Fu) + SPAWN_SHED_DOWN);
            object_set_px_x(t, (uint16_t)(object_px_x(t) + across));
            object_set_px_y(t, (uint16_t)(object_px_y(t) + down));
        }
    }
    if (object_px_y(o) >= 0x0100)       /* stage0e_objects_c.c:1385: the Y's screen byte not 0 */
        object_clear(slot);
}

/*
 * @routine 161E:257 JumpByStateTable161E257 (the table at $CA69: states 0 to 6)
 * WHAT IT DOES: Kind $21 (and $A1), a column of four blocks that sinks in turn: state 0 loads, 1 waits for the player, 2 counts down and
 * sheds pieces, 3 goes, 4 sinks as a sloped block, 5 and 6 sink shedding.
 * WAITS: no.
 */
void stage14_kind_21(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: block_load(slot); break;
    case BLOCK_STATE_WAIT: block_wait_player(slot); break;
    case BLOCK_STATE_COUNT: block_count_down(slot); break;
    case BLOCK_STATE_RECORD: block_record(slot); break;
    case BLOCK_STATE_SINK: block_sink(slot); break;
    case BLOCK_STATE_SPAWN: block_spawn(slot); break;
    case BLOCK_STATE_SPAWN_SINK: block_spawn_sink(slot); break;
    default:
        /* the state table at $CA69 holds 7 words, states 0 to 6; the next word is $10DE, which is not code */
        stop("kind $21 state", g.objects[slot].state, 7);
    }
}

#define RISER_SPRITE_SET 6
#define RISER_FRAME 0x0D

/*
 * @routine 161E:5E5 LoadThenListClear161E
 * WHAT IT DOES: Kind $22. State 0: its record, sprite set 6, frame $0D and its Y speed's high byte down one (rising). After that: its
 * move and its list at $CE0E; when the list ends it goes.
 * WAITS: no.
 */
void stage14_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = RISER_SPRITE_SET;
        o->frame = RISER_FRAME;
        o->vy = (int16_t)((uint16_t)o->vy - 0x100u);    /* the high byte one down, the low byte as it is: the 16-bit value less $100 */
        return;
    }
    object_apply_velocity(slot);
    if (object_play_list(slot, stage14_list(S14_LIST_RISER)) != FRAME_LIST_ENDED)
        return;
    object_clear(slot);
}

#define CRYSTAL_HIT 0x05
#define CRYSTAL_INVULN 0x10
#define CRYSTAL_BROKEN_FRAME 0x31
#define CRYSTAL_RESET_FRAME 0x36
#define CRYSTAL_SOUND 0x85
#define CRYSTAL_CELLS 7
#define CRYSTAL_ENTRY_ATTR 0x01         /* the cells' tile $0111 */
#define CRYSTAL_ENTRY_TILE 0x11
#define CRYSTAL_KIND 0xC0
#define CRYSTAL_SPRITE_SET 6
#define CRYSTAL_SCRIPT 0x0F

/* Kind $3F's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t cells;                      /* place 0 (work_d): pairs of cells drawn so far */
} Stage14CrystalOwn;
OBJECT_OWN_FITS(Stage14CrystalOwn);

/*
 * @routine 161E:799 HitCountdownThenTileRows161E
 * @routine 161F:03A StepList161F_03A (its list at $D045)
 * WHAT IT DOES: Kind $3F. State 0: its record. State 1: on a hit of exactly 5, $10 frames safe and its frame down one; at frame $31 sound
 * $85 and the next state; under $31 the frame goes back to $36. State 2: its list at $D045; on each new frame, a pair of map cells of tile
 * $0111 at the place the table at $D02C gives by its count (which counts on); after the 7th a kind $C0 (sprite set 6, frame $36) is started at
 * its place in a free slot from $30 and its frame is 0, the state goes on and tile script $0F of group 0 is drawn. Later states: that tile
 * script is drawn while its Y's screen is $FF with bit 7 of its low byte set.
 * WAITS: no.
 */
void stage14_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14CrystalOwn *own = OBJECT_OWN(Stage14CrystalOwn, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->state == 1) {
        if (o->hit_taken != CRYSTAL_HIT)
            return;
        o->invuln_timer = CRYSTAL_INVULN;
        o->frame--;
        if (o->frame == CRYSTAL_BROKEN_FRAME) {
            sound_play(CRYSTAL_SOUND);
            o->state++;
            return;
        }
        if (o->frame < CRYSTAL_BROKEN_FRAME)
            o->frame = CRYSTAL_RESET_FRAME;
        return;
    }
    if (o->state == 2) {
        if (object_play_list(slot, stage14_list(S14_LIST_CRYSTAL_UP)) != FRAME_CHANGED)
            return;
        if (own->cells != CRYSTAL_CELLS) {
            MapPlace place = stage14_crystal_place(own->cells);

            terrain_anchor_world(terrain_world_x(object_px_x_signed(o)), terrain_world_y(object_px_y_signed(o)));
            for (unsigned i = 0; i < 2; i++) {
                MapPlace at = map_place_after(place, i);

                map_put(at.column, at.row, map_entry_of(CRYSTAL_ENTRY_ATTR, CRYSTAL_ENTRY_TILE));
                terrain_cell(at, stage14_crystal_entry_kind());
            }
            terrain_anchor_clear();
            own->cells++;
            return;
        }
        {
            int to = object_find_free(FIRST_SLOT_30, END_SLOT_30);

            if (to >= 0) {
                object_start_at_place(CRYSTAL_KIND, slot, (unsigned)to);
                g.objects[to].sprite_set = CRYSTAL_SPRITE_SET;
                g.objects[to].frame = CRYSTAL_RESET_FRAME;
                o->frame = 0;
            }
        }
        o->state++;
    } else {
        if (object_px_y(o) < 0xFF80u)   /* stage0e_objects_c.c:1610-1613: the Y's screen byte $FF with bit 7 of its low byte set */
            return;
    }
    draw_tile_script(o, CRYSTAL_SCRIPT, 0);
}

#define FALL_SPRITE_SET 6
#define FALL_FRAME 0x36
#define FALL_VX_WHOLE (-2)
#define FALL_VY_WHOLE (-2)

/*
 * @routine 161E:773 LoadDriftOrFall161E
 * WHAT IT DOES: Kind $40. State 0: its record, sprite set 6, frame $36, speeds' high bytes $FE (up and left). After that: gravity, its
 * move and its list at $D045.
 * WAITS: no.
 */
void stage14_kind_40(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = FALL_SPRITE_SET;
        o->frame = FALL_FRAME;
        object_set_vx_whole(o, FALL_VX_WHOLE);      /* calls_b7.c:911-912: the high bytes alone */
        object_set_vy_whole(o, FALL_VY_WHOLE);
        return;
    }
    object_apply_gravity(slot);
    object_apply_velocity(slot);
    (void)object_play_list(slot, stage14_list(S14_LIST_CRYSTAL_UP));
}

/* Kind $42's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t side;                       /* 0 while it does not push; else 1 (right of him) or 2 (left of him): the push table's word */
} Stage14ConveyorOwn;
OBJECT_OWN_FITS(Stage14ConveyorOwn);

#define CONVEYOR_HEIGHT 0x1E
#define CONVEYOR_PUSH_BIT 0x10u

/* @routine 161E:700's note_push_side: its side is 1 when it is right of the player (not left), 2 when left of him. */
static void conveyor_note_side(unsigned slot)
{
    OBJECT_OWN(Stage14ConveyorOwn, &g.objects[slot])->side = (uint8_t)(object_left_of_player(slot) + 1u);
}

/*
 * @routine 161E:700 ConveyorByCharacter161E
 * WHAT IT DOES: Kind $42. State 0: its record. At exactly $1E from the player along Y: it notes his side (place 0) if it has none; the reach
 * is the table's at $CF6B by a pick from its start argument and his side (the start argument's bit 0, or bit 1 when it is right of him,
 * plus 2 when it is right of him); his distance along X plus twice his character number: at the reach exactly it notes his side again, past
 * it nothing is done; else his push has bit 4 and an X push the table's word at $CF6D by its side. Anything else clears its side.
 * WAITS: no.
 */
void stage14_kind_42(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14ConveyorOwn *own = OBJECT_OWN(Stage14ConveyorOwn, o);
    uint8_t arg, pick, distance, reach;
    bool left;

    if (o->state == 0) {
        (void)object_load_record(slot);
        own->side = 0;
        return;
    }
    if (object_distance_y(slot).distance != CONVEYOR_HEIGHT) {
        own->side = 0;
        return;
    }
    if (own->side == 0)
        conveyor_note_side(slot);
    arg = o->start_arg;
    left = object_left_of_player(slot);
    if (!left)
        arg >>= 1;
    pick = (uint8_t)(arg & 1u);
    if (!left)
        pick = (uint8_t)(pick + 2u);
    distance = (uint8_t)(object_distance_x(slot).distance + g.character + g.character);
    reach = stage14_conveyor_reach(pick);
    if (distance == reach) {
        conveyor_note_side(slot);
    } else if (distance > reach) {
        own->side = 0;
        return;
    }
    g.player_push |= CONVEYOR_PUSH_BIT;
    g.push_x = stage14_conveyor_push(own->side);
}

/* Kind $45's own state. */
typedef OBJECT_OWN_VIEW {
    bool going_down;
    uint8_t position;                   /* how far it has gone (0 to $A0) */
    bool counting;                      /* turns over each frame: it counts every other frame */
} Stage14LiftOwn;
OBJECT_OWN_FITS(Stage14LiftOwn);

#define LIFT_START_POSITION 0x50
#define LIFT_POSITION_END 0xA0
#define LIFT_NEAR 0x14
#define LIFT_BLOCK_WIDTH 0x17
#define LIFT_BLOCK_HEIGHT_ADD 0x12
#define LIFT_PUSH_BITS 0x30u

/*
 * @routine 161E:6B8 PushWithin161E
 * WHAT IT DOES: Within $14 of the player along X, as a block $17 wide and (the table at $CEEC by the distance, plus $12) high: when he
 * stands on it his push has bits 4 and 5, its X push's high byte is the table's at $CEEA by its start argument and its Y push is its Y
 * speed.
 * WAITS: no.
 */
static void lift_push(unsigned slot)
{
    const Object *o = &g.objects[slot];
    uint8_t distance = object_distance_x(slot).distance;

    if (distance >= LIFT_NEAR)
        return;
    if (!object_contact_with_player(slot, LIFT_BLOCK_WIDTH, (uint8_t)(stage14_lift_reach(distance) + LIFT_BLOCK_HEIGHT_ADD)))
        return;
    g.player_push |= LIFT_PUSH_BITS;
    /* calls_b17.c:299-303: the X push's high byte alone (its low byte stays), the Y push whole */
    g.push_x = step_with_whole(g.push_x, stage14_lift_push_x(o->start_arg));
    g.push_y = o->vy;
}

/*
 * @routine 161E:650 BobbingLift161E
 * @routine 161F:052 StepList161F_052
 * WHAT IT DOES: Kind $45, a lift that carries the player, going up and down. State 0: its record, its position $50 and its Y speed by
 * its direction (the table at $CEB4: -$80 going up, +$80 down). After that: its move along Y; lift_push; its list ($D045 when its start
 * argument is not 0, else $D05D); every other frame its position counts (down going up, up going down); at 0 going up it turns down, at $A0
 * going down it turns up, with its Y speed set from the table.
 * WAITS: no.
 */
void stage14_kind_45(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14LiftOwn *own = OBJECT_OWN(Stage14LiftOwn, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        own->position = LIFT_START_POSITION;
    } else {
        object_apply_velocity_y(slot);
        lift_push(slot);
        (void)object_play_list(slot, stage14_list(o->start_arg != 0 ? S14_LIST_CRYSTAL_UP : S14_LIST_CRYSTAL_DOWN));
        own->counting = !own->counting;
        if (!own->counting)
            return;
        if (own->going_down) {
            own->position++;
            if (own->position != LIFT_POSITION_END)
                return;
            own->going_down = false;
        } else {
            own->position--;
            if (own->position != 0)
                return;
            own->going_down = true;
        }
    }
    o->vy = stage14_lift_vy(own->going_down ? 1u : 0u);
}

#define BOX_FIRST_FRAME 0x57

/*
 * @routine 161E:07F BoxByPreviousFrame161E
 * WHAT IT DOES: Kind $4E, the partner of kind $4D. State 0: its record. After that: it takes the place and facing of the slot before it, and its
 * hit box (offsets and half sizes) from the table at $C8B5 by that slot's frame less $57.
 * WAITS: no.
 */
void stage14_kind_4e(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *before = &g.objects[slot - 1u];
    unsigned frame_less = (uint8_t)(before->frame - BOX_FIRST_FRAME);       /* the original's byte index (calls_b17.c:483) */
    Stage14BlockBox box;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (frame_less >= PARTNER_BOXES)
        stop("partner box by the frame before", frame_less, PARTNER_BOXES);
    box = stage14_block_partner_box(frame_less);
    object_copy_place(slot - 1u, slot);
    o->facing_left = before->facing_left;
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/* Kind $4F's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames before it falls */
} Stage14DelayOwn;
OBJECT_OWN_FITS(Stage14DelayOwn);

#define DELAY_ATTR 0x10
#define DELAY_FRAME_BASE 0x74
#define DELAY_FALL 0x0010u
#define DELAY_SHED_KIND 0x9B

/*
 * @routine 161E:125 StartDelayedFallByArg161E
 * @routine 161E:149 FallSpawningKind9B161E
 * WHAT IT DOES: Kind $4F. State 0: its record, attribute $10, its wait from the table at $C943 by its start argument, frame $74 plus its
 * start argument. After that: its wait counts down; then $10 more a frame on its Y speed and its move down; when the wave counter's low
 * three bits equal its start argument a kind $9B starts at its place in a free slot from $30, facing as it does, its speeds' high bytes the
 * table's at $C9A0 by the start argument (X negated facing left) and moved once.
 * WAITS: no.
 */
void stage14_kind_4f(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14DelayOwn *own = OBJECT_OWN(Stage14DelayOwn, o);
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_attr = DELAY_ATTR;
        own->wait = stage14_delay_wait(o->start_arg);
        o->frame = (uint8_t)(o->start_arg + DELAY_FRAME_BASE);
        return;
    }
    if (own->wait != 0) {
        own->wait--;
        return;
    }
    o->vy = (int16_t)((uint16_t)o->vy + DELAY_FALL);
    object_apply_velocity_y(slot);
    if ((g.wave_counter & 0x07u) != o->start_arg)
        return;
    to = object_find_free(FIRST_SLOT_30, END_SLOT_30);
    if (to < 0)
        return;
    object_start_at_place(DELAY_SHED_KIND, slot, (unsigned)to);
    g.objects[to].facing_left = o->facing_left;
    /* stage0e_objects_c.c:1244-1245: the speeds' high bytes alone */
    object_set_vx_whole(&g.objects[to], (int8_t)(stage14_fall_offset(o->start_arg).vx >> 8));
    object_set_vy_whole(&g.objects[to], (int8_t)(stage14_fall_offset(o->start_arg).vy >> 8));
    if (g.objects[to].facing_left != 0)
        object_negate_velocity_x((unsigned)to);
    object_apply_velocity((unsigned)to);
}

/* Kind $53's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* counted down; each time it passes through $FF a lap is gone */
    int8_t laps;                        /* $10 at the start, counted down at each pass of the wait through $FF */
} Stage14DriftOwn;
OBJECT_OWN_FITS(Stage14DriftOwn);

#define DRIFT_SPRITE_SET 6
#define DRIFT_FRAME 0x45
#define DRIFT_LAPS 0x10
#define DRIFT_FRACTION 0x01
#define DRIFT_WAIT_PASSED 0xFFu

/*
 * @routine 161E:617 LoadRecordThenDriftAndCount
 * WHAT IT DOES: Kind $53. State 0: its record, sprite set 6, frame $45, its laps $10 and the low bytes of both speeds 1. State 1: its move;
 * its wait counts down and when it passes 0 to $FF its laps count down; when those pass 0 the state goes on. Later states: nothing.
 * WAITS: no.
 */
void stage14_kind_53(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14DriftOwn *own = OBJECT_OWN(Stage14DriftOwn, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = DRIFT_SPRITE_SET;
        o->frame = DRIFT_FRAME;
        own->laps = DRIFT_LAPS;
        object_set_vx_fraction(o, DRIFT_FRACTION);     /* enemies_l8_st26.c:300-301: the speeds' low bytes alone */
        object_set_vy_fraction(o, DRIFT_FRACTION);
        return;
    }
    if (o->state != 1)
        return;
    object_apply_velocity(slot);
    own->wait--;
    if (own->wait != DRIFT_WAIT_PASSED)     /* enemies_l8_st26.c:314: only the pass through $FF counts */
        return;
    own->laps--;
    if (own->laps >= 0)
        return;
    o->state++;
}

/* Kind $55's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t phase;                     /* the angle of its swoop (its high byte) and the fraction of it: grows by $0280 */
} Stage14BirdOwn;
OBJECT_OWN_FITS(Stage14BirdOwn);

#define BIRD_BELOW_PLAYER 0x0C
#define BIRD_SIDE_SPLIT 0x80
#define BIRD_FROM_LEFT_X 0x10           /* the pixel -$10: screen $FF, offset $F0 */
#define BIRD_FROM_LEFT_VX 0x0120
#define BIRD_FROM_RIGHT_X 0x0110        /* screen 1, offset $10 */
#define BIRD_FROM_RIGHT_VX (-0x0120)
#define BIRD_SWING 0x0240u
#define BIRD_PHASE_STEP 0x0280u

/*
 * @routine 161E:1AD SwoopingBird161E
 * WHAT IT DOES: Kind $55. State 0: its record; $0C below the player; from the left when his X low byte has bit 7 (facing left, screen $FF
 * offset $F0, moving right at $0120), else from the right (screen 1 offset $10, moving left at $FEE0). After that: its list at $CA52; on a new
 * frame while it is rising (its Y speed negative) its frame 2 on; its move along X; its Y speed the cosine of its swoop's angle (at 2.25
 * pixels), its move along Y, and the angle on by $0280.
 * WAITS: no.
 */
void stage14_kind_55(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14BirdOwn *own = OBJECT_OWN(Stage14BirdOwn, o);
    const Object *player = &g.objects[PLAYER_SLOT];

    if (o->state == 0) {
        (void)object_load_record(slot);
        object_set_px_y(o, (uint16_t)(object_px_y(player) + BIRD_BELOW_PLAYER));
        if (object_px_x_in_screen(player) >= BIRD_SIDE_SPLIT) {         /* bit 7 of the player's x_lo (calls_b35.c:646) */
            o->facing_left = 1;
            object_set_px_x(o, (uint16_t)-BIRD_FROM_LEFT_X);
            o->vx = BIRD_FROM_LEFT_VX;
        } else {
            object_set_px_x(o, BIRD_FROM_RIGHT_X);
            o->vx = BIRD_FROM_RIGHT_VX;
        }
        return;
    }
    if (object_play_list(slot, stage14_list(S14_LIST_BIRD)) == FRAME_CHANGED) {
        if (o->vy < 0)
            o->frame = (uint8_t)(o->frame + 2u);
    }
    object_apply_velocity_x(slot);
    o->vy = scale_by_cosine((uint8_t)step_whole((int16_t)own->phase), BIRD_SWING);
    object_apply_velocity_y(slot);
    own->phase = (uint16_t)(own->phase + BIRD_PHASE_STEP);
}
