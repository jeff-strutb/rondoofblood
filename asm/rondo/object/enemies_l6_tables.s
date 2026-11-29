; @routine 025B:545 JumpByStateTable025B545
; @run 70:B545
; WHAT IT DOES: Goes to the code a table at $B557 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable025B545Handlers = $B557 ; a handler's address by index
JumpByStateTable025B545:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable025B545Handlers,y
    sta z:zTemp00
    lda a:JumpByStateTable025B545Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 025C:068 JumpByPhaseTable025C068
; @run 70:B868
; WHAT IT DOES: Goes to the code a table at $B87A names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable025C068Handlers = $B87A ; a handler's address by index
JumpByPhaseTable025C068:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:JumpByPhaseTable025C068Handlers,y
    sta z:zTemp00
    lda a:JumpByPhaseTable025C068Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 025C:40D JumpByPhaseTable025C40D
; @run 70:BC0D
; WHAT IT DOES: Goes to the code a table at $BC1F names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable025C40D:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:AnimationLists+4,y
    sta z:zTemp00
    lda a:AnimationLists+5,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 025C:51C JumpByStateTable025C51C
; @run 70:BD1C
; WHAT IT DOES: Goes to the code a table at $BD2E names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable025C51CHandlers = $BD2E ; a handler's address by index
JumpByStateTable025C51C:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable025C51CHandlers,y
    sta z:zTemp00
    lda a:JumpByStateTable025C51CHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 051A:190 JumpByStateTable051A190
; @run 70:A990
; WHAT IT DOES: Goes to the code a table at $A9A2 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable051A190Handlers = $A9A2 ; a handler's address by index
JumpByStateTable051A190:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable051A190Handlers,y
    sta z:zTemp00
    lda a:JumpByStateTable051A190Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 051B:225 JumpByStateTable051B225
; @run 70:B225
; WHAT IT DOES: Goes to the code a table at $B237 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable051B225:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:SoundDrvInit+4,y
    sta z:zTemp00
    lda a:SoundDrvInit+5,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 051B:350 JumpByPhaseTable051B350
; @run 70:B350
; WHAT IT DOES: Goes to the code a table at $B362 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable051B350Handlers = $B362 ; a handler's address by index
JumpByPhaseTable051B350:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:JumpByPhaseTable051B350Handlers,y
    sta z:zTemp00
    lda a:JumpByPhaseTable051B350Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 051B:5B5 JumpByPhaseTable051B5B5
; @run 70:B5B5
; WHAT IT DOES: Goes to the code a table at $B5C7 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable051B5B5Handlers = $B5C7 ; a handler's address by index
JumpByPhaseTable051B5B5:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:JumpByPhaseTable051B5B5Handlers,y
    sta z:zTemp00
    lda a:JumpByPhaseTable051B5B5Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 05CB:1CF JumpByStateTable05CB1CF
; @run 70:B1CF
; WHAT IT DOES: Goes to the code a table at $B1E1 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable05CB1CFHandlers = $B1E1 ; a table of the loaded overlay, read here
JumpByStateTable05CB1CF:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable05CB1CFHandlers,y
    sta z:zTemp00
    lda a:JumpByStateTable05CB1CFHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 05CB:212 JumpByPhaseTable05CB212
; @run 70:B212
; WHAT IT DOES: Goes to the code a table at $B224 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable05CB212Handlers = $B224 ; a table of the loaded overlay, read here
JumpByPhaseTable05CB212:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:JumpByPhaseTable05CB212Handlers,y
    sta z:zTemp00
    lda a:JumpByPhaseTable05CB212Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 05CB:4B8 JumpByPhaseTable05CB4B8
; @run 70:B4B8
; WHAT IT DOES: Goes to the code a table at $B4CA names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable05CB4B8Handlers = $B4CA ; a table of the loaded overlay, read here
JumpByPhaseTable05CB4B8:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:JumpByPhaseTable05CB4B8Handlers,y
    sta z:zTemp00
    lda a:JumpByPhaseTable05CB4B8Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 05CC:0E9 JumpByStateTable05CC0E9
; @run 70:B8E9
; WHAT IT DOES: Goes to the code a table at $B8FB names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable05CC0E9:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:SoundMusicTable+1,y
    sta z:zTemp00
    lda a:SoundMusicTable+2,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 072B:1B1 JumpByStateTable072B1B1
; @run 70:B1B1
; WHAT IT DOES: Goes to the code a table at $B1C3 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable072B1B1Handlers = $B1C3 ; a table of the loaded overlay, read here
JumpByStateTable072B1B1:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable072B1B1Handlers,y
    sta z:zTemp00
    lda a:JumpByStateTable072B1B1Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 072B:24C JumpByStateTable072B24C
