# bg_pal (colours): what it translates at run time, and the native form

Written from code only (nothing built, nothing run). Paths are relative to the repository root. "core" = snes/engine/bg_pal_core.s. "orig" = asm/rondo.
Every claim carries a file:line. Where I could not settle something it says so (section 5).

Summary of the finding: the colour VALUES are already SNES words (made at build time, tools/snes/logic/colourconv.py; snes/engine/bg_pal_NOTES.txt:9-12). What is still run-time translation is the colour PLACE: the game's lists name a colour by the original's colour number (palette * 16 + entry, +$100 for sprites), and the engine turns that number into CGRAM places on every write, through a per-context map (core:1825 PalPut, core:2003 BgMapPut, core:1882 BgMapFirst, core:1480/1517 MapBuild) and, for sprites, through a per-frame palette assignment (snes/engine/obj_pal.s:33). That is the PC Engine colour memory (512 entries, 16 palettes) kept as a logical layer over CGRAM. The MODE3 path even keeps a literal mirror of the PC Engine's colour memory (BgPalOrig, snes/engine/room_m3.s:14). All of that goes.

## 1. What it translates at run time

Input form everywhere: a "colour number" 0-511 (bit 8 set = sprite colour; 0-255 background = original palette P * 16 + entry E) in zTemp08/zTemp09 or in Y; the colour itself is already a BGR555 word (zTemp0A/0B, A, or SNES words in a block). No 9-bit GRB value reaches run time (bg_pal_NOTES.txt:9-12; the nine-bit to SNES conversion is the build's, COLOUR_NATIVE.md:42-52).

### 1.1 The core translation (the one thing to remove)
| Routine | file:line | Input (PCE form) | Output (SNES form) |
|---|---|---|---|
| PalPut | core:1825 | colour number Y (0-511), SNES word A | background (<$100): BgMapPut core:2003 puts the word at EVERY CGRAM place the context's map gives that number; sprite: ObjPalWork[P*16+E] (bg_pal.inc:16) then SpritePut core:2127 |
| PutNext | core:1811 | SNES word A, BgPalNo (a counter of colour numbers) | PalPut at BgPalNo, then BgPalNo+1 (the VCE's auto-increment, kept as a counter) |
| ColourGet | core:1851 | colour number Y | background: the word at the FIRST place of the map (BgMapFirst core:1882), 0 if the number is drawn nowhere; sprite: ObjPalWork. In MODE3: BgPalOrig[Y] (core:1855-1862) |
| BgMapFirst / BgMapPut | core:1882 / core:2003 | colour number | the CGRAM place(s): by menu table (BgPalMenuPal, bg_pal.inc:68-69), by room map BgPalMap (bg_pal.inc:20-26), by scene map BgPalPalMap (mode 2), by identity (mode 0/4: palette P 0-7 = SNES palette P) |
| PutBgCg | core:2106 | CGRAM index, BgPalS | compares with EngCgram, stores, marks the 16-colour palette dirty (PalMarkPal core:2210 -> PalDirty, snes/engine/kernel_sa1_queue.s:190) |
| SpritePut | core:2127 | sprite colour number | sets BgPalObjChg, and when obj_pal has a slot for P and a drawn cell uses the colour, writes CGRAM 128 + 16*slot + E; then the HUD copies (BgPalHud, core:2160-2200) |
| PalMarkPal / BgPalFlush | core:2210 / core:1219 | palette 0-15 | PalDirty request; refused ones kept in BgPalPend |
| MarkAllBg, SpritesChanged, HudCopies, HudApply | core:1971, 1987, 1737, 1771 | none / HUD pair table | re-mark all 8 BG palettes; tell obj_ and the HUD that all sprite colours changed; copy sprite colours (ObjPalWork) onto the HUD's BG palettes 7/6/5 |

### 1.2 The map builders (decide which CGRAM places a colour number means, at run time)
| Routine | file:line | What |
|---|---|---|
| BgPalRoomEnter | core:1268 | Makes BgPalMap from bg_load's room map BgRoom+BgrPceToSnes (the room converter's "mixed packing"); in MODE3 it only sets BgPalMapOn=1 (core:1273-1278) because room_m3.s builds the map as the room's words are met |
| MapBuild | core:1480 (non-MODE3) / core:1517 (MODE3 per-entry words) | expands the map blob into BgPalMap |
| MapSnap / MapRelay | core:1423 / core:1453 | camera-region change of map: reads each entry's colour through the old map, writes it through the new (4 rooms, room2_region.s) |
| BgPalMapSet / BgPalMapPalettes / BgPalMapIdentity | core:1364 / 1384 / 1414 | install a scene's map (blob), palette-to-palette table (16 bytes, the menu's mvPalMap), or identity |
| RmEntry (MODE3) | snes/engine/room_m3.s ~270-310 | hands out CGRAM entries 1-127, then 128+16p, then 128+16p+1..15 AS THE ROOM'S WORDS ARE MET (MODE3_NOTES.txt:7.1); writes BgPalMap[e] and copies BgPalOrig[e] into EngCgram (room_m3.s:294-300) |
| BgPalOrig | room_m3.s:14 | 256 words: "the colour the original last wrote to background entry e, whatever the map" = a mirror of the PCE background colour memory, written by PalPut in MODE3 (core:1832-1840), read by ColourGet (core:1855) |

