#!/usr/bin/env python3
"""equiv.py -- every routine's assembly run against its C, on the same starting state.

For each @routine in src/rondo (its bytes on the disc, its run address and bank, its abi_ wrapper):

  1. memory is laid out as the game builds it: tools/rondo/codemap.py replays the game's own load lists, and the
     routine is given a memory that holds it at its run address, the bank registers its load list set, the
     System Card, and work RAM filled from a seed (zRamBaseBank alone is set to what the boot program stores);
  2. the routine's own bytes are run by a HuC6280 model (generated here from tools/rondo/huc.py's opcode table)
     until its RTS;
  3. the same starting memory and registers are given to the C (the abi_ wrapper), which runs over the same bus;
  4. what each left is compared: every byte of RAM, the bank registers, the hardware writes in order, the stack
     pointer, and (reported apart, as the C only promises the registers a caller reads) A, X, Y and the flags.

Each routine is tried on several starting states. One line per routine goes to build/rondo/equiv/report.tsv:

  EQUIVALENT   every state that ran to the end on both sides left the same memory, bank registers and writes
  REGISTERS    as EQUIVALENT, but A, X, Y or flags differed at the end on some state (may be registers no caller reads)
  GIVEN        differs on arbitrary states, but the same on every state once one register has one value on entry
               (the C takes as given what its callers always pass)
  DIFFERENT    some state left different memory, writes, bank registers or stack pointer, or ended differently
  UNTESTED     no state ran to the end on both sides (why is given)
  NO_C         the routine has no abi_ wrapper

It tests only the states it tries; it is not a proof. Calls are not stubbed: a routine is run with what it calls,
in assembly on one side and in C on the other, so a fault in a callee also shows in its callers.

    python3 tools/rondo/equiv.py                 all routines
    python3 tools/rondo/equiv.py NAME...         only these
    python3 tools/rondo/equiv.py --trace NAME K  the instructions and bus accesses of both sides for state K
    python3 tools/rondo/equiv.py --entries FILE  every routine's index, bank, run address and first bytes, for rondoplay
"""
import collections
import csv
import glob
import json
import os
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import asmfile  # noqa: E402
import codemap
import huc  # noqa: E402

TOP = asmfile.TOP
OUT = os.path.join(TOP, "build", "rondo", "equiv")
OBJ = os.path.join(OUT, "obj")
CARD = os.path.join(TOP, "build", "syscard", "image.bin")
if not os.path.exists(CARD):                    # the card's own build not made: the card's ROM, as the game runs with it
    CARD = os.path.join(TOP, "build", "rondo", "system", "syscard3.pce")
CC = os.environ.get("CC", "cc")
INCLUDE = os.path.join(TOP, "src", "rondo", "include")
CARD_INCLUDE = os.path.join(TOP, "syscard", "include")
STATES = int(os.environ.get("EQUIV_STATES", "48"))   # starting states per routine (EQUIV_STATES to try more)
RUN = re.compile(r"@run\s+([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})")
ABI = re.compile(r"^(static\s+)?void\s+(abi_\w+)\s*\(\s*void\s*\)\s*\{", re.M)
ABI_MACRO = re.compile(r"^#define\s+(\w+)\(name\)\s+void\s+abi_##name\s*\(\s*void\s*\)", re.M)
RAM_BANK = 0xF8
# A routine whose header says it is entered with X an object's slot is tried only with X a slot, $00 to $57: the
# objects' columns are $58 bytes, and the game's object loop gives no other X.
X_SLOT = re.compile(r"Entry:[^.;]*(?:\bX (?:the |an? )?(?:object|slot)\b|\b(?:object|slot) \(X\))", re.I)
ZRAM_BASE_BANK = 0x68                                   # what the boot program stores in zRamBaseBank

# Banks the game maps at run time over what its load list had mapped while reading the code, by (memory, bank of
# the code): {MPR page: bank}.  Each entry names the instruction that does it.
RUNTIME_BANKS = {
    # FrameInterrupt (69:41xx): lda #$03 / clc / adc zRamBaseBank / tam #$10, then jsr FrameModeDispatch: every game
    # mode's logic (the stage program and the player and object code it calls, the menus) runs with bank 3 +
    # zRamBaseBank at $8000.  The load lists had other banks there while reading.
    (None, None): {4: 0x03 + ZRAM_BASE_BANK},
    # MapOverlayBanks5And6: lda #$05 / clc / adc zRamBaseBank / tam #$20, inc / tam #$40, called by the stage program
    # before the player's code: Richter's and Maria's code runs with 5 + zRamBaseBank at $A000 and 6 + it at $C000
    # (the load lists read it with other banks there).
    **{(None, 0x05 + ZRAM_BASE_BANK + k): {5: 0x05 + ZRAM_BASE_BANK, 6: 0x06 + ZRAM_BASE_BANK} for k in range(2)},
    # SoundStopAll, SoundFrameTick and the other sound calls (69:43xx): lda #$0D / clc / adc zRamBaseBank / tam #$10,
    # inc / tam #$20, inc / tam #$40, then the driver: the sound driver runs with its own three banks.
    **{(None, 0x0D + ZRAM_BASE_BANK + k): {4: 0x0D + ZRAM_BASE_BANK, 5: 0x0E + ZRAM_BASE_BANK, 6: 0x0F + ZRAM_BASE_BANK}
       for k in range(3)},
    # FileMenuFrame (6B:91E2): lda #$07 / clc / adc zRamBaseBank / tam #$20, then the page's handler by
    # MenuStepDispatch: every file-menu page runs with bank 7 + zRamBaseBank at $A000.
    ("boot04-06", 0x6B): {5: 0x07 + ZRAM_BASE_BANK},
}

# ---------------------------------------------------------------------------------------------------------------
# The HuC6280 model: one case per opcode, written from huc.OPS.

EA = {
    "zp": "ea = 0x2000 | F8();",
    "zpx": "ea = 0x2000 | ((F8() + X) & 0xFF);",
    "zpy": "ea = 0x2000 | ((F8() + Y) & 0xFF);",
    "izp": "t = F8(); ea = PTR(t);",
    "izx": "t = (F8() + X) & 0xFF; ea = PTR(t);",
    "izy": "t = F8(); ea = (uint16_t)(PTR(t) + Y);",
    "abs": "ea = F16();",
    "abx": "ea = (uint16_t)(F16() + X);",
    "aby": "ea = (uint16_t)(F16() + Y);",
}
READ = {
    "lda": "A = v; NZ(A);",
    "ldx": "X = v; NZ(X);",
    "ldy": "Y = v; NZ(Y);",
    "ora": "if (tf) { m = RD(0x2000 | X); m |= v; WR(0x2000 | X, m); NZ(m); } else { A |= v; NZ(A); }",
    "and": "if (tf) { m = RD(0x2000 | X); m &= v; WR(0x2000 | X, m); NZ(m); } else { A &= v; NZ(A); }",
    "eor": "if (tf) { m = RD(0x2000 | X); m ^= v; WR(0x2000 | X, m); NZ(m); } else { A ^= v; NZ(A); }",
    "adc": "if (tf) { m = RD(0x2000 | X); m = op_adc(m, v); WR(0x2000 | X, m); } else A = op_adc(A, v);",
    "sbc": "A = op_sbc(A, v);",
    "cmp": "CMP(A, v);",
    "cpx": "CMP(X, v);",
    "cpy": "CMP(Y, v);",
    "bit": "P = (uint8_t)((P & ~(P_Z | P_N | P_V)) | (v & 0xC0) | ((A & v) ? 0 : P_Z));",
}
STORE = {"sta": "A", "stx": "X", "sty": "Y", "stz": "0"}
RMW = {
    "asl": "SETC(v & 0x80); v = (uint8_t)(v << 1); NZ(v);",
    "lsr": "SETC(v & 1); v >>= 1; NZ(v);",
    "rol": "t = v >> 7; v = (uint8_t)((v << 1) | (P & P_C)); SETC(t); NZ(v);",
    "ror": "t = v & 1; v = (uint8_t)((v >> 1) | ((P & P_C) << 7)); SETC(t); NZ(v);",
    "inc": "v++; NZ(v);",
    "dec": "v--; NZ(v);",
    "tsb": "P = (uint8_t)((P & ~(P_Z | P_N | P_V)) | (v & 0xC0) | ((A & v) ? 0 : P_Z)); v |= A;",
    "trb": "P = (uint8_t)((P & ~(P_Z | P_N | P_V)) | (v & 0xC0) | ((A & v) ? 0 : P_Z)); v &= (uint8_t)~A;",
}
BRANCH = {
    "bpl": "!(P & P_N)", "bmi": "(P & P_N)", "bvc": "!(P & P_V)", "bvs": "(P & P_V)",
    "bcc": "!(P & P_C)", "bcs": "(P & P_C)", "bne": "!(P & P_Z)", "beq": "(P & P_Z)", "bra": "1",
}
IMPLIED = {
    "nop": "", "csl": "", "csh": "",
    "clc": "P &= (uint8_t)~P_C;", "sec": "P |= P_C;", "cld": "P &= (uint8_t)~P_D;", "sed": "P |= P_D;",
    "cli": "P &= (uint8_t)~P_I;", "sei": "P |= P_I;", "clv": "P &= (uint8_t)~P_V;", "set": "P |= P_T;",
    "tax": "X = A; NZ(X);", "tay": "Y = A; NZ(Y);", "txa": "A = X; NZ(A);", "tya": "A = Y; NZ(A);",
    "tsx": "X = S; NZ(X);", "txs": "S = X;",
    "inx": "X++; NZ(X);", "iny": "Y++; NZ(Y);", "dex": "X--; NZ(X);", "dey": "Y--; NZ(Y);",
    "sxy": "t = X; X = Y; Y = (uint8_t)t;", "sax": "t = A; A = X; X = (uint8_t)t;",
    "say": "t = A; A = Y; Y = (uint8_t)t;", "cla": "A = 0;", "clx": "X = 0;", "cly": "Y = 0;",
    "pha": "PUSH(A);", "phx": "PUSH(X);", "phy": "PUSH(Y);", "php": "PUSH(P | P_B);",
    "pla": "A = PULL(); NZ(A);", "plx": "X = PULL(); NZ(X);", "ply": "Y = PULL(); NZ(Y);", "plp": "P = PULL();",
    # The run is over at an RTS of its own (no call of its own still open) that pops at or above where it began.  A
    # callee's RTS is not, even where the routine has dropped its own return first (PLA PLA, then a call).
    "rts": "own = OWN(); if (S >= stop_s && (!own || SENTINEL())) { end = END_RET; goto out; }"
           # one byte of the run's own return and one pushed below it: a stack the run left uneven
           " if (!own && (uint8_t)(S + 1) == stop_s) { end = END_BAD; goto out; } if (own) depth--;"
           " alt = PUSHED(); t = PULL(); t |= PULL() << 8; pc = (uint16_t)(t + 1);"
           # a return lands just after a JSR or BSR: one anywhere else took an address the run itself wrote over
           " if (mem_rd((uint16_t)(t - 2)) != 0x20 && mem_rd((uint16_t)(t - 1)) != 0x44) {"
           # an address the code pushed itself, then RTS: a jump (a dispatch), which closes no call
           " if (!(alt && is_code_start(pc))) { end = END_BAD; goto out; } }",
    "rti": "own = OWN(); if (S >= stop_s && (!own || SENTINEL())) { end = END_RET; goto out; } if (own) depth--; P = PULL(); t = PULL(); t |= PULL() << 8; pc = (uint16_t)t;",
    "brk": "end = END_BAD; goto out;",
}
BLOCK = {
    "tii": "WR(dst, RD(src)); src++; dst++;",
    "tdd": "WR(dst, RD(src)); src--; dst--;",
    "tin": "WR(dst, RD(src)); src++;",
    "tia": "WR((uint16_t)(dst + alt), RD(src)); src++; alt ^= 1;",
    "tai": "WR(dst, RD((uint16_t)(src + alt))); dst++; alt ^= 1;",
}


