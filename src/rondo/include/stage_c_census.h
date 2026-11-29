/* The stage overlay of disc sectors 03CD to 03D0, which no read the game makes can load (stage_c_census.c). */
#ifndef RONDO_STAGE_C_CENSUS_H
#define RONDO_STAGE_C_CENSUS_H

#include <stdbool.h>
#include <stdint.h>
#include "stage_map.h"

#include "stage_b_census.h"

StageRegs StageEntryA3CD(StageRegs r);
StageRegs StageEntryB3CD(StageRegs r);
StageRegs StageEntryC3CD(StageRegs r);
StageRegs StageEntryD3CD(StageRegs r);
StageRegs StageEntryE3CD(StageRegs r);
StageRegs StageEntryF3CD(StageRegs r);
StageRegs StageSubModeStep3CD(StageRegs r);
StageRegs StageFrameA0003CD(StageRegs r);
StageRegs StageFrameA0093CD(StageRegs r);
StageRegs StageFrameA08D3CD(StageRegs r);
StageRegs StageFrameA0673CD(StageRegs r);
StageRegs DemoStart3CD(StageRegs r);
StageRegs DemoAdvance3CD(StageRegs r);
StageRegs DemoStep3CD(StageRegs r);
StageRegs DemoPlay3CD(StageRegs r);
StageRegs StageSubModeStart3CD(StageRegs r);
StageRegs StageFadeTimer3CD(StageRegs r);
StageRegs StagePauseToggle3CD(StageRegs r);
TallyWaitEnd StageFrameSkip3CD(StageRegs r);
StageRegs StageSubModePlay3CD(StageRegs r);
StageRegs StageSubStepDeath3CD(StageRegs r);
StageRegs StageSubStepCleared3CD(StageRegs r);
StageRegs StageSubStepFadeOut3CD(StageRegs r);
StageRegs StageSubStepFadeOutB3CD(StageRegs r);
StageRegs StageSubStepTally3CD(StageRegs r);
StageRegs StageSubModeDeath3CD(StageRegs r);
StageRegs StageDeathPhase3CD(StageRegs r);
StageRegs StageDeathRespawn3CD(StageRegs r);
StageRegs StageDeathRespawnB3CD(StageRegs r);
StageRegs StageDeathFallLeft3CD(StageRegs r);
StageRegs StageDeathFallStart3CD(StageRegs r);
StageRegs StageDeathFallBackLeft3CD(StageRegs r);
StageRegs StageDeathFallRight3CD(StageRegs r);
StageRegs StageSubModeCleared3CD(StageRegs r);
StageRegs StageClearedNextStage3CD(StageRegs r);
StageRegs StageWalkSprite3CD(StageRegs r);
StageRegs StageClearedWalkOut3CD(StageRegs r);
StageRegs StageClearedWaitObjects3CD(StageRegs r);
StageRegs StageClearedWalk3CD(StageRegs r);
StageRegs StageClearedWaitScroll3CD(StageRegs r);
StageRegs StageClearedWalkBack3CD(StageRegs r);
StageRegs StageClearedWalkOn3CD(StageRegs r);
StageRegs StageClearedBossWalk3CD(StageRegs r);
StageRegs StageBossScrollToDoor3CD(StageRegs r);
StageRegs StageBossWaitDoor3CD(StageRegs r);
StageRegs StageBossWalkOut3CD(StageRegs r);
StageRegs StageNextRouteStage3CD(StageRegs r);
StageRegs StageClearedLastWalk3CD(StageRegs r);
StageRegs StageClearedFrame3CD(StageRegs r);
StageRegs StageClearedClearBit3CD(StageRegs r);
StageRegs StageClearedWalkOff3CD(StageRegs r);
StageRegs StageClearedEnding3CD(StageRegs r);
StageRegs StageCenterPlayer3CD(StageRegs r);
StageRegs StageDeathByStep3CD(StageRegs r);
StageRegs StageDeathLeapStart3CD(StageRegs r);
StageRegs StageDeathFall3CD(StageRegs r);
StageRegs StagePauseCdThenStock3CD(StageRegs r);
StageRegs EnterStageState3CD(StageRegs r);
StageRegs StageSubModeOpening3CD(StageRegs r);
StageRegs StageLoadRowMap3CD(StageRegs r);
StageRegs StageRouteSetUpA3CD(StageRegs r);
StageRegs StageRouteSetUpB3CD(StageRegs r);
StageRegs StageResetScroll3CD(StageRegs r);
StageRegs StageLoadScreen3CD(StageRegs r);
StageRegs StageOverlayFrame3CD(StageRegs r);
StageRegs StageLevelStart3CD(StageRegs r);
StageRegs DoorHandler3CD(StageRegs r);
StageRegs DoorHandlerB3CD(StageRegs r);
StageRegs StageHudStart3CD(StageRegs r);
StageRegs StageHudStep3CD(StageRegs r);
StageRegs StageHudSound3CD(StageRegs r);
StageRegs StageHealthBarAddress3CD(StageRegs r);
StageRegs StageBossBarReset3CD(StageRegs r);
StageRegs StageBossBar3CD(StageRegs r);
StageRegs StageBossBarStep3CD(StageRegs r);
StageRegs StageBossBarAddress3CD(StageRegs r);
StageRegs StageBossBarFlash3CD(StageRegs r);
StageRegs StageBarErase3CD(StageRegs r);
StageRegs StageDrawDigit3CD(StageRegs r);
StageRegs StageDigitAddress3CD(StageRegs r);
StageRegs StagePausedSelect3CD(StageRegs r);
StageRegs StagePausedFrame3CD(StageRegs r);
StageRegs StageOpeningStart3CD(StageRegs r);
StageRegs StageOpeningStep3CD(StageRegs r);
StageRegs StageOpeningFade3CD(StageRegs r);
StageRegs StageOpeningCopyRow3CD(StageRegs r);
StageRegs StageFadeRowNext3CD(StageRegs r);
StageRegs StageFadeRowSelf3CD(StageRegs r);
StageRegs StageDrawStock3CD(StageRegs r);
StageRegs StageDrawScoreAdd3CD(StageRegs r);
StageRegs StageDrawScore3CD(StageRegs r);
StageRegs StageDrawNumber3CD(StageRegs r);
StageRegs StageUnpackList3CD(StageRegs r);
StageRegs ClearBitRowsFour3CD(StageRegs r);
StageRegs StageClearBitRows3CD(StageRegs r);
StageRegs StageSubModeTally3CD(StageRegs r);
StageRegs TallyStart3CD(StageRegs r);
StageRegs TallyBoard3CD(StageRegs r);
StageRegs TallyDigits3CD(StageRegs r);
StageRegs TallyReveal3CD(StageRegs r);
StageRegs TallyCell3CD(StageRegs r);
StageRegs TallyPause3CD(StageRegs r);
StageRegs TallyCount3CD(StageRegs r);
StageRegs TallyWaitPress3CD(StageRegs r);
StageRegs TallyStockBonus3CD(StageRegs r);
StageRegs TallyEnd3CD(StageRegs r);
StageRegs TallyHealth3CD(StageRegs r);
StageRegs TallyHearts3CD(StageRegs r);
StageRegs TallyDigitCell3CD(StageRegs r);
StageRegs StageClearWords3CD(StageRegs r);
StageRegs SetVramAddresses3CD(StageRegs r);
StageRegs SetVramWriteAddress3CD(StageRegs r);
StageRegs StageDrawPiece3CD(StageRegs r);
StageRegs StageObjectHits3CD(StageRegs r);
StageRegs StagePlaceHitBoxes3CD(StageRegs r);
StageRegs StageHitTestObject3CD(StageRegs r);
StageRegs StageHitHandler3CD(StageRegs r);
StageRegs HitKindReport3CD(StageRegs r);
StageRegs HitKindFacing3CD(StageRegs r);
StageRegs HitKindSide3CD(StageRegs r);
StageRegs StageProbePoints3CD(StageRegs r);
StageRegs StageProbeAgain3CD(StageRegs r);
StageRegs ProbeTile3CD(StageRegs r);
StageRegs TileSlopeA3CD(StageRegs r);
StageRegs TileSlopeB3CD(StageRegs r);
StageRegs TileSlopeC3CD(StageRegs r);
StageRegs TileStepRow3CD(StageRegs r);
StageRegs TileStepPair3CD(StageRegs r);
StageRegs TileRowDown3CD(StageRegs r);
StageRegs TileSlopeD3CD(StageRegs r);
StageRegs TileSlopeE3CD(StageRegs r);
StageRegs TileSlopeF3CD(StageRegs r);
StageRegs StageMapDebug3CD(StageRegs r);
StageRegs StageMapDebugPage3CD(StageRegs r);
StageRegs GateObjectStep3CD(StageRegs r);
StageRegs GateStart3CD(StageRegs r);
StageRegs GateWaitPlayer3CD(StageRegs r);
StageRegs GateWaitStep3CD(StageRegs r);
StageRegs GateOpen3CD(StageRegs r);
StageRegs GateWaitClear3CD(StageRegs r);
StageRegs GateClose3CD(StageRegs r);

