/*
 * Stage 05's objects, runs A8BC-B546.
 */
#include "stage_obj_ops.h"
#include "object_lift_c.h"
#include "stage05_objects_a.h"
#include "calls_b.h"

enum {
    BreakableWallBroken093AFrames = 0xAF3E,     /* broken frame by argument */
    BannerSpelledOut093ATexts = 0xAFC3,         /* text addresses by argument */
    WriteBannerGlyph093APlaces = 0xB0AF,        /* VRAM address by character */
    CrumbleColumnByTile093APlaces = 0xB19F,     /* VRAM address by argument */
    FallingStone093AXOffsets = 0xB208,          /* X offset by stone */
    FallingStone093AYOffsets = 0xB20E,          /* Y offset by stone */
    FallingStone093ASpeeds = 0xB214,            /* VY low by stone */
    CopyWaveColumns093ADestinations = 0xB2BD,   /* VRAM address words */
    CopyWaveColumns093ASources = 0xB2D5,        /* source list addresses by phase */
    ByState093AB3D7States = 0xB3E9,             /* a handler per state */
    FallCarryingThenBurst093ATimes = 0xB470,    /* eight counts */
    SparkOfRow093ESpeeds = 0xCE70,              /* VX high by row */
};

/* Bytes of a piece record, from its address in PieceRecords093A (the record by OBJ_PIECE_PLACE). */
enum {
    PIECE_HITS = -1,                            /* the byte before the record: the hits it takes */
    PIECE_KIND = 4,                             /* the kind it turns into */
    PIECE_SPEEDS = 5,                           /* X and Y speed high bytes for each hit, a pair each */
};

/* JSR to a routine of this file or a typed callee. */
#define CALL(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)

/*
 * @routine 093A:0BC BreakPieceByCount093A
 * @run 70:A8BC
 * WHAT IT DOES: Sound $19 and debris; counts a hit. Under the piece record's hits takes its speeds by count and moves; at them
 * sets the piece's zField8F bit and becomes the record's kind, at rest.
 * HOW: As BreakPieceByHits051B with the records at $B3A8.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (HitTilePiece093A runs on into these bytes at the end of an
 * object's handler). Y at SoundCommand and StartDebrisBurst is passed as 0: each only pushes and pulls it back, and
 * nothing reads it before the LDY that follows (Jeff, 2026-11-28).
 */
void BreakPieceByCount093A(uint8_t slot)
{
    uint8_t record, hits, speeds, arg, mask, kind;

    sound(0x19, slot, 0, 0xA8C1);
    CALL(0xA8C6, (void)StartDebrisBurst(slot, 0x01, 0));
    record = RD8(OBJ->piece_place[slot]);
    INC8(OBJ->piece_next[slot]);
    hits = RD8(OBJ->piece_next[slot]);
    if (hits < rd8((uint16_t)(PieceRecords093A + PIECE_HITS + record))) {
        hits = RD8(OBJ->piece_next[slot]);
        speeds = (uint8_t)((uint8_t)(hits - 1) << 1);
        speeds = (uint8_t)(speeds + RD8(OBJ->piece_place[slot]));
        WR8(OBJ->vx_hi[slot], rd8((uint16_t)(PieceRecords093A + PIECE_SPEEDS + speeds)));
        WR8(OBJ->vy_hi[slot], rd8((uint16_t)(PieceRecords093A + PIECE_SPEEDS + 1 + speeds)));
        move(slot, 0xA8ED);
        return;
    }
    arg = RD8(OBJ->start_arg[slot]);
    CALL(0xA8F4, mask = BitMaskFromIndex072A(arg));
    WR8(ZP->field8f, (uint8_t)(mask | RD8(ZP->field8f)));
    record = RD8(OBJ->piece_place[slot]);
    kind = rd8((uint16_t)(PieceRecords093A + PIECE_KIND + record));
    WR8(OBJ->kind[slot], kind);
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
}

void abi_BreakPieceByCount093A(void)
{
    BreakPieceByCount093A(cpu.x);
}

/*
 * @routine 093A:689 PictureByArgument093A
 * @run 70:AE89
 * WHAT IT DOES: State 0 loads the record with the frame OBJ_START_ARG, sprite set 6.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; LoomingPicture093A reads no register after it.
 */
void PictureByArgument093A(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) != 0) {
        return;
    }
    load_record(slot, 0xAE91);
    WR8(OBJ->frame[slot], RD8(OBJ->start_arg[slot]));
    WR8(OBJ->sprite_set[slot], 0x06);
}

void abi_PictureByArgument093A(void)
{
    PictureByArgument093A(cpu.x);
}

