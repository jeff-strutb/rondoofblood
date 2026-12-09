/*
 * The text object of the cutscene overlays of scenes $58-$59 (sectors $267B-$267E) and $5A-$5B ($2703-$2706): an object of
 * kind 1 that writes a line of the card's 16 by 16 font (or of the overlay's own patterns) into VRAM a glyph a frame, then
 * shows it as a sprite that rises and is cleared. Both overlays hold the same instructions $EE bytes apart, so each routine
 * is one body taking its run address, with a wrapper at each place. Also the $5A overlay's quake and jitter scroll objects
 * (kinds 15 and 14) and the jump at $8003 of the overlay at sector $267F.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "common_objects.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "stage_ops_c.h"
#include "scene_text_c.h"

enum {
    TEXT_SPACE = 0x20,              /* a pattern line's code that draws nothing */
    TEXT_BLANK_CODE = 0xE0,         /* a font line's code high byte for the blank glyph */
    TEXT_PATTERN_PAGE = 0xB0,       /* the high byte of the overlay's glyph patterns, $80 bytes a code */
    PATTERN_BYTES = 0x80,
    GLYPH_BUFFER_BYTES = 0x20,      /* the font's 16 by 16 glyph at StageMaskBuffer */
    GLYPH_LOWER_BYTES = 0x1E,       /* the lower quarters are one row shorter */
    GLYPH_LOWER_QUARTER = 0x10,     /* the lower quarters' offset from the glyph's VRAM place (zTemp08) */
    FONT_BUFFER = 0x3B40,
    LINE_CLEAR_PAGES = 4,           /* of $100 words */
    LINE_RISE_VY = 0xFFA0,
    LINE_WAIT = 0x12,
    QUAKE_FRAMES = 0xA1,
    QUAKE_FRAMES_FULL = 0xA0,
    QUAKE_REST_Y = 0x50,
    SHAKE_STEPS_MASK = 0x0F
};

/* Y and V, where a step changes them: the objects' loop hands them on to the frame's exit. */
static void text_exit_shim(SceneTextExit e)
{
    if (e.y_set) {
        cpu.y = e.y;
    }
    if (e.v_set) {
        abi_flag(P_V, e.v);
    }
}

/* The registers a state's step is entered with by the jump: X the object, Y the state doubled. */
/* The registers the state's step is entered with: X the object, Y the doubled state (TAY), A the entry's high byte with
   N and Z from it, C the state's bit 7 (the ASL). */
static void state_entry_shim(uint8_t slot, uint8_t index, uint8_t high, bool carry)
{
    cpu.x = slot;
    cpu.y = index;
    cpu.a = high;
    abi_nz(high);
    abi_flag(P_C, carry);
}

/* A table word at a byte index, low byte first, each byte stored as it is read. */
static void line_pointer(uint16_t table, uint8_t index)
{
    uint8_t value = rd8((uint16_t)(table + index));

    WR8(ZP->temp10, value);
    value = rd8((uint16_t)(table + 1 + index));
    WR8(ZP->temp11, value);
}

/* SceneTextObjectAt: the body of the places below, at: the place's run address. */
enum {
    SceneTextObjectStates = 0x12,   /* the five steps' addresses */
};

