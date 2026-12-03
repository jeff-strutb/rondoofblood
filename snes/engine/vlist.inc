; vlist: the record formats of the video list channels' data (snes/engine/vlist_NOTES.txt section 1). Included by vlist_*.s and by any file that reads them.
; Written by tools/snes/engine/vlist_build.py (build/snes/engine/vlist/: top.inc, iNNN.s, dNNN.bin; gen.inc has VL_NPROF_STAGE and the scene profiles' numbers).

; ---- the run time's variables: BW-RAM bank $42, 128 bytes at $42:2600-$42:267F (NEEDS 1 of the notes); the magic word $A55A at +$7E says they are made ----
VL_VARS         = $422600
VL_V_PROF       = VL_VARS + $00     ; byte  the profile of the channel being run ($FF none)
VL_V_CH         = VL_VARS + $01     ; byte  the channel being run
VL_V_N          = VL_VARS + $02     ; word  the VRAM list number being run (both bytes written)
VL_V_MODE       = VL_VARS + $04     ; word  0 a channel's program (a hold ends the step), 1 a VRAM list's program (holds do not apply)
VL_V_HOLD       = VL_VARS + $06     ; word  the hold a program's hold op gave
VL_V_OP         = VL_VARS + $08     ; word  the offset of the op being run (where a refused record is tried again)
VL_V_Y          = VL_VARS + $0A     ; word  an offset inside an op
VL_V_T0         = VL_VARS + $0C     ; word  scratch
VL_V_T1         = VL_VARS + $0E     ; word  scratch
VL_V_GUARD      = VL_VARS + $10     ; word  restarts since the last hold (a program of restarts only would never end the frame)
VL_V_CNT        = VL_VARS + $12     ; word  words left of a map op, entries left to search
VL_V_NPEND      = VL_VARS + $14     ; word  programs of VRAM lists a refused record left unfinished (VL_V_PEND)
VL_V_PEND       = VL_VARS + $20     ; 4 entries of 8 bytes: program base low word, bank word, offset word, the room's record low word (MODE3: the bank word's high byte is the room record's bank)
VL_V_KEY        = VL_VARS + $40     ; 8 words by channel: the room record (low word) the channel's ListWord offset was made in
VL_V_KEYB       = VL_VARS + $50     ; MODE3: 8 bytes by channel: that record's bank
VL_V_SLOT       = VL_VARS + $58     ; MODE3: byte  the native stage slot (RoomStageSlotOf) of the channel being run, valid while VL_V_PROF is VL_PROF_NAT

VL_PEND_MAX     = 4

; ---- the profile record (VlProf + 24 * profile): a stage's overlay (VL_NPROF_STAGE of them, by VlStageProf[zStage] - 1) or a scene overlay ----
PF_SEQ          = 0                 ; ptr3  the sequences: byte count, then count x ptr3 to (hold, list number) pairs ending $FF or $FE (kind 1)
PF_ROOMS0       = 3                 ; ptr3  the rooms of character 0 (0 = none)
PF_ROOMS1       = 6                 ; ptr3  the rooms of character 1
PF_SPR0         = 9                 ; ptr3  32 bytes, bit n: VRAM list n writes pattern words (kept for the notes' table; the run time hands every list to ObjLoadList)
PF_SPR1         = 12                ; ptr3
PF_HND          = 15                ; ptr3  the handles: word count, then count x (word the original's list pointer, byte list number)
PF_SID          = 18                ; word  the stage id (a scene overlay: $100 + its number)
PF_SIZE         = 24

; ---- rooms: byte steps, byte entries, then steps * entries x ptr3 to a room record (0 = none); index = step * entries + entry ----
; ---- a room record: byte ncopy, byte nvram, ncopy x ptr3 (the copy lists' programs by list number, 0 none), nvram x (byte VRAM list number, ptr3 program) ----

; ---- a program: ops, running from offset 0 ----
OP_HOLD         = $00               ; byte n: hold n frames (kind 3 only)
OP_LOAD         = $01               ; word SNES VRAM word address, word offset of the 32 bytes in their tile unit, word length, byte tile unit number (VlTileTab: its far address, a PAGED unit): one kind-0 queue record (8 bytes)
OP_RESTART      = $02               ; the list starts over, in the same frame
OP_MAP          = $03               ; word the background table's cell number, byte count, count x word PC Engine tilemap word: bg_map writes them (translating by the room's table)
OP_END          = $80               ; the list ends (a channel is freed)

; ---- MODE3 (native): the stage path runs the native rooms' list data (snes/native_plan/format_lists.md); VL_V_PROF is VL_PROF_NAT, the scene overlays keep their profiles ----
VL_PROF_NAT     = $80               ; VL_V_PROF: a stage overlay, data from the loaded room record (RoomRecPtr), ListStageProf by (VL_V_SLOT, zCharacter), LsTileTab
OP_MAPN         = $04               ; word cell, byte count, count x (word SNES map word, word original word): RoomMapPut for cell, cell + 1, ... (a native program)
