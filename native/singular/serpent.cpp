#include "play.hpp"
#include "family.hpp"
#include "footing.hpp"
extern "C" {
#include "data/stage2_data.h"
#include "data/disc_data.h"
#include "data/object_data.h"
}
namespace singular {
// Hit tests run after dispatch. The following update consumes the hit,
// including the first tick of both the flash and the movement pause.
bool EnemyHit::apply(unsigned kind,Family family) {
    sound=0;
    if (flash) --flash;
    const auto hit=pending;
    pending=0;
    if (!hit || health<0) return false;
    const auto& data=object_tables(family);
    const auto& record=data.records[kind-1];
    const auto loss=data.hit_damage[record.nibble*16+hit];
    if (!loss) return false;
    immunity=data.hit_invulnerable_frames[hit];
    pause=data.hit_hurt_frames[hit];
    flash=3;
    health-=loss;
    const unsigned death=record.hit_reaction>>5;
    if (health>=0) sound=data.hit_sound_commands[(record.hit_status>>3)&3];
    else if (death) sound=data.hit_play_sound_commands[death-1];
    return health<0;
}

void EnemyHit::finish(unsigned hit) {
    if (immunity) --immunity;
    else pending=hit;
}

bool Entity::step_spit(const World& world) {
    if (!age++) {
        px-=12*256; py-=38*256;
        auto speed=[](unsigned angle) {
            int v=(disc_data.sine[angle&127]&511)*2;
            return angle&128 ? -v : v;
        };
        unsigned angle=stage2_data.a_launch_angles[argument];
        vx=speed(angle+64);
        vy=speed(angle);
        return true;
    }
    if (delay) return debris.tick(S2A_LIST_CLEAR)!=Sequence::ended;
    debris.tick(S2A_LIST_FLY);
    px+=vx; py+=vy;
    Footing terrain{world};
    bool impact=false;
    int depth=-1;
    for (int i=0;i<3;++i) {
        auto c=object_data_stage2.probes[8][i];
        if (!c.present) continue;
        const int at=y()+std::int16_t(c.dy);
        auto hit=terrain.tile(x()+std::int16_t(c.dx),at);
        if (hit&16) { vx=0; vy=64; depth=-1; break; }
        if (depth<0 && (hit&0x21)) depth=at&7;
    }
    if (depth>=0) { py-=depth*256; impact=true; }
    for (int i=0;i<2;++i) {
        auto c=object_data_stage2.probes[9][(vx<0 ? 0 : 2)+i];
        if (!c.present) continue;
        const int at=x()+std::int16_t(c.dx);
        if (terrain.tile(at,y()+std::int16_t(c.dy))&2) {
            px+=((vx<0 ? 7 : 0)-(at&7))*256;
            impact=true;
            break;
        }
    }
    if (impact) { delay=1; vx=0; vy=-256; debris={}; }
    return true;
}

Serpent::Action Serpent::tick(Entity& e,int distance,Word& random,unsigned wave) {
    clock=(clock+1)&255;
    const auto frame=head.frame;
    if (!frame) w=h=0;
    else if (frame==5 || frame==6) {
        dx=frame==5 ? -44 : -56;
        dy=-8;
        w=frame==5 ? 60 : 72;
        h=16;
    } else { dx=-12; dy=-16; w=28; h=40; }
    if (dead && state<3) {
        state=3;
        phase=0;
    }
    if (!state) {
        state=1;
        damage.health=object_data_stage2.records[0x23].health;
        base_x=e.px;
        base_y=e.py;
        return none;
    }
    if (state==3) {
        if (!phase) {
            head.step=head.timer=0;
            remaining=64;
            phase=1;
        } else {
            if (!--remaining) return clear;
            e.py+=e.vy;
            e.vy+=2;
            e.py+=e.vy;
            for (int i=0;i<8;++i) if ((wave&63)==stage2_data.a_drip_times[i]) {
                drip=i;
                return splash;
            }
        }
        return none;
    }
    Action result=none;
    if (state==1) {
        if (!(clock&63)) { state=2; phase=0; }
        else if (head.tick(S2A_LIST_SWAY)==Sequence::changed) {
            e.vx=std::int8_t(stage2_data.a_sway_speeds[side])*256;
            e.px+=e.vx;
            if (++moves==32) { side^=1; moves=0; }
        }
    } else if (!phase) {
        phase=stage2_data.a_attack_order[next++&7];
        if (!phase) state=1;
        else head.step=head.timer=0;
    } else if (phase==1) {
        phase=(advance_random(random)&1) && distance<112 ? 3 : 2;
    } else if (phase==3) phase=4;
    else {
        if (head.tick(phase==2 ? S2A_LIST_DROP_THREE : S2A_LIST_SOUND_AT_NINE)==Sequence::ended) {
            state=1; phase=0;
        } else if (phase==2 && head.step==15) result=launch;
    }
    base_x=e.px;
    base_y=e.py;
    base.tick(S2A_LIST_FOLLOW_BELOW);
    return result;
}
}