def opcode_case(code, name, mode):
    if name in READ:
        body = ("v = F8();" if mode == "imm" else EA[mode] + " v = RD(ea);") + " " + READ[name]
    elif name in STORE:
        body = EA[mode] + f" WR(ea, {STORE[name]});"
    elif name in RMW:
        body = ("v = A; " + RMW[name] + " A = v;") if mode == "acc" else (EA[mode] + " v = RD(ea); " + RMW[name] + " WR(ea, v);")
    elif name in BRANCH:
        body = f"rel = (int8_t)F8(); if ({BRANCH[name]}) {{ t = (uint16_t)(pc + rel); if (t == ipc) {{ if (irq_take(ipc, &pc)) {{ CALLED(); continue; }} end = END_WAIT; goto out; }} pc = (uint16_t)t; }}"
    elif name == "bsr":
        body = "rel = (int8_t)F8(); t = (uint16_t)(pc - 1); PUSH(t >> 8); PUSH(t & 0xFF); pc = (uint16_t)(pc + rel); CALLED();"
    elif name == "jsr":
        body = "ea = F16(); t = (uint16_t)(pc - 1); PUSH(t >> 8); PUSH(t & 0xFF); pc = ea; CALLED();"
    elif name == "jmp":
        body = {"abs": "ea = F16(); if (ea == ipc) { if (irq_take(ipc, &pc)) { CALLED(); continue; } end = END_WAIT; goto out; } pc = ea;",
                "ind": "ea = F16(); pc = (uint16_t)(RD(ea) | (RD((uint16_t)(ea + 1)) << 8));"
                       " if (!table_target(pc) || in_code(ea) || in_code((uint16_t)(ea + 1))) { end = END_BAD; goto out; }",
                "iax": "src = F16(); ea = (uint16_t)(src + X); pc = (uint16_t)(RD(ea) | (RD((uint16_t)(ea + 1)) << 8));"
                       " if (!table_target(pc) || in_code(ea) || in_code((uint16_t)(ea + 1)) || !table_to(src, ea))"
                       " { end = END_BAD; goto out; }"}[mode]
    elif name[:3] in ("rmb", "smb"):
        bit = 1 << int(name[3])
        body = EA["zp"] + " v = RD(ea); " + (f"v &= (uint8_t)~{bit};" if name[:3] == "rmb" else f"v |= {bit};") + " WR(ea, v);"
    elif name[:3] in ("bbr", "bbs"):
        bit = 1 << int(name[3])
        test = f"!(v & {bit})" if name[:3] == "bbr" else f"(v & {bit})"
        body = (EA["zp"] + f" rel = (int8_t)F8(); v = RD(ea); if ({test}) {{ t = (uint16_t)(pc + rel);"
                " if (t == ipc) { if (irq_take(ipc, &pc)) { CALLED(); continue; } end = END_WAIT; goto out; } pc = (uint16_t)t; }")
    elif name in ("st0", "st1", "st2"):
        body = f"io_log(0x10000u + {name[2]}, F8());"
    elif name == "tam":
        body = "v = F8(); for (t = 0; t < 8; t++) if (v >> t & 1) mpr[t] = A;"
    elif name == "tma":
        body = "v = F8(); for (t = 0; t < 8; t++) if (v >> t & 1) A = mpr[t];"
    elif name == "tst":
        get = {"tzp": "ea = 0x2000 | F8();", "tzx": "ea = 0x2000 | ((F8() + X) & 0xFF);",
               "tab": "ea = F16();", "tax": "ea = (uint16_t)(F16() + X);"}[mode]
        body = "m = F8(); " + get + " v = RD(ea); P = (uint8_t)((P & ~(P_Z | P_N | P_V)) | (v & 0xC0) | ((v & m) ? 0 : P_Z));"
    elif name in BLOCK:
        body = ("src = F16(); dst = F16(); len = F16(); alt = 0; PUSH(Y); PUSH(A); PUSH(X);"
                " do { " + BLOCK[name] + " steps++; } while (--len); X = PULL(); A = PULL(); Y = PULL();")
    elif name in IMPLIED:
        body = IMPLIED[name]
    else:
        raise SystemExit(f"no model for {name} {mode}")
    return f"        case 0x{code:02X}: /* {name} {mode} */ {body} break;"


