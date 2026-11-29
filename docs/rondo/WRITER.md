# Writer's page

Everything a writer needs to start. The full rules are in PROCEDURE.md; read a section there only when you need it.

## The standard

- **Byte exact.** The filed assembly reassembles to the original disc (or the card's image) byte for byte.
- **Behaviour exact.** The C does exactly what its assembly does: the same memory reads and writes with the same
  values, the same calls in the same order, the same exit state where a caller uses it.
- You know both are right as you write them. Nothing runs the game; no emulator. No trial and error, no guessing:
  read the bytes, then write.
- **Names** are proven from the code, or written as a named base plus an offset. One name per use of an address.
- **Copies count once.** CD games repeat code across the disc: check for a filed copy before writing a routine.

## The C

- Typed C: parameters and return values, named fields (`OBJ->…`, `ZP->…`), named constants, ordinary `if`, loops
  and calls.
- **No instruction steps** (PROCEDURE section 3): no one-call-per-instruction C (the old `op_*` steps; `ops6280.h` is gone), no register file stepped
  instruction by instruction. Registers and flags appear only where a value really passes through them, and in
  the routine's `abi_` wrapper.
- Calls into an overlay window go to the routine loaded there (`routine_at`, `resident_at`), not to one file's copy.
- Each routine's header (`@routine`, `@run`, `WHAT IT DOES`, `HOW`, `WAITS`, entry and exit) says the same thing
  above the assembly and above the C.

## Before each push

```bash
python3 -I tools/rondo/asmbuild.py
python3 -I tools/rondo/image.py --user build/rondo/asm/image.bin     # image: 0 differing bytes
python3 -I tools/rondo/ccheck.py                                     # 0 failed; link: 0 used and never defined
```

For the System Card, `syscard/tools/image.py` as PROCEDURE.md shows, instead of the game's image check.

Read every routine's C back against its assembly before you commit it.

## Git

- Work in your own worktree on your own branch. Only the merger pushes to main.
- **Rebase onto origin/main; never merge main into your branch.**
- Commit and push after every batch, so nothing is lost if you stop.
- Commit messages say what changed and why. No AI attribution or co-author lines of any kind.
- Then message the merger session, `local_0b8c3661-1e68-4627-bcac-1fd036770677`, with
  `ready <branch> <hash>: what it holds`. Put any new `symbols.csv` row in that message, with its evidence.

## Keep going

Don't stop because your context is long: Claude Code compacts it and you carry on. After every batch, update your
handover file (what is done, what is next, anything you learned), so a later session can pick up if one is ever
needed. Stop only when your list is done, or when something needs a ruling you can't make from the bytes; then ask
the merger.

## Tools

- `python3 tools/rondo/codemap.py --todo`: what the code map finds, routine by routine (`build/rondo/codemap/todo.csv`).
- `python3 tools/rondo/sweep.py`: stretches the map doesn't reach that look like code (`build/rondo/codemap/sweep.csv`).
- `python3 syscard/tools/cardmap.py --progress`: the card's progress.
