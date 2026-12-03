; stage0608_entries_c: asm/rondo/object/stage0608_entries_c.s converted for the SA-1 (every routine of the original).
; Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head. Frame lists and tables the routines read are the
; overlay's own bytes, read from the disc at build time by the `; @disc` lines below (the lists are the pointers StepObjectFrames takes).

.p816
.include "state.inc"
.include "slot.inc"

.export ReloadStageEntryAndScroll0A8E, DebrisFlightStep0A9A, LoadWaitAndClearWork0A9E, DebrisFlightStep0BFA
.export FollowYWithOffset0D5C

.segment "CODE"
.a8
.i8


; @disc load stage 6
; @disc bytes ReloadStageEntryAndScroll0A8ERasterReload 6B:88CE 45
; @disc bytes DebrisFlightStep0A9ASteps 70:B677 5
; @disc bytes DebrisFlightStep0A9AKinds 70:B67C 1
; @disc bytes DebrisFlightStep0A9ASpeeds 70:B67D 106
; @disc load stage 7
; @disc bytes DebrisFlightStep0BFASteps 70:B036 5
; @disc bytes DebrisFlightStep0BFAKinds 70:B03B 1
; @disc bytes DebrisFlightStep0BFASpeeds 70:B03C 260

; @original ReloadStageEntryAndScroll0A8E 6B:88FB
; WHAT IT DOES: Reloads the stage's entry with the scroll's place kept: the screen and X low byte of the scroll
; into zBiosAl and zBiosAh, the scroll's tables zeroed, the player's sprite flip cleared, the entry loaded
; (zField8E kept across it), the bank mapped and the scroll set up; where the raster effect's table says so, the
; tables are zeroed and the entry loaded again with the effect's scroll; at the end the tables are zeroed and the
; entry loaded a last time (Stage 06's $8000 overlay; stages 07 and 08 hold the same bytes here).
; HOW: TAI from the kernel's zero bytes; the calls to the routines loaded at $8952, $80B7, $A94C and $A9B1, each to
; the one the overlay holds; a table read by zRasterEffect.
; PORT: routines of other files by CALL and JUMP.
; Entry: X as the caller set it. Exit: as LoadStageEntryI at $8952, which it runs on into.
ReloadStageEntryAndScroll0A8E:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX                 ; the low byte of the first scroll X
    sta <zBiosAh
    jsr ClearScrollStateBlocks0A8E
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    CALL LoadStageEntryI
    pla
    sta <zField8E
    CALL MapOverlayBank7
    CALL StageSetUpScroll
    ldy <zRasterEffect
    lda ReloadStageEntryAndScroll0A8ERasterReload,y
    beq @at0
    jsr ClearScrollStateBlocks0A8E
    lda <zField8E
    pha
    CALL LoadStageEntryI
    pla
    sta <zField8E
    CALL StageSetUpScrollByEffect
@at0:
    jsr ClearScrollStateBlocks0A8E
    JUMP LoadStageEntryI

; WHAT IT DOES: The original's two block fills from KernelZeros (TAI), which keep A, X, Y and the flags: the 48 bytes
; from ScrollXFrac (ScrollXFrac, ScrollX, ScrollYFrac, ScrollY), and the 136 bytes from ScrollColumnBlocks.
; HOW: The first run is contiguous here too. The second is spread in this port's memory: every variable of
; asm/rondo/include/ram.inc with an address from $3E66 to $3EED is cleared by name (ScrollColumnBlocks, ScrollStepY,
; ScrollStepX, ScrollYHiScreen, ScrollXHiScreen, ScrollSpeedX, ScrollSpeedY, CameraScreenByte, CameraMode, RasterWaterWanted,
; LevelYHi, ScrollYOffset, RasterWaterLine, CameraWavePhase, ScrollXMinHi, ScrollXMaxHi, ScrollYMinHi, ScrollYMax,
; ScrollBandYFracStep).
; Entry: nothing. Exit: A, X, Y and the flags as they were.
ClearScrollStateBlocks0A8E:
    php
    pha
    phx
    ldx #$2F
@scroll:
    stz ScrollXFrac,x
    dex
    bpl @scroll
    CLEAR_ORIG_3E66_136
    plx
    pla
    plp
    rts

; @original DebrisFlightStep0A9A 70:A8BC
; WHAT IT DOES: One frame of a debris piece's flight: sound $19 and a burst, then OBJ_WORK_D counts the flight's
; steps; until the count of its record (OBJ_WORK_E) it moves by the step's speeds; then it sets its OBJ_START_ARG's
; bit in zField8F, turns into the record's next kind and stops (Stage 06's overlay).
; HOW: SoundCommand, StartDebrisBurst, table reads by the record and the step, ApplyVelocity; BitMaskFromIndex.
; PORT: the speeds' high bytes (OBJ_VX+1, OBJ_VY+1: the original sets only those) are byte accesses to those halves, the slot doubled in X; routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller left it (the sound command keeps it). Exit: X kept; no caller reads
; more (it ends an object's handler).
DebrisFlightStep0A9A:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp DebrisFlightStep0A9ASteps,y
    bcs @at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    lda DebrisFlightStep0A9ASpeeds,y
    xba
    lda DebrisFlightStep0A9ASpeeds+1,y
    phx
    pha
    txa
    asl a
    tax
    xba
    sta OBJ_VX+1,x
    pla
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    rts
@at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda DebrisFlightStep0A9AKinds,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    SLOT2X
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    XKEEP
    rts

; @original LoadWaitAndClearWork0A9E 71:C925
; WHAT IT DOES: Loads the object's record, sets a wait of $50 in OBJ_WORK_D and clears OBJ_WORK_E and OBJ_WORK_F
; (Stage 06's overlay).
; HOW: LoadObjectRecord, three stores.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadWaitAndClearWork0A9E:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$50
    sta OBJ_WORK_D,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    rts

; @original DebrisFlightStep0BFA 70:A8BC
; WHAT IT DOES: One frame of a debris piece's flight: sound $19 and a burst, then OBJ_WORK_D counts the flight's
; steps; until the count of its record (OBJ_WORK_E) it moves by the step's speeds; then it sets its OBJ_START_ARG's
; bit in zField8F, turns into the record's next kind and stops (Stage 07's overlay).
; HOW: SoundCommand, StartDebrisBurst, table reads by the record and the step, ApplyVelocity; BitMaskFromIndex.
; PORT: the speeds' high bytes (OBJ_VX+1, OBJ_VY+1: the original sets only those) are byte accesses to those halves, the slot doubled in X; routines of other files by CALL and JUMP.
; Entry: X the object; Y as the caller left it (the sound command keeps it). Exit: X kept; no caller reads
; more (it ends an object's handler).
DebrisFlightStep0BFA:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp DebrisFlightStep0BFASteps,y
    bcs @at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    lda DebrisFlightStep0BFASpeeds,y
    xba
    lda DebrisFlightStep0BFASpeeds+1,y
    phx
    pha
    txa
    asl a
    tax
    xba
    sta OBJ_VX+1,x
    pla
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    rts
@at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda DebrisFlightStep0BFAKinds,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    SLOT2X
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    XKEEP
    rts

; @original FollowYWithOffset0D5C 70:B913
; WHAT IT DOES: Takes the slot OBJ_WORK_D plus OBJ_WORK_E names into Y, then follows it as FollowYAndCount0D5C does
; (Stage 08's overlay).
; HOW: An add into Y; it runs into FollowYAndCount0D5C.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FollowYWithOffset0D5C:
.a8
.i8
    lda OBJ_WORK_D,x
    clc
    adc OBJ_WORK_E,x
    tay
    JUMP FollowYAndCount0D5C

