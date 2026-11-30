/* The BIOS's math entries: bank 0 maps bank 3, where the routines lie, at $C000. */
#include "card.h"
#include "card_access.h"
#include "card_words.h"
#include "syscard.h"

enum { MATH_BANK = 3, SIN_LIMIT = 0x57, RIGHT_ANGLE = 0x5A };

static MathRegs math_regs_entry(void)
{
    MathRegs r = { cpu.a, cpu.x, cpu.y, cpu.p };

    return r;
}

static void math_regs_exit_shim(MathRegs r)
{
    cpu.a = r.a;
    cpu.x = r.x;
    cpu.y = r.y;
    cpu.p = r.flags;
}

/*
 * @card 00:FDA9 map_math_bank
 * WHAT IT DOES: Maps the math routines at $C000, keeping what was there.
 * HOW: A is pushed, MPR6 goes to CardSavedMpr6, bank 3 to MPR6, A is pulled.
 * WAITS: no.
 * Entry: A (only kept: it goes on the stack and comes back). Exit: A as given, N and Z from it. X, Y,
 * C, V kept. Returns the byte pulled, which is A.
 */
static uint8_t map_math_bank(uint8_t a)
{
    push8(a);
    WR8(CRAM->saved_mpr6, tma(MPR6));
    tam(MPR6, MATH_BANK);
    return pull8();
}

void abi_map_math_bank(void)
{
    cpu.a = map_math_bank(cpu.a);
    abi_nz(cpu.a);
}

/* What unmap_math_bank leaves in A and the flags: the bytes it pulled. */
typedef struct {
    uint8_t a;
    uint8_t flags;
} KeptRegisters;

/*
 * @card 00:FDB5 unmap_math_bank
 * WHAT IT DOES: Puts back what map_math_bank kept.
 * HOW: The flags and A are pushed, CardSavedMpr6 goes to MPR6, A and the flags are pulled.
 * WAITS: no.
 * Entry: A and the flags, which are only kept. Exit: all registers kept, the flags as pushed (T clear,
 * B set).
 */
static KeptRegisters unmap_math_bank(uint8_t a, uint8_t flags)
{
    KeptRegisters kept;
    uint8_t saved;

    push8(php_byte(flags));
    push8(a);
    saved = RD8(CRAM->saved_mpr6);
    tam(MPR6, saved);
    kept.a = pull8();
    kept.flags = pull8();
    return kept;
}

void abi_unmap_math_bank(void)
{
    KeptRegisters kept = unmap_math_bank(cpu.a, cpu.p);

    cpu.a = kept.a;
    cpu.p = kept.flags;
}

/* What mul_u8 made, and what its adds left in V and C. */
typedef struct {
    uint16_t product;
    bool added;     /* an add ran: V is its overflow */
    bool overflow;  /* the last add's V */
    bool carry;     /* C at the end: the last round's add carried */
} Mul8;

enum { MUL_ROUNDS = 8 };

/* The flags mul_u8 leaves, from the ones it was entered with: N clear, Z set, C and V as it made them. */
static uint8_t mul_flags(uint8_t flags, Mul8 m)
{
    uint8_t p = (uint8_t)((flags & ~(P_N | P_C)) | P_Z);

    if (m.carry) {
        p |= P_C;
    }
    if (m.added) {
        p = (uint8_t)((p & ~P_V) | (m.overflow ? P_V : 0));
    }
    return p;
}

/*
 * @card 03:CD3E mul_u8_ax
 * WHAT IT DOES: Multiplies A by X for a 16-bit product in _CX.
 * HOW: Shift and add over eight rounds, the multiplier in the high register moving out as the product moves in. _CL takes the
 * multiplicand first, is read again at every add, and then takes the product's low byte.
 * WAITS: no.
 * Entry: A, X. Exit: A the low byte, X the high, Y 0, N 0, Z 1; C from the last round's add, V from the last add (kept if there
 * was none).
 */
static Mul8 mul_u8_ax(uint8_t multiplicand, uint8_t multiplier)
{
    Mul8 m = { 0, false, false, false };
    uint8_t low = 0;
    uint8_t high = multiplier;

    WR8(CZP->c.lo, multiplicand);
    for (unsigned round = 0; round < MUL_ROUNDS; round++) {
        bool shifted = (low & 0x80) != 0;
        bool bit;

        low = (uint8_t)(low << 1);
        bit = (high & 0x80) != 0;
        high = (uint8_t)((high << 1) | (shifted ? 1 : 0));
        m.carry = false;
        if (bit) {
            uint8_t addend = RD8(CZP->c.lo);
            unsigned sum = (unsigned)low + addend;

            m.added = true;
            m.overflow = (~(low ^ addend) & (low ^ sum) & 0x80) != 0;
            m.carry = sum > 0xFF;
            low = (uint8_t)sum;
            if (m.carry) {
                high++;
            }
        }
    }
    WR8(CZP->c.hi, high);
    WR8(CZP->c.lo, low);
    m.product = (uint16_t)(low | (high << 8));
    return m;
}

/*
 * @card 03:CD3A mul_u8
 * WHAT IT DOES: Multiplies two unsigned bytes for a 16-bit product in _CX.
 * HOW: _AL to A and _BL to X, and on into mul_u8_ax.
 * WAITS: no.
 * Entry: _AL, _BL. Exit: as mul_u8_ax.
 */
static Mul8 mul_u8(void)
{
    uint8_t al = RD8(CZP->a.lo);
    uint8_t bl = RD8(CZP->b.lo);

    return mul_u8_ax(al, bl);       /* it runs on into mul_u8_ax: not a call */
}

void abi_mul_u8_ax(void)
{
    Mul8 m = mul_u8_ax(cpu.a, cpu.x);

    cpu.a = (uint8_t)m.product;
    cpu.x = (uint8_t)(m.product >> 8);
    cpu.y = 0;
    cpu.p = mul_flags(cpu.p, m);
}

void abi_mul_u8(void)
{
    Mul8 m = mul_u8();

    cpu.a = (uint8_t)m.product;
    cpu.x = (uint8_t)(m.product >> 8);
    cpu.y = 0;
    cpu.p = mul_flags(cpu.p, m);
}