/*
 * @routine 093A:69D StartScriptAndVanish093A
 * @run 70:AE9D
 * WHAT IT DOES: Starts script $88 in the slot OBJ_START_ARG names, records the event and clears the object.
 * HOW: StartScriptSlotKind1.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void StartScriptAndVanish093A(uint8_t slot)
{
    uint8_t target;

    load_record(slot, 0xAEA0);
    push8(slot);
    target = RD8(OBJ->start_arg[slot]);
    CALL(0xAEAA, (void)StartScriptSlotKind1(0x88, target));
    slot = pull8();
    record_event(slot, 0xAEAE);
    ClearObject(slot);
}

void abi_StartScriptAndVanish093A(void)
{
    StartScriptAndVanish093A(cpu.x);
}

/*
 * @routine 093A:6B1 ContactPicture093A
 * @run 70:AEB1
 * WHAT IT DOES: State 0 loads the record as sprite set 6 frame $25; then checks the player against a box $14 by $40.
 * HOW: ContactWithPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: as ContactWithPlayer (a tail jump); no caller reads more (it ends an object's handler).
 */
void ContactPicture093A(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xAEB9);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x25);
    }
    WR8(ZP->temp08, 0x14);
    WR8(ZP->temp09, 0x40);
    (void)ContactWithPlayer(slot);
}

void abi_ContactPicture093A(void)
{
    ContactPicture093A(cpu.x);
}

/*
 * @routine 093A:6CE BreakableWall093A
 * @run 70:AECE
 * WHAT IT DOES: State 0 loads the record and draws it ($AED6); later states at $AEE0.
 * HOW: A branch by state.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). State 0 runs on into
 * DrawWallWhole093A; other states go to BreakableWallBroken093A with the state.
 */
void BreakableWall093A(uint8_t slot)
{
    uint8_t state = RD8(OBJ->state[slot]);

    if (state != 0) {
        BreakableWallBroken093A(slot, state);
        return;
    }
    load_record(slot, 0xAED6);
    DrawWallWhole093A(slot);
}

void abi_BreakableWall093A(void)
{
    BreakableWall093A(cpu.x);
}

/*
 * @routine 093A:6D6 DrawWallWhole093A
 * @run 70:AED6
 * WHAT IT DOES: The whole wall's tile script, $0F.
 * HOW: Into DrawWallScript093A.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no register after it. It runs on into DrawWallScript093A.
 */
void DrawWallWhole093A(uint8_t slot)
{
    DrawWallScript093A(0x0F, slot);
}

void abi_DrawWallWhole093A(void)
{
    DrawWallWhole093A(cpu.x);
}

/*
 * @routine 093A:6D8 DrawWallScript093A
 * @run 70:AED8
 * WHAT IT DOES: Draws the tile script A plus OBJ_START_ARG.
 * HOW: A tail jump to DrawTileScript.
 * WAITS: no.
 * Entry: A the script's base, X the object. Exit: X kept; its callers read no register after it.
 */
void DrawWallScript093A(uint8_t base, uint8_t slot)
{
    (void)DrawTileScript((uint8_t)(base + RD8(OBJ->start_arg[slot])), 0);
}

void abi_DrawWallScript093A(void)
{
    DrawWallScript093A(cpu.a, cpu.x);
}

/*
 * @routine 093A:6E0 BreakableWallBroken093A
 * @run 70:AEE0
 * WHAT IT DOES: State 1: while the tiles beneath are not the wall's, redraws it; a hit of 1 or 2 shows the broken frame and waits
 * $20. State 2 counts and draws script $16 plus the argument. Later states fall ($B1E4).
 * HOW: A read of VRAM at the wall's column.
 * WAITS: no.
 * Entry: A the state (not 0), X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void BreakableWallBroken093A(uint8_t slot, uint8_t state)
{
    uint8_t tile, hit, arg;
    int i;

    if (state == 1) {
        WR8(ZP->temp00, (uint8_t)(RD8(OBJ->start_arg[slot]) << 1));
        CALL(0xAEEC, SelectVramReadAddress());
        WR8(VDC->data_lo, (uint8_t)(0x31 + RD8(ZP->temp00)));
        WR8(VDC->data_hi, 0x03);
        CALL(0xAEFC, SelectVramData());
        for (i = 0; i < 2; i++) {
            tile = RD8(VDC->data_lo);
            (void)RD8(VDC->data_hi);
            if (tile == 0x4D) {
                DrawWallWhole093A(slot);
                return;
            }
        }
        hit = RD8(OBJ->hit_taken[slot]);
        if (hit == 0 || hit >= 0x03) {
            return;
        }
        arg = RD8(OBJ->start_arg[slot]);
        WR8(OBJ->frame[slot], rd8((uint16_t)(BreakableWallBroken093AFrames + arg)));
        WR8(OBJ->piece_next[slot], 0x20);
        INC8(OBJ->state[slot]);
        return;
    }
    if (state == 2) {
        if (DEC8(OBJ->piece_next[slot]) != 0) {
            return;
        }
        CALL(0xAF38, DrawWallScript093A(0x16, slot));
        INC8(OBJ->state[slot]);
    }
    FallStone093A(slot);
}

void abi_BreakableWallBroken093A(void)
{
    BreakableWallBroken093A(cpu.x, cpu.a);
}

/*
 * @routine 093A:745 BannerSpelledOut093A
 * @run 70:AF45
 * WHAT IT DOES: State 0 loads the record, starts script $86 in slot 5, clears the text area ($B001) and takes the text's address
 * by argument. State 1 writes one character every eighth frame until the text's zero, sounding $3B except for
 * Shift-JIS $8140. Then counts $40 and clears itself.
 * HOW: Shift-JIS pairs read through zTemp00.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed as
 * 0: it only pushes and pulls it back, and WriteBannerGlyph093A clears Y first (Jeff, 2026-11-28).
 */
