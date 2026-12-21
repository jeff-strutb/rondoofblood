#include "play.hpp"
#include <algorithm>
extern "C" {
#include "data/stage2_data.h"
}
namespace singular {
bool MoteSource::emit(Word& random,int left,bool available) {
    const bool start=!timer;
    if (!start && --timer) return false;
    timer=16+(advance_random(random)&15);
    if (start || !available) return false;
    const auto row=stage2_data.c_spawn_rows[source->argument];
    const auto& location=stage2_data.c_spawn_points[row+(point&7)];
    const auto jitter=[&](int p) {
        return (p&~255)+int((p+advance_random(random)%8)&255);
    };
    const unsigned place=point++&3;
    const auto& motion=stage2_data.c_bubble_motions[stage2_data.c_bubble_first_rows[source->argument]+place];
    Mote m{(left+jitter(location.x))*256,(int(source->effect_top)+jitter(location.y))*256};
    m.vy=std::int16_t(motion.vy);
    m.drift=int(motion.drift)-65536;
    m.swing=stage2_data.c_bubble_swings[place];
    // A roof emitter runs after the original particle update pass.
    // Its new particle receives its lifetime on the following tick.
    if (source->slot<0x40) m.life=128+(advance_random(random)&127);
    while (std::any_of(particles.begin(),particles.end(),[&](const Mote& p){return p.order==m.order;}))
        ++m.order;
    particles.push_back(m);
    return true;
}

bool Mote::step(int left,int top,int camera_speed,bool rising) {
    if (!--life) {
        if (fading) return false;
        fading=true;
        life=16;
    }
    pose.play(stage2_data.c_bubble_list);
    py+=vy;
    px+=drift+vx;
    vx=scaled_sine(angle+64,swing);
    px+=vx;
    angle+=2;
    if (px<left*256 || (rising && py<top*256)) return false;
    px-=camera_speed*64;
    return true;
}

void MoteSource::update(Word& random,int before,int now,SlowMode mode,Word tick) {
    const auto scroll=[&](int x) {return std::clamp(x,int(source->scroll_start),int(source->scroll_end));};
    const int left=scroll(now),speed=left-scroll(before);
    const bool early=source->slot<0x40;
    // A particle created before the pass claims its order before any
    // retirements, but only initializes on its first dispatch.
    const bool running=!timer || !skip_object(mode,0x2e,tick);
    const bool created=early && running && emit(random,left,true);
    const auto last=particles.end()-int(created);
    particles.erase(std::remove_if(particles.begin(),last,[&](Mote& p) {
        if (!p.life) {
            p.px+=speed*256;
            p.life=128+(advance_random(random)&127);
            return false;
        }
        if (skip_object(mode,0x2f,tick)) return false;
        return !p.step(left,source->effect_top,speed,!source->argument);
    }),last);
    if (!early && running) emit(random,left,true);
}
}
