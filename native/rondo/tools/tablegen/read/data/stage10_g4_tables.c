/*
 * stage10_g4_tables.c: the tables of stage 10's objects' overlay that kinds $41 to $4A read (stage10_g4_tables.h), at the addresses the
 * original's code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage10_g4_tables.h"

static uint16_t word_at(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

#define LEAD_LAND_LIST 0xC91Bu
#define LEAD_WALK_SPEEDS 0xC995u        /* two words; the table's first byte is also a routine's RTS */
#define LEAD_WALK_LIST 0xC999u
#define LEAD_TURN_LIST 0xCABCu
#define LEAD_TURNS 0xCAD5u              /* $FC, $04 */
#define LEAD_OFFSETS 0xCAD7u            /* $FFF0, $FFC0 */
#define LEAD_BOB_LIST 0xCB01u

const uint8_t *g4_lead_land_list(void) { return overlay_bytes(LEAD_LAND_LIST); }
const uint8_t *g4_lead_walk_list(void) { return overlay_bytes(LEAD_WALK_LIST); }
const uint8_t *g4_lead_turn_list(void) { return overlay_bytes(LEAD_TURN_LIST); }
const uint8_t *g4_lead_bob_list(void) { return overlay_bytes(LEAD_BOB_LIST); }

int16_t g4_lead_walk_speed(unsigned way)
{
    return (int16_t)word_at(overlay_bytes(LEAD_WALK_SPEEDS) + (uint8_t)(way << 1));
}

uint8_t g4_lead_turn(unsigned facing) { return overlay_bytes(LEAD_TURNS)[facing & 0xFFu]; }

uint16_t g4_lead_offset(unsigned pick)
{
    return word_at(overlay_bytes(LEAD_OFFSETS) + (uint8_t)(pick << 1));
}

#define PIECE_FRAMES 0xCBD6u            /* fifteen frames, by the piece's number */
#define PIECE_LAGS 0xCC1Bu              /* two more for each piece */
#define PIECE_FIRST_MOVES 0xCC5Cu       /* a pair of whole speeds for each frame of the lead from 1 */
#define ORBIT_TURNS 0xCD51u             /* $F8, $08 */

uint8_t g4_piece_frame(unsigned index) { return overlay_bytes(PIECE_FRAMES)[index & 0xFFu]; }
uint8_t g4_piece_lag(unsigned index) { return overlay_bytes(PIECE_LAGS)[index & 0xFFu]; }

G4Move g4_piece_first_move(uint8_t lead_frame)
{
    const uint8_t *p = overlay_bytes(PIECE_FIRST_MOVES) + (uint8_t)((uint8_t)(lead_frame - 1u) << 1);
    G4Move m = { p[0], p[1] };

    return m;
}

uint8_t g4_orbit_turn(unsigned facing) { return overlay_bytes(ORBIT_TURNS)[facing & 0xFFu]; }

#define DROP_MOVES 0xCC82u              /* a pair of whole speeds for each slot of the row */
#define DROP_SPEEDS 0xCDCBu             /* the X then the Y speed (8.8), four bytes for each slot of the row */

G4Move g4_drop_move(unsigned nth)
{
    const uint8_t *p = overlay_bytes(DROP_MOVES) + (uint8_t)(nth << 1);
    G4Move m = { p[0], p[1] };

    return m;
}

G4DropSpeed g4_drop_speed(unsigned nth)
{
    const uint8_t *p = overlay_bytes(DROP_SPEEDS) + (uint8_t)(nth << 2);
    G4DropSpeed s = { (int16_t)word_at(p), (int16_t)word_at(p + 2) };

    return s;
}

#define CIRCLE_POINTS 0xCFA8u           /* eight points: an X word and a Y word each */
#define CIRCLE_LIST 0xCFC8u

G4Point g4_circle_point(unsigned pick)
{
    const uint8_t *p = overlay_bytes(CIRCLE_POINTS) + (uint8_t)(pick << 2);
    G4Point point = { word_at(p), word_at(p + 2) };

    return point;
}

const uint8_t *g4_circle_list(void) { return overlay_bytes(CIRCLE_LIST); }

#define SCOUT_BOX_CLASSES 0xBAD9u       /* the size class of each frame from $74 */
#define SCOUT_BOX_SIZES 0xBB01u         /* a half width and a half height for each class */
#define SCOUT_WALK_LIST 0xBB62u
#define SCOUT_WALK_SPEEDS 0xBB6Bu       /* $0400 for facing right, $FC00 for left */
#define SCOUT_NEXT_SUBSTATES 0xBBCAu
#define SCOUT_NEXT_COUNTS 0xBBD2u
#define SCOUT_TWICE_LIST 0xBBFCu
#define SCOUT_END_LIST 0xBC95u
#define SCOUT_FRAME_LIST 0xBCE1u

G4Box g4_scout_box(uint8_t frame)
{
    uint8_t class = overlay_bytes(SCOUT_BOX_CLASSES)[(uint8_t)(frame - 0x74u)];
    const uint8_t *p = overlay_bytes(SCOUT_BOX_SIZES) + (uint8_t)(class << 1);
    G4Box box = { p[0], p[1] };

    return box;
}

const uint8_t *g4_scout_walk_list(void) { return overlay_bytes(SCOUT_WALK_LIST); }

int16_t g4_scout_walk_speed(unsigned facing)
{
    return (int16_t)word_at(overlay_bytes(SCOUT_WALK_SPEEDS) + (uint8_t)(facing << 1));
}

uint8_t g4_scout_next_substate(unsigned cycle) { return overlay_bytes(SCOUT_NEXT_SUBSTATES)[cycle & 7u]; }
uint8_t g4_scout_next_count(unsigned cycle) { return overlay_bytes(SCOUT_NEXT_COUNTS)[cycle & 7u]; }
const uint8_t *g4_scout_twice_list(void) { return overlay_bytes(SCOUT_TWICE_LIST); }
const uint8_t *g4_scout_end_list(void) { return overlay_bytes(SCOUT_END_LIST); }
const uint8_t *g4_scout_frame_list(void) { return overlay_bytes(SCOUT_FRAME_LIST); }