void BannerSpelledOut093A(uint8_t slot)
{
    uint8_t state, row, first, place;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xAF4D);
        push8(slot);
        CALL(0xAF55, (void)StartScriptSlotKind1(0x86, 0x05));
        slot = pull8();
        CALL(0xAF59, ClearBannerArea093A(slot));
        WR8(OBJ->x_lo[slot], 0xD0);
        WR8(OBJ->y_lo[slot], 0x16);
        row = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
        WR8(OBJ->piece_place[slot], rd8((uint16_t)(BannerSpelledOut093ATexts + row)));
        WR8(OBJ->swoop_speed_lo[slot], rd8((uint16_t)(BannerSpelledOut093ATexts + 1 + row)));
        return;
    }
    if (state == 1) {
        if ((RD8(ZP->wave_counter) & 0x07) != 0) {
            return;
        }
        WR8(ZP->temp00, RD8(OBJ->piece_place[slot]));
        WR8(ZP->temp01, RD8(OBJ->swoop_speed_lo[slot]));
        first = RD8_PTR(ZP->temp00);
        if (first == 0) {
            WR8(OBJ->swoop_speed_hi[slot], 0x40);
            INC8(OBJ->state[slot]);
            return;
        }
        if (first != 0x81 || RD8_PTR_Y(ZP->temp00, 0x01) != 0x40) {
            sound(0x3B, slot, 0, 0xAF9D);
        }
        CALL(0xAFA0, WriteBannerGlyph093A(slot));
        INC8(OBJ->piece_next[slot]);
        place = RD8(OBJ->piece_place[slot]);
        WR8(OBJ->piece_place[slot], (uint8_t)(place + 2));
        if (place >= 0xFE) {
            INC8(OBJ->swoop_speed_lo[slot]);
        }
        return;
    }
    if (DEC8(OBJ->swoop_speed_hi[slot]) == 0) {
        ClearObject(slot);
    }
}

void abi_BannerSpelledOut093A(void)
{
    BannerSpelledOut093A(cpu.x);
}

/*
 * @routine 093B:001 ClearBannerArea093A
 * @run 70:B001
 * WHAT IT DOES: Clears $1000 VRAM words from $0C00.
 * HOW: ST1 and ST2 of zero, 16 times 64.
 * WAITS: no.
 * Entry: X the object (pushed and pulled back). Exit: X kept; BannerSpelledOut093A reads no other register after it
 * (the original leaves A as SelectVramData and Y 0).
 */
void ClearBannerArea093A(uint8_t slot)
{
    uint8_t rows, words;

    CALL(0xB004, SelectVramWriteAddress());
    WR8(VDC->data_lo, 0x00);
    WR8(VDC->data_hi, 0x0C);
    CALL(0xB011, SelectVramData());
    push8(slot);
    for (rows = 0x10; rows != 0; rows--) {
        for (words = 0x40; words != 0; words--) {
            st1(0x00);
            st2(0x00);
        }
    }
    (void)pull8();
}

void abi_ClearBannerArea093A(void)
{
    ClearBannerArea093A(cpu.x);
}

/*
 * @routine 093B:022 WriteBannerGlyph093A
 * @run 70:B022
 * WHAT IT DOES: Reads the card's glyph for the Shift-JIS pair at (zTemp00), shifts its lines three pixels, and writes it at the
 * VRAM place for OBJ_PIECE_NEXT, its shadow plane half a line on.
 * HOW: ex_getfnt into StageMaskBuffer's page, then the VDC.
 * WAITS: no.
 * Entry: X the object, zTemp00-01 the pair. Exit: X kept; BannerSpelledOut093A reads no other register after it. The
 * registers ex_getfnt leaves are not read.
 */
