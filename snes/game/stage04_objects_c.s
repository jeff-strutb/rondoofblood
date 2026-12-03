; Stage 4's (the overlay of sectors 07DA-07E0) object handlers: asm/rondo/object/stage04_objects_c.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached through a doubled slot register put
; round the instructions that touch them (SLOT2*/YKEEP/XKEEP: A, X, Y and every flag come back as they were).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export ByState07DABE5E, LaunchByKindOfShot07DB, StartShotByNumber07DB
.export FlyThenNextOrFall07DB, SteerBackUntilSpeed07DB, StepAndMove07DBF80
.export ByState07DABF8E, FollowBodyUntilHurt07DB, LeapByBodyFacing07DB
.export HitsThenByState07DC014, BossPartsWhenHit07DD, NothingState07DD
.export BossSetUp07DD, CircleBodyTwoBelow07DD, CountSparksThenFall07DD
.export SparksAtCounts07DD, CheckHeadThenByState07DD, FallWithoutHead07DD
.export LoadWithWait20_07DD, FlickerWaterThenNext07DD

.segment "CODE"
.a8
.i8

; @disc load stage 4
; @disc code ByState07DABE5EStates 70:BE70 4 map=4000:69,6000:6A,8000:6B pick=BE78:LaunchByKindOfShot07DB,BEFF:FlyThenNextOrFall07DB,BF40:SteerBackUntilSpeed07DB,BF80:StepAndMove07DBF80
; @disc bytes LaunchByKindOfShot07DASpeeds 70:BEC9 4
; @disc bytes LaunchByKindOfShot07DAHops 70:BECD 16
; @disc bytes StartShotByNumber07DASpeeds 70:BEF9 6
; @disc bytes FlyThenNextOrFall07DAList 70:BF2F 17
; @disc bytes SteerBackUntilSpeed07DAList 70:BF2F 17
; @disc bytes SteerBackUntilSpeed07DASteer 70:BF78 8
; @disc bytes StepAndMove07DBF80List 70:BF2F 17
; @disc code ByState07DABF8EStates 70:BFA0 4 map=4000:69,6000:6A,8000:6B pick=40D2:VecLoadObjectRecord,BFA8:FollowBodyUntilHurt07DB,BFFA:LeapByBodyFacing07DB,C00E:FallStep07DE
; @disc bytes LeapByBodyFacing07DASpeeds 71:C00C 2
; @disc code HitsThenByState07DC014States 71:C029 4 map=4000:69,6000:6A,8000:6B pick=C0A7:BossSetUp07DD,C0DB:CircleBodyTwoBelow07DD,C123:CountSparksThenFall07DD,C0A6:NothingState07DD
; @disc bytes BossSetUp07DAPlaces 71:C0D7 4
; @disc bytes CircleBodyTwoBelow07DAList 71:C11A 9
; @disc bytes SparksAtCounts07DATimes 71:C166 16
; @disc bytes SparksAtCounts07DASpeeds 71:C176 16
; @disc code CheckHeadThenByState07DAStates 71:C19B 5 map=4000:69,6000:6A,8000:6B pick=C1D4:LoadWithWait20_07DD,C1DD:FlickerWaterThenNext07DD,C25F:SwingAroundNextAndSound07DD,C123:CountSparksThenFall07DD,C0A6:NothingState07DD
; @disc bytes FlickerWaterThenNext07DAList 71:C21A 5
; @disc bytes FlickerWaterThenNext07DALevels 71:C21F 64

; Mine: SLOT2K, SLOT2XF, SLOT2YK (the slot doubled in X or Y, old register on the stack; flags kept). SLOT2F and YKEEP (slot.inc) are the same for Y := 2 * X.
; They reach ONE byte of a word (byte data); the words that carry, copy or clear are worked on as 16-bit.
.macro SLOT2K
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
.endmacro
.macro SLOT2XF
    phx
    php
    txa
    asl a
    tax
    plp
.endmacro
.macro SLOT2YK
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
.endmacro

