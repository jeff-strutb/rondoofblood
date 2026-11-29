/*
 * A hit on a tile piece, the code at $A8A8 of the bank $70 object overlays: the same instructions in each, reading
 * that overlay's piece records (PieceRecords of the overlay). DrawTilePiece runs on into it when the piece's hit
 * entry is not zero. One body takes the records' address; each place has its routine. Where the overlay's code at
 * $A8BC is filed as a routine of its own (stages 05 to 07), the routine here ends there, and its C goes on through
 * the same instructions, which are that routine's.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "common_objects.h"
#include "stage_enemies_l7.h"
#include "tile_piece_hit_c.h"

enum {
    PIECE_HIT_UNHITTABLE = 0x18,    /* frames the piece is not hit-tested after a hit */
    PIECE_HIT_SOUND = 0x19,
    PIECE_HIT_BURST_TIMER = 1,
};

/* Bytes of a piece record, from its address in PieceRecords (the record by OBJ_WORK_E). */
enum {
    PIECE_HITS = -1,                /* the byte before the record: the hits it takes */
    PIECE_SCRIPT = 2,               /* its tile script */
    PIECE_KIND = 4,                 /* the kind it turns into */
    PIECE_SPEEDS = 5,               /* X and Y speed high bytes for each hit, a pair each */
};

/* The body: X the object, records the overlay's PieceRecords. */
static void hit_tile_piece_at(uint16_t records, uint8_t slot)
{
    uint8_t record, script, hits, speeds, arg, bit, kind, y;
    TileRun run;

    WR8(OBJ->invuln_timer[slot], PIECE_HIT_UNHITTABLE);
    record = RD8(OBJ->work_e[slot]);
    script = rd8((uint16_t)(records + PIECE_SCRIPT + record));
    script = (uint8_t)(script + RD8(OBJ->work_d[slot]) + 1);
    jsr_push(0xA8BC);
    run = DrawTileScript(script, 0);
    jsr_pop();
    y = tile_run_y_shim(run, 0);
    jsr_push(0xA8C1);
    (void)SoundCommand(PIECE_HIT_SOUND, slot, y);
    jsr_pop();
    jsr_push(0xA8C6);
    (void)StartDebrisBurst(slot, PIECE_HIT_BURST_TIMER, y);
    jsr_pop();
    record = RD8(OBJ->work_e[slot]);
    INC8(OBJ->work_d[slot]);
    hits = RD8(OBJ->work_d[slot]);
    if (hits < rd8((uint16_t)(records + PIECE_HITS + record))) {
        hits = RD8(OBJ->work_d[slot]);
        speeds = (uint8_t)((hits - 1) << 1);
        speeds = (uint8_t)(speeds + RD8(OBJ->work_e[slot]));
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(records + PIECE_SPEEDS + speeds)));
        WR8(OBJ->vy_hi[slot], rd8((uint16_t)(records + PIECE_SPEEDS + 1 + speeds)));
        jsr_push(0xA8ED);
        (void)ApplyVelocity(slot);
        jsr_pop();
        return;
    }
    arg = RD8(OBJ->start_arg[slot]);
    jsr_push(0xA8F4);
    bit = BitMaskFromIndex(arg);
    jsr_pop();
    bit = (uint8_t)(bit | RD8(ZP->field8f));
    WR8(ZP->field8f, bit);
    record = RD8(OBJ->work_e[slot]);
    kind = rd8((uint16_t)(records + PIECE_KIND + record));
    WR8(OBJ->kind[slot], kind);
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
}


/*
 * @routine 025A:0A8 HitTilePiece025A
 * @run 70:A8A8
 * WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
 * drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
 * the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
 * zField8F, turns into the record's kind and stops (Stage 00's overlay, its records at PieceRecords025A).
 * HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
 * ApplyVelocity, or BitMaskFromIndex and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
 * handler).
 */
void HitTilePiece025A(uint8_t slot)
{
    hit_tile_piece_at(PieceRecords025A, slot);
}

void abi_HitTilePiece025A(void)
{
    HitTilePiece025A(cpu.x);
}