void SceneTextObjectAt(uint16_t at, uint8_t slot)
{
    uint8_t state = RD8(OBJ->state[slot]);
    uint8_t index = (uint8_t)(state << 1);
    uint8_t step;

    step = rd8((uint16_t)(at + SceneTextObjectStates + index));
    WR8(ZP->temp00, step);
    step = rd8((uint16_t)(at + SceneTextObjectStates + 1 + index));
    WR8(ZP->temp01, step);
    state_entry_shim(slot, index, step, (state & 0x80) != 0);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

/*
 * @routine 267B:7AB Scene58TextObject
 * @run 6B:87AB
 * WHAT IT DOES: An object handler (kind 1): runs the step of the object's state from the table after it. (Scene
 * $58's overlay.)
 * HOW: OBJ_STATE doubled indexes five words; a jump through zTemp00.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
void Scene58TextObject(uint8_t slot)
{
    SceneTextObjectAt(0x87AB, slot);
}

void abi_Scene58TextObject(void)
{
    Scene58TextObject(cpu.x);
}

/* SceneTextStartAt: the body of the places below, at: the place's run address. */
enum {
    SceneTextStartLines = 0x21B,   /* the address of each line, a word each */
    SceneTextStartVramRows = 0x6AB,   /* the VRAM address of each line place, a word each */
};

SceneTextExit SceneTextStartAt(uint16_t at, uint8_t *slot)
{
    uint8_t x = *slot;
    uint8_t index = (uint8_t)(RD8(OBJ->start_arg[x]) << 1);
    uint8_t value, i;

    jsr_push((uint16_t)(at + 0x8));
    SelectVramWriteAddress();
    jsr_pop();
    value = rd8((uint16_t)(at + SceneTextStartVramRows + index));
    WR8(VDC->data_lo, value);
    value = rd8((uint16_t)(at + SceneTextStartVramRows + 1 + index));
    WR8(VDC->data_hi, value);
    jsr_push((uint16_t)(at + 0x17));
    SelectVramData();
    jsr_pop();
    WR8(OBJ->vy_lo[x], (uint8_t)LINE_RISE_VY);
    WR8(OBJ->vy_hi[x], (uint8_t)(LINE_RISE_VY >> 8));

    push8(x);
    WR8(ZP->temp00, LINE_CLEAR_PAGES);
    i = 0;
    do {
        do {
            st1(0);
            st2(0);
            i--;
        } while (i != 0);
    } while (DEC8(ZP->temp00) != 0);
    x = pull8();

    index = (uint8_t)(RD8(OBJ->work_d[x]) << 1);
    line_pointer((uint16_t)(at + SceneTextStartLines), index);
    value = RD8_PTR_Y(ZP->temp10, 1);
    WR8(OBJ->sprite_attr[x], value);
    WR8(OBJ->work_h[x], LINE_WAIT);
    INC8(OBJ->state[x]);
    *slot = x;
    return (SceneTextExit){ .y = 1, .y_set = true };
}

/*
 * @routine 267B:7C7 Scene58TextStart
 * @run 6B:87C7
 * WHAT IT DOES: The text object's state 0: points the VDC at the line's VRAM place by OBJ_START_ARG, clears $400
 * words there, sets a rising Y speed of -$60, takes the line OBJ_WORK_D names, its sprite attribute from the line's
 * second byte, a wait of $12 in OBJ_WORK_H, and steps the state on. (Scene $58's overlay.)
 * HOW: SelectVramWriteAddress, a table word into the address port, SelectVramData, a loop of $400 ST1/ST2 zeros;
 * table reads.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene58TextStart(uint8_t *slot)
{
    return SceneTextStartAt(0x87C7, slot);
}

void abi_Scene58TextStart(void)
{
    uint8_t slot = cpu.x;

    text_exit_shim(Scene58TextStart(&slot));
    cpu.x = slot;
}

/* SceneTextSkipSpaceAt: the body of the places below, at: the place's run address. */
void SceneTextSkipSpaceAt(uint16_t at, uint8_t slot)
{
    (void)at;   /* nothing in it moves with its place */
    INC8(OBJ->work_g[slot]);
}

/*
 * @routine 267C:019 Scene58TextSkipSpace
 * @run 6B:8819
 * WHAT IT DOES: Steps the pattern line's code on (OBJ_WORK_G), passing a space. (Scene $58's overlay.)
 * HOW: INC.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
void Scene58TextSkipSpace(uint8_t slot)
{
    SceneTextSkipSpaceAt(0x8819, slot);
}

void abi_Scene58TextSkipSpace(void)
{
    Scene58TextSkipSpace(cpu.x);
}

/* SceneTextPatternsAt: the body of the places below, at: the place's run address. */
SceneTextExit SceneTextPatternsAt(uint16_t at, uint8_t slot)
{
    SceneTextExit exit;
    uint8_t index, code, value, i, next;
    bool carry;

    WR8(ZP->temp08, 0);
    WR8(ZP->bios_a.lo, 0);
    jsr_push((uint16_t)(at + 0x7));
    exit = SceneTextGlyphVramAddressAt((uint16_t)(at + 0x163), slot);
    jsr_pop();
    index = (uint8_t)(RD8(OBJ->work_g[slot]) + 2);
    exit.y = index;
    code = RD8_PTR_Y(ZP->temp10, index);
    if (code == TEXT_SPACE) {
        SceneTextSkipSpaceAt((uint16_t)(at - 0x4), slot);
        return exit;
    }
    WR8(ZP->temp00, 0);
    carry = (code & 1) != 0;
    ROR8(ZP->temp00, carry);
    WR8(ZP->temp01, (uint8_t)((code >> 1) | TEXT_PATTERN_PAGE));
    for (i = 0; i != PATTERN_BYTES;) {
        value = RD8_PTR_Y(ZP->temp00, i);
        WR8(VDC->data_lo, value);
        i++;
        value = RD8_PTR_Y(ZP->temp00, i);
        WR8(VDC->data_hi, value);
        i++;
    }
    INC8(OBJ->work_g[slot]);
    index = (uint8_t)(RD8(OBJ->work_g[slot]) + 2);
    exit.y = index;
    next = RD8_PTR_Y(ZP->temp10, index);
    if ((next & 0x80) != 0) {
        SceneTextLineDoneAt((uint16_t)(at + 0x87), slot);
    }
    return exit;
}

/*
 * @routine 267C:01D Scene58TextPatterns
 * @run 6B:881D
 * WHAT IT DOES: A pattern line: for each code of the line copies $40 words of the overlay's pattern bank (from
 * $B000 by the code) to the glyph's VRAM place, skipping code $20; at the line's end the object is placed and its
 * state stepped on. (Scene $58's overlay.)
 * HOW: The VRAM address set; the code halved into the pattern's address; a loop of $80 bytes to the data port.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene58TextPatterns(uint8_t slot)
{
    return SceneTextPatternsAt(0x881D, slot);
}

void abi_Scene58TextPatterns(void)
{
    text_exit_shim(Scene58TextPatterns(cpu.x));
}

/* SceneTextWriteAt: the body of the places below, at: the place's run address. */
enum {
    SceneTextWriteLines = 0x189,   /* the address of each line, a word each */
};

SceneTextExit SceneTextWriteAt(uint16_t at, uint8_t *slot)
{
    uint8_t x = *slot;
    uint8_t index, high, low;

    DEC8(OBJ->work_h[x]);
    index = (uint8_t)(RD8(OBJ->work_d[x]) << 1);
    line_pointer((uint16_t)(at + SceneTextWriteLines), index);
    if ((RD8(OBJ->sprite_attr[x]) & 0x80) != 0) {
        return SceneTextPatternsAt((uint16_t)(at - 0x3C), x);
    }
    index = (uint8_t)((uint8_t)(RD8(OBJ->work_g[x]) + 1) << 1);
    high = RD8_PTR_Y(ZP->temp10, index);
    WR8(ZP->bios_a.hi, high);
    if (high == TEXT_BLANK_CODE) {
        return SceneTextBlankGlyphAt((uint16_t)(at + 0x5E), slot);
    }
    index++;
    low = RD8_PTR_Y(ZP->temp10, index);
    WR8(ZP->bios_a.lo, low);
    WR8(ZP->bios_b.lo, (uint8_t)FONT_BUFFER);
    WR8(ZP->bios_b.hi, (uint8_t)(FONT_BUFFER >> 8));
    WR8(ZP->bios_d.hi, 0);
    push8(x);
    jsr_push((uint16_t)(at + 0x3A));
    (void)vec_ex_getfnt();      /* what it leaves in the registers, the draw overwrites */
    jsr_pop();
    *slot = pull8();
    /* falls into the routine after it */
    return SceneTextNextGlyphAt((uint16_t)(at + 0x3B), slot);
}

/*
 * @routine 267C:059 Scene58TextWrite
 * @run 6B:8859
 * WHAT IT DOES: The text object's state 1: counts OBJ_WORK_H down and takes the line again; a line marked by bit 7
 * of the sprite attribute is drawn from the overlay's patterns instead; otherwise the next code of the line
 * (OBJ_WORK_G) is looked up in the card's font into the buffer at $3B40, or a code $E0.. is the blank glyph, and
 * drawn. (Scene $58's overlay.)
 * HOW: The code's two bytes into zBiosAh and zBiosAl, zBiosB $3B40 and zBiosDh 0, ex_getfnt between PHX and PLX,
 * then the glyph drawn.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene58TextWrite(uint8_t *slot)
{
    return SceneTextWriteAt(0x8859, slot);
}

void abi_Scene58TextWrite(void)
{
    uint8_t slot = cpu.x;

    text_exit_shim(Scene58TextWrite(&slot));
    cpu.x = slot;
}

/* SceneTextNextGlyphAt: the body of the places below, at: the place's run address. */
SceneTextExit SceneTextNextGlyphAt(uint16_t at, uint8_t *slot)
{
    SceneTextExit exit;
    uint8_t next;

    jsr_push((uint16_t)(at + 0x3));
    exit = SceneTextDrawGlyphAt((uint16_t)(at + 0x52), slot);
    jsr_pop();
    INC8(OBJ->work_g[*slot]);
    exit.y = (uint8_t)((uint8_t)(RD8(OBJ->work_g[*slot]) + 1) << 1);
    next = RD8_PTR_Y(ZP->temp10, exit.y);
    if (next != 0) {
        SceneTextReturnAt((uint16_t)(at + 0x22));
        return exit;
    }
    /* falls into the routine after it */
    SceneTextLineDoneAt((uint16_t)(at + 0x10), *slot);
    return exit;
}

/*
 * @routine 267C:094 Scene58TextNextGlyph
 * @run 6B:8894
 * WHAT IT DOES: Draws the glyph in the buffer at $3B40, steps OBJ_WORK_G on, and ends the line when the next code
 * is zero. (Scene $58's overlay.)
 * HOW: The draw, INC, a read through zTemp10.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene58TextNextGlyph(uint8_t *slot)
{
    return SceneTextNextGlyphAt(0x8894, slot);
}

void abi_Scene58TextNextGlyph(void)
{
    uint8_t slot = cpu.x;

    text_exit_shim(Scene58TextNextGlyph(&slot));
    cpu.x = slot;
}

/* SceneTextLineDoneAt: the body of the places below, at: the place's run address. */
void SceneTextLineDoneAt(uint16_t at, uint8_t slot)
{
    uint8_t place = RD8_PTR(ZP->temp10);

    WR8(OBJ->x_lo[slot], place);
    WR8(OBJ->y_hi[slot], 0);
    WR8(OBJ->work_g[slot], 0);
    /* the original compares the slot with $2E here and goes on either way */
    INC8(OBJ->state[slot]);
    /* falls into the routine after it */
    SceneTextReturnAt((uint16_t)(at + 0x12));
}

/*
 * @routine 267C:0A4 Scene58TextLineDone
 * @run 6B:88A4
 * WHAT IT DOES: At the end of a line: the line's first byte becomes the object's X, its Y high byte and OBJ_WORK_G
 * are cleared and the state steps on. (Scene $58's overlay.)
 * HOW: Stores through zTemp10; a compare of X whose branch goes on either way.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
void Scene58TextLineDone(uint8_t slot)
{
    SceneTextLineDoneAt(0x88A4, slot);
}

void abi_Scene58TextLineDone(void)
{
    Scene58TextLineDone(cpu.x);
}

/* SceneTextReturnAt: the body of the places below, at: the place's run address. */
void SceneTextReturnAt(uint16_t at)
{
    (void)at;   /* nothing in it moves with its place */
}

/*
 * @routine 267C:0B6 Scene58TextReturn
 * @run 6B:88B6
 * WHAT IT DOES: Returns: the end the text steps branch to. (Scene $58's overlay.)
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing. Exit: everything kept.
 */
void Scene58TextReturn(void)
{
    SceneTextReturnAt(0x88B6);
}

void abi_Scene58TextReturn(void)
{
    Scene58TextReturn();
}

/* SceneTextBlankGlyphAt: the body of the places below, at: the place's run address. */
enum {
    SceneTextBlankGlyphBlank = 0xF,   /* the blank glyph's 32 bytes */
};

SceneTextExit SceneTextBlankGlyphAt(uint16_t at, uint8_t *slot)
{
    uint8_t i, value;

    for (i = 0; i != GLYPH_BUFFER_BYTES; i++) {
        value = rd8((uint16_t)(at + SceneTextBlankGlyphBlank + i));
        WR8(STAGEWORK->mask_buffer[i], value);
    }
    return SceneTextNextGlyphAt((uint16_t)(at - 0x23), slot);
}

/*
 * @routine 267C:0B7 Scene58TextBlankGlyph
 * @run 6B:88B7
 * WHAT IT DOES: For a code $E0..: copies the blank glyph's 32 bytes into the buffer at $3B40 and draws it. (Scene
 * $58's overlay.)
 * HOW: A copy loop, then the draw.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene58TextBlankGlyph(uint8_t *slot)
{
    return SceneTextBlankGlyphAt(0x88B7, slot);
}

void abi_Scene58TextBlankGlyph(void)
{
    uint8_t slot = cpu.x;

    text_exit_shim(Scene58TextBlankGlyph(&slot));
    cpu.x = slot;
}

/* SceneTextDrawGlyphAt: the body of the places below, at: the place's run address. */
/* ORs a quarter of the glyph buffer into the words at the VRAM place, the buffer's first byte of a pair into the
 * high byte. X, the loop's index in the original, is kept on the stack around it. */
static uint8_t or_quarter(uint8_t x, uint8_t bytes)
{
    uint8_t i, word, row;

    push8(x);
    for (i = 0; i != bytes; i += 2) {
        word = RD8(VDC->data_lo);
        row = RD8(STAGEWORK->mask_buffer[i + 1]);
        WR8(VDC->data_lo, (uint8_t)(word | row));
        word = RD8(VDC->data_hi);
        row = RD8(STAGEWORK->mask_buffer[i]);
        WR8(VDC->data_hi, (uint8_t)(word | row));
    }
    return pull8();
}

static SceneTextExit glyph_address(uint16_t at, uint16_t ret, uint8_t x)
{
    SceneTextExit exit;

    jsr_push((uint16_t)(at + ret));
    exit = SceneTextGlyphVramAddressAt((uint16_t)(at + 0x9A), x);
    jsr_pop();
    return exit;
}

SceneTextExit SceneTextDrawGlyphAt(uint16_t at, uint8_t *slot)
{
    SceneTextExit exit;
    uint8_t x = *slot;

    WR8(ZP->temp08, 0);
    WR8(ZP->bios_a.lo, 0);
    glyph_address(at, 0x7, x);
    x = or_quarter(x, GLYPH_BUFFER_BYTES);
    INC8(ZP->bios_a.lo);
    WR8(ZP->temp08, GLYPH_LOWER_QUARTER);
    glyph_address(at, 0x2B, x);
    x = or_quarter(x, GLYPH_LOWER_BYTES);
    WR8(ZP->bios_a.lo, 0);
    jsr_push((uint16_t)(at + 0x4B));
    x = SceneTextShiftGlyphAt((uint16_t)(at + 0x8A), x);
    jsr_pop();
    glyph_address(at, 0x4E, x);
    x = or_quarter(x, GLYPH_BUFFER_BYTES);
    INC8(ZP->bios_a.lo);
    exit = glyph_address(at, 0x6E, x);
    *slot = or_quarter(x, GLYPH_LOWER_BYTES);
    return exit;
}

/*
 * @routine 267C:0E6 Scene58TextDrawGlyph
 * @run 6B:88E6
 * WHAT IT DOES: Draws the 16 by 16 glyph in the buffer at $3B40 into VRAM: its four 8-line quarters ORed into the
 * tiles at the glyph's place, the right half shifted a bit to the right. (Scene $58's overlay.)
 * HOW: Four times the VRAM address set and $10 or $0F word pairs read, ORed and written back; the buffer shifted
 * once.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene58TextDrawGlyph(uint8_t *slot)
{
    return SceneTextDrawGlyphAt(0x88E6, slot);
}

void abi_Scene58TextDrawGlyph(void)
{
    uint8_t slot = cpu.x;

    text_exit_shim(Scene58TextDrawGlyph(&slot));
    cpu.x = slot;
}

/* SceneTextShiftGlyphAt: the body of the places below, at: the place's run address. */
uint8_t SceneTextShiftGlyphAt(uint16_t at, uint8_t x)
{
    uint8_t i, carry;

    (void)at;   /* nothing in it moves with its place */
    push8(x);
    for (i = 0; i != GLYPH_BUFFER_BYTES; i += 2) {
        carry = LSR8(STAGEWORK->mask_buffer[i]);
        ROR8(STAGEWORK->mask_buffer[i + 1], carry);
    }
    return pull8();
}

/*
 * @routine 267C:170 Scene58TextShiftGlyph
 * @run 6B:8970
 * WHAT IT DOES: Shifts the 32-byte glyph buffer at $3B40 right by one bit, a word at a time. (Scene $58's overlay.)
 * HOW: A loop of LSR and ROR, X kept.
 * WAITS: no.
 * Entry: X the object, pushed around the loop. Exit: X the object.
 */
uint8_t Scene58TextShiftGlyph(uint8_t x)
{
    return SceneTextShiftGlyphAt(0x8970, x);
}

void abi_Scene58TextShiftGlyph(void)
{
    cpu.x = Scene58TextShiftGlyph(cpu.x);
}

/* SceneTextGlyphVramAddressAt: the body of the places below, at: the place's run address. */
enum {
    SceneTextGlyphVramAddressVramRows = 0x4F2,   /* the VRAM address of each line place, a word each */
};

SceneTextExit SceneTextGlyphVramAddressAt(uint16_t at, uint8_t slot)
{
    uint8_t column, value, other, index;
    Sum low, high;

    /* the column times $40 into zTemp00-01 */
    column = RD8(OBJ->work_g[slot]);
    WR8(ZP->temp00, 0);
    ROR8(ZP->temp00, column & 1);
    column >>= 1;
    ROR8(ZP->temp00, column & 1);
    column >>= 1;
    WR8(ZP->temp01, column);
    value = RD8(ZP->temp00);
    other = RD8(ZP->temp08);
    WR8(ZP->temp00, (uint8_t)(value | other));
    index = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    jsr_push((uint16_t)(at + 0x1B));
    SelectVramWriteAddress();
    jsr_pop();
    value = rd8((uint16_t)(at + SceneTextGlyphVramAddressVramRows + index));
    other = RD8(ZP->bios_a.lo);
    low = add_bytes(value, other, false);
    other = RD8(ZP->temp00);
    low = add_bytes(low.value, other, false);
    WR8(ZP->temp02, low.value);
    WR8(VDC->data_lo, low.value);
    value = rd8((uint16_t)(at + SceneTextGlyphVramAddressVramRows + 1 + index));
    other = RD8(ZP->temp01);
    high = add_bytes(value, other, low.carry);
    WR8(ZP->temp03, high.value);
    WR8(VDC->data_hi, high.value);
    jsr_push((uint16_t)(at + 0x36));
    SelectVramReadAddress();
    jsr_pop();
    value = RD8(ZP->temp02);
    WR8(VDC->data_lo, value);
    value = RD8(ZP->temp03);
    WR8(VDC->data_hi, value);
    SelectVramData();           /* a tail JMP */
    return (SceneTextExit){ .y = index, .y_set = true, .v = high.overflow, .v_set = true };
}

/*
 * @routine 267C:180 Scene58TextGlyphVramAddress
 * @run 6B:8980
 * WHAT IT DOES: Points the VDC at the glyph's VRAM place for both reading and writing: the line's place (by
 * OBJ_START_ARG) plus the glyph's column (OBJ_WORK_G times $40), plus zBiosAl and zTemp08. (Scene $58's overlay.)
 * HOW: Shifts and adds into zTemp02-03; SelectVramWriteAddress and SelectVramReadAddress with the address, then
 * SelectVramData as the tail.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene58TextGlyphVramAddress(uint8_t slot)
{
    return SceneTextGlyphVramAddressAt(0x8980, slot);
}

void abi_Scene58TextGlyphVramAddress(void)
{
    text_exit_shim(Scene58TextGlyphVramAddress(cpu.x));
}

/* SceneTextRiseAt: the body of the places below, at: the place's run address. */
AxisMove SceneTextRiseAt(uint16_t at, uint8_t slot)
{
    AxisMove move;

    jsr_push((uint16_t)(at + 0x3));
    move = ApplyVelocityY(slot);
    jsr_pop();
    return move;
}

/*
 * @routine 267C:1C3 Scene58TextRise
 * @run 6B:89C3
 * WHAT IT DOES: The text object's state 3: moves by its Y speed. (Scene $58's overlay.)
 * HOW: ApplyVelocityY.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
AxisMove Scene58TextRise(uint8_t slot)
{
    return SceneTextRiseAt(0x89C3, slot);
}

void abi_Scene58TextRise(void)
{
    axis_move_exit_shim(Scene58TextRise(cpu.x));
}

/* SceneTextShowAt: the body of the places below, at: the place's run address. */
enum {
    SceneTextShowFrames = 0x4B7,   /* the sprite frame of each line place */
    SceneTextShowSpriteSets = 0x4BD,   /* the sprite set of each line place */
};

SceneTextExit SceneTextShowAt(uint16_t at, uint8_t slot)
{
    SceneTextExit exit = { 0 };
    uint8_t value;

    if (DEC8(OBJ->work_h[slot]) == 0) {
        exit.y = RD8(OBJ->start_arg[slot]);
        exit.y_set = true;
        value = rd8((uint16_t)(at + SceneTextShowFrames + exit.y));
        WR8(OBJ->frame[slot], value);
        value = rd8((uint16_t)(at + SceneTextShowSpriteSets + exit.y));
        WR8(OBJ->sprite_set[slot], value);
        INC8(OBJ->state[slot]);
    }
    return exit;
}

/*
 * @routine 267C:1C7 Scene58TextShow
 * @run 6B:89C7
 * WHAT IT DOES: The text object's state 2: counts OBJ_WORK_H down; at zero takes its frame and sprite set by
 * OBJ_START_ARG and steps the state on. (Scene $58's overlay.)
 * HOW: DEC, two table reads.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene58TextShow(uint8_t slot)
{
    return SceneTextShowAt(0x89C7, slot);
}

void abi_Scene58TextShow(void)
{
    text_exit_shim(Scene58TextShow(cpu.x));
}

/* SceneTextEndAt: the body of the places below, at: the place's run address. */
void SceneTextEndAt(uint16_t at, uint8_t slot)
{
    (void)at;   /* nothing in it moves with its place */
    ClearObject(slot);
}

/*
 * @routine 267C:1DF Scene58TextEnd
 * @run 6B:89DF
 * WHAT IT DOES: The text object's state 4: clears the object. (Scene $58's overlay.)
 * HOW: A tail JMP to ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
void Scene58TextEnd(uint8_t slot)
{
    SceneTextEndAt(0x89DF, slot);
}

void abi_Scene58TextEnd(void)
{
    Scene58TextEnd(cpu.x);
}

/*
 * @routine 267F:003 SceneEffectsVecStep
 * @run 6C:8003
 * WHAT IT DOES: The second entry of the jump table at the start of the overlay at sector $267F: goes to the effect
 * step at $829F.
 * HOW: A JMP to the routine loaded there.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: as the routine jumped to.
 */
void SceneEffectsVecStep(void)
{
    run_routine(0x829F);
}

void abi_SceneEffectsVecStep(void)
{
    SceneEffectsVecStep();
}

/*
 * @routine 2703:248 Scene5AQuakeScroll
 * @run 6B:8248
 * WHAT IT DOES: An object handler (kind 15) of the $5A overlay: in state 0 sets a count of $A1 in OBJ_WORK_D and
 * steps the state on; in state 1 counts it down, shaking the scroll's Y ($3E20) by a random step plus half of $A0
 * less the count, and steps on at zero; after that the shake rides on $50.
 * HOW: A test of the state; NextRandom's low four bits index the shake steps.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
enum {
    Scene5AQuakeScrollSteps = 0x8294,   /* the shake step for each of 16 random values */
};

