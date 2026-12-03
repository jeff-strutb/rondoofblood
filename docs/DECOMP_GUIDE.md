# How to do a decomp: the guide

Written from *Rondo of Blood* (PC Engine CD, HuC6280 assembly). Started
2026-11-03. Twenty-four days were spent on gates, oracles and runners and
reached neither M1 nor M2. On 2026-11-27 the standard below replaced them;
the game and the System Card reached 100% on both, ASM and typed C, in
under 48 hours.

---

## 1. The standard. Write it down on day 1 and never change it.

| | Exact when |
|---|---|
| **ASM: byte exact** | the disassembled assembly reassembles to the original ROM/disc, 0 differing bytes |
| **C: behaviour exact** | the decompiled C does exactly what the assembly does |
| **Done** | every routine of the original's code is decompiled to both |

Nothing else. No gates, runners, oracles, tiers, ledgers, censuses or
certification.

**The writer knows it is right as it writes.** No step runs afterwards to
tell the writer whether its assembly or C is correct:

- The ASM is decoded from the original's own bytes, so it is byte exact by
  construction. Names and comments change no byte. The image build only
  confirms it. A differing byte is a filing mistake (wrong origin, wrong
  run address, wrong operand size), and the listing shows which one.
- The C is written from the ASM, instruction by instruction *in meaning*.
  For every instruction the writer can point to where its effect is in the
  C. If it can't, the routine isn't finished.
- Where ASM and C disagree, the ASM and the original are right.

The only mechanical checks are the ones that cost seconds and cannot be
argued with: **the image rebuilds with 0 differing bytes**, and **every C
file compiles and links** (nothing undefined). Nothing is run.

---

## 2. What not to do (Rondo's 24 days)