void abi_StageEntryA3CD(void);
void abi_StageEntryB3CD(void);
void abi_StageEntryC3CD(void);
void abi_StageEntryD3CD(void);
void abi_StageEntryE3CD(void);
void abi_StageEntryF3CD(void);
void abi_StageSubModeStep3CD(void);
void abi_StageFrameA0003CD(void);
void abi_StageFrameA0093CD(void);
void abi_StageFrameA08D3CD(void);
void abi_StageFrameA0673CD(void);
void abi_DemoStart3CD(void);
void abi_DemoAdvance3CD(void);
void abi_DemoStep3CD(void);
void abi_DemoPlay3CD(void);
void abi_StageSubModeStart3CD(void);
void abi_StageFadeTimer3CD(void);
void abi_StagePauseToggle3CD(void);
void abi_StageFrameSkip3CD(void);
void abi_StageSubModePlay3CD(void);
void abi_StageSubStepDeath3CD(void);
void abi_StageSubStepCleared3CD(void);
void abi_StageSubStepFadeOut3CD(void);
void abi_StageSubStepFadeOutB3CD(void);
void abi_StageSubStepTally3CD(void);
void abi_StageSubModeDeath3CD(void);
void abi_StageDeathPhase3CD(void);
void abi_StageDeathRespawn3CD(void);
void abi_StageDeathRespawnB3CD(void);
void abi_StageDeathFallLeft3CD(void);
void abi_StageDeathFallStart3CD(void);
void abi_StageDeathFallBackLeft3CD(void);
void abi_StageDeathFallRight3CD(void);
void abi_StageSubModeCleared3CD(void);
void abi_StageClearedNextStage3CD(void);
void abi_StageWalkSprite3CD(void);
void abi_StageClearedWalkOut3CD(void);
void abi_StageClearedWaitObjects3CD(void);
void abi_StageClearedWalk3CD(void);
void abi_StageClearedWaitScroll3CD(void);
void abi_StageClearedWalkBack3CD(void);
void abi_StageClearedWalkOn3CD(void);
void abi_StageClearedBossWalk3CD(void);
void abi_StageBossScrollToDoor3CD(void);
void abi_StageBossWaitDoor3CD(void);
void abi_StageBossWalkOut3CD(void);
void abi_StageNextRouteStage3CD(void);
void abi_StageClearedLastWalk3CD(void);
void abi_StageClearedFrame3CD(void);
void abi_StageClearedClearBit3CD(void);
void abi_StageClearedWalkOff3CD(void);
void abi_StageClearedEnding3CD(void);
void abi_StageCenterPlayer3CD(void);
void abi_StageDeathByStep3CD(void);
void abi_StageDeathLeapStart3CD(void);
void abi_StageDeathFall3CD(void);
void abi_StagePauseCdThenStock3CD(void);
void abi_EnterStageState3CD(void);
void abi_StageSubModeOpening3CD(void);
void abi_StageLoadRowMap3CD(void);
void abi_StageRouteSetUpA3CD(void);
void abi_StageRouteSetUpB3CD(void);
void abi_StageResetScroll3CD(void);
void abi_StageLoadScreen3CD(void);
void abi_StageOverlayFrame3CD(void);
void abi_StageLevelStart3CD(void);
void abi_DoorHandler3CD(void);
void abi_DoorHandlerB3CD(void);
void abi_StageHudStart3CD(void);
void abi_StageHudStep3CD(void);
void abi_StageHudSound3CD(void);
void abi_StageHealthBarAddress3CD(void);
void abi_StageBossBarReset3CD(void);
void abi_StageBossBar3CD(void);
void abi_StageBossBarStep3CD(void);
void abi_StageBossBarAddress3CD(void);
void abi_StageBossBarFlash3CD(void);
void abi_StageBarErase3CD(void);
void abi_StageDrawDigit3CD(void);
void abi_StageDigitAddress3CD(void);
void abi_StagePausedSelect3CD(void);
void abi_StagePausedFrame3CD(void);
void abi_StageOpeningStart3CD(void);
void abi_StageOpeningStep3CD(void);
void abi_StageOpeningFade3CD(void);
void abi_StageOpeningCopyRow3CD(void);
void abi_StageFadeRowNext3CD(void);
void abi_StageFadeRowSelf3CD(void);
void abi_StageDrawStock3CD(void);
void abi_StageDrawScoreAdd3CD(void);
void abi_StageDrawScore3CD(void);
void abi_StageDrawNumber3CD(void);
void abi_StageUnpackList3CD(void);
void abi_ClearBitRowsFour3CD(void);
void abi_StageClearBitRows3CD(void);
void abi_StageSubModeTally3CD(void);
void abi_TallyStart3CD(void);
void abi_TallyBoard3CD(void);
void abi_TallyDigits3CD(void);
void abi_TallyReveal3CD(void);
void abi_TallyCell3CD(void);
void abi_TallyPause3CD(void);
void abi_TallyCount3CD(void);
void abi_TallyWaitPress3CD(void);
void abi_TallyStockBonus3CD(void);
void abi_TallyEnd3CD(void);
void abi_TallyHealth3CD(void);
void abi_TallyHearts3CD(void);
void abi_TallyDigitCell3CD(void);
void abi_StageClearWords3CD(void);
void abi_SetVramAddresses3CD(void);
void abi_SetVramWriteAddress3CD(void);
void abi_StageDrawPiece3CD(void);
void abi_StageObjectHits3CD(void);
void abi_StagePlaceHitBoxes3CD(void);
void abi_StageHitTestObject3CD(void);
void abi_StageHitHandler3CD(void);
void abi_HitKindReport3CD(void);
void abi_HitKindFacing3CD(void);
void abi_HitKindSide3CD(void);
void abi_StageProbePoints3CD(void);
void abi_StageProbeAgain3CD(void);
void abi_ProbeTile3CD(void);
void abi_TileSlopeA3CD(void);
void abi_TileSlopeB3CD(void);
void abi_TileSlopeC3CD(void);
void abi_TileStepRow3CD(void);
void abi_TileStepPair3CD(void);
void abi_TileRowDown3CD(void);
void abi_TileSlopeD3CD(void);
void abi_TileSlopeE3CD(void);
void abi_TileSlopeF3CD(void);
void abi_StageMapDebug3CD(void);
void abi_StageMapDebugPage3CD(void);
void abi_GateObjectStep3CD(void);
void abi_GateStart3CD(void);
void abi_GateWaitPlayer3CD(void);
void abi_GateWaitStep3CD(void);
void abi_GateOpen3CD(void);
void abi_GateWaitClear3CD(void);
void abi_GateClose3CD(void);