CORE = r"""
/* Generated by tools/rondo/equiv.py. */
#include <fcntl.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <zlib.h>
#include "machine.h"

typedef struct { uint8_t bank; int64_t base; uint16_t lo, hi; } Unit;
typedef struct { uint16_t run, len; uint8_t bank; uint32_t disc; const char *name; void (*abi)(void); uint16_t mem; uint8_t mpr[8]; uint16_t ends; uint16_t ninsn; uint8_t x_slot; } Routine;
#include "tables.inc"

enum { END_RET = 1, END_WAIT, END_CAP, END_BAD, END_CRASH, END_ABORT };
static const char *const END_NAME[] = { "?", "returned", "waits", "did not end", "left its code", "crashed", "aborted" };
enum { NRAM = 34, IOMAX = 4096, STEP_CAP = 400000, ACCESS_CAP = 3000000 };

Cpu cpu;
static uint8_t ram[NRAM][8192], code_ok[NRAM][8192], mpr[8];
static int32_t src_of[NRAM][8192], src0[NRAM][8192];  /* the disc place each RAM byte was loaded from; -1 once written */
static uint8_t *disc_starts, *disc_covered;        /* disc place: the first byte of a filed instruction; any byte of one */
static int8_t slot_of[256];
static const uint8_t *disc;
static size_t disc_len;
static uint8_t card[262144];
static uint8_t starts[256][1024];                  /* tools side: where each filed instruction begins */
static struct { uint32_t addr; uint8_t value; } io[IOMAX];
static uint32_t io_count, io_reads[8192], io_seed;
static long accesses;
static uint32_t spin_a[2] = {0xFFFFFFFFu, 0xFFFFFFFFu};
/* Frame runs (a frame's start from the replay): a wait for the next interrupt gets it, as the hardware gives it. */
static int irq_mode, irqs_taken, irq_status = -1;
/* ... and the joypad port ($1000) reads the buttons recorded for that frame (EQUIV_REC: rondoplay's recording), as
   Beetle PCE's port does with its multitap on: pad 1 the recording's, pads 2-5 nothing pressed, past them 0; $30 set. */
static uint16_t *rec_pads;
static long rec_n;
static int pad_mode, pad_sel, pad_clr, pad_index;
static uint16_t pad_buttons;

static void pad_reset(void)
{
    pad_sel = pad_clr = pad_index = 0;
}

static uint16_t pad_of_frame(long frame)
{
    /* libretro's button ids for the pad's bits I, II, Select, Run, Up, Right, Down, Left (Beetle's map) */
    static const int id[8] = { 8, 0, 2, 3, 4, 7, 5, 6 };
    uint16_t raw = frame >= 0 && frame < rec_n ? rec_pads[frame] : 0, out = 0;
    int i;

    for (i = 0; i < 8; i++)
        if (raw >> id[i] & 1)
            out |= (uint16_t)(1 << i);
    return out;
}

static uint8_t pad_read(void)
{
    uint8_t v = 0xF;

    if (pad_index == 0)
        v ^= (uint8_t)(pad_sel ? (pad_buttons >> 4) & 0xF : pad_buttons & 0xF);
    else if (pad_index > 4)
        v = 0;
    return (uint8_t)(v | 0x30);
}

static void pad_write(uint8_t value)
{
    int sel = value & 1, clr = (value >> 1) & 1;

    if (sel && !pad_clr && clr)
        pad_index = 0;
    else if (!pad_clr && !clr && !pad_sel && sel && pad_index < 255)
        pad_index++;
    pad_sel = sel;
    pad_clr = clr;
}
enum { IRQ_MAX = 16 };
static void irq_in_c(void);
static int spin_n;
static int in_c, tracing, side;
static uint8_t watch_s;                           /* the running run6280's stop_s: its own return is at $2101+it */
static uint8_t pushed[256], pushing;              /* each stack byte: last written by a push */
/* the mixed run (EQUIV_MIXED): a caller's assembly with this callee's C run wherever the callee's entry is reached */
static int mix_callee = -1, mix_active;
static char snap_file[1024];                       /* a snapshot named outright (a frame's start), in place of DIR/snap/I_K.s */
static unsigned snap_pc;                           /* where that snapshot stood: the run starts there */
static unsigned long mix_hits;
static int resident(uint16_t run);
static int callee_here(uint16_t pc);
static uint8_t *ends_rti;                          /* EQUIV_RTI: the routines whose code returns only by RTI (an interrupt's) */
static int invincible;                             /* a frame run's frame was played with rondoplay's key 9 on */
static int frame_written;                         /* that return has been written over (a JSR after a PLA PLA) */
static uint8_t cov[8192], rdmap[1024];            /* this run, the assembly's: instructions run (by pc), work RAM bytes read */
static uint32_t ends_at = 0x10000u;
static uint8_t ends_s;
enum { WMAX = 1 << 21 };
static struct { uint32_t place; uint8_t value; } wlog[2][WMAX];
static uint32_t wcount[2];

static void note_write(uint32_t place, uint8_t value)
{
    if (wcount[side] < WMAX) {
        wlog[side][wcount[side]].place = place;
        wlog[side][wcount[side]].value = value;
    }
    wcount[side]++;
}

static sigjmp_buf c_env;

static void io_log(uint32_t addr, uint8_t value)
{
    if (tracing)
        printf("    write %05X = %02X\n", addr, value);
    note_write(0xFF0000u | addr, value);
    if (io_count < IOMAX) {
        io[io_count].addr = addr;
        io[io_count].value = value;
    }
    io_count++;
}

static uint8_t mem_rd(uint16_t a)
{
    uint8_t b = mpr[a >> 13];
    int s = slot_of[b];

    if (s >= 0)
        return ram[s][a & 0x1FFF];
    if (b < 0x40)
        return card[((b & 0x1Fu) << 13) | (a & 0x1FFF)];
    return 0xFF;
}

static uint8_t bus_rd(uint16_t a)
{
    uint8_t v;

    if (in_c && ++accesses > ACCESS_CAP)
        siglongjmp(c_env, END_CAP);
    if (mpr[a >> 13] == 0xFF && irq_status >= 0 && (a & 0x1FFF) == 0) {
        v = (uint8_t)irq_status;                   /* the video status, as the interrupt given (irq_take) has it */
        irq_status = -1;
        if (tracing)
            printf("    read  hardware %04X -> %02X (the interrupt's)\n", a, v);
        return v;
    }
    if (mpr[a >> 13] == 0xFF && pad_mode && (a & 0x1C00) == 0x1000) {
        v = pad_read();
        if (tracing)
            printf("    read  joypad %04X -> %02X\n", a, v);
        return v;
    }
    if (mpr[a >> 13] == 0xFF) {
        spin_n = 0;
        spin_a[0] = spin_a[1] = 0xFFFFFFFFu;
        /* A hardware place reads the same value 64 times, then another: a side that reads a place once more
           than the other still sees what the other saw, and a loop that waits for a change gets one. */
        uint32_t h = ((io_reads[a & 0x1FFF]++ >> 6) * 2654435761u) ^ ((uint32_t)a * 40503u) ^ io_seed;

        h ^= h >> 15;
        h *= 2246822519u;

        v = (uint8_t)(h >> 13);
        if (tracing)
            printf("    read  hardware %04X -> %02X\n", a, v);
        return v;
    }
    v = mem_rd(a);
    if (!in_c && side == 0 && mpr[a >> 13] == 0xF8)
        rdmap[(a & 0x1FFF) >> 3] |= (uint8_t)(1 << (a & 7));
    /* The C writes a wait for the interrupt as a loop that reads one or two
       places and does nothing else; the assembly side ends at the same loop. */
    if (in_c) {
        if (a == spin_a[0] || a == spin_a[1]) {
            if (++spin_n > 4000) {
                if (!irq_mode)
                    siglongjmp(c_env, END_WAIT);
                spin_n = 0;
                irq_in_c();
            }
        } else {
            spin_a[1] = spin_a[0];
            spin_a[0] = a;
            spin_n = 0;
        }
    }
    if (tracing > 1)
        printf("    read  %02X:%04X -> %02X\n", mpr[a >> 13], a, v);
    return v;
}

static void bus_wr(uint16_t a, uint8_t value)
{
    uint8_t b = mpr[a >> 13];
    int s = slot_of[b];

    if (in_c && ++accesses > ACCESS_CAP)
        siglongjmp(c_env, END_CAP);
    spin_n = 0;
    spin_a[0] = spin_a[1] = 0xFFFFFFFFu;
    if (b == 0xFF) {
        if (pad_mode && (a & 0x1C00) == 0x1000)
            pad_write(value);
        io_log(a, value);
        return;
    }
    if (b == 0xF8 && (a == (0x2100 | (uint8_t)(watch_s + 1)) || a == (0x2100 | (uint8_t)(watch_s + 2))))
        frame_written = 1;
    if (b == 0xF8 && (a & 0xFF00) == 0x2100)
        pushed[a & 0xFF] = pushing;
    if (tracing)
        printf("    write %02X:%04X = %02X\n", b, a, value);
    if (s >= 0) {
        ram[s][a & 0x1FFF] = value;
        code_ok[s][a & 0x1FFF] = 1;
        {
            int32_t at = src_of[s][a & 0x1FFF];
            /* a filed instruction's first byte written over: if it is run, the run has broken its own code */
            src_of[s][a & 0x1FFF] = at == -2 || (at >= 0 && (disc_starts[at >> 3] >> (at & 7) & 1)) ? -2 : -1;   /* once overwritten, still */
        }
    }
    if (!(b == 0xF8 && (a & 0x1F00) == 0x0100))    /* the stack page is left out of the list of writes */
        note_write((uint32_t)b << 16 | a, value);
}

#define A cpu.a
#define X cpu.x
#define Y cpu.y
#define S cpu.s
#define P cpu.p
#define RD(a) bus_rd((uint16_t)(a))
#define WR(a, v) bus_wr((uint16_t)(a), (uint8_t)(v))
#define F8() mem_rd(pc++)
#define F16() (pc += 2, (uint16_t)(mem_rd((uint16_t)(pc - 2)) | (mem_rd((uint16_t)(pc - 1)) << 8)))
#define PTR(z) ((uint16_t)(RD(0x2000 | (z)) | (RD(0x2000 | (((z) + 1) & 0xFF)) << 8)))
#define NZ(v) (P = (uint8_t)((P & ~(P_N | P_Z)) | ((v) & 0x80) | ((uint8_t)(v) ? 0 : P_Z)))
#define SETC(c) (P = (uint8_t)((P & ~P_C) | ((c) ? P_C : 0)))
#define CMP(r, v) do { unsigned d_ = (unsigned)(r) - (v); SETC(d_ <= 0xFF); NZ((uint8_t)d_); } while (0)
#define PUSH(v) do { pushing = 1; WR(0x2100 | S, (v)); pushing = 0; S--; } while (0)
/* both bytes an RTS takes were pushed (PHA, a JSR, or the game's own stack in a snapshot), not stored over */
#define PUSHED() (pushed[(uint8_t)(S + 1)] && pushed[(uint8_t)(S + 2)])
#define PULL() (S++, RD(0x2100 | S))
#define CALLED() do { if (depth < 256) callf[depth++] = S; } while (0)
#define OWN() own_call(callf, &depth, S)
/* The next return leaves the run: it pops the run's own return address, untouched since it began (with the stack the
   game had, as a snapshot gives it, the bytes above are its callers' real returns), or a frame above it, or one of the
   frames a made-up state is given above its own ($FFEF). */
#define SENTINEL() (((uint8_t)S == stop_s && !frame_written) || (uint8_t)S > stop_s || \
                    (mem_rd((uint16_t)(0x2100 | (uint8_t)(S + 1))) == 0xEF && mem_rd((uint16_t)(0x2100 | (uint8_t)(S + 2))) == 0xFF))

static uint8_t op_adc(uint8_t a, uint8_t b)
{
    unsigned c = P & P_C, sum;

    if (P & P_D) {
        sum = (a & 0x0Fu) + (b & 0x0Fu) + c;
        if (sum >= 0x0A)
            sum += 0x06;
        sum += (a & 0xF0u) + (b & 0xF0u);
        if (sum >= 0xA0)
            sum += 0x60;
        SETC((sum & 0xFF00u) != 0);
        NZ((uint8_t)sum);
        return (uint8_t)sum;
    }
    sum = (unsigned)a + b + c;
    P = (uint8_t)((P & ~P_V) | ((((a ^ b) & 0x80) == 0 && ((a ^ sum) & 0x80) != 0) ? P_V : 0));
    SETC(sum > 0xFF);
    NZ((uint8_t)sum);
    return (uint8_t)sum;
}

static uint8_t op_sbc(uint8_t a, uint8_t b)
{
    unsigned borrow = (P & P_C) ? 0u : 1u, diff = (unsigned)a - b - borrow;

    if (P & P_D) {
        uint8_t lo = (uint8_t)((a & 0x0F) - (b & 0x0F) - borrow);
        uint8_t hi = (uint8_t)((a >> 4) - (b >> 4) - ((lo & 0x10) >> 4));

        if (lo & 0x10)
            lo -= 6;
        if (hi & 0x10)
            hi -= 6;
        SETC(diff <= 0xFF);
        a = (uint8_t)((lo & 0x0F) | (hi << 4));
        NZ(a);
        return a;
    }
    P = (uint8_t)((P & ~P_V) | ((((a ^ b) & (a ^ diff)) & 0x80) ? P_V : 0));
    SETC(diff <= 0xFF);
    NZ((uint8_t)diff);
    return (uint8_t)diff;
}

static int is_entry(uint16_t pc);
static int is_code_start(uint16_t pc);
static const char *snap_dir;
/* Where a jump table may send the run: a routine's entry; and, from a state the running game was in (a snapshot), any
   filed instruction (a table can name the RTS inside a routine), since the game's own index is one it gives. */
static int table_target(uint16_t pc)
{
    return is_entry(pc) || (snap_dir && is_code_start(pc));
}

/* Whether every word of a jump table from its base up to the one at ea is a routine's entry: a table is a run of
   entries, and an index past its end reads words that are not (the state is one the game never makes). */
static int table_to(uint16_t base, uint16_t ea)
{
    uint16_t a, n = (uint16_t)(ea - base);

    if (n > 0x200)
        return 1;
    for (a = ea; (uint16_t)(a - base) >= 2; ) {    /* back from the word read, in its own alignment (an odd index
                                                      reads a table that starts a byte past the base) */
        a = (uint16_t)(a - 2);
        if (!table_target((uint16_t)(mem_rd(a) | (mem_rd((uint16_t)(a + 1)) << 8))))
            return 0;
    }
    return 1;
}

/* Whether pc, under the MPRs now, is the first byte of a filed instruction (by its disc place where the bytes came from
   the disc, else by the bank), or code the run itself (or the game, in a snapshot) wrote into work RAM. */
static int is_code_start(uint16_t pc)
{
    uint8_t bank = mpr[pc >> 13];
    int slot = slot_of[bank];
    int32_t at = slot >= 0 ? src_of[slot][pc & 0x1FFF] : -1;

    if (slot >= 0 && !code_ok[slot][pc & 0x1FFF])
        return 0;
    if (at >= 0)
        return disc_starts[at >> 3] >> (at & 7) & 1;
    if (at == -1 && bank == 0xF8)
        return 1;
    return bank < 0x40 || (starts[bank][(pc & 0x1FFF) >> 3] >> (pc & 7) & 1);
}

/* Whether the byte at a is part of a filed instruction, loaded there from the disc: a jump table read that far has
   run past its table's end into code, with an index the game never gives. */
static int in_code(uint16_t a)
{
    int slot = slot_of[mpr[a >> 13]];
    int32_t at = slot >= 0 ? src_of[slot][a & 0x1FFF] : -1;

    return at >= 0 && (disc_covered[at >> 3] >> (at & 7) & 1);
}

/* Whether pc, in the bank mapped there, is a filed routine's entry, with that routine's bytes loaded there.  The game's jump tables hold only routine
   entries; an indirect jump anywhere else is a table read past its end with an index the game never gives,
   and the state is left out ("left its code") rather than run on through whatever bytes are there. */
static int is_entry(uint16_t pc)
{
    unsigned lo = 0, hi = NBYRUN;

    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;

        if (routines[by_run[mid]].run < pc)
            lo = mid + 1;
        else
            hi = mid;
    }
    for (; lo < NBYRUN && routines[by_run[lo]].run == pc; lo++) {
        const Routine *e = &routines[by_run[lo]];
        unsigned k, n = e->len < 4 ? e->len : 4;

        if (e->bank != mpr[pc >> 13])
            continue;
        for (k = 0; k < n && (size_t)e->disc + k < disc_len && mem_rd((uint16_t)(pc + k)) == disc[e->disc + k]; k++)
            ;
        if (k == n)                                /* that routine's own bytes are the ones mapped there */
            return 1;
    }
    return 0;
}

/* Runs the bytes at pc until an RTS or RTI that would pop at or above stop_s (S is left as it stood before that RTS). */
static int run6280_(uint16_t pc, uint8_t stop_s);
static int run6280(uint16_t pc, uint8_t stop_s);

/* Whether the return about to be taken at s is an open call's (and drops the calls below it, whose returns are gone). */
static int own_call(const uint8_t *callf, int *depth, uint8_t s)
{
    while (*depth > 0 && callf[*depth - 1] < s)
        (*depth)--;
    return *depth > 0 && callf[*depth - 1] == s;
}

/* In a frame run, the assembly waiting in a loop (a branch to itself) with interrupts on is given the next frame's
   interrupt as the hardware gives it: its return (the loop) and P pushed, I set, D and T clear, and the game's handler
   run (FrameInterrupt, 69:4177; the card's vector reaches it pushing nothing), whose read of the video status gives
   VBlank ($20). Its RTI goes back to the loop, which then sees what the handler stored. Returns 0 where not to. */
static int irq_take(uint16_t at, uint16_t *pc)
{
    if (!irq_mode || irqs_taken >= IRQ_MAX || (P & P_I) || mpr[2] != 0x69)
        return 0;
    irqs_taken++;
    PUSH(at >> 8);
    PUSH(at & 0xFF);
    PUSH(P & ~P_B);
    P = (uint8_t)((P | P_I) & ~(P_D | P_T));
    irq_status = 0x20;
    *pc = 0x4177;
    return 1;
}

/* The same for a wait written in C (wait_interrupt, or a loop reading one or two places): the handler runs in assembly
   from here, and the C goes on after its RTI. The C keeps no I flag (its cli does nothing), so that is not asked. */
static void irq_in_c(void)
{
    int e;

    if (!irq_mode || irqs_taken >= IRQ_MAX || mpr[2] != 0x69)
        siglongjmp(c_env, END_WAIT);
    irqs_taken++;
    in_c = 0;
    PUSH(0);
    PUSH(0);
    PUSH(P & ~P_B);
    P = (uint8_t)((P | P_I) & ~(P_D | P_T));
    irq_status = 0x20;
    e = run6280(0x4177, S);
    if (e != END_RET)
        siglongjmp(c_env, e);
    P = PULL();
    (void)PULL();
    (void)PULL();
    in_c = 1;
}

static int run6280(uint16_t pc, uint8_t stop_s)
{
    uint8_t outer_s = watch_s;
    int outer_written = frame_written, end;

    watch_s = stop_s;
    frame_written = 0;
    end = run6280_(pc, stop_s);
    watch_s = outer_s;
    frame_written = outer_written;
    return end;
}

static int run6280_(uint16_t pc, uint8_t stop_s)
{
    long steps = 0;
    /* The run's own calls still open, by where each one's return sits: callf[k] is S just after its JSR, BSR or
       interrupt pushed it. A return closes the call whose return it takes; calls whose returns the code dropped (PLA
       PLA, a reset S) are gone once a return takes something above them. An address the code pushed itself closes
       none. */
    uint8_t callf[256];
    int depth = 0, own;
    int end = END_CAP;

    while (steps++ < STEP_CAP) {
        uint16_t ipc = pc, ea = 0, src, dst, len;
        unsigned t = 0, alt;
        uint8_t v = 0, m, op, tf = P & P_T;
        int8_t rel;

        if (pc == ends_at && S == ends_s) {        /* @ends: the routine is over on reaching the exit it shares with others */
            end = END_RET;
            goto out;
        }
        if (invincible && pc == 0x41A1 && mpr[2] == 0x69)
            bus_wr(0x33B0, 0);                     /* as rondoplay does there: the player takes no damage */
        if (mix_active && pc == routines[mix_callee].run && callee_here(pc)) {
            int e;                                 /* the callee's C in place of its assembly, then its RTS */

            mix_hits++;
            mix_active = 0;
            in_c = 1;
            accesses = 0;
            alarm(5);
            e = sigsetjmp(c_env, 1);
            {
                uint8_t s_in = S;

                if (!e)
                    routines[mix_callee].abi();
                if (tracing)
                    printf("  C of %s at %04X: S %02X before, %02X after, depth %d\n", routines[mix_callee].name, pc, s_in, S,
                           depth);
            }
            in_c = 0;
            alarm(0);
            mix_active = 1;
            if (e) {
                end = e;
                goto out;
            }
            own = OWN();
            if (S >= stop_s && (!own || SENTINEL())) {
                end = END_RET;
                goto out;
            }
            if (own)
                depth--;
            if (ends_rti && ends_rti[mix_callee]) {    /* the interrupt's return, as its own code ends */
                P = PULL();
                t = PULL();
                t |= PULL() << 8;
                pc = (uint16_t)t;
                continue;
            }
            t = PULL();
            t |= PULL() << 8;
            pc = (uint16_t)(t + 1);
            continue;
        }
        {                                          /* only bytes read from the disc or written in this run are code */
            uint8_t bank = mpr[pc >> 13];
            int slot = slot_of[bank];

            if (slot >= 0 ? !code_ok[slot][pc & 0x1FFF] : bank >= 0x40) {
                end = END_BAD;
                goto out;
            }
            /* and only where a filed routine has an instruction: anywhere else is a run gone astray on a state
               the game never makes (or code the decompilation has not filed, which would show here too) */
            int32_t at = slot >= 0 ? src_of[slot][pc & 0x1FFF] : -1;

            if (at == -2) {
                end = END_BAD;
                goto out;
            }
            /* bytes a filed routine covers must be one of its instruction starts; others (code no routine files,
               or written in this run) at least where some filed routine of that bank has one */
            if (at >= 0 && (disc_covered[at >> 3] >> (at & 7) & 1) ? !(disc_starts[at >> 3] >> (at & 7) & 1)
                        : bank >= 0x40 && !(at == -1 && bank == 0xF8)      /* work RAM code the run wrote */
                          && !(starts[bank][(pc & 0x1FFF) >> 3] >> (pc & 7) & 1)) {
                end = END_BAD;
                goto out;
            }
        }
        if (tracing)
            printf("  %02X:%04X  A=%02X X=%02X Y=%02X S=%02X P=%02X  %02X %02X %02X\n", mpr[pc >> 13], pc, A, X, Y, S, P,
                   mem_rd(pc), mem_rd((uint16_t)(pc + 1)), mem_rd((uint16_t)(pc + 2)));
        if (!in_c && side == 0)
            cov[pc >> 3] |= (uint8_t)(1 << (pc & 7));
        op = F8();
        P &= (uint8_t)~P_T;
        switch (op) {
@CASES@
        default:
            end = END_BAD;
            goto out;
        }
        (void)ea; (void)t; (void)v; (void)tf;
    }
out:
    return end;
}

#undef A
#undef X
#undef Y
#undef S
#undef P

/* --- the machine as the C sees it (machine.h) --- */

uint8_t rd8(uint16_t addr) { return bus_rd(addr); }
void wr8(uint16_t addr, uint8_t value) { bus_wr(addr, value); }
uint8_t code8(uint16_t addr) { return mem_rd(addr); }
void st0(uint8_t value) { io_log(0x10000u, value); }
void st1(uint8_t value) { io_log(0x10001u, value); }
void st2(uint8_t value) { io_log(0x10002u, value); }
void cli(void) {}
void csl(void) {}
void csh(void) {}
void call_return_point(void) {}
void wait_interrupt(void) { if (irq_mode) irq_in_c(); else siglongjmp(c_env, END_WAIT); }

uint8_t tma(uint8_t bits)
{
    uint8_t value = 0;
    int i;

    for (i = 0; i < 8; i++)
        if (bits >> i & 1)
            value = mpr[i];
    return value;
}

void tam(uint8_t bits, uint8_t bank)
{
    int i;

    for (i = 0; i < 8; i++)
        if (bits >> i & 1)
            mpr[i] = bank;
}

void tai(uint16_t src, uint16_t dst, uint16_t len)
{
    unsigned alt = 0;

    push8(cpu.y);
    push8(cpu.a);
    push8(cpu.x);
    do {
        bus_wr(dst, bus_rd((uint16_t)(src + alt)));
        dst++;
        alt ^= 1;
    } while (--len);
    cpu.x = pull8();
    cpu.a = pull8();
    cpu.y = pull8();
}

static void original(uint16_t addr, uint8_t stop_s)
{
    int end = run6280(addr, stop_s);

    if (end != END_RET)
        siglongjmp(c_env, end);
}

void call_original(uint16_t addr) { original(addr, cpu.s); }
void call_original_at(uint16_t from, uint16_t addr) { (void)from; original(addr, cpu.s); }

void call_orig(uint16_t ret, uint16_t addr)
{
    jsr_push(ret);
    original(addr, cpu.s);
    cpu.s = (uint8_t)(cpu.s + 2);
}

void call_orig_framed(uint16_t ret, uint16_t addr)
{
    (void)ret;
    original(addr, cpu.s);
    cpu.s = (uint8_t)(cpu.s + 2);
}

/* The routine whose bytes are in memory at a run address under the current mapping: its index, or -1.  The first
 * 24 bytes decide (code that rewrites its own bytes further on still matches); among those that match, one whose
 * every byte matches is preferred, as the stage overlays' copies of a routine can differ only past the 24th byte
 * (DropItemWhenHit's own tables are named at its 29th). */
/* The mixed run's callee is what is mapped at pc: its bank there, and its own disc bytes (loaded there, or the same
   bytes whole: an identical copy from another overlay is the same code). */
static int callee_here(uint16_t pc)
{
    const Routine *r = &routines[mix_callee];
    int s = slot_of[mpr[pc >> 13]];
    unsigned i;

    if (mpr[pc >> 13] != r->bank)
        return 0;
    if (s >= 0 && src_of[s][pc & 0x1FFF] == (int32_t)r->disc)
        return 1;
    for (i = 0; i < r->len; i++)
        if (mem_rd((uint16_t)(pc + i)) != disc[r->disc + i])
            return 0;
    return r->len > 0;
}

static int resident(uint16_t run)
{
    int lo = 0, hi = NBYRUN, best = -1, best_whole = 0;

    while (lo < hi) {
        int mid = (lo + hi) / 2;

        if (routines[by_run[mid]].run < run)
            lo = mid + 1;
        else
            hi = mid;
    }
    for (; lo < NBYRUN && routines[by_run[lo]].run == run; lo++) {
        const Routine *r = &routines[by_run[lo]];
        unsigned n = r->len < 24 ? r->len : 24, i;

        if (!n || mpr[run >> 13] != r->bank)
            continue;
        {                                          /* the copy whose own disc bytes were loaded here: that one */
            int s = slot_of[mpr[run >> 13]];

            if (s >= 0 && r->abi && src_of[s][run & 0x1FFF] == (int32_t)r->disc)
                return by_run[lo];
        }
        for (i = 0; i < n; i++)
            if (mem_rd((uint16_t)(run + i)) != disc[r->disc + i])
                break;
        if (i == n && r->abi) {
            int whole = 1;

            for (; i < r->len; i++)
                if (mem_rd((uint16_t)(run + i)) != disc[r->disc + i]) {
                    whole = 0;
                    break;
                }
            if (best < 0 || whole > best_whole || (whole == best_whole && r->len > routines[best].len)) {
                best = by_run[lo];
                best_whole = whole;
            }
        }
    }
    return best;
}

uint32_t resident_at(uint16_t run)
{
    int i = resident(run);

    return i < 0 ? 0 : routines[i].disc;
}

int enters(uint16_t addr, uint16_t from, int jmp)
{
    int to = resident(addr);

    if (to < 0)
        return 0;
    if (jmp)
        return 1;
    return !(from >= routines[to].run && from < routines[to].run + routines[to].len);
}

static uint16_t jump_target;
static void jump_original(void) { original(jump_target, cpu.s); }

void (*routine_at(uint16_t run))(void)
{
    int i = resident(run);

    if (i >= 0)
        return routines[i].abi;
    jump_target = run;
    return jump_original;
}

/* --- one routine, one starting state, both sides --- */

static uint32_t rng_state;
static uint32_t rng(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void lay_out(const Routine *r, int state)
{
    static const uint8_t MASK[] = { 0x00, 0x01, 0x03, 0x07, 0x0F, 0x1F, 0x3F, 0x7F, 0xFF, 0xFF, 0xFF, 0xFF };
    uint8_t mask = MASK[state % (int)sizeof MASK];
    uint8_t *work = ram[slot_of[0xF8]];
    unsigned i;

    memset(ram, 0, sizeof ram);
    memset(code_ok, 0, sizeof code_ok);
    memset(src_of, 0xFF, sizeof src_of);
    rng_state = 0x9E3779B9u * (uint32_t)(state + 1) ^ r->disc;
    for (i = 0; i < 8192; i++)
        work[i] = (uint8_t)(rng() >> 8) & mask;
    for (i = 0; i < memories[r->mem].count; i++) {
        const Unit *u = &units[plans[memories[r->mem].first + i]];
        int s = slot_of[u->bank];
        unsigned a;

        if (s < 0)
            continue;
        for (a = u->lo; a < u->hi; a++) {
            int64_t at = u->base + a;

            if (at >= 0 && (size_t)at < disc_len) {
                ram[s][a] = disc[at];
                code_ok[s][a] = 1;
                src_of[s][a] = (int32_t)at;
            }
        }
    }
    memcpy(mpr, r->mpr, sizeof mpr);
    work[0xDB] = 0x68;                             /* zRamBaseBank: the boot program stores the card's first RAM bank and nothing changes it */
    for (i = 0xE0; i < 0x100; i += 2) {
        work[0x100 + i] = 0xEF;                    /* frames above the routine's own: a return to $FFF0 */
        work[0x100 + i + 1] = 0xFF;
    }
    cpu.a = (uint8_t)(rng() >> 8) & mask;
    cpu.x = (uint8_t)(rng() >> 8) & mask & 0x7F;
    if (r->x_slot && cpu.x >= 0x58)
        cpu.x = (uint8_t)(cpu.x - 0x58);
    cpu.y = (uint8_t)(rng() >> 8) & mask;
    cpu.p = (uint8_t)((rng() >> 8) & mask & P_C);
    cpu.s = 0xDF;
    io_count = 0;
    memset(io_reads, 0, sizeof io_reads);
    io_seed = rng_state;
}

static void on_signal(int sig)
{
    siglongjmp(c_env, sig == SIGABRT ? END_ABORT : sig == SIGALRM ? END_CAP : END_CRASH);
}

typedef struct { uint8_t ram[NRAM][8192], mpr[8]; Cpu cpu; uint32_t io_count; int end; } Result;
static unsigned regs_differ;                       /* the last state's: A 1, X 2, Y 4, C 8, Z 16, N 32, V 64 */
static Result res[2];
static struct { uint32_t addr; uint8_t value; } io_a[IOMAX];

static void keep(Result *out, int end)
{
    memcpy(out->ram, ram, sizeof ram);
    memcpy(out->mpr, mpr, sizeof mpr);
    out->cpu = cpu;
    out->io_count = io_count;
    out->end = end;
}

/* Runs both sides on one state. Returns 0 inconclusive, 1 equal, 2 equal but for registers, 3 different; why in text. */
static int try_state_(const Routine *r, int state, int reg, int value, char *text, size_t size);

/* A state the running game was in as this routine began (rondoplay's replay, EQUIV_SNAPSHOTS=DIR): DIR/snap/I_K.s:
   A X Y S P speed, PC (2), MPR0-7, the frame (4), 4 spare, a count of banks, then each bank's number and the 64-bit hash
   its 8 KB are stored under in DIR/banks/HASH.z (zlib). Every RAM bank is given: laid over the planned memory with the
   MPRs and the registers, the machine is as the game had it. */
static int snapshot_count(int i)
{
    char path[1024];
    int k;

    for (k = 0; k < 1000; k++) {
        snprintf(path, sizeof path, "%s/snap/%d_%d.s", snap_dir, i, k);
        if (access(path, R_OK))
            break;
    }
    return k;
}

static int load_bank(uint64_t h, uint8_t *out)
{
    char path[1024];
    static uint8_t packed[8192 + 1024];
    uLongf len = 8192;
    size_t got;
    FILE *f;

    snprintf(path, sizeof path, "%s/banks/%016llx.z", snap_dir, (unsigned long long)h);
    f = fopen(path, "rb");
    if (!f)
        return 0;
    got = fread(packed, 1, sizeof packed, f);
    fclose(f);
    return uncompress(out, &len, packed, got) == Z_OK && len == 8192;
}

static void apply_snapshot(const Routine *r, int k)
{
    char path[1024];
    uint8_t raw[25 + 64 * 9], bank[8192];
    size_t len;
    FILE *f;
    unsigned nb, b, off;

    if (snap_file[0])
        snprintf(path, sizeof path, "%s", snap_file);
    else
        snprintf(path, sizeof path, "%s/snap/%d_%d.s", snap_dir, (int)(r - routines), k);
    f = fopen(path, "rb");
    if (!f)
        return;
    len = fread(raw, 1, sizeof raw, f);
    fclose(f);
    if (len < 25)
        return;
    cpu.a = raw[0];
    cpu.x = raw[1];
    cpu.y = raw[2];
    cpu.s = raw[3];
    cpu.p = raw[4];
    if (snap_file[0]) {
        snap_pc = raw[6] | raw[7] << 8;
        pad_mode = rec_pads != NULL;
        {
            long fr = (long)(raw[16] | raw[17] << 8 | raw[18] << 16 | (uint32_t)raw[19] << 24);

            pad_buttons = pad_of_frame(fr);
            invincible = rec_pads && fr >= 0 && fr < rec_n && (rec_pads[fr] & 0x8000);
        }
    }
    memcpy(mpr, raw + 8, 8);
    nb = raw[24];
    for (b = 0, off = 25; b < nb && off + 9 <= len; b++, off += 9) {
        int s = slot_of[raw[off]];
        uint64_t h = 0;
        unsigned a, i;

        for (i = 0; i < 8; i++)
            h |= (uint64_t)raw[off + 1 + i] << (8 * i);
        if (s < 0 || !load_bank(h, bank))
            continue;
        if (memcmp(bank, ram[s], 8192) != 0)          /* not the planned copy: which disc bytes these are is not known */
            for (a = 0; a < 8192; a++)
                src_of[s][a] = -1;
        for (a = 0; a < 8192; a++) {
            if (bank[a] != ram[s][a] || !code_ok[s][a]) {
                ram[s][a] = bank[a];
                code_ok[s][a] = 1;
            }
        }
    }
}

/* Mutations laid over a state (fuzzing): a work RAM offset 0-$1FFF, or $FFFA-$FFFD for A, X, Y, P. */
typedef struct { uint16_t at; uint8_t value; } Mut;
enum { MUTS = 24 };
static Mut muts[MUTS];
static int nmuts;

static int try_state(const Routine *r, int state, int reg, int value, char *text, size_t size)
{
    int got = try_state_(r, state, reg, value, text, size);

    if (got == 3) {                                /* a hint for the reader: the first write, stack apart, that is not the same */
        uint32_t n = wcount[0] < wcount[1] ? wcount[0] : wcount[1], i;
        size_t used = strlen(text);

        if (n > WMAX)
            n = WMAX;
        for (i = 0; i < n; i++)
            if (wlog[0][i].place != wlog[1][i].place || wlog[0][i].value != wlog[1][i].value)
                break;
        if (i < n)
            snprintf(text + used, size - used, "; first write that differs is number %u: assembly %06X=%02X, C %06X=%02X", i,
                     wlog[0][i].place, wlog[0][i].value, wlog[1][i].place, wlog[1][i].value);
        else if (wcount[0] != wcount[1])
            snprintf(text + used, size - used, "; the first %u writes are the same, then assembly makes %u more and C %u more", n,
                     wcount[0] - n, wcount[1] - n);
    }
    return got;
}

static int try_state_(const Routine *r, int state, int reg, int value, char *text, size_t size)
{
    static uint8_t ram0[NRAM][8192], ok0[NRAM][8192];
    uint8_t mpr0[8], top;
    Cpu cpu0;
    uint32_t io_seed0;
    int end, s, a;
    const int bank_of_slot[NRAM] = { 0xF7, 0xF8, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x73, 0x74,
                                     0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80, 0x81, 0x82, 0x83,
                                     0x84, 0x85, 0x86, 0x87 };

    lay_out(r, state);
    {
        int m;

        for (m = 0; m < nmuts; m++) {
            if (muts[m].at < 0x2000)
                ram[slot_of[0xF8]][muts[m].at] = muts[m].value;
            else if (muts[m].at == 0xFFFA)
                cpu.a = muts[m].value;
            else if (muts[m].at == 0xFFFB)
                cpu.x = r->x_slot ? (uint8_t)(muts[m].value % 0x58) : muts[m].value;
            else if (muts[m].at == 0xFFFC)
                cpu.y = muts[m].value;
            else if (muts[m].at == 0xFFFD)                     /* only the flags a caller leaves: never D, T or I */
                cpu.p = (uint8_t)(muts[m].value & (P_C | P_Z | P_N | P_V));
        }
    }
    memset(pushed, 0, sizeof pushed);
    snap_pc = 0;
    pad_mode = 0;
    invincible = 0;
    pad_reset();
    if (snap_dir) {
        apply_snapshot(r, state);
        memset(pushed, 1, sizeof pushed);              /* the game's own stack */
    }
    irq_mode = snap_pc != 0;
    irqs_taken = 0;
    irq_status = -1;
    memset(cov, 0, sizeof cov);
    memset(rdmap, 0, sizeof rdmap);
    if (reg == 0)
        cpu.a = (uint8_t)value;
    else if (reg == 1)
        cpu.x = (uint8_t)value;
    else if (reg == 2)
        cpu.y = (uint8_t)value;
    wcount[0] = wcount[1] = 0;
    side = 0;
    memcpy(ram0, ram, sizeof ram);
    memcpy(ok0, code_ok, sizeof ok0);
    memcpy(src0, src_of, sizeof src0);
    memcpy(mpr0, mpr, sizeof mpr);
    cpu0 = cpu;
    io_seed0 = io_seed;

    if (tracing)
        printf("ASSEMBLY %s at %02X:%04X, state %d\n", r->name, r->bank, r->run, state);
    in_c = 0;
    ends_at = r->ends ? r->ends : 0x10000u;
    ends_s = cpu.s;
    end = run6280(snap_pc ? snap_pc : r->run, cpu.s);
    ends_at = 0x10000u;
    keep(&res[0], end);
    memcpy(io_a, io, sizeof io);

    memcpy(ram, ram0, sizeof ram);
    memcpy(code_ok, ok0, sizeof ok0);
    memcpy(src_of, src0, sizeof src0);
    memcpy(mpr, mpr0, sizeof mpr);
    cpu = cpu0;
    io_count = 0;
    memset(io_reads, 0, sizeof io_reads);
    io_seed = io_seed0;
    pad_reset();
    irqs_taken = 0;
    irq_status = -1;
    accesses = 0;
    spin_n = 0;
    spin_a[0] = spin_a[1] = 0xFFFFFFFFu;
    if (tracing)
        printf("C %s, state %d\n", r->name, state);
    side = 1;
    alarm(5);
    if (mix_callee >= 0) {                         /* the mixed run: the caller's assembly, the callee's C */
        alarm(0);
        in_c = 0;
        ends_at = r->ends ? r->ends : 0x10000u;
        ends_s = cpu.s;
        mix_hits = 0;
        mix_active = 1;
        end = run6280(snap_pc ? snap_pc : r->run, cpu.s);
        mix_active = 0;
        ends_at = 0x10000u;
    } else {
        end = sigsetjmp(c_env, 1);
        if (!end) {
            in_c = 1;
            r->abi();
            end = END_RET;
        }
    }
    in_c = 0;
    alarm(0);
    keep(&res[1], end);

    if (res[0].end == END_BAD || res[0].end == END_CAP) {
        snprintf(text, size, "assembly %s", END_NAME[res[0].end]);
        return 0;
    }
    if (res[0].end != res[1].end) {
        snprintf(text, size, "state %d: assembly %s, C %s", state, END_NAME[res[0].end], END_NAME[res[1].end]);
        return 3;
    }
    if (res[0].io_count != res[1].io_count) {
        snprintf(text, size, "state %d: %u hardware writes in assembly, %u in C", state, res[0].io_count, res[1].io_count);
        return 3;
    }
    for (a = 0; a < (int)res[0].io_count && a < IOMAX; a++)
        if (io_a[a].addr != io[a].addr || io_a[a].value != io[a].value) {
            snprintf(text, size, "state %d: hardware write %d: assembly %05X=%02X, C %05X=%02X", state, a, io_a[a].addr,
                     io_a[a].value, io[a].addr, io[a].value);
            return 3;
        }
    if (memcmp(res[0].mpr, res[1].mpr, 8)) {
        snprintf(text, size, "state %d: bank registers differ", state);
        return 3;
    }
    if (res[0].cpu.s != res[1].cpu.s) {
        snprintf(text, size, "state %d: stack pointer %02X in assembly, %02X in C", state, res[0].cpu.s, res[1].cpu.s);
        return 3;
    }
    top = res[0].cpu.s;
    for (s = 0; s < NRAM; s++) {
        if (!memcmp(res[0].ram[s], res[1].ram[s], 8192))
            continue;
        for (a = 0; a < 8192; a++) {
            if (res[0].ram[s][a] == res[1].ram[s][a])
                continue;
            if (s == slot_of[0xF8] && a >= 0x100 && a <= 0x100 + top)
                continue;                          /* stack bytes below the pointer: nothing reads them */
            snprintf(text, size, "state %d: %02X:%04X is %02X after assembly, %02X after C (was %02X)", state, bank_of_slot[s],
                     a, res[0].ram[s][a], res[1].ram[s][a], ram0[s][a]);
            return 3;
        }
    }
    regs_differ = (res[0].cpu.a != res[1].cpu.a ? 1 : 0) | (res[0].cpu.x != res[1].cpu.x ? 2 : 0) |
                  (res[0].cpu.y != res[1].cpu.y ? 4 : 0) | ((res[0].cpu.p ^ res[1].cpu.p) & P_C ? 8 : 0) |
                  ((res[0].cpu.p ^ res[1].cpu.p) & P_Z ? 16 : 0) | ((res[0].cpu.p ^ res[1].cpu.p) & P_N ? 32 : 0) |
                  ((res[0].cpu.p ^ res[1].cpu.p) & P_V ? 64 : 0);
    if (regs_differ) {
        snprintf(text, size, "state %d: A X Y P %02X %02X %02X %02X after assembly, %02X %02X %02X %02X after C", state,
                 res[0].cpu.a, res[0].cpu.x, res[0].cpu.y, res[0].cpu.p, res[1].cpu.a, res[1].cpu.x, res[1].cpu.y, res[1].cpu.p);
        return 2;
    }
    return 1;
}

int main(int argc, char **argv)
{
    int first = atoi(argv[1]), last = atoi(argv[2]), states = atoi(argv[3]), i, fd;
    int fuzz = getenv("EQUIV_FUZZ") ? atoi(getenv("EQUIV_FUZZ")) : 0;   /* mutated states per routine after the plain ones */
    const int asked_states = states;
    snap_dir = getenv("EQUIV_SNAPSHOTS");
    if (getenv("EQUIV_RTI")) {                     /* routine indexes, one a line */
        FILE *rf = fopen(getenv("EQUIV_RTI"), "r");
        int k;

        ends_rti = calloc(sizeof routines / sizeof *routines + 1, 1);
        while (rf && fscanf(rf, "%d", &k) == 1)
            if (k >= 0 && (size_t)k < sizeof routines / sizeof *routines)
                ends_rti[k] = 1;
        if (rf)
            fclose(rf);
    }
    if (getenv("EQUIV_REC")) {                     /* rondoplay's recording: "RONDOREC1\n", u32 backup length and bytes, u16 a frame */
        FILE *rf = fopen(getenv("EQUIV_REC"), "rb");
        uint8_t head[14];

        if (rf && fread(head, 1, 14, rf) == 14 && !memcmp(head, "RONDOREC1\n", 10)) {
            long skip = head[10] | head[11] << 8 | head[12] << 16 | (long)head[13] << 24, end;

            fseek(rf, 0, SEEK_END);
            end = ftell(rf);
            rec_n = (end - 14 - skip) / 2;
            rec_pads = calloc((size_t)rec_n + 1, sizeof *rec_pads);
            fseek(rf, 14 + skip, SEEK_SET);
            for (long f = 0; f < rec_n; f++) {
                uint8_t b2[2];

                if (fread(b2, 1, 2, rf) != 2)
                    break;
                rec_pads[f] = (uint16_t)(b2[0] | b2[1] << 8);
            }
        }
        if (rf)
            fclose(rf);
    }
    const int signals[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT, SIGALRM, SIGTRAP };
    struct stat st;
    FILE *f;

    tracing = argc > 6 ? atoi(argv[6]) : 0;
    if (getenv("EQUIV_MUTS")) {                   /* a fuzzed state's mutations, for --trace */
        const char *p = getenv("EQUIV_MUTS");
        unsigned at, v;
        int used;

        while (nmuts < MUTS && sscanf(p, "%x=%x%n", &at, &v, &used) == 2) {
            muts[nmuts].at = (uint16_t)at;
            muts[nmuts++].value = (uint8_t)v;
            p += used;
        }
    }
    memset(slot_of, -1, sizeof slot_of);
    slot_of[0xF7] = 0;
    slot_of[0xF8] = slot_of[0xF9] = slot_of[0xFA] = slot_of[0xFB] = 1;
    for (i = 0x68; i <= 0x87; i++)
        slot_of[i] = (int8_t)(2 + i - 0x68);
    fd = open(argv[4], O_RDONLY);
    if (fd < 0 || fstat(fd, &st))
        return 2;
    disc_len = (size_t)st.st_size;
    disc = mmap(NULL, disc_len, PROT_READ, MAP_PRIVATE, fd, 0);
    f = getenv("EQUIV_STARTS") ? fopen(getenv("EQUIV_STARTS"), "rb") : NULL;
    if (!f || fread(starts, 1, sizeof starts, f) != sizeof starts)
        return 2;
    disc_starts = calloc(disc_len / 8 + 1, 1);
    disc_covered = calloc(disc_len / 8 + 1, 1);
    if (!disc_starts || fread(disc_starts, 1, disc_len / 8 + 1, f) != disc_len / 8 + 1 ||
        !disc_covered || fread(disc_covered, 1, disc_len / 8 + 1, f) != disc_len / 8 + 1)
        return 2;
    fclose(f);
    f = fopen(argv[5], "rb");
    if (f) {
        if (fread(card, 1, sizeof card, f) == 0)
            memset(card, 0xFF, sizeof card);
        fclose(f);
    }
    {                                              /* its own stack for the handler, so C that recurses without end is caught too */
        static char handler_stack[1 << 16];
        stack_t alt = { handler_stack, sizeof handler_stack, 0 };
        struct sigaction act;

        sigaltstack(&alt, NULL);
        memset(&act, 0, sizeof act);
        act.sa_handler = on_signal;
        act.sa_flags = SA_ONSTACK | SA_NODEFER;
        for (i = 0; i < (int)(sizeof signals / sizeof *signals); i++)
            sigaction(signals[i], &act, NULL);
    }

    if (getenv("EQUIV_MIXED")) {                  /* lines "caller callee [frame...]" (indexes), lines first to last; with
                                                      frames, the states are EQUIV_SNAPSHOTS/frames/F.s, the machine as frame F began */
        FILE *pf = fopen(getenv("EQUIV_MIXED"), "r");
        int caller, callee, n = 0;
        char text[512], line[8192];

        while (pf && fgets(line, sizeof line, pf)) {
            const Routine *r;
            int k, same = 0, regs = 0, differ = 0, reached = 0, inconclusive = 0, st = states, used, nf = 0;
            unsigned m = 0;
            char why[512] = "", *at;
            long frames[64];

            if (sscanf(line, "%d %d%n", &caller, &callee, &used) < 2)
                continue;
            for (at = line + used; nf < 64 && sscanf(at, "%ld%n", &frames[nf], &used) == 1; at += used)
                nf++;
            r = &routines[caller];
            if (n++ < first || n - 1 >= last)
                continue;
            if (nf)
                st = nf;
            else if (snap_dir)
                st = snapshot_count(caller);
            mix_callee = callee;
            for (k = 0; k < st; k++) {
                int got;

                if (nf)
                    snprintf(snap_file, sizeof snap_file, "%s/frames/%ld.s", snap_dir, frames[k]);
                got = try_state(r, k, -1, 0, text, sizeof text);
                snap_file[0] = 0;

                if (got == 0) {                    /* no run to compare */
                    inconclusive++;
                    if (!why[0])
                        snprintf(why, sizeof why, "%s", text);
                    continue;
                }
                if (!mix_hits)
                    continue;                      /* the callee not reached on this state */
                reached++;
                if (got == 1)
                    same++;
                else if (got == 2) {
                    regs++;
                    m |= regs_differ;
                    if (!why[0])
                        snprintf(why, sizeof why, "%s", text);
                } else {
                    if (!differ++)
                        snprintf(why, sizeof why, "%s", text);
                }
            }
            mix_callee = -1;
            printf("%d\t%s\t%d\t%d\t%u\t%s\n", n - 1,
                   !reached ? (inconclusive ? "INCONCLUSIVE" : "UNREACHED") : differ ? "DIFFERENT" : regs ? "PASSED_ON" : "SAME", reached, differ, m, why);
            fflush(stdout);
        }
        if (pf)
            fclose(pf);
        return 0;
    }
    for (i = first; i < last; i++) {
        const Routine *r = &routines[i];
        int equal = 0, regs = 0, differ = 0, none = 0, k, first_state = tracing ? states : 0, covered = -1;
        char text[512] = "", why[1024] = "", regs_text[512] = "", none_text[512] = "";
        unsigned regs_mask = 0;

        if (!r->abi) {
            printf("%d\tNO_C\t0\t0\t\n", i);
            fflush(stdout);
            continue;
        }
        printf("%d\tSTART\n", i);
        fflush(stdout);
        if (snap_dir) {
            int n = snapshot_count(i);

            if (n == 0) {
                printf("%d\tUNTESTED\t0\t0\tnot entered in the recording\n", i);
                fflush(stdout);
                continue;
            }
            states = tracing ? asked_states : n;     /* --trace: the snapshot asked for */
        }
        for (k = first_state; k < states + (tracing ? 1 : 0); k++) {
            int got = try_state(r, k, -1, 0, text, sizeof text);

            if (got == 1)
                equal++;
            else if (got == 2) {
                regs_mask |= regs_differ;
                if (!regs++)
                    strcpy(regs_text, text);
            } else if (got == 3) {
                if (!differ++)
                    strcpy(why, text);
            } else if (!none++)
                strcpy(none_text, text);
            if (tracing)
                printf("verdict for this state: %s %s\n", got == 1 ? "equal" : got == 2 ? "registers" : got == 3 ? "different" : "inconclusive", text);
        }
        if (fuzz > 0 && !tracing) {
            /* Coverage-guided: mutate the work RAM bytes the assembly read and the registers, keep a state that runs
               an instruction no kept state ran, and compare the sides on every one. */
            enum { CORPUS = 256 };
            static Mut corpus[CORPUS][MUTS];
            static int corpus_n[CORPUS], corpus_state[CORPUS];
            static uint8_t all[8192], allrd[1024];
            static const uint8_t PICK[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 0x0A, 0x0C, 0x10, 0x20, 0x40, 0x7F, 0x80, 0x81, 0xFE, 0xFF };
            int nc = 0, it, b;
            uint32_t seed = 0x2545F491u ^ (uint32_t)i;

            memset(all, 0, sizeof all);
            memset(allrd, 0, sizeof allrd);
            for (k = 0; k < states && nc < CORPUS; k++) {     /* the plain states start the corpus */
                nmuts = 0;
                (void)try_state(r, k, -1, 0, text, sizeof text);
                for (b = 0; b < 8192; b++)
                    all[b] |= cov[b];
                for (b = 0; b < 1024; b++)
                    allrd[b] |= rdmap[b];
                corpus_n[nc] = 0;
                corpus_state[nc++] = k;
            }
            for (it = 0; it < fuzz; it++) {
                int c, add, got, fresh = 0;

                seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
                c = (int)(seed % (uint32_t)nc);
                nmuts = corpus_n[c];
                memcpy(muts, corpus[c], sizeof muts);
                for (add = 1 + (int)((seed >> 8) % 3); add > 0 && nmuts < MUTS; add--) {
                    uint16_t at;
                    int tries;

                    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
                    if ((seed & 7) == 0)
                        at = (uint16_t)(0xFFFA + ((seed >> 3) & 3));
                    else {
                        at = 0;
                        for (tries = 0; tries < 64; tries++) {  /* a work RAM byte the assembly has read */
                            uint16_t t = (uint16_t)((seed >> 5) + (uint32_t)tries * 2654435761u) & 0x1FFF;

                            if ((allrd[t >> 3] >> (t & 7) & 1) && t != 0xDB) {   /* not zRamBaseBank: set at boot, never changed */
                                at = t;
                                break;
                            }
                        }
                        if (tries == 64)
                            continue;
                    }
                    muts[nmuts].at = at;
                    muts[nmuts++].value = (seed >> 16) & 1 ? PICK[(seed >> 20) % sizeof PICK] : (uint8_t)(seed >> 24);
                }
                got = try_state(r, corpus_state[c], -1, 0, text, sizeof text);
                for (b = 0; b < 8192; b++)
                    if (cov[b] & ~all[b]) {
                        fresh = 1;
                        all[b] |= cov[b];
                    }
                for (b = 0; b < 1024; b++)
                    allrd[b] |= rdmap[b];
                if (fresh && nc < CORPUS) {
                    corpus_n[nc] = nmuts;
                    memcpy(corpus[nc], muts, sizeof muts);
                    corpus_state[nc++] = corpus_state[c];
                }
                if (got == 1)
                    equal++;
                else if (got == 2) {
                    regs_mask |= regs_differ;
                    if (!regs++)
                        strcpy(regs_text, text);
                } else if (got == 3) {
                    if (!differ++) {                   /* with the mutations, to replay it: EQUIV_MUTS="at=v ..." --trace */
                        int m, n = snprintf(why, sizeof why, "fuzzed %s; EQUIV_MUTS=\"", text);

                        for (m = 0; m < nmuts && n < (int)sizeof why - 12; m++)
                            n += snprintf(why + n, sizeof why - (size_t)n, "%s%X=%X", m ? " " : "", muts[m].at, muts[m].value);
                        snprintf(why + n, sizeof why - (size_t)n, "\" state %d", corpus_state[c]);
                    }
                }
            }
            nmuts = 0;
            {                                          /* the routine's own instructions any state ran */
                unsigned run_n = 0, pc;

                for (pc = r->run; pc < (unsigned)r->run + r->len && pc < 0x10000; pc++)
                    run_n += all[pc >> 3] >> (pc & 7) & 1;
                covered = run_n;
            }
        }
        if (differ && !tracing) {
            /* The C may take as given a register value its callers always pass (a script command entered with Y 3).
               Look for one value of one register with which every state agrees. */
            static const char REG[] = "AXY";
            int reg, value, found = 0;

            for (reg = 2; reg >= 0 && !found; reg--)
                for (value = 0; value < 32 && !found; value++) {
                    int sure = 0;

                    for (k = 0; k < states; k++) {
                        int got = try_state(r, k, reg, value, text, sizeof text);

                        if (got == 3)
                            break;
                        sure += got != 0;
                    }
                    if (k == states && sure >= states / 2) {
                        printf("%d\tGIVEN\t%d\t%d\tthe same on %d states when %c is %02X on entry; with other values, %s\n", i,
                               equal + regs + differ, differ, sure, REG[reg], value, why);
                        found = 1;
                    }
                }
            if (found) {
                fflush(stdout);
                continue;
            }
        }
        if (regs && !differ) {                     /* every register and flag that differed on some state, first */
            char head[64];
            int n = snprintf(head, sizeof head, "differ:");
            static const char *const NAME[] = { "A", "X", "Y", "C", "Z", "N", "V" };

            for (k = 0; k < 7; k++)
                if (regs_mask >> k & 1)
                    n += snprintf(head + n, sizeof head - (size_t)n, " %s", NAME[k]);
            snprintf(text, sizeof text, "%s; %s", head, regs_text);
            strcpy(regs_text, text);
        }
        printf("%d\t%s\t%d\t%d\t%s", i, differ ? "DIFFERENT" : regs ? "REGISTERS" : equal ? "EQUIVALENT" : "UNTESTED",
               equal + regs + differ, differ, differ ? why : regs ? regs_text : equal ? "" : none_text);
        if (covered >= 0)                          /* fuzzed: how much of its own code the assembly ran */
            printf(" {ran %d of %u instructions}", covered, r->ninsn);
        printf("\n");
        fflush(stdout);
    }
    return 0;
}
"""


