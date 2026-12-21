#include "footing.hpp"
#include "play.hpp"
#include "family.hpp"
extern "C" {
#include "data/player_data.h"
#include "data/object_data.h"
#include "data/player_object_data.h"
}
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace singular {
static auto object_animation(unsigned number) {
    const auto& data=player_object_data;
    for (unsigned i=0;i<data.animation_count;++i)
        if (data.animations[i].number==number) return data.animations[i].list;
    throw std::runtime_error("missing player object animation");
}

void Projectile::read_step() {
    const auto list=object_animation(animation);
    if (step>=list.count) throw std::runtime_error("invalid thrown item step");
    if (list.steps[step].hold==254) step=0;
    timer=list.steps[step].hold;
    if (timer!=255) frame=list.steps[step].frame;
}

void Projectile::begin(unsigned number) {
    animation=number;
    step=0;
    read_step();
}

void Projectile::animate() {
    if (timer==255) return;
    if (!--timer) {
        ++step;
        read_step();
    } else {
        const auto list=object_animation(animation);
        if (step>=list.count) throw std::runtime_error("missing projectile frame");
        frame=list.steps[step].frame;
    }
}

bool Projectile::tick_trail(int facing) {
    if (!animation) {
        left=facing<0;
        vy=player_data.object_speeds_y[3];
        begin(12);
        return true;
    }
    py+=vy;
    animate();
    return timer!=255 && frame;
}

bool Projectile::returning(int x,int y,int dy,int facing,unsigned attack_step,bool hurt,
                           int scroll_x,int scroll_y,Projectile* trails) {
    sound=0;
    const auto& data=player_object_data;
    if (state<2 && hurt) return false;
    if (!state) {
        if (attack_step!=4) return true;
        left=facing<0;
        px=(x+10*facing)*256;
        py=(y-17)*256;
        vx=facing*player_data.object_speeds_x[1];
        begin(9);
        state=1;
        return true;
    }
    if (state==1) {
        animate();
        px+=vx;
        py=(y-17)*256;
        if (++count==2) ++state;
        return true;
    }
    if (state==4) {
        const unsigned sx=(px>>8)-scroll_x,sy=(py>>8)-scroll_y;
        if (sy>=256 || (sx>=256 && (sx&255)>=64 && (sx&255)<192)) return false;
        px+=vx; py+=vy; vy+=56;
        animate();
        return bounce_timer && --bounce_timer;
    }
    if (state==2 && deflected) {
        count=0x30;
        bounce_timer=0x40;
        vx=data.kind3_deflect_speeds[left];
        sound=0x11;
    } else if (state==3 && (!bounce_timer || !--bounce_timer) && deflected) {
        vx=data.bounce_speeds_x[!left];
        vy=player_data.object_speeds_y[2];
        bounce_timer=0x60;
        animation=10;
        armed=false;
        sound=0x11;
        ++state;
        return true;
    }
    deflected=false;
    if (count==255) return false;
    animation=data.kind3_animations[count++>>4];
    if (animation==11) {
        if (!(count&3)) sound=8;
    } else if (!(count&15)) sound=7;
    if (state==3) {
        const int sx=(px>>8)-scroll_x,sy=(py>>8)-scroll_y;
        if (unsigned(sx)<256 && unsigned(sy)<256 &&
            std::uint8_t((px>>8)-x+8)<16 && std::uint8_t((py>>8)-y-dy+20)<40) return false;
        if (((unsigned(sx)>>8)&255)==data.kind3_edge_screens[left]) return false;
    }
    if (++trail==8) {
        trail=0;
        for (int i=0;i<2;++i) if (!trails[i].kind) {
            trails[i]={};
            trails[i].kind=9;
            trails[i].px=px&~255;
            trails[i].py=py&~255;
            break;
        }
    }
    animate();
    box=player_data.frame_hitboxes[frame];
    armed=box!=0;
    px+=vx;
    if ((vx>>8)!=data.kind3_top_speeds[left]) {
        const int before=vx;
        vx+=data.kind3_eases[left];
        if ((vx<0)!=(before<0)) ++state;
    }
    return true;
}

bool Projectile::chain(unsigned slot,ChainPath& path,Projectile* first,int x,int y,int facing,
                       unsigned attack_step,bool hurt,int scroll_x,int scroll_y) {
    if (!state) {
        if (hurt) return false;
        if (attack_step!=4) return true;
        left=facing<0;
        px=x*256;
        py=(y-24)*256;
        count=trail=player_object_data.kind8_delays[slot+5];
        begin(6);
        box=player_data.frame_hitboxes[frame];
        armed=box!=0;
        state=1;
        if (!slot) {
            sound=9;
            for (unsigned i=1;i<11;++i) first[i].kind=8;
            path.angle=0xa4;
            path.speed=0x100;
            begin(0x19);
        }
        return true;
    }
    if (trail) { --trail; return true; }
    if (slot) {
        if (!first[slot-1].kind) return false;
        const auto& speed=path.history[(first->count-count)&63];
        vx=speed.vx;
        vy=speed.vy;
        px+=vx;
        py+=vy;
        return true;
    }
    path.angle=(path.angle+player_object_data.kind11_wobble[left])&255;
    path.speed+=0x18;
    animate();
    box=player_data.frame_hitboxes[frame];
    armed=box!=0;
    px+=vx;
    py+=vy;
    vx=scaled_sine(path.angle+64,path.speed);
    vy=scaled_sine(path.angle,path.speed);
    path.history[count++&63]={vx,vy};
    const unsigned sx=(px>>8)-scroll_x,sy=(py>>8)-scroll_y;
    if (((sy>>8)&255)==2) return false;
    return sx<256 || (sx&255)<0x60 || (sx&255)>=0xa0;
}

bool Projectile::volley(unsigned slot,int x,int y,int facing,unsigned attack_step,bool hurt,
                     int scroll_x,int scroll_y) {
    sound=0;
    if (!state) {
        if (kind==5 && hurt) return false;
        if (kind==5 && attack_step!=4) return true;
        left=facing<0;
        sound=7;
        px=(x+10*facing)*256;
        py=(y-11)*256;
        vx=facing*player_data.object_speeds_x[2];
        if (kind==12) {
            px+=player_object_data.kind12_across[left]*256;
            py+=player_object_data.kind12_drops[slot]*256;
        } else vy=player_object_data.kind5_speeds_y[slot];
        begin(6);
        frame=0x49;
        state=1;
        return true;
    }
    if (state==2) {
        py+=vy;
        return --timer!=0;
    }
    const unsigned sx=(px>>8)-scroll_x,sy=(py>>8)-scroll_y;
    if (sy>=256 || (sx>=256 && (sx&255)>=64 && (sx&255)<192)) return false;
    if (state==3) {
        px+=vx;
        py+=vy;
        vy+=0x38;
        animate();
        return true;
    }
    if (struck) {
        if (deflected) {
            armed=false;
            sound=0x11;
            vx=player_object_data.bounce_speeds_x[left];
            vy=player_data.object_speeds_y[2];
            begin(13);
            state=3;
        } else {
            vx=0;
            frame=0x3d;
            timer=4;
            state=2;
        }
        return true;
    }
    px+=vx;
    py+=vy;
    box=player_data.frame_hitboxes[frame];
    armed=box!=0;
    return true;
}

bool Projectile::flask(const World& world,int x,int y,int facing,unsigned attack_step,
                       bool hurt,int scroll_y,Projectile* next) {
    sound=0;
    const Footing terrain{world};
    auto below=[&](int offset) {
        if ((((py>>8)-scroll_y)&255)+offset>255) return 0u;
        return terrain.tile(px>>8,(py>>8)+offset)&0x31u;
    };
    auto move=[&] {
        box=player_data.frame_hitboxes[frame];
        armed=box!=0;
        px+=vx;
        py+=vy;
    };
    auto land=[&](bool splash) {
        sound=5;
        marked=splash;
        py&=~2047;
        vx=vy=0;
        frame=0x56;
        timer=3;
        state=2;
    };
    if (kind==4 && state<4) {
        switch (state) {
        case 0:
            if (hurt) return false;
            if (attack_step!=4) return true;
            left=facing<0;
            px=(x+12*facing)*256;
            py=(y-18)*256;
            vx=facing*player_data.object_speeds_x[3];
            vy=player_data.object_speeds_y[4];
            frame=0x55;
            state=1;
            return true;
        case 1: {
            const unsigned row=(unsigned((py>>8)-scroll_y)>>8)&255;
            if (row==1) return false;
            if (row!=255 && vy>=0) {
                const unsigned ahead=below(8);
                if (ahead&0x20) { land(true); return true; }
                if (ahead && !below(0)) { land(false); return true; }
                if (ahead && below(16)) { land(true); return true; }
            }
            if (below(0)&0x20) { land(true); return true; }
            move();
            return true;
        }
        case 2:
            move();
            if (--timer) return true;
            if (marked) { begin(0x13); state=3; }
            else {
                begin(0x12);
                vx=(left ? -1 : 1)*player_data.object_speeds_x[6];
                anchor=px;
                state=4;
            }
            return true;
        case 3:
            move();
            animate();
            return timer!=255 && frame;
        }
    }
    animate();
    if (timer==255) return false;
    if (step==11 && count<2) {
        auto& flame=*next;
        flame.kind=10;
        flame.count=count+1;
        flame.left=left;
        flame.px=flame.anchor=(anchor&~255)|(px&255);
        flame.py=(py&~255)|(flame.py&255);
        flame.vx=vx;
        flame.vy=vy;
        flame.begin(0x12);
        flame.state=0;
    }
    move();
    if (vx) anchor+=vx<0 ? -64 : 64;
    const auto floor=below(8);
    if (state&1) {
        if (!floor) vy=std::min(vy+0x28,0x700);
        else { py&=~2047; vy=0; --state; }
    } else if (!floor) ++state;
    else {
        if (floor&16) vy=player_data.object_speeds_y[8];
        else py&=~(7<<8);
        if (terrain.tile((px>>8)+player_object_data.kind4_wall_reach[left],py>>8)&0x22) vx=0;
    }
    return true;
}

bool Projectile::tick(int x,int y,int facing,unsigned attack_step,bool hurt,bool deflected,
                      int scroll_x,int scroll_y) {
    auto start=[&](unsigned number,unsigned horizontal,unsigned vertical) {
        begin(number);
        vx=(left ? -1 : 1)*player_data.object_speeds_x[horizontal];
        vy=player_data.object_speeds_y[vertical];
    };
    if (!animation) {
        if (hurt) return false;
        if (attack_step!=4) return true;
        left=facing<0;
        px=(x+20*facing)*256;
        py=(y-24)*256;
        armed=true;
        start(7,0,1);
        return true;
    }
    if (deflected) {
        armed=false;
        start(0x1c,7,2);
    }
    animate();
    if (timer==255) begin(8);
    box=player_data.frame_hitboxes[frame];
    if (!box) armed=false;
    // The throw occupies a gameplay slot until it leaves the logical view.
    const unsigned sx=(px>>8)-scroll_x,sy=(py>>8)-scroll_y;
    const unsigned row=(sy>>8)&255;
    if (row==1 || (row!=255 && (sy&255)>=240) ||
        ((sx&0xff00) && (sx&255)>=16 && (sx&255)<240)) return false;
    px+=vx;
    py+=vy;
    vy=std::min(vy+0x44,0x700);
    return true;
}

bool Stopwatch::skips(unsigned kind,unsigned wave,Family family) const {
    return skip_object(mode(),
                       kind,wave,family);
}

bool skip_object(SlowMode mode,unsigned kind,unsigned wave,Family family) {
    if (mode==SlowMode::normal) return false;
    const bool crash=mode==SlowMode::strong;
    const auto& tables=object_tables(family);
    const auto pace=tables.records[(kind-1)&127].pace;
    const auto row=crash ? (pace&96)>>2 : pace&24;
    return tables.slow_skips[crash][row+(wave&7)]!=0;
}

void Stopwatch::update(unsigned start,Target target) {
    if (!active && !start) return;
    if (start) {
        active=true;
        crash=start==16;
        pieces={};
    }
    for (unsigned i=start ? 1 : 0;i<pieces.size();++i) {
        auto& p=pieces[i];
        const auto& data=player_object_data;
        switch (p.state) {
        case 0:
            p.px=std::int16_t(data.kind6_places_x[i])*256;
            p.py=std::int16_t(data.kind6_places_y[i])*256;
            p.begin(0x16);
            p.anchor=data.kind6_angles[i+4];
            p.count=0x46;
            ++p.state;
            break;
        case 1:
            p.px+=p.vx;
            p.py+=p.vy;
            p.anchor=(p.anchor+2)&255;
            p.vx=scaled_sine(p.anchor+64,0x4e0);
            p.vy=scaled_sine(p.anchor,0x4e0);
            p.animate();
            if (++p.count==0x73) { p.animation=14; ++p.state; }
            break;
        case 2:
            p.animate();
            if (p.timer==255 || !p.frame) {
                p.timer=data.kind6_timers[i].animation_timer;
                p.count=data.kind6_timers[i].timer;
                ++p.state;
            }
            break;
        case 3:
            p.timer=(p.timer-1)&255;
            if (!p.timer) {
                if (p.count) --p.count;
                else {
                    ++p.state;
                    if (!crash || target.x<0) p.begin(15);
                    else {
                        p.begin(0x16);
                        const unsigned angle=aim(target.x-(p.px>>8),target.y-(p.py>>8));
                        p.vx=scaled_sine(angle+64,0x380);
                        p.vy=scaled_sine(angle,0x380);
                        p.count=112;
                        p.box=player_data.frame_hitboxes[p.frame];
                        p.armed=p.box!=0;
                    }
                }
            }
            break;
        case 4:
            p.animate();
            if (p.timer==255 || (!crash && !p.frame)) {
                p.armed=false;
                ++p.state;
            } else if (crash) {
                if (!p.count) { p.armed=false; p.animation=15; p.vx=p.vy=0; }
                else {
                    if (p.count==56) { p.vx=-p.vx; p.vy=-p.vy; }
                    --p.count;
                    p.px+=p.vx;
                    p.py+=p.vy;
                }
            }
            break;
        case 5:
            if (i==11 && std::all_of(pieces.begin(),pieces.end(),[](const Projectile& q){return q.state==5;}))
                for (auto& q:pieces) { q.state=6; q.begin(16); }
            break;
        case 6:
            p.py-=256;
            p.animate();
            if (p.timer==255 || !p.frame) active=false;
            break;
        }
    }
}

void Spark::tick(bool hit,int ox,int oy,int wx,int wy) {
    if (!frame && !hit) return;
    const auto list=object_animation(0x1a);
    if (!frame) {
        x=((ox+wx)/2+ox)/2;
        y=(oy+wy)/2;
        step=0;
        timer=list.steps[0].hold;
    }
    if (!--timer) {
        ++step;
        if (step>=list.count) throw std::runtime_error("invalid spark step");
        timer=list.steps[step].hold;
    }
    frame=timer==255 ? 0 : list.steps[step].frame;
}

void Whip::tick(unsigned state,int swing,int facing,unsigned pressed,Animation& attack) {
    if (swing<0 || swing==0) *this={};
    if (swing<0 || (swing && !active)) return;
    const unsigned number=player_data.whip_animations[state];
    if (number==255) { *this={}; return; }
    const auto list=object_animation(number);
    if (active) {
        ++count;
        if (count>=12 && (pressed&player_data.charge_pads[facing<0])) charged=true;
        if (!extended && step==6 && struck) {
            timer+=4; attack.timer=timer-1; extended=true;
        }
        if (!--timer) ++step;
    }
    if (step>=list.count) throw std::runtime_error("invalid whip step");
    auto entry=list.steps[step];
    if (!timer) timer=entry.hold;
    if (timer==255) { *this={}; return; }
    frame=entry.frame;
    if (count>=14) {
        unsigned at=count-14;
        if (at>=PLAYER_CHARGE_COLOURS) throw std::runtime_error("invalid whip duration");
        attribute=128|player_data.charge_colours[at];
    }
    if (charged && frame && frame<=28 && frame%7==0) {
        frame=0x8e + frame/7-1;
        // The two bytes immediately before RichterFlashFlags belong to
        // the charge colour table (player_tables.c, player_flash_flags).
        attribute=128|(count<14 ? player_data.charge_colours[PLAYER_CHARGE_COLOURS+count-14]
                                : player_data.flash_flags[count-14]);
    }
    struck|=pending; pending=false;
    box=active ? player_data.frame_hitboxes[frame] : 0;
    active=true;
}

}
