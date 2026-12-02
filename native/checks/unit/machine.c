/*
 * machine.c: the machine the record's C (src/rondo) is linked against, in plain memory.
 *
 * It provides every symbol src/rondo/include/machine.h declares (the CPU's registers, the bus through the eight mapper
 * registers, the TAM/TMA/TAI/CLI/CSL/CSH instructions, the routine tables), and the three the System Card's header
 * adds (call_original_at). The memory is: work RAM (banks F8 to FB, one 8 KB array), the Super System Card's RAM (banks
 * 68 to 7F), the CD unit's RAM (banks 80 to 87) and the I/O page (bank FF). Any other bank (the card's ROM, a HuCard)
 * is not held: a read or write there is a reach outside.
 *
 * Nothing here pretends to be hardware. A port of the I/O page (VDC, colour encoder, timer, pads, interrupt control,
 * CD unit) is a reach outside, and so is the VDC through ST0/ST1/ST2, a call into original code, a call to a System
 * Card entry (traps.gen.c), a wait for an interrupt. A reach ends the case (harness_reach) and the report names the
 * routine and the reach: it is never answered with a value and never skipped. The one port that is logged and not
 * trapped is the PSG's ten registers ($0800 to $0809): a write is kept as a voice event (machine_psg_log).
 */
#include <stdarg.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "machine.h"
#include "harness.h"

Cpu cpu;
jmp_buf *harness_jump;
char harness_reach_text[256];
const char *harness_routine = "";
uint32_t machine_tick;

#define BANK_BYTES 0x2000u
#define SECTOR_BYTES 2048u
#define PSG_LOG_MAX 65536u
#define SECTORS_MAX 0x10000u

static uint8_t work_ram[BANK_BYTES];
static uint8_t scd_ram[24][BANK_BYTES];         /* banks 68 to 7F */
static uint8_t cd_ram[8][BANK_BYTES];           /* banks 80 to 87 */
static uint8_t io_page[BANK_BYTES];             /* bank FF */
static uint8_t scd_base[24][BANK_BYTES];        /* what the resident sectors put there, restored by machine_reset */
static uint8_t cd_base[8][BANK_BYTES];
static bool resident[SECTORS_MAX];
static uint8_t mpr[8];
static PsgWrite psg_log[PSG_LOG_MAX];
static unsigned psg_count;
static char error_text[256];
static FILE *disc;
static const char *disc_dir_path = "build/rondo/disc";

static const uint8_t default_map[8] = { 0xFF, 0xF8, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x00 };

/* ---------------------------------------------------------------- reaches */

void harness_reach(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(harness_reach_text, sizeof harness_reach_text, fmt, ap);
    va_end(ap);
    if (!harness_jump) {
        fprintf(stderr, "harness: a reach outside the machine, outside a case: %s\n", harness_reach_text);
        abort();
    }
    longjmp(*harness_jump, 1);
}

/* ---------------------------------------------------------------- memory */

static uint8_t *bank_ptr(uint8_t bank)
{
    if (bank >= 0xF8 && bank <= 0xFB)
        return work_ram;
    if (bank >= 0x68 && bank <= 0x7F)
        return scd_ram[bank - 0x68];
    if (bank >= 0x80 && bank <= 0x87)
        return cd_ram[bank - 0x80];
    return NULL;
}

static uint8_t *base_ptr(uint8_t bank)
{
    if (bank >= 0x68 && bank <= 0x7F)
        return scd_base[bank - 0x68];
    if (bank >= 0x80 && bank <= 0x87)
        return cd_base[bank - 0x80];
    return NULL;
}

static const char *port_name(unsigned off)
{
    if (off < 0x0400)
        return "the video controller";
    if (off < 0x0800)
        return "the colour encoder";
    if (off < 0x0C00)
        return "the PSG, past its ten registers";
    if (off < 0x1000)
        return "the timer";
    if (off < 0x1400)
        return "the pad port";
    if (off < 0x1800)
        return "the interrupt control";
    return "the CD unit";
}

static uint8_t io_read(unsigned off)
{
    if (off <= 0x0809 && off >= 0x0800)
        return io_page[off];                    /* the PSG's registers: plain, their writes logged */
    if (off < 0x1C00)
        harness_reach("hardware port FF:%04X read (%s)", off, port_name(off));
    return io_page[off];
}

