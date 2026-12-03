; bg_load: the record formats of the stage data (snes/engine/bg_load_NOTES.txt section 1). Included by bg_load_*.s and by any file that reads them.
; BgRoom: the room now loaded, in BW-RAM bank $42 (256 bytes reserved $42:2400-$42:24FF); a copy of the room's ROM record with the loader's facts.

BgRoom          = $422400
BgrValid        = 0             ; byte  0 nothing loaded, 1 a room is loaded
BgrStage        = 1             ; byte  zStage
BgrStep         = 2             ; byte  zField82
BgrEntry        = 3             ; byte  zField83
BgrCharacter    = 4             ; byte
BgrProfile      = 5             ; byte  ENG_PROFILE_*
BgrPalettes     = 6             ; byte  BG palettes of the room (1-8, or more: the room does not fit, see NOTES)
BgrScreens      = 7             ; byte  screens in the room
BgrTiles        = 8             ; word  SNES tiles loaded (tile 0 blank)
BgrVramTiles    = 10            ; word  VRAM word address of the tiles
BgrVramMap      = 12            ; word  VRAM word address of the BG1 64 x 64 map
BgrPairs        = 14            ; word  entries in BgrXlat
BgrXlat         = 16            ; ptr3  ROM: BgrPairs x (PCE word, SNES word), sorted by the PCE word
BgrSnesScreens  = 19            ; ptr3  ROM: 128 x ptr3 by screen number: 1,024 SNES map words, or 0
BgrPceScreens   = 22            ; ptr3  ROM: 128 x ptr3 by screen number: 1,024 PCE words (stage-wide), or 0
BgrPaletteRom   = 25            ; ptr3  ROM: 16 x BgrPalettes SNES colours, loaded into EngCgram
BgrPceToSnes    = 28            ; ptr3  ROM: palette map (256 x offset word; at the offset: count, count x (snes palette << 4 | position))
BgrCameraMode   = 31            ; byte
BgrRaster       = 32            ; byte  the entry record's raster effect
BgrBeyond       = 33            ; byte  1: the room holds the record's rectangle plus one screen around it (the camera mode shows more)
BgrStreamBank   = 34            ; byte  the stage's object stream image's ROM bank (what LevelStreamBank is set to)
BgrStreamOff    = 35            ; byte  the overlay's stream bank offset byte
BgrObjRes       = 36            ; byte  MODE3: the sprite palettes (whole groups, 7 down) the room's colours take (MODE3_NOTES.txt section 3); obj_ uses 0 .. 7 - this
BgrStageRec     = 48            ; ptr3  the stage's record (below)
BgrRoomRec      = 51            ; ptr3  the room's ROM record
BgrTilesLen     = 54            ; word  bytes of tiles
BgrRegion       = 56            ; ptr3  ROM: the room's camera-region table (RR_REG), 0 = the room has one palette map (room2_region.s)
BgrRegionKey    = 59            ; word  the camera key the palette map in BgrPceToSnes was chosen for ($FFFF none)

; The room's ROM record (RoomRec, 39 bytes) as the build tool writes it (bg_load_build.py)
RR_TILES        = 0             ; ptr3  tiles (32 bytes each)
RR_TILES_LEN    = 3             ; word  bytes
RR_PAL          = 5             ; ptr3  colours
RR_NPAL         = 8             ; byte
RR_OBJRES       = 8             ; byte  MODE3: the same byte is the sprite groups the room takes (0-8); RR_PAL is then 512 bytes, CGRAM 0-255 (MODE3_NOTES.txt section 4)
RR_NSCREENS     = 9             ; byte
RR_XLAT         = 10            ; ptr3
RR_PAIRS        = 13            ; word
RR_SDIR         = 15            ; ptr3  SNES screen directory
RR_PDIR         = 18            ; ptr3  PCE screen directory
RR_MAP          = 21            ; ptr3  palette map
RR_CAM          = 24            ; byte
RR_RASTER       = 25            ; byte
RR_BEYOND       = 26            ; byte
RR_STAGE        = 27            ; ptr3  StageRec
RR_TILES_N      = 30            ; word  tiles
RR_REG          = 36            ; ptr3  camera-region table: word kx0, word ky0 (signed), byte nkx, byte nky, then nkx * nky ptr3 of palette maps (key = (ScrollX >> 6, ScrollY >> 6) - (kx0, ky0), clamped); 0 none
RR_SIZE         = 39

; The stage's record (StageRec, 16 bytes), one per stage id and character
SR_BLOCKTAB     = 0             ; ptr3  block tables (5,652 bytes: the original's $6F:$A9EC-$BFFF)
SR_BLOCKTAB_LEN = 3             ; word
SR_STREAM       = 5             ; ptr3  the object stream image: 16 KB whose low 16 bits are the original's $A000-$DFFF addresses
SR_STREAM_BANK  = 8             ; byte  the image's ROM bank = what LevelStreamBank is set to
SR_STREAM_OFF   = 9             ; byte  the overlay's stream bank offset byte (banks zRamBaseBank + n and + n + 1 at $A000 and $C000)
SR_SIZE         = 16

BG_SCREENS      = 128           ; screen numbers 0-127
BG_FRAME        = 32            ; bytes of direct-page frame the loader's routines use (bg_load_room.s)

; The native room's ROM record (RoRoom_*, 30 bytes; snes/native_plan/format_rooms.md section 3), found by RoomFind (snes/native/rooms.s; RoomRecPtr holds its address)
RN_TILES        = 0             ; ptr3  MSU: the slots' 64-byte tiles, slot 0 first
RN_TILES_LEN    = 3             ; word  bytes
RN_NTILES       = 5             ; word  slots
RN_CGRAM        = 7             ; ptr3  MSU: 512 bytes, CGRAM 0-255 as the section starts
RN_OBJRES       = 10            ; byte  sprite groups the stage's layout takes
RN_FLAGS        = 11            ; byte  bit 0: a region descriptor
RN_BLOCKS       = 12            ; ptr3  MSU: 512 blocks x 16 SNES words
RN_COLL         = 15            ; ptr3  MSU: 512 blocks x 16 original words
RN_FX           = 18            ; ptr3  ROM effects descriptor or 0
RN_SCRIPTS      = 21            ; ptr3  ROM script data
RN_REGION       = 24            ; ptr3  ROM region descriptor or 0
RN_LISTS        = 27            ; ptr3  ROM list programs (format_lists.md section 3: byte ncopy, byte nvram, ...)
RN_SIZE         = 30