/*
 * @card 00:FDC6 ma_mul8u
 * WHAT IT DOES: The BIOS's unsigned byte multiply.
 * HOW: Maps the math bank, mul_u8, puts it back (a tail jump to the unmap).
 * WAITS: no.
 * Entry: _AL, _BL; A and the flags are only kept (A goes on the stack in the map). Exit: _CX the product,
 * A its low byte, X its high, Y 0, and the flags as mul_u8 leaves them, as pushed (T clear, B set).
 */
MaMul8u ma_mul8u(uint8_t a, uint8_t flags)
{
    MaMul8u out;
    Mul8 m;
    KeptRegisters kept;

    jsr_push(0xFDC8);
    (void)map_math_bank(a);
    jsr_pop();
    jsr_push(0xFDCB);
    m = mul_u8();
    jsr_pop();
    kept = unmap_math_bank((uint8_t)m.product, mul_flags(flags, m));
    out.product = m.product;
    out.a = kept.a;
    out.flags = kept.flags;
    return out;
}

/* ma_mul8u's exit: A, X, Y and the flags it leaves. Also the exit of a caller that ends as the callee left it. */
void ma_mul8u_exit_shim(MaMul8u result)
{
    cpu.a = result.a;
    cpu.x = (uint8_t)(result.product >> 8);
    cpu.y = 0;
    cpu.p = result.flags;
}

void abi_ma_mul8u(void)
{
    ma_mul8u_exit_shim(ma_mul8u(cpu.a, cpu.p));
}

/*
 * The rest of bank 3's math, as typed routines: operands and results are the BIOS's zero page arguments, _AX to _DX, and each
 * routine gives back what its exit shows. The registers and flags are made from that in each routine's _shim, which the bank 0
 * entries and the abi_ wrappers go through: every exit is kept, since callers outside this repository can see them through the
 * card's public entries (Jeff, 2026-11-29). Decimal mode clear.
 */

/* The bytes of a number shifted one bit right or left through the carry, in the order given: one read and one write each. */
static bool shift_right(const uint16_t *bytes, unsigned count, bool carry)
{
    for (unsigned i = 0; i < count; i++) {
        uint8_t value = rd8(bytes[i]);

        wr8(bytes[i], (uint8_t)((value >> 1) | (carry ? 0x80 : 0)));
        carry = (value & 0x01) != 0;
    }
    return carry;
}

static bool shift_left(const uint16_t *bytes, unsigned count, bool carry)
{
    for (unsigned i = 0; i < count; i++) {
        uint8_t value = rd8(bytes[i]);

        wr8(bytes[i], (uint8_t)((value << 1) | (carry ? 1 : 0)));
        carry = (value & 0x80) != 0;
    }
    return carry;
}

/*
 * Zero less a number of `count` bytes, low byte first, the borrow running through: each byte of `from` is read and the result
 * stored in `to` (which may be the same bytes). Gives the high byte's subtraction.
 */
static Sum negate(const uint16_t *from, const uint16_t *to, unsigned count)
{
    Sum s = { 0, true, false };

    for (unsigned i = 0; i < count; i++) {
        uint8_t value = rd8(from[i]);

        s = sub8(0, value, s.carry);
        wr8(to[i], s.value);
    }
    return s;
}

/* V as the last instruction that set it left it, if any did. */
typedef struct {
    bool set;
    bool value;
} Overflow;

static Overflow overflow_of(Sum s)
{
    return (Overflow){ true, s.overflow };
}

/* The flag helpers of the shims. */
static void put_flag(MathRegs *r, uint8_t flag, bool on)
{
    r->flags = (uint8_t)(on ? (r->flags | flag) : (r->flags & ~flag));
}

static void put_nz(MathRegs *r, uint8_t v)
{
    put_flag(r, P_N, (v & 0x80) != 0);
    put_flag(r, P_Z, v == 0);
}

static void put_v(MathRegs *r, Overflow v)
{
    if (v.set) {
        put_flag(r, P_V, v.value);
    }
}

static bool carry_of(const MathRegs *r)
{
    return (r->flags & P_C) != 0;
}

/* What mul_s8 made: the multiply of the sizes, the count of negative operands, and the negation if the count is odd. */
typedef struct {
    Mul8 sizes;
    uint8_t negatives;
    Sum negation;
} SignedMul8;

/*
 * @card 03:CD10 mul_s8
 * WHAT IT DOES: Multiplies two signed bytes for a signed 16-bit product in _CX.
 * HOW: Each operand's size taken, the negative ones counted in Y; mul_u8_ax; the product negated when the count is odd.
 * WAITS: no.
 * Entry: _AL, _BL. Exit: X the high byte of the sizes' product, Y 0. Count even: A the count's half, C from the multiply in its
 * bit 7, C 0. Odd: A the product's high byte, N, Z, C and V from the negation. V else the multiply's adds', or 0.
 */
static SignedMul8 mul_s8(void)
{
    const uint16_t product[2] = { ADDR_OF8(CZP->c.lo), ADDR_OF8(CZP->c.hi) };
    SignedMul8 out = { { 0, false, false, false }, 0, { 0, false, false } };
    uint8_t multiplicand;
    uint8_t multiplier;
    uint8_t negatives = 0;

    multiplicand = RD8(CZP->a.lo);
    if ((multiplicand & 0x80) != 0) {
        multiplicand = (uint8_t)(0 - multiplicand);
        negatives++;
    }
    multiplier = RD8(CZP->b.lo);
    if ((multiplier & 0x80) != 0) {
        multiplier = (uint8_t)(0 - multiplier);
        negatives++;
    }
    push8(negatives);
    jsr_push(0xCD2A);
    out.sizes = mul_u8_ax(multiplicand, multiplier);
    jsr_pop();
    out.negatives = pull8();
    if ((out.negatives & 1) != 0) {
        out.negation = negate(product, product, 2);
    }
    return out;
}