/*
 * @routine 051A:0A8 HitTilePiece051A
 * @run 70:A8A8
 * WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
 * drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
 * the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
 * zField8F, turns into the record's kind and stops (Stage 02's overlay, its records at PieceRecords051A).
 * HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
 * ApplyVelocity, or BitMaskFromIndex and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
 * handler).
 */
void HitTilePiece051A(uint8_t slot)
{
    hit_tile_piece_at(PieceRecords051A, slot);
}

void abi_HitTilePiece051A(void)
{
    HitTilePiece051A(cpu.x);
}

/*
 * @routine 07DA:0A8 HitTilePiece07DA
 * @run 70:A8A8
 * WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
 * drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
 * the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
 * zField8F, turns into the record's kind and stops (Stage 04's overlay, its records at PieceRecords07DA).
 * HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
 * ApplyVelocity, or BitMaskFromIndex and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
 * handler).
 */
void HitTilePiece07DA(uint8_t slot)
{
    hit_tile_piece_at(PieceRecords07DA, slot);
}

void abi_HitTilePiece07DA(void)
{
    HitTilePiece07DA(cpu.x);
}

/*
 * @routine 093A:0A8 HitTilePiece093A
 * @run 70:A8A8
 * WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
 * drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
 * the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
 * zField8F, turns into the record's kind and stops (Stage 05's overlay, its records at PieceRecords093A).
 * HOW: A store and DrawTileScript, then on into BreakPieceByCount093A at $A8BC; the C goes on through its instructions
 * (the same as the other places'): SoundCommand, StartDebrisBurst, table reads, then ApplyVelocity, or
 * BitMaskFromIndex and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
 * handler).
 */
void HitTilePiece093A(uint8_t slot)
{
    hit_tile_piece_at(PieceRecords093A, slot);
}

void abi_HitTilePiece093A(void)
{
    HitTilePiece093A(cpu.x);
}

/*
 * @routine 0A9A:0A8 HitTilePiece0A9A
 * @run 70:A8A8
 * WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
 * drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
 * the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
 * zField8F, turns into the record's kind and stops (Stage 06's overlay, its records at PieceRecords0A9A).
 * HOW: A store and DrawTileScript, then on into DebrisFlightStep0A9A at $A8BC; the C goes on through its instructions
 * (the same as the other places'): SoundCommand, StartDebrisBurst, table reads, then ApplyVelocity, or
 * BitMaskFromIndex and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
 * handler).
 */
void HitTilePiece0A9A(uint8_t slot)
{
    hit_tile_piece_at(PieceRecords0A9A, slot);
}

void abi_HitTilePiece0A9A(void)
{
    HitTilePiece0A9A(cpu.x);
}

/*
 * @routine 0BFA:0A8 HitTilePiece0BFA
 * @run 70:A8A8
 * WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
 * drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
 * the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
 * zField8F, turns into the record's kind and stops (Stage 07's overlay, its records at PieceRecords0BFA).
 * HOW: A store and DrawTileScript, then on into DebrisFlightStep0BFA at $A8BC; the C goes on through its instructions
 * (the same as the other places'): SoundCommand, StartDebrisBurst, table reads, then ApplyVelocity, or
 * BitMaskFromIndex and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
 * handler).
 */
void HitTilePiece0BFA(uint8_t slot)
{
    hit_tile_piece_at(PieceRecords0BFA, slot);
}

void abi_HitTilePiece0BFA(void)
{
    HitTilePiece0BFA(cpu.x);
}

/*
 * @routine 0D5A:0A8 HitTilePiece0D5A
 * @run 70:A8A8
 * WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
 * drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
 * the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
 * zField8F, turns into the record's kind and stops (Stage 08's overlay, its records at PieceRecords0D5A).
 * HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
 * ApplyVelocity, or BitMaskFromIndex and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
 * handler).
 */
void HitTilePiece0D5A(uint8_t slot)
{
    hit_tile_piece_at(PieceRecords0D5A, slot);
}

void abi_HitTilePiece0D5A(void)
{
    HitTilePiece0D5A(cpu.x);
}
