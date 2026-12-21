#include "play.hpp"
#include "footing.hpp"
extern "C" {
#include "data/player_data.h"
}
namespace singular {
// Light contact (1) and walker contact (2).
void Hurt::start(int state,int substate,bool from_left,int kind) {
    hit=kind;
    falling=false; previous=state; before=substate; right=from_left;
    phase=0; active=true;
}

std::optional<Stair> Hurt::step(const World& world,int& px,int& py,int facing,Animation& pose,unsigned held,int scroll_y,int scroll_fraction) {
    sound=0;
    Footing terrain{world,0,0,scroll_fraction};
    auto ground=[&](bool above) {
        return terrain.floor(px/256,py/256,facing<0,above);
    };
    if (!phase) {
        sound=hit==3 ? 0x63 : 0x62;
        int depth=ground(false);
        if (depth<0) { py+=256; depth=ground(false); }
        if (depth>=0) py-=depth*256;
        vx=vy=0;
        if (hit==3) {
            const bool air=player_data.hurt_from_air_states[previous];
            if (!air) py-=3*256;
            vx=player_data.throw_speeds_x[right];
            vy=air ? -0x1b0 : -0x3b0;
            phase=7;
            pose.start(0x1f);
        } else if (previous>=5 && previous<=8 && !player_data.climb_steps_hurt_as_standing[before]) {
            phase=3; remaining=32;
        } else if ((previous==2 || previous==10) && !before) {
            phase=hit==1 ? 11 : 1; remaining=8; pose.frame=0x72;
        } else {
            if (hit==1 && before!=1 && (previous==0 || previous==1 || (previous>=5 && previous<=8))) {
                phase=6;
                pose.start(0x1e);
                return std::nullopt;
            }
            phase=2; pose.frame=0x46;
            vy=player_data.hurt_from_air_states[previous] ? -768 : -1024;
        }
    } else if (phase==7) {
        const int depth=vy>=0 && unsigned(py/256-22-scroll_y)<256 ? ground(true) : -1;
        if (depth<0) {
            vy=std::min(1792,vy+56);
            pose.tick();
        } else {
            py-=depth*256;
            vy=0;
            vx=player_data.thrown_land_speeds_x[right];
            sound=2;
            phase=8;
            pose.start(pose.timer==255 ? 0x20 : 0x21);
        }
    } else if (phase==8) {
        int depth=ground(true);
        if (depth<0) { py+=256; depth=ground(true); }
        if (depth<0) phase=7;
        else {
            py-=depth*256;
            pose.tick();
            if (pose.timer==255) { active=false; pose.frame=14; vx=0; }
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
    } else if (phase==1 || phase==11 || phase==6) {
        vx=phase==1 ? player_data.knock_speeds_x[right] : 0;
        int depth=ground(false);
        if (depth<0) { py+=256; depth=ground(false); }
        if (depth<0) { active=false; falling=true; vx=0; vy=768; pose.start(16); }
        else {
            py-=depth*256;
            if (phase==6) {
                pose.tick();
                if (pose.timer==255) { active=false; pose.start(1); }
            } else if (!--remaining) {
                active=false; vx=0; pose.frame=14; pose.timer=255;
            }
        }
    } else if (phase==2) {
        vx=player_data.knock_speeds_x[right];
        int depth=vy>=0 ? ground(true) : -1;
        if (depth>=0) {
            py-=depth*256;
            sound=2;
            phase=4; pose.start(7); vx=vy=0;
        } else {
            Stair landing;
            if (vy>=0 && terrain.can_land_on_mark(px/256,py/256,scroll_y) &&
                landing.land(world,px,py,facing,held,false,pose)) {
                sound=2;
                active=false;
                vx=vy=0;
                if (!landing.state) pose.start(1);
                return landing;
            }
            vy=std::min(1792,vy+56);
        }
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
    return std::nullopt;
}
}
