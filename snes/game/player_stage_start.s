; The stage overlays' ResetStageVariables (one copy per stage overlay, all at 6B:80CB): asm/rondo/object/player_stage_start.s
; converted for the SA-1. Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
;
; Each copy differs only in the address it points the script pointer (zScriptPtr, zScriptPtrHi: the word the demo's pad
; record is read through, StageDemoPadStep and the scene script routines) at. The two bytes are stored as the original
; stores them, the address in the stage overlay's memory: what the stage's demo record at that address becomes in the
; port is not decided by this file (see snes/game/hw/player_stage_start.txt).

.p816
.include "state.inc"

.export ResetStageVariables024D
.export ResetStageVariables050D
.export ResetStageVariables05BD
.export ResetStageVariables071D
.export ResetStageVariables07CD
.export ResetStageVariables087D
.export ResetStageVariables092D
.export ResetStageVariables09DD
.export ResetStageVariables0A8D
.export ResetStageVariables0B3D
.export ResetStageVariables0BED
.export ResetStageVariables0C9D
.export ResetStageVariables0D4D
.export ResetStageVariables0DFD
.export ResetStageVariables0EAD
.export ResetStageVariables0F5D
.export ResetStageVariables100D
.export ResetStageVariables10BD
.export ResetStageVariables116D
.export ResetStageVariables12CD
.export ResetStageVariables160D
.export ResetStageVariables16BD
.export ResetStageVariables18CD

.segment "CODE"
.a8
.i8


