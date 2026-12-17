#include "play.hpp"
#include <algorithm>
#include <cmath>
extern "C" {
#include "data/stage3s_data.h"
}

namespace singular {
bool Lift::step(int origin,int x,int y,int vy,PlatformPush& push) {
    const bool rising=(block->behavior&127)==0x27;
    const int speed=rising ? -128 : 128;
    if (!state) {
        const auto* starts=rising ? stage3s_data.rising_block_ys : stage3s_data.level_block_ys;
        base=(origin+std::int16_t(starts[block->argument]))*256;
        surface=int(rider->y)*256;
        pose.frame=rising ? 0x14 : 0x15;
        state=1;
        return false;
    }
    base+=speed;
    const int local=(base>>8)-origin;
    if (local>=-256 && local< -128) base+=512*256;
    if (local>384 && local<512) base-=512*256;
    if (rising) pose.play(stage3s_data.rising_piece_list);
    const bool carrying=state==2;
    surface=carrying ? surface+speed : base;
    const int across=std::abs(int(block->x)-x),up=(surface>>8)-y;
    const bool touching=vy>=0 && across<20 && up>=25 && up<34;
    if (touching) {
        push.top=true;
        push.depth=29-up;
        if (carrying) {
            push.vertical=speed;
            push.fraction=surface&255;
        }
    } else if (vy>=0 && across<=20 && up>-29 && up<25) {
        push.side=int(block->x)<x ? -1 : 1;
        const int inside=std::min(2,20-across);
        push.wall=push.side<0 ? 7-inside : inside;
    }
    state=touching ? 2 : 1;
    return touching;
}

void Play::step_lifts() {
    for (auto& lift:lifts) {
        const auto& source=*lift.block;
        const int top=source.effect_top;
        const int origin=std::clamp(scroll_y,top,top+256);
        if (lift.state && (source.behavior&127)==0x27 && !(tick&31)) {
            drips.push_back({int(source.x),lift.surface,0,0,source.resource});
        }
        lift.step(origin,x(),feet()-22,vy,platform);
    }
    for (auto& drop:drips) {
        if (!drop.frame) drop.frame=0x19+(advance_random(random)&1);
        else {
            drop.vy+=56;
            drop.py+=drop.vy;
        }
    }
    drips.erase(std::remove_if(drips.begin(),drips.end(),[&](const Drip& d) {
        return (d.py>>8)>=int(world.height*8);
    }),drips.end());
}
}