# ---------------------------------------------------------------------------------------------------------------
# The routines, the memory each is given, and the build.

def load_routines():
    buf = open(asmfile.IMAGE, "rb").read()
    routines = asmfile.all_routines()
    for i, r in enumerate(routines):
        m = RUN.search("\n".join(r["header"]))
        r["bank"] = int(m.group(1), 16)
        nxt = routines[i + 1]["disc"] if i + 1 < len(routines) else len(buf)
        r["calls"] = []
        try:
            span = asmfile.span(buf, r, nxt)
        except SystemExit:
            span = []
        r["len"] = sum(ins[1] for ins in span)
        r["starts"] = [ins[0] for ins in span]
        r["targets"] = [ins[5] for ins in span if ins[5] is not None and ins[2] in ("jsr", "jmp", "bsr")]
        r["falls"] = bool(span) and span[-1][2] not in ("rts", "rti", "jmp", "bra")   # runs on into the next bytes
        r["calls"] = [ins[5] for ins in span if ins[2] in ("jsr", "jmp") and ins[3] == "abs" and ins[5] is not None]
        r["exits"] = [ins[5] for ins in span if ins[3] in ("rel", "zrel") and ins[5] is not None
                      and not r["run"] <= ins[5] < r["run"] + r["len"]]          # branches out into another routine
        r["base"] = r["disc"] - (r["run"] & 0x1FFF)
        r["i"] = i
    return routines, buf