static void io_write(unsigned off, uint8_t value)
{
    if (off >= 0x0800 && off <= 0x0809) {
        if (psg_count >= PSG_LOG_MAX)
            harness_reach("PSG log full (%u writes)", PSG_LOG_MAX);
        psg_log[psg_count].tick = machine_tick;
        psg_log[psg_count].reg = (uint8_t)(off - 0x0800);
        psg_log[psg_count].value = value;
        psg_count++;
        io_page[off] = value;
        return;
    }
    if (off < 0x1C00)
        harness_reach("hardware port FF:%04X write %02X (%s)", off, value, port_name(off));
    io_page[off] = value;
}

uint8_t rd8(uint16_t addr)
{
    uint8_t bank = mpr[addr >> 13];
    uint8_t *p;

    if (bank == 0xFF)
        return io_read(addr & 0x1FFFu);
    p = bank_ptr(bank);
    if (!p)
        harness_reach("read of %04X in bank %02X, which the machine does not hold (the System Card's ROM or open bus)",
                      addr, bank);
    return p[addr & 0x1FFFu];
}

void wr8(uint16_t addr, uint8_t value)
{
    uint8_t bank = mpr[addr >> 13];
    uint8_t *p;

    if (bank == 0xFF) {
        io_write(addr & 0x1FFFu, value);
        return;
    }
    p = bank_ptr(bank);
    if (!p)
        harness_reach("write of %02X to %04X in bank %02X, which the machine does not hold (ROM or open bus)", value,
                      addr, bank);
    p[addr & 0x1FFFu] = value;
}

uint8_t *machine_bank_memory(uint8_t bank)
{
    return bank_ptr(bank);
}

uint8_t machine_peek(uint8_t bank, uint16_t addr)
{
    uint8_t *p = bank_ptr(bank);

    if (!p) {
        fprintf(stderr, "harness: machine_peek of bank %02X, which the machine does not hold\n", bank);
        abort();
    }
    return p[addr & 0x1FFFu];
}

void machine_poke(uint8_t bank, uint16_t addr, uint8_t value)
{
    uint8_t *p = bank_ptr(bank);

    if (!p) {
        fprintf(stderr, "harness: machine_poke of bank %02X, which the machine does not hold\n", bank);
        abort();
    }
    p[addr & 0x1FFFu] = value;
}

uint8_t code8(uint16_t addr)
{
    return rd8(addr);
}

void st0(uint8_t value)
{
    harness_reach("VDC address port (ST0 %02X)", value);
}

void st1(uint8_t value)
{
    harness_reach("VDC data port low (ST1 %02X)", value);
}

void st2(uint8_t value)
{
    harness_reach("VDC data port high (ST2 %02X)", value);
}

uint8_t tma(uint8_t mpr_bit)
{
    for (unsigned i = 0; i < 8; i++)
        if (mpr_bit & (1u << i))
            return mpr[i];
    harness_reach("TMA with no register selected (%02X)", mpr_bit);
}

void tam(uint8_t mpr_bits, uint8_t bank)
{
    for (unsigned i = 0; i < 8; i++)
        if (mpr_bits & (1u << i))
            mpr[i] = bank;
}

/* TAI: the source alternates between src and src + 1, the destination counts up; Y, A and X are pushed first and
   pulled after, as the CPU does (so the stack's bytes are as the original's). A length of 0 is 65,536. */
void tai(uint16_t src, uint16_t dst, uint16_t len)
{
    unsigned n = len ? len : 0x10000u;

    push8(cpu.y);
    push8(cpu.a);
    push8(cpu.x);
    for (unsigned i = 0; i < n; i++)
        wr8((uint16_t)(dst + i), rd8((uint16_t)(src + (i & 1u))));
    cpu.x = pull8();
    cpu.a = pull8();
    cpu.y = pull8();
}

void cli(void)
{
    cpu.p = (uint8_t)(cpu.p & ~P_I);            /* the flag only: no interrupt is ever delivered here */
}

void csl(void) { }                              /* the CPU's clock speed: nothing the routines can read */
void csh(void) { }
void call_return_point(void) { }                /* no interrupt is pending to deliver */

void wait_interrupt(void)
{
    harness_reach("a wait for an interrupt (wait_interrupt): the harness delivers none");
}

int enters(uint16_t addr, uint16_t from, int jmp)
{
    harness_reach("enters(%04X from %04X, jmp %d): the checker's classification of an arrival, not run here", addr, from,
                  jmp);
}

/* ---------------------------------------------------------------- original code */

