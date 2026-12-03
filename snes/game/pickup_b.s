; The pickups of the secret stages and stages with a boss pickup: asm/rondo/object/pickup_b.s converted for the SA-1. There are twelve
; copies of one routine set (one per overlay: the pickup that starts, waits, plays two rounds of scripts, falls, rests and erodes); each
; set is converted as it is, under its own names. Conventions: snes/game/CONVENTIONS.md; house style: snes/game/player_input.s.
;
; The erosion of the pattern graphics (ErodePattern..., ErodeVramWords...) is the video chip's: not converted (snes/game/hw/pickup_b.txt).
; A frame list handed to StepObjectFrames (zTemp10-11) is the SNES address of its copy in this file (the @disc tables at the end), which
; that routine reads through the data bank of its caller. The handler of a state is its address in a @disc code table, put in zTemp00-01
; and jumped through, as the original does. The position words of a slot (OBJ_X, OBJ_Y: two bytes a slot) and the pointer words in
; zTemp00-01 and zTemp10-11 are handled as 16-bit words with the slot doubled in Y.

.p816
.include "state.inc"
.include "huc.inc"


.export ErodePatterns05CA40F, SubStepPickup05CA690, SubStepPickupHitCheck05CA6B3, SubStepPickupStart05CA6D3
.export SubStepPickupWait05CA718, SubStepPickupFirstScripts05CA735, SubStepPickupSecondScripts05CA765, SubStepPickupSpawn05CA78E
.export SubStepPickupFall05CA7A8, SubStepPickupRest05CA7C3, SubStepPickupErase05CB01A, ErodePatterns072A417
.export SubStepPickup072A6C4, SubStepPickupHitCheck072A6E7, SubStepPickupStart072A707, SubStepPickupWait072A748
.export SubStepPickupFirstScripts072A765, SubStepPickupSecondScripts072A795, SubStepPickupSpawn072A7BE, SubStepPickupFall072A7D8
.export SubStepPickupRest072A7F3, SubStepPickupErase072B04A, ErodePatterns088C52F, SubStepPickup088C7CB
.export SubStepPickupHitCheck088C7EE, SubStepPickupStart088D00E, SubStepPickupWait088D054, SubStepPickupFirstScripts088D071
.export SubStepPickupSecondScripts088D0A1, SubStepPickupSpawn088D0CA, SubStepPickupFall088D0E4, SubStepPickupRest088D0FF
.export SubStepPickupErase088D156, SubStepPickup09EC511, SubStepPickupHitCheck09EC534, SubStepPickupStart09EC554
.export SubStepPickupWait09EC599, SubStepPickupFirstScripts09EC5B6, SubStepPickupSecondScripts09EC5E6, SubStepPickupSpawn09EC613
.export SubStepPickupFall09EC62D, SubStepPickupRest09EC648, SubStepPickupErase09EC69F, ErodePatterns09ED123
.export ErodePatterns0B4A328, SubStepPickup0B4B11B, SubStepPickupHitCheck0B4B13E, SubStepPickupStart0B4B15E
.export SubStepPickupWait0B4B1A3, SubStepPickupFirstScripts0B4B1C0, SubStepPickupSecondScripts0B4B1F0, SubStepPickupSpawn0B4B219
.export SubStepPickupFall0B4B233, SubStepPickupRest0B4B24E, SubStepPickupErase0B4B2A5, ErodePatterns0CAA33A
.export SubStepPickup0CAA6DC, SubStepPickupHitCheck0CAA6FF, SubStepPickupStart0CAA71F, SubStepPickupWait0CAA764
.export SubStepPickupFirstScripts0CAA781, SubStepPickupSecondScripts0CAA7B1, SubStepPickupSpawn0CAA7DA, SubStepPickupFall0CAA7F4
.export SubStepPickupRest0CAB00F, SubStepPickupErase0CAB066, ErodePatterns0E0A371, SubStepPickup0E0A4A0
.export SubStepPickupHitCheck0E0A4C3, SubStepPickupStart0E0A4E3, SubStepPickupWait0E0A528, SubStepPickupFirstScripts0E0A545
.export SubStepPickupSecondScripts0E0A575, SubStepPickupSpawn0E0A59E, SubStepPickupFall0E0A5B8, SubStepPickupRest0E0A5D3
.export SubStepPickupErase0E0A62A, SubStepPickup0F6A5CC, SubStepPickupHitCheck0F6A5EF, SubStepPickupStart0F6A60F
.export SubStepPickupWait0F6A654, SubStepPickupFirstScripts0F6A671, SubStepPickupSecondScripts0F6A6A1, SubStepPickupSpawn0F6A6CA
.export SubStepPickupFall0F6A6E4, SubStepPickupRest0F6A6FF, SubStepPickupErase0F6A756, ErodePatterns0F6D66D
.export ErodePatterns10CA2E7, SubStepPickup10CA723, SubStepPickupHitCheck10CA746, SubStepPickupStart10CA766
.export SubStepPickupWait10CA7B0, SubStepPickupFirstScripts10CA7CD, SubStepPickupSecondScripts10CA7FD, SubStepPickupSpawn10CB026
.export SubStepPickupFall10CB040, SubStepPickupRest10CB05B, SubStepPickupErase10CB0B2, SubStepPickup13FA6E6
.export SubStepPickupHitCheck13FA709, SubStepPickupStart13FA729, SubStepPickupWait13FA76E, SubStepPickupFirstScripts13FA78B
.export SubStepPickupSecondScripts13FA7BB, SubStepPickupSpawn13FA7E8, SubStepPickupFall13FB002, SubStepPickupRest13FB01D
.export SubStepPickupErase13FB074, ErodePatterns13FD5E8, ErodePatterns16CA2AA, SubStepPickup16CA6FC
.export SubStepPickupHitCheck16CA71F, SubStepPickupStart16CA73F, SubStepPickupWait16CA780, SubStepPickupFirstScripts16CA79D
.export SubStepPickupSecondScripts16CA7CD, SubStepPickupSpawn16CA7F6, SubStepPickupFall16CB010, SubStepPickupRest16CB02B
.export SubStepPickupErase16CB082, ErodePatterns18DA272, SubStepPickup18DA704, SubStepPickupHitCheck18DA727
.export SubStepPickupStart18DA747, SubStepPickupWait18DA788, SubStepPickupFirstScripts18DA7A5, SubStepPickupSecondScripts18DA7D5
.export SubStepPickupSpawn18DA7FE, SubStepPickupFall18DB018, SubStepPickupRest18DB033, SubStepPickupErase18DB08A

