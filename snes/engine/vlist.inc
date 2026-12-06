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
VL_V_KEYB       = VL_VARS + $50     ; 8 bytes by channel: that record's bank
VL_V_SLOT       = VL_VARS + $58     ; MODE3: byte  the native stage slot (RoomStageSlotOf) of the channel being run, valid while VL_V_PROF is VL_PROF_NAT

VL_PEND_MAX     = 4

; ---- the profile of the overlay whose channels run (VL_V_PROF) ----
VL_PROF_NAT     = $80               ; a stage: data from the loaded room record (RoomRecPtr, RN_LISTS), tiles by LsTileTab
VL_PROF_FRONT   = $81               ; the front end world (title, file screen): its copy lists are scenes.s's (ScenePicChannel); no room data

; ---- a room's list record (tools/snes/native/lists.py room_record, snes/native_plan/format_lists.md): byte ncopy, byte nvram, ncopy x ptr3 (copy list n's program, 0 none),
; ---- nvram x (byte VRAM list number, ptr3 program), ptr3 the site image (bg_map_site.s, 0 none) ----

; ---- a program: ops, running from offset 0 ----
OP_HOLD         = $00               ; byte n: hold n frames (kind 3 only)
OP_LOAD         = $01               ; word SNES VRAM word address, word offset of the 64 bytes in their tile unit, word length, byte tile unit number (LsTileTab: its far address, a PAGED unit): one kind-0 queue record
OP_RESTART      = $02               ; the list starts over, in the same frame
OP_MAPN         = $04               ; word cell, byte count, count x (word SNES map word, word original word): RoomMapPut for cell, cell + 1, ...
OP_END          = $80               ; the list ends (a channel is freed)
