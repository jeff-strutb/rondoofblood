/*
 * The list channels of the ending's effect overlay, in the versions of it no read the game makes can load (sectors
 * 0441, 0651, 1231, 1A31 and 1B91). Eight channels (ListChannels, $3C80 up) each hold a kind: kind 1 plays a list of
 * VRAM lists with a hold timer between them, kind 3 steps a list of VRAM copies, any other kind runs one VRAM list and
 * frees the channel. RunListChannel is the same code in every version but for the table of kind 3's lists, so it is
 * one body here with the table as its argument. AddToListWord at $8133 is the same bytes in every version as the 00C5
 * overlay's, whose C (layers.c) it calls.
 */
#include "machine.h"
#include "access.h"
#include "routines.h"
#include "vram_update.h"
#include "layers.h"
#include "list_channels_census.h"

enum {
    KIND_LIST = 1, KIND_COPIES = 3, LIST_END = 0xFF, LIST_RESTART = 0xFE,
    COPY_HOLD = 0, COPY_SHIFTED = 1, COPY_RESTART = 2, COPY_PLAIN_STEP = 6, COPY_SHIFTED_STEP = 5,
    LIST_WORD_STEP = 2, PAUSED_BIT = 0x01, CHANNEL_LISTS = 0x9800
};


static ChannelExit channel_exit(uint8_t a, uint8_t x, uint8_t nz)
{
    ChannelExit exit = { 0 };

    exit.a = a;
    exit.x = x;
    exit.nz = nz;
    return exit;
}

static void channel_exit_shim(ChannelExit exit)
{
    cpu.x = exit.x;
    if (exit.left) {
        abi_nz(exit.x);         /* the PLX after the list; the STZs that follow leave the flags */
        return;
    }
    cpu.a = exit.a;
    abi_nz(exit.nz);
    if (exit.y_set) {
        cpu.y = exit.y;
    }
    if (exit.c_set) {
        abi_flag(P_C, exit.c);
    }
    if (exit.v_set) {
        abi_flag(P_V, exit.v);
    }
}

/* A VRAM list's exit as a channel's. */
static ChannelExit from_vram(VramExit out, uint8_t slot)
{
    ChannelExit exit = channel_exit(out.a, out.x, 0);

    (void)slot;
    exit.left = out.left;
    exit.y = out.y;
    exit.c = out.carry;
    exit.v = out.overflow;
    exit.y_set = exit.c_set = exit.v_set = true;
    return exit;
}

/* The channel's four bytes zeroed: the end of a list, and of a one-list kind. */
static void free_channel(uint8_t slot)
{
    WR8(LCH->kind[slot], 0);
    WR8(LCH->list[slot], 0);
    WR8(LCH->hold[slot], 0);
    WR8(LCH->place[slot], 0);
}

/* The hold timer counted down: A the timer read, N and Z from the decrement (DEC abs,X). */
static ChannelExit hold_down(uint8_t timer, uint8_t slot)
{
    uint8_t left = DEC8(LCH->hold[slot]);

    return channel_exit(timer, slot, left);
}

/* Kind 3's list word, from the table of copy lists, indexed by the channel's list number doubled; the ASL and TAY
 * leave Y that index and C the number's bit 7. */
typedef struct { uint8_t y; bool carry; } CopyListLoad;

static CopyListLoad load_copy_list(uint16_t table, uint8_t slot)
{
    uint8_t list = RD8(LCH->list[slot]);
    CopyListLoad load = { (uint8_t)(list << 1), (list & 0x80) != 0 };

    WR8(LCH->word_lo[slot], rd8((uint16_t)(table + load.y)));
    WR8(LCH->word_hi[slot], rd8((uint16_t)(table + 1 + load.y)));
    return load;
}

/* The VDC's selects before a copy: the control register's high byte cleared, then the read address. */
static void select_copy_read(uint16_t clear_ret, uint16_t read_ret)
{
    jsr_push(clear_ret);
    ClearVdcControlHigh();
    jsr_pop();
    jsr_push(read_ret);
    SelectVramReadAddress();
    jsr_pop();
}

/* COUNT words read from the VRAM's read port and written back through the write port, the count in the list at Y. */
static void copy_words(uint8_t y)
{
    uint8_t count = RD8_PTR_Y(ZP->temp00, y);
    uint8_t value;

    do {
        value = RD8(VDC->data_lo);
        WR8(VDC->data_lo, value);
        value = RD8(VDC->data_hi);
        WR8(VDC->data_hi, value);
        count--;
    } while (count != 0);
}