; @original ByState07DABE5E 70:BE5E
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $BE70. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object. Exit: as the handler leaves them.
ByState07DABE5E:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState07DABE5EStates,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original LaunchByKindOfShot07DB 70:BE78
; WHAT IT DOES: Loads the record, starts it by its number ($BEDD) with a life of $48; numbers other than 2 fly level at the
; speed the table gives, number 2 hops at a speed by the player's distance. Facing left turns it.
; HOW: Speed tables. 16-bit: LaunchByKindOfShot07DASpeeds, OBJ_VX, OBJ_VY, LaunchByKindOfShot07DAHops handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LaunchByKindOfShot07DB:
.a8
.i8
    CALL VecLoadObjectRecord
    jsr StartShotByNumber07DB
    lda #$48
    sta OBJ_SWOOP_SPEED_LO,x
    lda OBJ_PIECE_PLACE,x
    cmp #$02
    beq LaunchByKindOfShot07DB_at2
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda LaunchByKindOfShot07DASpeeds,y
    sta OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
.a8
    plx
LaunchByKindOfShot07DB_at0:
    lda OBJ_FACING_LEFT,x
    beq LaunchByKindOfShot07DB_at1
    CALL VecNegateVelocityX
    lda #$01
    sta OBJ_PIECE_NEXT,x
LaunchByKindOfShot07DB_at1:
    rts
LaunchByKindOfShot07DB_at2:
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda LaunchByKindOfShot07DAHops,y
    sta OBJ_VX,x
    sep #$20
.a8
    lda #$FB
    sta OBJ_VY+1,x              ; the high byte alone (byte data)
    plx
    bra LaunchByKindOfShot07DB_at0

; @original StartShotByNumber07DB 70:BEDD
; WHAT IT DOES: Takes the speed high bytes the table gives for OBJ_PIECE_PLACE, turned when facing left, and moves one step.
; HOW: A tail jump to ApplyVelocity.
; Entry: X the object. Exit: X kept; LaunchByKindOfShot07DB reads no register after it.
StartShotByNumber07DB:
.a8
.i8
    lda OBJ_PIECE_PLACE,x
    asl a
    tay
    SLOT2XF
    lda StartShotByNumber07DASpeeds,y
    sta OBJ_VX+1,x
    lda StartShotByNumber07DASpeeds+1,y
    sta OBJ_VY+1,x
    XKEEP
    lda OBJ_FACING_LEFT,x
    beq StartShotByNumber07DB_at0
    CALL VecNegateVelocityX
StartShotByNumber07DB_at0:
    JUMP VecApplyVelocity

