/*
 * The kernel's ADPCM read: the System Card's ad_read on cards past 1.00, and the kernel's own read
 * through the ADPCM ports on 1.00. Nothing is known to reach it.
 *
 * A body returns plain values; its wrapper puts them in the registers and flags.
 */
#include "access.h"
#include "ram.h"
#include "syscard.h"
#include "routines.h"
#include "adpcm_read.h"

enum {
    AD_STATUS_FETCHING = 0x80,
    OPCODE_TAM = 0x53, OPCODE_TMA = 0x43, OPCODE_RTS = 0x60,
    AD_READ_TO_VRAM = 0xFF, AD_READ_BANK_LIMIT = 0x07, AD_READ_REFUSED = 0x22,
    AD_WINDOW_SHIFT = 5, AD_BANK_PAGES = 0x20
};

/*
 * ad_read's exit over what the version check left: X and Y from the check (and A, on a 1.x card),
 * then whatever ad_read sets.
 */
static CardExit then_card_read(CardExit e, CardExit card)
{
    if (card.set_a) {
        e.a = card.a;
        e.set_a = true;
    }
    if (card.set_x) {
        e.x = card.x;
    }
    if (card.set_y) {
        e.y = card.y;
    }
    e.nz = card.nz;
    e.n = card.n;
    e.z = card.z;
    e.c = card.c;
    e.v = card.v;
    e.set_nz = card.set_nz;
    e.set_n = card.set_n;
    e.set_z = card.set_z;
    e.set_c = card.set_c;
    e.set_v = card.set_v;
    return e;
}

/* Moves _BX on by one. */
static void step_destination(void)
{
    if (INC8(ZP->bios_b.lo) == 0) {
        (void)INC8(ZP->bios_b.hi);
    }
}

/* Counts _AX down by one; nonzero while bytes are left (the two halves ORed, low byte read first). */
static uint8_t count_down_length(void)
{
    uint8_t lo;

    if (RD8(ZP->bios_a.lo) == 0) {
        (void)DEC8(ZP->bios_a.hi);
    }
    (void)DEC8(ZP->bios_a.lo);
    lo = RD8(ZP->bios_a.lo);
    return (uint8_t)(lo | RD8(ZP->bios_a.hi));
}

/* One byte of ADPCM memory, by the JSR whose return address is ret. */
static uint8_t read_byte_from(uint16_t ret)
{
    uint8_t value;

    jsr_push(ret);
    value = KernelAdpcmReadByte();
    jsr_pop();
    return value;
}

/* Reads into the banks from _BL on, 8 KB each, through the window of the MPR numbered mode. */
static CardExit read_to_banks(CardExit e, uint8_t mode)
{
    uint8_t mask = (uint8_t)(mode < 8 ? 1u << mode : 0);
    uint8_t value;
    uint8_t pages;
    uint8_t left;
    bool more;

    wr8(AdpcmReadStub + 1, mask);
    wr8(AdpcmReadStub, OPCODE_TMA);
    wr8(AdpcmReadStub + 2, OPCODE_RTS);
    jsr_push(0x5C6E);
    value = tma(mask);
    jsr_pop();
    wr8(AdpcmReadSavedBank, value);
    value = RD8(ZP->bios_b.lo);
    WR8(ZP->bios_d.lo, value);
    for (;;) {
        value = RD8(ZP->bios_d.hi);
        e.c = (value & 0x08) != 0;      /* the last of the five ASLs that make the window's high byte */
        WR8(ZP->bios_b.hi, (uint8_t)(value << AD_WINDOW_SHIFT));
        WR8(ZP->bios_b.lo, 0);
        wr8(AdpcmReadStub, OPCODE_TAM);
        value = RD8(ZP->bios_d.lo);
        jsr_push(0x5C8A);
        tam(mask, value);
        jsr_pop();
        pages = AD_BANK_PAGES;
        left = 0;
        for (;;) {
            value = read_byte_from(0x5C90);
            WR8_PTR_Y(ZP->bios_b.lo, 0, value);
            step_destination();
            more = count_down_length() != 0;
            if (!more) {
                break;
            }
            left--;
            if (left != 0) {
                continue;
            }
            pages--;
            if (pages == 0) {
                break;
            }
        }
        if (!more) {
            break;
        }
        (void)INC8(ZP->bios_d.lo);
    }
    wr8(AdpcmReadStub, OPCODE_TAM);
    value = rd8(AdpcmReadSavedBank);
    jsr_push(0x5CBB);
    tam(mask, value);
    jsr_pop();
    e.a = 0;
    e.nz = value;
    e.x = pages;
    e.y = left;
    e.set_c = e.set_y = true;
    return e;
}

