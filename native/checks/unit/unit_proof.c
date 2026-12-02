/*
 * unit_proof.c: the harness's own proof (PLAN stage 2): a deliberately wrong native routine is caught, and a trapped
 * reach is reported, not passed.
 *
 * These are not units of the game. Each pairs a real routine of the record with something that must be seen:
 *
 *   ProofMultiplyWrongNative   the record's MultiplyBySineWord against a native form that takes eight bits of the word
 *                              where the original takes nine. A word with bit 8 set and a value that is not zero must
 *                              differ; a word under $100, or a value of zero, must not.
 *   ProofReachSystemCard       CardIsVersionOne, which calls the System Card's ex_getver (vec_ex_getver). The case
 *                              must end "reaches outside", naming the routine and the entry, and count as neither a
 *                              pass nor a difference.
 *   ProofReachPort             KernelAdpcmStat, which reads the CD unit's ports. The same.
 *
 * cases/proof.cases says what each case must give. The harness exits 0 only when every case gave what its line says.
 */
#include <stdint.h>

#include "harness.h"

void abi_MultiplyBySineWord(void);
void abi_CardIsVersionOne(void);
void abi_KernelAdpcmStat(void);

#include "access.h"
#include "routines.h"

/* the planted fault: eight bits of the word, not nine */
static uint32_t wrong_multiply(uint16_t value, uint16_t word)
{
    return ((uint32_t)value * (word & 0xFFu)) & 0xFFFFFFu;
}

static void stage_wrong(const uint32_t *in)
{
    WR8(ZP->temp00, (uint8_t)in[0]);
    WR8(ZP->temp01, (uint8_t)(in[0] >> 8));
    WR8(ZP->multiplier.lo, (uint8_t)in[1]);
    WR8(ZP->multiplier.hi, (uint8_t)(in[1] >> 8));
}

static void read_wrong_product(uint32_t *out)
{
    out[0] = (uint32_t)RD8(ZP->product.lo) | ((uint32_t)RD8(ZP->product.mid) << 8) |
             ((uint32_t)RD8(ZP->product.hi) << 16);
}

static void native_wrong(const uint32_t *in, uint32_t *out)
{
    out[0] = wrong_multiply((uint16_t)in[0], (uint16_t)in[1]);
}

static const Unit wrong_unit = {
    "ProofMultiplyWrongNative", "MultiplyBySineWord (0045:69A)", "wrong_multiply (planted: 8 bits, not 9)", 2,
    { { "value", 0xFFFF }, { "word", 0xFFFF } }, 1, { "product" }, 0, 0,
    stage_wrong, abi_MultiplyBySineWord, read_wrong_product, native_wrong
};

static const Unit card_unit = {
    "ProofReachSystemCard", "CardIsVersionOne (0046:4C6)", "(none: the routine is a card call)", 0,
    { { 0, 0 } }, 0, { 0 }, 0, 0, 0, abi_CardIsVersionOne, 0, 0
};

static const Unit port_unit = {
    "ProofReachPort", "KernelAdpcmStat (0046:511)", "(none: the routine reads hardware ports)", 0,
    { { 0, 0 } }, 0, { 0 }, 0, 0, 0, abi_KernelAdpcmStat, 0, 0
};

/* ---- ProofStageResident: a stage's object overlay is resident from the disc's own bytes ----
   The record side makes `stage:04` resident (cases/proof.cases maps banks 70 and 71 at $A000 and $C000) and reads four
   bytes at the run address of a routine of the record's stage04_objects_a.c or _d.c; the native side reads the same four
   bytes from the disc, at the sector and offset the routine's @routine tag gives. The two must be equal. The table is
   the same in unit_proof_native.c (sector, offset), by index:
     0 BounceOffWallsHigh07DA   07DA:235  70:AA35
     1 ByState07DAABDD          07DA:3DD  70:ABDD
     2 SwingAroundNextAndSound07DD 07DD:25F 71:C25F
     3 CountHitsThenByState07DD 07DD:2AB  71:C2AB
     4 RichterVecFrame          01B9:000  6D:A000   (the player overlay's first bank)
     5 RichterObjectMarkOn      01BD:238  6E:C238   (its second) */
static const uint16_t probe_run[] = { 0xAA35, 0xABDD, 0xC25F, 0xC2AB, 0xA000, 0xC238 };
static unsigned probe_index;
static uint32_t probe_bytes;

static void stage_probe(const uint32_t *in)
{
    probe_index = (unsigned)in[0];
}

static void run_probe(void)
{
    uint16_t at = probe_run[probe_index];

    probe_bytes = 0;
    for (unsigned i = 0; i < 4; i++)
        probe_bytes |= (uint32_t)rd8((uint16_t)(at + i)) << (8 * i);
}

static void read_probe(uint32_t *out)
{
    out[0] = probe_bytes;
}

void native_probe_bytes(const uint32_t *in, uint32_t *out);

static const Unit probe_unit = {
    "ProofStageResident", "stage 04's object overlay, resident (stage:04)", "the same bytes read from the disc", 1,
    { { "routine", 3 } }, 1, { "first four bytes" }, 0, 0,
    stage_probe, run_probe, read_probe, native_probe_bytes
};

static const Unit two_unit = {
    "ProofTwoOverlaysResident", "the player overlay (banks 6D and 6E) and stage 04's (70 and 71), resident together",
    "the same bytes read from the disc", 1,
    { { "routine", 5 } }, 1, { "first four bytes" }, 0, 0,
    stage_probe, run_probe, read_probe, native_probe_bytes
};

/* ---- ProofServiceSound: a logged service (services.csv, README "Logged services") ----
   The record's routine here is SoundCommand called from this file: its caller is wrapped at link time, so it logs
   `sound(command, ...)` and runs nothing (the real one would drive the sound driver in banks no case holds). The native
   side calls sound_play with the command plus `delta`: the harness's stub logs `sound(command)`. The case compares the
   two logs: delta 0 is the same, delta 1 is a different command and must differ. */
static uint8_t service_command;

static void stage_service(const uint32_t *in)
{
    service_command = (uint8_t)in[0];
}

static void run_service(void)
{
    (void)SoundCommand(service_command, 0, 0);
}

void native_service_sound(const uint32_t *in, uint32_t *out);

static const Unit service_unit = {
    "ProofServiceSound", "SoundCommand (0043:393)", "sound_play", 2,
    { { "command", 0xFF }, { "delta", 1 } }, 0, { 0 }, 0, 0,
    stage_service, run_service, 0, native_service_sound
};

const Unit *const proof_units[] = { &wrong_unit, &card_unit, &port_unit, &probe_unit, &two_unit, &service_unit };
const unsigned proof_unit_count = sizeof proof_units / sizeof proof_units[0];
