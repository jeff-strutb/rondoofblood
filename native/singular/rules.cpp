#include "rules.hpp"
#include <stdexcept>
extern "C" {
#include "data/disc_data.h"
#include "data/player_data.h"
#include "data/player_object_data.h"
#include "data/stage2_data.h"
#include "data/object_data.h"
#include "data/object_tables.h"
}

namespace singular {
// PlayerDistanceSum keeps the carry between additions, including when
// subtracting complemented bytes from the original object slots.
unsigned DropRoll::index(int x,int player,unsigned animation,unsigned timer) const {
    const unsigned distance=unsigned(x)>=256 || unsigned(player)>=256 ? 255 :
        unsigned(x>=player ? x-player+1 : player-x);
    unsigned sum=distance;
    for (unsigned i=0;i<slots.size();++i) {
        const bool subtract=i==3 || i==4 || i==7 || i==8 || i==11 || i==12;
        sum+=subtract ? 255-slots[i] : slots[i];
    }
    if (sum && !(distance==256 && sum==256+13*255)) sum=(sum-1)%255+1;
    return (sum+animation-timer)&15;
}

// player_input.c player_read_pad. Button I needs three consecutive samples.
unsigned Buttons::read(unsigned held) {
    unsigned previous=current;
    current=held;
    history=(history<<8)|(held&255);
    const auto steady=history&(history>>8)&(history>>16)&~(history>>24)&1u;
    return (held&~previous&0xfeu)|steady;
}

void Animation::read() {
    for (unsigned i=0;i<player_data.animation_count;++i) {
        const auto& entry=player_data.animations[i];
        if (entry.number!=number) continue;
        if (step>=entry.list.count) throw std::runtime_error("animation step outside list");
        const auto* at=&entry.list.steps[step];
        if (at->hold==0xfe) {
            step=0;
            at=entry.list.steps;
        }
        timer=at->hold;
        if (timer!=0xff) frame=at->frame;
        return;
    }
    throw std::runtime_error("unknown player animation");
}
void Animation::start(unsigned animation) {
    number=animation;
    step=0;
    read();
}
void Animation::tick() {
    if (timer==0xff) return;
    if (--timer==0) { ++step; read(); }
    else {
        auto remaining=timer;
        read();
        timer=remaining;
    }
}
int backstep_speed(int facing) { return player_data.backstep_speeds[facing<0]; }
int ledge_nudge(bool high,int facing) {
    return (high ? player_data.ledge_nudge_b : player_data.ledge_nudge)[facing<0];
}
int walking_speed(int facing) { return player_data.walk_speeds[facing<0]; }

// player_moves.c player_to_air keeps the pre-jump facing.
void Air::start(int direction,int previous) {
    facing=previous;
    kind=direction==facing ? 0x80 : 0;
    turned=false;
    vx=direction ? player_data.jump_speeds[direction<0] : 0;
    vy=-0x4b0;
    pose.start(kind ? 2 : 10);
}
void Air::control(int direction,bool jump,bool attacking) {
    if (turned || !direction) return;
    if (!vx) {
        turned=facing!=direction;
        facing=direction;
        if (!attacking) vx=player_data.air_turn_speeds[facing<0];
    } else if (direction!=facing && ((vx>0)==(facing>0))) {
        facing=direction;
        turned=true;
        if (jump && !attacking) vx=player_data.air_turn_speeds[facing<0];
    }
}
bool Air::backflip() {
    if (kind || pose.step>=2 || (!pose.step && pose.timer>=8)) return false;
    const int whole=vx>>8;
    if (whole && bool(whole&4)==(facing<0)) return false;
    vx=player_data.knock_speeds[facing<0];
    vy=-0x240;
    kind=1;
    turned=false;
    pose.start(0x31);
    return true;
}
void Air::gravity() {
    vy=std::int16_t(vy+0x38);
    if (vy>=0x700) vy&=~255;
}

static auto object_animation(unsigned number) {
    const auto& data=player_object_data;
    for (unsigned i=0;i<data.animation_count;++i)
        if (data.animations[i].number==number) return data.animations[i].list;
    throw std::runtime_error("missing player object animation");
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

int scaled_sine(unsigned phase,int scale) {
    const int product=(disc_data.sine[phase&127]&511)*scale;
    return std::int16_t((phase&128 ? -product : product)>>8);
}

Word advance_random(Word& state) {
    state=state*0x01010101u+1u;
    return state>>24;
}

// stage2_a.c stage2_kind_21. Only the initial attempt ignores scroll speed.
int SpawnerState::tick(int speed,unsigned occupied,Word& random) {
    if (initialized) {
        if (speed<=0) return -1;
        if (wait) { --wait; return -1; }
    }
    initialized=true;
    for (int i=0;i<6;i+=2) {
        if (occupied&(3u<<i)) continue;
        wait=stage2_data.a_spawn_timers[advance_random(random)&3];
        return i;
    }
    return -1;
}

// object.c object_play_list consumes a separate tick for the end marker.
Sequence::Result Sequence::tick(unsigned list) {
    return play(list<S2A_LIST_COUNT ? stage2_data.a_lists[list] : stage2_data.a_turn_lists[list-S2A_LIST_COUNT]);
}

Sequence::Result Sequence::play(const FrameListData* data) {
    if (timer) { --timer; return held; }
    if (step>=data->count || !data->pairs[step].hold) {
        step=0;
        return ended;
    }
    const auto& pair=data->pairs[step++];
    frame=pair.frame;
    timer=pair.hold-1;
    return changed;
}

int Light::tick(unsigned hit,unsigned argument,unsigned flags,unsigned occupied) {
    const unsigned type=kind&127;
    if (!state) {
        pose.frame=type==0x31 ? 7 : 1;
        state=1;
        return -1;
    }
    if (type==1) pose.play(object_data_stage2.item_lists[ITEM_LIST_RELEASE]);
    else if (type==0x30) pose.tick(S2A_LIST_THROWN_PIECE);
    else if (type==0x31) pose.tick(S2A_LIST_BREAK_AT_FIVE);
    else throw std::runtime_error("unknown breakable kind");
    if (hit<5) return -1;
    marked=flags&0x80;
    piece_kind=type==0x30 ? 0x9c : 0x9b;
    piece_y=type==0x30 ? -6 : 0;
    kind=argument;
    immunity=16;
    state=0;
    for (int i=0;i<4;++i) if (!(occupied&(1u<<i))) return i;
    return -1;
}
}