.segment "CODE"
.a8
.i8

; @original ErodePatterns05CA40F 70:AC0F
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern05CA41B, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns05CA40F:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern05CA41B
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original SubStepPickup05CA690 70:AE90
; WHAT IT DOES: The pickup of Secret stage 02: the hit check, then the handler of its state (start, wait, two rounds of
; scripts, fall, rest, erase).
; HOW: SubStepPickupHitCheck05CA6B3, then JumpByStateTableBody with the table at $AEA5. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup05CA690:
.a8
.i8
    jsr SubStepPickupHitCheck05CA6B3
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup05CA690States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck05CA6B3 70:AEB3
; WHAT IT DOES: The pickup's hit (Secret stage 02): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it
; to state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck05CA6B3:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart05CA6D3 70:AED3
; WHAT IT DOES: Starts the pickup (Secret stage 02): its record, a timer of $C0, its place, list channel $81 and script $82,
; the CD faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart05CA6D3:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    lda #$80
    sec
    sbc ScrollX
    rep #$20
    .a16
    and #$00FF
    sta OBJ_X,y
    lda #$0030
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$81
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$82
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait05CA718 70:AF18
; WHAT IT DOES: The pickup waits (Secret stage 02): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $AF2C; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait05CA718:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames05CA_AF2C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts05CA735 70:AF35
; WHAT IT DOES: The pickup's first round (Secret stage 02): each time its frame list ends, script $83 plus its count is
; started; after 6, the count is cleared, the frame set to $01 and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts05CA735:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames05CA_AF2C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$83
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts05CA765 70:AF65
; WHAT IT DOES: The pickup's second round (Secret stage 02): every fourth frame script $89 plus its count; after 8, the
; pieces are spawned, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn05CA78E. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts05CA765:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$89
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn05CA78E
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn05CA78E 70:AF8E
; WHAT IT DOES: Starts up to eight objects of kind $23 in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn05CA78E:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$23
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall05CA7A8 70:AFA8
; WHAT IT DOES: The pickup falls (Secret stage 02): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall05CA7A8:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames05CA_AFDB)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest05CA7C3 70:AFC3
; WHAT IT DOES: The landed pickup (Secret stage 02): its frames play; on frame $0D sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest05CA7C3:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames05CA_AFDB)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$0D
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase05CB01A 70:B01A
; WHAT IT DOES: The pickup's last state (Secret stage 02): its graphics erode while its count runs; then the stage's sub-
; step becomes 6 and the object is cleared.
; HOW: ErodePatterns05CA40F, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase05CB01A:
.a8
.i8
    jsr ErodePatterns05CA40F
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; @original ErodePatterns072A417 70:AC17
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern072A423, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns072A417:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern072A423
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original SubStepPickup072A6C4 70:AEC4
; WHAT IT DOES: The pickup of Secret stage 03: the hit check, then the handler of its state (start, wait, two rounds of
; scripts, fall, rest, erase).
; HOW: SubStepPickupHitCheck072A6E7, then JumpByStateTableBody with the table at $AED9. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup072A6C4:
.a8
.i8
    jsr SubStepPickupHitCheck072A6E7
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup072A6C4States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck072A6E7 70:AEE7
; WHAT IT DOES: The pickup's hit (Secret stage 03): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it
; to state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck072A6E7:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart072A707 70:AF07
; WHAT IT DOES: Starts the pickup (Secret stage 03): its record, a timer of $C0, its place, list channel $81 and script $82,
; the CD faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart072A707:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0080
    sta OBJ_X,y
    lda #$0030
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$81
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$82
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait072A748 70:AF48
; WHAT IT DOES: The pickup waits (Secret stage 03): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $AF5C; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait072A748:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames072A_AF5C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts072A765 70:AF65
; WHAT IT DOES: The pickup's first round (Secret stage 03): each time its frame list ends, script $83 plus its count is
; started; after 6, the count is cleared, the frame set to $01 and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts072A765:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames072A_AF5C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$83
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts072A795 70:AF95
; WHAT IT DOES: The pickup's second round (Secret stage 03): every fourth frame script $89 plus its count; after 8, the
; pieces are spawned, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn072A7BE. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts072A795:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$89
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn072A7BE
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn072A7BE 70:AFBE
; WHAT IT DOES: Starts up to eight objects of kind $23 in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn072A7BE:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$23
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall072A7D8 70:AFD8
; WHAT IT DOES: The pickup falls (Secret stage 03): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall072A7D8:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames072A_B00B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest072A7F3 70:AFF3
; WHAT IT DOES: The landed pickup (Secret stage 03): its frames play; on frame $0D sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest072A7F3:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames072A_B00B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$0D
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase072B04A 70:B04A
; WHAT IT DOES: The pickup's last state (Secret stage 03): its graphics erode while its count runs; then the stage's sub-
; step becomes 6 and the object is cleared.
; HOW: ErodePatterns072A417, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase072B04A:
.a8
.i8
    jsr ErodePatterns072A417
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; @original ErodePatterns088C52F 70:BD2F
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern088C53B, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns088C52F:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern088C53B
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original SubStepPickup088C7CB 70:BFCB
; WHAT IT DOES: The pickup of Secret stage 04: the hit check, then the handler of its state (start, wait, two rounds of
; scripts, fall, rest, erase).
; HOW: SubStepPickupHitCheck088C7EE, then JumpByStateTableBody with the table at $BFE0. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup088C7CB:
.a8
.i8
    jsr SubStepPickupHitCheck088C7EE
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup088C7CBStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck088C7EE 70:BFEE
; WHAT IT DOES: The pickup's hit (Secret stage 04): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it
; to state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck088C7EE:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart088D00E 71:C00E
; WHAT IT DOES: Starts the pickup (Secret stage 04): its record, a timer of $C0, its place, list channel $84 and script $83,
; the CD faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart088D00E:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$07
    sta OBJ_SPRITE_SET,x
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0080
    sta OBJ_X,y
    lda #$0030
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$84
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$83
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait088D054 71:C054
; WHAT IT DOES: The pickup waits (Secret stage 04): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $C068; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait088D054:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames088C_C068)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts088D071 71:C071
; WHAT IT DOES: The pickup's first round (Secret stage 04): each time its frame list ends, script $84 plus its count is
; started; after 6, the count is cleared, the frame set to $4C and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts088D071:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames088C_C068)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$84
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$4C
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts088D0A1 71:C0A1
; WHAT IT DOES: The pickup's second round (Secret stage 04): every fourth frame script $8A plus its count; after 8, the
; pieces are spawned, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn088D0CA. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts088D0A1:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$8A
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn088D0CA
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn088D0CA 71:C0CA
; WHAT IT DOES: Starts up to eight objects of kind $2E in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn088D0CA:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$2E
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall088D0E4 71:C0E4
; WHAT IT DOES: The pickup falls (Secret stage 04): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall088D0E4:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames088C_C117)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest088D0FF 71:C0FF
; WHAT IT DOES: The landed pickup (Secret stage 04): its frames play; on frame $58 sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest088D0FF:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames088C_C117)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$58
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase088D156 71:C156
; WHAT IT DOES: The pickup's last state (Secret stage 04): its graphics erode while its count runs; then the stage's sub-
; step becomes 6 and the object is cleared.
; HOW: ErodePatterns088C52F, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase088D156:
.a8
.i8
    jsr ErodePatterns088C52F
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; @original SubStepPickup09EC511 70:BD11
; WHAT IT DOES: The pickup of Secret stage 05: the hit check, then the handler of its state (start, wait, two rounds of
; scripts, fall, rest, erase).
; HOW: SubStepPickupHitCheck09EC534, then JumpByStateTableBody with the table at $BD26. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup09EC511:
.a8
.i8
    jsr SubStepPickupHitCheck09EC534
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup09EC511States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck09EC534 70:BD34
; WHAT IT DOES: The pickup's hit (Secret stage 05): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it
; to state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck09EC534:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart09EC554 70:BD54
; WHAT IT DOES: Starts the pickup (Secret stage 05): its record, a timer of $C0, its place, list channel $81 and script $82,
; the CD faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart09EC554:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    lda #$C0
    sec
    sbc ScrollX
    rep #$20
    .a16
    and #$00FF
    sta OBJ_X,y
    lda #$0030
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$81
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$82
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait09EC599 70:BD99
; WHAT IT DOES: The pickup waits (Secret stage 05): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $BDAD; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait09EC599:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames09EC_BDAD)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts09EC5B6 70:BDB6
; WHAT IT DOES: The pickup's first round (Secret stage 05): each time its frame list ends, script $83 plus its count is
; started; after 6, the count is cleared, the frame set to $01 and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts09EC5B6:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames09EC_BDAD)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$83
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts09EC5E6 70:BDE6
; WHAT IT DOES: The pickup's second round (Secret stage 05): every fourth frame script $89 plus its count; after 8, the
; pieces are spawned, the raster effect turned off, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn09EC613. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts09EC5E6:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$89
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn09EC613
    stz <zRasterEffect
    stz <zRasterArg
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn09EC613 70:BE13
; WHAT IT DOES: Starts up to eight objects of kind $32 in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn09EC613:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$32
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall09EC62D 70:BE2D
; WHAT IT DOES: The pickup falls (Secret stage 05): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall09EC62D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames09EC_BE60)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest09EC648 70:BE48
; WHAT IT DOES: The landed pickup (Secret stage 05): its frames play; on frame $0D sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest09EC648:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames09EC_BE60)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$0D
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase09EC69F 70:BE9F
; WHAT IT DOES: The pickup's last state (Secret stage 05): its graphics erode while its count runs; then the stage's sub-
; step becomes 6 and the object is cleared.
; HOW: ErodePatterns09ED123, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase09EC69F:
.a8
.i8
    jsr ErodePatterns09ED123
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; @original ErodePatterns09ED123 71:C123
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern09ED12F, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns09ED123:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern09ED12F
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original ErodePatterns0B4A328 70:AB28
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern0B4A334, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns0B4A328:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern0B4A334
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original SubStepPickup0B4B11B 70:B11B
; WHAT IT DOES: The pickup of Secret stage 06: the hit check, then the handler of its state (start, wait, two rounds of
; scripts, fall, rest, erase).
; HOW: SubStepPickupHitCheck0B4B13E, then JumpByStateTableBody with the table at $B130. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup0B4B11B:
.a8
.i8
    jsr SubStepPickupHitCheck0B4B13E
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup0B4B11BStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck0B4B13E 70:B13E
; WHAT IT DOES: The pickup's hit (Secret stage 06): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it
; to state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck0B4B13E:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart0B4B15E 70:B15E
; WHAT IT DOES: Starts the pickup (Secret stage 06): its record, a timer of $C0, its place, list channel $82 and script $82,
; the CD faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart0B4B15E:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    lda #$C0
    sec
    sbc ScrollX
    rep #$20
    .a16
    and #$00FF
    sta OBJ_X,y
    lda #$0030
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$82
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$82
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait0B4B1A3 70:B1A3
; WHAT IT DOES: The pickup waits (Secret stage 06): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $B1B7; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait0B4B1A3:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0B4A_B1B7)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts0B4B1C0 70:B1C0
; WHAT IT DOES: The pickup's first round (Secret stage 06): each time its frame list ends, script $83 plus its count is
; started; after 6, the count is cleared, the frame set to $01 and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts0B4B1C0:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0B4A_B1B7)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$83
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts0B4B1F0 70:B1F0
; WHAT IT DOES: The pickup's second round (Secret stage 06): every fourth frame script $89 plus its count; after 8, the
; pieces are spawned, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn0B4B219. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts0B4B1F0:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$89
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn0B4B219
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn0B4B219 70:B219
; WHAT IT DOES: Starts up to eight objects of kind $22 in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn0B4B219:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$22
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall0B4B233 70:B233
; WHAT IT DOES: The pickup falls (Secret stage 06): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall0B4B233:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0B4A_B266)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest0B4B24E 70:B24E
; WHAT IT DOES: The landed pickup (Secret stage 06): its frames play; on frame $0D sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest0B4B24E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0B4A_B266)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$0D
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase0B4B2A5 70:B2A5
; WHAT IT DOES: The pickup's last state (Secret stage 06): its graphics erode while its count runs; then the stage's sub-
; step becomes 6 and the object is cleared.
; HOW: ErodePatterns0B4A328, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase0B4B2A5:
.a8
.i8
    jsr ErodePatterns0B4A328
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; @original ErodePatterns0CAA33A 70:AB3A
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern0CAA346, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns0CAA33A:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern0CAA346
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original SubStepPickup0CAA6DC 70:AEDC
; WHAT IT DOES: The pickup of Secret stage 07: the hit check, then the handler of its state (start, wait, two rounds of
; scripts, fall, rest, erase).
; HOW: SubStepPickupHitCheck0CAA6FF, then JumpByStateTableBody with the table at $AEF1. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup0CAA6DC:
.a8
.i8
    jsr SubStepPickupHitCheck0CAA6FF
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup0CAA6DCStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck0CAA6FF 70:AEFF
; WHAT IT DOES: The pickup's hit (Secret stage 07): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it
; to state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck0CAA6FF:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart0CAA71F 70:AF1F
; WHAT IT DOES: Starts the pickup (Secret stage 07): its record, a timer of $C0, its place, list channel $81 and script $82,
; the CD faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart0CAA71F:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    lda #$80
    sec
    sbc ScrollX
    rep #$20
    .a16
    and #$00FF
    sta OBJ_X,y
    lda #$0030
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$81
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$82
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait0CAA764 70:AF64
; WHAT IT DOES: The pickup waits (Secret stage 07): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $AF78; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait0CAA764:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0CAA_AF78)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts0CAA781 70:AF81
; WHAT IT DOES: The pickup's first round (Secret stage 07): each time its frame list ends, script $83 plus its count is
; started; after 6, the count is cleared, the frame set to $01 and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts0CAA781:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0CAA_AF78)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$83
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts0CAA7B1 70:AFB1
; WHAT IT DOES: The pickup's second round (Secret stage 07): every fourth frame script $89 plus its count; after 8, the
; pieces are spawned, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn0CAA7DA. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts0CAA7B1:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$89
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn0CAA7DA
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn0CAA7DA 70:AFDA
; WHAT IT DOES: Starts up to eight objects of kind $2F in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn0CAA7DA:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$2F
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall0CAA7F4 70:AFF4
; WHAT IT DOES: The pickup falls (Secret stage 07): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall0CAA7F4:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0CAA_B027)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest0CAB00F 70:B00F
; WHAT IT DOES: The landed pickup (Secret stage 07): its frames play; on frame $0D sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest0CAB00F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0CAA_B027)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$0D
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase0CAB066 70:B066
; WHAT IT DOES: The pickup's last state (Secret stage 07): its graphics erode while its count runs; then the stage's sub-
; step becomes 6 and the object is cleared.
; HOW: ErodePatterns0CAA33A, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase0CAB066:
.a8
.i8
    jsr ErodePatterns0CAA33A
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; @original ErodePatterns0E0A371 70:AB71
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern0E0A37D, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns0E0A371:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern0E0A37D
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original SubStepPickup0E0A4A0 70:ACA0
; WHAT IT DOES: The pickup of Secret stage 08: the hit check, then the handler of its state (start, wait, two rounds of
; scripts, fall, rest, erase).
; HOW: SubStepPickupHitCheck0E0A4C3, then JumpByStateTableBody with the table at $ACB5. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup0E0A4A0:
.a8
.i8
    jsr SubStepPickupHitCheck0E0A4C3
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup0E0A4A0States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck0E0A4C3 70:ACC3
; WHAT IT DOES: The pickup's hit (Secret stage 08): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it
; to state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck0E0A4C3:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart0E0A4E3 70:ACE3
; WHAT IT DOES: Starts the pickup (Secret stage 08): its record, a timer of $C0, its place, list channel $81 and script $82,
; the CD faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart0E0A4E3:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    lda #$C0
    sec
    sbc ScrollX
    rep #$20
    .a16
    and #$00FF
    sta OBJ_X,y
    lda #$0030
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$81
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$82
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait0E0A528 70:AD28
; WHAT IT DOES: The pickup waits (Secret stage 08): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $AD3C; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait0E0A528:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0E0A_AD3C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts0E0A545 70:AD45
; WHAT IT DOES: The pickup's first round (Secret stage 08): each time its frame list ends, script $83 plus its count is
; started; after 6, the count is cleared, the frame set to $01 and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts0E0A545:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0E0A_AD3C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$83
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts0E0A575 70:AD75
; WHAT IT DOES: The pickup's second round (Secret stage 08): every fourth frame script $89 plus its count; after 8, the
; pieces are spawned, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn0E0A59E. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts0E0A575:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$89
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn0E0A59E
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn0E0A59E 70:AD9E
; WHAT IT DOES: Starts up to eight objects of kind $22 in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn0E0A59E:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$22
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall0E0A5B8 70:ADB8
; WHAT IT DOES: The pickup falls (Secret stage 08): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall0E0A5B8:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0E0A_ADEB)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest0E0A5D3 70:ADD3
; WHAT IT DOES: The landed pickup (Secret stage 08): its frames play; on frame $0D sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest0E0A5D3:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0E0A_ADEB)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$0D
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase0E0A62A 70:AE2A
; WHAT IT DOES: The pickup's last state (Secret stage 08): its graphics erode while its count runs; then the stage's sub-
; step becomes 6 and the object is cleared.
; HOW: ErodePatterns0E0A371, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase0E0A62A:
.a8
.i8
    jsr ErodePatterns0E0A371
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; @original SubStepPickup0F6A5CC 70:ADCC
; WHAT IT DOES: The pickup of Secret stage 09: the hit check, then the handler of its state (start, wait, two rounds of
; scripts, fall, rest, erase).
; HOW: SubStepPickupHitCheck0F6A5EF, then JumpByStateTableBody with the table at $ADE1. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup0F6A5CC:
.a8
.i8
    jsr SubStepPickupHitCheck0F6A5EF
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup0F6A5CCStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck0F6A5EF 70:ADEF
; WHAT IT DOES: The pickup's hit (Secret stage 09): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it
; to state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck0F6A5EF:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart0F6A60F 70:AE0F
; WHAT IT DOES: Starts the pickup (Secret stage 09): its record, a timer of $C0, its place, list channel $81 and script $82,
; the CD faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart0F6A60F:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    lda #$C0
    sec
    sbc ScrollX
    rep #$20
    .a16
    and #$00FF
    sta OBJ_X,y
    lda #$0030
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$81
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$82
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait0F6A654 70:AE54
; WHAT IT DOES: The pickup waits (Secret stage 09): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $AE68; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait0F6A654:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0F6A_AE68)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts0F6A671 70:AE71
; WHAT IT DOES: The pickup's first round (Secret stage 09): each time its frame list ends, script $83 plus its count is
; started; after 6, the count is cleared, the frame set to $01 and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts0F6A671:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0F6A_AE68)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$83
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts0F6A6A1 70:AEA1
; WHAT IT DOES: The pickup's second round (Secret stage 09): every fourth frame script $89 plus its count; after 8, the
; pieces are spawned, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn0F6A6CA. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts0F6A6A1:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$89
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn0F6A6CA
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn0F6A6CA 70:AECA
; WHAT IT DOES: Starts up to eight objects of kind $23 in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn0F6A6CA:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$23
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall0F6A6E4 70:AEE4
; WHAT IT DOES: The pickup falls (Secret stage 09): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall0F6A6E4:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0F6A_AF17)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest0F6A6FF 70:AEFF
; WHAT IT DOES: The landed pickup (Secret stage 09): its frames play; on frame $0D sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest0F6A6FF:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames0F6A_AF17)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$0D
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase0F6A756 70:AF56
; WHAT IT DOES: The pickup's last state (Secret stage 09): its graphics erode while its count runs; then the stage's sub-
; step becomes 6 and the object is cleared.
; HOW: ErodePatterns0F6D66D, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase0F6A756:
.a8
.i8
    jsr ErodePatterns0F6D66D
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; @original ErodePatterns0F6D66D 71:C66D
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern0F6D679, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns0F6D66D:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern0F6D679
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original ErodePatterns10CA2E7 70:AAE7
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern10CA2F3, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns10CA2E7:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern10CA2F3
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original SubStepPickup10CA723 70:AF23
; WHAT IT DOES: The pickup of Secret stage 0A: the hit check, then the handler of its state (start, wait, two rounds of
; scripts, fall, rest, erase).
; HOW: SubStepPickupHitCheck10CA746, then JumpByStateTableBody with the table at $AF38. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup10CA723:
.a8
.i8
    jsr SubStepPickupHitCheck10CA746
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup10CA723States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck10CA746 70:AF46
; WHAT IT DOES: The pickup's hit (Secret stage 0A): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it
; to state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck10CA746:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart10CA766 70:AF66
; WHAT IT DOES: Starts the pickup (Secret stage 0A): its record, a timer of $C0, its place, list channel $81 and script $A0,
; the CD faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart10CA766:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX
    rep #$20
    .a16
    eor #$FFFF
    sec
    adc #$0470
    sta OBJ_X,y
    lda #$0028
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$81
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$A0
    ldx #$08
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait10CA7B0 70:AFB0
; WHAT IT DOES: The pickup waits (Secret stage 0A): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $AFC4; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait10CA7B0:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames10CA_AFC4)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts10CA7CD 70:AFCD
; WHAT IT DOES: The pickup's first round (Secret stage 0A): each time its frame list ends, script $A1 plus its count is
; started; after 6, the count is cleared, the frame set to $01 and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts10CA7CD:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames10CA_AFC4)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$A1
    ldx #$08
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts10CA7FD 70:AFFD
; WHAT IT DOES: The pickup's second round (Secret stage 0A): every fourth frame script $A7 plus its count; after 8, the
; pieces are spawned, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn10CB026. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts10CA7FD:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$A7
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn10CB026
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn10CB026 70:B026
; WHAT IT DOES: Starts up to eight objects of kind $2A in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn10CB026:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$2A
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall10CB040 70:B040
; WHAT IT DOES: The pickup falls (Secret stage 0A): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall10CB040:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames10CA_B073)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest10CB05B 70:B05B
; WHAT IT DOES: The landed pickup (Secret stage 0A): its frames play; on frame $0D sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest10CB05B:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames10CA_B073)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$0D
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase10CB0B2 70:B0B2
; WHAT IT DOES: The pickup's last state (Secret stage 0A): its graphics erode while its count runs; then the stage's sub-
; step becomes 6 and the object is cleared.
; HOW: ErodePatterns10CA2E7, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase10CB0B2:
.a8
.i8
    jsr ErodePatterns10CA2E7
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; @original SubStepPickup13FA6E6 70:AEE6
; WHAT IT DOES: The pickup of Secret stage 0C: the hit check, then the handler of its state (start, wait, two rounds of
; scripts, fall, rest, erase).
; HOW: SubStepPickupHitCheck13FA709, then JumpByStateTableBody with the table at $AEFB. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup13FA6E6:
.a8
.i8
    jsr SubStepPickupHitCheck13FA709
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup13FA6E6States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck13FA709 70:AF09
; WHAT IT DOES: The pickup's hit (Secret stage 0C): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it
; to state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck13FA709:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart13FA729 70:AF29
; WHAT IT DOES: Starts the pickup (Secret stage 0C): its record, a timer of $C0, its place, list channel $85 and script $91,
; the CD faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart13FA729:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    lda #$C0
    sec
    sbc ScrollX
    rep #$20
    .a16
    and #$00FF
    sta OBJ_X,y
    lda #$0030
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$85
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$91
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait13FA76E 70:AF6E
; WHAT IT DOES: The pickup waits (Secret stage 0C): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $AF82; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait13FA76E:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames13FA_AF82)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts13FA78B 70:AF8B
; WHAT IT DOES: The pickup's first round (Secret stage 0C): each time its frame list ends, script $92 plus its count is
; started; after 6, the count is cleared, the frame set to $02 and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts13FA78B:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames13FA_AF82)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$92
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$02
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts13FA7BB 70:AFBB
; WHAT IT DOES: The pickup's second round (Secret stage 0C): every fourth frame script $98 plus its count; after 8, the
; pieces are spawned, the raster effect turned off, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn13FA7E8. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts13FA7BB:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$98
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn13FA7E8
    stz <zRasterEffect
    stz <zRasterArg
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn13FA7E8 70:AFE8
; WHAT IT DOES: Starts up to eight objects of kind $44 in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn13FA7E8:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$44
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall13FB002 70:B002
; WHAT IT DOES: The pickup falls (Secret stage 0C): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall13FB002:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames13FA_B035)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest13FB01D 70:B01D
; WHAT IT DOES: The landed pickup (Secret stage 0C): its frames play; on frame $0E sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest13FB01D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames13FA_B035)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$0E
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase13FB074 70:B074
; WHAT IT DOES: The pickup's last state (Secret stage 0C): its graphics erode while its count runs; then the stage's sub-
; step becomes 6 and the object is cleared.
; HOW: ErodePatterns13FD5E8, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase13FB074:
.a8
.i8
    jsr ErodePatterns13FD5E8
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; @original ErodePatterns13FD5E8 71:C5E8
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern13FD5F4, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns13FD5E8:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern13FD5F4
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original ErodePatterns16CA2AA 70:AAAA
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern16CA2B6, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns16CA2AA:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern16CA2B6
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original SubStepPickup16CA6FC 70:AEFC
; WHAT IT DOES: The pickup of Secret stage 0E: the hit check, then the handler of its state (start, wait, two rounds of
; scripts, fall, rest, erase).
; HOW: SubStepPickupHitCheck16CA71F, then JumpByStateTableBody with the table at $AF11. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup16CA6FC:
.a8
.i8
    jsr SubStepPickupHitCheck16CA71F
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup16CA6FCStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck16CA71F 70:AF1F
; WHAT IT DOES: The pickup's hit (Secret stage 0E): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it
; to state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck16CA71F:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart16CA73F 70:AF3F
; WHAT IT DOES: Starts the pickup (Secret stage 0E): its record, a timer of $C0, its place, list channel $81 and script $87,
; the CD faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart16CA73F:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0080
    sta OBJ_X,y
    lda #$0018
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$81
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$87
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait16CA780 70:AF80
; WHAT IT DOES: The pickup waits (Secret stage 0E): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $AF94; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait16CA780:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames16CA_AF94)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts16CA79D 70:AF9D
; WHAT IT DOES: The pickup's first round (Secret stage 0E): each time its frame list ends, script $88 plus its count is
; started; after 6, the count is cleared, the frame set to $01 and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts16CA79D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames16CA_AF94)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$88
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts16CA7CD 70:AFCD
; WHAT IT DOES: The pickup's second round (Secret stage 0E): every fourth frame script $8E plus its count; after 8, the
; pieces are spawned, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn16CA7F6. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts16CA7CD:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$8E
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn16CA7F6
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn16CA7F6 70:AFF6
; WHAT IT DOES: Starts up to eight objects of kind $2A in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn16CA7F6:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$2A
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall16CB010 70:B010
; WHAT IT DOES: The pickup falls (Secret stage 0E): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall16CB010:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames16CA_B043)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest16CB02B 70:B02B
; WHAT IT DOES: The landed pickup (Secret stage 0E): its frames play; on frame $0D sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest16CB02B:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames16CA_B043)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$0D
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase16CB082 70:B082
; WHAT IT DOES: The pickup's last state (Secret stage 0E): its graphics erode while its count runs; then the stage's sub-
; step becomes 6 and the object is cleared.
; HOW: ErodePatterns16CA2AA, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase16CB082:
.a8
.i8
    jsr ErodePatterns16CA2AA
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; @original ErodePatterns18DA272 70:AA72
; WHAT IT DOES: Erodes the eight patterns.
; HOW: X 0 to 7 through ErodePattern18DA27E, X kept on the stack. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: nothing. Exit: X restored, N and Z from it; C 1; else as the last pattern.
ErodePatterns18DA272:
.a8
.i8
    phx
    ldx #$00