### 1.3 The game's colour routines (called by converted code)
All take the colour number in zTemp08/09 (low / bit 0 of high = sprite) and go through PalPut/ColourGet.
| Routine | core:line | Original it replaces | What it does |
|---|---|---|---|
| ColourSet | 213 | EffectColour* "four stores to the VCE" (orig menu/effect_slots_b.s:8-45, kind 4) | one colour number <- one SNES word |
| ColourReadPalette / ColourWritePalette | 193 / 203 | the TAI/TIA of 16 colours (orig effect_slots_b.s:~95,~123: `tai VCE_DATA_LO,SavedColoursLo,$0020`) | 16 colour numbers <-> SavedColoursLo, each via ColourGet / PutNext (macros READ16 core:60, WRITE16 core:83) |
| ColourReadPaletteWork / ColourWritePaletteWork | 227 / 239 | TitlePaletteRotate's TAI/TIA (orig menu/title.s:217-245) | same, into PaletteWork |
| ColourReadSlotPalette / ColourWriteSlotPalette | 250 / 259 | the 8-slot programs' buffer at ScriptSlotKind+64 | same |
| ColourFadeBuffer / ColourFadeSlotBuffer | 290 / 299 | the per-field "dec" loop of EffectFade* (orig effect_slots_b.s:91-123; 3-bit fields: `and #$07 / dec`, `and #$38 / sbc #$08`, `and #$E0 / sbc #$20`) | each 5-bit channel -> the SNES level of the original's level one lower, by table ShadeTab row 1 (MAPWORD core:102) |
| ColourShadeWord / ColourShadeBlock | 311 / 347 | EffectShade* (kind 3; orig menu/effect_slots_census.s:2594-2700: amounts 7-count, x8, x32 subtracted per field, floor 0) | shade a word / a whole packed block and PalPut each colour (fast path by rows when the context's place rule is one of 4 fixed kinds, core:422-477) |
| ColourLoadBlock | 359 | the colour loop of LoadPackedPalette (orig system/vram_update.s:1379-1425: 9 bytes a row = a byte of ninth bits + 8 low bytes) | a block (count byte + rows of 8 SNES words) PalPut at consecutive colour numbers |
| LoadPackedPalette, B, C, 14E1, 1531 | 920-969 (entries 930-938) | LoadPackedPalette 0251:4BF, B 00C5:580, C 0111:4CE (orig vram_update.s:1379, 1426, 1471) | reads list entry (first colour number, block pointer), calls ColourLoadBlock |
| ColourSaveBackground / Sprites, ColourRestoreBackground / Sprites | 763 / 779 / 795 / 812 | kind 5 flash's TAI/TIA of 256 BG + 128 sprite colours (orig effect_slots_census.s:2837-2960, `tai VCE_DATA_LO,SavedBackground1A31,$0200`) | copy EngCgram 0-127 and ObjPalWork 128-255 to/from BgPalFlashBg/Spr; restore marks all BG palettes (MarkAllBg) |
| ColourSaveAll / ColourRestoreAll | 831 / 857 | kinds 6 / 7 (VceSaveAllColours / VceRestoreAllColours) | EngCgram 0-127 + ObjPalWork 0-255 <-> PalSaveBg/PalSaveSpr (bg_pal.inc:94-96) |
| ColourFadeSaved | 886 | FileMenuLeaveStep's fade (orig menu/file_menu.s:2176) and ContinueFade (orig menu/continue_screen.s:663; excludes $B2A0-$B2BF) | one step down of the 768 saved bytes; A=1 skips sprite palette 5 (PalSaveSpr+$A0-$BF) |
| TitleCycleColours | 732 | TitleCycle 00C1:111 (orig menu/title.s:131-166) | reads colour 0 (ColourGet), one level up per channel (UpTab), PalPut to colours 0, $10, $20 |
| BiosExColorcmd / OldCardPalettes | 995 / 1025 | System Card colour command E0E4 | writes old-card tables (256 SNES words each, build-made) from colour 0 and $100 through PutNext |
| FrameEffectStep | 1079 | FrameInterrupt's first call = OverlayEntry1 of the overlay in bank $6C (RunScriptSlotsByPause orig system/stage_script_slots.s:7) | checks menu/map state, calls BgPalRoomEnter every frame (core:1090-1096), runs the overlay's EffectStep by BgPalCtx (table core:1109), then BgPalFlush |
| BgPalSetVideoOverlay | 1178 | n/a (engine) | picks BgPalCtx from the overlay's disc sector (table core:1129-1170) |
| BgPalHudInit / HudExtra / HudOff | 1656 / 1699 / 1723 | n/a (engine) | HUD's BG palettes 7/4/5/6 copy chosen sprite colours (BgPalHud pairs); MODE3: all do nothing (core:1657-1664, 1704-1708) |

### 1.4 Sprite palette assignment (obj_pal.s, 450 lines)
ObjPalAssign (snes/engine/obj_pal.s:33) runs EVERY FRAME: for each of the original's 16 sprite palettes P that the frame's draw list uses (ObjPalUsed, the cells' colour masks, obj_pal.s:44-89) it picks an OBJ palette 0-7 (the one held a frame ago if colours still agree, else the first that agrees at every shared index, else the least-disagreeing; counter ObjPalOver, obj_pal.s:140-250), writes P's colours from ObjPalWork into EngCgram+$100 (ObjPalWrite, obj_pal.s:380), and sends changed OBJ palettes via PalDirty (obj_pal.s:281). Output ObjPalSlot[P] is read by bg_pal (SpritePut core:2127) and bg_raster (ObjPalSlotOf, obj_pal.s:20). This is a run-time translation from the original's 16 sprite palettes to the 8 SNES OBJ palettes.

## 2. Call sites (259 in total; counted by grep of CALL/JUMP to the names above, excluding the engine's own internal calls and bg_raster_main.s:564 `ColourTrue`, an unrelated routine of that name)

### 2.1 Game code (251)
| File | Count | Routines (value form: colour number in zTemp08/09 from a list, SNES word in zTemp0A/0B or a block of SNES words) |
|---|---|---|
| snes/game/effect_slots_census.s | 129 | the 11 census overlays' copies (0441 0651 1231 1845 1A31 1AA0 1B91 1C2F 1CF1 1DDA 25F7; 107 `@original` routines). Per overlay: ColourSet (lines 391 800 1209 1618 2027 2462 2871 3306 3715 4150 4559); ColourReadPalette (272 681 1090 1499 1908 2343 2752 3187 3596 4031 4440), ColourFadeBuffer (273 682 ... 4441), ColourWritePalette (22 sites: 275 461 684 870 1093 1279 1502 1688 1911 2123 2346 2532 2755 2967 3190 3376 3599 3811 4034 4220 4443 4655); ColourShadeBlock (11: 341 750 1159 1568 1977 2412 2821 3256 3665 4100 4509); ColourSaveBackground (414 823 ...), ColourSaveSprites (415 ...), ColourRestoreBackground (476 ...), ColourRestoreSprites (477 ...) (11 each); ColourSaveAll (2041 2885 3729 4573), ColourRestoreAll (2054 2898 3742 4586); LoadPackedPaletteB (7: 184 593 1002 1411 2255 3099 3943), LoadPackedPalette (4: 1820 2664 3508 4352) |
| snes/game/effect_slots_census_b.s | 43 | overlays 00C5 0111 14E1 1531 1551 (39 `@original`): ColourSet (386 627 1022 1386 1499), ColourWriteSlotPalette (913 1088 1277 1452), ColourReadSlotPalette (910 1274), ColourFadeSlotBuffer (911 1275), ColourShadeBlock (340 581 974 1338), ColourSaveBackground/Sprites (427/428 668/669 1041/1042 1405/1406), ColourRestoreBackground/Sprites (487/488 728/729 1103/1104), ColourSaveAll (399 640), ColourRestoreAll (411 652), ColourWritePalette (279 474 715), ColourReadPalette 276, ColourFadeBuffer 277, LoadPackedPaletteB 194, LoadPackedPalette14E1 839, LoadPackedPalette1531 1214 |
| snes/game/effect_slots_b.s | 56 | 28 EffectFade*/EffectColour* copies (stage/scene overlays): ColourReadPalette (165 271 377 483 589 695 801 907 1013 1076 1139 1202 1265 1328), ColourFadeBuffer (166 ... 1329), ColourWritePalette (168 ... 1331), ColourSet (105 211 317 423 529 635 741 847 953 1374 1417 1460 1503 1546) |
| snes/game/effects_unrun.s | 12 | EndingEffectFadeA-D: Read 74 149 224 299, Fade 75 150 225 300, Write 77 152 227 302 |
| snes/game/ending.s | 4 | LoadPackedPalette :95; ColourReadPalette :2018, ColourFadeBuffer :2019, ColourWritePalette :2021 (EndingEffectFade, orig menu/ending.s:1801) |
| snes/game/title.s | 3 | TitleCycleColours :168; ColourReadPaletteWork :228, ColourWritePaletteWork :247 (TitlePaletteRotate) |
| snes/game/file_menu.s | 1 | ColourFadeSaved :2540 (A 0) |
| snes/game/stage_programs_census_d.s | 2 | ColourRestoreBackground :812, ColourRestoreSprites :813 (EffectRestoreColours1531, orig system/stage_programs_census.s:1953) |
| snes/game/old_card.s | 1 | JUMP BiosExColorcmd :567 |

Sums: 129+43+56+12+4+3+1+2+1 = 251. By routine: ColourWritePalette 44, ColourReadPalette 31, ColourFadeBuffer 31, ColourSet 30, ColourShadeBlock 15.

### 2.2 Engine (8)
| File:line | Routine |
|---|---|
| snes/engine/kernel_sa1_frame.s:91 | FrameEffectStep, once a frame |
| snes/engine/kernel_sa1_frame.s:294 | BgPalHudInit (stage profiles) |
| snes/engine/kernel_sa1_frame.s:333 | BgPalSetVideoOverlay (A, X = the overlay's disc sector) |
| snes/engine/hud2_frame.s:219 | BgPalHudExtra (A = pair count) |
| snes/engine/bg_load_room.s:240 | BgPalRoomEnter (after BgLoadRoom) |
| snes/engine/scenepic_core.s:1036 | BgPalMapPalettes (16-byte palette-to-palette table, also copied to mvPalMap at :1020-1030) |
| snes/engine/scenepic_core.s:1039 | BgPalMapSet (blob scene map) |
| snes/engine/menu_continue.s:194 | ColourFadeSaved (A 1) |

Never called anywhere (dead entry points as far as grep shows): BgPalMapIdentity, BgPalHudOff, BgPalSetEffectStep, ColourShadeWord (only inside core), ColourLoadBlock from outside core (only via LoadPackedPalette core:969).

### 2.3 Other users of the layer's state (not calls)
- engine/room_m3.s:14, 294-310: BgPalOrig / BgPalMap / EngCgram written per room entry.
- engine/bg_load_room.s:563-590: the room's start colours (RR_PAL) MSU-fetched into EngCgram (non-MODE3).
- engine/bg_map_core.s:2224-2231 ResetGameState: EngCgram[0], [$100] zeroed (orig system/video.s:161-179); native already.
- engine/bg_raster_main.s:118 (PalDirty of flattened OBJ palette), :640 (ColourTrue reads EngCgram+$100); orig raster.s:512-580 RasterEffect8 writes VCE directly; native already (HDMA, bg_raster).
- engine/hud_frame.s:331, hud2_frame.s:126, 529-531: HUD palettes written straight to EngCgram; native already.
- engine/kernel_scpu_nmi.s:172-190 SendCgram: DMA of each dirty 16-colour palette EngCgram -> CGRAM; native.
- engine/engine.inc:42 (EngCgDirty), :79 (EngCgram), :172 (PalSaveArea).

## 3. The native form

Rule: the game code writes SNES BGR555 words to CGRAM indices that are decided at build time. No colour number is looked up at run time; no map; no PalPut/PutNext/ColourGet/BgMapPut; no mirror of PC Engine colour memory; no per-frame OBJ palette assignment. CGRAM (EngCgram, sent by SendCgram, kernel_scpu_nmi.s:172) is the only colour memory. This departs from what exists now (bg_pal_NOTES.txt:17-32, COLOUR_NATIVE.md:9-18 and MODE3_NOTES.txt 7.1 are all run-time place translation); it follows the owner's ruling given in the task.

### 3.1 Where the PC Engine palette numbers go (build time)
Per context (a stage, a room, a scene, the HUD) the build decides, once, which CGRAM index each original colour (P*16+E) used in that context is. Existing build-time pieces to reuse: room converter's pce_to_snes (tools/snes/assets/room.py), bg_pal_build.py palette_map (tools/snes/engine/bg_pal_build.py:43-55), scenepic_build.py's palette tables, hud_build.py / hud2_build.py. The change is where the result is used: it is baked into the DATA the game code reads, not looked up on each write.
- Background: MODE3's 8bpp playfield means the pixel IS the CGRAM entry (MODE3_NOTES.txt:7-13), so the index is a property of the room's tile data and of the lists. Measured: one CGRAM entry per original entry fits every room (most 173 distinct entries, MODE3_NOTES.txt:7). Scenes stay mode 1 at 4bpp: the original's palette P maps to a fixed SNES palette 0-7 per scene (scenepic's table; menu's mvPalMap), the entry keeps its position.
- Sprites: per stage/scene the build assigns each original sprite palette P that the cells use a FIXED OBJ palette (CGRAM 128 + 16*k, k 0-7) and builds the sprite cell/OAM attribute with that k (obj_pal.s's ObjPalCompat rule, :308, used at build time instead of per frame: P may share k only where the colours at the indices both use are equal for the whole time the script's lists write them). The sprite colour numbers $100+16P+E in lists become CGRAM 128+16k+E.
- HUD: MODE3 already draws it as sprites with obj_'s palettes (MODE3_NOTES.txt:5 item 5; core:1657): the BgPalHud pair copies (core:1737, 1771, bg_pal.inc:42-46) are not needed.

### 3.2 How the lists carry native indices (the one open design point; see 5)
The lists the effects walk (EffectList/Fade/Shade/Colour/Flash lists, orig effect_slots_census.s:2388-2960; overlay header cells) name colours by the original's number. Native: the list bytes the converted routines read are CGRAM indices (a word or byte), emitted by the build (tools/snes/logic/overlaycells.py Reloc.colour / Reloc.block already rewrite these cells' colour words, COLOUR_NATIVE.md:48-52; extend to the index). Two ways, depending on a measurement I have not made:
 A. a stage-wide fixed index for each original entry the stage's scripts and rooms use (then a list is one table per stage, the same in every room; carries fade/flash state across rooms naturally, which the original's colour chip did, bg_pal_NOTES.txt:68-70 item 3); needs the union per stage to fit CGRAM 1-255 with the sprite groups.
 B. per-room lists (the build emits the list data per room and the script slot picks the room's copy by room id, a data index, not a colour translation). COLOUR_NATIVE.md:15-17 rejected this for size ("438 rooms of data"); the list data size was not measured.
No run-time table from number to place in either.

### 3.3 Each mechanism, native (original routine in brackets)
1. Kind 4, one colour (EffectColour*, orig effect_slots_b.s:8-45): row = (CGRAM index, BGR555 word) from the build; code stores the word in EngCgram[index] and sets that palette's EngCgDirty bit through PalDirty (kernel_sa1_queue.s:190). 4 bytes per row as now, just the index form. Replaces ColourSet (core:213), 30 call sites.
2. Kind 1 palette loads (LoadPackedPalette orig vram_update.s:1379-1425): list entry = (CGRAM start index, pointer); block built as (count, SNES words) already (core:920-969). Native code copies the block into EngCgram[start...] (or DMA to CGRAM in vblank for large loads) and marks the palettes. The build splits a block where the original's numbers cross places that are not consecutive CGRAM entries in that context. Removes PutNext/ColourLoadBlock's per-colour PalPut and also the late-frame problem in snes/ISSUES.md:9 (the slow per-colour path is taken only because of the map).
3. Kind 2 fade, 8 rounds one step down of named palettes (EffectFade*, orig effect_slots_census.s:2486; ending.s:1801): read the named 16 CGRAM words, step each channel down one level, write back. The step is a table lookup on SNES 5-bit levels (ShadeTab row 1, tools/snes/engine/bg_pal_build.py:73-83: levels 0 4 9 13 18 22 27 31 of the original's 3-bit levels); this is colour arithmetic on SNES values, not a translation of a PCE value, and stays. If a list names every palette of the screen (not settled, see 5), SNES hardware does it natively instead: master brightness (INIDISP) stepped per round, or CGADSUB colour-math subtract, written by the NMI/HDMA, with no CGRAM writes.
4. Kind 3 shade, growing darkening of a block (EffectShade*, orig :2594): the rounds are fixed (7 - round) and the blocks are static data, so the build can emit the 8 shaded versions of each block (SNES words) and the code copies version k into CGRAM; or keep the SNES-level subtract (ShadeTab row k) per word on the CGRAM index. No map either way (core:347-477 fast paths exist only because of the map).
5. Kind 5 flash (EffectFlash*, orig :2837-2960): save the real CGRAM shadow (EngCgram 0-255 as now, core:763-812), each round fill each named palette (16 words) with the round's one flat colour from a build-made table (orig FlashColours*, already SNES words per COLOUR_NATIVE.md:55), after 16 rounds restore. Fixed indices; no BgPalObjChg. A flat fill of whole palettes is not an additive effect, so CGADSUB colour math does not reproduce it; EngCgram writes (or an HDMA of CGRAM data during the frame) do.
6. Kinds 6/7, save/restore all, and the file menu's and continue screen's fade (orig file_menu.s:2176, continue_screen.s:663): save = copy of EngCgram (all 256 words, one block now); the whole-screen fade-out 9 steps of 4 frames = INIDISP master brightness 15 -> 0 stepped in the NMI, which makes the save/restore and the 768-byte PalSave area unnecessary for the file menu (it fades all 512 colours, orig file_menu.s:2176 header). The continue screen fades everything except one sprite palette ($B2A0-$B2BF, orig continue_screen.s:663 header): brightness cannot exclude a palette, so that one stays a per-word SNES-level step over the named palettes (ShadeTab) with the excluded palette's CGRAM index fixed by the build.
7. Title colour cycle (TitleCycle, orig title.s:131-166: colour 0 += $49 each 4th frame, 7 steps, copied to colours $10, $20): colour 0 is the backdrop = CGRAM 0 (core:2015-2020 BgMapPut). Native: a build-made table of the 8 BGR555 values (level k of 0-7 in all channels, from colourconv); the step number zWaitTimer4>>2 indexes it; the code writes CGRAM 0. Colours $10/$20 are entry 0 of palettes 1/2, never drawn (core:1882-1889), so they are not written. Removes ColourGet and UpTab arithmetic; the stop test becomes the step counter (the original's stop is the low three bits of the colour all set = step 7).
8. TitlePaletteRotate (orig title.s:217-245): rotate 16 words of EngCgram at the scene's fixed index (the title scene's palette index); PaletteWork = a buffer in RAM.
9. Old card colour command (BiosExColorcmd core:995): tables are SNES words already; copy to CGRAM 0 and 128 directly instead of PutNext.
10. Raster colour effects 8, 14, 23, 25, 29 (orig raster.s:512-580): already HDMA/CGRAM-shadow (bg_raster_main.s:118, 640); they read the OBJ palette slot (RS_CSLOT) from ObjPalSlot: with fixed OBJ palettes that is a build constant per scene.
11. ResetGameState colours 0/$100 black (orig video.s:161-179): already native (bg_map_core.s:2224).
12. FrameEffectStep (core:1079): keeps only what the original's FrameInterrupt does: run the overlay's EffectStep (by BgPalCtx / sector, core:1109-1170) and let PalDirty send. Drop the BgPalRoomEnter call (core:1090-1096) and BgPalFlush's role stays only if PalDirty can refuse (kernel_sa1_queue.s:190).

### 3.4 What is deleted
BgPalMap, BgPalPalMap, BgPalMenuPal's role in colours, BgPalMapOn, BgPalPend (kept only for refused PalDirty), BgPalOrig, ObjPalWork as a 16-palette logical store, BgPalHud / HudCopies / HudApply, MapSnap/MapRelay/MapBuild/BgPalRoomEnter/BgPalMapSet/BgPalMapPalettes/BgPalMapIdentity, PalPut, PutNext, ColourGet, BgMapFirst, BgMapPut, SpritePut, the fast-path decision logic of ColourShadeBlock (core:420-477), RmEntry's colour allocation and BgPalMap writes (room_m3.s:270-310), and obj_pal.s's run-time assignment (ObjPalAssign), ObjPalSlot as a run-time table.

## 4. Dependencies
- bg_map / rooms: BgPalRoomEnter is called by bg_load_room.s:240 and every frame by FrameEffectStep; bg_load's room record carries the palette map (BgrPceToSnes, BgrRegion; bg_load.inc), made by tools/snes/assets/room.py + bg_load_build.py; room2_region.s moves the map at camera regions (4 rooms: MapSnap/MapRelay, core:1423-1470). MODE3: room_m3.s (RmEntry, BgPalOrig), bg_map_core.s (BgmXlat word cache uses the entry map to make 8bpp tiles, MODE3_NOTES.txt:7.2: tile pixels are BgPalMap[(word>>12)*16+index], so the room's tile data already depends on the CGRAM index decision). Native needs the room converter to emit tiles with final indices (build time) instead of RmEntry/RmXlat at run time.
- scenes: scenepic_core.s:1020-1039 (LoadPalettes) installs the scene's palette map; scenepic_build.py makes the table; menu_ (mvPalMap at $40:5010, bg_pal.inc:68-69) reads the same table; scenes stay mode 1 (MODE3_NOTES.txt:3). Native: the scene's picture tiles already carry final SNES palette bits at build time, so the install disappears.
- sprites: obj_pal.s (ObjPalAssign), obj_sprites.s (draw list, OD_DRAW flags), obj2 cells (cell colour masks ObjPalUsed from cell data; Obj2DynMask), ObjPalSlot read by bg_pal and bg_raster. Native moves the assignment to the build and into the OAM attribute.
- HUD: hud_/hud2_ (hud_frame.s:331, hud2_frame.s:126, 219, 529-531) and bg_pal's BgPalHud; in MODE3 the HUD is sprites (core:1657; snes/ISSUES.md:20), so only the non-MODE3 profile needs the pairs.
- kernel: kernel_sa1_frame.s:91, 294, 333; kernel_scpu_nmi.s:172-190 (SendCgram from EngCgram by EngCgDirty); kernel_sa1_queue.s:190 PalDirty (budget in the blank); kernel_sa1_start.s clears BW-RAM covering PalSaveArea.
- build: tools/snes/logic/colourconv.py, gamegen.py (`fmt=k`, `pal=1`), overlaycells.py (Reloc.colour / Reloc.block), gamedata.py (ending lists), bg_pal_build.py (oldcard, levels, hud), obj_build.py, scenepic_build.py, bg_load_build.py, hud_build.py, hud2_build.py (named in COLOUR_NATIVE.md:42-55).
- script slots / overlays: stage_script_slots (orig system/stage_script_slots.s:7-80) dispatches kinds by table ScriptKindSteps; the lists live in overlay header cells set at overlay load (kernel_sa1_frame.s:326-335 passes the sector).

## 5. Size, and what I could not settle

Size (lines): bg_pal_core.s 2,258; bg_pal.inc 94; bg_pal_NOTES.txt 79; COLOUR_NATIVE.md 61; obj_pal.s 450 (total 2,942). Plus the colour allocation in room_m3.s (~40 lines, :270-315) and MODE3 hooks in bg_map_core.s / bg_load_room.s (not counted, not read in full).
Call sites to change: 259 (251 game, 8 engine). By routine the game sites collapse to about 9 native operations (one-colour set, load block, fade palette, shade block, flash save/fill/restore, save-all/restore-all, title step, palette-work), so the converted code changes are mechanical: effect_slots_census.s 129, effect_slots_census_b.s 43, effect_slots_b.s 56, effects_unrun.s 12 (240 of the 251 game sites; 11+5+4 of those overlays are census/unrun copies, COLOUR_NATIVE.md:11), ending 4, title 3, others 4.
After the change the engine keeps roughly: SendCgram, PalDirty, a block copy, a fade-step, a shade-step; most of the 2,258 lines go (I would expect well under 500 left, but have not written it).

Not settled (no guess made):
1. Stage-wide fixed CGRAM index (3.2 A) versus per-room list copies (3.2 B): needs a measurement of the union of original colour entries used per stage (rooms + scripts' lists) and the size of the lists. Per-room maximum is 173 (MODE3_NOTES.txt:7); the per-stage union is not measured anywhere I read.
2. Whether every stage fits its sprite palettes into 8 fixed OBJ palettes: obj_pal.s counts disagreeing frames in ObjPalOver (:218-225) but no result is recorded. The room takes 8 - BgrObjRes OBJ palettes and BgrObjRes goes up as the room's colours need more entries (MODE3_NOTES.txt:3, 7.1); fixed assignment per stage needs the same measurement over the sprites' per-stage palette use and the colours the scripts write to them.
3. Whether any fade list (kind 2) or the file menu's kinds 6/7 fade names every palette of the visible screen, so that master brightness can replace per-palette arithmetic; and whether brightness-stepped INIDISP is exact enough compared with the original's 9 steps; the original steps 3-bit levels, ShadeTab gives the SNES level nearest each (bg_pal_build.py:73-83). Needs the lists' contents (disc data in overlay sectors).
4. The room's start colours at a door come from bg_load's "dumped play colours" (bg_pal_NOTES.txt:68-70 item 3), not from a disc list: where the original's VCE carries state across rooms (a fade, a flash, a script's colour set) there is no disc source yet; with option A the CGRAM carries the state exactly as the VCE did. I could not see the dump's provenance in tools.
5. Which effect overlays are reachable. COLOUR_NATIVE.md:11 calls 11 census overlays "unreachable"; the effects_unrun.s and `@unreachable` headers in orig menu/effect_slots_census.s:2388-2400 agree for sector 1A31; bg_pal_NOTES.txt:76-77 item 5 says the stage overlays' own copies are reached only if a converter's kind table names them. If only the reachable overlays are kept, the call-site count falls; I did not trace which ones.
6. snes/ISSUES.md items 3 and 4 (late-frame halt in ColourLoadBlock; 438 rooms exceed the BG palettes) are both consequences of the map layer; the fixed-index form removes the cause of item 3 but I did not check the SA-1 time of the native loads.
7. Which of the MODE3 hooks (room_m3.s, bg_map_core.s BgmXlat, bg_load_room.s) is working: ISSUES.md:16-21 says "not run". My reading is of the code only.
8. snes/engine/bg_pal_NOTES.txt:70-77 item 1 (the title's scene palette table corrupt after about frame 244) has a recorded code-only reading that the suspected cause does not hold; not resolved, and moot once scene palettes are fixed at build time.
