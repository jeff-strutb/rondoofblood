/*
 * An object of the file menu's overlay that writes a string into VRAM a glyph a frame, dimmed
 * glyphs drawn over what is there, and then glides. Its states: ClearVramBlock, GlyphRevealNext,
 * GlideObjectUp, WaitThenStartGlide, GlideObjectDown (menu/file_select.c). Nothing found reaches
 * the state table.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "syscard.h"
#include "front_end.h"
#include "glyph_reveal.h"

/* The overlay's tables (asm/rondo/menu/glyph_reveal.s names them). */
enum {
    GLYPH_OBJECT_STATES = 0xA012,   /* a handler by state */
    GLYPH_OBJECT_FRAMES = 0xA226,   /* the glide's frame by start argument */
    GLYPH_OBJECT_SETS = 0xA22B,     /* the glide's sprite set by start argument */
    GLYPH_STRINGS = 0xA230          /* a string by work_d: the object's X place, then codes high byte first,
                                       a zero high byte ending it */
};

/*
 * @routine 00DD:000 GlyphObjectByState
 * @run 6F:A000
 * WHAT IT DOES: Goes to the handler of the object's state.
 * HOW: The state doubled indexes a table of addresses; the address goes to zTemp00 and zTemp01 and
 * is jumped through.
 * WAITS: no.
 * Entry: X the object. Exit: as the handler chosen, entered with A the address's high byte, Y the
 * state doubled and C its bit 7 before.
 */
void GlyphObjectByState(uint8_t object)
{
    uint8_t state = RD8(OBJ->state[object]);
    uint8_t index = (uint8_t)(state << 1);
    uint8_t high;

    WR8(ZP->temp00, rd8((uint16_t)(GLYPH_OBJECT_STATES + index)));
    high = rd8((uint16_t)(GLYPH_OBJECT_STATES + 1 + index));
    WR8(ZP->temp01, high);
    cpu.a = high;
    cpu.x = object;
    cpu.y = index;
    abi_nz(high);
    abi_flag(P_C, (state & 0x80) != 0);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

void abi_GlyphObjectByState(void)
{
    GlyphObjectByState(cpu.x);
}

/*
 * @routine 00DD:049 GlyphRevealNext
 * @run 6F:A049
 * WHAT IT DOES: Draws the next glyph of the object's string over what is in VRAM. After the last
 * one it places the object, gives it its gliding frame and sprite set, starts the glide's count at
 * 16 and goes on a state; object $2E also starts script slot 7 as kind 3 with script 1.
 * HOW: work_d picks the string, work_g counts the glyphs. The glyph's 12-dot font comes from
 * ex_getfnt into the buffer at $3B44, the 4 bytes before and after it cleared; for an odd count it
 * is shifted right 4 dots; GlyphPassByStep draws it.
 * WAITS: no.
 * Entry: X the object. Exit: X kept, V as GlyphPassByStep's. With glyphs left: A the next code's
 * high byte, N and Z from it, Y twice the count plus one, C bit 7 of the count. At the end: N and Z
 * from the new state, C from comparing the object with $2E; A $10 and Y the start argument, or for
 * object $2E A and Y 1.
 */
Exit GlyphRevealNext(uint8_t object)
{
    Exit exit = { 0 };
    uint8_t index, high, count, kind, script;
    Exit pass;
    int i;

    index = (uint8_t)(RD8(OBJ->work_d[object]) << 1);
    WR8(ZP->temp10, rd8((uint16_t)(GLYPH_STRINGS + index)));
    WR8(ZP->temp11, rd8((uint16_t)(GLYPH_STRINGS + 1 + index)));
    index = (uint8_t)((uint8_t)(RD8(OBJ->work_g[object]) << 1) + 1);
    WR8(ZP->bios_a.hi, RD8_PTR_Y(ZP->temp10, index));
    index++;
    WR8(ZP->bios_a.lo, RD8_PTR_Y(ZP->temp10, index));
    WR8(ZP->bios_b.lo, (uint8_t)(StageMaskBuffer + 4));
    WR8(ZP->bios_b.hi, (uint8_t)((StageMaskBuffer + 4) >> 8));
    WR8(ZP->bios_d.hi, 1);
    push8(object);
    jsr_push(0xA077);
    (void)vec_ex_getfnt();
    jsr_pop();
    object = pull8();
    for (i = 0; i < 4; i++) {
        wr8((uint16_t)(StageMaskBuffer + i), 0);
    }
    for (i = 0; i < 4; i++) {
        wr8((uint16_t)(StageMaskBuffer + 0x1C + i), 0);
    }
    if (RD8(OBJ->work_g[object]) & 0x01) {
        static const uint16_t returns[4] = { 0xA099, 0xA09C, 0xA09F, 0xA0A2 };

        for (i = 0; i < 4; i++) {
            jsr_push(returns[i]);
            object = ShiftGlyphBufferRight(object).x;
            jsr_pop();
        }
    }
    jsr_push(0xA0A5);
    pass = GlyphPassByStep(object);
    jsr_pop();
    exit.v = pass.v;
    exit.v_set = pass.v_set;
    exit.x_kept = true;
    (void)INC8(OBJ->work_g[object]);
    count = RD8(OBJ->work_g[object]);
    index = (uint8_t)((uint8_t)(count << 1) + 1);
    high = RD8_PTR_Y(ZP->temp10, index);
    if (high != 0) {
        exit.a = exit.nz = high;
        exit.y = index;
        exit.c = (count & 0x80) != 0;
        return exit;
    }
    WR8(OBJ->x_lo[object], RD8_PTR(ZP->temp10));
    kind = RD8(OBJ->start_arg[object]);
    WR8(OBJ->frame[object], rd8((uint16_t)(GLYPH_OBJECT_FRAMES + kind)));
    WR8(OBJ->sprite_set[object], rd8((uint16_t)(GLYPH_OBJECT_SETS + kind)));
    WR8(OBJ->work_g[object], 0x10);
    exit.a = 0x10;
    exit.y = kind;
    exit.c = object >= 0x2E;
    if (object == 0x2E) {
        push8(object);
        jsr_push(0xA0D7);
        script = StartScriptSlotKind3(1, 7);
        jsr_pop();
        object = pull8();
        exit.a = exit.y = script;
    }
    exit.nz = INC8(OBJ->state[object]);
    return exit;
}

void abi_GlyphRevealNext(void)
{
    exit_shim(GlyphRevealNext(cpu.x));
}
