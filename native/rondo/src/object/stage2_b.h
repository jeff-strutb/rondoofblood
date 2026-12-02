/*
 * stage2_b.h: stage 2's kinds of the second slice (stage2_b.c, stage2_b_water.c, stage2_b_raft.c): the objects' overlay at $C300 to $C829
 * and the helpers other slices call (the record's stage02_objects_d.c, enemies_l6_stage04.c, enemies_l6_misc.c).
 */
#ifndef RONDO_OBJECT_STAGE2_B_H
#define RONDO_OBJECT_STAGE2_B_H

void stage2_kind_20(unsigned slot);     /* @routine 051D:40D LoadPictureByStartArg */
void stage2_kind_29(unsigned slot);     /* @routine 051D:5C8 LoadAndRecordFlipped */
void stage2_kind_2a(unsigned slot);     /* @routine 051D:624 StartScriptWhenOtherAdvances */
void stage2_kind_2b(unsigned slot);     /* @routine 051D:66E RaftOnWater */
void stage2_kind_34(unsigned slot);     /* @routine 051D:4C6 FlickerColoursThenDrawWater */
void stage2_kind_3e(unsigned slot);     /* @routine 051D:5D3 CloseScrollOnce */
void stage2_kind_3f(unsigned slot);     /* @routine 051D:484 StepListByStartArg */
void stage2_kind_40(unsigned slot);     /* @routine 051D:44D EndAfterScripts */
void stage2_kind_41(unsigned slot);     /* @routine 051D:600 MarkOtherWhenFlag */
void stage2_kind_44(unsigned slot);     /* @routine 051D:421 FadeOutWhenDoorHit */
void stage2_kind_4c(unsigned slot);     /* @routine 051D:7F6 DebrisFall */
void stage2_kind_4f(unsigned slot);     /* @routine 051D:302 FallingRubble */
void stage2_kind_50(unsigned slot);     /* @routine 051D:3C2 RisingPuff */

/* Slice C's (stage2_c.c): the record's FallAndClearBelow (051E:009), which $4C's debris uses. */
void stage2_fall_and_clear_below(unsigned slot);

#endif