def wrappers():
    """abi_ wrappers defined in the C: name -> file. A static one cannot be called from here and is left out."""
    found = {}
    for path in glob.glob(os.path.join(TOP, "src", "rondo", "**", "*.c"), recursive=True):
        text = open(path, encoding="utf-8").read()
        for m in ABI.finditer(text):
            if not m.group(1):
                found[m.group(2)] = path
        for macro in ABI_MACRO.findall(text):             # wrappers a file's own macro makes: LOG_ABI(name) ...
            for name in re.findall(r"^" + macro + r"\((\w+)\)", text, re.M):
                found["abi_" + name] = path
    return found


def plan_memory(routines):
    """The memory each routine is run in.  codemap.py replays the game's own load lists (boot table, scene
    records) and gives every memory the game builds: which disc byte each byte of each bank holds.  A routine
    is run in a memory that holds it at its @run place; of those, the one that holds most of what it calls.
    Returns the loads (bank, disc place, extent), each memory's list of loads, and sets r["mem"], r["mpr"]."""
    game = codemap.Memories(codemap.Disc())
    mems = game.all()
    mapped = []                                         # (first disc byte, past the last, the banks at $8000-$DFFF when it was read)
    for ops in [game.boot_ops] + [sc["ops"] for sc in game.scenes]:
        banks = None
        for op in ops:
            if op[0] == "banks":
                banks = [codemap.BASE + b for b in op[1]]
            elif op[0] == "read" and banks and op[3] >= 0x8000:
                mapped.append((op[1] * 2048, (op[1] + op[2]) * 2048, banks))
    order = [m for m in mems if m[0] not in ("boot", "kernel")] + [m for m in mems if m[0] in ("kernel", "boot")]
    units, unit_of, runs_of = [], {}, {}

    def runs(bank, arr):
        key = (bank, arr.tobytes())
        if key not in runs_of:
            out, i = [], 0
            while i < 0x2000:
                if arr[i] < 0:
                    i += 1
                    continue
                j, base = i + 1, arr[i] - i
                while j < 0x2000 and arr[j] - j == base:
                    j += 1
                u = (bank, base, i, j)
                if u not in unit_of:
                    unit_of[u] = len(units)
                    units.append(u)
                out.append(unit_of[u])
                i = j
            runs_of[key] = out
        return runs_of[key]

    plans, spans, holds = [], [], []
    for name, mem in order:
        first = len(plans)
        for bank in sorted(mem.b):
            plans += runs(bank, mem.b[bank])
        spans.append((first, len(plans) - first))
        entries = collections.defaultdict(list)          # run address -> the filed routines this memory holds there
        for r in routines:
            if mem.at(r["bank"], r["run"] & 0x1FFF) == r["disc"]:
                entries[r["run"]].append(r)
        holds.append(entries)
    alone = {}
    kernel = next(n for n, m in enumerate(order) if m[0] == "kernel")

    at_run = collections.defaultdict(list)
    for r in routines:
        at_run[r["run"]].append(r)
    vector_reach = {}

    def reaches_stage_vectors(r):
        """Whether r's calls, followed through the kernel routines filed at their addresses, reach $8006-$801F
        or $A000-$A02F."""
        if r["i"] not in vector_reach:
            seen, queue, found = {r["i"]}, [r], False
            while queue and not found and len(seen) < 300:
                q = queue.pop(0)
                for t in q["calls"] + q.get("exits", []) + ([q["run"] + q["len"]] if q.get("falls") else []):
                    if 0x8006 <= t < 0x8020 or 0xA000 <= t < 0xA030:
                        found = True
                        break
                    for c in at_run.get(t, ()):
                        if c["i"] not in seen and c["run"] < 0x8000:     # through the kernel only
                            seen.add(c["i"])
                            queue.append(c)
            vector_reach[r["i"]] = found
        return vector_reach[r["i"]]

    for r in routines:
        inside = [n for n, e in enumerate(holds) if r in e.get(r["run"], ())]
        if inside:
            # On a tie (kernel code, which every memory holds), code that reaches the stage overlay's services at
            # $8006-$801F (ram.inc: the tile read, OverlayTerrainLookup(Alt), OverlayObjectRecords) or the player
            # program's entry table at $A000-$A02F (RichterVecFrame, ..., RichterVecWall at $A021) is run in a
            # stage's memory, where they are loaded.  $8000 and $8003 are every mode overlay's own entries.
            staged = len(inside) > 1 and reaches_stage_vectors(r)
            r["mem"] = max(inside, key=lambda n: (sum(1 for t in r["calls"] if t in holds[n]),
                                                  staged and order[n][0].startswith("stage")))
            r["loaded"] = order[r["mem"]][0]
        else:                                           # in no memory the load lists build: the kernel and its own bank
            key = (r["bank"], r["base"])
            if key not in alone:
                u = (r["bank"], r["base"], 0, 0x2000)
                if u not in unit_of:
                    unit_of[u] = len(units)
                    units.append(u)
                # Laid over the kernel's memory.  A stage program's copy (bank $6B) also has a stage's banks $6C-$6F
                # (its data and second program bank, and the player program), as every stage loads beside its
                # program.  Not the enemy overlays from $70: no load list puts this copy beside any of them, so what
                # a call there would meet is not known, and it finds nothing loaded (the state is left out).
                first, count = spans[kernel]
                extra = []
                if r["bank"] == 0x6B:
                    sf, sc = spans[next(n for n, o in enumerate(order) if o[0].startswith("stage"))]
                    extra = [p for p in plans[sf:sf + sc] if 0x6C <= units[p][0] <= 0x6F]
                alone[key] = len(spans)
                spans.append((len(plans), count + len(extra) + 1))
                plans += plans[first:first + count] + extra + [unit_of[u]]
                holds.append({})
            r["mem"] = alone[key]
            r["loaded"] = "no load list"
        mpr = [0xFF, 0xF8, 0x69, 0x6A, 0x6B, 0x6D, 0x6E, 0x00]   # $8000: the bank the frame interrupt maps for the mode logic
        fixed = {0, 1, 2, 3, 7, r["run"] >> 13}
        loaded_only = set()                             # pages whose bank is taken from the load list alone
        if r["run"] >= 0x8000:                          # the banks its load list mapped when it read this code
            for lo, hi, banks in mapped:
                if lo <= r["disc"] < hi and banks[(r["run"] >> 13) - 4] == r["bank"]:
                    mpr[4:7] = banks
                    loaded_only = {4, 5, 6} - fixed
                    fixed |= {4, 5, 6}
                    break
            else:                                       # no load list read it: $8000 as the frame interrupt maps it
                fixed.add(4)
        elif r["bank"] != RAM_BANK:                   # the kernel (no load list maps it): what the frame interrupt
            for page, bank in RUNTIME_BANKS[(None, None)].items():   # maps for the mode logic it serves
                mpr[page] = bank
                fixed.add(page)
        mpr[r["run"] >> 13] = r["bank"]
        r["mpr"], r["fixed"], r["loaded_only"] = mpr, fixed, loaded_only

    # The load list's banks are those mapped while the code was read, not always those mapped when it runs.  Where
    # the game's own code maps another bank for a whole body of code before running it, RUNTIME_BANKS says so, and
    # that bank replaces the load-time one for every routine of that memory and bank.
    for r in routines:
        for key in ((None, None), (None, r["bank"]), (r["loaded"], r["bank"])):
            for page, bank in RUNTIME_BANKS.get(key, {}).items():
                if page in r["loaded_only"]:
                    r["mpr"][page] = bank
                    r["fixed"].add(page)            # what the game maps there when it runs: no callee overrides it

    for r in routines:
        mpr, fixed = r["mpr"], r["fixed"]
        seen, queue = {r["i"]}, [r]
        while queue and len(seen) < 300:
            q = queue.pop(0)
            for t in q["calls"]:
                cands = holds[r["mem"]].get(t, ())
                page = t >> 13
                if not cands:                           # no filed routine there: the bank whose bytes there were read nearest on the disc
                    if page not in fixed and r["mem"] < len(order):
                        mem = order[r["mem"]][1]
                        near = [(abs(mem.at(b, t & 0x1FFF) - q["disc"]), b) for b in mem.b if mem.at(b, t & 0x1FFF) >= 0]
                        if near:
                            mpr[page] = min(near)[1]
                            fixed.add(page)
                    continue
                if page in fixed:
                    c = next((c for c in cands if c["bank"] == mpr[page]), None)
                else:
                    c = next((c for c in cands if c["bank"] == r["bank"]), cands[0])
                    mpr[page] = c["bank"]
                    fixed.add(page)
                if c is not None and c["i"] not in seen:
                    seen.add(c["i"])
                    queue.append(c)
        r["mpr"] = mpr
        del r["fixed"], r["loaded_only"]
    return units, plans, spans