; @original ResetStageVariables024D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $C20D.
; HOW: One test of zGameRunning, then the stores (the stage 024D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $C2 and N from it. X, Y, C, V kept.
ResetStageVariables024D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad024D
    sta zScriptPtrBank
    lda #<DemoPad024D
    sta <zScriptPtr
    lda #>DemoPad024D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables050D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $CE66.
; HOW: One test of zGameRunning, then the stores (the stage 050D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $CE and N from it. X, Y, C, V kept.
ResetStageVariables050D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad050D
    sta zScriptPtrBank
    lda #<DemoPad050D
    sta <zScriptPtr
    lda #>DemoPad050D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables05BD 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $BE15.
; HOW: One test of zGameRunning, then the stores (the stage 05BD's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $BE and N from it. X, Y, C, V kept.
ResetStageVariables05BD:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad05BD
    sta zScriptPtrBank
    lda #<DemoPad05BD
    sta <zScriptPtr
    lda #>DemoPad05BD
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables071D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $C24E.
; HOW: One test of zGameRunning, then the stores (the stage 071D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $C2 and N from it. X, Y, C, V kept.
ResetStageVariables071D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad071D
    sta zScriptPtrBank
    lda #<DemoPad071D
    sta <zScriptPtr
    lda #>DemoPad071D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables07CD 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $DC50.
; HOW: One test of zGameRunning, then the stores (the stage 07CD's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $DC and N from it. X, Y, C, V kept.
ResetStageVariables07CD:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad07CD
    sta zScriptPtrBank
    lda #<DemoPad07CD
    sta <zScriptPtr
    lda #>DemoPad07CD
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables087D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $C3AA.
; HOW: One test of zGameRunning, then the stores (the stage 087D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $C3 and N from it. X, Y, C, V kept.
ResetStageVariables087D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad087D
    sta zScriptPtrBank
    lda #<DemoPad087D
    sta <zScriptPtr
    lda #>DemoPad087D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables092D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $DB8F.
; HOW: One test of zGameRunning, then the stores (the stage 092D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $DB and N from it. X, Y, C, V kept.
ResetStageVariables092D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad092D
    sta zScriptPtrBank
    lda #<DemoPad092D
    sta <zScriptPtr
    lda #>DemoPad092D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables09DD 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $C274.
; HOW: One test of zGameRunning, then the stores (the stage 09DD's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $C2 and N from it. X, Y, C, V kept.
ResetStageVariables09DD:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad09DD
    sta zScriptPtrBank
    lda #<DemoPad09DD
    sta <zScriptPtr
    lda #>DemoPad09DD
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables0A8D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $DDD7.
; HOW: One test of zGameRunning, then the stores (the stage 0A8D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $DD and N from it. X, Y, C, V kept.
ResetStageVariables0A8D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad0A8D
    sta zScriptPtrBank
    lda #<DemoPad0A8D
    sta <zScriptPtr
    lda #>DemoPad0A8D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables0B3D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $D46F.
; HOW: One test of zGameRunning, then the stores (the stage 0B3D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $D4 and N from it. X, Y, C, V kept.
ResetStageVariables0B3D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad0B3D
    sta zScriptPtrBank
    lda #<DemoPad0B3D
    sta <zScriptPtr
    lda #>DemoPad0B3D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables0BED 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $DA06.
; HOW: One test of zGameRunning, then the stores (the stage 0BED's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $DA and N from it. X, Y, C, V kept.
ResetStageVariables0BED:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad0BED
    sta zScriptPtrBank
    lda #<DemoPad0BED
    sta <zScriptPtr
    lda #>DemoPad0BED
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables0C9D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $C31A.
; HOW: One test of zGameRunning, then the stores (the stage 0C9D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $C3 and N from it. X, Y, C, V kept.
ResetStageVariables0C9D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad0C9D
    sta zScriptPtrBank
    lda #<DemoPad0C9D
    sta <zScriptPtr
    lda #>DemoPad0C9D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables0D4D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $D937.
; HOW: One test of zGameRunning, then the stores (the stage 0D4D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $D9 and N from it. X, Y, C, V kept.
ResetStageVariables0D4D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad0D4D
    sta zScriptPtrBank
    lda #<DemoPad0D4D
    sta <zScriptPtr
    lda #>DemoPad0D4D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables0DFD 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $C15C.
; HOW: One test of zGameRunning, then the stores (the stage 0DFD's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $C1 and N from it. X, Y, C, V kept.
ResetStageVariables0DFD:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad0DFD
    sta zScriptPtrBank
    lda #<DemoPad0DFD
    sta <zScriptPtr
    lda #>DemoPad0DFD
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables0EAD 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $B389.
; HOW: One test of zGameRunning, then the stores (the stage 0EAD's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $B3 and N from it. X, Y, C, V kept.
ResetStageVariables0EAD:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad0EAD
    sta zScriptPtrBank
    lda #<DemoPad0EAD
    sta <zScriptPtr
    lda #>DemoPad0EAD
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables0F5D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $B1F3.
; HOW: One test of zGameRunning, then the stores (the stage 0F5D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $B1 and N from it. X, Y, C, V kept.
ResetStageVariables0F5D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad0F5D
    sta zScriptPtrBank
    lda #<DemoPad0F5D
    sta <zScriptPtr
    lda #>DemoPad0F5D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables100D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $D556.
; HOW: One test of zGameRunning, then the stores (the stage 100D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $D5 and N from it. X, Y, C, V kept.
ResetStageVariables100D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad100D
    sta zScriptPtrBank
    lda #<DemoPad100D
    sta <zScriptPtr
    lda #>DemoPad100D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables10BD 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $C58C.
; HOW: One test of zGameRunning, then the stores (the stage 10BD's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $C5 and N from it. X, Y, C, V kept.
ResetStageVariables10BD:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad10BD
    sta zScriptPtrBank
    lda #<DemoPad10BD
    sta <zScriptPtr
    lda #>DemoPad10BD
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables116D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $DB63.
; HOW: One test of zGameRunning, then the stores (the stage 116D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $DB and N from it. X, Y, C, V kept.
ResetStageVariables116D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad116D
    sta zScriptPtrBank
    lda #<DemoPad116D
    sta <zScriptPtr
    lda #>DemoPad116D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables12CD 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $D25A.
; HOW: One test of zGameRunning, then the stores (the stage 12CD's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $D2 and N from it. X, Y, C, V kept.
ResetStageVariables12CD:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad12CD
    sta zScriptPtrBank
    lda #<DemoPad12CD
    sta <zScriptPtr
    lda #>DemoPad12CD
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables160D 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $D916.
; HOW: One test of zGameRunning, then the stores (the stage 160D's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $D9 and N from it. X, Y, C, V kept.
ResetStageVariables160D:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad160D
    sta zScriptPtrBank
    lda #<DemoPad160D
    sta <zScriptPtr
    lda #>DemoPad160D
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables16BD 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $BF26.
; HOW: One test of zGameRunning, then the stores (the stage 16BD's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $BF and N from it. X, Y, C, V kept.
ResetStageVariables16BD:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad16BD
    sta zScriptPtrBank
    lda #<DemoPad16BD
    sta <zScriptPtr
    lda #>DemoPad16BD
    sta <zScriptPtrHi
@done:
    rts
; @original ResetStageVariables18CD 6B:80CB
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and points the script pointer at $C373.
; HOW: One test of zGameRunning, then the stores (the stage 18CD's copy; the shared body is reset_stage_variables).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $C3 and N from it. X, Y, C, V kept.
ResetStageVariables18CD:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad18CD
    sta zScriptPtrBank
    lda #<DemoPad18CD
    sta <zScriptPtr
    lda #>DemoPad18CD
    sta <zScriptPtrHi
@done:
    rts