static MathRegs mul_s8_shim(MathRegs r)
{
    SignedMul8 m = mul_s8();

    put_flag(&r, P_V, false);       /* BIT #$80, before the multiply */
    r.flags = mul_flags(r.flags, m.sizes);
    r.x = (uint8_t)(m.sizes.product >> 8);
    r.y = 0;
    r.a = (uint8_t)((m.negatives >> 1) | (m.sizes.carry ? 0x80 : 0));
    put_nz(&r, r.a);
    put_flag(&r, P_C, (m.negatives & 1) != 0);
    if ((m.negatives & 1) != 0) {
        r.a = m.negation.value;
        put_nz(&r, r.a);
        put_flag(&r, P_C, m.negation.carry);
        put_flag(&r, P_V, m.negation.overflow);
    }
    return r;
}

/* What a word multiply or divide leaves behind its results: the last byte it loaded or summed, V, and C. */
typedef struct {
    uint8_t last;
    Overflow v;
    bool carry;
} WordEnd;

/*
 * @card 03:CD92 mul_u16
 * WHAT IT DOES: Multiplies two unsigned words, _AX and _BX, for a 32-bit product in _CX and _DX.
 * HOW: _AX copied to CardPointerLo-Hi and shifted out over sixteen rounds, _BX added to the product's top where a bit is set.
 * WAITS: no.
 * Entry: _AX, _BX; C, which the first ROR takes into the copy (it is shifted out again before the end). Exit: X 0, N 0, Z 1,
 * C the bit last shifted out of _CL; A the last sum's byte, or _AH if there was none; V the last add's, or kept; Y kept.
 */
static WordEnd mul_u16(bool carry_in)
{
    const uint16_t multiplier[2] = { ADDR_OF8(CZP->pointer.hi), ADDR_OF8(CZP->pointer.lo) };
    const uint16_t product[4] = { ADDR_OF8(CZP->d.hi), ADDR_OF8(CZP->d.lo), ADDR_OF8(CZP->c.hi), ADDR_OF8(CZP->c.lo) };
    WordEnd out = { 0, { false, false }, carry_in };

    WR8(CZP->c.lo, 0);
    WR8(CZP->c.hi, 0);
    WR8(CZP->d.lo, 0);
    WR8(CZP->d.hi, 0);
    out.last = (uint8_t)(word_copy(WORD(CZP->pointer), WORD(CZP->a)) >> 8);
    for (int round = 0; round < 16; round++) {
        out.carry = shift_right(multiplier, 2, out.carry);
        if (out.carry) {
            WordSum sum = word_add(WORD(CZP->d), WORD(CZP->d), WORD(CZP->b));

            out.last = (uint8_t)(sum.value >> 8);
            out.v = (Overflow){ true, sum.overflow };
            out.carry = sum.carry;
        }
        out.carry = shift_right(product, 4, out.carry);
    }
    return out;
}

static MathRegs mul_u16_exit(MathRegs r, WordEnd end)
{
    r.a = end.last;
    r.x = 0;
    put_v(&r, end.v);
    put_nz(&r, 0);
    put_flag(&r, P_C, end.carry);
    return r;
}

static MathRegs mul_u16_shim(MathRegs r)
{
    return mul_u16_exit(r, mul_u16(carry_of(&r)));
}

/* What mul_s16 made: the count of negative operands, V from negating one, the multiply, and the product's negation. */
typedef struct {
    uint8_t negatives;
    Overflow operand_v;
    WordEnd sizes;
    Sum negation;
} SignedMul16;

/*
 * @card 03:CD57 mul_s16
 * WHAT IT DOES: Multiplies two signed words, _AX and _BX, for a signed 32-bit product in _CX and _DX.
 * HOW: A negative operand negated where it lies and counted in Y; mul_u16; the product negated when the count is odd.
 * WAITS: no.
 * Entry: _AX, _BX; C (as mul_u16 takes it when neither is negative). Exit: X 0, Y the count. Count even: A its half with
 * mul_u16's C in bit 7, C 0, N and Z from A. Odd: A the top byte of the product, N, Z, C and V from the negation.
 */
static SignedMul16 mul_s16(bool carry)
{
    const uint16_t a[2] = { ADDR_OF8(CZP->a.lo), ADDR_OF8(CZP->a.hi) };
    const uint16_t b[2] = { ADDR_OF8(CZP->b.lo), ADDR_OF8(CZP->b.hi) };
    const uint16_t product[4] = { ADDR_OF8(CZP->c.lo), ADDR_OF8(CZP->c.hi), ADDR_OF8(CZP->d.lo), ADDR_OF8(CZP->d.hi) };
    SignedMul16 out = { 0, { false, false }, { 0, { false, false }, false }, { 0, false, false } };
    uint8_t value;

    value = RD8(CZP->a.hi);
    if ((value & 0x80) != 0) {
        Sum s = negate(a, a, 2);

        carry = s.carry;
        out.operand_v = overflow_of(s);
        out.negatives++;
    }
    value = RD8(CZP->b.hi);
    if ((value & 0x80) != 0) {
        Sum s = negate(b, b, 2);

        carry = s.carry;
        out.operand_v = overflow_of(s);
        out.negatives++;
    }
    jsr_push(0xCD78);
    out.sizes = mul_u16(carry);
    jsr_pop();
    if ((out.negatives & 1) != 0) {
        out.negation = negate(product, product, 4);
    }
    return out;
}

static MathRegs mul_s16_shim(MathRegs r)
{
    SignedMul16 m = mul_s16(carry_of(&r));

    put_v(&r, m.operand_v);
    r = mul_u16_exit(r, m.sizes);
    r.y = m.negatives;
    r.a = (uint8_t)((m.negatives >> 1) | (m.sizes.carry ? 0x80 : 0));
    put_nz(&r, r.a);
    put_flag(&r, P_C, (m.negatives & 1) != 0);
    if ((m.negatives & 1) != 0) {
        r.a = m.negation.value;
        put_nz(&r, r.a);
        put_flag(&r, P_C, m.negation.carry);
        put_flag(&r, P_V, m.negation.overflow);
    }
    return r;
}

/* A byte divide's results, and what its rounds left. */
typedef struct {
    uint8_t quotient;
    uint8_t remainder;
    Overflow v;
    bool carry;     /* the last round subtracted */
} Div8;