; @original FlyThenNextOrFall07DB 70:BEFF
; WHAT IT DOES: Steps the list at $BF2F and moves; number 2 falls by $1C, others count their life out to the next state.
; HOW: StepObjectFrames and ApplyVelocity. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlyThenNextOrFall07DB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(FlyThenNextOrFall07DAList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda OBJ_PIECE_PLACE,x
    cmp #$02
    bne FlyThenNextOrFall07DB_at0
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$001C
    sta OBJ_VY,y
    sep #$20
.a8
    ply
    rts
FlyThenNextOrFall07DB_at0:
    dec OBJ_SWOOP_SPEED_LO,x
    bne FlyThenNextOrFall07DB_at1
    inc OBJ_STATE,x
FlyThenNextOrFall07DB_at1:
    rts

; @original SteerBackUntilSpeed07DB 70:BF40
; WHAT IT DOES: Steps the list at $BF2F and moves, accelerating by the table until the speed reaches its limit, then goes on.
; HOW: A 16-bit add and a compare of both bytes. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, OBJ_VX, SteerBackUntilSpeed07DASteer handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SteerBackUntilSpeed07DB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(FlyThenNextOrFall07DAList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda OBJ_PIECE_NEXT,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_VX,x
    clc
    adc SteerBackUntilSpeed07DASteer,y
    sta OBJ_VX,x
    cmp SteerBackUntilSpeed07DASteer+2,y
    sep #$20
.a8
    beq SteerBackUntilSpeed07DB_at1
    plx
    rts
SteerBackUntilSpeed07DB_at1:
    plx
    inc OBJ_STATE,x
    rts

; @original StepAndMove07DBF80 70:BF80
; WHAT IT DOES: Steps the list at $BF2F and moves.
; HOW: A tail jump to ApplyVelocity. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StepAndMove07DBF80:
.a8
.i8
    rep #$20
.a16
    lda #.loword(FlyThenNextOrFall07DAList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    JUMP VecApplyVelocity

; @original ByState07DABF8E 70:BF8E
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $BFA0. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object. Exit: as the handler leaves them.
ByState07DABF8E:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState07DABF8EStates,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original FollowBodyUntilHurt07DB 70:BFA8
; WHAT IT DOES: Takes the next slot's attribute; once its health is under 8, clears its pace bits, this loop flag bit 1 and
; attribute, and goes on.
; HOW: Reads of slot X+1.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FollowBodyUntilHurt07DB:
.a8
.i8
    lda OBJ_SPRITE_ATTR+1,x
    sta OBJ_SPRITE_ATTR,x
    lda OBJ_HEALTH+1,x
    cmp #$08
    bcs FollowBodyUntilHurt07DB_at0
    lda OBJ_PACE+1,x
    and #$FC
    sta OBJ_PACE+1,x
    lda OBJ_LOOP_FLAGS,x
    and #$FD
    sta OBJ_LOOP_FLAGS,x
    stz OBJ_SPRITE_ATTR,x
    inc OBJ_STATE,x
FollowBodyUntilHurt07DB_at0:
    rts

; @original LeapByBodyFacing07DB 70:BFFA
; WHAT IT DOES: Rises at -2 with the X speed the next slot's facing picks, and goes on.
; HOW: A table.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LeapByBodyFacing07DB:
.a8
.i8
    SLOT2F
    lda #$FE
    sta OBJ_VY+1,y
    YKEEP
    ldy OBJ_FACING_LEFT+1,x
    lda LeapByBodyFacing07DASpeeds,y
    SLOT2K
    sta OBJ_VX+1,y
    YKEEP
    inc OBJ_STATE,x
    rts

; @original HitsThenByState07DC014 71:C014
; WHAT IT DOES: Takes the hits ($C031) and goes to the state's handler.
; HOW: A table of handlers at $C029. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object, Y as the dispatch left it (BossPartsWhenHit07DD's sound may take it). Exit: as the handler
; leaves them.
HitsThenByState07DC014:
.a8
.i8
    jsr BossPartsWhenHit07DD
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda HitsThenByState07DC014States,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original BossPartsWhenHit07DD 71:C031
; WHAT IT DOES: Under state 2: on section 2 at map X below $D0, or on status bit 7, records the event with sound $8D, drops the
; three hit boxes, stops falling and goes to state 2 with a wait of $50. Else status bit 5 clears the water level
; and puts this and the next two slots in states 3, 4 and 4.
; HOW: A 16-bit map position and status tests. Also 16-bit: OBJ_X, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object, Y the dispatch's (the sound's Y unless the event is marked). Exit: X kept;
; HitsThenByState07DC014 reads no register after it. It runs on into NothingState07DD's RTS.
BossPartsWhenHit07DD:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$02
    bcc @far1
    jmp NothingState07DD
@far1:
    lda <zField83
    cmp #$02
    bne BossPartsWhenHit07DD_at0
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX                 ; B:A the scroll's screen and low byte
    rep #$20
.a16
    clc
    adc OBJ_X,y
    sep #$20
.a8
    sta <zTemp00
    rep #$20
.a16
    sec
    sbc #$00D0
    cmp #$0030                  ; C clear: the sum from $00D0 to $00FF
    sep #$20
.a8
    bcc BossPartsWhenHit07DD_at2
BossPartsWhenHit07DD_at0:
    lda OBJ_HIT_STATUS,x
    and #$20
    beq BossPartsWhenHit07DD_at1
    stz LevelYHi
    stz RasterWaterWanted
    lda #$03
    sta OBJ_STATE,x
    lda #$04
    sta OBJ_STATE+1,x
    lda #$04
    sta OBJ_STATE+2,x
    rts
BossPartsWhenHit07DD_at1:
    lda OBJ_HIT_STATUS,x
    and #$80
    beq NothingState07DD
BossPartsWhenHit07DD_at2:
    CALL VecRecordObjectEvent
    lda #$8D
    CALL VecSoundCommand
    lda #$01
    sta <zField92
    stz OBJ_HITBOX_ON,x
    stz OBJ_HITBOX_ON+1,x
    stz OBJ_HITBOX_ON+2,x
    lda #$02
    sta OBJ_STATE,x
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    plx
    lda OBJ_LOOP_FLAGS,x
    and #$FD
    sta OBJ_LOOP_FLAGS,x
    lda #$50
    sta OBJ_PIECE_PLACE,x

; @original NothingState07DD 71:C0A6
; WHAT IT DOES: Does nothing: the handler of the state the table at $C029 gives no work.
; HOW: An RTS.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
NothingState07DD:
.a8
.i8
    rts

; @original BossSetUp07DD 71:C0A7
; WHAT IT DOES: Once the boss is beaten clears the object. Else loads the record at the X the section gives and starts a kind $AB
; and a kind $AC object in the next two slots.
; HOW: ClearObjectInY and StartObjectAtPlace. 16-bit: BossSetUp07DAPlaces, OBJ_X handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BossSetUp07DD:
.a8
.i8
    lda <zField92
    beq BossSetUp07DD_at0
    JUMP VecClearObject
BossSetUp07DD_at0:
    CALL VecLoadObjectRecord
    lda <zField83
    dec a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda BossSetUp07DAPlaces,y
    sta OBJ_X,x
    sep #$20
.a8
    plx
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$AB
    CALL VecStartObjectAtPlace
    iny
    CALL VecClearObjectInY
    lda #$AC
    CALL VecStartObjectAtPlace
    rts

; @original CircleBodyTwoBelow07DD 71:C0DB
; WHAT IT DOES: Steps the list at $C11A and places itself on a circle around the object two slots on, its height halved.
; HOW: CopyObjectPlaceBack, ApplyVelocityX $34, SetVelocityFromAngle magnitude $0600, VX halved. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, zTemp00, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CircleBodyTwoBelow07DD:
.a8
.i8
    rep #$20
.a16
    lda #.loword(CircleBodyTwoBelow07DAList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    txa
    inc a
    inc a
    tay
    CALL VecCopyObjectPlaceBack
    SLOT2F
    lda #$34
    sta OBJ_VX+1,y
    YKEEP
    CALL VecApplyVelocityX
    rep #$20
.a16
    lda #$0600
    sta <zTemp00                ; the speed word
    sep #$20
.a8
    lda OBJ_PIECE_NEXT,x
    CALL VecSetVelocityFromAngle
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_VX,x
    cmp #$8000                  ; C the sign
    ror a                       ; the speed word halved, sign kept
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    CALL VecApplyVelocity
    lda OBJ_PIECE_NEXT,x
    clc
    adc #$02
    sta OBJ_PIECE_NEXT,x
    rts

; @original CountSparksThenFall07DD 71:C123
; WHAT IT DOES: Counts out sparks ($C12C), then falls.
; HOW: ApplyGravityUnlimited and a tail jump to ApplyVelocityY.
; Entry: X the object. Exit: X as SparksAtCounts07DD leaves it; no caller reads more (it ends an object's handler).
CountSparksThenFall07DD:
.a8
.i8
    jsr SparksAtCounts07DD
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocityY

; @original SparksAtCounts07DD 71:C12C
; WHAT IT DOES: Counts OBJ_PIECE_PLACE down; at one of sixteen counts starts a kind $9D spark with sound $4E and that count's X
; speed, and moves it.
; HOW: A search of the table; X kept in zClimbStepBefore, the row in zBurstCount.
; Entry: X the object. Exit: X the object, or, when a spark started, the byte read back from zClimbStepBefore (where it
; was kept); CountSparksThenFall07DD goes on with it.
SparksAtCounts07DD:
.a8
.i8
    lda OBJ_PIECE_PLACE,x
    beq SparksAtCounts07DD_at2
    dec OBJ_PIECE_PLACE,x
    ldy #$00
SparksAtCounts07DD_at0:
    lda SparksAtCounts07DATimes,y
    cmp OBJ_PIECE_PLACE,x
    beq SparksAtCounts07DD_at1
    iny
    cpy #$10
    bcc SparksAtCounts07DD_at0
    rts
SparksAtCounts07DD_at1:
    stx <zClimbStepBefore
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc SparksAtCounts07DD_at2
    lda #$9D
    CALL VecStartObjectAtPlace
    lda #$4E
    CALL VecSoundCommand
    ldx <zBurstCount
    lda SparksAtCounts07DASpeeds,x
    SLOT2YK
    sta OBJ_VX+1,x
    XKEEP
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zClimbStepBefore
SparksAtCounts07DD_at2:
    rts

; @original CheckHeadThenByState07DD 71:C186
; WHAT IT DOES: Falls away when the part below is gone ($C1A5) and goes to the state's handler.
; HOW: A table of handlers at $C19B. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object. Exit: as the handler leaves them.
CheckHeadThenByState07DD:
.a8
.i8
    jsr FallWithoutHead07DD
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda CheckHeadThenByState07DAStates,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original FallWithoutHead07DD 71:C1A5
; WHAT IT DOES: Once the slot below no longer holds kind $AA, goes to state 3 at rest (unless there) with pace bits 3-6 and loop
; flag bit 1 cleared and a wait of $50.
; HOW: The kind of slot X-1. 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; CheckHeadThenByState07DD reads no register after it.
FallWithoutHead07DD:
.a8
.i8
    lda OBJ_KIND-1,x
    cmp #$AA
    beq FallWithoutHead07DD_at0
    lda OBJ_STATE,x
    cmp #$03
    beq FallWithoutHead07DD_at0
    lda #$03
    sta OBJ_STATE,x
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    plx
    lda OBJ_PACE,x
    and #$87
    sta OBJ_PACE,x
    lda OBJ_LOOP_FLAGS,x
    and #$FD
    sta OBJ_LOOP_FLAGS,x
    lda #$50
    sta OBJ_PIECE_PLACE,x
FallWithoutHead07DD_at0:
    rts

; @original LoadWithWait20_07DD 71:C1D4
; WHAT IT DOES: Loads the record with a wait of $20.
; HOW: LoadObjectRecord.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadWithWait20_07DD:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$20
    sta OBJ_PIECE_PLACE,x
    rts

; @original FlickerWaterThenNext07DD 71:C1DD
; WHAT IT DOES: Steps the list at $C21A, setting the water level by the player's distance and the count; at the count's end goes
; on with a wait of $20 and $80.
; HOW: A word table as in WaterLevelByDistance051B. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last). Also 16-bit: zTemp10, FlickerWaterThenNext07DALevels, RasterWaterWanted handled as words (rep/sep around the run). Flags: where A, N or Z are read after the run they are made the original's by xba.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlickerWaterThenNext07DD:
.a8
.i8
    rep #$20
.a16
    lda #.loword(FlickerWaterThenNext07DAList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_PIECE_PLACE,x
    and #$07
    asl a
    sta <zTemp00
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    and #$F0
    clc
    adc <zTemp00
    tay
    rep #$20
.a16
    lda FlickerWaterThenNext07DALevels,y
    sta RasterWaterWanted
    sep #$20
.a8
    xba
    dec OBJ_PIECE_PLACE,x
    bne FlickerWaterThenNext07DD_at0
    inc OBJ_STATE,x
    lda #$20
    sta OBJ_PIECE_PLACE,x
    lda #$80
    sta OBJ_PIECE_NEXT,x
FlickerWaterThenNext07DD_at0:
    rts
