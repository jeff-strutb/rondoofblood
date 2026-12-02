/*
 * stage5_a.h: zStage 5's first piece of objects (the record's stage05_objects_a.c, runs A8BC to B546, and the kinds of
 * enemies_stage05_temp.c that lie with it): kinds $17, $20, $21, $22, $24, $29, $31, $32, $33, $34, $35, $37, $3A, $40, $42, $43,
 * $44 and $47, and SparkOfRow093E (093E:643) that kinds of other files call. Each kind is the handler the stage's dispatch table
 * (the objects' overlay at sector 0939, its table at $AB3A) names for it; the dispatch is in stage5.c.
 */
#ifndef RONDO_STAGE5_A_H
#define RONDO_STAGE5_A_H

#include "object/object.h"

void stage5_kind_17(unsigned slot);     /* @routine 093A:01D TilePieceObject093A (stage5_a_tile.c) */
void stage5_kind_20(unsigned slot);     /* @routine 093A:689 PictureByArgument093A */
void stage5_kind_21(unsigned slot);     /* @routine 093B:0F6 StartWithFrame1A */
void stage5_kind_22(unsigned slot);     /* @routine 093B:104 CrumblingColumn093A */
/* @routine 093B:0CF ExitWhenDoorHit093A (kind $24; stage5_e.c's ReadyDoorThenExit goes into it too) is stage5_exit_when_door_hit in stage5.h */
void stage5_kind_24(unsigned slot);
void stage5_kind_29(unsigned slot);     /* @routine 093C:5C4 StartThenAnimateAndExpire */
void stage5_kind_31(unsigned slot);     /* @routine 093B:21A WavingBackdrop093A */
void stage5_kind_32(unsigned slot);     /* @routine 093B:3D7 ByState093AB3D7 */
void stage5_kind_33(unsigned slot);     /* @routine 093A:745 BannerSpelledOut093A */
void stage5_kind_34(unsigned slot);     /* @routine 093D:76B StartWithFrameAndFace */
void stage5_kind_35(unsigned slot);     /* @routine 093D:7A0 StartThenBlinkAndExpire */
void stage5_kind_37(unsigned slot);     /* @routine 093B:1A5 FallingStone093A */
void stage5_kind_3a(unsigned slot);     /* @routine 093A:6CE BreakableWall093A */
void stage5_kind_40(unsigned slot);     /* @routine 093B:478 PlatformOnWater093A */
void stage5_kind_42(unsigned slot);     /* @routine 093A:6B1 ContactPicture093A */
void stage5_kind_43(unsigned slot);     /* @routine 093A:69D StartScriptAndVanish093A */
void stage5_kind_44(unsigned slot);     /* @routine 093B:4C3 ShowOnScreenAndWrapX */
void stage5_kind_47(unsigned slot);     /* @routine 093B:525 LoomingPicture093A */

#endif