void WriteBannerGlyph093A(uint8_t slot)
{
    uint8_t row, i, k, hi, lo;
    bool carry;

    WR8(ZP->bios_a.hi, RD8_PTR_Y(ZP->temp00, 0x00));
    WR8(ZP->bios_a.lo, RD8_PTR_Y(ZP->temp00, 0x01));
    WR8(ZP->bios_b.lo, (uint8_t)(StageMaskBuffer + 2));
    WR8(ZP->bios_b.hi, (uint8_t)((StageMaskBuffer + 2) >> 8));
    WR8(ZP->bios_d.hi, 0x01);
    push8(slot);
    CALL(0xB03C, (void)vec_ex_getfnt());
    slot = pull8();
    CALL(0xB040, SelectVramWriteAddress());
    row = (uint8_t)(RD8(OBJ->piece_next[slot]) << 1);
    WR8(VDC->data_lo, rd8((uint16_t)(WriteBannerGlyph093APlaces + row)));
    WR8(VDC->data_hi, rd8((uint16_t)(WriteBannerGlyph093APlaces + 1 + row)));
    CALL(0xB054, SelectVramData());
    WR8(STAGEWORK->mask_buffer[0], 0);
    WR8(STAGEWORK->mask_buffer[1], 0);
    push8(slot);
    for (i = 0; i != 0x20; i += 2) {
        for (k = 0; k < 3; k++) {
            carry = LSR8(STAGEWORK->mask_buffer[i]);
            (void)ROR8(STAGEWORK->mask_buffer[i + 1], carry);
        }
    }
    for (i = 0; i != 0x20; i += 2) {
        WR8(VDC->data_lo, RD8(STAGEWORK->mask_buffer[i + 1]));
        WR8(VDC->data_hi, RD8(STAGEWORK->mask_buffer[i]));
    }
    st1(0x00);
    st2(0x00);
    for (i = 0x22; i != 0x40; i += 2) {           /* the lines again, half a line on: the buffer from its start */
        hi = RD8(STAGEWORK->mask_buffer[i - 0x22]);
        push8((uint8_t)(hi >> 1));
        lo = RD8(STAGEWORK->mask_buffer[i - 0x21]);
        WR8(VDC->data_lo, (uint8_t)((lo >> 1) | ((hi & 0x01) << 7)));
        WR8(VDC->data_hi, pull8());
    }
    for (; i != 0x80; i += 2) {
        st1(0x00);
        st2(0x00);
    }
    (void)pull8();
}

void abi_WriteBannerGlyph093A(void)
{
    WriteBannerGlyph093A(cpu.x);
}

/*
 * @routine 093B:0CF ExitWhenDoorHit093A
 * @run 70:B0CF
 * WHAT IT DOES: State 0 loads the record. With the door ready and not held, a hit of 1 or 2 sets zField8C to $80 plus
 * OBJ_START_ARG and sub-step 3.
 * HOW: As FadeOutWhenDoorHit051B without the fade.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler; ReadyDoorThenExit0940 runs
 * on into it).
 */
void ExitWhenDoorHit093A(uint8_t slot)
{
    uint8_t nz, held, hit;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);
        return;
    }
    held = (uint8_t)(rd8(StageDoorHeld) ^ 0x01);
    if ((held & RD8(PVARS->door_ready)) == 0) {
        return;
    }
    hit = RD8(OBJ->hit_taken[slot]);
    if (hit == 0 || hit >= 0x03) {
        return;
    }
    WR8(ZP->field8c, (uint8_t)(0x80 | RD8(OBJ->start_arg[slot])));
    WR8(ZP->sub_step, 0x03);
}

void abi_ExitWhenDoorHit093A(void)
{
    ExitWhenDoorHit093A(cpu.x);
}

/*
 * @routine 093B:104 CrumblingColumn093A
 * @run 70:B104
 * WHAT IT DOES: State 0 loads the record and draws it whole ($B10C); later states at $B119.
 * HOW: A branch by state.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). State 0 runs on into
 * DrawColumnWhole093A; other states go to CrumbleColumnByTile093A with the state.
 */
void CrumblingColumn093A(uint8_t slot)
{
    uint8_t state = RD8(OBJ->state[slot]);

    if (state != 0) {
        CrumbleColumnByTile093A(slot, state);
        return;
    }
    load_record(slot, 0xB10C);
    DrawColumnWhole093A(slot);
}

void abi_CrumblingColumn093A(void)
{
    CrumblingColumn093A(cpu.x);
}