/*
 * @card 03:CDC3 div_u8
 * WHAT IT DOES: Divides _AL by _BL: the quotient to _CL, the remainder to _DL.
 * HOW: Eight rounds of shift and subtract, the dividend and remainder swapped between A and X.
 * WAITS: no.
 * Entry: _AL, _BL. Exit: A the quotient, X the remainder, Y 0, N 0, Z 1, C 1 when the last round subtracted; V the last
 * subtraction's, or kept.
 */
static Div8 div_u8(void)
{
    Div8 out = { 0, 0, { false, false }, false };

    out.quotient = RD8(CZP->a.lo);      /* the dividend, giving way to the quotient bit by bit */
    for (int round = 0; round < 8; round++) {
        bool top = (out.quotient & 0x80) != 0;
        uint8_t divisor;

        out.quotient = (uint8_t)(out.quotient << 1);
        out.remainder = (uint8_t)((out.remainder << 1) | (top ? 1 : 0));
        divisor = RD8(CZP->b.lo);
        out.carry = out.remainder >= divisor;
        if (out.carry) {
            Sum difference;

            divisor = RD8(CZP->b.lo);
            difference = sub8(out.remainder, divisor, true);
            out.remainder = difference.value;
            out.carry = difference.carry;
            out.v = overflow_of(difference);
            out.quotient++;
        }
    }
    WR8(CZP->c.lo, out.quotient);
    WR8(CZP->d.lo, out.remainder);
    return out;
}

static MathRegs div_u8_shim(MathRegs r)
{
    Div8 d = div_u8();

    r.a = d.quotient;
    r.x = d.remainder;
    r.y = 0;
    put_v(&r, d.v);
    put_nz(&r, 0);
    put_flag(&r, P_C, d.carry);
    return r;
}

/*
 * @card 03:CE4B div_u16_core
 * WHAT IT DOES: The word divide's sixteen rounds: the dividend in _CX and C, the divisor in CardPointerLo-Hi.
 * HOW: Each round the dividend's next bit rolls into the remainder in _DX; where the divisor goes, it is subtracted and a 1
 * rolls into the quotient in _CX.
 * WAITS: no.
 * Entry: _CX the dividend less its top bit, doubled; C that top bit. Exit: X 0, N 0, Z 1, C the bit last shifted out of _CH; A
 * the last byte loaded; V the last subtraction's, or kept; Y kept.
 */
static WordEnd div_u16_core(bool carry_in)
{
    const uint16_t remainder[2] = { ADDR_OF8(CZP->d.lo), ADDR_OF8(CZP->d.hi) };
    const uint16_t quotient[2] = { ADDR_OF8(CZP->c.lo), ADDR_OF8(CZP->c.hi) };
    WordEnd out = { 0, { false, false }, carry_in };

    WR8(CZP->d.lo, 0);
    WR8(CZP->d.hi, 0);
    for (int round = 0; round < 16; round++) {
        uint8_t divisor;

        (void)shift_left(remainder, 2, out.carry);
        out.last = RD8(CZP->d.hi);
        divisor = RD8(CZP->pointer.hi);
        if (out.last == divisor) {
            out.last = RD8(CZP->d.lo);
            divisor = RD8(CZP->pointer.lo);
        }
        out.carry = out.last >= divisor;
        if (out.carry) {
            WordSum difference = word_sub(WORD(CZP->d), WORD(CZP->d), WORD(CZP->pointer));

            out.last = (uint8_t)(difference.value >> 8);
            out.v = (Overflow){ true, difference.overflow };
            out.carry = difference.carry;
        }
        out.carry = shift_left(quotient, 2, out.carry);
    }
    return out;
}

/* The exit of a routine that ends as the word divide's rounds do. */
static MathRegs div_u16_core_exit(MathRegs r, WordEnd end)
{
    r.a = end.last;
    r.x = 0;
    put_v(&r, end.v);
    put_nz(&r, 0);
    put_flag(&r, P_C, end.carry);
    return r;
}

static MathRegs div_u16_core_shim(MathRegs r)
{
    return div_u16_core_exit(r, div_u16_core(carry_of(&r)));
}

/* What div_u16 did: nothing but zeroing the quotient for a divisor of 0, else the rounds. */
typedef struct {
    bool by_zero;
    WordEnd rounds;
} Div16;

/*
 * @card 03:CE2E div_u16
 * WHAT IT DOES: Divides the unsigned word _AX by _BX: the quotient to _CX, the remainder to _DX.
 * HOW: A divisor of 0 gives _CX 0 and leaves _DX. Else _BX to CardPointerLo-Hi, _AX doubled to _CX, and on into div_u16_core.
 * WAITS: no.
 * Entry: _AX, _BX. Exit: divisor 0: A 0, N 0, Z 1, the rest kept. Else as div_u16_core.
 */
static Div16 div_u16(void)
{
    Div16 out = { false, { 0, { false, false }, false } };
    uint8_t value;
    bool top;

    value = RD8(CZP->b.lo);
    value = (uint8_t)(value | RD8(CZP->b.hi));
    if (value == 0) {
        WR8(CZP->c.lo, 0);
        WR8(CZP->c.hi, 0);
        out.by_zero = true;
        return out;
    }
    word_copy(WORD(CZP->pointer), WORD(CZP->b));
    value = RD8(CZP->a.lo);
    top = (value & 0x80) != 0;
    WR8(CZP->c.lo, (uint8_t)(value << 1));
    value = RD8(CZP->a.hi);
    WR8(CZP->c.hi, (uint8_t)((value << 1) | (top ? 1 : 0)));
    out.rounds = div_u16_core((value & 0x80) != 0);     /* it runs on into the core: not a call */
    return out;
}

static MathRegs div_u16_shim(MathRegs r)
{
    Div16 d = div_u16();

    if (d.by_zero) {
        r.a = 0;
        put_nz(&r, 0);
        return r;
    }
    return div_u16_core_exit(r, d.rounds);
}

/* The flag byte with N and Z from a value. */
static uint8_t flags_with_nz(uint8_t flags, uint8_t value)
{
    flags = (uint8_t)(flags & ~(P_N | P_Z));
    return (uint8_t)(flags | (value & 0x80) | (value == 0 ? P_Z : 0));
}

