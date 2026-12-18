#include "play.hpp"
#include "family.hpp"
extern "C" {
#include "data/secret_pickup_data.h"
}

namespace singular {
void Reward::step(const World& world,int left,int top,Word wave,Word& random) {
    const auto& d=*secret_pickup_tables[body.family==Family::bridge ? OBJECT_TABLES_STAGE3S : OBJECT_TABLES_STAGE2S];
    sound=0;
    if (done) return;
    if (taken && state<6) { sound=0x0b; state=6; timer=16; }
    switch (state) {
    case 0:
        if (body.family!=Family::bridge) body.family=Family::courtyard;
        body.px=(left+128)*256;
        body.py=(top+48)*256;
        timer=192; script=0x82;
        ++state;
        break;
    case 1:
        pose.play(d.wait_list);
        if (!--timer) ++state;
        break;
    case 2:
        if (pose.play(d.wait_list)==Sequence::ended) {
            script=0x83+count;
            if (++count==6) { count=0; pose.frame=1; ++state; }
        }
        break;
    case 3:
        if (!(wave&3)) {
            script=0x89+count;
            if (++count==8) { ++state; visible=true; }
        }
        break;
    case 4:
        pose.play(d.fall_list);
        if (moveWithProbes(body,world,0,true)&1) { sound=0x2c; ++state; }
        break;
    case 5:
        pose.play(d.fall_list);
        if (pose.frame==0x0d) sound=0x51;
        break;
    case 6:
        ++erosion;
        if (!--timer) { done=true; return; }
        break;
    }
    if (!visible) return;
    for (auto& p:pieces) {
        switch (p.state) {
        case 0: ++p.state; break;
        case 1:
            p.px=body.px+(int(advance_random(random)&31)-16)*256+(p.vx&255);
            p.py=body.py+(int(advance_random(random)&31)-24)*256+(p.vy&255);
            p.wait=(advance_random(random)&3)+1;
            p.vx=d.piece_vx[advance_random(random)&3];
            p.vy=d.piece_vy[advance_random(random)&3];
            p.pose.timer=p.pose.step=0;
            ++p.state;
            break;
        case 2: if (!--p.wait) ++p.state; break;
        case 3:
            p.px+=p.vx; p.py+=p.vy;
            if (p.pose.play(d.fly_list)==Sequence::ended) p.state=1;
            break;
        }
    }
}
}
