#include "data/stage2s_data.h"

// Expose the immutable frame lists without the C-only table declarations.
FrameList courtyard_light_list(void) { return stage2s_data.struck_list; }
#include "courtyard_data.h"

struct CourtyardData read_courtyard(void) {
    const Stage2sData* d=&stage2s_data;
    return (struct CourtyardData){
        d->boss_lists[BOSS_LIST_ENTER],d->boss_lists[BOSS_LIST_SWOOP],
        d->boss_lists[BOSS_LIST_WALK],d->boss_lists[BOSS_LIST_TURN],
        d->boss_lists[BOSS_LIST_CROUCH],d->boss_lists[BOSS_LIST_RISE],
        d->boss_lists[BOSS_LIST_DROP],d->boss_lists[BOSS_LIST_SWEEP],
        d->boss_lists[BOSS_LIST_THROW],d->boss_lists[BOSS_LIST_SINK],
        d->boss_walk_speeds,d->boss_jump_vxs,d->boss_attack_picks,d->boss_frame_lists,
        d->boss_attr_counts,d->boss_attrs,d->boss_throw_counts,
        d->bouncer_list,d->bouncer_fall_list,d->bouncer_end_list,d->fall_list,d->run_list,
        d->follow_vxs,d->aim_steps,
        d->bouncer_launch_vxs,d->bouncer_vx_afters,d->bouncer_vxs,d->bouncer_vys,
        d->launch_vxs,d->launch_vxs_after,d->turn_speeds
    };
}
int courtyard_fling(unsigned index,int vertical) {
    Stage2sSpeed v=stage2s_data.flings[index];
    return vertical ? v.vy : v.vx;
}
unsigned courtyard_pattern(unsigned pattern,unsigned index) {
    TileWord at=stage2s_data.boss_patterns[pattern][index];
    return 16*at.tile+at.word;
}
int courtyard_piece_speed(unsigned index,int vertical) {
    Stage2sPair v=stage2s_data.boss_throw_speeds[index];
    return vertical ? v.vy : v.vx;
}
