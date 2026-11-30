/*
 * Two-byte sums and differences in memory, in the order the card makes them: the low byte of the first operand, the low
 * byte of the second, the result's low byte stored; then the same for the high bytes, with the carry. An operand is a pair
 * of bytes in memory, a constant, or the two bytes a zero page pointer reaches (offsets 0 and 1, the pointer read again
 * for each). The result is also given back, with the carry (for a difference: no borrow) and the overflow of its high byte.
 */
#ifndef CARD_WORDS_H
#define CARD_WORDS_H

#include "card.h"
#include "card_access.h"

typedef enum { WORD_NONE, WORD_MEMORY, WORD_CONSTANT, WORD_POINTED } WordKind;

typedef struct {
    WordKind kind;
    uint16_t lo;    /* WORD_MEMORY: the low byte's address; WORD_POINTED: the pointer's; WORD_CONSTANT: the value */
    uint16_t hi;    /* WORD_MEMORY: the high byte's address */
} Word;

typedef struct {
    uint16_t value;
    bool carry;
    bool overflow;
} WordSum;

/* A pair of zero page or RAM bytes held as one field with lo and hi. */
#define WORD(field) ((Word){ WORD_MEMORY, ADDR_OF8((field).lo), ADDR_OF8((field).hi) })
/* Two one-byte fields as a pair. */
#define WORD2(lo_field, hi_field) ((Word){ WORD_MEMORY, ADDR_OF8(lo_field), ADDR_OF8(hi_field) })
/* The word at a zero page pointer. */
#define POINTED(pointer_lo) ((Word){ WORD_POINTED, ADDR_OF8(pointer_lo), 0 })
#define NO_WORD ((Word){ WORD_NONE, 0, 0 })

static inline Word word_of(uint16_t value)
{
    return (Word){ WORD_CONSTANT, value, 0 };
}

static inline uint8_t word_byte(Word w, unsigned i)
{
    switch (w.kind) {
    case WORD_MEMORY:
        return rd8(i == 0 ? w.lo : w.hi);
    case WORD_POINTED:
        return rd8_zp_y(w.lo, (uint8_t)i);
    default:
        return (uint8_t)(w.lo >> (8 * i));
    }
}

static inline void word_store(Word w, unsigned i, uint8_t value)
{
    switch (w.kind) {
    case WORD_MEMORY:
        wr8(i == 0 ? w.lo : w.hi, value);
        break;
    case WORD_POINTED:
        wr8_zp_y(w.lo, (uint8_t)i, value);
        break;
    default:
        break;
    }
}

/* One byte of the pair; `also` is a second place the result's byte is stored, after the first. */
static inline WordSum word_math(Word to, Word also, Word a, Word b, bool subtract)
{
    WordSum out = { 0, subtract, false };

    for (unsigned i = 0; i < 2; i++) {
        uint8_t left = word_byte(a, i);
        uint8_t right = word_byte(b, i);
        Sum s = subtract ? sub8(left, right, out.carry) : add8(left, right, out.carry);

        word_store(to, i, s.value);
        word_store(also, i, s.value);
        out.value = (uint16_t)(out.value | (s.value << (8 * i)));
        out.carry = s.carry;
        out.overflow = s.overflow;
    }
    return out;
}

static inline WordSum word_add(Word to, Word a, Word b)
{
    return word_math(to, NO_WORD, a, b, false);
}

static inline WordSum word_sub(Word to, Word a, Word b)
{
    return word_math(to, NO_WORD, a, b, true);
}

/* A copy, the low byte read and stored before the high. Gives the word copied. */
static inline uint16_t word_copy(Word to, Word from)
{
    uint16_t value = 0;

    for (unsigned i = 0; i < 2; i++) {
        uint8_t byte = word_byte(from, i);

        word_store(to, i, byte);
        value = (uint16_t)(value | (byte << (8 * i)));
    }
    return value;
}

#endif