/* What div_s16 left: the flags it pulled last, A, and the remainder's negation if it was made. */
typedef struct {
    uint8_t pulled;
    uint8_t a;
    bool remainder_negated;
    Sum negation;
} SignedDiv16;

/*
 * @card 03:CDDB div_s16
 * WHAT IT DOES: Divides the signed word _AX by _BX: the quotient to _CX, the remainder to _DX, which takes the dividend's sign.
 * HOW: The dividend's sign and the signs' difference kept as two pushed flag bytes; the sizes to _CX (doubled) and
 * CardPointerLo-Hi; div_u16_core; the quotient then the remainder negated as the pulled flags' N says.
 * WAITS: no.
 * Entry: _AX, _BX. Exit: X 0, Y kept; the flags the second pulled (N the dividend's sign, Z its high byte zero, C and V the
 * caller's) unless the remainder was negated, then N, Z, C and V from that; A the last byte the routine loaded.
 */
static SignedDiv16 div_s16(uint8_t flags)
{
    const uint16_t a[2] = { ADDR_OF8(CZP->a.lo), ADDR_OF8(CZP->a.hi) };
    const uint16_t b[2] = { ADDR_OF8(CZP->b.lo), ADDR_OF8(CZP->b.hi) };
    const uint16_t divisor[2] = { ADDR_OF8(CZP->pointer.lo), ADDR_OF8(CZP->pointer.hi) };
    const uint16_t quotient[2] = { ADDR_OF8(CZP->c.lo), ADDR_OF8(CZP->c.hi) };
    const uint16_t remainder[2] = { ADDR_OF8(CZP->d.lo), ADDR_OF8(CZP->d.hi) };
    SignedDiv16 out = { 0, 0, false, { 0, false, false } };
    uint8_t high;
    uint8_t signs;
    uint8_t value;
    bool carry;
    WordEnd end;

    high = RD8(CZP->a.hi);
    push8(php_byte(flags_with_nz(flags, high)));        /* the dividend's sign: the remainder's */
    WR8(CZP->c.hi, high);
    value = RD8(CZP->b.hi);
    signs = (uint8_t)(high ^ value);
    push8(php_byte(flags_with_nz(flags, signs)));       /* the signs differ: the quotient's */
    value = RD8(CZP->a.lo);
    WR8(CZP->c.lo, value);
    value = RD8(CZP->a.hi);
    if ((value & 0x80) != 0) {
        (void)negate(a, quotient, 2);
    }
    value = (uint8_t)(word_copy(WORD(CZP->pointer), WORD(CZP->b)) >> 8);
    if ((value & 0x80) != 0) {
        (void)negate(b, divisor, 2);
    }
    carry = shift_left(quotient, 2, false);
    jsr_push(0xCE11);
    end = div_u16_core(carry);
    jsr_pop();
    out.a = end.last;
    out.pulled = pull8();
    if ((out.pulled & P_N) != 0) {
        out.a = negate(quotient, quotient, 2).value;
    }
    out.pulled = pull8();
    if ((out.pulled & P_N) != 0) {
        out.negation = negate(remainder, remainder, 2);
        out.remainder_negated = true;
        out.a = out.negation.value;
    }
    return out;
}

static MathRegs div_s16_shim(MathRegs r)
{
    SignedDiv16 d = div_s16(r.flags);

    r.a = d.a;
    r.x = 0;
    r.flags = d.pulled;
    if (d.remainder_negated) {
        put_nz(&r, d.negation.value);
        put_flag(&r, P_C, d.negation.carry);
        put_flag(&r, P_V, d.negation.overflow);
    }
    return r;
}

/* What the square root's rounds left: the last high subtraction's byte and V, and whether the last round subtracted. */
typedef struct {
    uint8_t last;
    bool overflow;
    bool carry;
} SqrtEnd;

/*
 * @card 03:CE89 sqrt_byte
 * WHAT IT DOES: Four bits of a square root from the byte in CardPointerLo.
 * HOW: Each round the root in _CL and the trial in CardCopyHi and CardFileLo double, two more bits move into the remainder in
 * CardPointerHi and CardCopyLo, and the trial plus 1 is subtracted where it goes.
 * WAITS: no.
 * Entry: CardPointerLo; the root, trial and remainder so far. Exit: Y 0, N 0, Z 1, C 1 when the last round subtracted; A and V
 * from the last high subtraction; X kept.
 */
static SqrtEnd sqrt_byte(void)
{
    const uint16_t trial[2] = { ADDR_OF8(CZP->copy.hi), ADDR_OF8(CZP->file.lo) };
    const uint16_t working[3] = { ADDR_OF8(CZP->pointer.lo), ADDR_OF8(CZP->pointer.hi), ADDR_OF8(CZP->copy.lo) };
    const uint16_t root[1] = { ADDR_OF8(CZP->c.lo) };
    SqrtEnd out = { 0, false, false };

    for (int round = 0; round < 4; round++) {
        WordSum trial_difference;

        (void)shift_left(root, 1, false);
        (void)shift_left(trial, 2, false);
        for (int pair = 0; pair < 2; pair++) {
            (void)shift_left(working, 3, false);
        }
        INC8(CZP->copy.hi);
        /* does the trial go into the remainder? */
        trial_difference = word_sub(NO_WORD, WORD2(CZP->pointer.hi, CZP->copy.lo), WORD2(CZP->copy.hi, CZP->file.lo));
        out.carry = trial_difference.carry;
        if (!out.carry) {
            DEC8(CZP->copy.hi);
        } else {
            trial_difference = word_sub(WORD2(CZP->pointer.hi, CZP->copy.lo), WORD2(CZP->pointer.hi, CZP->copy.lo),
                                        WORD2(CZP->copy.hi, CZP->file.lo));
            out.carry = trial_difference.carry;
            INC8(CZP->copy.hi);
            INC8(CZP->c.lo);
        }
        out.last = (uint8_t)(trial_difference.value >> 8);
        out.overflow = trial_difference.overflow;
    }
    return out;
}

