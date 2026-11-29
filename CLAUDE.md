# Rondo of Blood, SNES port: the rule above every other

## THIS IS A TRUE NATIVE SNES PORT. NOTHING IMITATES THE PC ENGINE. NO EXCEPTIONS.

Jeff, 2026-11-29: "A whole core value of bit exact decompilations is enabling true native ports. We are NOT
building a static recombination here. We are NOT trying to imitate a PCE. True native snes port to true native
snes hardware capabilities."

This is the hardest rule of the port. It outranks every plan, measurement, schedule and convenience. Check every
design, routine and commit against it before building anything.

**Not allowed, in any form, even as a first step or a fallback:**
- Static recompilation or instruction-by-instruction translation of the PC Engine code. The game code is
  hand-ported to 65816 for the SA-1 and the SNES from the decompilation's assembly and typed C.
- Any layer that takes PC Engine-shaped output and converts it at runtime: a PCE sprite table (SAT) turned into
  OAM, PCE VRAM addresses or cell numbers mapped to SNES VRAM, a PCE background map (BAT) shadowed and folded,
  PCE palette writes converted per write, PCE scroll writes turned into raster tables, a reproduction of the PSG,
  ADPCM or CD hardware, MPR-style bank handling, or the PCE's frame and vsync model.
- Keeping the PC Engine's data formats or addressing in the running cart where an SNES form exists.

**Required:**
- The game's data (graphics, maps, palettes, animation and sprite definitions, music, sound effects, voices) is
  converted at build time into SNES formats and SNES addresses.
- The hand-ported game code drives the SNES hardware directly: OAM from the game's object state, VRAM and CGRAM
  in SNES form, BG modes and layers, DMA, HDMA, mode 7 where it suits, the SPC700 with its own driver, the MSU-1,
  and the SA-1's own facilities.
- Game logic stays behaviour-exact to the decompilation's C. Video and sound show and play the same thing as the
  original by design, the SNES's way.

If a design, a constraint or existing code seems to need any PC Engine-shaped interface: **stop and ask Jeff.**
Do not build it, and do not keep one alive "for now".

Before porting a stage, read [docs/rondo/snes/STAGE-PLAYBOOK.md](docs/rondo/snes/STAGE-PLAYBOOK.md): the method, the measured SNES
budgets and the bugs to check for first. Add to it whenever a stage teaches something new.
