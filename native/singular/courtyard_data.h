#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
struct FrameListData;
struct CourtyardData {
    const struct FrameListData *enter,*swoop,*walk,*turn,*crouch,*rise,*drop,*sweep,*throwing,*sink;
    const int16_t *walk_speed,*jump_speed;
    const uint8_t *attacks,*uploads,*attr_counts,*attributes,*throw_counts;
    const struct FrameListData *bounce,*fall,*land,*descend,*run;
    const int16_t *follow;
    const uint8_t *aim;
    const int16_t *launch,*after,*bounce_x,*bounce_y,*run_launch,*run_after,*turn_speed;
};
struct CourtyardData read_courtyard(void);
int courtyard_fling(unsigned index,int vertical);
unsigned courtyard_pattern(unsigned pattern,unsigned index);
int courtyard_piece_speed(unsigned index,int vertical);
const struct FrameListData* courtyard_light_list(void);
#ifdef __cplusplus
}
#endif