/*
 * @routine 093B:10C DrawColumnWhole093A
 * @run 70:B10C
 * WHAT IT DOES: Four pieces left: draws tile script 4 plus OBJ_START_ARG.
 * HOW: A tail jump to DrawTileScript.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void DrawColumnWhole093A(uint8_t slot)
{
    WR8(OBJ->piece_next[slot], 0x04);
    (void)DrawTileScript((uint8_t)(0x04 + RD8(OBJ->start_arg[slot])), 0);
}

void abi_DrawColumnWhole093A(void)
{
    DrawColumnWhole093A(cpu.x);
}

/*
 * @routine 093B:119 CrumbleColumnByTile093A
 * @run 70:B119
 * WHAT IT DOES: State 1: redraws it whole while the tile beneath is $15 or more; below X $E0 goes on with a wait of $10. State 2
 * crumbles one piece per wait with sound $91, then drops five kind $37 stones and records the event. State 3 draws
 * the stump and clears itself.
 * HOW: A read of VRAM under the column.
 * WAITS: no.
 * Entry: A the state (not 0), X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at
 * SoundCommand is passed as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
 */
void CrumbleColumnByTile093A(uint8_t slot, uint8_t state)
{
    uint8_t row, tile, item, left, to, stored, event, byte;

    if (state == 1) {
        row = (uint8_t)((RD8(OBJ->start_arg[slot]) >> 1) & 0x06);
        CALL(0xB126, SelectVramReadAddress());
        WR8(VDC->data_lo, rd8((uint16_t)(CrumbleColumnByTile093APlaces + row)));
        WR8(VDC->data_hi, rd8((uint16_t)(CrumbleColumnByTile093APlaces + 1 + row)));
        CALL(0xB135, SelectVramData());
        tile = RD8(VDC->data_lo);
        (void)RD8(VDC->data_hi);
        if (tile >= 0x15) {
            DrawColumnWhole093A(slot);
            return;
        }
        if (RD8(OBJ->x_hi[slot]) != 0) {
            return;
        }
        if (RD8(OBJ->x_lo[slot]) >= 0xE0) {
            return;
        }
        INC8(OBJ->state[slot]);
        WR8(OBJ->piece_place[slot], 0x10);
        return;
    }
    if (state != 2) {
        item = RD8(OBJ->start_arg[slot]);
        CALL(0xB19C, (void)DrawTileScript(item, 0));
        ClearObject(slot);
        return;
    }
    if (DEC8(OBJ->piece_place[slot]) != 0) {
        return;
    }
    DEC8(OBJ->piece_next[slot]);
    left = RD8(OBJ->piece_next[slot]);
    if (left != 0) {
        item = (uint8_t)(left + RD8(OBJ->start_arg[slot]));
        CALL(0xB168, (void)DrawTileScript(item, 0));
    }
    sound(0x91, slot, 0, 0xB16D);
    if (RD8(OBJ->piece_next[slot]) != 0) {
        WR8(OBJ->piece_place[slot], 0x10);
        return;
    }
    WR8(ZP->temp00, 0x05);
    do {
        if (!find_slot(FindFreeSlotFrom30, &to, 0xB179)) {
            break;
        }
        start_at_place(0x37, slot, to, 0xB180);
        WR8(OBJ->start_arg[to], RD8(ZP->temp00));
    } while ((DEC8(ZP->temp00) & 0x80) == 0);
    INC8(OBJ->state[slot]);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
}

void abi_CrumbleColumnByTile093A(void)
{
    CrumbleColumnByTile093A(cpu.x, cpu.a);
}

