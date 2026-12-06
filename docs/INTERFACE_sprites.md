# INTERFACE_sprites.md -- the sprite agent's routines for other agents' code

Owner: sprites agent (snes/native/sprites.s, tools/snes/native/sprites.py, snes/engine/obj_*). Read by: lists, scenes, stage-logic agents.
Rule (sprites_native.md): the sprite pass reads no PCE pattern number or VRAM word address at run time. Game code names a sprite cell by a
BUILD-TIME ROLE (a constant), never by an address. The role is resolved by the build to a dynamic slot (0-95) of the current profile.

Status words: LIVE = in the tree and linked now; NEW = contract fixed here, implemented by the sprites agent in step 4; GONE = deleted at step 4.

## 1. Naming a cell
- `build/snes/native/sprites/sprites_roles.inc` (NEW, generated; `.include` it): `SPRROLE_<name> = n`, one per cell the original's code addresses by a
  PCE VRAM address (tally board, banner, HUD digits, bar, gauge, text lines, letters, item copy, ...). The name is made from the original address at
  BUILD (e.g. `SPRROLE_C5000` for the cell at $5000); the number is only an id. Game code writes `lda #SPRROLE_x`.
- `SprSlotOf` (NEW) A = role -> A = slot in the current profile, `$FF` when the profile has no such cell (callers skip then, as the original draws
  nothing to a cell nobody displays). Slots of the HUD group are the same in every stage profile (format_sprites.md 2).
- Every effect below takes a SLOT in A (as today). `SprFadeSlots*`, `SprT_*`, `SprDeathSlot` etc. stay build tables of slots.

## 2. Effects that exist (LIVE; contracts in format_sprites.md 4 unchanged)
SprShift, SprAndPhase, SprAnd4Mask, SprAnd4Col, SprAndWord, SprHudRow, SprHealthSet/Clear, SprGaugeSet/Clear, SprFadeCell (faster since 2026-12-05;
same contract), SprClearCell, SprStoreCell, SprOrCell, SprOrGlyph, SprCopyRow4, SprDeathRows4, SprProfileLoad.
Call sites: `ErodePattern<id>` -> `SprErodePattern<id>`, `DissolveStep*` -> `SprDissolveStep*` (name change only); HUD digits call `SprHudRow`.

## 3. What replaces the ObjVram* family (NEW; GONE = ObjVramWriteWord, ObjVramReadWord, ObjVramWriteCell, ObjVramClearCells, ObjVramPatternPlace, ObjCopyVram)
All: SA-1, M=X=8 on entry, `CALL name`, X/Y kept, zTemp00-05 kept unless a result is stated. Marks the cell dirty (the pass resends it).
| routine | in | does | replaces |
|---|---|---|---|
| `SprSlotOf` | A role | A slot or $FF | (new) |
| `SprPatch` | A slot, X byte 0-127 (SNES cell form), zTemp00 keep-mask, zTemp01 or-value | cell[X] = (cell[X] & keep) \| or | ObjVramWriteWord / the tally's and banner's word writes (the build gives the byte offset: `SprWordOff[word]` or `+32`) |
| `SprPatchWord` | A slot, X word 0-63 of the original's cell order, zTemp00 left byte, zTemp01 right byte | both bytes of the original's word (offset made by the table, not by the caller) | ObjVramWriteWord of one word |
| `SprGetWord` | A slot, X word 0-63 | zTemp00 left byte, zTemp01 right byte | ObjVramReadWord |
| `SprStoreCell` (LIVE) | A slot, zTemp00-02 far ptr to the 128-byte SNES image | whole cell | ObjVramWriteCell (the image is made at build in SNES form; no PCE 64-word images in ROM for it) |
| `SprClearCell` (LIVE) | A slot | zero | ObjVramClearCells (call per slot; `SprClearRun` NEW: A first slot, X count) |
| `SprCopyCell` | A destination slot, X source slot | 128-byte copy | Maria's item copy ($6F00 -> $6C00), ObjCopyVram's whole-cell copies |
| `SprCopyRow4` (LIVE) | A slot, X row, zTemp00-02 image | the letter row | Richter/Maria letter steps |
| `SprOrGlyph` (LIVE) | A slot, zTemp00-01 glyph number | OR the glyph in | scene text (Scene58/5A TextDrawGlyph) |

Tally board, banner, scene text lines and the continue letters: use `SprSlotOf`(role) then these. Roles for them are made from the original's
addresses ($5000/$5400/$5D80, $0C00, $7000-$7BFF lines, $6E00 letters, $6F00/$6C00 item copy) by sprites.py at build.

## 4. Lists (lists agent)
List data names (logical cell, content id) pairs (NEW format, sprites_native.md); the list's cell column is a BUILD-assigned dense logical index of the
current profile. `ObjLoadList` keeps its call (A/zTemp list pointer) but its table format changes at step 3; the generator emits both sides, so lists
only need to keep calling `ObjLoadList`. A copy-list kind-3 entry becomes `SprCopyCell` with slots from the list generator (no word addresses).

## 5. What the sprites agent will change in other agents' files (shared edits, listed at the end)
Only call names and arguments at: tally_*, bg_map_core.s (ObjVram* uses), menu_scene.s / menu_continue.s (text, letters), hud_digits.s (mine),
game call sites `Dissolve*/Erode*`. I will make those edits myself as small additive/rename edits unless the owning agent prefers to; tell me in
NOTES or by editing this file.

## 6. Dates
2026-12-05 written. SprFadeCell speed-up is LIVE. Everything marked NEW follows in step 4 of the sprites plan.
