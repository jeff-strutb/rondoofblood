#include "play.hpp"
#include "footing.hpp"
extern "C" {
#include "data/player_data.h"
}
namespace singular {
bool Stair::start(const World& world,int x,int feet,int facing,unsigned held,Animation& a) {
    Footing terrain{world};
    for (bool high:{false,true}) for (int c=0;c<2;++c) {
        int offset=player_data.column_offsets[2*c+(facing<0)];
        int at=x+offset;
        auto hit=terrain.tile(at,feet-(high ? 0 : 4));
        if (!(hit&0x24)) continue;
        if (!(hit&0x20) && !(held&(high ? 64 : 16))) break;
        bool edge=terrain.tile(at+8,feet+(high ? 8 : -12))&4;
        int across=offset-(at&7);
        state=(high ? 7 : 5)+!edge;
        reach=across+(high ? (edge ? -1 : 8) : (edge ? -8 : 15));
        phase=2;
        if (a.number!=0) a.start(0);
        return true;
    }
    return false;
}

bool Stair::step(const World& world,int& px,int& py,int& facing,unsigned held,Animation& a,unsigned pressed) {
    const int way=state-5;
    const bool high=way>=2;
    auto reverse=[&] {
        if (++turn<=7) return;
        turn=0;
        a.number=player_data.climb_back_animations[way];
        a.frame=player_data.climb_back_frames[way];
        facing=player_data.climb_back_facings[way] ? -1 : 1;
        state=player_data.climb_back_states[way];
        px&=~255; py&=~255;
    };
    if (phase==1) {
        if (a.step<3 && (held&(facing>0 ? 128 : 32))) {
            facing=-facing;
            state=player_data.climb_back_states[way];
        }
        a.number=player_data.crash_frames[state>=7 ? 4 : 0];
        a.tick();
        if (a.timer==255) {
            a.frame=player_data.crash_end_frames[state>=7];
            a.number=player_data.crash_end_animations[state>=7];
            phase=0;
        }
    } else if (phase==2) {
        if (reach) {
            a.tick();
            vx=reach>0 ? 256 : -256;
            reach-=vx/256;
        } else {
            if (high) { phase=0; a.start(8); }
            else { phase=3; a.frame=6; a.timer=6; }
            facing=player_data.climb_reach_facings[way&1] ? -1 : 1;
            px&=~255; py&=~255; vx=0;
        }
    } else if (phase==3) {
        if (!--a.timer) {
            px+=player_data.climb_pull_steps[way]*256;
            if (held&player_data.climb_pull_pads[way]) a.start(4);
            else {
                a.frame=player_data.crash_end_frames[0];
                a.number=player_data.crash_end_animations[0];
                a.timer=255;
            }
            phase=0;
        }
    } else if (phase==4) {
        if (!--a.timer) { a.start(1); return false; }
    } else {
        latched|=bool(pressed&2);
        auto before=a.step;
        vx=vy=0;
        a.tick();
        if (a.timer!=255) {
            if (a.step!=before) {
                vx=player_data.climb_step_speeds[way*2];
                vy=player_data.climb_step_speeds[way*2+1];
            }
        } else {
            a.frame=high ? 0x33 : 0x32;
            auto offset=player_data.probe_offsets[high ? way : player_data.climb_low_probes[way]];
            const unsigned dir=held&0xf0;
            const bool marked=Footing{world}.tile(px/256+offset.across,py/256-22+offset.down)&4;
            if ((high || marked) && (latched || ((held&2) && (pressed&16)))) {
                if ((dir&0xa0) && (dir&0xa0)!=player_data.climb_pad_on_across[way]) reverse();
                a.start(player_data.crash_frames[state>=7 ? 4 : 0]);
                latched=false;
                phase=1;
            } else if (!marked) {
                phase=4;
                a.frame=high ? 5 : 7;
                a.timer=high ? 2 : 4;
                if (high) vx=walking_speed(facing);
            } else if (dir==player_data.climb_pad_on[way] ||
                       dir==player_data.climb_pad_on_across[way] ||
                       dir==player_data.climb_pad_on_up_down[way]) {
                if (!(held&3)) a.start(player_data.climb_animations[way]+((a.number+1)&1));
            } else if (dir==player_data.climb_pad_back[way] ||
                       dir==player_data.climb_pad_back_across[way] ||
                       dir==player_data.climb_pad_back_up_down[way]) {
                reverse();
            }
        }
    }
    px+=vx; py+=vy;
    return true;
}
}