def write_tables(routines, units, plans, spans, abi):
    out = []
    for r in routines:
        if "abi_" + r["name"] in abi:
            out.append(f"void abi_{r['name']}(void);")
    out.append("static const Unit units[] = {")
    out += [f"    {{ 0x{u[0]:02X}, {u[1]}, {u[2]}, {u[3]} }}," for u in units]
    out.append("};")
    out.append("static const uint16_t plans[] = {")
    for i in range(0, len(plans), 32):
        out.append("    " + ", ".join(str(n) for n in plans[i:i + 32]) + ",")
    out.append("};")
    out.append("static const struct { uint32_t first, count; } memories[] = {")
    out += [f"    {{ {a}, {n} }}," for a, n in spans]
    out.append("};")
    out.append("static const Routine routines[] = {")
    for r in routines:
        fn = "abi_" + r["name"] if "abi_" + r["name"] in abi else "0"
        mpr = ", ".join(f"0x{v:02X}" for v in r["mpr"])
        out.append(f'    {{ 0x{r["run"]:04X}, {min(r["len"], 0xFFFF)}, 0x{r["bank"]:02X}, {r["disc"]}, "{r["name"]}", {fn}, {r["mem"]}, {{ {mpr} }}, 0x{r["ends"]:04X}, {len(r["starts"])}, {1 if X_SLOT.search(" ".join(r["header"])) else 0} }},')
    out.append("};")
    order = sorted(range(len(routines)), key=lambda i: routines[i]["run"])
    out.append(f"enum {{ NBYRUN = {len(order)} }};")
    out.append("static const uint16_t by_run[] = {")
    for i in range(0, len(order), 32):
        out.append("    " + ", ".join(str(n) for n in order[i:i + 32]) + ",")
    out.append("};")
    return "\n".join(out) + "\n"