@at0:
    CALL ErodePattern18DA27E
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original SubStepPickup18DA704 70:AF04
; WHAT IT DOES: The pickup of Stage 10: the hit check, then the handler of its state (start, wait, two rounds of scripts,
; fall, rest, erase).
; HOW: SubStepPickupHitCheck18DA727, then JumpByStateTableBody with the table at $AF19. Converted instruction for
; instruction. The handler address comes from a @disc code table, loaded and stored as one 16-bit word (zTemp00-01); xba then gives A the handler's high byte with N and Z from it, as the original left them.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled state, C the state's bit 7.
SubStepPickup18DA704:
.a8
.i8
    jsr SubStepPickupHitCheck18DA727
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda SubStepPickup18DA704States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SubStepPickupHitCheck18DA727 70:AF27
; WHAT IT DOES: The pickup's hit (Stage 10): in states under 6, a pending hit of 1 to 4 plays sound $0B and takes it to
; state 6 for 16 frames.
; HOW: Compares of the state and OBJ_HIT_TAKEN; SoundCommand through its vector. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X object. Exit: as the last compare, or A 6 with the flags of its load. The Y the sound command pushes and pulls
; back is given as 0: nothing reads that stack byte.
SubStepPickupHitCheck18DA727:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    lda #$0B
    CALL VecSoundCommand
    lda #$10
    sta OBJ_PICKUP_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupStart18DA747 70:AF47
