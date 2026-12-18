#include "play.hpp"
#include "footing.hpp"
extern "C" {
#include "data/stage2_data.h"
#include "data/object_data.h"
}

namespace singular {
Chain::Chain(const Event& source,int player_x) {
    const auto& record=object_data_stage2.records[0x34];
    for (unsigned i=0;i<parts.size();++i) {
        auto& e=parts[i];
        e={Role::segment,source.id,0x35,i,source.resource,int(source.x)*256,int(source.y)*256};
        e.walker.left=e.x()>=player_x;
        e.walker.half_w=i ? record.hitbox_half_w : 16;
        e.walker.half_h=i ? record.hitbox_half_h : 22;
        e.walker.dy=i ? 0 : 16;
        e.debris.frame=stage2_data.c_chain_frames[i];
        angles[i]=stage2_data.c_chain_pieces[i];
        swing[i]=256;
    }
    parts.back().walker.damage.health=16;
}

Word Chain::step(unsigned wave,bool loose,bool pool,bool skip) {
    Word action=0;
    for (unsigned i=0;i<parts.size();++i) {
        auto& e=parts[i];
        if (e.age<0) continue;
        if (!e.age++) continue;
        auto& hit=e.walker.damage;
        if (i==7) {
            hit.apply(0x35);
            if (hit.pause) { --hit.pause; continue; }
            if (!skip && hit.health<0) dying=true;
        }
        if (skip) continue;
        if (dying) {
            if (!e.delay) {
                e.delay=1;
                e.debris.timer=stage2_data.c_segment_waits[i];
            } else if (!e.debris.timer || !--e.debris.timer) {
                if (i) { origin=i; e.age=-1; action=stage2_data.c_segment_kinds[i]; }
                else if (remains==8) e.age=-1;
                else if (!(wave&3) && loose) { origin=0; ++remains; action=0x9e; }
            }
            continue;
        }
        if (i==7) {
            auto& box=e.walker;
            box.dx=20; box.half_w=20; box.half_h=phase==2 ? 20 : 12;
            const bool ended=e.debris.play(stage2_data.c_head_lists[phase])==Sequence::ended;
            if (!phase && ended && loose) action=0x3a;
            if ((!phase && hit.health<8) || (phase==1 && ended)) {
                ++phase;
                e.debris.step=e.debris.timer=0;
                if (phase==2) for (auto& v:swing) v=v<0 ? -448 : 448;
            } else if (phase==2 && e.debris.timer==7 && pool) action=0x3b;
        }
        if (e.walker.left) e.vx=-e.vx;
        e.px+=e.vx;
        e.py+=e.vy;
        if (i+1<parts.size()) {
            auto& next=parts[i+1];
            next.px=e.px; next.py=e.py;
            next.vx=scaled_sine(angles[i]+64,2048);
            next.vy=scaled_sine(angles[i],2048);
        }
        int angle=(angles[i]+(swing[i]>>8))&255;
        if (swing[i]>0 && angle>=240) { angle=240; swing[i]=-swing[i]; }
        else if (swing[i]<0 && angle<160) { angle=160; swing[i]=-swing[i]; }
        angles[i]=angle;
    }
    return action;
}

bool Entity::step_chain_shot(const World& world,Word& random) {
    const bool slow=kind==0x3b;
    const int direction=walker.left ? -1 : 1;
    if (!age++) {
        vx=direction*(slow ? 256 : 1024);
        if (slow) flight.angle=advance_random(random);
        else debris.frame=0x19;
        return true;
    }
    const auto solid=[&]{return Footing{world}.tile(x(),y())&3;};
    if (slow) {
        debris.play(stage2_data.c_wobbling_list);
        px+=vx;
        py+=std::int16_t(stage2_data.c_wobbling_drifts[argument&3])+vy;
        vy=scaled_sine(flight.angle,48);
        py+=vy;
        flight.angle+=2;
        if (solid()) return false;
    } else if (!delay && solid()) {
        vx=-direction*256; vy=-256; delay=1;
    } else {
        px+=vx; py+=vy;
        vy+=delay ? 24 : 9;
    }
    return px>=0 && py>=0 && x()<int(world.width*8) && y()<int(world.height*8);
}

void Play::update_chains(unsigned& loose) {
    auto free_slot=[&] {
        int slot=0;
        while (slot<16 && (loose&(1u<<slot))) ++slot;
        return slot;
    };
    for (auto& chain:chains) {
        auto& mouth=chain.parts.back();
        auto& hit=mouth.walker.damage;
        const bool alive=hit.health>=0,eligible=hit.pending>=5;
        unsigned pool=0;
        for (const auto& e:objects)
            if (e.id==mouth.id && e.argument>=0x19 && e.argument<0x29 &&
                (e.role==Role::chain_shot || e.role==Role::debris))
                pool|=1u<<(e.argument-0x19);
        int slot=free_slot();
        hit.sound=0;
        const Word action=chain.step(tick,slot<16,pool!=0xffff,stopwatch.skips(0x35,tick));
        hit_sound(mouth,hit);
        if (alive && hit.health<0) {
            award(object_data_stage2.kind_scores[0x35-0x20]);
            if (Word reward=eligible ? enemy_drop(mouth,scroll_x,0x35) : 0; reward && slot<16) {
                Entity drop{Role::drop,mouth.id,reward,0,mouth.bank,mouth.px,mouth.py};
                drop.slot=slot;
                loose|=1u<<slot;
                objects.push_back(drop);
            }
        }
        if (action==0x3a || action==0x3b) {
            const bool slow=action==0x3b;
            unsigned index=0;
            if (slow) while (pool&(1u<<index)) ++index;
            int dx=(mouth.walker.left ? -1 : 1)*(slow ? 12 : 40);
            Entity shot{Role::chain_shot,mouth.id,action,slow ? 0x19+index : 0u,mouth.bank,
                        (mouth.x()+dx)*256,(mouth.y()-(slow ? 0 : 6))*256};
            shot.walker.left=mouth.walker.left;
            if (!slow) { shot.slot=slot; loose|=1u<<slot; }
            objects.push_back(shot);
        } else if (action) {
            const auto& part=chain.parts[chain.origin];
            Entity piece{Role::debris,part.id,action,0,part.bank,part.x()*256,part.y()*256};
            piece.flip_priority=true;
            if (!chain.origin) {
                const auto& place=stage2_data.c_remains_places[chain.remains-1];
                piece.px+=std::int16_t(place.x)*256;
                piece.py+=std::int16_t(place.y)*256;
                piece.slot=slot;
                loose|=1u<<slot;
            }
            objects.push_back(piece);
        }
        if (!chain.dying) {
            for (auto& e:chain.parts) {
                const unsigned struck=attack_hit(e);
                if (&e==&mouth) hit.finish(hit.health>=0 ? struck : 0);
                if (!struck) contact(e);
            }
        }
    }
}
}