; @run 70:B24C
; WHAT IT DOES: Goes to the code a table at $B25E names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable072B24C:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:SoundDrvStopAll+4,y
    sta z:zTemp00
    lda a:SoundDrvStopAll+5,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 072C:004 JumpByPhaseTable072C004
; @run 70:B804
; WHAT IT DOES: Goes to the code a table at $B816 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable072C004Handlers = $B816 ; a table of the loaded overlay, read here
JumpByPhaseTable072C004:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:JumpByPhaseTable072C004Handlers,y
    sta z:zTemp00
    lda a:JumpByPhaseTable072C004Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 072C:763 JumpByStateTable072C763
; @run 70:BF63
; WHAT IT DOES: Goes to the code a table at $BF75 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable072C763Handlers = $BF75 ; a table of the loaded overlay, read here
JumpByStateTable072C763:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable072C763Handlers,y
    sta z:zTemp00
    lda a:JumpByStateTable072C763Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 088A:304 JumpByStateTable088A304
; @run 70:AB04
; WHAT IT DOES: Goes to the code a table at $AB16 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable088A304Handlers = $AB16 ; a table of the loaded overlay, read here
JumpByStateTable088A304:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable088A304Handlers,y
    sta z:zTemp00
    lda a:JumpByStateTable088A304Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 088A:4E4 JumpByStateTable088A4E4
; @run 70:ACE4
; WHAT IT DOES: Goes to the code a table at $ACF6 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable088A4E4Handlers = $ACF6 ; a table of the loaded overlay, read here
JumpByStateTable088A4E4:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable088A4E4Handlers,y
    sta z:zTemp00
    lda a:JumpByStateTable088A4E4Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 088B:06C JumpByPhaseTable088B06C
; @run 70:B06C
; WHAT IT DOES: Goes to the code a table at $B07E names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable088B06CHandlers = $B07E ; a table of the loaded overlay, read here
JumpByPhaseTable088B06C:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:JumpByPhaseTable088B06CHandlers,y
    sta z:zTemp00
    lda a:JumpByPhaseTable088B06CHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 093C:3FF JumpByStateTable093C3FF
; @run 70:BBFF
; WHAT IT DOES: Goes to the code a table at $BC11 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable093C3FFHandlers = $BC11 ; a handler's address by index
JumpByStateTable093C3FF:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable093C3FFHandlers,y
    sta z:zTemp00
    lda a:JumpByStateTable093C3FFHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 093C:4E5 JumpByStateTable093C4E5
; @run 70:BCE5
; WHAT IT DOES: Goes to the code a table at $BCF7 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable093C4E5Handlers = $BCF7 ; a handler's address by index
JumpByStateTable093C4E5:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable093C4E5Handlers,y
    sta z:zTemp00
    lda a:JumpByStateTable093C4E5Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 09EB:7D3 JumpByStateTable09EB7D3
; @run 70:B7D3
; WHAT IT DOES: Goes to the code a table at $B7E5 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable09EB7D3Handlers = $B7E5 ; a table of the loaded overlay, read here
JumpByStateTable09EB7D3:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable09EB7D3Handlers,y
    sta z:zTemp00
    lda a:JumpByStateTable09EB7D3Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 09EC:18D JumpByStateTable09EC18D
; @run 70:B98D
; WHAT IT DOES: Goes to the code a table at $B99F names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable09EC18DHandlers = $B99F ; a table of the loaded overlay, read here
JumpByStateTable09EC18D:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable09EC18DHandlers,y
    sta z:zTemp00
    lda a:JumpByStateTable09EC18DHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0B4A:4DC JumpByStateTable0B4A4DC
; @run 70:ACDC
; WHAT IT DOES: Goes to the code a table at $ACEE names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0B4A4DCHandlers = $ACEE ; a table of the loaded overlay, read here
JumpByStateTable0B4A4DC:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable0B4A4DCHandlers,y
    sta z:zTemp00
    lda a:JumpByStateTable0B4A4DCHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0B4A:573 JumpByStateTable0B4A573
; @run 70:AD73
; WHAT IT DOES: Goes to the code a table at $AD85 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0B4A573Handlers = $AD85 ; a table of the loaded overlay, read here
JumpByStateTable0B4A573:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable0B4A573Handlers,y
    sta z:zTemp00
    lda a:JumpByStateTable0B4A573Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0B4B:64C JumpByStateTable0B4B64C
; @run 70:B64C
; WHAT IT DOES: Goes to the code a table at $B65E names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0B4B64CHandlers = $B65E ; a table of the loaded overlay, read here
JumpByStateTable0B4B64C:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable0B4B64CHandlers,y
    sta z:zTemp00
    lda a:JumpByStateTable0B4B64CHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0B4C:0D7 JumpByPhaseTable0B4C0D7