; WHAT IT DOES: Starts the pickup (Stage 10): its record, a timer of $C0, its place, list channel $90 and script $89, the CD
; faded, zField8E bit 3 set, zFadeSound $5C, and with no time slowing all sound stopped and $5C played.
; HOW: The calls through the kernel's vectors and cd_fade. Converted instruction for instruction. The slot position words
; are written as 16-bit words (OBJ_X, OBJ_Y: slot doubled in Y, Y kept; the 8-bit difference with ScrollX is zero-extended, as the original stores a zero high byte). Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupStart18DA747:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_PICKUP_TIMER,x
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0080
    sta OBJ_X,y
    lda #$0018
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    phx
    lda #$90
    ldx #$05
    CALL VecStartListChannelKind2
    lda #$89
    ldx #$08
    CALL VecStartScriptSlotKind1
    lda #$0C
    CALL BiosCdFade
    lda #$08
    tsb <zField8E
    lda #$5C
    sta <zFadeSound
    ldx TimeSlowMode
    bne @at0
    CALL VecStopSound
    lda #$5C
    CALL VecSoundCommand
@at0:
    plx
    rts

; @original SubStepPickupWait18DA788 70:AF88
; WHAT IT DOES: The pickup waits (Stage 10): its frames play while its timer counts down, then the next state.
; HOW: StepObjectFrames on the list at $AF9C; DEC; INC of the state at zero. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StepObjectFrames, N and Z from the count or the new state.
SubStepPickupWait18DA788:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames18DA_AF9C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupFirstScripts18DA7A5 70:AFA5
; WHAT IT DOES: The pickup's first round (Stage 10): each time its frame list ends, script $8A plus its count is started;
; after 6, the count is cleared, the frame set to $01 and the next state.
; HOW: StepObjectFrames, StartScriptSlotKind1 through its vector, INC and compare. Converted instruction for instruction.
; The frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupFirstScripts18DA7A5:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames18DA_AF9C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$8A
    ldx #$08
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$06
    bcc @at0
    stz OBJ_PICKUP_COUNT,x
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSecondScripts18DA7D5 70:AFD5
; WHAT IT DOES: The pickup's second round (Stage 10): every fourth frame script $90 plus its count; after 8, the pieces are
; spawned, the object made hittable and the next state.
; HOW: zWaveCounter's bits, StartScriptSlotKind1, SubStepPickupSpawn18DA7FE. Converted instruction for instruction. Routines
; of other files are CALLed.
; Entry: X object. Exit: as the last call or compare; X kept.
SubStepPickupSecondScripts18DA7D5:
.a8
.i8
    lda <zWaveCounter
    and #$03
    bne @at0
    phx
    lda OBJ_PICKUP_COUNT,x
    clc
    adc #$90
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_PICKUP_COUNT,x
    lda OBJ_PICKUP_COUNT,x
    cmp #$08
    bcc @at0
    jsr SubStepPickupSpawn18DA7FE
    lda #$01
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupSpawn18DA7FE 70:AFFE
; WHAT IT DOES: Starts up to eight objects of kind $31 in free slots from $20, each holding this object's slot.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace and the slot stored, for X 0 to 7 while a slot is free. Converted instruction
; for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: X restored, N and Z from it; A, Y, C and V as the calls left them.
SubStepPickupSpawn18DA7FE:
.a8
.i8
    stx <zTemp00
    phx
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$31
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_PICKUP_TIMER,y
    inx
    cpx #$08
    bcc @at1