/* Kind 3: the list of VRAM copies at the channel's list word, one entry after another until a hold or the end. */
static ChannelExit run_copies(uint16_t table, uint8_t slot, uint8_t y, bool c, bool v)
{
    ChannelExit exit;
    Sum high;
    CopyListLoad load;
    uint8_t op, value, step, moved;

    if ((RD8(ZP->paused) & PAUSED_BIT) != 0) {
        exit = channel_exit(0, slot, 0);
        exit.y = y;
        return exit;
    }
    if (RD8(LCH->place[slot]) == 0) {
        INC8(LCH->place[slot]);
        load = load_copy_list(table, slot);
        y = load.y;
        c = load.carry;
    } else {
        value = RD8(LCH->hold[slot]);
        if (value != 0) {
            return hold_down(value, slot);
        }
    }
    for (;;) {
        WR8(ZP->temp00, RD8(LCH->word_lo[slot]));
        WR8(ZP->temp01, RD8(LCH->word_hi[slot]));
        op = RD8_PTR(ZP->temp00);
        if ((op & 0x80) != 0) {
            free_channel(slot);
            exit = channel_exit(op, slot, op);
            exit.y = y;
            exit.y_set = true;
            exit.c = c;
            exit.c_set = true;
            exit.v = v;
            exit.v_set = true;
            return exit;
        }
        if (op == COPY_HOLD) {
            y = 1;
            WR8(LCH->hold[slot], RD8_PTR_Y(ZP->temp00, y));
            high = AddToListWord(LIST_WORD_STEP, slot);     /* falls through into it: no frame */
            exit = channel_exit(high.value, slot, high.value);
            exit.y = y;
            exit.c = high.carry;
            exit.v = high.overflow;
            exit.y_set = exit.c_set = exit.v_set = true;
            return exit;
        }
        if (op == COPY_RESTART) {
            load = load_copy_list(table, slot);
            y = load.y;
            c = load.carry;
            continue;
        }
        if (op == COPY_SHIFTED) {
            select_copy_read(0x80E2, 0x80E5);
            y = 3;
            value = RD8_PTR_Y(ZP->temp00, y);
            push8(value);
            WR8(VDC->data_lo, (uint8_t)(value & 0xF0));
            y = 1;
            WR8(VDC->data_hi, RD8_PTR_Y(ZP->temp00, y));
            jsr_push(0x80F9);
            SelectVramWriteAddress();
            jsr_pop();
            value = pull8();
            WR8(VDC->data_lo, (uint8_t)((value & 0x0F) << 4));
            y++;
            WR8(VDC->data_hi, RD8_PTR_Y(ZP->temp00, y));
            jsr_push(0x810C);
            SelectVramData();
            jsr_pop();
            push8(slot);
            step = COPY_SHIFTED_STEP;
            y = 4;
        } else {
            select_copy_read(0x80B7, 0x80BA);
            y = 1;
            WR8(VDC->data_lo, RD8_PTR_Y(ZP->temp00, y));
            y++;
            WR8(VDC->data_hi, RD8_PTR_Y(ZP->temp00, y));
            jsr_push(0x80CA);
            SelectVramWriteAddress();
            jsr_pop();
            y++;
            WR8(VDC->data_lo, RD8_PTR_Y(ZP->temp00, y));
            y++;
            WR8(VDC->data_hi, RD8_PTR_Y(ZP->temp00, y));
            jsr_push(0x80D9);
            SelectVramData();
            jsr_pop();
            y++;
            push8(slot);
            step = COPY_PLAIN_STEP;
        }
        copy_words(y);
        y = 0;
        moved = pull8();
        slot = moved;
        jsr_push(0x8127);
        high = AddToListWord(step, slot);
        jsr_pop();
        c = high.carry;
        v = high.overflow;
    }
}

/* The VRAM list entry a program's runner calls. */
typedef VramExit (*VramFromIndex)(uint8_t a, uint8_t x, bool negative, bool carry, bool overflow);

/* Kind 1: while the hold lasts it counts down; else the next VRAM list of the channel's list (through the overlay's
 * table of lists at $9800), the hold set from it; the end frees the channel, and $FE starts it again. */
static ChannelExit run_lists(VramFromIndex from_index, uint8_t slot, uint8_t y_in, bool c, bool v, bool *again)
{
    ChannelExit exit;
    uint8_t value, y;

    *again = false;
    value = RD8(LCH->hold[slot]);
    if (value != 0) {
        exit = hold_down(value, slot);
        exit.y = y_in;
        return exit;
    }
    WR8(ZP->bios_a.lo, rd8(CHANNEL_LISTS));
    WR8(ZP->bios_a.hi, rd8(CHANNEL_LISTS + 1));
    y = (uint8_t)(RD8(LCH->list[slot]) << 1);
    WR8(ZP->temp00, RD8_PTR_Y(ZP->bios_a.lo, y));
    y++;
    WR8(ZP->temp01, RD8_PTR_Y(ZP->bios_a.lo, y));
    y = (uint8_t)(RD8(LCH->place[slot]) << 1);
    value = RD8_PTR_Y(ZP->temp00, y);
    if (value == LIST_END) {
        free_channel(slot);
        exit = channel_exit(value, slot, 0);
        exit.y = y;
        exit.c = true;
        exit.y_set = exit.c_set = true;
        return exit;
    }
    if (value == LIST_RESTART) {
        WR8(LCH->hold[slot], 0);
        WR8(LCH->place[slot], 0);
        *again = true;
        exit = channel_exit(value, slot, 0);
        return exit;
    }
    WR8(LCH->hold[slot], value);
    INC8(LCH->place[slot]);
    y++;
    value = RD8_PTR_Y(ZP->temp00, y);
    (void)c;
    return from_vram(from_index(value, slot, (value & 0x80) != 0, false, v), slot);
}