SceneTextExit Scene5AQuakeScroll(uint8_t slot)
{
    uint8_t state, step, half;
    RandomResult random;
    Sum sum;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        WR8(OBJ->work_d[slot], QUAKE_FRAMES);
        INC8(OBJ->state[slot]);
        return (SceneTextExit){ 0 };
    }
    if (state == 1) {
        if (DEC8(OBJ->work_d[slot]) == 0) {
            INC8(OBJ->state[slot]);
            return (SceneTextExit){ 0 };
        }
        half = (uint8_t)((uint8_t)(QUAKE_FRAMES_FULL - RD8(OBJ->work_d[slot])) >> 1);
        WR8(ZP->temp00, half);
        jsr_push(0x826A);
        random = NextRandom();
        jsr_pop();
        step = (uint8_t)(random.value & SHAKE_STEPS_MASK);
        half = rd8((uint16_t)(Scene5AQuakeScrollSteps + step));
        sum = add_bytes(half, RD8(ZP->temp00), false);
    } else {
        jsr_push(0x827A);
        random = NextRandom();
        jsr_pop();
        step = (uint8_t)(random.value & SHAKE_STEPS_MASK);
        sum = add_bytes(rd8((uint16_t)(Scene5AQuakeScrollSteps + step)), QUAKE_REST_Y, false);
    }
    WR8(SCROLL->y_lo[0x00], sum.value);
    return (SceneTextExit){ .y = step, .y_set = true, .v = sum.overflow, .v_set = true };
}

