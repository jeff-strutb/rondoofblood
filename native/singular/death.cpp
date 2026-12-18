#include "play.hpp"
#include <algorithm>
#include <stdexcept>
extern "C" {
#include "data/player_data.h"
}

namespace singular {
void Death::start(int x,int y,bool left) {
    px=x; py=y;
    vx=player_data.leap_speeds[left];
    vy=-0x180;
    body.start(0x22);
}

void Death::step(unsigned frame,int scroll) {
    if (!scattered || (body.frame && !(frame&1))) {
        px+=vx; py+=vy; vy+=6;
    }
    if (!scattered) {
        // The leap clamps the integer X byte, preserving its fraction.
        px=std::clamp((px>>8)-scroll,16,240)*256+scroll*256+(px&255);
        body.tick();
        if (body.timer!=255) return;
        scattered=true;
        remaining=96;
        for (unsigned i=1;i<parts.size();++i) parts[i].timer=i*4;
    } else if (body.frame) {
        if (remaining<=64) ++body_fade;
        if (!--remaining) body.frame=0;
    }
    for (unsigned i=1;i<parts.size();++i) {
        auto& p=parts[i];
        if (!p.state) {
            if (--p.timer) continue;
            p.px=((px>>8)+player_data.death_piece_x_offset[i])*256;
            p.py=((py>>8)+player_data.death_piece_y_offset[i])*256;
            p.vx=player_data.death_piece_x_speed[i];
            p.vy=player_data.death_piece_y_speed[i];
            p.begin(0x14);
            ++p.state;
            continue;
        }
        p.px+=p.vx; p.py+=p.vy; p.vy+=3;
        if (p.state==1) {
            p.animate();
            if (p.timer==255 || !p.frame) ++p.state;
        } else if (i==15) {
            if (p.state==2 && !remaining) {
                remaining=64;
                ++p.state;
            } else if (p.state==3) {
                ++piece_fade;
                if (!--remaining) { parts={}; done=true; }
            }
        }
    }
}
}

namespace singular {
Stats Play::next_life() const {
    if (!restart_due()) throw std::logic_error("life still in progress");
    auto next=Stats::new_run();
    next.score=counters.score;
    next.score_add=counters.score_add;
    next.stock=counters.stock;
    next.extra_life=counters.extra_life;
    return next;
}

void Play::step_death() {
    // StageSubDeath advances the world in slow mode 3 until the stock wait.
    if (life!=Life::fall && life!=Life::stock && life!=Life::over &&
        life!=Life::restart && !(tick&3)) encounters(scroll_x);
    switch (life) {
    case Life::leap:
        projectiles={}; stopwatch={}; whip={}; spark={}; companion=0;
        counters.potion=0;
        death.start(px,py-22*256,facing_left());
        palette_start=tick;
        life=Life::scatter;
        break;
    case Life::scatter: {
        const bool before=death.scattered;
        death.step(tick,scroll_x);
        if (!before && death.scattered) sounds.push_back(0x60);
        px=death.px; py=death.py+22*256;
        if (death.done) life=Life::charge;
        break;
    }
    case Life::fall:
        // If any owned objects survive, the byte timer wraps next tick.
        if (!--life_timer && !occupied_slots() && !companion) {
            life=Life::check;
            break;
        }
        update_attacks();
        encounters(scroll_x);
        break;
    case Life::check:
        life=counters.stock ? Life::charge : Life::wait;
        life_timer=96;
        break;
    case Life::wait:
        if (!--life_timer) life=Life::charge;
        break;
    case Life::charge:
        if (!counters.stock) { life=Life::over; break; }
        --counters.stock;
        life_timer=96;
        life=Life::stock;
        break;
    case Life::stock:
        if (!--life_timer) life=Life::restart;
        break;
    default: break;
    }
}
}