/* Any other kind: the channel's VRAM list, then the channel freed. */
static ChannelExit run_once(VramFromIndex from_index, uint8_t slot, bool c, bool v)
{
    ChannelExit exit;
    uint8_t list = RD8(LCH->list[slot]);

    push8(slot);
    jsr_push(0x8026);
    exit = from_vram(from_index(list, slot, (list & 0x80) != 0, c, v), slot);
    jsr_pop();
    slot = pull8();
    free_channel(slot);
    exit.x = slot;
    exit.nz = slot;             /* the PLX's, kept by the STZs */
    return exit;
}

/* RunListChannel's body: the kind in A picks the path; a $FE in a kind 1 list runs the routine again from its top
 * with A $FE, which takes the other-kind path. */
static ChannelExit run_list_channel(uint16_t table, uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    ChannelExit exit;
    bool again;

    for (;;) {
        if (kind == KIND_LIST) {
            exit = run_lists(VramListFromIndex, slot, y, c, v, &again);
            if (!again) {
                if (!exit.c_set) {
                    exit.c = c;
                    exit.c_set = true;
                }
                return exit;
            }
            kind = LIST_RESTART;
            c = true;           /* the CMP #$FE that matched */
            continue;
        }
        if (kind == KIND_COPIES) {
            exit = run_copies(table, slot, y, c, v);
            return exit;
        }
        return run_once(VramListFromIndex, slot, c, v);
    }
}

/* The body for any version of the overlay, with the address of its table of kind 3's copy lists: the census versions below
 * and the loaded ones (00C5, 0111 and the rest) serve through it. */
ChannelExit RunListChannelBody(uint16_t table, uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    return run_list_channel(table, kind, slot, y, c, v);
}

/* What a list channel run leaves, set on the registers. */
void ChannelExitShim(ChannelExit exit)
{
    channel_exit_shim(exit);
}

static ChannelExit abi_run_list_channel(uint16_t table)
{
    return run_list_channel(table, cpu.a, cpu.x, cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);
}

/*
 * @routine 0441:018 RunListChannel0441
 * @run 6C:8018
 * @stop 8133
 * @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 0441, so these bytes are never in memory.
 * Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
 * the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
 * five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
 * on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
 * run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
 * left there, not these bytes.
 *
 * WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
 * list of VRAM copies (its lists from the table at $8E6A), any other runs one VRAM list and frees the channel.
 * HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
 * from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
 * the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
 * a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
 * a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
 * WAITS: no.
 * Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
 * liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
 * census_list_channels_0441.txt, every path); every lifted line reached. The draft's line for $80FA is reported
 * unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
 */
ChannelExit RunListChannel0441(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    return run_list_channel(0x8E6A, kind, slot, y, c, v);
}

void abi_RunListChannel0441(void)
{
    channel_exit_shim(abi_run_list_channel(0x8E6A));
}

/*
 * @routine 0651:018 RunListChannel0651
 * @run 6C:8018
 * @stop 8133
 * @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 0651, so these bytes are never in memory.
 * Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
 * the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
 * five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
 * on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
 * run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
 * left there, not these bytes.
 *
 * WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
 * list of VRAM copies (its lists from the table at $8DC1), any other runs one VRAM list and frees the channel.
 * HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
 * from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
 * the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
 * a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
 * a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
 * WAITS: no.
 * Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
 * liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
 * census_list_channels_0651.txt, every path); every lifted line reached. The draft's line for $80FA is reported
 * unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
 */
ChannelExit RunListChannel0651(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    return run_list_channel(0x8DC1, kind, slot, y, c, v);
}

void abi_RunListChannel0651(void)
{
    channel_exit_shim(abi_run_list_channel(0x8DC1));
}

/*
 * @routine 1231:018 RunListChannel1231
 * @run 6C:8018
 * @stop 8133
 * @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 1231, so these bytes are never in memory.
 * Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
 * the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
 * five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
 * on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
 * run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
 * left there, not these bytes.
 *
 * WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
 * list of VRAM copies (its lists from the table at $8EA0), any other runs one VRAM list and frees the channel.
 * HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
 * from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
 * the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
 * a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
 * a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
 * WAITS: no.
 * Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
 * liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
 * census_list_channels_1231.txt, every path); every lifted line reached. The draft's line for $80FA is reported
 * unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
 */
ChannelExit RunListChannel1231(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    return run_list_channel(0x8EA0, kind, slot, y, c, v);
}

void abi_RunListChannel1231(void)
{
    channel_exit_shim(abi_run_list_channel(0x8EA0));
}

