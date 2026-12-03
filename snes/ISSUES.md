# SNES port: open issues

Seen by Jeff running `build/snes/rondo.sfc` in ares v148 (2026-12-02). Logged, not yet investigated.

1. **Konami logo is wrong.** The logo screen does not look right. Not yet looked at.
2. **The opening cut scene does not play properly.** Not yet looked at.
3. **Halt: "LATE".** The halt screen reads: SA-1 at `92:D9BC`, in `ColourLoadBlock`, mode `02`, stage `00`, sub-mode `01`. "LATE" is the frame watchdog: the SA-1 had not finished its frame when the blank came. It was hit after the opening, in mode 2. Not yet looked at.
   Update 2026-12-02: this halt screen comes up and stays on screen through the opening cut scene and into the menu. Nothing gets past it: the game can't be played beyond the menu.
   Found by reading the code (nothing run): this is the late-frame tripwire (ENGINE.md section 7), not a wrong result. In mode 2 the attract demo plays Stage 0 with that room's palette map in force, so `ColourLoadBlock` sends every background colour through `PalPut` one at a time (its slow path) instead of by rows. A palette load of 128 to 256 colours then runs past the blank. Both halt addresses seen (`92:D9BC`, `92:A0E4`) fall inside it. Two ways to deal with it, Jeff's call: make room-map loads go by rows (performance work), or set `LATE_HALT = 0` in `engine.inc` so late frames are counted rather than halting.

Port items that need a ruling or a tool change (logged instead of done):

4. **438 rooms need more than the 4 background palettes the HUD leaves free** (ENGINE.md section 8 item 5; `snes/engine/room2_NOTES.txt` sections 2 and 5). 288 need more than 5, 96 more than 8. Such a room folds its extra palettes onto the 4 slots, so part of it shows wrong colours (the "OVER" lines in `build/snes/engine/bg_load/report.txt`). The HUD needs exactly 4 palettes (proved in room2_NOTES section 2). DECIDED by Jeff 2026-12-02: the playfield moves to Mode 3 BG1 (8 bits a pixel, a pixel is its CGRAM entry 1-255), the HUD is drawn as sprites as the original draws it, and one allocator hands all 256 CGRAM entries to background and sprites together. Basis: Rondo never shows more than 256 colours at a time (Jeff), and the SNES's 256 entries hold exactly that when shared (sprites need whole 16-entry groups at 128-255; entry 128+16p is never shown by a sprite). Work: the room converter (tools/snes/assets/room.py, room2_regions.py, tools/snes/engine/bg_load_build.py) makes 8-bit tiles with fixed entries; bg_load / bg_pal / obj_ / hud_ follow; VRAM layout per ENGINE.md.
   Progress 2026-12-02: the engine side is written behind `MODE3` in `engine.inc` (0 today, so the ROM still runs the mode 1 data). Done:
   - bg_load_room.s: mode 3, the new video memory layouts, the 512-byte palette image.
   - bg_pal: one map entry per colour.
   - obj_: sprite palettes below the room's groups, 15 colours each, priority remap.
   - The HUD as the original's sprites: the digit routine and the health bar / gauge writes go to the sprite cells through obj2, the BG2 HUD is off, and TM is BG1 + OBJ.
   Open, needed before `MODE3 = 1`:
   - The room converter writes MODE3 data (tools/: blocked by the hooks).
   - `BlendStageTileRows` (the HUD digit roll) reads `StageTileRows` at $C534 in the bank `MapStageBanks` maps. Which disc bank that is and how many rows it holds is not recorded (asm/rondo/include/ram.inc says the count is not known), so its Mode 3 form is not written.
   - The water and tile-set effects' tiles (bgfx, vlist) at 64 bytes: their tables are made under tools/.
5. **hud2_build.py builds 13 of the 14 item states.** Maria's frame 113 fits the 4 HUD palettes by the proof, but the builder's two-palette search leaves it out; it is drawn as a sprite instead, as the original does. Extending the search is a tools/ edit.

Emulators on this Mac:
- **ares** (`/Applications/ares.app`, v148): draws, runs SA-1, and finds `rondo.msu` beside the ROM. Use this one.
- **bsnes desktop** (`build/bsnes-app`, built from the pinned core): runs, but the window stays grey. macOS rejects its OpenGL texture.
- **OpenEmu**: does not load `rondo.msu`, so it halts with "NO MSU-1".
