; The stage overlay's entry jumps: asm/rondo/system/overlay_vectors.s's StageVec8000_050D converted for the SA-1
; (the one Stage 0 runs that is not already in snes/game/terrain.s: StageVec8006_050D is there). Conventions:
; snes/game/player_input.s's head.

.p816
.include "state.inc"

.export StageTerrainRead, StageVecTerrainTileRead, TileReadVector0EBD
.export StageVec8000_050D, StageVec800C_050D, StageVec800F_050D, StageVec8006_071D, StageVec800C_071D, StageVec800F_071D
.export SceneVec8006_0111, StageLoadVec800C_00C1, JumpToFollowPathAndShow
.import StageModeStep026D

.segment "CODE"
.a8
.i8

; @original StageVec8000_050D 6B:8000
; WHAT IT DOES: Goes to the stage overlay's frame at $8018 (StageModeStep026D, pending: another batch's).
; HOW: One jump.
; Entry, exit: as the routine at $8018.
StageVec8000_050D:
.a8
.i8
    JUMP StageModeStep026D

; The other entry jumps of asm/rondo/system/overlay_vectors.s (StageVec8006_050D is in snes/game/terrain.s). Each is one jump to the
; routine the overlay's entry names, here a JUMP (a call and a return) to the routine's own file.

; @original StageVec800C_050D 6B:800C
; WHAT IT DOES: Goes to TerrainLookup.
; HOW: One jump.
; Entry, exit: as the routine at $95AB.
StageVec800C_050D:
.a8
.i8
    JUMP TerrainLookup

; @original StageVec800F_050D 6B:800F
; WHAT IT DOES: Goes to TerrainLookupAlt.
; HOW: One jump.
; Entry, exit: as the routine at $960B.
StageVec800F_050D:
.a8
.i8
    JUMP TerrainLookupAlt

; @original StageVec8006_071D 6B:8006
; WHAT IT DOES: Goes to the overlay's tile read at $9991.
; HOW: One jump.
; Entry, exit: as the routine at $9991.
StageVec8006_071D:
.a8
.i8
    JUMP ProbeTileRead9991

; @original StageVec800C_071D 6B:800C
; WHAT IT DOES: Goes to ProbeBoxes0720.
; HOW: One jump.
; Entry, exit: as the routine at $98BD.
StageVec800C_071D:
.a8
.i8
    JUMP ProbeBoxes0720

; @original StageVec800F_071D 6B:800F
; WHAT IT DOES: Goes to ProbeBoxesFlagged0720.
; HOW: One jump.
; Entry, exit: as the routine at $991D.
StageVec800F_071D:
.a8
.i8
    JUMP ProbeBoxesFlagged0720

; @original SceneVec8006_0111 6C:8006
; WHAT IT DOES: Goes to the scene overlay's call at $8169.
; HOW: One jump.
; Entry, exit: as the routine at $8169.
SceneVec8006_0111:
.a8
.i8
    JUMP VramListRun0111

; @original StageLoadVec800C_00C1 6B:800C
; WHAT IT DOES: Goes to the stage-load overlay's code at $91E2.
; HOW: One jump.
; Entry, exit: as the routine at $91E2.
StageLoadVec800C_00C1:
.a8
.i8
    JUMP FileMenuFrame

; @original JumpToFollowPathAndShow 70:BE6E
; WHAT IT DOES: Goes to FollowPathAndShow.
; HOW: One jump.
; Entry, exit: as the routine at $BDD0.
JumpToFollowPathAndShow:
.a8
.i8
    JUMP FollowPathAndShow

; The stage programs' terrain tile read (the vector at $8006: StageTerrainRead, StageVecTerrainTileRead, and the reads the programs
; of overlay 0EBD name TileReadVector0EBD): every program's copy reads the stage's tile entry through the video chip; the port has one
; read, the TerrainMap copy of terrain.s (snes/game/INTEGRATION.txt, item 5), so each name goes to it.
; @original StageTerrainRead 6B:8006
; WHAT IT DOES: The terrain tile entry at the point in zTemp00-03, as TerrainTileRead.
; HOW: One jump.
; Entry, exit: as TerrainTileRead.
StageTerrainRead:
.a8
.i8
StageVecTerrainTileRead:
TileReadVector0EBD:
    JUMP TerrainTileRead