void abi_Scene5AQuakeScroll(void)
{
    text_exit_shim(Scene5AQuakeScroll(cpu.x));
}

/*
 * @routine 2703:287 Scene5AJitterScroll
 * @run 6B:8287
 * WHAT IT DOES: An object handler (kind 14) of the $5A overlay: sets the scroll's Y ($3E20) to a random shake step.
 * HOW: NextRandom's low four bits index the shake steps.
 * WAITS: no.
 * Entry: nothing. Exit: X kept; Y the step, V from NextRandom.
 */
enum {
    Scene5AJitterScrollSteps = 0x8294,   /* the shake step for each of 16 random values */
};

SceneTextExit Scene5AJitterScroll(void)
{
    RandomResult random;
    uint8_t step, shake;

    jsr_push(0x828A);
    random = NextRandom();
    jsr_pop();
    step = (uint8_t)(random.value & SHAKE_STEPS_MASK);
    shake = rd8((uint16_t)(Scene5AJitterScrollSteps + step));
    WR8(SCROLL->y_lo[0x00], shake);
    return (SceneTextExit){ .y = step, .y_set = true, .v = random.overflow, .v_set = true };
}

void abi_Scene5AJitterScroll(void)
{
    text_exit_shim(Scene5AJitterScroll());
}

/*
 * @routine 2703:6BD Scene5ATextObject
 * @run 6B:86BD
 * WHAT IT DOES: An object handler (kind 1): runs the step of the object's state from the table after it. (Scene
 * $5A's overlay.)
 * HOW: OBJ_STATE doubled indexes five words; a jump through zTemp00.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
void Scene5ATextObject(uint8_t slot)
{
    SceneTextObjectAt(0x86BD, slot);
}

void abi_Scene5ATextObject(void)
{
    Scene5ATextObject(cpu.x);
}

/*
 * @routine 2703:6D9 Scene5ATextStart
 * @run 6B:86D9
 * WHAT IT DOES: The text object's state 0: points the VDC at the line's VRAM place by OBJ_START_ARG, clears $400
 * words there, sets a rising Y speed of -$60, takes the line OBJ_WORK_D names, its sprite attribute from the line's
 * second byte, a wait of $12 in OBJ_WORK_H, and steps the state on. (Scene $5A's overlay.)
 * HOW: SelectVramWriteAddress, a table word into the address port, SelectVramData, a loop of $400 ST1/ST2 zeros;
 * table reads.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene5ATextStart(uint8_t *slot)
{
    return SceneTextStartAt(0x86D9, slot);
}

void abi_Scene5ATextStart(void)
{
    uint8_t slot = cpu.x;

    text_exit_shim(Scene5ATextStart(&slot));
    cpu.x = slot;
}

/*
 * @routine 2703:72B Scene5ATextSkipSpace
 * @run 6B:872B
 * WHAT IT DOES: Steps the pattern line's code on (OBJ_WORK_G), passing a space. (Scene $5A's overlay.)
 * HOW: INC.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
void Scene5ATextSkipSpace(uint8_t slot)
{
    SceneTextSkipSpaceAt(0x872B, slot);
}

void abi_Scene5ATextSkipSpace(void)
{
    Scene5ATextSkipSpace(cpu.x);
}

/*
 * @routine 2703:72F Scene5ATextPatterns
 * @run 6B:872F
 * WHAT IT DOES: A pattern line: for each code of the line copies $40 words of the overlay's pattern bank (from
 * $B000 by the code) to the glyph's VRAM place, skipping code $20; at the line's end the object is placed and its
 * state stepped on. (Scene $5A's overlay.)
 * HOW: The VRAM address set; the code halved into the pattern's address; a loop of $80 bytes to the data port.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene5ATextPatterns(uint8_t slot)
{
    return SceneTextPatternsAt(0x872F, slot);
}

void abi_Scene5ATextPatterns(void)
{
    text_exit_shim(Scene5ATextPatterns(cpu.x));
}

/*
 * @routine 2703:76B Scene5ATextWrite
 * @run 6B:876B
 * WHAT IT DOES: The text object's state 1: counts OBJ_WORK_H down and takes the line again; a line marked by bit 7
 * of the sprite attribute is drawn from the overlay's patterns instead; otherwise the next code of the line
 * (OBJ_WORK_G) is looked up in the card's font into the buffer at $3B40, or a code $E0.. is the blank glyph, and
 * drawn. (Scene $5A's overlay.)
 * HOW: The code's two bytes into zBiosAh and zBiosAl, zBiosB $3B40 and zBiosDh 0, ex_getfnt between PHX and PLX,
 * then the glyph drawn.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene5ATextWrite(uint8_t *slot)
{
    return SceneTextWriteAt(0x876B, slot);
}

void abi_Scene5ATextWrite(void)
{
    uint8_t slot = cpu.x;

    text_exit_shim(Scene5ATextWrite(&slot));
    cpu.x = slot;
}

/*
 * @routine 2703:7A6 Scene5ATextNextGlyph
 * @run 6B:87A6
 * WHAT IT DOES: Draws the glyph in the buffer at $3B40, steps OBJ_WORK_G on, and ends the line when the next code
 * is zero. (Scene $5A's overlay.)
 * HOW: The draw, INC, a read through zTemp10.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene5ATextNextGlyph(uint8_t *slot)
{
    return SceneTextNextGlyphAt(0x87A6, slot);
}

void abi_Scene5ATextNextGlyph(void)
{
    uint8_t slot = cpu.x;

    text_exit_shim(Scene5ATextNextGlyph(&slot));
    cpu.x = slot;
}

/*
 * @routine 2703:7B6 Scene5ATextLineDone
 * @run 6B:87B6
 * WHAT IT DOES: At the end of a line: the line's first byte becomes the object's X, its Y high byte and OBJ_WORK_G
 * are cleared and the state steps on. (Scene $5A's overlay.)
 * HOW: Stores through zTemp10; a compare of X whose branch goes on either way.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
void Scene5ATextLineDone(uint8_t slot)
{
    SceneTextLineDoneAt(0x87B6, slot);
}

void abi_Scene5ATextLineDone(void)
{
    Scene5ATextLineDone(cpu.x);
}

/*
 * @routine 2703:7C8 Scene5ATextReturn
 * @run 6B:87C8
 * WHAT IT DOES: Returns: the end the text steps branch to. (Scene $5A's overlay.)
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing. Exit: everything kept.
 */
