#include "footing.hpp"
#include "play.hpp"
extern "C" {
#include "data/player_data.h"
#include "data/player_object_data.h"
}
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace singular {
unsigned Play::occupied_slots() const {
    unsigned occupied=stopwatch.active ? 0xffe0u : 0;
    if (whip.active) occupied|=8;
    if (spark.frame) occupied|=16;
    for (unsigned i=0;i<projectiles.size();++i) if (projectiles[i].kind) occupied|=1u<<(5+i);
    return occupied;
}

bool Play::start_crash() {
    const unsigned request=pressed|(queued_crash ? 4 : 0);
    queued_crash=false;
    if (!counters.crash(request,occupied_slots()).kind) return false;
    sounds.push_back(0x65);
    vx=vy=0;
    crouch=Crouch::none;
    if (counters.item!=5) {
        if (stair) px+=ledge_nudge(stair->state>=7,facing)*256;
        stair.reset();
        grounded=false;
        jumping=true;
        air={};
        air.facing=facing;
        air.pose.start(0x23);
        air.vy=vy=-0x4b0;
        py-=3*256;
        recovery=255;
        crash_phase=2;
        if (counters.item==6) projectiles.front().kind=16;
        else if (counters.item==3) projectiles.front().kind=18;
        else if (counters.item==8) projectiles.front().kind=19;
        else if (counters.item==4) projectiles.front().kind=14;
        else if (counters.item==7) { projectiles.front().kind=17; recovery=96; }
        else for (auto& shot:projectiles) shot.kind=counters.item ? 11 : 13;
        Footing{world}.move(px,py,vx,vy,facing<0,true,false);
        return true;
    }
    barrage=96;
    motion.start(stair ? (stair->state>=7 ? 0x2c : 0x2b) : 0x2a);
    return true;
}

void Play::crash_jump() {
    if (crash_phase==2) {
        air.gravity();
        vy=air.vy;
        air.pose.tick();
        if (air.pose.timer==255) {
            palette_script=12; palette_start=tick;
            crash_timer=64;
            vy=air.vy=0;
            crash_phase=3;
        }
    } else {
        air.pose.frame=player_data.air_step3_frames[(crash_timer>>1)&1];
        if (!--crash_timer) {
            crash_phase=0;
            palette_script=9; palette_start=tick;
            recovery=projectiles.front().kind==17 ? 1 : 40;
            counters.first_use=true;
            air.pose.start(player_data.air_step3_animations[counters.item]);
            if (projectiles.front().kind==13) {
                attack=air.pose;
                blade_attack=true;
                swing=0;
            }
        }
    }
    Footing{world}.move(px,py,vx,vy,facing<0,true,false);
}

bool Play::links(Projectile& p,unsigned slot) {
    const auto& data=player_object_data;
    auto& lead=projectiles.front();
    if (!slot) {
        if (p.state<2) {
            if (!p.state && air.pose.step!=2) return true;
            p.px=(x()-14*facing)*256;
            p.py=(feet()-27)*256;
            if (!p.state) {
                p.frame=0x12;
                p.left=facing<0;
                p.state=1;
            } else if (!crash_phase) {
                p.vx=(p.left ? -1 : 1)*player_data.object_speeds_x[5];
                p.frame=0;
                p.state=2;
                for (unsigned i=1;i<=8;++i) {
                    auto& link=projectiles[i];
                    link.kind=20;
                    link.px=p.px; link.py=p.py;
                    link.left=p.left;
                }
            }
            return true;
        }
        if (p.count<8 && p.struck) {
            p.struck=false;
            p.vx=0;
            ++p.count;
        }
        p.px+=p.vx;
        p.vx+=data.kind19_pulls[p.left];
        const int sx=(p.px>>8)-scroll_x;
        return sx>=-32 && sx<288;
    }
    if (!lead.kind) return false;
    if (!p.state) {
        if (slot==1) sounds.push_back(9);
        p.anchor=data.kind20_angles[slot+5];
        p.frame=slot==1 ? 0x12 : 0x2c;
        p.box=player_data.frame_hitboxes[p.frame];
        p.armed=p.box!=0;
        p.state=1;
    } else {
        lead.struck=p.struck;
        p.struck=false;
        p.count=std::min(0x6000u,p.count+256);
        p.trail=std::min(0x1800u,p.trail+64);
        p.anchor=(p.anchor+4)&255;
        p.px=(lead.px&~255)+(scaled_sine(p.anchor+64,p.trail)>>8)*256;
        p.py=(lead.py&~255)+(scaled_sine(p.anchor,p.count)>>8)*256;
    }
    return true;
}

bool Play::crossing(Projectile& p) {
    auto& second=projectiles[1];
    auto pair=[&] {
        second.px=p.px&0xff00;
        second.py=p.py&0xff00;
    };
    switch (p.state) {
    case 0: {
        if (air.pose.step!=2) return true;
        p.left=facing<0;
        p.px=(x()-scroll_x)*256;
        p.py=(feet()-22-scroll_y)*256;
        unsigned angle=aim(128-(p.px>>8),80-(p.py>>8));
        p.vx=scaled_sine(angle+64,1024);
        p.vy=scaled_sine(angle,1024);
        p.begin(0x18);
        ++p.state;
        break;
    }
    case 1:
        p.px+=p.vx; p.py+=p.vy;
        if (std::uint8_t((p.px>>8)-124)<8 && std::uint8_t((p.py>>8)-72)<16) p.vx=p.vy=0;
        p.animate();
        if (p.timer!=255 && p.frame) break;
        if (!flash) flash=33;
        p.armed=second.armed=true;
        p.count=16;
        ++p.state;
        pair();
        break;
    case 2:
        p.marked=true;
        if (!--p.count) { p.vy=player_data.object_speeds_y[6]; p.count=255; ++p.state; }
        break;
    case 3: case 4:
        if (!--p.count) { p.count=36; ++p.state; break; }
        p.px+=p.vx; p.py+=p.vy;
        if (p.count>=128) p.vy-=16;
        if (unsigned(p.py>>8)>=256) {
            p.py&=65535;
            p.px=(p.px&~0xff00)|((p.px+0x4000)&0xff00);
            sounds.push_back(player_object_data.kind18_sounds[(p.px>>15)&1]);
        }
        pair();
        break;
    case 5:
        p.marked=false;
        p.trail=0;
        ++p.state;
        break;
    case 6:
        if (++p.trail==64) { second={}; return false; }
        break;
    }
    return true;
}

bool Play::rain(Projectile& p,unsigned slot) {
    const auto& data=player_object_data;
    if (p.kind==14) {
        if (!p.state) {
            if (air.pose.step!=2) {
                if (!flash) flash=33;
            } else { sounds.push_back(0x33); p.timer=160; p.state=1; }
            return true;
        }
        if (!--p.timer) return false;
        auto& drop=projectiles[1+p.count];
        if ((tick&1) || drop.kind) return true;
        drop.kind=15;
        drop.px=(scroll_x+std::int16_t(data.kind14_drops_x[p.trail])+int(tick&7))*256;
        drop.py=(scroll_y+std::int16_t(data.kind14_drops_y[p.trail]))*256;
        drop.vx=player_data.object_speeds_x[4];
        drop.vy=player_data.object_speeds_y[5];
        drop.box=player_data.frame_hitboxes[0x61];
        p.count=(p.count+1)%10;
        p.trail=(p.trail+1)&15;
        return true;
    }
    p.frame=data.kind15_frames[(((slot+5)&1)^tick)&3];
    p.px+=p.vx;
    p.py+=p.vy;
    if (p.struck) {
        unsigned occupied=0;
        for (const auto& e:objects) if (e.age>=0 && e.slot>=0 && e.slot<16) occupied|=1u<<e.slot;
        for (int i=0;i<16;++i) if (!(occupied&(1u<<i))) {
            Entity splash{Role::debris,0,0x9c,0,1,
                (p.anchor+int((tick>>3)&31)-16)*256,(p.speed-16)*256};
            splash.slot=i;
            objects.push_back(splash);
            break;
        }
        p.struck=false;
    }
    p.armed=!(tick&7);
    return ((unsigned((p.py>>8)-scroll_y)>>8)&255)!=1;
}

bool Play::radial(Projectile& p,unsigned slot) {
    const auto& data=player_object_data;
    const bool blade=p.kind==13;
    if (!p.state) {
        if (air.pose.step!=2) return true;
        p.left=facing<0;
        p.px=x()*256;
        p.py=(feet()-30)*256;
        p.anchor=data.kind11_angles[5+slot];
        p.speed=blade ? 0x160 : 0x100;
        p.count=blade ? 60 : 64;
        if (!blade) sounds.push_back(0x3d);
        sounds.push_back(0x3e);
        p.begin(blade ? 0x17 : 8);
        p.state=1;
        return true;
    }
    if (p.state==1) {
        p.anchor=(p.anchor+data.kind11_wobble[p.left+p.trail])&255;
        if (p.count==1 && !flash) flash=17;
        if (!p.count || !--p.count) {
            p.speed=std::min(p.speed+0x70,0xf00);
            p.trail=data.kind11_wobble_steps[p.speed>>8];
        }
        const unsigned sx=(p.px>>8)-scroll_x,sy=(p.py>>8)-scroll_y;
        if (((sy>>8)&255)==2 || (sx>=256 && (sx&255)>=32 && (sx&255)<224)) return false;
        p.animate();
        p.box=player_data.frame_hitboxes[p.frame];
        p.armed=p.box!=0;
        p.px+=p.vx; p.py+=p.vy;
        p.vx=scaled_sine(p.anchor+64,p.speed);
        p.vy=scaled_sine(p.anchor,p.speed);
        if (blade && !p.count) {
            if (slot) return false;
            ++p.state;
        }
        return true;
    }
    if (p.state==2) {
        if (!blade_attack) return true;
        p.begin(0x15);
        ++p.state;
    } else {
        p.animate();
        if (p.timer==255) {
            for (unsigned i=1;i<10;++i) projectiles[i]={};
            return false;
        }
    }
    p.left=facing<0;
    p.px=x()*256;
    p.py=(feet()-22)*256;
    const auto& list=data.kind13_lists[p.frame-0x6e];
    for (unsigned i=0;i<list.count;++i) {
        const auto& part=list.pieces[i];
        auto& hit=projectiles.at(1+i);
        hit.px=p.px+facing*std::int16_t(part.across)*256;
        hit.py=p.py+std::int16_t(part.down)*256;
        hit.box=part.hitbox;
        hit.armed=true;
    }
    return true;
}

unsigned Play::start_attack(bool climbing) {
    attack_kind=0;
    if (counters.item<2) { sounds.push_back(3); return 0; }
    const unsigned occupied=occupied_slots()&0xffe0;
    // A stair attack may have been latched before reaching the mark.
    auto start=counters.use_item(pressed|2,buttons.current,climbing,occupied);
    if (start.kind>0) {
        projectiles.at(start.slot-5).kind=counters.item;
        attack_kind=start.kind;
    }
    if (!attack_kind) sounds.push_back(3);
    return attack_kind;
}

void Play::update_attacks() {
    const unsigned state=stair ? stair->state : jumping ? 3 : !grounded ? 4 :
                         crouch!=Crouch::none ? 2 : 0;
    const auto report=whip;
    if (swing<0) blade_attack=false;
    whip.tick(state,(attack_kind || blade_attack) ? -1 : swing,facing,pressed,attack);
    if (hurt.active) companion=0;
    else if (companion && --companion==1) companion=0;
    const auto lead=projectiles[0].kind;
    const unsigned start_clock=lead==6 || lead==16 ? lead : 0;
    stopwatch.update(start_clock,stopwatch.active && stopwatch.crash ? clock_target() : Stopwatch::Target{-1,0});
    if (start_clock) { sounds.push_back(0x5f); projectiles[0]={}; }
    for (auto& shot:projectiles) {
        if (!shot.kind) continue;
        bool alive;
        shot.sound=0;
        switch (shot.kind) {
        case 2:
            if (shot.animation && shot.armed && !(tick&7)) sounds.push_back(6);
            if (shot.deflected) sounds.push_back(0x11);
            alive=shot.tick(x(),feet()-22,facing,attack.step,hurt.active,shot.deflected,scroll_x,scroll_y);
            shot.deflected=false;
            break;
        case 3: {
            const auto& body=player_data.animation_hitbox[player_data.animation_hitbox_index[pose()]];
            alive=shot.returning(x(),feet()-22,body.dy,facing,attack.step,hurt.active,scroll_x,scroll_y,&shot+1);
            break;
        }
        case 4: case 10:
            alive=shot.flask(world,x(),feet()-22,facing,attack.step,hurt.active,scroll_y,&shot+1);
            break;
        case 5: case 12: {
            const unsigned slot=&shot-projectiles.data();
            if (shot.kind==5 && !shot.state && !hurt.active && attack.step==4 && slot%3==0) {
                projectiles.at(slot+1).kind=5;
                projectiles.at(slot+2).kind=5;
            }
            alive=shot.volley(slot,x(),feet()-22,facing,attack.step,hurt.active,scroll_x,scroll_y);
            break;
        }
        case 7:
            alive=!hurt.active && swing>=0;
            if (!hurt.active && swing<0) {
                if (shot.struck) companion=0;
                else if (!companion) companion=130;
            } else if (alive && (shot.state || attack.step==5)) {
                shot.frame=player_object_data.kind7_frames[state];
                if (!shot.state) {
                    shot.left=facing<0;
                    shot.box=player_data.frame_hitboxes[shot.frame];
                    shot.armed=shot.box!=0;
                    shot.state=1;
                }
                shot.px=x()*256;
                shot.py=(feet()-22)*256;
            }
            break;
        case 8:
            alive=shot.chain(&shot-projectiles.data(),path,projectiles.data(),x(),feet()-22,
                             facing,attack.step,hurt.active,scroll_x,scroll_y);
            break;
        case 18: alive=crossing(shot); break;
        case 19: case 20: alive=links(shot,&shot-projectiles.data()); break;
        case 14: case 15:
            alive=rain(shot,&shot-projectiles.data());
            break;
        case 17:
            alive=crash_phase!=0;
            if (!alive) {
                if (!companion) companion=130;
            } else if (shot.state || air.pose.step==2) {
                shot.frame=0x7a;
                if (shot.state) shot.trail=player_object_data.kind17_attributes[tick&1];
                else shot.left=facing<0;
                shot.px=x()*256;
                shot.py=(feet()-22)*256;
                shot.state=1;
            }
            break;
        case 11: case 13:
            alive=radial(shot,&shot-projectiles.data());
            break;
        case 9: alive=shot.tick_trail(facing); break;
        default: throw std::runtime_error("unknown player projectile");
        }
        if (shot.sound) sounds.push_back(shot.sound);
        if (!alive) shot={};
    }
    spark.tick(report.pending && whip.active,report.ox,report.oy,report.wx,report.wy);
}
}
