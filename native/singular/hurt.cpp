#include "play.hpp"
#include "footing.hpp"
extern "C" {
#include "data/player_data.h"
}
namespace singular {
// Contact kind 2, used by the walkers and their blocks.
void Hurt::start(int state,int substate,bool from_left) {
    falling=false; previous=state; before=substate; right=from_left;
    phase=0; active=true;
}

void Hurt::step(const World& world,int& px,int& py,int facing,Animation& pose) {
    Footing terrain{world};
    auto ground=[&](bool above) {
        return terrain.floor(px/256,py/256,facing<0,above);
    };
    if (!phase) {
        int depth=ground(false);
        if (depth<0) { py+=256; depth=ground(false); }
        if (depth>=0) py-=depth*256;
        vx=vy=0;
        if (previous>=5 && previous<=8 && !player_data.climb_steps_hurt_as_standing[before]) {
            phase=3; remaining=32;
        } else if ((previous==2 || previous==10) && !before) {
            phase=1; remaining=8; pose.frame=0x72;
        } else {
            phase=2; pose.frame=0x46;
            vy=player_data.hurt_from_air_states[previous] ? -768 : -1024;
        }
    } else if (phase==3) {
        int pair=(previous-5)/2;
        pose.frame=player_data.hurt_resume_frames[pair];
        if (!--remaining) {
            active=false;
            if (before==1) {
                pose.frame=player_data.crash_end_frames[pair];
                pose.number=player_data.crash_end_animations[pair];
                pose.timer=255;
            }
        }
    } else if (phase==1) {
        vx=player_data.knock_speeds_x[right];
        int depth=ground(false);
        if (depth<0) { py+=256; depth=ground(false); }
        if (depth<0) { active=false; falling=true; vx=0; vy=768; pose.start(16); }
        else {
            py-=depth*256;
            if (!--remaining) {
                active=false; vx=0; pose.frame=14; pose.timer=255;
            }
        }
    } else if (phase==2) {
        vx=player_data.knock_speeds_x[right];
        int depth=vy>=0 ? ground(true) : -1;
        if (depth>=0) {
            py-=depth*256;
            phase=4; pose.start(7); vx=vy=0;
        } else vy=std::min(1792,vy+56);
    } else {
        int depth=ground(true);
        if (depth<0) {
            active=false; falling=true; vx=0; vy=768; pose.start(16);
        } else {
            py-=depth*256;
            pose.tick();
            if (pose.timer==255) active=false;
        }
    }
    terrain.move(px,py,vx,vy,facing<0,false,false);
}
}