void Scene5ATextReturn(void)
{
    SceneTextReturnAt(0x87C8);
}

void abi_Scene5ATextReturn(void)
{
    Scene5ATextReturn();
}

/*
 * @routine 2703:7C9 Scene5ATextBlankGlyph
 * @run 6B:87C9
 * WHAT IT DOES: For a code $E0..: copies the blank glyph's 32 bytes into the buffer at $3B40 and draws it. (Scene
 * $5A's overlay.)
 * HOW: A copy loop, then the draw.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene5ATextBlankGlyph(uint8_t *slot)
{
    return SceneTextBlankGlyphAt(0x87C9, slot);
}

void abi_Scene5ATextBlankGlyph(void)
{
    uint8_t slot = cpu.x;

    text_exit_shim(Scene5ATextBlankGlyph(&slot));
    cpu.x = slot;
}

/*
 * @routine 2703:7F8 Scene5ATextDrawGlyph
 * @run 6B:87F8
 * WHAT IT DOES: Draws the 16 by 16 glyph in the buffer at $3B40 into VRAM: its four 8-line quarters ORed into the
 * tiles at the glyph's place, the right half shifted a bit to the right. (Scene $5A's overlay.)
 * HOW: Four times the VRAM address set and $10 or $0F word pairs read, ORed and written back; the buffer shifted
 * once.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene5ATextDrawGlyph(uint8_t *slot)
{
    return SceneTextDrawGlyphAt(0x87F8, slot);
}

void abi_Scene5ATextDrawGlyph(void)
{
    uint8_t slot = cpu.x;

    text_exit_shim(Scene5ATextDrawGlyph(&slot));
    cpu.x = slot;
}

/*
 * @routine 2704:082 Scene5ATextShiftGlyph
 * @run 6B:8882
 * WHAT IT DOES: Shifts the 32-byte glyph buffer at $3B40 right by one bit, a word at a time. (Scene $5A's overlay.)
 * HOW: A loop of LSR and ROR, X kept.
 * WAITS: no.
 * Entry: X the object, pushed around the loop. Exit: X the object.
 */