/*
 * @routine 1A31:018 RunListChannel1A31
 * @run 6C:8018
 * @stop 8133
 * @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 1A31, so these bytes are never in memory.
 * Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
 * the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
 * five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
 * on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
 * run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
 * left there, not these bytes.
 *
 * WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
 * list of VRAM copies (its lists from the table at $8E9A), any other runs one VRAM list and frees the channel.
 * HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
 * from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
 * the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
 * a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
 * a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
 * WAITS: no.
 * Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
 * liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
 * census_list_channels_1A31.txt, every path); every lifted line reached. The draft's line for $80FA is reported
 * unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
 */
ChannelExit RunListChannel1A31(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    return run_list_channel(0x8E9A, kind, slot, y, c, v);
}

void abi_RunListChannel1A31(void)
{
    channel_exit_shim(abi_run_list_channel(0x8E9A));
}

/*
 * @routine 1B91:018 RunListChannel1B91
 * @run 6C:8018
 * @stop 8133
 * @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 1B91, so these bytes are never in memory.
 * Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
 * the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
 * five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
 * on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
 * run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
 * left there, not these bytes.
 *
 * WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
 * list of VRAM copies (its lists from the table at $8CF2), any other runs one VRAM list and frees the channel.
 * HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
 * from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
 * the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
 * a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
 * a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
 * WAITS: no.
 * Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
 * liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
 * census_list_channels_1B91.txt, every path); every lifted line reached. The draft's line for $80FA is reported
 * unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
 */
ChannelExit RunListChannel1B91(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    return run_list_channel(0x8CF2, kind, slot, y, c, v);
}

void abi_RunListChannel1B91(void)
{
    channel_exit_shim(abi_run_list_channel(0x8CF2));
}

/*
 * @routine 25F7:018 RunListChannel25F7
 * @run 6C:8018
 * @stop 8133
 * @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 25F7, so these bytes are never in memory.
 * Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
 * the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
 * five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
 * on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
 * run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
 * left there, not these bytes.
 *
 * WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
 * list of VRAM copies (its lists from the table at $829F), any other runs one VRAM list and frees the channel.
 * HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
 * from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
 * the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
 * a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
 * a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
 * WAITS: no.
 * Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
 */
ChannelExit RunListChannel25F7(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    return run_list_channel(0x829F, kind, slot, y, c, v);
}

void abi_RunListChannel25F7(void)
{
    channel_exit_shim(abi_run_list_channel(0x829F));
}

/*
 * @routine 1CF1:018 RunListChannel1CF1
 * @run 6C:8018
 * @stop 8133
 * @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
 * Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
 * the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
 * five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
 * on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
 * run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
 * left there, not these bytes.
 *
 * WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
 * list of VRAM copies (its lists from the table at $9049), any other runs one VRAM list and frees the channel.
 * HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
 * from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
 * the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
 * a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
 * a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
 * WAITS: no.
 * Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
 */
ChannelExit RunListChannel1CF1(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    return run_list_channel(0x9049, kind, slot, y, c, v);
}

void abi_RunListChannel1CF1(void)
{
    channel_exit_shim(abi_run_list_channel(0x9049));
}

/*
 * The list programs nothing loads at 14E1, 1531 and 1551 (system/vram_update.c has the interpreter). Their kind 3 has
 * no plain copy: a hold, the shifted copy, and anything else starts the list again; 14E1 and 1551 free the channel
 * for an op of $80 or more, 1531 does not.
 */
static const VramBuild VRAM_1531 = { 0x814E, 0x8151, 0x816E, 0x8175, 0x8180, (uint16_t)-0x4A, false, false };
static const VramBuild VRAM_14E1 = { 0x8159, 0x815C, 0x8179, 0x8180, 0x818B, (uint16_t)-0x3F, true, false };


/*
 * @routine 1531:10F VramListFromTable1531
 * @run 6C:810F
 * WHAT IT DOES: Runs the VRAM list whose number is in A, for a number of $80 or more, in the list program at sector
 * 1531: its own table gives the pointer.
 * HOW: VramListFromOwnAt with this program's table and build.
 * WAITS: no.
 * Entry: A the list number. Exit: as VramListRun.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramListFromTable1531(uint8_t a, uint8_t x, bool overflow)
{
    return VramListFromOwnAt(&VRAM_1531, 0x8EDC, a, x, overflow);
}

void abi_VramListFromTable1531(void)
{
    VramExitShim(VramListFromTable1531(cpu.a, cpu.x, (cpu.p & P_V) != 0));
}

/*
 * @routine 1531:11E VramListFromIndex1531
 * @run 6C:811E
 * WHAT IT DOES: Runs the VRAM list whose number is in A, in the list program at sector 1531.
 * HOW: A number of $80 or more branches to the program's own table; else the pointer from the table at $9802, and on
 * into the list loop.
 * WAITS: no.
 * Entry: A the list number; N, which picks the program's own table, from the load of it. Exit: as VramListRun.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramListFromIndex1531(uint8_t a, uint8_t x, bool negative, bool overflow)
{
    if (negative) {                            /* BMI: N as the caller's load of A left it */
        return VramListFromTable1531(a, x, overflow);
    }
    return VramListFromIndexAt(&VRAM_1531, a, x, overflow);
}