; @run 70:B8D7
; WHAT IT DOES: Goes to the code a table at $B8E9 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable0B4C0D7Handlers = $B8E9 ; a table of the loaded overlay, read here
JumpByPhaseTable0B4C0D7:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:JumpByPhaseTable0B4C0D7Handlers,y
    sta z:zTemp00
    lda a:JumpByPhaseTable0B4C0D7Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0B4C:42F JumpByPhaseTable0B4C42F
; @run 70:BC2F
; WHAT IT DOES: Goes to the code a table at $BC41 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable0B4C42FHandlers = $BC41 ; a table of the loaded overlay, read here
JumpByPhaseTable0B4C42F:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:JumpByPhaseTable0B4C42FHandlers,y
    sta z:zTemp00
    lda a:JumpByPhaseTable0B4C42FHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0B4D:08F JumpByStateTable0B4D08F
; @run 70:C08F
; WHAT IT DOES: Goes to the code a table at $C0A1 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0B4D08FHandlers = $C0A1 ; a table of the loaded overlay, read here
JumpByStateTable0B4D08F:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable0B4D08FHandlers,y
    sta z:zTemp00
    lda a:JumpByStateTable0B4D08FHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0BFC:12B JumpByStateTable0BFC12B
; @run 70:B92B
; WHAT IT DOES: Goes to the code a table at $B93D names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0BFC12BTable = $B93D ; a handler's address per OBJ_STATE value
JumpByStateTable0BFC12B:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable0BFC12BTable,y
    sta z:zTemp00
    lda a:JumpByStateTable0BFC12BTable+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0CAB:12F JumpByStateTable0CAB12F
; @run 70:B12F
; WHAT IT DOES: Goes to the code a table at $B141 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0CAB12FHandlers = $B141 ; a table of the loaded overlay, read here
JumpByStateTable0CAB12F:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable0CAB12FHandlers,y
    sta z:zTemp00
    lda a:JumpByStateTable0CAB12FHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0CAB:4D7 JumpByPhaseTable0CAB4D7
; @run 70:B4D7
; WHAT IT DOES: Goes to the code a table at $B4E9 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable0CAB4D7Handlers = $B4E9 ; a table of the loaded overlay, read here
JumpByPhaseTable0CAB4D7:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:JumpByPhaseTable0CAB4D7Handlers,y
    sta z:zTemp00
    lda a:JumpByPhaseTable0CAB4D7Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0CAC:47A JumpByStateTable0CAC47A
; @run 70:BC7A
; WHAT IT DOES: Goes to the code a table at $BC8C names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0CAC47AHandlers = $BC8C ; a table of the loaded overlay, read here
JumpByStateTable0CAC47A:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable0CAC47AHandlers,y
    sta z:zTemp00
    lda a:JumpByStateTable0CAC47AHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0CAC:59D JumpByStateTable0CAC59D
; @run 70:BD9D
; WHAT IT DOES: Goes to the code a table at $BDAF names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0CAC59DHandlers = $BDAF ; a table of the loaded overlay, read here
JumpByStateTable0CAC59D:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable0CAC59DHandlers,y
    sta z:zTemp00
    lda a:JumpByStateTable0CAC59DHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0CAC:6C3 JumpByStateTable0CAC6C3
; @run 70:BEC3
; WHAT IT DOES: Goes to the code a table at $BED5 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0CAC6C3Handlers = $BED5 ; a table of the loaded overlay, read here
JumpByStateTable0CAC6C3:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable0CAC6C3Handlers,y
    sta z:zTemp00
    lda a:JumpByStateTable0CAC6C3Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)
; @routine 0E0B:16C JumpByPhaseTable0E0B16C
; @run 70:B16C
; WHAT IT DOES: Goes to the code a table at $B17E names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable0E0B16CHandlers = $B17E ; a table of the loaded overlay, read here
JumpByPhaseTable0E0B16C:
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:JumpByPhaseTable0E0B16CHandlers,y
    sta z:zTemp00
    lda a:JumpByPhaseTable0E0B16CHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)
; @routine 0F6B:3EC JumpByStateTable0F6B3EC
; @run 70:B3EC
; WHAT IT DOES: Goes to the code a table at $B3FE names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0F6B3ECHandlers = $B3FE ; a table of the loaded overlay, read here
JumpByStateTable0F6B3EC:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable0F6B3ECHandlers,y
    sta z:zTemp00
    lda a:JumpByStateTable0F6B3ECHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)
; @routine 0F6C:3C0 JumpByStateTable0F6C3C0
; @run 70:BBC0
; WHAT IT DOES: Goes to the code a table at $BBD2 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; WAITS: no.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0F6C3C0Handlers = $BBD2 ; a table of the loaded overlay, read here
JumpByStateTable0F6C3C0:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:JumpByStateTable0F6C3C0Handlers,y
    sta z:zTemp00
    lda a:JumpByStateTable0F6C3C0Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)