static MathRegs sqrt_exit(MathRegs r, SqrtEnd end)
{
    r.a = end.last;
    r.y = 0;
    put_flag(&r, P_V, end.overflow);
    put_nz(&r, 0);
    put_flag(&r, P_C, end.carry);
    return r;
}

static MathRegs sqrt_byte_shim(MathRegs r)
{
    return sqrt_exit(r, sqrt_byte());
}

/*
 * @card 03:CE75 sqrt_u16
 * WHAT IT DOES: The square root of the word _AX, to _CL.
 * HOW: The work bytes cleared; sqrt_byte for _AH, then on into it for _AL, four bits of the root from each.
 * WAITS: no.
 * Entry: _AX. Exit: as sqrt_byte.
 */
static SqrtEnd sqrt_u16(void)
{
    uint8_t value;

    WR8(CZP->pointer.hi, 0);
    WR8(CZP->copy.lo, 0);
    WR8(CZP->copy.hi, 0);
    WR8(CZP->file.lo, 0);
    WR8(CZP->c.lo, 0);
    value = RD8(CZP->a.hi);
    WR8(CZP->pointer.lo, value);
    jsr_push(0xCE85);
    (void)sqrt_byte();
    jsr_pop();
    value = RD8(CZP->a.lo);
    WR8(CZP->pointer.lo, value);
    return sqrt_byte();         /* it runs on into sqrt_byte: not a call */
}

static MathRegs sqrt_u16_shim(MathRegs r)
{
    return sqrt_exit(r, sqrt_u16());
}

/* A sine, for an angle the table holds. */
typedef struct {
    bool in_range;
    uint8_t value;
} Sine;

/*
 * @card 03:CEC8 sin_byte
 * WHAT IT DOES: The sine of an angle of 0 to 86 degrees, in 256ths.
 * HOW: MathSinTable read at the angle.
 * WAITS: no.
 * Entry: A the angle. Exit: below 87: A the sine, X the angle, N and Z from A, C 0. Else A the angle, C 1, N and Z from A less
 * 87. Y, V kept.
 */
static Sine sin_byte(uint8_t angle)
{
    Sine out = { angle < SIN_LIMIT, angle };

    if (out.in_range) {
        out.value = RD8_IDX(COL(CMATHTABLES->sin), angle);
    }
    return out;
}

/* sin_byte's exit for the angle it was given. */
static MathRegs sine_exit(MathRegs r, uint8_t angle, Sine s)
{
    if (!s.in_range) {
        r.a = angle;
        put_nz(&r, (uint8_t)(angle - SIN_LIMIT));
        put_flag(&r, P_C, true);
        return r;
    }
    r.x = angle;
    r.a = s.value;
    put_nz(&r, r.a);
    put_flag(&r, P_C, false);
    return r;
}

static MathRegs sin_byte_shim(MathRegs r)
{
    return sine_exit(r, r.a, sin_byte(r.a));
}

/* A cosine: the angle it asked the sine of, with V from making it, and the sine. */
typedef struct {
    Sum angle;
    Sine sine;
} Cosine;

/*
 * @card 03:CEC3 cos_byte
 * WHAT IT DOES: The cosine of an angle in degrees, in 256ths.
 * HOW: 90 less the angle, by EOR, SEC and ADC, and on into sin_byte.
 * WAITS: no.
 * Entry: A the angle. Exit: as sin_byte for 90 less it; V from that addition.
 */
static Cosine cos_byte(uint8_t angle)
{
    Cosine out;

    out.angle = add8((uint8_t)(angle ^ 0xFF), RIGHT_ANGLE, true);
    out.sine = sin_byte(out.angle.value);       /* it runs on into sin_byte: not a call */
    return out;
}

static MathRegs cos_byte_shim(MathRegs r)
{
    Cosine c = cos_byte(r.a);

    put_flag(&r, P_V, c.angle.overflow);
    return sine_exit(r, c.angle.value, c.sine);
}

/* An arctangent, and the bit its rotates of _AX left in C. */
typedef struct {
    uint8_t angle;
    bool carry;
} Arctangent;

/*
 * @card 03:CED2 atan_byte
 * WHAT IT DOES: The angle in degrees whose tangent is X 64ths.
 * HOW: _AX is rotated (_AH once into _AL, _AL twice), a result nothing here uses; MathAtanTable read at X.
 * WAITS: no.
 * Entry: X; _AX and C (rotated). Exit: A the angle, N and Z from it; C the bit the last ROR took from _AL; X, Y, V kept.
 */
static Arctangent atan_byte(uint8_t index, bool carry)
{
    const uint16_t high_then_low[2] = { ADDR_OF8(CZP->a.hi), ADDR_OF8(CZP->a.lo) };
    const uint16_t low[1] = { ADDR_OF8(CZP->a.lo) };
    Arctangent out;

    carry = shift_right(high_then_low, 2, carry);
    out.carry = shift_right(low, 1, carry);
    out.angle = RD8_IDX(COL(CMATHTABLES->atan), index);
    return out;
}

static MathRegs atan_byte_shim(MathRegs r)
{
    Arctangent t = atan_byte(r.x, carry_of(&r));

    r.a = t.angle;
    put_nz(&r, r.a);
    put_flag(&r, P_C, t.carry);
    return r;
}

/* A bank 0 math entry: the math bank mapped (a BSR), the routine called (a JSR), and a tail jump to put the bank back. */
static MathRegs math_entry(MathRegs r, uint16_t map_return, uint16_t call_return, MathRegs (*routine)(MathRegs))
{
    KeptRegisters kept;

    jsr_push(map_return);
    r.a = map_math_bank(r.a);
    jsr_pop();
    put_nz(&r, r.a);
    jsr_push(call_return);
    r = routine(r);
    jsr_pop();
    kept = unmap_math_bank(r.a, r.flags);
    r.a = kept.a;
    r.flags = kept.flags;
    return r;
}

void abi_mul_s8(void)
{
    math_regs_exit_shim(mul_s8_shim(math_regs_entry()));
}

void abi_mul_u16(void)
{
    math_regs_exit_shim(mul_u16_shim(math_regs_entry()));
}