void call_original(uint16_t addr)
{
    harness_reach("original code at %04X (call_original)", addr);
}

void call_orig(uint16_t ret, uint16_t addr)
{
    harness_reach("original code at %04X (call_orig, return to %04X)", addr, ret);
}

void call_orig_framed(uint16_t ret, uint16_t addr)
{
    harness_reach("original code at %04X (call_orig_framed, return to %04X)", addr, ret);
}

void call_original_at(uint16_t from, uint16_t addr)
{
    harness_reach("original code at %04X (call_original_at, from %04X)", addr, from);
}

/* ---------------------------------------------------------------- the routines resident */

int machine_sector_resident(unsigned sector)
{
    return sector < SECTORS_MAX && resident[sector];
}

static const RoutineEntry *find_routine(uint16_t run)
{
    uint8_t bank = mpr[run >> 13];

    for (unsigned i = 0; i < routine_count; i++) {
        const RoutineEntry *e = &routine_table[i];

        if (e->run == run && e->bank == bank && machine_sector_resident(e->sector))
            return e;
    }
    return NULL;
}

uint32_t resident_at(uint16_t run_address)
{
    const RoutineEntry *e = find_routine(run_address);

    return e ? DISC(e->sector, e->offset) : 0;
}

void (*routine_at(uint16_t run_address))(void)
{
    const RoutineEntry *e = find_routine(run_address);

    if (!e)
        harness_reach("routine_at(%04X): no routine with C is resident there (bank %02X)", run_address,
                      mpr[run_address >> 13]);
    return e->fn;
}

/* ---------------------------------------------------------------- residency, from the disc's own bytes */

const char *machine_disc_dir(void)
{
    return disc_dir_path;
}

const char *machine_error(void)
{
    return error_text;
}

void machine_init(const char *disc_dir)
{
    if (disc_dir)
        disc_dir_path = disc_dir;
    memcpy(mpr, default_map, sizeof mpr);
    machine_clear_resident();
    machine_reset();
}

void machine_clear_resident(void)
{
    memset(scd_base, 0, sizeof scd_base);
    memset(cd_base, 0, sizeof cd_base);
    memset(resident, 0, sizeof resident);
}

static int fail(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(error_text, sizeof error_text, fmt, ap);
    va_end(ap);
    return -1;
}

static int read_sector(unsigned sector, uint8_t *out)
{
    if (!disc) {
        char path[512];

        snprintf(path, sizeof path, "%s/track02.bin", disc_dir_path);
        disc = fopen(path, "rb");
        if (!disc)
            return fail("%s is not there: run tools/rondo/disc.py first", path);
    }
    if (fseek(disc, (long)sector * (long)SECTOR_BYTES, SEEK_SET) != 0 || fread(out, 1, SECTOR_BYTES, disc) != SECTOR_BYTES)
        return fail("sector %04X is not on track 02", sector);
    return 0;
}

/* One sector of the disc into the bank's base image at an offset in the bank. */
static int place(unsigned sector, uint8_t bank, unsigned offset)
{
    uint8_t *dst = base_ptr(bank);

    if (!dst)
        return fail("sector %04X: bank %02X holds no loaded bytes (only banks 68 to 87 do)", sector, bank);
    if (offset + SECTOR_BYTES > BANK_BYTES)
        return fail("sector %04X: offset %04X runs past the bank", sector, offset);
    if (read_sector(sector, dst + offset) != 0)
        return -1;
    resident[sector] = true;
    return 0;
}

static unsigned filter_bank[8];                 /* the banks a spec token is limited to (NAME@6D+6E), none: all */
static unsigned filter_count;

static int bank_allowed(unsigned bank)
{
    if (filter_count == 0)
        return 1;
    for (unsigned i = 0; i < filter_count; i++)
        if (filter_bank[i] == bank)
            return 1;
    return 0;
}

/* Every row of the table for a sector goes into its bank at its base (a sector that runs in two banks is placed in both). */
static int load_table_sector(unsigned sector)
{
    int found = 0;

    for (unsigned i = 0; i < resident_count; i++) {
        const ResidentSector *r = &resident_table[i];

        if (r->sector != sector || !bank_allowed(r->bank))
            continue;
        if (place(sector, r->bank, (unsigned)r->base & 0x1FFFu) != 0)
            return -1;
        found = 1;
    }
    return found ? 0 : fail("sector %04X: no filed code there in the banks asked (overlay_sectors.csv and the tags)", sector);
}