def write_if_changed_bytes(path, data):
    if not os.path.exists(path) or open(path, "rb").read() != data:
        open(path, "wb").write(data)


def write_if_changed(path, text):
    if not os.path.exists(path) or open(path, encoding="utf-8").read() != text:
        open(path, "w", encoding="utf-8").write(text)


def build(routines, units, plans, spans, abi):
    os.makedirs(OBJ, exist_ok=True)
    cases = "\n".join(opcode_case(code, name, mode) for code, (name, mode) in sorted(huc.OPS.items()))
    write_if_changed(os.path.join(OUT, "tables.inc"), write_tables(routines, units, plans, spans, abi))
    write_if_changed(os.path.join(OUT, "harness.c"), CORE.replace("@CASES@", cases))
    headers = max(os.path.getmtime(p) for p in glob.glob(os.path.join(INCLUDE, "*.h")))
    jobs = []
    sources = sorted(glob.glob(os.path.join(TOP, "src", "rondo", "**", "*.c"), recursive=True))
    sources += sorted(glob.glob(os.path.join(TOP, "syscard", "src", "*.c")))
    for path in sources:
        obj = os.path.join(OBJ, os.path.relpath(path, TOP).replace(os.sep, "_")[:-2] + ".o")
        if not os.path.exists(obj) or os.path.getmtime(obj) < max(os.path.getmtime(path), headers):
            jobs.append((path, obj, ["-O1", "-w"]))
    harness = os.path.join(OBJ, "harness.o")
    newest = max(os.path.getmtime(os.path.join(OUT, n)) for n in ("harness.c", "tables.inc"))
    if not os.path.exists(harness) or os.path.getmtime(harness) < max(newest, headers):
        jobs.append((os.path.join(OUT, "harness.c"), harness, ["-O2", "-w", "-I", OUT]))

    # Two files of the C define a function of the same name with different
    # arguments.  Each is only called inside its own file, so the one whose
    # file does not match the header that declares the name is given a
    # private name.  The list is kept so later runs compile it right at once.
    renames_path = os.path.join(OUT, "renames.json")
    renames = json.load(open(renames_path)) if os.path.exists(renames_path) else {}

    def compile_one(job):
        path, obj, flags = job
        private = [f"-D{n}={n}__private" for n in renames.get(os.path.basename(obj), [])]
        p = subprocess.run([CC, "-std=gnu11", *flags, *private, "-I", INCLUDE, "-I", CARD_INCLUDE, "-c", path, "-o", obj], capture_output=True, text=True)
        return path, p.returncode, p.stderr

    failed = []
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        for path, code, err in pool.map(compile_one, jobs):
            if code:
                failed.append((path, err))
    for path, err in failed:
        print(f"does not compile: {os.path.relpath(path, TOP)}\n{err[:2000]}")
    if failed:
        raise SystemExit(1)
    binary = os.path.join(OUT, "equiv")
    objects = sorted(glob.glob(os.path.join(OBJ, "*.o")))
    source_of = {os.path.relpath(q, TOP).replace(os.sep, "_")[:-2] + ".o": q for q in sources}
    if jobs or not os.path.exists(binary):
        for attempt in range(4):
            p = subprocess.run([CC, "-o", binary, *objects, "-lz"], capture_output=True, text=True)
            if not p.returncode:
                break
            clashes = re.findall(r"duplicate symbol '_(\w+)' in:\n\s*(\S+\.o)\n\s*(\S+\.o)", p.stderr)
            if not clashes:
                print(p.stderr[:6000])
                raise SystemExit("the C does not link")
            again = []
            for name, first, second in clashes:
                first, second = os.path.basename(first), os.path.basename(second)
                declared = [h for h in glob.glob(os.path.join(INCLUDE, "*.h")) if re.search(r"\b" + name + r"\(", open(h).read())]
                stems = {os.path.basename(h)[:-2] for h in declared}
                loser = first if any(second.endswith("_" + t + ".o") for t in stems) else second
                renames.setdefault(loser, [])
                if name not in renames[loser]:
                    renames[loser].append(name)
                again.append((source_of[loser], os.path.join(OBJ, loser), ["-O1", "-w"]))
            for path, code, err in map(compile_one, again):
                if code:
                    print(err[:2000])
                    raise SystemExit("the C does not compile")
            json.dump(renames, open(renames_path, "w"), indent=1)
        else:
            raise SystemExit("the C does not link")
    return binary, renames


def run_slice(binary, first, last, results):
    """One worker over routines [first, last); a routine that kills the worker is recorded and the rest resumed."""
    while first < last:
        p = subprocess.run([binary, str(first), str(last), str(STATES), asmfile.IMAGE, CARD], capture_output=True, text=True)
        started = None
        for line in p.stdout.splitlines():
            f = line.split("\t")
            if len(f) == 2 and f[1] == "START":
                started = int(f[0])
            elif len(f) >= 5:
                results[int(f[0])] = f[1:5]
                first = int(f[0]) + 1
                started = None
        if p.returncode == 0 and started is None:
            return
        if started is None:
            started = first
        results[started] = ["UNTESTED", "0", "0", f"the C ended the checker (exit {p.returncode})"]
        first = started + 1


def callers_of(routines):
    """Every routine that can hand control to each routine's entry: a JSR or JMP to it (or to a kernel vector that is one
    JMP to it, with its bank mapped there), a jump table that names it (liveness.py's tables), a tail jump into it.
    {callee index: {caller index}}"""
    import liveness
    out = collections.defaultdict(set)
    by_run = collections.defaultdict(list)
    for r in routines:
        by_run[r["run"]].append(r)
    image = open(asmfile.IMAGE, "rb").read()
    vector_to = {r["i"]: image[r["disc"] + 1] | (image[r["disc"] + 2] << 8)
                 for r in routines if r["len"] == 3 and image[r["disc"]] == 0x4C}
    for p in routines:
        for t in set(p["calls"]):
            targets = {t} | {vector_to[v["i"]] for v in by_run.get(t, ()) if v["i"] in vector_to}
            for t2 in targets:
                for c in by_run.get(t2, ()):
                    if c["i"] != p["i"] and p["mpr"][t2 >> 13] == c["bank"]:
                        out[c["i"]].add(p["i"])
    prog = liveness.Program(routines, image)
    liveness.procedures(prog)
    spans = sorted((r["disc"], r["disc"] + max(r["len"], 1), r["i"]) for r in routines)
    starts = [s_[0] for s_ in spans]
    at_disc = {r["disc"]: r["i"] for r in routines}
    import bisect

    def owner(d):
        k = bisect.bisect_right(starts, d) - 1
        return spans[k][2] if k >= 0 and d < spans[k][1] else None
    for d, ts in list(prog.tables.items()) + list(prog.tails.items()):
        p = owner(d)
        for t in ts or ():
            c = at_disc.get(t)
            if p is not None and c is not None and c != p:
                out[c].add(p)
    return out


def rti_file(routines):
    """The routines whose code (its branches and jumps in its own page followed, calls not) returns only by RTI: the
    interrupt handlers, entered by the interrupt or a JMP. The mixed runs return from their C as they do. Writes
    rti.txt (indexes) and returns its path."""
    image = open(asmfile.IMAGE, "rb").read()
    out = []
    for r in routines:
        seen, todo, kinds = set(), [r["run"]], set()
        while todo and len(seen) < 4000:
            pc = todo.pop()
            if pc >> 13 != r["run"] >> 13:
                kinds.add("away")
                continue
            if pc in seen:
                continue
            seen.add(pc)
            n, name, mode, ops, target = huc.decode(image, r["base"] + (pc & 0x1FFF), pc)
            if name is None or name in ("rts", "rti", "brk"):
                kinds.add(name)
                continue
            if name in ("jmp", "bra"):
                if target is not None and mode in ("abs", "rel"):
                    todo.append(target)
                else:
                    kinds.add("jmp")
                continue
            if mode in ("rel", "zrel") and target is not None:
                todo.append(target)
            todo.append((pc + n) & 0xFFFF)
        if "rti" in kinds and "rts" not in kinds:
            out.append(r["i"])
    path = os.path.join(OUT, "rti.txt")
    with open(path, "w") as f:
        f.writelines(f"{i}\n" for i in out)
    return path