void abi_VramListFromIndex1531(void)
{
    VramExitShim(VramListFromIndex1531(cpu.a, cpu.x, (cpu.p & P_N) != 0, (cpu.p & P_V) != 0));
}

/*
 * @routine 1531:136 VramListRun1531
 * @run 6C:8136
 * WHAT IT DOES: Runs the VRAM list at zp $14, Y its place, in the list program at sector 1531: each entry maps its
 * tile bank, sets the VRAM write address, and copies words or runs a stream of commands, until $FF. The bank byte is
 * taken as it is.
 * HOW: The list loop with this build's calls and bank rules.
 * WAITS: no.
 * Entry: zp $14 the list, Y the place. Exit: A $FF, C and Z set, N clear; X, Y and V as the last entry leaves them.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramListRun1531(uint8_t x, uint8_t y, bool carry, bool overflow)
{
    return VramListRunAt(&VRAM_1531, x, y, carry, overflow);
}

void abi_VramListRun1531(void)
{
    VramExitShim(VramListRun1531(cpu.x, cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0));
}

/*
 * @routine 1531:183 VramCommandsFetch1531
 * @run 6C:8183
 * WHAT IT DOES: As VramCommandsFetch (00C5:1CD), moved to this address in the list program at sector 1531.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsFetch.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsFetch1531(bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_1531, VRAM_COMMAND_FETCH, 0, 0, carry, overflow);
}

void abi_VramCommandsFetch1531(void)
{
    VramExit out = VramCommandsFetch1531((cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 1531:1B7 VramCommandsNext1531
 * @run 6C:81B7
 * WHAT IT DOES: As VramCommandsNext (00C5:201), moved to this address in the list program at sector 1531.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsNext.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsNext1531(uint8_t y, bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_1531, VRAM_COMMAND_NEXT, 0, y, carry, overflow);
}

void abi_VramCommandsNext1531(void)
{
    VramExit out = VramCommandsNext1531(cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 1531:1C4 VramCommandsRepeat1531
 * @run 6C:81C4
 * WHAT IT DOES: As VramCommandsRepeat (00C5:20E), moved to this address in the list program at sector 1531.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsRepeat.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsRepeat1531(uint8_t a, uint8_t y, bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_1531, VRAM_COMMAND_REPEAT, a, y, carry, overflow);
}

void abi_VramCommandsRepeat1531(void)
{
    VramExit out = VramCommandsRepeat1531(cpu.a, cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 1531:1E1 VramCommandsPairs1531
 * @run 6C:81E1
 * WHAT IT DOES: As VramCommandsPairs (00C5:22B), moved to this address in the list program at sector 1531.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsPairs.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsPairs1531(uint8_t y, bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_1531, VRAM_COMMAND_PAIRS, 0, y, carry, overflow);
}

void abi_VramCommandsPairs1531(void)
{
    VramExit out = VramCommandsPairs1531(cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 1531:1FD VramCommandsAddressAdd1531
 * @run 6C:81FD
 * WHAT IT DOES: As VramCommandsAddressAdd (00C5:247), moved to this address in the list program at sector 1531.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsAddressAdd.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsAddressAdd1531(uint8_t y, bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_1531, VRAM_COMMAND_ADDRESS_ADD, 0, y, carry, overflow);
}

void abi_VramCommandsAddressAdd1531(void)
{
    VramExit out = VramCommandsAddressAdd1531(cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 1531:21C VramCommandsAddress1531
 * @run 6C:821C
 * WHAT IT DOES: As VramCommandsAddress (00C5:266), moved to this address in the list program at sector 1531.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsAddress.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsAddress1531(uint8_t y, bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_1531, VRAM_COMMAND_ADDRESS, 0, y, carry, overflow);
}

void abi_VramCommandsAddress1531(void)
{
    VramExit out = VramCommandsAddress1531(cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 14E1:111 VramListFromTable14E1
 * @run 6C:8111
 * WHAT IT DOES: Runs the VRAM list whose number is in A, for a number of $80 or more, in the list program at sector
 * 14E1: its own table gives the pointer.
 * HOW: VramListFromOwnAt with this program's table and build.
 * WAITS: no.
 * Entry: A the list number. Exit: as VramListRun.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramListFromTable14E1(uint8_t a, uint8_t x, bool overflow)
{
    return VramListFromOwnAt(&VRAM_14E1, 0x8F98, a, x, overflow);
}

void abi_VramListFromTable14E1(void)
{
    VramExitShim(VramListFromTable14E1(cpu.a, cpu.x, (cpu.p & P_V) != 0));
}

/*
 * @routine 14E1:120 VramListFromIndex14E1
 * @run 6C:8120
 * WHAT IT DOES: Runs the VRAM list whose number is in A, in the list program at sector 14E1.
 * HOW: A number of $80 or more branches to the program's own table; else the pointer from the table at $9802, and on
 * into the list loop.
 * WAITS: no.
 * Entry: A the list number; N, which picks the program's own table, from the load of it. Exit: as VramListRun.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramListFromIndex14E1(uint8_t a, uint8_t x, bool negative, bool overflow)
{
    if (negative) {                            /* BMI: N as the caller's load of A left it */                            /* BMI $8111: 1551 holds these bytes with its own table there */
        if (resident_at(0x8111) == DISC(0x1551, 0x111)) {
            return VramListFromTable1551(a, x, overflow);
        }
        return VramListFromTable14E1(a, x, overflow);
    }
    return VramListFromIndexAt(&VRAM_14E1, a, x, overflow);
}