void abi_mul_s16(void)
{
    math_regs_exit_shim(mul_s16_shim(math_regs_entry()));
}

void abi_div_u8(void)
{
    math_regs_exit_shim(div_u8_shim(math_regs_entry()));
}

void abi_div_u16_core(void)
{
    math_regs_exit_shim(div_u16_core_shim(math_regs_entry()));
}

void abi_div_u16(void)
{
    math_regs_exit_shim(div_u16_shim(math_regs_entry()));
}

void abi_div_s16(void)
{
    math_regs_exit_shim(div_s16_shim(math_regs_entry()));
}

void abi_sqrt_byte(void)
{
    math_regs_exit_shim(sqrt_byte_shim(math_regs_entry()));
}

void abi_sqrt_u16(void)
{
    math_regs_exit_shim(sqrt_u16_shim(math_regs_entry()));
}

void abi_sin_byte(void)
{
    math_regs_exit_shim(sin_byte_shim(math_regs_entry()));
}

void abi_cos_byte(void)
{
    math_regs_exit_shim(cos_byte_shim(math_regs_entry()));
}

void abi_atan_byte(void)
{
    math_regs_exit_shim(atan_byte_shim(math_regs_entry()));
}

/*
 * @card 00:FDBF ma_mul8s
 * WHAT IT DOES: The BIOS's signed byte multiply: mul_s8.
 * HOW: map_math_bank, the routine, and a tail jump to unmap_math_bank.
 * WAITS: no.
 * Entry: _AL, _BL signed; the other registers and the flags as mul_s8 takes them. Exit: _CX the signed product; the
 * registers and flags as mul_s8 leaves them, the flags as pushed (T clear, B set).
 */
MathRegs ma_mul8s(MathRegs r)
{
    return math_entry(r, 0xFDC1, 0xFDC4, mul_s8_shim);
}

void abi_ma_mul8s(void)
{
    math_regs_exit_shim(ma_mul8s(math_regs_entry()));
}

/*
 * @card 00:FDCD ma_mul16s
 * WHAT IT DOES: The BIOS's signed word multiply: mul_s16.
 * HOW: map_math_bank, the routine, and a tail jump to unmap_math_bank.
 * WAITS: no.
 * Entry: _AX, _BX signed (left as their sizes); the other registers and the flags as mul_s16 takes them. Exit: _CX and
 * _DX the signed 32-bit product; the registers and flags as mul_s16 leaves them, the flags as pushed (T clear, B set).
 */
MathRegs ma_mul16s(MathRegs r)
{
    return math_entry(r, 0xFDCF, 0xFDD2, mul_s16_shim);
}

void abi_ma_mul16s(void)
{
    math_regs_exit_shim(ma_mul16s(math_regs_entry()));
}

/*
 * @card 00:FDD4 ma_mul16u
 * WHAT IT DOES: The BIOS's unsigned word multiply: mul_u16.
 * HOW: map_math_bank, the routine, and a tail jump to unmap_math_bank.
 * WAITS: no.
 * Entry: _AX, _BX; the other registers and the flags as mul_u16 takes them. Exit: _CX and _DX the 32-bit product; the
 * registers and flags as mul_u16 leaves them, the flags as pushed (T clear, B set).
 */
MathRegs ma_mul16u(MathRegs r)
{
    return math_entry(r, 0xFDD6, 0xFDD9, mul_u16_shim);
}

void abi_ma_mul16u(void)
{
    math_regs_exit_shim(ma_mul16u(math_regs_entry()));
}

/*
 * @card 00:FDDB ma_div8u
 * WHAT IT DOES: The BIOS's unsigned byte divide: div_u8.
 * HOW: map_math_bank, the routine, and a tail jump to unmap_math_bank.
 * WAITS: no.
 * Entry: _AL the dividend, _BL the divisor; the other registers and the flags as div_u8 takes them. Exit: _CL the
 * quotient, _DL the remainder; the registers and flags as div_u8 leaves them, the flags as pushed (T clear, B set).
 */
MathRegs ma_div8u(MathRegs r)
{
    return math_entry(r, 0xFDDD, 0xFDE0, div_u8_shim);
}

void abi_ma_div8u(void)
{
    math_regs_exit_shim(ma_div8u(math_regs_entry()));
}

/*
 * @card 00:FDE2 ma_div16s
 * WHAT IT DOES: The BIOS's signed word divide: div_s16.
 * HOW: map_math_bank, the routine, and a tail jump to unmap_math_bank.
 * WAITS: no.
 * Entry: _AX the dividend, _BX the divisor; the other registers and the flags as div_s16 takes them. Exit: _CX the
 * quotient, _DX the remainder; the registers and flags as div_s16 leaves them, the flags as pushed (T clear, B set).
 */
MathRegs ma_div16s(MathRegs r)
{
    return math_entry(r, 0xFDE4, 0xFDE7, div_s16_shim);
}

void abi_ma_div16s(void)
{
    math_regs_exit_shim(ma_div16s(math_regs_entry()));
}

/*
 * @card 00:FDE9 ma_div16u
 * WHAT IT DOES: The BIOS's unsigned word divide: div_u16.
 * HOW: map_math_bank, the routine, and a tail jump to unmap_math_bank.
 * WAITS: no.
 * Entry: _AX the dividend, _BX the divisor; the other registers and the flags as div_u16 takes them. Exit: _CX the
 * quotient, _DX the remainder; _CX 0 for a divisor of 0; the registers and flags as div_u16 leaves them, the flags as
 * pushed (T clear, B set).
 */
MathRegs ma_div16u(MathRegs r)
{
    return math_entry(r, 0xFDEB, 0xFDEE, div_u16_shim);
}

void abi_ma_div16u(void)
{
    math_regs_exit_shim(ma_div16u(math_regs_entry()));
}

/*
 * @card 00:FDF0 ma_sqrt
 * WHAT IT DOES: The BIOS's square root: sqrt_u16.
 * HOW: map_math_bank, the routine, and a tail jump to unmap_math_bank.
 * WAITS: no.
 * Entry: _AX; the other registers and the flags as sqrt_u16 takes them. Exit: _CL the root; the registers and flags as
 * sqrt_u16 leaves them, the flags as pushed (T clear, B set).
 */