@at0:
    plx
    rts

; @original SubStepPickupFall18DB018 70:B018
; WHAT IT DOES: The pickup falls (Stage 10): its frames play; on landing sound $2C and the next state.
; HOW: StepObjectFrames, StopOnLanding, SoundCommand through their vectors. Converted instruction for instruction. The frame
; list is the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as StopOnLanding, or as the sound with N and Z from the new state. The Y the sound command pushes
; and pulls back is given as 0: nothing reads that stack byte.
SubStepPickupFall18DB018:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames18DA_B04B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$00
    CALL VecStopOnLanding
    bcc @at0
    lda #$2C
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original SubStepPickupRest18DB033 70:B033
; WHAT IT DOES: The landed pickup (Stage 10): its frames play; on frame $0D sound $51.
; HOW: StepObjectFrames, a compare of the frame, SoundCommand through its vector. Converted instruction for instruction. The
; frame list address is stored as one 16-bit word (zTemp10-11), the address of its @disc copy in this file. Routines of other files are CALLed.
; Entry: X object. Exit: as the compare or the sound. The Y the sound command pushes and pulls back is given as 0: nothing
; reads that stack byte.
SubStepPickupRest18DB033:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(PickupFrames18DA_B04B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_FRAME,x
    cmp #$0D
    bne @at0
    lda #$51
    CALL VecSoundCommand
@at0:
    rts

; @original SubStepPickupErase18DB08A 70:B08A
; WHAT IT DOES: The pickup's last state (Stage 10): its graphics erode while its count runs; then the stage's sub-step
; becomes 6 and the object is cleared.
; HOW: ErodePatterns18DA272, DEC of the count, and a tail JMP to ClearObject. Converted instruction for instruction.
; Entry: X object. Exit: counting: N and Z from the count; else A 6; X kept, the rest as the erosion.
SubStepPickupErase18DB08A:
.a8
.i8
    jsr ErodePatterns18DA272
    dec OBJ_PICKUP_TIMER,x
    bne @at0
    lda #$06
    sta <zSubStep
    JUMP VecClearObject
@at0:
    rts

; The tables this file reads from the disc (tools/snes/logic/gamegen.py makes them; each group below is one overlay: the memory after loading that stage).
; @disc load stage 16
; @disc bytes PickupFrames18DA_AF9C 70:AF9C 9
; @disc bytes PickupFrames18DA_B04B 70:B04B 63
; @disc code SubStepPickup18DA704States 70:AF19 7 pick=AF47:SubStepPickupStart18DA747,AF88:SubStepPickupWait18DA788,AFA5:SubStepPickupFirstScripts18DA7A5,AFD5:SubStepPickupSecondScripts18DA7D5,B018:SubStepPickupFall18DB018,B033:SubStepPickupRest18DB033,B08A:SubStepPickupErase18DB08A
; @disc load stage 19
; @disc bytes PickupFrames05CA_AF2C 70:AF2C 9
; @disc bytes PickupFrames05CA_AFDB 70:AFDB 63
; @disc code SubStepPickup05CA690States 70:AEA5 7 pick=AED3:SubStepPickupStart05CA6D3,AF18:SubStepPickupWait05CA718,AF35:SubStepPickupFirstScripts05CA735,AF65:SubStepPickupSecondScripts05CA765,AFA8:SubStepPickupFall05CA7A8,AFC3:SubStepPickupRest05CA7C3,B01A:SubStepPickupErase05CB01A
; @disc load stage 20
; @disc bytes PickupFrames072A_AF5C 70:AF5C 9
; @disc bytes PickupFrames072A_B00B 70:B00B 63
; @disc code SubStepPickup072A6C4States 70:AED9 7 pick=AF07:SubStepPickupStart072A707,AF48:SubStepPickupWait072A748,AF65:SubStepPickupFirstScripts072A765,AF95:SubStepPickupSecondScripts072A795,AFD8:SubStepPickupFall072A7D8,AFF3:SubStepPickupRest072A7F3,B04A:SubStepPickupErase072B04A
; @disc load stage 21
; @disc bytes PickupFrames088C_C068 71:C068 9
; @disc bytes PickupFrames088C_C117 71:C117 63
; @disc code SubStepPickup088C7CBStates 70:BFE0 7 pick=C00E:SubStepPickupStart088D00E,C054:SubStepPickupWait088D054,C071:SubStepPickupFirstScripts088D071,C0A1:SubStepPickupSecondScripts088D0A1,C0E4:SubStepPickupFall088D0E4,C0FF:SubStepPickupRest088D0FF,C156:SubStepPickupErase088D156
; @disc load stage 22
; @disc bytes PickupFrames09EC_BDAD 70:BDAD 9
; @disc bytes PickupFrames09EC_BE60 70:BE60 63
; @disc code SubStepPickup09EC511States 70:BD26 7 pick=BD54:SubStepPickupStart09EC554,BD99:SubStepPickupWait09EC599,BDB6:SubStepPickupFirstScripts09EC5B6,BDE6:SubStepPickupSecondScripts09EC5E6,BE2D:SubStepPickupFall09EC62D,BE48:SubStepPickupRest09EC648,BE9F:SubStepPickupErase09EC69F
; @disc load stage 23
; @disc bytes PickupFrames0B4A_B1B7 70:B1B7 9
; @disc bytes PickupFrames0B4A_B266 70:B266 63
; @disc code SubStepPickup0B4B11BStates 70:B130 7 pick=B15E:SubStepPickupStart0B4B15E,B1A3:SubStepPickupWait0B4B1A3,B1C0:SubStepPickupFirstScripts0B4B1C0,B1F0:SubStepPickupSecondScripts0B4B1F0,B233:SubStepPickupFall0B4B233,B24E:SubStepPickupRest0B4B24E,B2A5:SubStepPickupErase0B4B2A5
; @disc load stage 24
; @disc bytes PickupFrames0CAA_AF78 70:AF78 9
; @disc bytes PickupFrames0CAA_B027 70:B027 63
; @disc code SubStepPickup0CAA6DCStates 70:AEF1 7 pick=AF1F:SubStepPickupStart0CAA71F,AF64:SubStepPickupWait0CAA764,AF81:SubStepPickupFirstScripts0CAA781,AFB1:SubStepPickupSecondScripts0CAA7B1,AFF4:SubStepPickupFall0CAA7F4,B00F:SubStepPickupRest0CAB00F,B066:SubStepPickupErase0CAB066
; @disc load stage 25
; @disc bytes PickupFrames0E0A_AD3C 70:AD3C 9
; @disc bytes PickupFrames0E0A_ADEB 70:ADEB 63
; @disc code SubStepPickup0E0A4A0States 70:ACB5 7 pick=ACE3:SubStepPickupStart0E0A4E3,AD28:SubStepPickupWait0E0A528,AD45:SubStepPickupFirstScripts0E0A545,AD75:SubStepPickupSecondScripts0E0A575,ADB8:SubStepPickupFall0E0A5B8,ADD3:SubStepPickupRest0E0A5D3,AE2A:SubStepPickupErase0E0A62A
; @disc load stage 26
; @disc bytes PickupFrames0F6A_AE68 70:AE68 9
; @disc bytes PickupFrames0F6A_AF17 70:AF17 63
; @disc code SubStepPickup0F6A5CCStates 70:ADE1 7 pick=AE0F:SubStepPickupStart0F6A60F,AE54:SubStepPickupWait0F6A654,AE71:SubStepPickupFirstScripts0F6A671,AEA1:SubStepPickupSecondScripts0F6A6A1,AEE4:SubStepPickupFall0F6A6E4,AEFF:SubStepPickupRest0F6A6FF,AF56:SubStepPickupErase0F6A756
; @disc load stage 27
; @disc bytes PickupFrames10CA_AFC4 70:AFC4 9
; @disc bytes PickupFrames10CA_B073 70:B073 63
; @disc code SubStepPickup10CA723States 70:AF38 7 pick=AF66:SubStepPickupStart10CA766,AFB0:SubStepPickupWait10CA7B0,AFCD:SubStepPickupFirstScripts10CA7CD,AFFD:SubStepPickupSecondScripts10CA7FD,B040:SubStepPickupFall10CB040,B05B:SubStepPickupRest10CB05B,B0B2:SubStepPickupErase10CB0B2
; @disc load stage 29
; @disc bytes PickupFrames13FA_AF82 70:AF82 9
; @disc bytes PickupFrames13FA_B035 70:B035 63
; @disc code SubStepPickup13FA6E6States 70:AEFB 7 pick=AF29:SubStepPickupStart13FA729,AF6E:SubStepPickupWait13FA76E,AF8B:SubStepPickupFirstScripts13FA78B,AFBB:SubStepPickupSecondScripts13FA7BB,B002:SubStepPickupFall13FB002,B01D:SubStepPickupRest13FB01D,B074:SubStepPickupErase13FB074
; @disc load stage 31
; @disc bytes PickupFrames16CA_AF94 70:AF94 9
; @disc bytes PickupFrames16CA_B043 70:B043 63
; @disc code SubStepPickup16CA6FCStates 70:AF11 7 pick=AF3F:SubStepPickupStart16CA73F,AF80:SubStepPickupWait16CA780,AF9D:SubStepPickupFirstScripts16CA79D,AFCD:SubStepPickupSecondScripts16CA7CD,B010:SubStepPickupFall16CB010,B02B:SubStepPickupRest16CB02B,B082:SubStepPickupErase16CB082