| What was built | What it cost | Rule |
|---|---|---|
| A patched emulator (9 patches: trace hooks, check hooks, clock, backup poke) and an oracle stack: A5 call comparison, A7 lockstep, gate 0, gate C, image gate | Validation took longer than writing code. One full lockstep pass was 76 scripts, ~35 minutes; a runner sweep took over an hour | Don't build a validation harness. The standard is met by how the code is written |
| Lockstep that judged routines through whole 30-minute play scripts | 1,121 routines that matched call for call sat uncounted. Switching to call-level judging took M1 from 95 to 1,216 routines on records already made | Don't tie a routine's status to anything outside the routine |
| Coverage from running the game (census from traces, curated case files, "unrun" scripts) | 252,524 B of real code that no script ran; a denominator that moved | Find code by **static analysis** of the original. Unreached code is still code |
| Tiers (T3/T4), ledgers, certification queues, worklists, blockers, served drafts, hybrid runs | Hundreds of commits about the bookkeeping, not the game | Progress is two numbers from the static map: M1, M2 |
| C written one call per instruction (`op_lda`, `op_cmp`, a stepped register file) | All of it had to be lifted to typed C afterwards (most of the final day's 658 commits) | Write typed C from the first routine (section 5) |
| Exit "arm" machinery (`ObjArm`, `HitArm`, `SoundEnd`, exit shims replaying the old builder chains) to match registers in lockstep | Large rewrites of working code, "not built or run here" commits | A routine whose exit registers/flags a caller reads returns them as a typed value; only the `abi_` wrapper touches registers |
| Arguing about timing in C | Harness patches and rulings | The C carries no instruction timing. Cycle exact is not the standard |
| Retrying a fix and re-running to see | A commit and its revert for one wrong `@run` (a BSR's PC-relative range settles it) | Settle from the bytes once. Write down why the first attempt was wrong before a second |
| Running checks per routine | Wasted cycles | Image build + compile, before each push. That's all |
| The standard drifting ("no stricter than Aladdin", "A5 solely", "kept exits", "no instruction steps" all ruled mid-project) | Rework every time it moved | Settle the rulings in section 7 before the first routine |
| Many parallel sessions merged with "main's side kept where they conflict"; hundreds of dangling branches archived | Lost and duplicated work | Disjoint files per writer, rebase, one merger (section 6) |

---

## 3. Day 0: set up in this order

1. **Pin the reference.** Hash every file of the original (ROM, disc
   tracks, BIOS). A check script that fails on a wrong dump.
2. **Rebuild the image from itself.** The build that will take your
   assembly first rebuilds the original from its own bytes, 0 differing
   (for a CD: re-encode sync, header, EDC, parity). Add a `--plant` mode
   that must fail, so you know the compare can see a difference.
3. **Prove the assembler.** Assemble every instruction form of the CPU and
   compare to the opcode table (Rondo: ca65 against all 910 HuC6280
   forms). Record the assembler's quirks in the handbook as you find them
   (operand size prefixes, constant branch targets, forms it won't take
   and need `.byte`).
4. **Build the static code map** (section 4). This is the denominator and
   the todo list. Nothing else gets built until it exists.
5. **Name the memory.** One symbols list and one records list (structs laid
   over the original's RAM layout), one owner, generating the C and ASM
   headers. Build the typed access layer (section 5) before the first C.
6. **Write the docs:** the standard (one page), the writer's page (one
   page: the standard, the C rules, the two commands before a push, git),
   and a handbook of hardware/disc/toolchain findings, one rule per
   finding.

---

## 4. Find the code statically

- **What loads where.** Read the loader's calls and the tables that feed
  them (for a CD: sector, count, destination bank). Every piece's run
  address comes from there, not from watching it load.
- **What is code.** Decode from known entries: reset/IRQ vectors, load
  jump targets, every JSR/JMP/branch target, jump tables read to their
  full length, handler pointers stored to RAM. A byte is data when code
  reads it or nothing reaches it as an instruction. Undefined opcodes
  don't occur in code.
- **Copies count once.** Search for a finished copy before writing any
  routine:
  - same bytes, same run address: same routine;
  - same bytes, different run address: same routine only if no absolute
    operand points inside itself;
  - same instructions with absolute operands shifted by the load address:
    one routine filed at two origins, one C (pass the shift as a layout).
  Count progress in distinct code bytes, never sectors or files.
- **Overlays.** When several pieces share a run address, a run address
  doesn't name a routine. Name routines by where they lie in the original
  (`@routine SSSS:OOO`) and say where they run (`@run BB:AAAA`). A call
  into an overlay window goes to *whatever is resident there*
  (`routine_at` / `resident_at`), not to one file's label.
- **Generated code** (stubs the game writes into RAM) has no original
  bytes; file the code that writes it.
- **The BIOS / system ROM is its own project** with its own image and
  map, reached through one interface header. It never counts in the
  game's progress.
- **Unreached code is decompiled anyway**, marked as such in its header.

`codemap --todo` gives the list; `codemap --progress` gives M1/M2 and the
README picture.

---

## 5. Write each routine right the first time

### The loop

1. **Check for a filed copy.** If one exists, reuse it. Done.
2. **Read it.** List the bytes at the run address; follow it from its
   entry. Read the data it reads and its callers. Write down what it does,
   its entry contract (registers, zero page, banks mapped), and its exits.
3. **File the ASM** drafted from the original's bytes, with names. No bare
   operand: a symbol, or a named base plus offset. Labels for branches,
   never constant targets. Never name a call target after a label inside
   *another overlay's* routine at the same address (Rondo's image broke
   three times when those files were renumbered).
4. **Write the typed C** with the same header as the ASM.
5. **Read the C back against the ASM**, instruction by instruction.
6. Before the push: build the image (0 differing bytes), compile all C
   (0 failures, nothing undefined).

### Every routine's header (identical above the ASM and the C)

```
@routine <origin> <Name>
@run <bank>:<addr>
WHAT IT DOES: purpose in game terms
HOW: how it does it
WAITS: no, or what it waits on and how deep its stack is there
entry: inputs (A, X, Y, zero page), banks it expects; exit: outputs, flags a caller reads, clobbers
```

### What behaviour exact means in the C

- Every RAM read and write, hardware access, push and pull, and bank-map
  / clock-speed instruction the ASM makes, the C makes: same order, same
  number, same values.
- **One read per compare.** A CMP/BIT reads its operand once; the branch
  doesn't read it again.
- **No value held across a re-read.** If the ASM loads a byte three times,
  so does the C.
- Two memory reads in one C expression are unsequenced: one per statement.
- A read through a zero-page pointer reads the pointer every time the ASM
  does. So does an indirect `JMP`.
- Every call the ASM makes, the C makes, to the callee's C, with the
  return address on the emulated stack taken **from the original's bytes,
  never by counting**. A tail JMP gets no frame.
- The registers and flags a caller can see on return are the original's.
- The C runs no original code. A caller of a routine with no C yet isn't
  finished.
- No instruction timing.

### What it does *not* mean (settled rulings, keep them)

- **No instruction steps.** The body says what the routine does: typed
  parameters and returns, named fields, `if`, loops, calls. Registers and
  flags appear only where a value really passes through them, and in the
  `abi_` wrapper.
- **A stack byte nothing reads is not state.** A register only pushed and
  pulled back needn't be carried; say so in the header.
- **A machine-wrecking original bug is documented, not reproduced** (e.g.
  a wrong return address left on the stack). Bugs that give odd but
  defined results are kept.
- **Exits reaching a public entry are kept** even if no caller in the repo
  reads them; outside callers can.

### The typed access layer (build it before the first C)

RAM and hardware are typed records laid at their original addresses,
never instantiated; macros use only a field's address, and each field is
checked against its symbol at compile time.

- `RD8(f)`, `WR8(f, v)`, `RDS8(f)`; read-modify-write as one read then one
  write: `INC8`, `DEC8`, `RMW8`, `LSR8`, `ASL8`, `ROR8`, `ROL8`.
- Wide fields name the **order the ASM touches the bytes**: `RD16_LH`,
  `RD16_HL`, `RD24_LMH`… There is no unordered form.
- Pointer access: `RD8_PTR`, `RD8_PTR_Y`, `WR8_PTR_Y` (read the pointer
  each time).
- A wide field handed to a byte macro must not compile.

Three mistakes the macros can't catch, so the writer checks them by eye:
the byte order you chose; a value kept across a re-read; an index argument
with a side effect (indexes are plain variables).

### Common CPU traps (65xx family, learned on Rondo)

- CLA/CLX/CLY leave the flags: the flags are the previous instruction's.
- TRB/TSB set Z from memory AND/OR A, and N/V from bits 7/6 of memory as read.
- A clock-speed or interrupt-flag change a routine leaves is part of its behaviour.
- A PC-relative branch's reach settles which run address a routine has.
- The bank a table is read from is settled by the bank-map instruction
  and load before the read, never by a comment or where the routine sits.

---

## 6. People, sessions and git

- **One writer per file set.** Two writers never touch the same file.
  Each in its own worktree and branch.
- **One owner for the symbols and records lists.** Writers don't edit them;
  they send one batched request per routine (address, bank, proposed
  name, what it holds, record/offset, type, byte order, the instruction
  that shows it). The routine waits until the rows land.
- **Name as you go.** A placeholder named by its address (`OBJ_27A8`) is
  not symbolic and doesn't count for M2. Rondo spent its last day on
  naming passes that could have been done at filing.
- **Rebase onto main; never merge main into a branch.** One merger pushes
  to main. No hooks, no landing scripts.
- Commit after every batch, explicit paths, messages say what and why. No
  attribution lines.
- **Keep going.** Writers don't stop for long context; they keep a
  handover file current (done, next, learned) and stop only for a ruling
  the bytes can't settle.
- **Monitor everything started**; nothing left running at report time.

---

## 7. Rulings to settle before the first routine

Each of these was ruled mid-way on Rondo and caused rework:

1. The standard in section 1, word for word.
2. What C looks like: typed C, no instruction steps, registers only in
   `abi_` wrappers and real hand-offs. (Rondo: ruled day 26.)
3. Which C standard to measure against, and "no stricter" (Rondo: the
   Aladdin standard).
4. No timing in C.
5. Stack bytes nothing reads aren't state; machine-wrecking bugs are
   documented; public exits are kept.
6. Unreached code is decompiled.
7. What the BIOS/system ROM is (own project) and how the game calls it.
8. How routines are named (by origin) and filed (by responsibility, not
   by address range).
9. M1 and M2 definitions:
   - **M1**: code bytes (copies once) in routines whose C is finished (no
     call into original code).
   - **M2**: M1 plus ASM filed, fully symbolic (no raw or placeholder
     operand), and the C compiles.

---

## 8. If the game was compiled from C

Rondo was hand-written assembly, so it needs two decompilations. If a
game was compiled (SNES titles from a known compiler, etc.), the right C
fed to the original compiler gives back the original bytes, so **one
source carries both proofs**: the C *is* byte exact. Identify the compiler
and version on day 0; everything else in this guide (static map, copies
counted once, names, one owner for symbols, no harness) still applies.

---

## 9. One-page checklist

- [ ] Reference pinned and hashed; image rebuilds from itself; `--plant` fails
- [ ] Assembler proven on every instruction form
- [ ] Static code map: loads, code followed from entries, copies; `--todo`, `--progress`
- [ ] Symbols and records lists with one owner; typed access layer built
- [ ] Rulings of section 7 written in the standard
- [ ] Writer's page: standard, C rules, two commands, git
- [ ] Per routine: copy check → read → ASM from bytes → typed C → read back
- [ ] Before push: image 0 differing bytes; all C compiles and links
- [ ] Done when M1 = M2 = 100% of the static map, game and system ROM
- [ ] No gates, runners, oracles, emulator patches, traces or ledgers. At any point.