/*
 * @routine 093B:1A5 FallingStone093A
 * @run 70:B1A5
 * WHAT IT DOES: State 0 loads the record as sprite set 6, its frame and place offsets and Y speed by argument; later falls.
 * HOW: Tables by argument.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallingStone093A(uint8_t slot)
{
    uint8_t stone, offset, place;
    bool carry;

    if (RD8(OBJ->state[slot]) != 0) {
        FallStone093A(slot);
        return;
    }
    load_record(slot, 0xB1AD);
    WR8(OBJ->sprite_set[slot], 0x06);
    stone = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->frame[slot], (uint8_t)(stone + 0x14));
    offset = rd8((uint16_t)(FallingStone093AXOffsets + stone));
    place = RD8(OBJ->x_lo[slot]);
    WR8(OBJ->x_lo[slot], (uint8_t)(offset + place));
    carry = offset + place > 0xFF;
    WR8(OBJ->x_hi[slot], (uint8_t)(0xFF + RD8(OBJ->x_hi[slot]) + carry));
    offset = rd8((uint16_t)(FallingStone093AYOffsets + stone));
    place = RD8(OBJ->y_lo[slot]);
    WR8(OBJ->y_lo[slot], (uint8_t)(offset + place));
    if (offset + place > 0xFF) {
        INC8(OBJ->y_hi[slot]);
    }
    WR8(OBJ->vy_lo[slot], rd8((uint16_t)(FallingStone093ASpeeds + stone)));
}

void abi_FallingStone093A(void)
{
    FallingStone093A(cpu.x);
}

/*
 * @routine 093B:1E4 FallStone093A
 * @run 70:B1E4
 * WHAT IT DOES: Checks the player (box $0C by $1D), falls a little faster, and is cleared past the first screen.
 * HOW: ContactWithPlayer, ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FallStone093A(uint8_t slot)
{
    uint8_t speed;

    WR8(ZP->temp08, 0x0C);
    WR8(ZP->temp09, 0x1D);
    CALL(0xB1EF, (void)ContactWithPlayer(slot));
    speed = RD8(OBJ->vy_lo[slot]);
    WR8(OBJ->vy_lo[slot], (uint8_t)(speed + 0x14));
    if (speed >= 0xEC) {
        INC8(OBJ->vy_hi[slot]);
    }
    move(slot, 0xB200);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        ClearObject(slot);
    }
}

void abi_FallStone093A(void)
{
    FallStone093A(cpu.x);
}

/*
 * @routine 093B:21A WavingBackdrop093A
 * @run 70:B21A
 * WHAT IT DOES: State 0 with argument 0 starts list channel 3 with list 0; loads the record. Then draws the wave of rows by the
 * second plane's scroll ($B24C).
 * HOW: The scroll of plane 1 doubled, plus 8, as the phase.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void WavingBackdrop093A(uint8_t slot)
{
    uint8_t frac, step, scroll, phase;
    bool borrow, carry;

    if (RD8(OBJ->state[slot]) == 0) {
        if (RD8(OBJ->start_arg[slot]) == 0) {
            push8(slot);
            CALL(0xB22B, (void)StartListChannelKind3(0x00, 0x05));
            slot = pull8();
        }
        load_record(slot, 0xB22F);
    }
    frac = RD8(SCROLL->x_frac[1]);
    step = RD8(SCROLLE->step_x_lo[1]);
    WR8(ZP->temp00, (uint8_t)(frac - step));
    borrow = frac < step;
    scroll = RD8(SCROLL->x_lo[1]);
    step = RD8(SCROLLE->step_x_hi[1]);
    WR8(ZP->temp01, (uint8_t)(scroll - step - borrow));
    carry = ASL8(ZP->temp00);
    phase = (uint8_t)((RD8(ZP->temp01) + 0x08 + carry) & 0x1F);
    CALL(0xB24B, CopyWaveColumns093A(phase));
}

void abi_WavingBackdrop093A(void)
{
    WavingBackdrop093A(cpu.x);
}

/*
 * @routine 093B:24C CopyWaveColumns093A
 * @run 70:B24C
 * WHAT IT DOES: Copies twelve eight-word runs between VRAM addresses: from the pairs at the table for the phase's low bits, to
 * the table of destinations turned by the phase's high bits.
 * HOW: The VDC's read and write addresses per run.
 * WAITS: no.
 * Entry: A the phase. Exit: WavingBackdrop093A reads no register after it.
 */
void CopyWaveColumns093A(uint8_t phase)
{
    uint8_t row, run, place;
    uint8_t words;

    push8(phase);
    row = (uint8_t)((phase & 0x07) << 1);
    WR8(ZP->temp00, rd8((uint16_t)(CopyWaveColumns093ASources + row)));
    WR8(ZP->temp01, rd8((uint16_t)(CopyWaveColumns093ASources + 1 + row)));
    WR8(ZP->temp02, 0);
    phase = pull8();
    WR8(ZP->temp10, (uint8_t)(phase >> 3));
    do {
        CALL(0xB266, ClearVdcControlHigh());
        CALL(0xB269, SelectVramReadAddress());
        WR8(VDC->data_lo, RD8_PTR(ZP->temp00));
        WR8(VDC->data_hi, RD8_PTR_Y(ZP->temp00, 0x01));
        CALL(0xB278, SelectVramWriteAddress());
        WR8(ZP->temp03, (uint8_t)(RD8(ZP->temp02) & 0xFC));
        run = RD8(ZP->temp02);
        run = (uint8_t)((run + RD8(ZP->temp10)) & 0x03);
        run = (uint8_t)(run | RD8(ZP->temp03));
        row = (uint8_t)(run << 1);
        WR8(VDC->data_lo, rd8((uint16_t)(CopyWaveColumns093ADestinations + row)));
        WR8(VDC->data_hi, rd8((uint16_t)(CopyWaveColumns093ADestinations + 1 + row)));
        CALL(0xB298, SelectVramData());
        for (words = 0x08; words != 0; words--) {
            WR8(VDC->data_lo, RD8(VDC->data_lo));
            WR8(VDC->data_hi, RD8(VDC->data_hi));
        }
        place = RD8(ZP->temp00);
        WR8(ZP->temp00, (uint8_t)(place + 0x02));
        if (place >= 0xFE) {
            INC8(ZP->temp01);
        }
        INC8(ZP->temp02);
    } while (RD8(ZP->temp02) != 0x0C);
}

