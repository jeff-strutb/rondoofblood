#include "play.hpp"
extern "C" {
#include "data/stage2_data.h"
#include "data/object_data.h"
}
namespace singular {
// A landed piece emits a puff every eighth count. The airborne list
// advances only on odd counts and switches from falling to rising at frame 0x62.
bool Entity::step_remains(const World& world) {
    if (!--delay) {
        if (flags) age=-1;
        else { role=Role::debris; kind=0x9b; debris={}; age=0; }
        return false;
    }
    if (flags) return delay%8==0;
    if (!(delay&1)) return false;
    if (debris.play(stage2_data.b_rubble_lists[argument])==Sequence::ended) age=-1;
    else if (debris.frame>=0x62) { vy=-256; py+=vy; }
    else {
        vy+=56;
        if (moveWithProbes(*this,world,4,true)&1) { flags=1; py+=16*256; }
    }
    return false;
}

static const Stage2ABox& big_box(unsigned frame) {
    if (frame<0x29 || frame>0x61) throw std::runtime_error("invalid big walker frame");
    return stage2_data.a_boxes[stage2_data.a_box_rows[frame-0x29]];
}

Walker::Action Walker::big(Entity& e,const World& world,int player,int speed,int camera,
                           bool faces_left,bool airborne,bool attacking,bool down) {
    const int rel=e.x()-camera;
    const unsigned distance=unsigned(rel)<256 && unsigned(player-camera)<256 ? std::abs(e.x()-player) : 255;
    const bool side=rel<0 || (rel<256 && rel<((player-camera)&255));
    auto box=[&] {
        auto b=big_box(pose.frame);
        dx=std::int8_t(b.dx); dy=std::int8_t(b.dy);
        half_w=b.half_w; half_h=b.half_h;
        touch=b.touch_hit; value=b.touch_value;
    };
    auto animate=[&](unsigned n) {
        auto result=pose.play(stage2_data.a_number_lists[n/2]);
        box();
        return result;
    };
    auto face=[&] {
        left=side;
        e.vx=stage2_data.a_player_side_speeds[place^side];
    };
    auto start=[&](unsigned next,unsigned entry) {
        place=entry; face(); state=next; phase=pose.step=pose.timer=0;
        if (state==6 || state==7) e.vy=(e.vy&255)-(state==6 ? 6 : 4)*256;
    };
    auto tracking=[&] { return speed && (speed<0)==left; };
    auto choose=[&] {
        if (distance<40) {
            place=0; e.vx=0; state=3; phase=pose.step=pose.timer=0;
        } else if (faces_left!=left) start(9,8);
        else if (tracking()) {
            place=0; e.vx=0; wait=64; pose.frame=0x32; box();
            state=5; pose.step=pose.timer=0;
        }
    };
    if (hit) return burst;
    switch (state) {
    case 0:
        state=4;
        damage.health=object_data_stage2.records[0x4d].health;
        break;
    case 4:
        if (!phase) { ++phase; return conceal; }
        if (phase==1) {
            if (unsigned(rel)<(e.argument&15)*16) {
                e.vx=stage2_data.a_leap_speeds[side];
                e.vy=(e.vy&255)-1024;
                ++phase;
                return emerge;
            }
        } else {
            animate(12);
            if (moveWithProbes(e,world,4,true)&1) start(2,0);
        }
        break;
    case 2: {
        auto step=animate(phase==2 ? 2 : 0);
        if (step==Sequence::held) { choose(); break; }
        if (step==Sequence::ended) {
            if (++phase==2) { ++place; face(); }
            else if (phase==3) { phase=place=0; face(); }
        }
        if (moveWithProbes(e,world,4,false)&1) choose();
        else start(7,4);
        break;
    }
    case 3:
        if (animate(6)==Sequence::ended) start(2,0);
        break;
    case 5:
        if (distance<64) start(6,2);
        else if (attacking && distance<88) {
            if (down) start(7,4); else start(8,6);
        } else if (phase) {
            if (!--wait) start(2,0);
        } else if (!tracking()) { wait=80; ++phase; }
        else if (!--wait) start(6,2);
        break;
    case 6: case 7:
        if (phase) {
            if (animate(14)==Sequence::ended) start(2,0);
        } else {
            animate(state==6 ? 10 : 16);
            if (moveWithProbes(e,world,4,true)&1) { ++phase; pose.step=pose.timer=0; }
        }
        break;
    case 8:
        moveWithProbes(e,world,4,false);
        e.vx-=stage2_data.a_slow_steps[left];
        if (animate(8)==Sequence::ended) start(2,0);
        break;
    case 9:
        if (faces_left==left) { start(6,2); break; }
        if (!phase) {
            animate(18);
            if (distance<64) { pose.step=pose.timer=0; ++phase; }
        } else {
            e.vx-=stage2_data.a_slow_steps[left];
            if (side!=left && airborne) { start(10,11); left=!left; break; }
            if (animate(4)==Sequence::ended) { start(2,0); break; }
        }
        moveWithProbes(e,world,4,false);
        break;
    case 10:
        e.vx-=stage2_data.a_slow_steps[left];
        if (animate(20)==Sequence::ended) start(2,0);
        else moveWithProbes(e,world,4,false);
        break;
    }
    return none;
}
}