/* Byte copies of 152D routines, filed at this origin. */
StageRegs StageModeEventsStep3CD(StageRegs r);
TallyWaitEnd TallyWait3CD(StageRegs r);
StageRegs HitKindSpawn3CD(StageRegs r);
StageRegs HitKindState3CD(StageRegs r);
void abi_StageModeEventsStep3CD(void);
void abi_TallyWait3CD(void);
void abi_HitKindSpawn3CD(void);
void abi_HitKindState3CD(void);

/* The tables a build of the route and screen routines at $8000-$97FF reads: 03CD's and its table-only copies'. */
typedef struct {
    uint16_t unpack_lists, row_maps, route_a, route_b, screens, levels, next_stage, probe_lists;
} StageRouteBuild;
StageRegs StageUnpackList3CDAt(StageRegs r, const StageRouteBuild *build);
StageRegs StageLoadRowMap3CDAt(StageRegs r, const StageRouteBuild *build);
StageRegs StageRouteSetUpA3CDAt(StageRegs r, const StageRouteBuild *build);
StageRegs StageRouteSetUpB3CDAt(StageRegs r, const StageRouteBuild *build);
StageRegs StageLoadScreen3CDAt(StageRegs r, const StageRouteBuild *build);
StageRegs StageResetScroll3CDAt(StageRegs r, const StageRouteBuild *build);
StageRegs StageLevelStart3CDAt(StageRegs r, const StageRouteBuild *build);
StageRegs StageNextRouteStage3CDAt(StageRegs r, const StageRouteBuild *build);
StageRegs StageBossWalkOut3CDAt(StageRegs r, const StageRouteBuild *build);
StageRegs StageClearedWalkOn3CDAt(StageRegs r, const StageRouteBuild *build);
StageRegs StageProbePoints3CDAt(StageRegs r, const StageRouteBuild *build);
StageRegs StageProbeAgain3CDAt(StageRegs r, const StageRouteBuild *build);

