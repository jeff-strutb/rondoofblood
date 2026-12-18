#include "courtyard.hpp"
#include "courtyard_data.h"
namespace singular {
bool Claw::step(const CourtyardBoss& b,unsigned index,int& x,int& y,int& vx,int& vy) {
    static const auto d=read_courtyard();
    px=b.px+d.follow[2*index+b.left];
    py=b.py+26*256;
    if (!aimed) {
        if (b.state!=4 || (b.phase!=2 && b.phase!=3)) return false;
        active=true;
        if (touched) {
            dx=std::int8_t((x>>8)-(px>>8));
            dy=std::int8_t((y>>8)-(py>>8));
            aimed=true;
        }
        return false;
    }
    if (px>=16*256 && px<240*256 && b.state!=4) {
        active=aimed=false;
        return false;
    }
    x=px+dx*256+(vx&255);
    y=py+dy*256+(vy&255);
    if (dx) dx=std::int8_t(dx+d.aim[dx<0]);
    if (dy) dy=std::int8_t(dy+d.aim[dy<0]);
    vx=b.vx; vy=-256;
    return true;
}

// Returns true when the runner emits a fragment at its pre-move position.
bool CourtShot::step(int player,Word& random) {
    static const auto d=read_courtyard();
    if (kind==0x29) {
        if (!state) {
            pose.frame=0x23+(advance_random(random)&1);
            const unsigned pick=advance_random(random)&7;
            vx=courtyard_fling(pick,0); vy=courtyard_fling(pick,1);
            ++state;
        } else if (unsigned(py)>=65536) alive=false;
        else { vy+=0x38; px+=vx; py+=vy; }
        return false;
    }
    const bool runner=kind==0x28;
    ++frames;
    switch (state) {
    case 0:
        px+=(runner ? d.run_launch : d.launch)[left];
        py+=8*256;
        vx=(runner ? d.run_after : d.after)[left];
        vy=(runner ? 4 : 6)*256;
        ++state;
        break;
    case 1:
        pose.play(runner ? d.descend : d.bounce);
        px+=vx; py+=vy;
        if (((py>>8)&255)<(runner ? 200 : 196)) break;
        if (runner) {
            left=(px>>8)<(player&255);
            vx=d.turn_speed[left];
            py=199*256+(py&255);
            pose.frame=0;
        } else {
            py=194*256+(py&255);
            vx=d.bounce_x[advance_random(random)&15];
            vy=d.bounce_y[advance_random(random)&7];
            pose.timer=pose.step=0;
        }
        ++state;
        break;
    case 2:
        if (runner) {
            pose.play(d.run);
            px+=vx;
            alive=unsigned(px)<65536;
            return !(frames&3);
        }
        pose.play(d.fall);
        px+=vx; py+=vy;
        if (unsigned(px)>=65536) { alive=false; break; }
        vy+=18;
        if (((py>>8)&255)>=196) {
            py=196*256+(py&255);
            pose.timer=pose.step=0;
            ++state;
        }
        break;
    case 3:
        alive=pose.play(d.land)!=Sequence::ended;
        break;
    }
    return false;
}

CourtyardBoss::Action CourtyardBoss::step(int player,bool locked,bool killed,Word& random) {
    static const auto d=read_courtyard();
    sound=0;
    ++frames;
    auto restart=[&]{ pose.step=pose.timer=0; };
    auto place=[&](int x,int y) { px=256*x+(px&255); py=256*y+(py&255); };
    auto move=[&]{ px+=vx; py+=vy; };
    auto return_to_walk=[&] {
        advance_random(random);
        phase=0; state=3; restart();
    };
    if (killed && state<5) { state=5; phase=0; }
    switch (state) {
    case 0: count=64; ++state; break;
    case 1: if (!--count) ++state; break;
    case 2:
        switch (phase) {
        case 0: place(-16,48); vx=192; ++phase; break;
        case 1:
            pose.play(d.enter);
            px+=vx;
            if ((px>>8)<288) break;
            pose.frame=0; vx=-1024; vy=1280; restart(); ++phase;
            break;
        case 2:
            if (locked) { count=96; ++phase; }
            break;
        case 3:
            if (!--count) { sound=0x84; place(272,16); ++phase; }
            break;
        case 4:
            pose.play(d.swoop);
            move(); vx+=16; vy-=32;
            if ((py>>8)<-64) { count=64; ++phase; }
            break;
        case 5:
            if (!--count) {
                hittable=true;
                place(240,py>>8);
                vx=-224; vy=512; restart(); ++phase;
            }
            break;
        case 6:
            if (!(frames&31)) sound=0x29;
            pose.play(d.walk);
            move();
            if ((py>>8)>=64) { gauge=true; ++state; phase=0; }
            break;
        }
        break;
    case 3: {
        if (!(frames&31)) sound=0x29;
        auto off=[&]{ return (px>>8)<56 || (px>>8)>=200; };
        auto side=[&]{ return (px>>8)<(player&255); };
        switch (phase) {
        case 0:
            restart();
            count=(advance_random(random)&3)+2;
            outside=off();
            phase=(unsigned(px>>8)>=256 ? side() : (px>>8)<128)==left ? 2 : 1;
            break;
        case 1: case 3:
            if (pose.play(d.turn)==Sequence::ended) { pose.frame=5; left=!left; ++phase; }
            break;
        case 2:
            vx=d.walk_speed[left];
            px+=vx;
            if (pose.play(d.walk)!=Sequence::ended) break;
            if (outside && (px>>8)==200) break;
            if ((outside || !off()) && --count) break;
            count=1;
            phase=side()==left ? 4 : 3;
            break;
        case 4:
            if (pose.play(d.walk)==Sequence::ended && !--count) { ++state; phase=0; }
            break;
        }
        break;
    }
    case 4:
        switch (phase) {
        case 0: restart(); phase=d.attacks[attacks++&7]; break;
        case 1:
            if (pose.play(d.crouch)==Sequence::ended) {
                sound=0x85;
                vx=d.jump_speed[left]; vy=1536; ++phase;
            }
            break;
        case 2:
            touch=false;
            pose.play(vy<0 ? d.drop : d.rise);
            move(); vy-=48;
            if (vy<0 && ((py>>8)&255)<120) { touch=true; ++phase; }
            break;
        case 3:
            pose.play(d.drop);
            move();
            if (!(frames&7)) {
                vx>>=1; vy>>=1;
                if (vy==0 || vy==-1) return_to_walk();
            }
            break;
        case 4: {
            const auto change=pose.play(d.sweep);
            if (change==Sequence::ended) return_to_walk();
            else {
                if (change==Sequence::changed && pose.step==10) sound=0x2a;
                if (pose.step>=10 && !(frames&3)) return bounce;
            }
            break;
        }
        case 5: {
            const auto change=pose.play(d.throwing);
            if (change==Sequence::ended) return_to_walk();
            else if (change==Sequence::changed && pose.frame==0x14) { sound=0x86; return runner; }
            break;
        }
        }
        break;
    case 5: {
        auto sink=[&] {
            if (frames&3) return;
            vy+=14; py+=vy;
            if (((py>>8)&255)>=184) { vy=0; place(px>>8,184); }
        };
        switch (phase) {
        case 0:
            hittable=false; vy=0; restart(); count=64; ++phase; break;
        case 3: sound=0x87; ++phase; break;
        case 1: ++phase; break;
        case 2: vy=0; restart(); ++phase; break;
        case 4:
            sink();
            if (pose.play(d.sink)==Sequence::ended) { count=240; ++phase; }
            break;
        case 5:
            sink();
            for (int i=0;i<3;++i) if (count==d.attr_counts[i]) attribute=d.attributes[i];
            if (count) --count;
            if (((py>>8)&255)>=184) { vy=64; ++phase; }
            for (int i=0;i<8;++i) if ((frames&63)==d.throw_counts[i]) { sound=0x18; piece=i; return debris; }
            break;
        case 6:
            py+=vy;
            if (!(frames&3)) ++fade;
            if ((py>>8)>=272) { pose.frame=0; state=6; return reward; }
            break;
        }
        break;
    }
    }
    return none;
}
}
