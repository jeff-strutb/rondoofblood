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
#include "math/math.h"

void abi_MultiplyBySineWord(void);
void abi_CardIsVersionOne(void);
void abi_KernelAdpcmStat(void);

#include "access.h"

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

const Unit *const proof_units[] = { &wrong_unit, &card_unit, &port_unit };
const unsigned proof_unit_count = sizeof proof_units / sizeof proof_units[0];