void abi_CopyWaveColumns093A(void)
{
    CopyWaveColumns093A(cpu.a);
}

/*
 * @routine 093B:3D7 ByState093AB3D7
 * @run 70:B3D7
 * WHAT IT DOES: Goes to the state's handler.
 * HOW: A table of handlers at $B3E9.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler leaves them.
 */
void ByState093AB3D7(uint8_t slot)
{
    cpu.x = slot;                                         /* the state's handler takes the object in X */
    jump_by_state(slot, ByState093AB3D7States);
}

void abi_ByState093AB3D7(void)
{
    ByState093AB3D7(cpu.x);
}

/*
 * @routine 093B:3EF ThrowWhenStruck093A
 * @run 70:B3EF
 * WHAT IT DOES: Holds the object it carries ($B423); five hits throw a kind $8B object, record the event, sound $91 and wait $40.
 * HOW: FindFreeSlotFrom30 and StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
 * as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
 */
void ThrowWhenStruck093A(uint8_t slot)
{
    uint8_t to;

    CALL(0xB3F2, CarryChild093A(slot));
    if ((RD8(OBJ->start_arg[slot]) & 0x80) != 0) {
        return;
    }
    if (RD8(OBJ->hit_taken[slot]) < 0x05) {
        return;
    }
    if (!find_slot(FindFreeSlotFrom30, &to, 0xB401)) {
        return;
    }
    start_at_place(0x8B, slot, to, 0xB408);
    WR8(OBJ->vy_hi[to], 0xFB);
    WR8(OBJ->invuln_timer[to], 0x16);
    record_event(slot, 0xB415);
    sound(0x91, slot, 0, 0xB41A);
    WR8(OBJ->piece_next[slot], 0x40);
    INC8(OBJ->state[slot]);
}

void abi_ThrowWhenStruck093A(void)
{
    ThrowWhenStruck093A(cpu.x);
}

/*
 * @routine 093B:423 CarryChild093A
 * @run 70:B423
 * WHAT IT DOES: While the object OBJ_START_ARG names is kind $2E under state 3: places it here, clears it off the first screen,
 * else lifts it at -$1A00.
 * HOW: CopyObjectPlace into that slot.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read no other register after it.
 */
void CarryChild093A(uint8_t slot)
{
    uint8_t child = (uint8_t)(RD8(OBJ->start_arg[slot]) & 0x7F);

    if (RD8(OBJ->kind[child]) != 0x2E) {
        return;
    }
    if (RD8(OBJ->state[child]) >= 0x03) {
        return;
    }
    CALL(0xB43A, (void)CopyObjectPlace(slot, child));
    if (RD8(OBJ->y_hi[child]) != 0) {
        ClearObjectInY(child);
        return;
    }
    WR8(OBJ->vy_hi[child], 0xE6);
    move_y(child, 0xB44B);
}

void abi_CarryChild093A(void)
{
    CarryChild093A(cpu.x);
}

/*
 * @routine 093B:44D FallCarryingThenBurst093A
 * @run 70:B44D
 * WHAT IT DOES: Holds the child, falls, and counts out; at eight counts on the way sparks ($CE43).
 * HOW: A search of the counts.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). At a count it goes on to
 * SparkOfRow093E with the row.
 */