void abi_VramListFromIndex14E1(void)
{
    VramExitShim(VramListFromIndex14E1(cpu.a, cpu.x, (cpu.p & P_N) != 0, (cpu.p & P_V) != 0));
}

/*
 * @routine 14E1:138 VramListRun14E1
 * @run 6C:8138
 * WHAT IT DOES: Runs the VRAM list at zp $14, Y its place, in the list program at sector 14E1: each entry maps its
 * tile bank, sets the VRAM write address, and copies words or runs a stream of commands, until $FF. A bank of 0
 * becomes $31 when bit 0 of zIdleFlag is set.
 * HOW: The list loop with this build's calls and bank rules.
 * WAITS: no.
 * Entry: zp $14 the list, Y the place. Exit: A $FF, C and Z set, N clear; X, Y and V as the last entry leaves them.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramListRun14E1(uint8_t x, uint8_t y, bool carry, bool overflow)
{
    return VramListRunAt(&VRAM_14E1, x, y, carry, overflow);
}

void abi_VramListRun14E1(void)
{
    VramExitShim(VramListRun14E1(cpu.x, cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0));
}

/*
 * @routine 14E1:18E VramCommandsFetch14E1
 * @run 6C:818E
 * WHAT IT DOES: As VramCommandsFetch (00C5:1CD), moved to this address in the list program at sector 14E1.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsFetch.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsFetch14E1(bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_14E1, VRAM_COMMAND_FETCH, 0, 0, carry, overflow);
}

void abi_VramCommandsFetch14E1(void)
{
    VramExit out = VramCommandsFetch14E1((cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 14E1:1C2 VramCommandsNext14E1
 * @run 6C:81C2
 * WHAT IT DOES: As VramCommandsNext (00C5:201), moved to this address in the list program at sector 14E1.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsNext.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsNext14E1(uint8_t y, bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_14E1, VRAM_COMMAND_NEXT, 0, y, carry, overflow);
}

void abi_VramCommandsNext14E1(void)
{
    VramExit out = VramCommandsNext14E1(cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 14E1:1CF VramCommandsRepeat14E1
 * @run 6C:81CF
 * WHAT IT DOES: As VramCommandsRepeat (00C5:20E), moved to this address in the list program at sector 14E1.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsRepeat.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsRepeat14E1(uint8_t a, uint8_t y, bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_14E1, VRAM_COMMAND_REPEAT, a, y, carry, overflow);
}

void abi_VramCommandsRepeat14E1(void)
{
    VramExit out = VramCommandsRepeat14E1(cpu.a, cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 14E1:1EC VramCommandsPairs14E1
 * @run 6C:81EC
 * WHAT IT DOES: As VramCommandsPairs (00C5:22B), moved to this address in the list program at sector 14E1.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsPairs.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsPairs14E1(uint8_t y, bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_14E1, VRAM_COMMAND_PAIRS, 0, y, carry, overflow);
}

void abi_VramCommandsPairs14E1(void)
{
    VramExit out = VramCommandsPairs14E1(cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 14E1:208 VramCommandsAddressAdd14E1
 * @run 6C:8208
 * WHAT IT DOES: As VramCommandsAddressAdd (00C5:247), moved to this address in the list program at sector 14E1.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsAddressAdd.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsAddressAdd14E1(uint8_t y, bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_14E1, VRAM_COMMAND_ADDRESS_ADD, 0, y, carry, overflow);
}

void abi_VramCommandsAddressAdd14E1(void)
{
    VramExit out = VramCommandsAddressAdd14E1(cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 14E1:227 VramCommandsAddress14E1
 * @run 6C:8227
 * WHAT IT DOES: As VramCommandsAddress (00C5:266), moved to this address in the list program at sector 14E1.
 * HOW: The command loop, its calls pushing this build's return addresses.
 * WAITS: no.
 * Entry, exit: as VramCommandsAddress.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramCommandsAddress14E1(uint8_t y, bool carry, bool overflow)
{
    return VramCommandsAt(&VRAM_14E1, VRAM_COMMAND_ADDRESS, 0, y, carry, overflow);
}

void abi_VramCommandsAddress14E1(void)
{
    VramExit out = VramCommandsAddress14E1(cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);

    out.x = cpu.x;
    VramExitShim(out);
}

/*
 * @routine 1551:111 VramListFromTable1551
 * @run 6C:8111
 * WHAT IT DOES: As VramListFromTable14E1 with the table at $91A9, in the list program at sector 1551.
 * HOW: VramListFromOwnAt; the build is 14E1's, whose bytes the loop is.
 * WAITS: no.
 * Entry: A the list number. Exit: as VramListRun.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
VramExit VramListFromTable1551(uint8_t a, uint8_t x, bool overflow)
{
    return VramListFromOwnAt(&VRAM_14E1, 0x91A9, a, x, overflow);
}

void abi_VramListFromTable1551(void)
{
    VramExitShim(VramListFromTable1551(cpu.a, cpu.x, (cpu.p & P_V) != 0));
}

typedef struct {
    uint16_t copy_table;
    uint16_t clear_ret, read_ret, write_ret, data_ret, add_ret;
    bool negative_frees;
    VramFromIndex from_index;
} EightChannels;

/* Kind 3 of these programs. */
static ChannelExit run_copies_eight(const EightChannels *build, uint8_t slot, uint8_t y, bool c, bool v)
{
    ChannelExit exit;
    Sum high;
    CopyListLoad load;
    uint8_t paused, op, value;
    bool restart;

    paused = RD8(ZP->paused);
    if (paused != 0) {
        exit = channel_exit(paused, slot, paused);
        exit.y = y;
        return exit;
    }
    restart = RD8(LCH->place[slot]) == 0;
    if (restart) {
        INC8(LCH->place[slot]);
    } else {
        value = RD8(LCH->hold[slot]);
        if (value != 0) {
            return hold_down(value, slot);
        }
    }
    for (;;) {
        if (restart) {
            load = load_copy_list(build->copy_table, slot);
            y = load.y;
            c = load.carry;
            restart = false;
        }
        WR8(ZP->temp00, RD8(LCH->word_lo[slot]));
        WR8(ZP->temp01, RD8(LCH->word_hi[slot]));
        op = RD8_PTR(ZP->temp00);
        if (build->negative_frees && (op & 0x80) != 0) {
            free_channel(slot);
            exit = channel_exit(op, slot, op);
            exit.y = y;
            exit.y_set = true;
            exit.c = c;
            exit.c_set = true;
            exit.v = v;
            exit.v_set = true;
            return exit;
        }
        if (op == COPY_HOLD) {
            y = 1;
            WR8(LCH->hold[slot], RD8_PTR_Y(ZP->temp00, y));
            high = AddToListWord(LIST_WORD_STEP, slot);     /* falls through into it: no frame */
            exit = channel_exit(high.value, slot, high.value);
            exit.y = y;
            exit.c = high.carry;
            exit.v = high.overflow;
            exit.y_set = exit.c_set = exit.v_set = true;
            return exit;
        }
        if (op != COPY_SHIFTED) {
            restart = true;
            continue;
        }
        select_copy_read(build->clear_ret, build->read_ret);
        y = 3;
        value = RD8_PTR_Y(ZP->temp00, y);
        push8(value);
        WR8(VDC->data_lo, (uint8_t)(value & 0xF0));
        y = 1;
        WR8(VDC->data_hi, RD8_PTR_Y(ZP->temp00, y));
        jsr_push(build->write_ret);
        SelectVramWriteAddress();
        jsr_pop();
        value = pull8();
        WR8(VDC->data_lo, (uint8_t)((value & 0x0F) << 4));
        y++;
        WR8(VDC->data_hi, RD8_PTR_Y(ZP->temp00, y));
        jsr_push(build->data_ret);
        SelectVramData();
        jsr_pop();
        copy_words(4);
        y = 0;
        jsr_push(build->add_ret);
        high = AddToListWord(COPY_SHIFTED_STEP, slot);
        jsr_pop();
        c = high.carry;
        v = high.overflow;
    }
}

