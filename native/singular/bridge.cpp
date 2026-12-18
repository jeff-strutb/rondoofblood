#include "play.hpp"
#include "family.hpp"
#include <algorithm>
extern "C" {
#include "data/stage3s_data.h"
}
namespace singular {
namespace {
const auto& data=stage3s_data;
void place(BridgePart& p,int x,int y) {
    p.px=x*256+(p.px&255);
    p.py=y*256+(p.py&255);
}
}
bool BridgePart::past_edge() const {
    auto far=[](int coordinate) {
        const auto screen=std::int8_t(coordinate>>16);
        return screen && ((coordinate&0x8000)!=0)==(screen>0);
    };
    return far(px) || far(py);
}

// Kind 2E only applies its velocity during initialization. Its record has no visible frame.
void BridgePart::spark(const BridgePart& source,Word& random) {
    px=source.px+(int(advance_random(random)&15)-8)*256;
    py=source.py-32*256;
    behind=source.behind;
    vy=512;
    state=1;
}

void BridgePart::layer(unsigned mask,unsigned head_state,bool flash) {
    const int y=py>>8;
    attr=flash ? 0x86 : head_state==2 ? data.chain_attr_by_height[(y&255)>>4] : 0;
    left=vx>=0;
    behind=(mask&(vy<0 ? 2 : 1)) && y>=116 && y<176;
    burst=false;
}
void BridgePart::fall() {
    if (vy<7*256) vy+=56;
    py+=vy;
}
void BridgePart::projectile(unsigned index,bool facing) {
    burst=false;
    switch (state) {
    case 0:
        left=facing; hit=2; w=h=8;
        vx=data.thrown_vxs[index]*(left ? -1 : 1); vy=1024;
        ++state;
        break;
    case 1:
        pose.play(data.chain_lists[CHAIN_LIST_THROWN_FLY]);
        px+=vx; py+=vy;
        if (((py>>8)&255)>=127) {
            py=(py&~0xff00)+127*256;
            burst=true; w=16; h=12;
            vx=0; vy=-256;
            pose.step=pose.timer=0;
            ++state;
        }
        break;
    case 2:
        pose.play(data.chain_lists[CHAIN_LIST_THROWN_BREAK]);
        if (pose.step>=4) { hit=0; fall(); }
        break;
    }
}
void BridgeBoss::start() {
    head.vx=head.vy=0;
    head.behind=false;
    spawned=true;
    history={};
    for (auto& p:parts) {
        p={};
        p.px=head.px; p.py=head.py;
    }
}
void BridgeBoss::segment(unsigned i,bool flash) {
    auto& p=parts[i];
    p.layer(mask,head.state,flash);
    if (!p.state) { p.state=1; p.hit=2; return; }
    if (p.state==2) return;
    auto follow=[&](bool quick) {
        const auto* lags=quick ? data.segment_lags_short : data.segment_lags;
        const unsigned lag=i<STAGE3S_SEGMENT_LAGS ? lags[i] :
            (quick ? data.segment_lags_short_past[0] : data.segment_lags_past[0]);
        const auto& v=history[(cursor+lag+4)%history.size()];
        p.vx=v.x; p.vy=v.y;
        p.px+=p.vx; p.py+=p.vy;
    };
    switch (mode) {
    case 0: case 1: case 2:
        if (!mode) p.hit=data.chain_hitbox_by_sign[p.vy<0];
        follow(mode==2);
        p.pose.frame=data.segment_frames[i];
        p.w=p.h=data.segment_half_sizes[p.pose.frame-1];
        if (p.vx>=-512 && p.vx<512) p.pose.frame+=7;
        break;
    case 3: p.vy=0; return;
    case 4: case 5:
        if (mode==5) p.hit=0;
        p.fall();
        break;
    case 6:
        p.pose.play(data.chain_lists[CHAIN_LIST_SEGMENT_STRUCK]);
        p.hit=2; follow(false);
        break;
    case 7:
        p.hit=0;
        if (frames&3) return;
        p.pose.play(data.chain_lists[CHAIN_LIST_SEGMENT_FALL]);
        follow(false);
        if (unsigned(p.py)>=65536) p.state=2;
        break;
    }
    p.burst=(p.py>>8)>=224 && (p.py>>8)<240;
}

BridgeBoss::Action BridgeBoss::step(int player_px,int player_py,bool killed,bool flash,Word& random,bool skip) {
    auto& o=head;
    sound=0;
    if (o.state==4) return none;
    if (skip && gauge && !killed && o.state!=3) {
        o.burst=false;
        for (auto& p:parts) p.burst=false;
        return none;
    }
    Action result=none;
    ++frames;
    if (killed && o.state<3) { o.state=3; phase=0; }
    o.layer(mask,o.state,flash);
    auto list=[&](unsigned id){ return o.pose.play(data.chain_lists[id])==Sequence::ended; };
    auto reset=[&]{ o.pose.timer=o.pose.step=0; };
    auto move=[&]{ o.px+=o.vx; o.py+=o.vy; };
    switch (o.state) {
    case 0: o.w=16; o.h=12; ++o.state; break;
    case 1:
        if (list(CHAIN_LIST_RISE)) { o.hit=2; gauge=true; ++o.state; }
        break;
    case 2:
        switch (phase) {
        case 0:
            mode=0; o.vx=o.vy=0;
            phase=data.chain_picks[picks++&7];
            break;
        case 1:
            sound=0x88;
            mode=1; mask=2; o.pose.frame=16;
            side=advance_random(random)&1;
            place(o,std::int16_t(data.chain_orbit_places[side].x),data.chain_orbit_places[side].y);
            start(); angle=0; ++phase;
            break;
        case 2:
            if (!(frames&1)) {
                const int dx=data.chain_shifts[side]*256;
                o.px+=dx;
                for (auto& p:parts) p.px+=dx;
            }
            o.vx=scaled_sine(angle+64,1024)+data.chain_orbit_vx_adds[side];
            o.vy=scaled_sine(angle,1024);
            move(); angle+=data.chain_orbit_turns[side];
            if ((o.px>>16)==-2 || (o.px>>16)==2) phase=0;
            break;
        case 3:
            sound=0x89;
            mask=2; reset();
            place(o,advance_random(random),272);
            start();
            o.vx=data.chain_dives[advance_random(random)&3].vx;
            o.vy=data.chain_dives[advance_random(random)&3].vy;
            if ((o.px>>8)<((player_px>>8)&255)) o.vx=-o.vx;
            ++phase;
            break;
        case 4: {
            list(CHAIN_LIST_DIVE);
            o.hit=data.chain_hitbox_by_sign[o.vy<0];
            // A single fractional accumulator feeds all 23 vertical carries.
            int fraction=o.py&255;
            auto lift=[&](BridgePart& p) {
                fraction+=224;
                p.py+=fraction&256;
                fraction&=255;
            };
            lift(o);
            for (auto& p:parts) lift(p);
            o.py=(o.py&~255)+fraction;
            o.vy+=44; move();
            if ((o.py>>16)==8) { o.attr=0; phase=0; }
            break;
        }
        case 5:
            mask=3; thrown=0; side=advance_random(random)&1;
            place(o,data.chain_leap_xs[side],272);
            start(); o.vx=std::int16_t(data.chain_leap_vxs[side]);
            o.vy=-2304; o.pose.frame=128; reset();
            mode=2; count=48; ++phase;
            break;
        case 6:
            o.vy+=44; move(); o.vx+=data.chain_leap_vx_adds[side];
            if (!--count) { mode=3; ++phase; }
            break;
        case 7: if (list(CHAIN_LIST_LAND)) { count=128; ++phase; } break;
        case 8:
            if (list(CHAIN_LIST_THROW)) ++phase;
            else if (!(frames&3) && o.pose.step>=16 && o.pose.frame==19 && thrown<4) {
                ++thrown; result=shot;
            }
            break;
        case 9:
            if (list(CHAIN_LIST_SINK)) { mode=4; o.vy=0; ++phase; }
            break;
        case 10:
            o.fall();
            if ((o.py>>16)==2) phase=0;
            break;
        }
        break;
    case 3:
        switch (phase) {
        case 0: o.hit=0; o.vy=0; mode=3; ++phase; break;
        case 1:
            mode=5; o.fall();
            if (!(frames&7)) result=spark;
            if ((o.py>>16)==4) { mask=0; mode=6; count=48; ++phase; }
            break;
        case 2:
            if (!--count) {
                sound=0x8a;
                o.px=player_px; o.py=320*256+(player_py&255);
                start();
                for (int i=0;i<22;++i) parts[i].py+=(i+1)*4096;
                o.hit=2; o.vy=-2432; reset(); ++phase;
            }
            break;
        case 3:
            o.burst=!(frames&3);
            list(CHAIN_LIST_LEAP); o.vy+=44; move();
            if (o.vy>=0) { o.hit=0; mode=7; reset(); count=22; ++phase; }
            break;
        case 4:
            list(CHAIN_LIST_DISSOLVE);
            if (!(frames&3)) {
                ++fade; o.vy+=24; move();
                if (unsigned(o.py)>=2*65536) { o.state=4; o.pose.frame=0; return reward; }
            }
            break;
        }
        break;
    }
    cursor=(cursor+history.size()-1)%history.size();
    history[cursor]={o.vx,o.vy};
    // The head loses its pace bits on a lethal hit. A rebuilt column loads
    // fresh segment records, so those parts can skip independently.
    if (spawned) for (unsigned i=0;i<parts.size();++i) {
        if (skip && o.state==3 && phase>=3 && parts[i].state) parts[i].burst=false;
        else segment(i,flash);
    }
    return result;
}

void Play::update_bridge(Arena& a) {
    auto& b=*a.bridge;
    auto& head=b.head;
    auto& damage=a.damage;
    const auto& event=*a.entry;
    const int start=event.scroll_start,end=event.scroll_end,top=event.effect_top;
    const int now=std::clamp(scroll_x,start,end);
    const int dx=now-a.origin;
    if (head.state==1) head.px-=(((now-start)>>2)-((a.origin-start)>>2))*256;
    else if (head.state>=2) {
        head.px-=dx*256;
        for (auto& p:b.parts) p.px-=dx*256;
    }
    a.origin=now;
    if (head.state==4) { update_reward(a); return; }
    const auto& data=object_tables(event.family);
    if (damage.apply(a.body.kind,event.family)) award(data.kind_scores[4]);
    hit_sound(a.body,damage);
    if (damage.pause) --damage.pause;
    const bool slow=b.gauge && stopwatch.active && data.slow_skips[stopwatch.crash][16+(tick&7)];
    auto action=b.step(px-now*256,py-(top+22)*256,damage.health<0,damage.flash,random,slow);
    if (b.sound) sounds.push_back(b.sound);
    for (auto& p:a.sparks) p.px-=dx*256;
    a.sparks.erase(std::remove_if(a.sparks.begin(),a.sparks.end(),
        [](const BridgePart& p){return p.past_edge();}),a.sparks.end());
    if (action==BridgeBoss::spark) a.sparks.emplace_back().spark(head,random);
    if (action==BridgeBoss::shot) {
        BridgePart p;
        p.px=head.px; p.py=head.py;
        a.missiles.push_back(p);
    }
    auto burst=[&](const BridgePart& p) {
        if (!p.burst) return;
        sounds.push_back(0x23);
        for (Word i=0;i<6;++i) {
            Entity chip{Role::rubble,event.id,0x9a,i,event.resource,now*256+p.px,top*256+p.py};
            chip.family=event.family;
            chip.debris.frame=data.item_thrown_frame[0];
            chip.vx=data.item_thrown_vx[i]; chip.vy=data.item_thrown_vy[i];
            objects.push_back(chip);
        }
    };
    auto touch=[&](const BridgePart& p,Word kind) {
        if (!p.hit || !p.w || unsigned(p.px)>=65536 || unsigned(p.py)>=65536) return;
        Entity part{Role::boss,event.id,kind,0,event.resource,now*256+p.px,top*256+p.py};
        part.family=event.family;
        part.walker.half_w=p.w; part.walker.half_h=p.h;
        if (!attack_hit(part)) contact(part);
    };
    for (auto& p:a.missiles) if (p.state) p.px-=dx*256;
    a.missiles.erase(std::remove_if(a.missiles.begin(),a.missiles.end(),
        [](const BridgePart& p){return p.state && p.past_edge();}),a.missiles.end());
    for (auto& p:a.missiles) {
        if (!p.state || !stopwatch.skips(0x26,tick,event.family)) {
            if (!p.state && head.left) sounds.push_back(0x25);
            p.projectile(b.thrown-1,head.left);
            burst(p);
        }
        touch(p,0x26);
    }
    for (auto it=b.parts.rbegin();it!=b.parts.rend();++it) {
        burst(*it);
        if (it->state==1) touch(*it,0x25);
    }
    burst(head);
    a.body.px=now*256+head.px;
    a.body.py=top*256+head.py;
    if (head.hit && unsigned(head.px)<65536 && unsigned(head.py)<65536) {
        const auto hit=attack_hit(a.body);
        damage.finish(hit);
        if (!hit) contact(a.body);
    } else damage.finish(0);
}
}