/* What a build of 03CD's tally screen uses: its cells and their source table, the byte its steps wait on, where it
 * keeps the health taken in, the frame it sets for full health, its first sound, whether the reveal's end pauses, and
 * its own routines. */
typedef struct {
    uint16_t cells, cell_source, wait, health_kept, full_frame;
    uint16_t digits_run, cell_run, digit_cell_run; /* where its digits, cell and digit cell routines run */
    uint8_t start_sound;
    bool reveal_pauses;
    StageRegs (*draw_piece)(StageRegs r);
    StageRegs (*clear_words)(StageRegs r);
    StageRegs (*write_address)(StageRegs r);
    StageRegs (*set_addresses)(StageRegs r);
} TallyBuild;

StageRegs TallyCell3CDAt(StageRegs r, uint16_t at, const TallyBuild *build);

StageRegs TallyDigitCell3CDAt(StageRegs r, uint16_t at, const TallyBuild *build);

StageRegs TallyDigits3CDAt(StageRegs r, uint16_t at, const TallyBuild *build);

StageRegs TallyHealth3CDAt(StageRegs r, uint16_t at, const TallyBuild *build);

StageRegs TallyHearts3CDAt(StageRegs r, uint16_t at, const TallyBuild *build);

StageRegs TallyReveal3CDAt(StageRegs r, uint16_t at, const TallyBuild *build);

