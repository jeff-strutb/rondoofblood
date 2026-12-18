#include "play.hpp"
#include <cstdlib>
extern "C" {
#include "data/disc_data.h"
#include "data/stage2_data.h"
#include "data/object_data.h"
}

namespace singular {
unsigned aim(int dx,int dy) {
    unsigned x=std::abs(dx),y=std::abs(dy);
    while ((x|y)>=16) { x>>=1; y>>=1; }
    const unsigned a=disc_data.arctangent[y][x];
    if (dy<0) return dx<0 ? a+128 : 1-a;
    return dx<0 ? 129-a : a;
}

FlyingHead::Effects FlyingHead::update(Entity& body,int player_x,int player_y,bool attack,
                                       Word& random,unsigned wave,unsigned free) {
    Effects effects{};
    auto& pose=body.debris;
    auto& damage=body.walker.damage;
    if (!state) {
        state=1;
        damage.health=object_data_stage2.records[0x49].health;
        return effects;
    }
    if (state<4 && damage.health<0) {
        state=4;
        phase=1;
        pose.step=pose.timer=0;
        body.vy=256;
        return effects;
    }
    effects.x=body.x(); effects.y=body.y();
    if (free && !(wave&3)) {
        unsigned pick=advance_random(random)&7;
        effects.drip=true;
        effects.dx=std::int16_t(pick<4 ? stage2_data.c_drip_offsets[pick] :
                                        stage2_data.c_drip_offsets_past[pick-4]);
    }
    if (state==4) {
        if (free && (wave&7)==6) {
            effects.splash=true;
            effects.sx=int(advance_random(random)&15)-8;
            effects.sy=int(advance_random(random)&15)-8;
        }
        pose.play(stage2_data.c_flier_lists[2]);
        body.py+=body.vy;
        body.delay=1;
        if (body.y()>=body.effect_top+240) body.age=-1;
        return effects;
    }
    // The controller runs before the body processes the previous whip hit.
    const bool ended=pose.play(stage2_data.c_flier_lists[phase])==Sequence::ended;
    if (phase==2) {
        if (ended) phase=saved;
    } else if (damage.pending>=5) {
        saved=phase;
        phase=2;
        if (damage.health<4) { step=2; saved=1; }
    }
    const bool expanding=state==2 || state==3;
    if (state==1 && phase!=2 && attack) {
        const unsigned direction=aim(player_x-body.x(),player_y-body.y());
        growth=std::abs(scaled_sine(direction+64,320));
        state=2;
        remaining=48;
    }
    body.px=(x+(scaled_sine((angle>>8)+64,radius)>>8))*256;
    body.py=(y+(scaled_sine(angle>>8,height)>>8))*256;
    if (phase!=2) {
        angle=(angle+step*257)&65535;
        if (expanding) {
            radius+=growth; height+=growth;
            if (!--remaining) {
                growth=-growth;
                remaining=48;
                state=state==2 ? 3 : 1;
            }
        }
    }
    return effects;
}

void Play::update_heads(unsigned& loose) {
    for (auto& head:heads) {
        auto& body=head.body;
        if (body.age<0) continue;
        auto next_slot=[&] {
            int i=0;
            while (i<16 && (loose&(1u<<i))) ++i;
            return i;
        };
        int slot=next_slot();
        auto effects=head.motion.state && stopwatch.skips(body.kind,tick) ? FlyingHead::Effects{} :
            head.motion.update(body,x(),feet()-22,pressed&2,random,tick,slot<16);
        if (effects.drip || effects.splash) {
            const int px=effects.x+(effects.drip ? effects.dx : effects.sx);
            const int py=effects.y+(effects.drip ? -12 : effects.sy);
            if (px>=0 && px<int(world.width*8)) {
                Entity part{effects.drip ? Role::bubble : Role::debris,body.id,
                            effects.drip ? 0x4bu : 0x9du,0,body.bank,px*256,py*256};
                part.slot=slot;
                part.effect_top=body.effect_top;
                loose|=1u<<slot;
                objects.push_back(part);
            }
        }
        if (body.age<0) continue;
        auto& hit=body.walker.damage;
        const bool eligible=hit.pending>=5;
        if (hit.apply(body.kind)) {
            award(object_data_stage2.kind_scores[body.kind-0x20]);
            slot=next_slot();
            if (Word reward=eligible ? enemy_drop(body,scroll_x,body.kind) : 0; reward && slot<16) {
                Entity drop{Role::drop,body.id,reward,0,body.bank,body.px,body.py};
                drop.slot=slot;
                loose|=1u<<slot;
                objects.push_back(drop);
            }
        }
        hit_sound(body,hit);
        if (hit.pause) --hit.pause;
        if (body.debris.frame && hit.health>=0) {
            const unsigned struck=attack_hit(body);
            hit.finish(struck);
            if (!struck) contact(body);
        }
    }
}
}