/* The runner of these programs: as run_list_channel, with their own kind 3 and VRAM list calls. */
static ChannelExit run_channel_eight(const EightChannels *build, uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    ChannelExit exit;
    bool again;

    for (;;) {
        if (kind == KIND_LIST) {
            exit = run_lists(build->from_index, slot, y, c, v, &again);
            if (!again) {
                if (!exit.c_set) {
                    exit.c = c;
                    exit.c_set = true;
                }
                return exit;
            }
            kind = LIST_RESTART;
            c = true;           /* the CMP #$FE that matched */
            continue;
        }
        if (kind == KIND_COPIES) {
            return run_copies_eight(build, slot, y, c, v);
        }
        return run_once(build->from_index, slot, c, v);
    }
}

static VramExit from_index_1531(uint8_t a, uint8_t x, bool negative, bool carry, bool overflow)
{
    (void)carry;
    return VramListFromIndex1531(a, x, negative, overflow);
}

static VramExit from_index_14e1(uint8_t a, uint8_t x, bool negative, bool carry, bool overflow)
{
    (void)carry;
    return VramListFromIndex14E1(a, x, negative, overflow);
}

static const EightChannels CHANNELS_1531 = { 0x8E98, 0x80B3, 0x80B6, 0x80CA, 0x80DD, 0x80F5, false, from_index_1531 };
static const EightChannels CHANNELS_14E1 = { 0x8F98, 0x80B5, 0x80B8, 0x80CC, 0x80DF, 0x80F7, true, from_index_14e1 };
static const EightChannels CHANNELS_1551 = { 0x9165, 0x80B5, 0x80B8, 0x80CC, 0x80DF, 0x80F7, true, from_index_14e1 };