/* Every sector with a file whose name has `text` (stage:NN is "stageNN_"). */
static int load_by_file(const char *text)
{
    int found = 0;

    for (unsigned i = 0; i < resident_count; i++) {
        const ResidentSector *r = &resident_table[i];

        if (!strstr(r->files, text) || !bank_allowed(r->bank))
            continue;
        if (place(r->sector, r->bank, (unsigned)r->base & 0x1FFFu) != 0)
            return -1;
        found = 1;
    }
    return found ? 0 : fail("no filed sector has a file with \"%s\" in its name", text);
}

int machine_resident(const char *spec)
{
    char buf[512];
    char *tok, *save = NULL;

    error_text[0] = '\0';
    snprintf(buf, sizeof buf, "%s", spec);
    for (tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
        char *at = strchr(tok, '@');

        filter_count = 0;
        if (at && !strchr(at, ':')) {           /* SECTORS@6D+6E: only the rows of those banks */
            *at = '\0';
            for (char *b = at + 1; *b && filter_count < 8;) {
                filter_bank[filter_count++] = (unsigned)strtoul(b, &b, 16);
                if (*b == '+')
                    b++;
            }
        }
        if (strchr(tok, '@')) {
            /* "4D+12@75:8000": 12 sectors from 4D laid end to end from $8000 in bank 75, on into the next banks */
            unsigned first, count, bank, addr;

            if (sscanf(tok, "%x+%u@%x:%x", &first, &count, &bank, &addr) != 4 || first + count > SECTORS_MAX)
                return fail("bad block \"%s\" (first+count@bank:address)", tok);
            for (unsigned i = 0; i < count; i++) {
                unsigned at = (addr & 0x1FFFu) + i * SECTOR_BYTES;

                if (place(first + i, (uint8_t)(bank + at / BANK_BYTES), at % BANK_BYTES) != 0)
                    return -1;
            }
        } else if (strncmp(tok, "stage:", 6) == 0 || strncmp(tok, "file:", 5) == 0) {
            char name[64];

            if (tok[0] == 's') {
                unsigned stage = (unsigned)strtoul(tok + 6, NULL, 16);

                snprintf(name, sizeof name, "stage%02x_", stage);
            } else {
                snprintf(name, sizeof name, "%s", tok + 5);
            }
            if (load_by_file(name) != 0)
                return -1;
        } else if (strcmp(tok, "kernel") == 0) {
            /* the resident kernel: sectors 43 to 4A to $4000 to $7FFF, banks 69 and 6A (INVENTORY.md 1.1) */
            for (unsigned i = 0; i < 8; i++)
                if (place(0x43 + i, (uint8_t)(i < 4 ? 0x69 : 0x6A), (i & 3u) * SECTOR_BYTES) != 0)
                    return -1;
        } else {
            unsigned first, last;
            char *dash = strchr(tok, '-');

            first = (unsigned)strtoul(tok, NULL, 16);
            last = dash ? (unsigned)strtoul(dash + 1, NULL, 16) : first;
            if (last < first || last >= SECTORS_MAX)
                return fail("bad sector range \"%s\"", tok);
            for (unsigned s = first; s <= last; s++)
                if (load_table_sector(s) != 0)
                    return -1;
        }
    }
    return 0;
}

/* ---------------------------------------------------------------- the start of a case */

void machine_map(unsigned index, uint8_t bank)
{
    mpr[index & 7u] = bank;
}

void machine_reset(void)
{
    memset(work_ram, 0, sizeof work_ram);
    memset(io_page, 0, sizeof io_page);
    memcpy(scd_ram, scd_base, sizeof scd_ram);
    memcpy(cd_ram, cd_base, sizeof cd_ram);
    memcpy(mpr, default_map, sizeof mpr);
    memset(&cpu, 0, sizeof cpu);
    cpu.s = 0xFF;
    psg_count = 0;
    machine_tick = 0;
}

void machine_psg_clear(void)
{
    psg_count = 0;
}

unsigned machine_psg_count(void)
{
    return psg_count;
}

const PsgWrite *machine_psg_log(void)
{
    return psg_log;
}

void machine_psg_write_file(FILE *out, unsigned hz)
{
    fprintf(out, "music %u\n", hz);
    for (unsigned i = 0; i < psg_count; i++)
        fprintf(out, "%u %u 0x%02X\n", (unsigned)psg_log[i].tick, psg_log[i].reg, psg_log[i].value);
}
