#include "play.hpp"
#include <cmath>
extern "C" {
#include "data/disc_data.h"
#include "data/stage2_data.h"
}
namespace singular {
void Entity::start_plank(int index,int origin_y) {
    rest_y=origin_y-stage2_data.b_raft_bob_ys[0];
    if (kind==0x4c) debris.frame=0x37;
    else {
        debris.frame=stage2_data.c_piece_slot_frames[index];
        vx=std::int16_t(stage2_data.c_piece_slot_speeds_x[index]);
        vy=std::int16_t(stage2_data.c_piece_slot_speeds_y[index]);
    }
}

bool Entity::step_plank() {
    ++age;
    vy+=0x28;
    px+=vx;
    py+=vy;
    return y()<rest_y+256;
}

RaftMotion::Action RaftMotion::step(Entity& e,PlatformPush& push,int x,int y,
        int vx,int vy,bool column,bool scrolling,bool available) {
    push={};
    if (!e.age++) {
        e.rest_x=e.x();
        e.rest_y=e.y();
        e.debris.frame=1;
        return idle;
    }
    if (e.debris.step) e.debris.play(stage2_data.b_raft_list);
    if (pieces>=4) return breakup;
    const unsigned phase=(angle/256+64)&255;
    int product=(disc_data.sine[phase&127]&511)*0xb0;
    e.vx=(phase&128 ? -product : product)>>8;
    angle+=0x180;
    if (angle>0xffff) {
        angle=0;
        e.px=e.x()*256;
        e.vx=std::int8_t(e.rest_x-e.x())*256;
    }
    if (!carrying || !scrolling) e.px+=e.vx;

    const int across=std::abs(x-e.x()),up=e.y()-y;
    const bool before=touching;
    touching=vy>=0 && across<32 && up>=12 && up<21;
    carrying=touching && !vx;
    if (touching) {
        push.top=true;
        push.depth=16-up;
        if (carrying) push.speed=e.vx;
    } else if (vy>=0 && across<=32 && up>-16 && up<12) {
        push.side=e.x()<x ? -1 : 1;
        const int inside=std::min(2,32-across);
        push.wall=push.side<0 ? 7-inside : inside;
    }
    if (bob) {
        if (bob==16) bob=0;
        else e.py=(e.rest_y+stage2_data.b_raft_bob_ys[bob++]-stage2_data.b_raft_bob_ys[0])*256;
    } else if (touching && !before && !column) {
        bob=1;
        e.debris.step=1;
        if (available) {
            ++pieces;
            return shed;
        }
    }
    return idle;
}
}