void FallCarryingThenBurst093A(uint8_t slot)
{
    uint8_t row, count;

    CALL(0xB450, CarryChild093A(slot));
    (void)gravity_unlimited(slot, 0xB453);
    move_y(slot, 0xB456);
    if (DEC8(OBJ->piece_next[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    for (row = 0; row < 0x08; row++) {
        count = RD8(OBJ->piece_next[slot]);
        if (count == rd8((uint16_t)(FallCarryingThenBurst093ATimes + row))) {
            SparkOfRow093E(slot, row);
            return;
        }
    }
}

void abi_FallCarryingThenBurst093A(void)
{
    FallCarryingThenBurst093A(cpu.x);
}

/*
 * @routine 093B:478 PlatformOnWater093A
 * @run 70:B478
 * WHAT IT DOES: State 0 loads the record as sprite set 6 frame $1B and keeps its Y. Then floats toward Y $A0 ($DA9A) with the
 * player's weight (box $18 by $1D), dipping once as they step on.
 * HOW: FloatToLine093F, ContactWithPlayer.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void PlatformOnWater093A(uint8_t slot)
{
    bool touched;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xB480);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x1B);
        WR8(OBJ->piece_place[slot], RD8(OBJ->y_lo[slot]));
        return;
    }
    CALL(0xB496, FloatToLine0940(0xA0, slot));
    WR8(ZP->temp08, 0x18);
    WR8(ZP->temp09, 0x1D);
    CALL(0xB4A1, touched = ContactWithPlayer(slot).contact);
    if (!touched) {
        WR8(OBJ->piece_next[slot], 0);
        return;
    }
    if (RD8(OBJ->piece_next[slot]) == 0 && RD8(OBJ->y_lo[slot]) == 0xA0) {
        WR8(OBJ->vy_hi[slot], 0x01);
        WR8(OBJ->vy_lo[slot], 0xC0);
    }
    WR8(OBJ->piece_next[slot], 0x01);
}

void abi_PlatformOnWater093A(void)
{
    PlatformOnWater093A(cpu.x);
}

/*
 * @routine 093B:525 LoomingPicture093A
 * @run 70:B525
 * WHAT IT DOES: State as PictureByArgument093A, drawn with attribute $87 and loop flag bit 1; at X $01xx past $17F wraps to the
 * left.
 * HOW: A call and stores.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void LoomingPicture093A(uint8_t slot)
{
    CALL(0xB528, PictureByArgument093A(slot));
    WR8(OBJ->sprite_attr[slot], 0x87);
    WR8(OBJ->loop_flags[slot], (uint8_t)(RD8(OBJ->loop_flags[slot]) | 0x02));
    if (RD8(OBJ->x_hi[slot]) != 0x01) {
        return;
    }
    if ((RD8(OBJ->x_lo[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->x_hi[slot], 0xFF);
}

void abi_LoomingPicture093A(void)
{
    LoomingPicture093A(cpu.x);
}

/*
 * @routine 093E:643 SparkOfRow093E
 * @run 71:CE43
 * WHAT IT DOES: Starts a kind $9C spark in a free slot with sound $18 and the row's X speed, and moves it.
 * HOW: As SparkByCount07DB for row Y.
 * WAITS: no.
 * Entry: X the object, Y the row. Exit: X kept (read back from zClimbStepBefore when a spark started); no caller reads
 * more (FallCarryingThenBurst093A and DieWithSparks093E go to it at the end of an object's handler). Y at
 * SoundCommand is passed as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
 */
void SparkOfRow093E(uint8_t slot, uint8_t row)
{
    uint8_t to, index;

    WR8(ZP->climb_step_before, slot);
    WR8(ZP->burst_count, row);
    if (!find_slot(FindFreeSlotFrom30, &to, 0xCE4A)) {
        return;
    }
    start_at_place(0x9C, slot, to, 0xCE51);
    sound(0x18, slot, 0, 0xCE56);
    index = (uint8_t)(RD8(ZP->burst_count) << 1);
    WR8(OBJ->vx_hi[to], rd8((uint16_t)(SparkOfRow093ESpeeds + index)));
    move(to, 0xCE64);
    (void)RD8(ZP->climb_step_before);
}

void abi_SparkOfRow093E(void)
{
    SparkOfRow093E(cpu.x, cpu.y);
}

/*
 * @routine 0940:29A FloatToLine0940
 * @run 71:DA9A
 * WHAT IT DOES: Moves down the Y speed; at or past the line in A stops there, else eases the speed upward by $40.
 * HOW: ApplyVelocityY and a compare.
 * WAITS: no.
 * Entry: A the line, X the object. Exit: X kept; its callers read no other register after it.
 */
void FloatToLine0940(uint8_t line, uint8_t slot)
{
    uint8_t place, speed;

    WR8(ZP->temp00, line);
    move_y(slot, 0xDA9F);
    place = RD8(OBJ->y_lo[slot]);
    if (place > RD8(ZP->temp00)) {
        speed = RD8(OBJ->vy_lo[slot]);
        WR8(OBJ->vy_lo[slot], (uint8_t)(speed - 0x40));
        WR8(OBJ->vy_hi[slot], (uint8_t)(RD8(OBJ->vy_hi[slot]) - (speed < 0x40)));
        return;
    }
    WR8(OBJ->y_lo[slot], RD8(ZP->temp00));
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
}

void abi_FloatToLine0940(void)
{
    FloatToLine0940(cpu.a, cpu.x);
}