StageRegs TallyBoard3CDAt(StageRegs r, uint16_t at, const TallyBuild *build);

StageRegs TallyStart3CDAt(StageRegs r, uint16_t at, const TallyBuild *build);

StageRegs TallyPause3CDAt(StageRegs r, uint16_t at, const TallyBuild *build);

StageRegs TallyEnd3CDAt(StageRegs r, uint16_t at, const TallyBuild *build);

StageRegs StageSubModeTally031F(StageRegs r);
void abi_StageSubModeTally031F(void);
StageRegs TallyCount031F(StageRegs r);
void abi_TallyCount031F(void);
StageRegs TallyStart031F(StageRegs r);
void abi_TallyStart031F(void);
StageRegs TallyBoard031F(StageRegs r);
void abi_TallyBoard031F(void);
StageRegs TallyDigits031F(StageRegs r);
void abi_TallyDigits031F(void);
StageRegs TallyCell031F(StageRegs r);
void abi_TallyCell031F(void);
StageRegs TallyPause031F(StageRegs r);
void abi_TallyPause031F(void);
StageRegs TallyHealth031F(StageRegs r);
void abi_TallyHealth031F(void);
StageRegs TallyHearts031F(StageRegs r);
void abi_TallyHearts031F(void);
StageRegs TallyDigitCell031F(StageRegs r);
void abi_TallyDigitCell031F(void);
StageRegs TallyEnd031F(StageRegs r);
void abi_TallyEnd031F(void);
StageRegs TallyReveal031F(StageRegs r);
void abi_TallyReveal031F(void);
StageRegs TallyWaitPress031F(StageRegs r);
void abi_TallyWaitPress031F(void);
StageRegs TallyStockBonus031F(StageRegs r);
void abi_TallyStockBonus031F(void);
StageRegs TallyExtraLife031F(StageRegs r);
void abi_TallyExtraLife031F(void);
TallyWaitEnd TallyWait031F(StageRegs r);
void abi_TallyWait031F(void);
StageRegs ClearVramRows031F(StageRegs r);
void abi_ClearVramRows031F(void);

StageRegs StageDeathLeapStart3CDAt(StageRegs r, uint16_t at);

/* A build of the wait at the boss's door: where it runs, the two routines it calls, and the bytes it tests and sets. */
typedef struct { uint16_t at, frame, overlay, ready, busy, timer; } BossDoorBuild;
StageRegs StageBossWaitDoor3CDAt(StageRegs r, const BossDoorBuild *build);

/* A build of the cleared stage's wait for its objects: where it runs, the routines it calls first, the bytes it scans
 * (slots + 1 to slots + count) and the flag it clears. */
typedef struct { uint16_t at, calls[4], slots; uint8_t count; uint16_t flag; } WaitObjectsBuild;
StageRegs StageClearedWaitObjects3CDAt(StageRegs r, const WaitObjectsBuild *build);

StageRegs StageHitTestNone3CD(StageRegs r);
void abi_StageHitTestNone3CD(void);

#endif