uint8_t Scene5ATextShiftGlyph(uint8_t x)
{
    return SceneTextShiftGlyphAt(0x8882, x);
}

void abi_Scene5ATextShiftGlyph(void)
{
    cpu.x = Scene5ATextShiftGlyph(cpu.x);
}

/*
 * @routine 2704:092 Scene5ATextGlyphVramAddress
 * @run 6B:8892
 * WHAT IT DOES: Points the VDC at the glyph's VRAM place for both reading and writing: the line's place (by
 * OBJ_START_ARG) plus the glyph's column (OBJ_WORK_G times $40), plus zBiosAl and zTemp08. (Scene $5A's overlay.)
 * HOW: Shifts and adds into zTemp02-03; SelectVramWriteAddress and SelectVramReadAddress with the address, then
 * SelectVramData as the tail.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene5ATextGlyphVramAddress(uint8_t slot)
{
    return SceneTextGlyphVramAddressAt(0x8892, slot);
}

void abi_Scene5ATextGlyphVramAddress(void)
{
    text_exit_shim(Scene5ATextGlyphVramAddress(cpu.x));
}

/*
 * @routine 2704:0D5 Scene5ATextRise
 * @run 6B:88D5
 * WHAT IT DOES: The text object's state 3: moves by its Y speed. (Scene $5A's overlay.)
 * HOW: ApplyVelocityY.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
AxisMove Scene5ATextRise(uint8_t slot)
{
    return SceneTextRiseAt(0x88D5, slot);
}

void abi_Scene5ATextRise(void)
{
    axis_move_exit_shim(Scene5ATextRise(cpu.x));
}

/*
 * @routine 2704:0D9 Scene5ATextShow
 * @run 6B:88D9
 * WHAT IT DOES: The text object's state 2: counts OBJ_WORK_H down; at zero takes its frame and sprite set by
 * OBJ_START_ARG and steps the state on. (Scene $5A's overlay.)
 * HOW: DEC, two table reads.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
SceneTextExit Scene5ATextShow(uint8_t slot)
{
    return SceneTextShowAt(0x88D9, slot);
}

void abi_Scene5ATextShow(void)
{
    text_exit_shim(Scene5ATextShow(cpu.x));
}

/*
 * @routine 2704:0F1 Scene5ATextEnd
 * @run 6B:88F1
 * WHAT IT DOES: The text object's state 4: clears the object. (Scene $5A's overlay.)
 * HOW: A tail JMP to ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X the object; Y and V as its last instruction or call that sets them left them.
 */
void Scene5ATextEnd(uint8_t slot)
{
    SceneTextEndAt(0x88F1, slot);
}

void abi_Scene5ATextEnd(void)
{
    Scene5ATextEnd(cpu.x);
}