/*
 * @routine 0046:40C KernelAdpcmRead
 * @run 69:5C0C
 * WHAT IT DOES: Reads _AX bytes of ADPCM memory from address _CX: to memory at _BX if _DH is 0, or
 * to banks from _BL on, mapped through the MPR numbered _DH (1 to 6; $87 to $FE pass the same
 * test, with no MPR). _DH of 7 to $86 gives $22. On a card past 1.00 that is the card's ad_read.
 * On 1.00 the kernel reads through the ports itself, and a _DH of $FF, the card's read to VRAM,
 * only latches the address and returns. Nothing is known to reach it.
 * HOW: CardIsVersionOne; on 1.00 waits until ADPCM is not playing (asking the version again each
 * time round), latches the address, drops the byte the unit had fetched, then reads byte after
 * byte. Banks are mapped by a TMA or TAM stub it writes in RAM, the MPR put back at the end.
 * WAITS: yes, on KernelAdpcmStat saying playing, with the stack as the caller's; and on each byte's
 * fetch, in KernelAdpcmReadByte two bytes of return address deeper.
 * Entry: _AX, _BX, _CX, _DH, and _BL for banks. Exit, past 1.00: as ad_read, after X the major
 * version less one and Y the minor. 1.00: X as KernelAdpcmStat's busy, Y 0, V bit 6 of the ADPCM
 * control as the latch read it. To memory: A 0, N 0, Z 1, C kept. _DH $FF: A $FF, N 0, Z 1, C 1.
 * Refused: A $22, N 0, Z 0, C 1. Banks: A 0, N and Z from the bank put back, C bit 3 of _DH, X the
 * pages and Y the bytes left of the last bank.
 */
CardExit KernelAdpcmRead(void)
{
    CardExit e = { 0 };
    CardVersion version;
    AdStat stat;
    uint8_t value;
    uint8_t mode;
    uint8_t latched;

    do {
        jsr_push(0x5C0F);
        version = CardIsVersionOne();
        jsr_pop();
        if (version.major != 1 || version.minor != 0) {
            e.x = (uint8_t)(version.major - 1);
            e.y = version.minor;
            e.a = version.minor;
            e.set_x = e.set_y = true;
            e.set_a = version.major == 1;
            return then_card_read(e, vec_ad_read());
        }
        jsr_push(0x5C17);
        stat = KernelAdpcmStat();
        jsr_pop();
    } while (stat.playing != 0);
    WR8(CDU->adpcm_address.lo, RD8(ZP->bios_c.lo));
    WR8(CDU->adpcm_address.hi, RD8(ZP->bios_c.hi));
    jsr_push(0x5C26);
    latched = KernelAdpcmLatchWrite();
    jsr_pop();
    (void)read_byte_from(0x5C29);
    mode = RD8(ZP->bios_d.hi);
    e.x = stat.busy;
    e.y = 0;
    e.v = (latched & 0x40) != 0;
    e.set_a = e.set_x = e.set_y = e.set_nz = e.set_v = true;
    if (mode == 0) {
        do {
            value = read_byte_from(0x5C37);
            WR8_PTR_Y(ZP->bios_b.lo, 0, value);
            step_destination();
        } while (count_down_length() != 0);
        e.a = e.nz = 0;
        return e;
    }
    if (mode == AD_READ_TO_VRAM) {
        e.a = AD_READ_TO_VRAM;
        e.nz = 0;
        e.c = true;
        e.set_c = true;
        return e;
    }
    if (((uint8_t)(mode - AD_READ_BANK_LIMIT) & 0x80) == 0) {
        e.a = e.nz = AD_READ_REFUSED;
        e.c = true;
        e.set_c = true;
        return e;
    }
    return read_to_banks(e, mode);
}

void abi_KernelAdpcmRead(void)
{
    CardExit e = KernelAdpcmRead();

    if (e.set_a) {
        cpu.a = e.a;
    }
    if (e.set_x) {
        cpu.x = e.x;
    }
    if (e.set_y) {
        cpu.y = e.y;
    }
    if (e.set_nz) {
        abi_nz(e.nz);
    }
    if (e.set_n) {
        abi_flag(P_N, e.n);
    }
    if (e.set_z) {
        abi_flag(P_Z, e.z);
    }
    if (e.set_c) {
        abi_flag(P_C, e.c);
    }
    if (e.set_v) {
        abi_flag(P_V, e.v);
    }
}

/*
 * @routine 0046:4BD KernelAdpcmReadByte
 * @run 69:5CBD
 * WHAT IT DOES: Reads the next byte of ADPCM memory.
 * HOW: Waits while the status's bit 7 says the unit is fetching, then its data port.
 * WAITS: yes, on that bit, with the stack as the caller's.
 * Entry: nothing. Exit: A the byte, N and Z from it. X, Y, C and V kept.
 */
uint8_t KernelAdpcmReadByte(void)
{
    while (RD8(CDU->adpcm_status) & AD_STATUS_FETCHING) {
    }
    return RD8(CDU->adpcm_data);
}

void abi_KernelAdpcmReadByte(void)
{
    uint8_t byte = KernelAdpcmReadByte();

    cpu.a = byte;
    abi_nz(byte);
}
