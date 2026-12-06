# INTERFACE_lists: what the lists and background-map layer gives, and what it needs from the sprite subsystem

Owner: lists (snes/engine/vlist*.s, bg_map*.s, bg_map_site.s, tools/snes/native/lists.py). Read by: sprites, rooms, scenes.

## 1. Given (native, build-time data)
- `VlRunList` (vlist_run.s; also `VramListFromIndex` and every `VramListFromTable*` alias in bg_load_alias.s): A = a plain list number. It runs the scene picture's list
  (ScenePicList), sends the sprite patterns to the sprite subsystem (ObjLoadList), then runs the loaded room's build-time program for that number (tile DMA records
  from PAGED tile units, map words through RoomMapPut). Numbers are indexes into the room's list record (RN_LISTS); no PC Engine list pointer exists at run time.
- Copy lists (kind 3) are the same programs with HOLD / LOAD / RESTART, stepped by `RunListChannel*` from `FrameRunListChannels`, on the original's timing.
- Map writes by the game's objects (a broken block, a column of the ripple floor, the hit countdown's cells, the swing's strips, the stage-4 sound/tile frame write):
  `bg_map_site.s`. Each site is a build-time table in the room's site image (`lists.site_image`), looked up by a plain index; the entry is an SNES map word plus the
  game's own collision word, written by RoomMapPut.
- Collision stays the game's own form beside the display map (TerrainMap), as ruling 2.

## 2. Taken from the sprite subsystem (existing, used by the call sites)
SprHealthSet / SprHealthClear (A = level), SprGaugeSet / SprGaugeClear (A = value), SprAndWord, SprFadeCell, SprAnd4Col, SprDeathRows4, SprHudRow, SprFlashSlot /
SprFadeSlotsRC / SprFadeCols tables. The census overlay copies of the stage frame (stage_census.s, stage_b_census.s, stage_c_census.s, stage_programs_census_b.s and _c.s)
now call the same routines as stage_tick.s / stage_gauge.s / stage_boss_flash.s / stage_ending.s (no PC Engine address is formed in any of them).

## 3. Tally, banner, Maria (done natively) and what is left
- Tally board (tally_draw.s): the game names a BOARD CELL 0-35 (0-13, 14-25, 26-35 = the three runs), a plane and rows; no PC Engine address is formed. `TcBind(A = board cell)` /
  `TcBindKey(A = key)` bind the cell through obj2's `Obj2DynBind` (key = obj2's own directory index: $140+i, $150+i, $176+i) and mark it dirty; bytes go to the SNES cell's
  offsets (`TcOff`). `ClearVramBlocks12CF` / `StageClearWords*` now take X = FIRST BOARD CELL (0 / 14 / 26; 15 and 19 the tens digits), not an address; all callers changed.
  `SetVramAddresses`, `SetVramWriteAddress12CF`, `MariaCopyVramWord` and their aliases are deleted.
- Banner (tally_banner.s): keys $30-$3F (`TallyBannerKeys`, built by tally_build.py), `TcBindKey` + `TcClearKeys`. Needs from obj2 (sprites-owned, one additive line in obj2_dyn.s):
  `.export Obj2DynBind, Obj2MarkDirty`. REQUEST to sprites: expose the tally/banner cells by role (SprSlotOf) so the key index is not obj2's directory number.
- Maria item 4: already `SprCopyRowSlot` (maria_item4.s); MariaCopyVramWord had no caller.
- StageBarErase3CD: native, by sprite slot (SprFlashSlot) with its own step OBJ_WORK_C+69; StageBossBarFlash152D calls it (the 152D program is never loaded).
- Dropped as dead/debug: StageDigitAddress*, Select* / Vec Select* VDC stubs, CopyWordsToVdc, StageMarkCell3CD / FillMarkedTileVdc026F (a debug dump of the collision page: not drawn).

## 4. NOT DONE
- `ListChannelVramCopy` (vlist_run.s, front_end_copies.s kinds 2/3 of RunListChannel0111) STAYS. Removing it was tried: the build passed but the newgame script then stuck at
  the NAME ENTRY screen (shots u01-u50 identical); restoring it boots to Stage 0 again (b3/sh.png). Why the copy is needed there is not analysed; it still goes by original
  address through ObjCopyVram.
- Stage 7 water: BgfxRows0BFF -> RoomFxRows is the rooms layer's; not compared with the PCE.
