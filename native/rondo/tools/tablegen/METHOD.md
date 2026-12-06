# Converting a table file to generated typed tables

The game must be true native: at run time nothing reads a bank, an original address, a VRAM address or a disc place. Today
`src/data/*_tables.c` read the original's loaded bytes at the addresses its code read them (`overlay_bytes`, `loaded_bank`,
`object_bank_window`, `stage_overlay_byte`, `kernel8`...). Each file is converted so that its tables are generated at build time
as typed C (`gen/`), and its readers index those. **Stage 7 is the worked example: read it first, all of it.**

- `tools/tablegen/gen_stage7.c`: the generator unit.
- `src/data/stage7_data.h`: the schema, the struct the generated file fills.
- `src/data/stage7_tables.c`: the readers over it.
- `src/data/frame_list.h` and `object_play_list` in `src/object/object.c`: animation lists, typed.
- `tools/tablegen/tablegen.h` and `tablegen.c`: the generator core. **Do not edit them.**

## What a unit is

`tools/tablegen/read/` is a frozen copy of the old readers, the *extraction readers*. A generator unit loads the context its tables
live in (`tg_load_stage(index, secret, character, fill)`, then `tg_load_scene` for any scene loaded after StageLoad) and calls those
old readers over every index the game can give, printing a C initializer with `tg_print` and the helpers. The core runs each unit
four times (two bank fills times two characters) and fails unless the text is identical, so a table holding a byte no load wrote,
or one that differs by character, stops the build. Register the unit with `TG_UNIT(...)` at the end of the file (see stage 7).
**Never edit `read/`.** It is the record of how each table was decoded. If an old reader is wrong, report it; do not fix it.

## The rules

1. **Context.** Find which route loads the overlay the tables are in: `object/loop.c objects_stage_bind` names the stage index
   and secret flag for each stage's objects. If a file's tables come from a scene loaded later (a section's scenes), find the load
   in the game's code, load that scene in the unit with `tg_load_scene`, and say so in the unit's header comment.
2. **Domain: every index the game can pass, read from the code, never guessed.**
   - Where the reader masks the index, or the original indexed in a byte, the domain is that whole range. For example `x & 3` is 4
     entries; `(uint8_t)(n << 1)` over words is 128 entries; a `uint8_t` index added to a base is 256 entries. Index the generated
     array exactly as the original's byte arithmetic does, as `stage7_tables.c` does.
   - Where the index has no bound of its own (an `unsigned` multiplied by a stride, for example), read every caller and find the
     values it can pass. Constants count, and so do masks at the caller and fields whose writers you have read. Write the reason
     in a comment.
   - **Tables of list pointers** (a word naming a list, by pick or argument): fill only the entries the game reaches, worked out
     from the code and from the values of the game's own tables. Compute those values in the unit from the table, as stage 7's
     `flight_pick` and `throw_reached` do. Leave the other entries NULL, and have the reader stop with a message on NULL (stage
     7's `present`).
   - If the generator aborts with "cannot read ... outside the banks", the domain includes something that is not a table entry.
     Read the callers and narrow the domain from that evidence. Do not change the domain to see whether it then passes.
3. **Types.** Replace each `const uint8_t *` a reader returns with a type:
   - Animation lists (anything only passed to `object_step_frames`) become `FrameList`, and their callers in your object files
     move to `object_play_list`.
   - Other byte formats (scripts, record lists, texts, word lists) become a typed record array, plus a count or end marker that
     says what the original's end condition was. Then rewrite the game code that walked the bytes, in your object files, to walk
     the typed records, with exactly the same behaviour.
   - Game code that stores an original address in object state (a text place, a list place) stores an index instead. For
     example, a banner keeps its text number and the glyph count it already has.
   - Values decoded from video addresses (`TileWord`, `MapPlace`) are fine as they are: they are tile numbers and map places.
4. **Readers keep their names and signatures**, except where rule 3 changes a return type. The game's behaviour must be exactly
   the original's for every index the domain allows. Read back every reader against the old one in `read/data/` as soon as you
   write it.
5. **Write only your own files:**
   - `tools/tablegen/gen_<yours>.c`
   - `src/data/<yours>_data.h`
   - the `src/data/<yours>_tables.c/.h` you were given
   - the `src/object/` files that call your readers (listed in your brief)

   Nothing else: no CMake, no shared headers, no other stage's files, no `gen/` files other than your own outputs, no commits. If
   you need a change in a shared file, stop and report it.
6. **Checking your work, with no game builds or runs** (the shared build folders are someone else's):
   - Build and run the generator for your units only. From `native/rondo`:

     ```
     cc -std=gnu11 -Wall -Wextra -Werror -O1 -I tools/tablegen -I tools/tablegen/read -I ../../../nativepce/include tools/tablegen/*.c tools/tablegen/read/data/*.c -o /tmp/tg_<yours> && /tmp/tg_<yours> assets gen <unit names>
     ```

     Other agents' generator files may be half-written. If their errors stop your build, compile with only `tablegen.c`, your own
     `gen_*.c` and `read/data/*.c`.
   - Syntax-check each file you touched, with no warnings allowed:

     ```
     cc -fsyntax-only -std=gnu11 -Wall -Wextra -Werror -I src -I ../../../nativepce/include FILE
     ```

     Do this for each file you changed, including `gen/<yours>.c`.
   - No game runs, no tests, no recordings.
7. **No guessing and no trial and error.** If analysis cannot settle a domain or a format, stop on that table and report what is
   known and what is not. Do not ship a guess.

## Report

When done, report:
- the files written;
- each table whose domain came from caller analysis, with the reason in one line;
- every list table's reachable entries and how they were derived;
- every game-code change outside a plain `object_step_frames` → `object_play_list`;
- anything unresolved.
