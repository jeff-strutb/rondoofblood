#include "play.hpp"
extern "C" {
#include "data/disc_data.h"
#include "data/player_data.h"
#include "data/object_data.h"
#include "data/object_tables.h"
}
#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace singular {
unsigned Stats::potion_tick(Word wave,int& recovery) {
    if (!potion || (wave&3)) return 0;
    recovery=128;
    if (!--potion) { recovery=1; return 9; }
    for (unsigned i=0;i<6;++i)
        if (potion==player_data.invincible_marks[i]) return player_data.invincible_scripts[i];
    return 0;
}

void Stats::add_points(int points) {
    const int old=score;
    score=std::min(999999,score+points);
    if (((old/1000%10)^(score/1000%10))&10) stock=std::min(99,stock+1);
}

void Pickup::overlap(Entity& e,int x,int y,int half_w,int half_h,int scroll_x,int scroll_y) {
    const auto& record=object_data_stage2.records[e.kind-0x81];
    int w=e.kind==0x83 ? 4 : record.hitbox_half_w;
    int h=e.kind==0x83 ? 4 : record.hitbox_half_h;
    taken=state && record.hitbox_on && !e.delay &&
        unsigned(x-scroll_x)<256 && unsigned(y-scroll_y)<256 &&
        unsigned(e.x()-scroll_x)<256 && unsigned(e.y()-scroll_y)<256 &&
        std::abs(x-e.x())<w+half_w && std::abs(y-e.y())<h+half_h;
    if (e.delay) --e.delay;
}

bool Pickup::tick(Entity& e,const World& world,int scroll_y,Stats& stats,int player_px,int player_py,bool left) {
    if (e.kind==0x9f) {
        if (!state) {
            stats.add_points(object_data_stage2.item_pickup_score[timer]);
            frame=object_data_stage2.item_pickup_frame[timer];
            picture=24;
            e.vy=-512;
            ++state;
        } else {
            if (state==1) e.py+=e.vy;
            if (!--picture) {
                if (state==2) return false;
                ++state;
                picture=16;
            }
        }
        return true;
    }
    if (e.kind<0x83 || e.kind==0x89 || e.kind>0x93)
        throw std::runtime_error("unsupported pickup kind");
    if (!state && e.kind==0x93 && stats.extra_life) e.kind=0x84;
    if (!state && object_data_stage2.item_change_kind[stats.item]==e.kind)
        e.kind=0x84;
    const bool small=e.kind==0x83;
    if (e.kind==0x88) {
        if (sparkle.play(object_data_stage2.item_lists[ITEM_LIST_KIND88])==Sequence::changed)
            frame=sparkle.frame;
        picture=frame;
    }
    if (taken) {
        if (e.kind>=0x8c && e.kind<=0x92) {
            unsigned previous=object_data_stage2.item_change_kind[stats.item];
            stats.item=object_data_stage2.item_change_field[e.kind-0x80];
            stats.first_use=true;
            if (!previous) return false;
            e.kind=previous;
            e.delay=96;
            state=0;
            taken=false;
            e.px=player_px;
            e.py=player_py-8*256;
            e.vx=object_data_stage2.item_change_throw[left];
            e.vy=-320;
            return true;
        }
        if (e.kind==0x8a) {
            stats.potion=128;
            return false;
        }
        if (e.kind==0x93) {
            stats.extra_life=true;
            stats.stock=std::min(99,stats.stock+1);
            timer=4;
            e.kind=0x9f;
            state=0;
            taken=false;
            return true;
        }
        if (e.kind==0x8b) {
            if (stats.health<0x5c) {
                stats.health=std::min(0x5c,stats.health+0x28);
                return false;
            }
            timer=3;
            e.kind=0x9f;
            state=0;
            taken=false;
            return true;
        }
        if (e.kind>=0x85) {
            timer=e.kind-0x85;
            stats.score_add=std::min(9999,stats.score_add+object_data_stage2.item_score_add[timer]);
            e.kind=0x9f;
            state=0;
            taken=false;
            return true;
        }
        stats.hearts=std::min(99,stats.hearts+object_data_stage2.item_heart_add[e.kind-0x83]);
        return false;
    }
    auto probe=[&](unsigned row) {
        unsigned terrain=0;
        for (int i=0;i<3;++i) {
            const auto& c=object_data_stage2.probes[row][i];
            if (!c.present) continue;
            int x=e.x()+std::int16_t(c.dx),y=e.y()+std::int16_t(c.dy);
            if (unsigned(x)<world.width*8 && unsigned(y)<world.height*8)
                terrain|=world.terrain[world.index(x,y)].attribute;
        }
        if (terrain&0x10) { e.vx=0; e.vy=64; return 0x10; }
        return int(terrain&0x21);
    };
    auto drift=[&] {
        unsigned phase=((angle>>8)+64)&255;
        int speed=disc_data.sine[phase&127]&511;
        e.vx=phase&128 ? -speed : speed;
        e.vy=128;
        angle+=0x280;
    };
    switch (state) {
    case 0:
        frame=object_data_stage2.records[e.kind-0x81].frame;
        picture=small ? 4 : object_data_stage2.item_frame_by_character[(e.kind-0x84)*2];
        if (small) timer=96;
        ++state;
        break;
    case 1:
        if (e.vy>=0 && (probe(2)&0x21)) return false;
        frame=picture;
        ++state;
        break;
    case 2: {
        if (!small) {
            if (moveWithProbes(e,world,0,true)&1) { timer=240; ++state; }
            break;
        }
        e.px+=e.vx; e.py+=e.vy;
        int ground=probe(0);
        if (ground&0x21) ++state;
        if (ground!=0x10) drift();
        break;
    }
    case 3:
    case 4:
        if (unsigned(e.y()-scroll_y)<256) {
            if (!small) moveWithProbes(e,world,0,true);
            else {
                int ground=probe(0);
                if (ground==0x10) e.py+=e.vy;
                else if (!ground) { e.px+=e.vx; e.py+=e.vy; drift(); }
            }
        }
        if (!--timer) {
            if (state==4) return false;
            timer=small ? 64 : 80; ++state;
        } else if (state==4) frame=(timer&2) ? picture : 0;
        break;
    }
    return true;
}
}
