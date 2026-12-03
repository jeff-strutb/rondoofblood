/*
 * stage4_s4.h: stage 4's objects of the overlay at sectors 07DF and 07E0 ($D0xx to $D9xx), the fourth slice: kinds $32, $38, $39, $3A,
 * $3C, $3D, $40, $46, $4B (and the empty $3B), and the bat's swoop and fall that kind $2E (slice 3) runs. Each kind is the handler
 * the stage's dispatch table (the overlay's table at $AA72) names for it; the dispatch is in stage4.c. Written from the record's
 * stage04_objects_h, stage_unreached_c (the chain) and enemies_stage04_temp.
 */
#ifndef RONDO_STAGE4_S4_H
#define RONDO_STAGE4_S4_H

#include "object/object.h"
#include "object/stage4.h"

void stage4_kind_32(unsigned slot);     /* @routine 07E0:0AE FlickeringTorch07E0 */
void stage4_kind_38(unsigned slot);     /* @routine 07DF:36D StandWithBox07DF */
void stage4_kind_39(unsigned slot);     /* @routine 07DF:52D ByState07DFD52D */
void stage4_kind_3a(unsigned slot);     /* @routine 07DF:402 ByState07DFD402 */
void stage4_kind_3c(unsigned slot);     /* @routine 07E0:115 PictureByArgument07E0 */
void stage4_kind_3d(unsigned slot);     /* @routine 07E0:065 FallingSpikeTrap07E0 */
void stage4_kind_40(unsigned slot);     /* @routine 07E0:129 ByState07E0D929 */
void stage4_kind_46(unsigned slot);     /* @routine 07DF:2E4 CandleBox07DF */
void stage4_kind_4b(unsigned slot);     /* @routine 07E0:0EC RaisedWhenFlag07E0 */

/* Kind $39's states 1 to 4 (stage4_s4_chain.c), which stage4_s4.c's dispatch by state calls. */
void stage4_chain_leave_when_cleared(unsigned slot);   /* @routine 07DF:549 LeaveWhenClearedAtEnd07DF */
void stage4_chain_set_up(unsigned slot);               /* @routine 07DF:579 SetUpSlotChain07DF */
void stage4_chain_swing(unsigned slot);                /* @routine 07DF:711 SwingSlotChain07DF */
void stage4_chain_shake(unsigned slot);                /* @routine 07DF:671 ShakeAnchorOrSag07DF */

#endif