MathRegs ma_sqrt(MathRegs r)
{
    return math_entry(r, 0xFDF2, 0xFDF5, sqrt_u16_shim);
}

void abi_ma_sqrt(void)
{
    math_regs_exit_shim(ma_sqrt(math_regs_entry()));
}

/*
 * @card 00:FDF7 ma_cos
 * WHAT IT DOES: The BIOS's cosine: cos_byte.
 * HOW: map_math_bank, the routine, and a tail jump to unmap_math_bank.
 * WAITS: no.
 * Entry: A the angle in degrees; the other registers and the flags as cos_byte takes them. Exit: A the cosine in 256ths;
 * the registers and flags as cos_byte leaves them, the flags as pushed (T clear, B set).
 */
MathRegs ma_cos(MathRegs r)
{
    return math_entry(r, 0xFDF9, 0xFDFC, cos_byte_shim);
}

void abi_ma_cos(void)
{
    math_regs_exit_shim(ma_cos(math_regs_entry()));
}

/*
 * @card 00:FDFE ma_sin
 * WHAT IT DOES: The BIOS's sine: sin_byte.
 * HOW: map_math_bank, the routine, and a tail jump to unmap_math_bank.
 * WAITS: no.
 * Entry: A the angle in degrees; the other registers and the flags as sin_byte takes them. Exit: A the sine in 256ths;
 * the registers and flags as sin_byte leaves them, the flags as pushed (T clear, B set).
 */
MathRegs ma_sin(MathRegs r)
{
    return math_entry(r, 0xFE00, 0xFE03, sin_byte_shim);
}

void abi_ma_sin(void)
{
    math_regs_exit_shim(ma_sin(math_regs_entry()));
}

/*
 * @card 00:FE05 ma_atni
 * WHAT IT DOES: The BIOS's arctangent: atan_byte.
 * HOW: map_math_bank, the routine, and a tail jump to unmap_math_bank.
 * WAITS: no.
 * Entry: X the index, _AX shifted; the other registers and the flags as atan_byte takes them. Exit: A the angle in
 * degrees; the registers and flags as atan_byte leaves them, the flags as pushed (T clear, B set).
 */
MathRegs ma_atni(MathRegs r)
{
    return math_entry(r, 0xFE07, 0xFE0A, atan_byte_shim);
}

void abi_ma_atni(void)
{
    math_regs_exit_shim(ma_atni(math_regs_entry()));
}

enum { BCD_DIGIT_LIMIT = 0x0A, BCD_HIGH_LIMIT = 0xA0, BCD_LOW_DIGIT = 0x0F, BCD_HIGH_DIGIT = 0xF0,
       BINBCD_LIMIT = 100 };

/*
 * @card 00:E600 ex_bcdbin
 * WHAT IT DOES: Turns a two-digit BCD byte into binary.
 * HOW: X is pushed; ten times the high digit, made as twice it plus eight times it in CardPointerLo, plus the
 * low digit; X is pulled. A digit of ten or more gives the byte back unchanged, with C set.
 * WAITS: no.
 * Entry: A; X (only kept). Exit: A the result, C clear, V clear; or A as given, C set, and V kept if the high
 * digit was bad, clear if the low one was. N and Z from X, which is kept.
 */
BcdConvert ex_bcdbin(uint8_t bcd, uint8_t x)
{
    BcdConvert out = { false, bcd, 0 };
    uint8_t tens;

    push8(x);
    if ((bcd & BCD_HIGH_DIGIT) < BCD_HIGH_LIMIT) {
        tens = (uint8_t)((bcd & BCD_HIGH_DIGIT) >> 1);
        WR8(CZP->pointer.lo, tens);
        tens = (uint8_t)(((tens >> 1) >> 1) + RD8(CZP->pointer.lo));
        WR8(CZP->pointer.lo, tens);
        out.tens = tens;
        if ((bcd & BCD_LOW_DIGIT) < BCD_DIGIT_LIMIT) {
            uint8_t sum = (uint8_t)((bcd & BCD_LOW_DIGIT) + RD8(CZP->pointer.lo));

            out.converted = true;
            out.value = sum;
        }
    }
    (void)pull8();
    return out;
}

void abi_ex_bcdbin(void)
{
    bool high_bad = (cpu.a & BCD_HIGH_DIGIT) >= BCD_HIGH_LIMIT;
    BcdConvert out = ex_bcdbin(cpu.a, cpu.x);

    cpu.a = out.value;
    abi_nz(cpu.x);
    abi_flag(P_C, !out.converted);
    if (!high_bad) {
        abi_flag(P_V, false);
    }
}

/*
 * @card 00:E621 ex_binbcd
 * WHAT IT DOES: Turns a binary byte below 100 into two BCD digits.
 * HOW: Takes tens off counting them, then puts the count in the high digit; the units go
 * through CardPointerLo. 100 or more gives the byte back with C set.
 * WAITS: no.
 * Entry: A; X (pushed below 100, and kept). Exit: A the result, C clear, V clear, N and Z from X, which is
 * kept. 100 or more: A kept, C set, N and Z from A less 100. V kept.
 * Not run by any script.
 */
BcdConvert ex_binbcd(uint8_t value, uint8_t x)
{
    BcdConvert out = { false, value, 0 };
    uint8_t units;

    if (value >= BINBCD_LIMIT) {
        return out;
    }
    push8(x);
    out.tens = value / 10;
    units = value % 10;
    WR8(CZP->pointer.lo, units);
    (void)RD8(CZP->pointer.lo);
    out.converted = true;
    out.value = (uint8_t)((out.tens << 4) | units);
    (void)pull8();
    return out;
}

void abi_ex_binbcd(void)
{
    uint8_t given = cpu.a;
    BcdConvert out = ex_binbcd(given, cpu.x);

    cpu.a = out.value;
    abi_flag(P_C, !out.converted);
    if (out.converted) {
        abi_nz(cpu.x);
        abi_flag(P_V, false);
    } else {
        abi_nz((uint8_t)(given - BINBCD_LIMIT));
    }
}
