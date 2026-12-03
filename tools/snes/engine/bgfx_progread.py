"""prog_read.py -- bytes of a program image of the disc by the original's routine id (program sector : offset) and run address.

A routine `0E0A:260` with run address $AA60 sits at track 02 byte (0x0E0A * 2048 + 0x260); a table at logical address A of the same image is at
that byte plus (A - $AA60). Used by bgfx_data.py for tables the converted files name only by their original addresses."""
import os

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
_disc = None


def disc():
    global _disc
    if _disc is None:
        _disc = open(os.path.join(TOP, "build", "rondo", "disc", "track02.bin"), "rb").read()
    return _disc


def read(program, routine_offset, run, addr, n):
    base = run - routine_offset
    at = int(program, 16) * 2048 + (addr - base)
    return disc()[at:at + n]


def words(program, routine_offset, run, addr, n):
    b = read(program, routine_offset, run, addr, 2 * n)
    return [b[i] | b[i + 1] << 8 for i in range(0, 2 * n, 2)]