/*
 * @routine 1531:018 RunListChannel1531
 * @run 6C:8018
 * WHAT IT DOES: Runs one list channel of the list program at sector 1531: kind 1 plays a list of VRAM lists with
 * holds, kind 3 steps a list of shifted VRAM copies (kind 3's copy lists at $8E98; an op of $80 or more starts the
 * list again), any other kind runs one VRAM list and frees the channel.
 * HOW: run_channel_eight with this program's build.
 * WAITS: no.
 * Entry: A the kind, X the channel. Exit: as RunListChannel0441.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
ChannelExit RunListChannel1531(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    return run_channel_eight(&CHANNELS_1531, kind, slot, y, c, v);
}

void abi_RunListChannel1531(void)
{
    ChannelExitShim(RunListChannel1531(cpu.a, cpu.x, cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0));
}

/*
 * @routine 14E1:018 RunListChannel14E1
 * @run 6C:8018
 * WHAT IT DOES: Runs one list channel of the list program at sector 14E1: kind 1 plays a list of VRAM lists with
 * holds, kind 3 steps a list of shifted VRAM copies (kind 3's copy lists at $8F98), any other kind runs one VRAM
 * list and frees the channel.
 * HOW: run_channel_eight with this program's build.
 * WAITS: no.
 * Entry: A the kind, X the channel. Exit: as RunListChannel0441.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
ChannelExit RunListChannel14E1(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    return run_channel_eight(&CHANNELS_14E1, kind, slot, y, c, v);
}

void abi_RunListChannel14E1(void)
{
    ChannelExitShim(RunListChannel14E1(cpu.a, cpu.x, cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0));
}

/*
 * @routine 1551:018 RunListChannel1551
 * @run 6C:8018
 * WHAT IT DOES: Runs one list channel of the list program at sector 1551: kind 1 plays a list of VRAM lists with
 * holds, kind 3 steps a list of shifted VRAM copies (as 14E1's, with the copy lists at $9165), any other kind runs
 * one VRAM list and frees the channel.
 * HOW: run_channel_eight with this program's build.
 * WAITS: no.
 * Entry: A the kind, X the channel. Exit: as RunListChannel0441.
 * Nothing the game does loads this program, so nothing is known to reach it.
 */
ChannelExit RunListChannel1551(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v)
{
    return run_channel_eight(&CHANNELS_1551, kind, slot, y, c, v);
}

void abi_RunListChannel1551(void)
{
    ChannelExitShim(RunListChannel1551(cpu.a, cpu.x, cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0));
}

/*
 * @routine 1531:100 AddToListWord1531
 * @run 6C:8100
 * WHAT IT DOES: As AddToListWord (00C5:133), whose bytes these are.
 * HOW: The same instructions; filed here because the runner of the list program at sector 1531 falls into them.
 * WAITS: no.
 * Entry, exit: as AddToListWord.
 */
Sum AddToListWord1531(uint8_t amount, uint8_t entry)
{
    return AddToListWord(amount, entry);
}

void abi_AddToListWord1531(void)
{
    abi_AddToListWord();
}

/*
 * @routine 14E1:102 AddToListWord14E1
 * @run 6C:8102
 * WHAT IT DOES: As AddToListWord (00C5:133), whose bytes these are.
 * HOW: The same instructions; filed here because the runner of the list program at sector 14E1 falls into them.
 * WAITS: no.
 * Entry, exit: as AddToListWord.
 */
Sum AddToListWord14E1(uint8_t amount, uint8_t entry)
{
    return AddToListWord(amount, entry);
}

void abi_AddToListWord14E1(void)
{
    abi_AddToListWord();
}

/*
 * @routine 14E1:006 VecVramListRun14E1
 * @run 6C:8006
 * WHAT IT DOES: The program's entry at $8006: goes to VramListRun14E1. The programs at 1551 and 1781 hold the same table. Nothing found calls it.
 * HOW: One jump, no frame of its own.
 * WAITS: no.
 * Entry, exit: as VramListRun14E1.
 */
VramExit VecVramListRun14E1(uint8_t x, uint8_t y, bool carry, bool overflow)
{
    return VramListRun14E1(x, y, carry, overflow);
}

void abi_VecVramListRun14E1(void)
{
    VramExitShim(VecVramListRun14E1(cpu.x, cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0));
}

/*
 * @routine 1531:006 VecVramListRun1531
 * @run 6C:8006
 * WHAT IT DOES: The program's entry at $8006: goes to VramListRun1531. Nothing found calls it.
 * HOW: One jump, no frame of its own.
 * WAITS: no.
 * Entry, exit: as VramListRun1531.
 */
VramExit VecVramListRun1531(uint8_t x, uint8_t y, bool carry, bool overflow)
{
    return VramListRun1531(x, y, carry, overflow);
}

void abi_VecVramListRun1531(void)
{
    VramExitShim(VecVramListRun1531(cpu.x, cpu.y, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0));
}