def mixed(routines, binary, report):
    """For each REGISTERS routine of `report`: the routines that call it run in assembly, once with its assembly and
    once with its C. Where a caller's memory and writes are the same but its own end registers are not (the difference
    passed on), that caller's callers are run the same way, up to twelve levels up. Writes mixed.tsv (each pair tried)
    and mixed_callees.tsv (each callee's verdict)."""
    regs = {r[1] for r in csv.reader(open(report), delimiter="\t") if r and r[0] == "REGISTERS"}
    names = {r["i"]: r["name"] for r in routines}
    callee_ids = [r["i"] for r in routines if r["name"] in regs]
    callers = callers_of(routines)
    rti = rti_file(routines)
    path = os.path.join(OUT, "mixed_pairs.txt")

    def run(pairs):
        with open(path, "w") as f:
            f.writelines(f"{a} {b}\n" for a, b in pairs)
        env = dict(os.environ, EQUIV_MIXED=path, EQUIV_RTI=rti)
        results = {}

        def work(span):
            p = subprocess.run([binary, str(span[0]), str(span[1]), str(STATES), asmfile.IMAGE, CARD], capture_output=True,
                               text=True, env=env)
            for line in p.stdout.splitlines():
                f = line.split("\t")
                if len(f) >= 5 and f[0].isdigit():
                    results[int(f[0])] = f[1:]
        spans = [(i, min(i + 16, len(pairs))) for i in range(0, len(pairs), 16)]
        with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
            list(pool.map(work, spans))
        return {pair: results.get(n, ["NO RESULT", "0", "0", "0", ""]) for n, pair in enumerate(pairs)}

    tried = {}
    frontier = sorted({(p, c) for c in callee_ids for p in callers.get(c, ())})
    for level in range(12):
        if not frontier:
            break
        got = run(frontier)
        tried.update(got)
        nxt = set()
        for (p, c), v in got.items():
            if v[0] == "PASSED_ON":
                nxt |= {(g, c) for g in callers.get(p, ()) if (g, c) not in tried and g != c}
        frontier = sorted(nxt)
    per = collections.defaultdict(collections.Counter)
    with open(os.path.join(OUT, "mixed.tsv"), "w") as f:
        f.write("verdict\tcaller\tcallee\tstates reached\tdiffering\tregisters mask\tdetail\n")
        for (a, b), v in sorted(tried.items()):
            f.write(f"{v[0]}\t{names[a]}\t{names[b]}\t" + "\t".join(v[1:]) + "\n")
            per[b][v[0]] += 1
    summary = collections.Counter()
    with open(os.path.join(OUT, "mixed_callees.tsv"), "w") as f:
        f.write("verdict\tcallee\tpairs by verdict\n")
        for c in callee_ids:
            n = per.get(c, collections.Counter())
            if not n:
                verdict = "NO CALLER FOUND"
            elif n["DIFFERENT"]:
                verdict = "DIFFERENT"
            elif n["SAME"] and not n["PASSED_ON"]:
                verdict = "UNREAD"
            elif n["SAME"] or n["PASSED_ON"]:
                verdict = "UNREAD OR PASSED ON"         # read nowhere it was reached; passed on past twelve levels somewhere
            else:
                verdict = "NOT REACHED"
            summary[verdict] += 1
            f.write(f"{verdict}\t{names[c]}\t" + " ".join(f"{k}:{v}" for k, v in sorted(n.items())) + "\n")
    print(f"{len(callee_ids)} routines that differ in end registers; {len(tried)} caller pairs: {OUT}/mixed_callees.tsv")
    for k in ("UNREAD", "UNREAD OR PASSED ON", "DIFFERENT", "NOT REACHED", "NO CALLER FOUND"):
        print(f"  {k:20} {summary[k]}")
    return 0


def mixed_frames(routines, binary, frames_dir, recording, reports):
    """For each REGISTERS routine of the reports that the replay ran: whole frames of the game (rondoplay --frames 1:
    FRAMES_DIR/frames/F.s, the machine as FrameInterrupt began; the joypad as RECORDING has it) run in assembly, once as they are and once with that
    routine's C in place of its assembly, to the frame's RTI. The frame's code is every caller the routine had in that
    frame, so when memory, hardware writes and the registers after RTI are the same, the routine's different end
    registers were read by nothing that frame. Writes mixed_frames_NAME.tsv, NAME the recording's (run1 for run1.rec),
    so each recording's results stand beside the others' (settled.py reads them all)."""
    regs = set()
    for rep in reports:
        regs |= {r[1] for r in csv.reader(open(rep), delimiter="\t") if r and r[0] == "REGISTERS"}
    names = {r["i"]: r["name"] for r in routines}
    frame_caller = next(r["i"] for r in routines if r["bank"] == 0x69 and r["run"] == 0x4177)
    want = {r["i"] for r in routines if r["name"] in regs}
    frames_of = collections.defaultdict(list)
    for line in open(os.path.join(frames_dir, "frames.tsv")):
        f = line.split()
        for c in f[1:]:
            if int(c) in want and len(frames_of[int(c)]) < 5:
                frames_of[int(c)].append(f[0])
    pairs = sorted(frames_of)
    run_name = os.path.splitext(os.path.basename(recording))[0]
    path = os.path.join(OUT, f"mixed_frames_pairs_{run_name}.txt")
    with open(path, "w") as f:
        f.writelines(f"{frame_caller} {c} {' '.join(frames_of[c])}\n" for c in pairs)
    env = dict(os.environ, EQUIV_MIXED=path, EQUIV_SNAPSHOTS=frames_dir, EQUIV_REC=recording, EQUIV_RTI=rti_file(routines))
    results = {}

    def work(span):
        p = subprocess.run([binary, str(span[0]), str(span[1]), str(STATES), asmfile.IMAGE, CARD], capture_output=True,
                           text=True, env=env)
        for line in p.stdout.splitlines():
            f = line.split("\t")
            if len(f) >= 5 and f[0].isdigit():
                results[int(f[0])] = f[1:]
        for n in range(span[0], span[1]):
            results.setdefault(n, ["NO RESULT", "0", "0", "0", f"the checker ended (exit {p.returncode})"])
    spans = [(i, min(i + 4, len(pairs))) for i in range(0, len(pairs), 4)]
    with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        list(pool.map(work, spans))
    summary = collections.Counter()
    with open(os.path.join(OUT, f"mixed_frames_{run_name}.tsv"), "w") as f:
        f.write("verdict\tcallee\tframes reached\tdiffering\tregisters mask\tframes\tdetail\n")
        for n, c in enumerate(pairs):
            v = results[n]
            summary[v[0]] += 1
            f.write(f"{v[0]}\t{names[c]}\t{v[1]}\t{v[2]}\t{v[3]}\t{' '.join(frames_of[c])}\t{v[4] if len(v) > 4 else ''}\n")
    print(f"{len(want)} routines that differ in end registers; {len(pairs)} ran in the replay: {OUT}/mixed_frames_{run_name}.tsv")
    for k, n in summary.most_common():
        print(f"  {k:12} {n}")
    return 0


def main():
    args = sys.argv[1:]
    t0 = time.time()
    routines, _ = load_routines()
    if args and args[0] == "--entries":            # for rondoplay's replay: every filed routine's entry and first bytes
        image = open(asmfile.IMAGE, "rb").read()
        with open(args[1], "w") as f:
            for r in routines:
                n = min(r["len"], 8)
                f.write(f"{r['i']} {r['bank']:02X} {r['run']:04X} {image[r['disc']:r['disc'] + n].hex()} {r['disc']:X}\n")
        print(f"{len(routines)} entries in {args[1]}")
        return 0
    abi = wrappers()
    units, plans, spans = plan_memory(routines)
    binary, renames = build(routines, units, plans, spans, abi)
    starts = bytearray(256 * 1024)                 # bank x offset: the first byte of an instruction of a filed routine
    def mark(bank, pc):
        o = pc & 0x1FFF
        starts[bank * 1024 + (o >> 3)] |= 1 << (o & 7)

    on_disc = set()                                # the same, as disc places: overlays share banks, the disc does not
    covered = bytearray(len(open(asmfile.IMAGE, "rb").read()) // 8 + 1)
    for r in routines:
        for pc in r["starts"]:
            mark((r["bank"] + (pc >> 13) - (r["run"] >> 13)) & 0xFF, pc)   # a routine runs on into the next page's bank
            on_disc.add(r["disc"] + pc - r["run"])
        for d in range(r["disc"], r["disc"] + r["len"]):
            covered[d >> 3] |= 1 << (d & 7)
    # Code a filed routine calls or jumps to in its own page that no routine files (a helper the C writes inside
    # its caller): its instructions are code too.  They are listed in unfiled.txt.
    image = open(asmfile.IMAGE, "rb").read()
    unfiled, queue = {}, [(r, t) for r in routines for t in r["targets"]]
    while queue:
        r, t = queue.pop()
        if t >> 13 != r["run"] >> 13 or r["bank"] < 0x40 or r["base"] + (t & 0x1FFF) in on_disc:
            continue
        try:
            span = asmfile.span(image, {"run": t, "disc": r["base"] + (t & 0x1FFF), "stop": 0, "name": "?"}, len(image))
        except SystemExit:
            continue
        unfiled.setdefault((r["bank"], t), r["name"])
        for ins in span:
            mark(r["bank"], ins[0])
            on_disc.add(r["base"] + (ins[0] & 0x1FFF))
            for d in range(r["base"] + (ins[0] & 0x1FFF), r["base"] + (ins[0] & 0x1FFF) + ins[1]):
                covered[d >> 3] |= 1 << (d & 7)
            if ins[5] is not None and ins[2] in ("jsr", "jmp", "bsr") or ins[3] in ("rel", "zrel"):
                queue.append((r, ins[5])) if ins[5] is not None else None
    write_if_changed(os.path.join(OUT, "unfiled.txt"),
                     "".join(f"{b:02X}:{t:04X}\tcalled from {n}\n" for (b, t), n in sorted(unfiled.items())))
    by_disc = bytearray(len(image) // 8 + 1)
    for d in on_disc:
        if 0 <= d < len(image):
            by_disc[d >> 3] |= 1 << (d & 7)
    write_if_changed_bytes(os.path.join(OUT, "starts.bin"), bytes(starts) + bytes(by_disc) + bytes(covered))
    os.environ["EQUIV_STARTS"] = os.path.join(OUT, "starts.bin")
    built = time.time() - t0
    by_name = {r["name"]: r for r in routines}

    if args and args[0] == "--mixed":
        return mixed(routines, binary, args[1])
    if args and args[0] == "--mixed-frames":
        return mixed_frames(routines, binary, args[1], args[2], args[3:])

    if args and args[0] == "--trace":
        r = by_name[args[1]]
        subprocess.run([binary, str(r["i"]), str(r["i"] + 1), args[2] if len(args) > 2 else "0", asmfile.IMAGE, CARD,
                        args[3] if len(args) > 3 else "1"])
        return 0

    chosen = [by_name[n]["i"] for n in args] if args else list(range(len(routines)))
    results = {}
    workers = os.cpu_count() or 4
    if args:
        slices = [(i, i + 1) for i in chosen]
    else:
        step = 8
        slices = [(i, min(i + step, len(routines))) for i in range(0, len(routines), step)]
    with ThreadPoolExecutor(workers) as pool:
        list(pool.map(lambda s: run_slice(binary, s[0], s[1], results), slices))

    counts = collections.Counter()
    lines = ["verdict\troutine\ttag\trun\tfile\tstates_run\tstates_differing\tdetail"]
    for i in chosen:
        r = routines[i]
        verdict, ran, differing, detail = results.get(i, ["UNTESTED", "0", "0", "no result"])
        unreachable = any(ln.startswith("@unreachable") for ln in r["header"])
        counts[verdict] += 1
        lines.append("\t".join([verdict, r["name"], r["tag"], f"{r['bank']:02X}:{r['run']:04X}", os.path.relpath(r["path"], TOP),
                                ran, differing, detail + (" [marked unreachable]" if unreachable else "")]))
    order = {"DIFFERENT": 0, "GIVEN": 1, "REGISTERS": 2, "UNTESTED": 3, "NO_C": 4, "EQUIVALENT": 5}
    lines[1:] = sorted(lines[1:], key=lambda ln: (order.get(ln.split("\t")[0], 9), ln.split("\t")[4], ln.split("\t")[2]))
    report = os.path.join(OUT, "report.tsv")
    open(report, "w", encoding="utf-8").write("\n".join(lines) + "\n")
    why = collections.Counter(ln.split("\t")[7].split(" [")[0] for ln in lines[1:] if ln.startswith("UNTESTED"))
    total = len(chosen)
    print(f"{total} routines, {STATES} starting states each; built in {built:.1f} s, whole run {time.time() - t0:.1f} s")
    for verdict in ("EQUIVALENT", "REGISTERS", "GIVEN", "DIFFERENT", "UNTESTED", "NO_C"):
        print(f"  {verdict:<11}{counts[verdict]:>6}  {100.0 * counts[verdict] / max(total, 1):5.1f}%")
    for reason, n in why.most_common(6):
        print(f"      untested, {reason}: {n}")
    print(f"report: {os.path.relpath(report, TOP)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
