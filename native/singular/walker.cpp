#include "play.hpp"
#include "family.hpp"
#include <cmath>
#include <stdexcept>
extern "C" {
#include "data/disc_data.h"
#include "data/stage2_data.h"
#include "data/object_data.h"
}
namespace singular {
bool FlightSource::tick(bool occupied,bool free_slot) {
    if (!loaded) { loaded=true; return false; }
    if (occupied) return false;
    if (wait) { --wait; return false; }
    if (!free_slot) return false;
    wait=0xc0;
    return true;
}

void Flight::tick(Entity& e,int camera,int limit,int player_x,int player_y,bool facing_left) {
    pose.tick(S2A_LIST_STEP_46);
    if (!e.age++) {
        const auto across=std::uint8_t(player_x-camera);
        left=across>=192 || (across>=64 && (camera>=limit-32 || facing_left));
        e.px=(camera+(left ? -32 : 288))*256;
        e.py=(player_y-16)*256;
        e.vx=left ? 320 : -320;
        pose.frame=object_data_stage2.records[0x45].frame;
        return;
    }
    const unsigned phase=(angle+64)&255;
    const int magnitude=disc_data.sine[phase&127]&511;
    e.vy=(phase&128) ? -magnitude : magnitude;
    e.px+=e.vx;
    e.py+=e.vy;
    angle=(angle+2)&255;
}

// Stage 1 uses plain terrain attributes. Probe offsets are signed words.
unsigned moveWithProbes(Entity& e,const World& world,unsigned probe,bool stop) {
    auto tile=[&](int x,int y) -> Word {
        if (unsigned(x)>=world.width*8 || unsigned(y)>=world.height*8) return 0;
        return world.terrain[world.index(x,y)].attribute;
    };
    e.px+=e.vx; e.py+=e.vy;
    if (e.vy<0x700) e.vy+=0x38;
    unsigned hits=0;
    if (e.vy>=0) for (int i=0;i<3;++i) {
        const auto& c=object_tables(e.family).probes[probe][i];
        if (!c.present) continue;
        const int x=e.x()+std::int16_t(c.dx), y=e.y()+std::int16_t(c.dy);
        if (!(tile(x,y)&0x21) || (stop && (tile(x,y-8)&1))) continue;
        e.py-=(y&7)*256;
        e.vy=0; hits=1;
        break;
    }
    for (int i=0;i<2;++i) {
        const auto& c=object_tables(e.family).probes[probe+1][(e.vx<0 ? 0 : 2)+i];
        if (!c.present) continue;
        const int x=e.x()+std::int16_t(c.dx), y=e.y()+std::int16_t(c.dy);
        if (!(tile(x,y)&2)) continue;
        e.px+=((e.vx<0 ? 7 : 0)-(x&7))*256;
        hits|=2;
        break;
    }
    if (stop && (hits&1)) e.vx=0;
    return hits;
}
bool Block::tick(Entity& e,const World& world,const Entity* parent) {
    if (state<4 && hit) {
        pose.timer=pose.step=0;
        remaining=32;
        state=4;
    }
    switch (state) {
    case 0:
        e.walker.damage.health=object_data_stage2.records[0x31].health;
        pose.frame=object_data_stage2.records[0x31].frame;
        state=1;
        break;
    case 1:
        if (!parent || parent->walker.state!=5) { hit=true; break; }
        if (parent->walker.pose.frame==0x15) {
            e.px=parent->px-10*256; e.py=parent->py-36*256; state=2;
        } else {
            e.px=parent->px+12*256; e.py=parent->py-28*256;
        }
        break;
    case 2:
        e.vx=-384; e.vy=-896; state=3;
        break;
    case 3:
    case 4: {
        pose.tick(state==3 ? S2A_LIST_FOLLOW : S2A_LIST_COUNT_OUT);
        if (state==4 && !--remaining) return false;
        auto hits=moveWithProbes(e,world,6,true);
        if (hits&2) hit=true;
        else if (hits&1) {
            auto v=stage2_data.a_land_speeds[bounces];
            e.vx=v.vx; e.vy=v.vy;
            if (bounces<5) ++bounces;
        }
        break;
    }
    }
    return true;
}
Walker::Action Walker::tick(Entity& e,const World& world,int player_x,int player_y,
                            int scroll_x,int scroll_y,bool free_slot) {
    clock=(clock+1)&255;
    if (hit && state<6) { state=6; phase=0; }
    auto reset=[&]{pose.step=pose.timer=0;};
    auto near=[&](int x,int y){
        return unsigned(e.x()-scroll_x)<256 && unsigned(e.y()-scroll_y)<256 &&
               unsigned(player_x-scroll_x)<256 && unsigned(player_y-scroll_y)<256 &&
               std::abs(e.x()-player_x)<x && std::abs(e.y()-player_y)<y;
    };
    switch (state) {
    case 0:
        state=e.argument&128 ? 4 : e.argument ? 5 : 1;
        phase=e.argument ? 0 : 1;
        damage.health=object_data_stage2.records[0x21].health;
        pose.frame=object_data_stage2.records[0x21].frame;
        break;
    case 1:
        if (phase==0) {
            if (pose.tick(S2A_LIST_WALK_START)==Sequence::ended) ++phase;
        } else if (phase==1) {
            pose.tick(S2A_LIST_JUMP_LAND);
            if (moveWithProbes(e,world,4,true)&1) {
                e.vx=-0x120;
                reset(); ++phase;
            }
        } else if (unsigned(e.x()-scroll_x)>=256 || pose.tick(S2A_LIST_WALK_START)==Sequence::ended) {
            reset(); state=2; phase=0;
        }
        break;
    case 2:
        if (!(clock&31) && near(36,28)) {
            side=e.x()<player_x;
            state=3; reset();
        } else if (pose.tick(S2A_LIST_WALK_STEP)==Sequence::changed) {
            auto hits=moveWithProbes(e,world,4,false);
            if (hits&2) {
                e.vy=-0x380; e.vx=-256; reset(); state=1; phase=0;
            } else if (!(hits&1)) {
                e.vx=0; reset(); state=1; phase=1;
            }
        }
        break;
    case 3:
        dx=0; half_w=12; half_h=24;
        if (pose.frame==10 || pose.frame==11) { dx=-8;dy=4;half_w=half_h=20; }
        else if (pose.frame==13) { dx=9;dy=2;half_h=23; }
        if (pose.tick(S2A_LIST_COUNT+(side^left))==Sequence::ended) {
            dx=0;half_w=12;half_h=24;state=2;
        }
        break;
    case 4:
        if (!phase) { ++phase; return conceal; }
        if (phase==1) {
            if (unsigned(e.x()-scroll_x)<(e.argument&15)*16) {
                pose.frame=14;
                ++phase;
                return emerge;
            }
        } else if (moveWithProbes(e,world,4,true)&1) {
            left=e.x()<player_x;
            e.vx=stage2_data.a_side_speeds[left];
            state=2; phase=0; side=0;
        }
        break;
    case 5:
        if (!phase) { ++phase; return follow; }
        if (phase==1) {
            if (near(96,32) || (!(clock&15) && --e.argument==0)) {
                reset(); ++phase;
            } else {
                if (!clock) side^=1;
                if (pose.tick(S2A_LIST_WALK_NEAR)==Sequence::changed) {
                    e.vx=stage2_data.a_walk_near_speeds[side];
                    e.px+=e.vx;
                }
            }
        } else {
            if (pose.tick(S2A_LIST_TO_STATE_2)==Sequence::ended) {
                e.vx=-0x120; side=0; state=2; phase=0;
            }
        }
        break;
    case 6:
        moveWithProbes(e,world,4,true);
        if (!phase) { reset();wait=4;++phase; }
        else if (phase==1) { if (!--wait) ++phase; }
        else {
            const auto result=pose.tick(S2A_LIST_THROW);
            if (result==Sequence::ended) return clear;
            if (result==Sequence::changed && pose.frame>=0x1d && free_slot) {
                ++throws;
                return burst;
            }
        }
        break;
    default: throw std::runtime_error("unknown walker state");
    }
    return none;
}
void Entity::step_fragment() {
    if (argument>=4) throw std::runtime_error("invalid fragment number");
    if (!age++) {
        debris.frame=object_data_stage2.records[0x32].frame;
        auto speed=stage2_data.a_release_speeds[argument];
        vx=speed.vx; vy=speed.vy;
    } else {
        debris.play(stage2_data.a_fall_lists[argument]);
        vy=std::int16_t(vy+56);
        px+=vx; py+=vy;
    }
}

void Walker::debris(Entity& e) const {
    const unsigned i=throws-1;
    if (i>=STAGE2_A_THROWS) throw std::runtime_error("walker throw outside sequence");
    const auto& v=stage2_data.a_throw_speeds[i];
    e.kind=stage2_data.a_throw_kinds[i];
    e.px+=std::int8_t(v.x)*256;
    e.py+=std::int8_t(v.y)*256;
}
}
