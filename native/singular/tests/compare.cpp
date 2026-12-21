#include "hud.hpp"
#include "bridge.hpp"
#include "courtyard.hpp"
#include "footing.hpp"
#include "play.hpp"
#include "reference.h"
#include "import.hpp"
extern "C" {
#include "data/object_data.h"
#include "data/system_lists_data.h"
}
#include "rules.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace singular;
static int comparisons;
#define CHECK(condition) do { ++comparisons; if (!(condition)) throw std::runtime_error(#condition); } while (false)

static void compare_pose(const Animation& a,JumpResult r) {
    CHECK(a.number==unsigned(r.animation));
    CHECK(a.frame==unsigned(r.frame));
    CHECK(a.step==unsigned(r.step));
    CHECK(a.timer==unsigned(r.timer));
}
static void compare_sounds(const Play& run,int item,int frame) {
    unsigned i=0;
    for (auto command:run.sound_commands()) {
        if (command!=reference_sound(i))
            std::cerr<<"item "<<item<<" frame "<<frame<<" expected "<<reference_sound(i)<<" got "<<int(command)<<'\n';
        CHECK(command==reference_sound(i));
        ++i;
    }
    if (reference_sound(i)) std::cerr<<"item "<<item<<" frame "<<frame<<" missing "<<reference_sound(i)<<'\n';
    CHECK(!reference_sound(i));
}
int main() {
    for (int index=0;index<4;++index) for (bool left:{false,true}) {
        BridgePart shot;
        shot.px=128*256+98; shot.py=36*256+209;
        for (int t=0;t<140;++t) {
            auto q=reference_missile(t,index,left);
            shot.projectile(index,left);
            CHECK(reference_sound(0)==(!t && left ? 0x25 : shot.burst ? 0x23 : 0));
            CHECK((shot.px&0xffffff)==q.px && (shot.py&0xffffff)==q.py);
            CHECK(shot.vx==q.vx && shot.vy==q.vy && shot.left==q.left);
            CHECK(shot.hit==q.hit && shot.w==q.w && shot.h==q.h);
            CHECK(shot.pose.frame==q.frame && shot.pose.step==q.step && shot.pose.timer==q.timer);
        }
    }
    for (int slow:{0,1,2}) for (Word seed:{1u,0x19df835au,0x333u}) {
        BridgeBoss b;
        b.head.px=132*256; b.head.py=220*256;
        Word random=seed;
        for (int t=0;t<12000;++t) {
            const int x=(t%200+20)*256+91;
            bool kill=t>8800 && b.head.py>=0 && b.head.py<0x10000;
            auto r=reference_bridge(t,x,kill,seed,slow);
            bool skip=slow && b.gauge && object_data_stage3s.slow_skips[slow-1][16+(t&7)];
            auto action=b.step(x,106*256+137,kill,false,random,skip);
            try {
                if (action==BridgeBoss::spark) {
                    BridgePart p;
                    p.spark(b.head,random);
                    CHECK((p.px&0xffffff)==r.spark.px && (p.py&0xffffff)==r.spark.py);
                    CHECK(p.vx==r.spark.vx && p.vy==r.spark.vy && !r.spark.frame);
                    CHECK(p.behind==r.spark.behind);
                }
                CHECK(action==r.action && random==r.random);
                unsigned at=0;
                if (b.sound) CHECK(reference_sound(at++)==b.sound);
                if (b.head.burst) CHECK(reference_sound(at++)==0x23);
                for (const auto& part:b.parts) if (part.burst) CHECK(reference_sound(at++)==0x23);
                CHECK(reference_sound(at)==0);
                if (action==BridgeBoss::reward) break;
                CHECK(b.head.state==r.state && b.phase==r.phase && b.mode==r.mode);
                CHECK(b.count==r.count && b.mask==r.mask && b.side==r.side);
                CHECK(b.picks==r.picks && b.angle==r.angle && b.thrown==r.thrown && (b.fade*19%64)==r.fade);
                for (unsigned i=0;i<23;++i) {
                    const auto& p=i ? b.parts[i-1] : b.head;
                    const auto& q=r.parts[i];
                    CHECK(q.live==(!i || p.state==1));
                    if (!q.live) continue;
                    CHECK((p.px&0xffffff)==q.px && (p.py&0xffffff)==q.py);
                    CHECK(p.vx==q.vx && p.vy==q.vy);
                    CHECK(p.pose.frame==q.frame && p.pose.timer==q.timer && p.pose.step==q.step);
                    CHECK(p.attr==q.attr && p.behind==q.behind && p.left==q.left);
                    CHECK(p.hit==q.hit && p.w==q.w && p.h==q.h);
                }
            } catch (...) { std::cerr<<"bridge tick "<<t<<" slow "<<slow<<" phase "<<b.phase<<"\n"; throw; }
        }
        CHECK(b.head.state==4);
    }
    for (Word down:{0u,1u}) for (Word arg=0;arg<4;++arg) {
        Event block{},rider{};
        block.x=down ? 140 : 104; block.argument=arg; block.behavior=down ? 0xa8 : 0xa7;
        rider.y=192;
        Lift lift{&block,&rider};
        for (int t=0;t<8192;++t) {
            const int x=int(block.x)+(t/127%45)-22,y=80+(t/7%80),vy=t%37 ? 0 : -1;
            auto r=reference_lift(t,down,arg,x,y,vy);
            PlatformPush push;
            lift.step(0,x,y,vy,push);
            CHECK((lift.base&0xffffff)==r.base && (lift.surface&0xffffff)==r.surface);
            CHECK(lift.state==r.state && lift.pose.frame==r.frame);
            CHECK(lift.pose.step==r.step && lift.pose.timer==r.timer);
            CHECK(push.top==bool(r.push&1) && push.depth==r.depth && push.vertical==r.vy);
            CHECK(push.side==((r.push&2) ? 1 : (r.push&4) ? -1 : 0) && push.wall==r.wall);
        }
    }
    for (Word seed:{0u,65535u,0x91334u}) {
        Word random=seed;
        BossGauge gauge;
        for (int t=0;t<500 && !gauge.done;++t) {
            int health=t<100 ? 92 : t<160 ? 48 : -7;
            gauge.step(health,t,random);
            auto r=reference_gauge(t,health,seed);
            CHECK(r.x==gauge.x && r.y==gauge.py && r.vy==gauge.vy);
            CHECK(r.shown==gauge.shown && r.visible==!gauge.done && random==r.random);
            for (int i=0;i<512;++i) CHECK(r.words[i]==((seed&gauge.keep[i])|gauge.bits[i]));
        }
        CHECK(gauge.done);
    }
    for (unsigned i:{0u,1u}) for (bool left:{false,true})
    for (int hit=0;hit<=5;++hit) for (int player=0;player<256;player+=7) {
        Claw claw;
        CourtyardBoss b;
        int x=player*256+44,y=177*256+19,vx=-91,vy=189;
        for (int t=0;t<25;++t) {
            auto r=reference_grab(t,i,left,hit,player);
            b.px=(t<10 ? 128 : t<19 ? 0 : 124)*256+17;
            b.py=(130-t)*256+21; b.vx=-504;
            b.state=t<12 ? 4 : 3; b.phase=left ? 2 : 3;
            b.left=left;
            claw.touched=t==1 && hit>0 && hit<5;
            CHECK(claw.step(b,i,x,y,vx,vy)*2==r.forced);
            CHECK((x&0xffffff)==r.x && (y&0xffffff)==r.y && vx==r.vx && vy==r.vy);
            CHECK((claw.px&0xffffff)==r.px && (claw.py&0xffffff)==r.py);
            CHECK(claw.dx==r.dx && claw.dy==r.dy && claw.active==r.active && claw.aimed==r.aimed);
        }
    }
    for (unsigned kind:{0x25u,0x28u,0x29u}) for (Word seed=0;seed<256;++seed) {
        CourtShot shot{kind,128*256+17,64*256+97,bool(seed&1)};
        Word random=seed;
        for (int t=0;t<512;++t) {
            auto r=reference_shot(t,kind,seed&1,seed,seed);
            CHECK(shot.step(seed,random)==r.action);
            CHECK(shot.alive==r.gauge && random==r.random);
            if (!shot.alive) break;
            CHECK((shot.px&0xffffff)==r.px && (shot.py&0xffffff)==r.py);
            CHECK(shot.vx==r.vx && shot.vy==r.vy && shot.state==r.state);
            CHECK(shot.pose.frame==r.frame && shot.pose.timer==r.timer && shot.pose.step==r.step);
            CHECK(shot.dangerous()==r.hit && shot.left==r.face);
        }
    }
    for (Word seed:{0u,1u,0x92847u,0x71bedefau}) {
        CourtyardBoss boss;
        Word random=seed;
        unsigned attacks=0;
        for (int t=0;t<11000;++t) {
            const int player=(seed&1) ? 127 : (t/200%2 ? 32 : 224);
            const bool locked=t>700,kill=t==9400;
            auto r=reference_boss(t,player,locked,kill,seed);
            auto action=boss.step(player,locked,kill,random);
            CHECK(r.action==action);
            CHECK(reference_sound(0)==boss.sound && !reference_sound(1));
            if (action==CourtyardBoss::reward) break;
            if (action!=CourtyardBoss::none) attacks|=1u<<action;
            CHECK((boss.px&0xffffff)==r.px && (boss.py&0xffffff)==r.py);
            CHECK(boss.vx==r.vx && boss.vy==r.vy);
            CHECK(boss.state==r.state && boss.phase==r.phase && boss.frames==r.frames);
            CHECK(boss.pose.frame==r.frame && boss.pose.timer==r.timer && boss.pose.step==r.step);
            CHECK(boss.left==r.face && boss.hittable==r.hit && boss.touch==r.touch);
            CHECK(boss.gauge==r.gauge && boss.attribute==r.attr && boss.attacks==r.attacks);
            CHECK(boss.count==r.count && random==r.random && (boss.fade*19%64)==r.fade);
        }
        CHECK(boss.state==6 && attacks==14);
    }
    Buttons buttons;
    for (unsigned sequence=0;sequence<256;++sequence)
        for (unsigned i=0;i<4;++i) {
            unsigned bits=(sequence>>(i*2))&3;
            const auto pressed=reference_pad(bits);
            CHECK(buttons.read(bits)==pressed);
        }
    for (int f:{-1,1}) for (int d:{-1,0,1}) for (int attack:{0,1})
        for (int held:{0,1,32,33,128,129}) {
            Air air;
            air.start(d,f);
            auto r=reference_jump(f<0,d<0 ? 128 : d>0 ? 32 : 0,178);
            CHECK(r.vx==air.vx && r.vy==air.vy && r.y==175);
            CHECK(r.kind==int(air.kind) && r.left==(air.facing<0));
            compare_pose(air.pose,r);
            for (int i=0;i<80;++i) {
                const auto pad=i<4 ? held : (held^0xa0)&(held&32 ? 129 : 33);
                air.control(pad&128 ? -1 : pad&32 ? 1 : 0,pad&1,attack);
                r=reference_control(pad,attack);
                CHECK(r.vx==air.vx && r.left==(air.facing<0));
                air.gravity();
                air.pose.tick();
                r=reference_player_tick();
                CHECK(r.vy==air.vy);
                compare_pose(air.pose,r);
            }
        }
    for (unsigned id:{0,1,2,3,4,5,8,9,10,11,16}) {
        Animation a;
        reference_animation(id);
        a.start(id);
        for(int i=0;i<256;++i) {
            a.tick();
            compare_pose(a,reference_player_tick());
        }
    }
    for (unsigned kind:{0x20u,0x2du,0x3fu}) for (unsigned arg:{0u,1u,2u,11u,13u,19u}) {
        if (kind==0x3f && arg>=3) continue;
        for (unsigned seed=0;seed<16;++seed) {
            Word random=seed;
            Entity e{Role::decoration,1,kind,arg,1,0,124*256};
            for (int i=0;i<160;++i) {
                auto r=reference_picture(i,kind,arg,seed);
                ++e.age;
                e.animate_picture(random);
                CHECK(r.frame==e.debris.frame && r.timer==e.debris.timer && r.step==e.debris.step);
                CHECK(r.y==unsigned(e.py) && r.seed==random);
                CHECK(r.set==(kind==0x2d ? 3u : 6u));
                CHECK((r.flip==128)==(kind==0x2d));
            }
        }
    }
    Word seed=0;
    World room(64,32);
    for (unsigned y=0;y<32;++y) for (unsigned x=0;x<64;++x)
        if (y>=25 || (x==10 && y>=22)) room.terrain[y*64+x].attribute=3;
    static const World* grid=&room;
    auto terrain=[](int x,int y)->unsigned char {
        if (unsigned(x)>=512 || unsigned(y)>=256) return 0;
        return grid->terrain[grid->index(x,y)].attribute;
    };
    for (int take:{281,320,512}) {
        Reward prize;
        Word random=0;
        for (int t=0;t<take+16;++t) {
            auto r=reference_prize(t,t==take,terrain);
            prize.taken=t==take;
            prize.step(room,0,0,t,random);
            CHECK(reference_sound(0)==(t ? prize.sound : 0x5c));
            CHECK(prize.done==r.done && random==r.random && prize.script==r.script);
            if (prize.done) break;
            const auto& o=r.obj[0];
            CHECK(prize.body.px==o.x && prize.body.py==o.y && prize.body.vy==o.vy);
            CHECK(prize.pose.frame==o.frame && prize.pose.step==o.step && prize.pose.timer==o.timer);
            CHECK(prize.state==o.state && prize.timer==r.timer && prize.count==r.count);
            if (prize.visible) for (int i=0;i<8;++i) {
                const auto& p=prize.pieces[i];
                const auto& a=r.obj[i+1];
                CHECK(p.px==a.x && p.py==a.y && p.vx==a.vx && p.vy==a.vy);
                CHECK(p.state==a.state && p.pose.frame==a.frame && p.pose.timer==a.timer && p.pose.step==a.step);
            }
        }
        CHECK(prize.done);
    }
    for (int left:{0,1}) for (int x=60;x<100;++x) for (int dir:{16,64}) {
        Animation a; a.start(1);
        Stair stair;
        auto r=reference_climb(x,200,left,dir,terrain);
        CHECK(stair.start(room,x,200,left ? -1 : 1,dir,a)==bool(r.state));
    }
    room.events.push_back({1,Type::start,152,200,1,1,0,0});
    for (int shape:{0,1,2,3}) {
        World floor=room;
        for (int y=0;y<25;++y) floor.terrain[y*64+10].attribute=0;
        if (shape==1) for (int y=14;y<25;++y) for (int x:{13,24})
            floor.terrain[y*64+x].attribute=3;
        if (shape==2) for (int y=25;y<30;++y) for (int x=0;x<64;++x)
            if (x<17 || x>20) floor.terrain[y*64+x].attribute=0;
        if (shape==3) for (int x=12;x<26;++x) floor.terrain[20*64+x].attribute=1;
        grid=&floor;
        for (Word seed=1;seed<=(shape ? 128 : 1024);++seed) {
            reference_ground_start(terrain);
            reference_follow(24,256);
            Play play(floor);
            Word random=seed;
            unsigned held=0;
            for (int t=0;t<512;++t) {
                if (t%(1+seed%13)==0) {
                    random=random*1664525+1013904223;
                    const unsigned dirs[]={0,32,128,0,64,96,192,16};
                    held=dirs[(random>>20)&7] | ((random>>26)&3);
                }
                auto r=reference_ground(held);
                play.step({(held&32) ? 1 : (held&128) ? -1 : 0,(held&64) ? 1 : (held&16) ? -1 : 0,
                           bool(held&1),bool(held&2)});
                bool match=r.frame==play.pose() && r.x==play.x() && r.feet==play.feet() &&
                    r.left==play.facing_left() && r.whip==int(play.current_whip().frame) &&
                    bool(r.hitbox)==bool(play.current_whip().box);
                if (!match) std::cerr<<"sequence "<<seed<<" tick "<<t<<" input "<<held
                    <<" ref "<<r.state<<"."<<r.phase<<" "<<r.x<<" "<<r.feet<<" "<<r.frame<<" "<<r.left<<" "<<r.whip
                    <<" actual "<<play.x()<<" "<<play.feet()<<" "<<play.pose()<<" "<<play.facing_left()<<" "<<play.current_whip().frame<<"\n";
                CHECK(match);
                const auto k=play.kinematics();
                if (r.px!=k.x || r.py!=k.y || r.vx!=k.vx || r.vy!=k.vy)
                    std::cerr<<seed<<" "<<t<<" "<<held<<" "<<r.state<<"."<<r.phase<<" original "<<r.px<<" "<<r.py<<" "<<r.vx<<" "<<r.vy<<" actual "<<k.x<<" "<<k.y<<" "<<k.vx<<" "<<k.vy<<"\n";
                CHECK(r.px==k.x && r.py==k.y && r.vx==k.vx && r.vy==k.vy);
                if (r.x<56 || r.x>228) break;
            }
        }
        grid=&room;
    }
    for (int direction:{-1,1}) for (int attack_at:{-1,2,15,36,52}) {
        reference_ground_start(terrain);
        Play play(room);
        for (int i=0;i<85;++i) {
            int dx=i<8 ? direction : (i>=18 && i<23) ? -direction : 0;
            int dy=i>=9 && i<35 ? 1 : i>=49 && i<57 ? -1 : 0;
            bool hit=attack_at>=0 && i>=attack_at && i<attack_at+5;
            unsigned held=(dx<0 ? 128 : dx>0 ? 32 : 0)|(dy<0 ? 16 : dy>0 ? 64 : 0)|(hit ? 2 : 0);
            auto r=reference_ground(held);
            play.step({dx,dy,false,hit});
            if (r.frame!=play.pose() || r.x!=play.x() || r.left!=play.facing_left())
                std::cerr<<"ground "<<i<<" attack "<<attack_at<<" original "<<r.x<<" "<<r.frame<<" "<<r.left<<" actual "<<play.x()<<" "<<play.pose()<<" "<<play.facing_left()<<"\n";
            CHECK(r.whip==int(play.current_whip().frame));
            CHECK(bool(r.hitbox)==bool(play.current_whip().box));
            CHECK(r.frame==play.pose() && r.x==play.x() && r.left==play.facing_left());
        }
    }
    for (int dir:{-1,0,1}) for (int hit:{-1,9,26,37})
    for (int second:{-1,7,14,21}) {
        reference_ground_start(terrain);
        Play play(room);
        for (int i=0;i<75;++i) {
            bool jump=(i>=2 && i<=4) || (second>=0 && i>=second && i<second+3);
            bool attack=i==hit;
            int dx=i>=4 && i<31 ? dir : 0;
            auto r=reference_ground((dx<0 ? 128 : dx>0 ? 32 : 0)|(attack ? 2 : 0)|jump);
            play.step({dx,0,jump,attack});
            if (r.frame!=play.pose() || r.x!=play.x() || r.feet!=play.feet() ||
                r.left!=play.facing_left() || r.whip!=int(play.current_whip().frame)) {
                std::cerr<<"jump tick "<<i<<" dir "<<dir<<" attack "<<hit<<" second "<<second
                         <<" expected "<<r.x<<","<<r.feet<<" pose "<<r.frame<<" whip "<<r.whip
                         <<" actual "<<play.x()<<","<<play.feet()<<" pose "<<play.pose()
                         <<" whip "<<play.current_whip().frame<<"\n";
                throw std::runtime_error("air sequence mismatch");
            }
            ++comparisons;
        }
    }
    for (int state:{0,2,3,4,5,6,7,8}) for (int left:{0,1})
    for (int press:{0,11,12,13,16,20}) for (int hit:{0,12,14,17}) {
        Whip whip; Spark spark;
        Animation attack;
        for (int i=0;i<32;++i) {
            unsigned pressed=press==i ? (left ? 128 : 32) : 0;
            whip.pending=hit && i==hit;
            auto r=reference_whip(i,state,left,pressed,whip.pending);
            whip.tick(state,i,left ? -1 : 1,pressed,attack);
            spark.tick(hit && i==hit && whip.active,161,145,126,110);
            CHECK(r.spark==spark.frame);
            if (r.spark) CHECK(int(r.sx)==spark.x && int(r.sy)==spark.y);
            CHECK(r.active==whip.active);
            if(r.frame!=whip.frame || r.attr!=whip.attribute) std::cerr<<i<<" state "<<state<<" expected "<<r.frame<<" "<<r.attr<<" actual "<<whip.frame<<" "<<whip.attribute<<"\n";
            CHECK(r.frame==whip.frame && r.attr==whip.attribute);
            CHECK(r.box==bool(whip.box));
            CHECK(r.step==whip.step && r.timer==whip.timer);
            CHECK(r.player_timer==attack.timer);
            if (!whip.active) break;
            CHECK(r.struck==whip.struck);
        }
        CHECK(!whip.active);
    }
    std::ifstream file("stage1.world",std::ios::binary);
    static World castle=World::read(file);
    {
        auto street=castle;
        auto& events=street.events; events.erase(std::remove_if(events.begin(),events.end(),[](const Event& e){
            return e.type!=Type::start && !(e.type==Type::object && e.behavior==0x34);
        }),events.end());
        CHECK(street.events.size()==2);
        Play play(street);
        reference_water(0,0);
        int max_camera=0;
        for (unsigned tick=1;tick<=1500;++tick) {
            play.step({tick<=750 ? 1 : -1,0,tick<=750 && play.x()>=98 && play.x()<103});
            int camera=std::min(768,play.camera(256,224,false).x);
            max_camera=std::max(max_camera,camera);
            auto original=reference_water(tick,camera);
            street.animate(tick,play.wave());
            for (unsigned i=0;i<15;++i) for (unsigned y=0;y<8;++y) {
                auto row=street.graphics.at(0).rows[(0x180+i)*8+y];
                unsigned planes=0;
                for (int x=0;x<8;++x) {
                    auto pixel=(row>>(4*x))&3;
                    planes|=(pixel&1)<<(7-x);
                    planes|=(pixel>>1)<<(15-x);
                }
                CHECK((planes & (i<10 ? 65535 : 255))==original.rows[i][y]);
            }
        }
        CHECK(max_camera==768);
    }
    std::ifstream poses("player.atlas",std::ios::binary);
    Atlas atlas(poses);
    for (int x:{8,32,128,240,248}) for (bool left:{false,true}) for (int phase:{0,1}) {
        Death death;
        death.start(x*256+35,178*256+128,left);
        reference_death_start(death.px,death.py,left);
        for (int t=1;t<360 && !death.done;++t) {
            bool done=reference_death_step(t+phase);
            death.step(t+phase,0);
            CHECK(done==death.done);
            auto body=reference_death_slot(0);
            CHECK(body.frame==death.body.frame);
            CHECK(body.x==(death.px&0xffffff) && body.y==(death.py&0xffffff));
            CHECK(body.vx==death.vx && body.vy==death.vy);
            for (int slot=1;slot<16;++slot) {
                const auto& p=death.parts[slot];
                auto r=reference_death_slot(slot);
                CHECK(r.frame==p.frame && r.armed==p.state);
                CHECK((p.px&0xffffff)==r.x && (p.py&0xffffff)==r.y);
                CHECK(p.vx==r.vx && p.vy==r.vy);
            }
        }
        CHECK(death.done && death.body_fade==64 && death.piece_fade==64);
    }
    {
        Hud hud(atlas,castle);
        auto words=reference_hud_start();
        auto compare_panel=[&](const Frame& panel,bool seed,int frame) {
            // Read the four original parts in sprite order, reconstructing plane zero.
            for (auto part:std::vector<std::array<int,5>>{{0,0,0x194,32,32},{0,32,0x198,16,64},
                                                          {32,0,0x180,32,16},{64,0,frame==2 ? 0x180 : 0x190,32,16}}) {
                auto [x,y,cell,w,h]=part;
                for (int row=0;row<h;++row) for (int col=0;col<w;col+=16) {
                    unsigned value=0;
                    for (int i=0;i<16;++i)
                        value=value*2+(panel.pixels.at((y+row)*panel.width+x+(frame==2 && x==64 ? 31-col-i : col+i))&1);
                    auto& original=words[(cell-0x180+row/16*2+col/16)*64+row%16];
                    if (seed) original=value;
                    else CHECK(value==original);
                }
            }
        };
        compare_panel(atlas.at(stock_base),true,1);
        const auto& lists=system_lists[0][1];
        Stats stats;
        for (int t=0;t<600;++t) {
            if (t==100) stats.health=1;
            if (t==210) stats.health=92;
            if (t%13==0) stats.score=(stats.score+12347)%1000000;
            stats.hearts=t%100;
            stats.item=t%9;
            if (t==270) ++stats.stock;
            stats.score_add=t*9;
            hud.step(atlas,stats,t);
            int icon=reference_hud(stats.health,stats.score,stats.hearts,stats.item,t,stats.stock,stats.score_add);
            if (int list=reference_hud_list()) {
                const auto& upload=*lists.vram[0][list].list->busy;
                for (unsigned j=0;j<upload.count;++j) {
                    const auto& part=upload.pieces[j];
                    std::copy_n(part.words,part.count,words+(part.tile.tile-0x600)*16+part.tile.word);
                }
            }
            std::vector<Actor> actors;
            hud.append(actors,atlas,stats,{345,212,400,224});
            CHECK(actors.size()==(icon ? 2 : 1));
            if (icon) CHECK(&actors.back().frame==&atlas.at(item_base+icon));
            compare_panel(actors.front().frame,false,reference_hud_frame());
        }
    }
    for (int item:{0,1,2,3,4,6,7,8}) for (bool left:{false,true}) {
        Stats initial; initial.item=item; initial.hearts=99;
        World flat=room; flat.events.front().x=128;
        grid=&flat;
        Play play(flat,initial);
        reference_ground_start(terrain);
        reference_equip(item,99);
        for (int t=0;t<520;++t) {
            int held=t==1 ? 4 : t==0 && left ? 128 : 0;
            auto ref=reference_ground(held);
            play.step({held==128 ? -1 : 0,0,false,false,held==4});
            CHECK(play.stats().hearts==reference_hearts());
            CHECK(play.pose()==ref.frame && play.feet()==ref.feet);
            auto actors=play.actors(atlas);
            int visible=0;
            const int helper=reference_companion(t+1);
            for (int slot=item==6 ? 4 : 5;slot<16;++slot) reference_projectile_step(slot);
            compare_sounds(play,item,t);
            for (int slot=item==6 ? 4 : 5;slot<16;++slot) if (reference_visible(slot,t+1)) {
                auto shot=reference_projectile_slot(slot);
                const auto& actor=actors.at(visible++);
                Word frame;
                switch (item) {
                    case 0: frame=blade_base+shot.frame-(shot.frame<0x6e ? 0x5b : 0x6c); break;
                    case 3: frame=cross_base+shot.frame-0x87+reference_dissolve(); break;
                    case 4: frame=rain_base+(shot.frame==0x75); break;
                    case 6: frame=shot.frame<0x4a ? item_base+shot.frame : clock_base+shot.frame-0x4a; break;
                    case 7: frame=shield_frame; break;
                    case 8: frame=shot.frame==0x12 ? item_base+0x12 : chain_tail; break;
                    default: frame=arc_base+shot.frame-0x20; break;
                }
                CHECK(&actor.frame==&atlas.at(frame));
                CHECK(actor.x==std::int16_t(shot.x>>8) && actor.y==std::int16_t(shot.y>>8));
            }
            if (helper) CHECK(&actors.at(visible++).frame==&atlas.at(item_base+helper));
            CHECK(actors.size()==visible+1);
        }
    }
    for (int hearts:{9,10,99}) for (int cancel:{-1,10,55}) for (int turn:{-1,9,43}) {
        Stats initial; initial.item=5; initial.hearts=hearts;
        World flat=room; flat.events.front().x=128;
        grid=&flat;
        Play play(flat,initial);
        reference_ground_start(terrain);
        reference_equip(5,hearts);
        for (int t=0;t<144;++t) {
            Input pad{t==turn ? -1 : 0,0,cancel>=0 && t>=cancel && t<cancel+5,false,t==0};
            auto ref=reference_ground((pad.horizontal ? 128 : 0)|(pad.jump ? 1 : 0)|(pad.crash ? 4 : 0));
            play.step(pad);
            CHECK(play.stats().hearts==reference_hearts());
            CHECK(play.pose()==ref.frame && play.facing_left()==ref.left && play.feet()==ref.feet);
            auto actors=play.actors(atlas);
            int visible=0;
            for (int slot=5;slot<16;++slot) {
                reference_projectile_step(slot);
                const auto shot=reference_projectile_slot(slot);
                if (!shot.alive || !shot.frame) continue;
                const auto& actor=actors.at(visible++);
                CHECK(&actor.frame==&atlas.at(volley_base+shot.frame-0x39));
                CHECK(actor.x==std::int16_t(shot.x>>8) && actor.y==std::int16_t(shot.y>>8));
            }
            compare_sounds(play,5,t);
            CHECK(actors.size()==visible+1);
        }
    }
    for (int item:{2,3,4,5,6,7,8}) for (int hearts:{0,1,20,21,51,52,99}) for (bool left:{false,true})
    for (int jump:{-1,5,20,32}) for (int shape=0;shape<(item==4 ? 5 : 1);++shape) {
        Stats initial; initial.item=item; initial.hearts=hearts; initial.first_use=true;
        World flat=room; flat.events.front().x=128;
        if (shape) for (int y=0;y<32;++y) for (int x=0;x<64;++x) {
            if (x>=14 && x<=18) continue;
            auto& attr=flat.terrain[y*64+x].attribute;
            if (shape==1 && y==25) attr=0x21;
            if (shape==2 && (x==7 || x==25) && y>=20) attr=3;
            if (shape==3 && (x<8 || x>23) && y==25) attr=0;
            if (shape==4 && y==25) attr=0x11;
        }
        grid=&flat;
        Play play(flat,initial);
        reference_ground_start(terrain);
        reference_equip(item,hearts);
        for (int t=0;t<(item==6 ? 520 : 240);++t) {
            bool fire=t==jump+1 || t==jump+27 || t==jump+53;
            bool rising=jump>=0 && t<jump;
            unsigned held=(rising ? 1 : 0) | (fire ? 18 : 0) | (t==0 && left ? 128 : 0);
            auto ref=reference_ground(held);
            play.step({t==0 && left ? -1 : 0,fire ? -1 : 0,rising,fire});
            CHECK(play.stats().hearts==reference_hearts());
            CHECK(play.pose()==ref.frame && play.current_whip().frame==ref.whip);
            const auto actors=play.actors(atlas);
            int visible=0;
            int companion=reference_companion(t+1);
            for (int slot=item==6 ? 4 : 5;slot<16;++slot) reference_projectile_step(slot);
            compare_sounds(play,item,t);
            for (int slot=item==6 ? 4 : 5;slot<16;++slot) {
                auto k=reference_projectile_slot(slot);
                if (!k.alive || !k.frame) continue;
                if (item==6) {
                    const auto& face=actors.at(visible++);
                    auto index=k.frame<0x4a ? item_base+k.frame : clock_base+k.frame-0x4a;
                    CHECK(&face.frame==&atlas.at(index));
                    CHECK(face.x==std::int16_t(k.x>>8) && face.y==std::int16_t(k.y>>8));
                    continue;
                }
                if (item==8) {
                    if (slot!=5 && !((slot^(t+1))&1)) continue;
                    const auto& part=actors.at(visible++);
                    CHECK(k.frame==(slot==5 ? 0x12 : 0x2c));
                    CHECK(&part.frame==&atlas.at(slot==5 ? item_base+0x12 : chain_tail));
                    CHECK(part.x==std::int16_t(k.x>>8) && part.y==std::int16_t(k.y>>8));
                    continue;
                }
                if (item==7) {
                    CHECK(k.frame>=0x52 && k.frame<=0x54);
                    const auto& held=actors.at(visible++);
                    CHECK(&held.frame==&atlas.at(held_base+k.frame-0x52));
                    CHECK(held.x==k.x/256 && held.y==k.y/256);
                    continue;
                }
                CHECK(item==2 ? k.frame>=0x20 && k.frame<0x28 :
                      item==3 ? k.frame>=0x28 && k.frame<=0x38 :
                      item==4 ? k.frame>=0x55 && k.frame<=0x60 : k.frame>=0x39 && k.frame<=0x49);
                const auto& actor=actors.at(visible++);
                CHECK(&actor.frame==&atlas.at(item==4 ? flask_base+k.frame-0x55 : item==5 ? volley_base+k.frame-0x39 : arc_base+k.frame-0x20));
                CHECK(actor.frame.width && actor.palette==&atlas.projectile_palettes[item-2]);
                CHECK(actor.x==std::int16_t(k.x>>8) && actor.y==std::int16_t(k.y>>8));
            }
            if (companion) {
                CHECK(&actors.at(visible++).frame==&atlas.at(item_base+companion));
            }
            CHECK(play.slowed()==bool(reference_slow()));
            CHECK(actors.size()==visible+1+(ref.whip!=0));
        }
    }
    grid=&room;
    for (unsigned script:player_scripts) {
        const auto& list=*system_lists[0][1].effect[0][script];
        unsigned timer=0,cursor=0,round=0;
        const PackedPalette* current=nullptr;
        for (unsigned t=0;t<1024;++t) {
            if (timer) --timer;
            else if (list.forever || round<=list.rounds) {
                current=&list.palettes[cursor++];
                timer=list.hold;
                if (cursor==list.count) { cursor=0; ++round; }
            }
            const auto* colours=atlas.player_palette(script,t);
            for (unsigned i=0;i<16;++i) CHECK((*colours)[i]==source_rgb(current->colours[i]));
        }
    }
    for (bool left:{false,true}) for (int bounce=7;bounce<130;++bounce) {
        Projectile cross,trails[2];
        for (int t=0;t<260;++t) {
            cross.deflected=t==bounce;
            auto r=reference_returning(t,left,cross.deflected);
            bool alive=cross.returning(128,156,0,left ? -1 : 1,t,false,0,0,trails);
            CHECK(reference_sound(0)==cross.sound);
            CHECK(alive==bool(r.alive));
            if (!alive) break;
            CHECK((cross.px&0xffffff)==r.x && (cross.py&0xffffff)==r.y);
            CHECK(cross.vx==r.vx && cross.vy==r.vy);
            CHECK(cross.animation==r.animation && cross.frame==r.frame && cross.step==r.step);
            CHECK(cross.timer==r.timer && cross.armed==bool(r.armed));
        }
    }
    for (bool left:{false,true}) for (int hit:{-1,3,4,5,12})
    for (int bounce=-1;bounce<=36;++bounce) {
        Projectile arc;
        bool alive=true;
        for (int t=0;t<128 && alive;++t) {
            bool deflected=t>=5 && t==bounce;
            auto r=reference_arc(t,left,t==hit,deflected);
            alive=arc.tick(128,156,left ? -1 : 1,t,t==hit,deflected,0,0);
            CHECK(alive==bool(r.alive));
            if (!alive) break;
            CHECK((arc.px&0xffffff)==r.x && (arc.py&0xffffff)==r.y && arc.vx==r.vx && arc.vy==r.vy);
            CHECK(arc.animation==r.animation && arc.frame==r.frame && arc.step==r.step);
            CHECK(arc.timer==r.timer && arc.armed==bool(r.armed));
        }
        CHECK(!alive);
    }
    for (int x:{24,128,232}) for (int y:{20,144,208}) {
        Stopwatch watch;
        reference_ground_start(terrain);
        reference_equip(6,99);
        reference_target(x,y);
        for (int t=0;t<540;++t) {
            reference_ground(t ? 0 : 4);
            watch.update(t ? 0 : 16,{x,y});
            for (int slot=4;slot<16;++slot) reference_projectile_step(slot);
            CHECK(watch.active==(reference_slow()==2));
            if (!watch.active) break;
            for (int i=0;i<12;++i) {
                auto p=reference_projectile_slot(i+4);
                const auto& q=watch.pieces[i];
                CHECK(p.frame==q.frame && p.armed==q.armed);
                CHECK(p.x==(q.px&0xffffff) && p.y==(q.py&0xffffff));
            }
        }
        CHECK(!watch.active);
    }
    for (int slow:{0,1,2}) for (unsigned kind=1;kind<=object_data_stage2.record_count;++kind)
    for (int tick=0;tick<8;++tick) {
        Stopwatch watch;
        watch.active=slow; watch.crash=slow==2;
        CHECK(watch.skips(kind,tick)==reference_skip(kind,tick,slow));
    }
    for (int item=0;item<=8;++item) for (int hearts=0;hearts<=99;++hearts)
    for (bool first:{false,true}) for (int slot=0;slot<16;++slot) for (int pressed:{0,4}) {
        Stats stats;
        stats.item=item; stats.hearts=hearts; stats.first_use=first;
        unsigned occupied=1u<<slot;
        auto expected=reference_crash(item,hearts,first,occupied,pressed);
        auto result=stats.crash(pressed,occupied);
        CHECK(result.kind==expected.kind && result.list==expected.list && result.script==expected.script);
        CHECK(stats.hearts==expected.hearts && stats.first_use==expected.first);
    }
    for (int item=0;item<=8;++item) for (int hearts=0;hearts<=99;++hearts)
    for (bool first:{false,true}) for (unsigned mask=0;mask<16;++mask)
    for (int pressed:{0,2,16,18}) for (bool climbing:{false,true}) {
        const unsigned occupied=(mask&1)<<5 | (mask&2)<<7 | (mask&4)<<9 | (mask&8)<<12;
        Stats stats;
        stats.item=item; stats.hearts=hearts; stats.first_use=first;
        const int held=pressed==2 ? 2 : 18;
        auto expected=reference_use(item,hearts,first,occupied,pressed,held,climbing);
        auto result=stats.use_item(pressed,held,climbing,occupied);
        CHECK(result.kind==expected.kind && result.slot==expected.slot);
        CHECK(result.list==expected.list && result.script==expected.script);
        CHECK(stats.hearts==expected.hearts && stats.first_use==expected.first);
    }
    for (int stock=0;stock<=99;++stock) {
        Stats stats; stats.stock=stock;
        Entity life{Role::drop,1,0x93,0,2,0,0};
        life.pickup.taken=true;
        CHECK(life.pickup.tick(life,castle,0,stats,0,0,false));
        CHECK((stats.stock | life.kind<<8 | life.pickup.timer<<16 | stats.extra_life<<24)==reference_life(stock));
    }
    for (int phase=0;phase<4;++phase) {
        Stats stats;
        Entity potion{Role::drop,1,0x8a,0,2,0,0};
        potion.pickup.taken=true;
        CHECK(!potion.pickup.tick(potion,castle,0,stats,0,0,false));
        int recovery=0;
        for (int t=0;t<520;++t) {
            auto r=reference_potion(t,phase,terrain);
            auto script=stats.potion_tick(t+phase,recovery);
            if (recovery) --recovery;
            CHECK(r.timer==stats.potion && r.recovery==recovery);
            CHECK(r.hit==(stats.potion ? 2 : 1) && r.script==script && !r.item);
        }
    }
    for (int health=1;health<=0x5c;++health) {
        Stats stats; stats.health=health;
        Entity food{Role::drop,1,0x8b,0,2,0,0};
        food.pickup.taken=true;
        bool alive=food.pickup.tick(food,castle,0,stats,0,0,false);
        CHECK((stats.health | (alive ? int(food.kind)<<8 : 0))==reference_meat(health));
        if (alive) CHECK(food.pickup.timer==3 && stats.score_add==0);
    }
    DropRoll roll;
    Word roll_seed=0;
    for (int x=-1;x<=256;++x) for (int player:{0,127,255,256}) {
        for (auto& byte:roll.slots) byte=advance_random(roll_seed);
        CHECK(roll.index(x,player,11,3)==reference_roll(roll.slots.data(),x,player,11,3));
    }
    for (int distance:{48,111,112,140}) for (unsigned seed:{0u,0x12345678u,3456u}) {
        Word random=seed;
        Entity e{Role::serpent,0,0x24,0,3,192*256,128*256};
        Serpent enemy;
        for (int tick=0;tick<=1864;++tick) {
            if (tick==1800) enemy.dead=true;
            auto original=reference_serpent(tick,distance,tick==1800,seed);
            auto action=enemy.tick(e,distance,random,tick);
            CHECK((action==Serpent::clear)==!original.state);
            if (action==Serpent::clear) break;
            CHECK(e.px==original.x && e.py==original.y && random==original.random);
            CHECK(int(enemy.state)==original.state && int(enemy.phase)==original.phase);
            CHECK(int(enemy.head.frame)==original.frame && int(enemy.head.step)==original.step && int(enemy.head.timer)==original.timer);
            if (!enemy.dead) CHECK(int(enemy.base.frame)==original.base);
            CHECK(enemy.dx==original.dx && enemy.dy==original.dy && enemy.w==original.w && enemy.h==original.h);
            CHECK(original.shots==(action==Serpent::launch ? 3 : 0));
            CHECK(original.drops==(action==Serpent::splash));
        }
    }
    for (int kind:{0x22,0x24,0x32,0x4e}) for (int attack:{2,5,6,7,8,9,10,13}) for (int period:{1,5,23,32}) {
        EnemyHit hit;
        hit.health=object_data_stage2.records[kind-1].health;
        bool dead=false;
        for (int t=0;t<1024;++t) {
            auto r=reference_enemy_hit(t,t%period==0 ? attack : 0,kind);
            if (hit.apply(kind)) dead=true;
            CHECK(hit.sound==reference_sound(0));
            if (hit.pause) --hit.pause;
            hit.finish(t%period==0 && !dead ? attack : 0);
            CHECK(hit.health==r.hp && dead==bool(r.dead));
            CHECK(bool(hit.flash)==bool(r.flash));
            CHECK(int(hit.pause)==r.pause && int(hit.immunity)==r.immunity);
            CHECK(r.score==(dead ? object_data_stage2.kind_scores[kind-0x20] : 0));
        }
        CHECK(dead);
    }
    for (int mode=0;mode<5;++mode) {
        Entity e{Role::raft,0,0x2b,0,2,1408*256,346*256};
        PlatformPush push;
        RaftMotion raft;
        for (int t=0;t<1024;++t) {
            int x=mode==0 ? 8 : mode==1 ? 92+t%73 : 128;
            int y=mode==1 ? 100+t/73*3 : t%36<24 ? 106 : 72;
            int vx=mode==2 ? 256 : 0, vy=mode==1 && t%5==0 ? -1 : 0;
            bool column=mode==1 && t%7==0,scrolling=mode==3,available=mode!=4;
            auto r=reference_raft(t,x,y,vx,vy,column,scrolling,available);
            auto action=raft.step(e,push,x+1280,y+224,vx,vy,column,scrolling,available);
            CHECK((action==RaftMotion::breakup)==bool(r.broken));
            if (r.broken) break;
            CHECK(e.px==r.x+1280*256 && e.py==r.y+224*256 && e.vx==r.vx);
            CHECK(int(e.debris.frame)==r.frame && int(e.debris.step)==r.step && int(e.debris.timer)==r.timer);
            CHECK(push.top==bool(r.push&1) && push.depth==r.depth && push.speed==r.speed);
            CHECK(push.side==((r.push&2) ? 1 : (r.push&4) ? -1 : 0) && push.wall==r.wall);
            CHECK((action==RaftMotion::shed)==bool(r.shed));
        }
        if (mode==2 || mode==3) CHECK(raft.pieces==4);
    }
    for (int i=0;i<=6;++i) {
        Entity part{Role::flotsam,0,i==6 ? 0x4cu : 0x4du,0,2,1408*256,346*256};
        part.start_plank(i,346);
        for (int t=0;t<100;++t) {
            auto r=reference_plank(t,i);
            CHECK((!t || part.step_plank())==bool(r.alive));
            if (!r.alive) break;
            CHECK(part.px==r.x+1280*256 && part.py==r.y+224*256);
            CHECK(part.vx==r.vx && part.vy==r.vy && int(part.debris.frame)==r.frame);
        }
    }
    for (int left:{0,1}) for (unsigned i=0;i<5;++i) for (Word seed:{0u,0x45u,0xfac21632u}) {
        Entity shot{Role::chain_shot,1,i==4 ? 0x3au : 0x3bu,i,2,128*256,190*256};
        shot.walker.left=left;
        Word random=seed;
        for (int t=0;t<256;++t) {
            auto a=reference_chain_shot(t,i,left,seed,terrain);
            bool live=shot.step_chain_shot(room,random);
            // The original retires shots at the edge of its 256-pixel view.
            if (!a.state && shot.x()>=256) break;
            CHECK(live==bool(a.state));
            if (!live) break;
            CHECK(shot.px==a.x && shot.py==a.y && shot.vx==a.vx && shot.vy==a.vy);
            CHECK(int(shot.debris.frame)==a.frame && int(shot.debris.timer)==a.timer && int(shot.debris.step)==a.step);
        }
    }
    for (Word arg:{0u,1u}) for (Word seed:{0u,0x3496u,0xf3ba02u}) for (int direction:{-1,0,1}) {
        Event source{1,Type::object,1040,128,1,1,0xae,arg,2};
        MoteSource emitter{&source};
        Word random=seed;
        int left=1200;
        for (int t=0;t<4000;++t) {
            const int speed=direction*((t/80)%2 ? -1 : 1);
            left+=speed;
            bool available=t%5!=0;
            auto r=reference_mote(t,arg,speed,seed,available);
            if (emitter.particles.empty()) emitter.emit(random,left,available);
            else if (!emitter.particles.front().step(left,0,speed,!arg)) emitter.particles.clear();
            CHECK(random==r.random && !emitter.particles.empty()==bool(r.alive));
            if (!r.alive) continue;
            const auto& m=emitter.particles.front();
            CHECK(((m.px-left*256)&0xffffff)==r.x && (m.py&0xffffff)==r.y);
            CHECK(m.vx==r.vx && m.vy==r.vy && m.fading==bool(r.fading));
            CHECK(int(m.pose.frame)==r.frame && int(m.pose.timer)==r.timer && int(m.pose.step)==r.step);
        }
    }
    for (Word arg:{0u,1u}) {
        Event source{1,Type::object,1040,128,1,1,0xae,arg,2};
        source.slot=arg ? 0x28 : 0x40;
        source.scroll_start=1024;
        source.scroll_end=1792;
        MoteSource emitter{&source};
        Word random=0;
        int left=1200;
        for (int t=0;t<2048;++t) {
            int speed=t%170<85 ? 1 : -1;
            MoteResult parts[16]{};
            auto seed=reference_particles(t,arg,speed,parts);
            emitter.update(random,left,left+speed);
            left+=speed;
            CHECK(seed==random);
            for (auto& m:emitter.particles) {
                CHECK(m.order<16);
                auto& r=parts[m.order];
                CHECK(r.alive && ((m.px-left*256)&0xffffff)==r.x && m.py==r.y);
                CHECK(int(m.pose.frame)==r.frame && m.fading==bool(r.fading));
                r.alive=0;
            }
            for (auto r:parts) CHECK(!r.alive);
        }
    }
    for (int player:{8,96,128,230}) for (int y:{24,88,188}) for (int period:{0,23,75}) {
        FlyingHead head{128,88};
        Entity body{Role::flyer,1,0x4a,0,2,0,0};
        Word random=0;
        for (int t=0;t<1100;++t) {
            bool attack=t%41==2,strike=period && t>=300 && !(t%period),available=(t%7)!=0;
            auto r=reference_head(t,player,y,attack,strike,available);
            auto effects=head.update(body,player,y,attack,random,t,available);
            CHECK(effects.drip==bool(r.drip) && effects.splash==bool(r.splash) && random==r.random);
            if (effects.drip || effects.splash) {
                CHECK(std::uint16_t(effects.x+(effects.drip ? effects.dx : effects.sx))==r.ex);
                CHECK(std::uint16_t(effects.y+(effects.drip ? -12 : effects.sy))==r.ey);
            }
            CHECK((body.age<0)==!r.state);
            if (!r.state) break;
            CHECK(int(head.state)==r.state && int(head.phase)==r.phase);
            CHECK(body.x()==r.x && body.y()==r.y);
            CHECK(int(body.debris.frame)==r.frame && int(body.debris.step)==r.step && int(body.debris.timer)==r.timer);
            auto& hit=body.walker.damage;
            hit.apply(0x4a);
            if (hit.pause) --hit.pause;
            hit.finish(strike && hit.health>=0 ? 5 : 0);
            CHECK(hit.health==r.hp);
            if (r.hp<0 && head.state!=4) advance_random(random);
        }
    }
    for (int player:{64,128,192}) for (int period:{0,24,59}) {
        Chain chain({1,Type::object,1104,600,1,1,0x35,0,2},player+976);
        for (int t=0;t<1100;++t) {
            bool strike=period && t>=300 && !(t%period);
            auto r=reference_chain(t,player,strike);
            Word action=chain.step(t,true,true);
            CHECK(int(action)==r.action);
            for (int i=0;i<8;++i) {
                const auto& e=chain.parts[i];
                auto a=r.parts[i];
                CHECK((e.age>=0)==bool(a.kind));
                if (!a.kind) continue;
                CHECK(e.px==a.x+976*256 && e.py==a.y+448*256);
                CHECK(int(e.debris.frame)==a.frame && int(e.debris.timer)==a.timer && int(e.debris.step)==a.step);
                CHECK(e.walker.left==bool(a.left) && e.walker.dx==a.dx && e.walker.dy==a.dy);
                CHECK(e.walker.half_w==a.w && e.walker.half_h==a.h);
            }
            auto& hit=chain.parts.back().walker.damage;
            if (chain.parts.back().age>=0) {
                CHECK(hit.health==r.hp && int(hit.pause)==r.pause);
                hit.finish(strike && hit.health>=0 ? 5 : 0);
            }
        }
    }
    for (Word kind:{0x43,0x46}) {
        Entity e{kind==0x43 ? Role::spit : Role::flyer,0,kind,0,3,0,0};
        e.flight.damage.finish(5);
        CHECK(e.kind==kind && !e.flight.damage.flash);
        for (int t=0;t<6;++t) {
            auto r=reference_flight_hit(t,kind);
            if (e.role==Role::debris) CHECK(e.step_debris());
            else CHECK(e.flight.process_hit(e)==(t==0));
            CHECK(int(e.kind)==r.kind && bool(e.flight.damage.flash)==bool(r.flash));
            CHECK(int(e.flight.damage.pause)==r.pause);
            CHECK((e.role==Role::debris)==(t>=3));
            if (e.role==Role::debris) CHECK(int(e.debris.frame)==r.frame);
        }
    }
    auto shot_room=room;
    for (int y=0;y<25;++y) shot_room.terrain[y*64+10].attribute=3;
    grid=&shot_room;
    for (unsigned row=0;row<3;++row) {
        Entity shot{Role::spit,1,0x43,row,3,192*256,144*256};
        for (int tick=0;tick<150;++tick) {
            auto r=reference_spit(tick,row,terrain);
            const bool active=shot.step_spit(shot_room);
            CHECK(active==bool(r.state));
            if (!active) break;
            CHECK(shot.px==r.x && shot.py==r.y && shot.vx==r.vx && shot.vy==r.vy);
            CHECK(shot.delay+1==r.state && int(shot.debris.frame)==r.frame);
            CHECK(int(shot.debris.step)==r.step && int(shot.debris.timer)==r.timer);
        }
        CHECK(shot.delay);
    }
    grid=&room;
    FlightSource source;
    for (int tick=0;tick<1200;++tick) {
        bool busy=tick%137<20,available=tick%73>18;
        CHECK(source.tick(busy,available)==bool(reference_emitter(tick,busy,available)));
    }
    for (int camera:{512,1503,1504,1536}) for (int player:{63,64,128,191,192}) for (bool left:{false,true}) {
        Flight flight;
        Entity e{Role::flyer,0,0x46,0,3,0,0};
        for (int tick=0;tick<384;++tick) {
            auto r=reference_flight(tick,camera,player,left);
            flight.tick(e,camera,1536,camera+player,128,left);
            CHECK(e.px-camera*256==r.x && e.py==r.y);
            CHECK(e.vx==r.vx && e.vy==r.vy && flight.left==r.left);
            CHECK(int(flight.pose.frame)==r.frame && int(flight.pose.timer)==r.timer && int(flight.pose.step)==r.step);
        }
    }
    unsigned walls=0;
    for (const auto& wall:castle.events) if (wall.family==Family::town && wall.behavior==0x97 && wall.type==Type::object) {
        ++walls;
        auto expected=reference_wall(wall.argument);
        CHECK(expected.last==expected.first+1 && expected.mask==(1<<wall.argument));
        auto room=castle;
        auto& events=room.events;
        events.erase(std::remove_if(events.begin(),events.end(),[&](const Event& e){
            return e.type!=Type::start && e.id!=wall.id;
        }),events.end());
        // Approach on the compiled town terrain with other spawns disabled.
        const int direction=wall.argument==0 ? 1 : -1;
        const int x=int(wall.x)-direction*48;
        const int feet=wall.y+(wall.argument==2 ? 40 : 16);
        for (auto& e:events) if (e.type==Type::start) { e.x=x; e.y=feet; }
        Play player(room);
        bool broken=false;
        for (int i=0;i<60 && !broken;++i) {
            player.step({direction,0,false,i==0});
            int chips=0;
            for (const auto& o:player.entities()) {
                if (o.role==Role::rubble) {
                    CHECK(o.argument<6 && o.vx==expected.vx[o.argument] && o.vy==expected.vy[o.argument]);
                    CHECK(int(o.debris.frame)==expected.frame[o.argument]);
                    ++chips;
                }
                if (o.role==Role::drop) {
                    CHECK(int(o.kind)==expected.reward && o.delay==expected.delay-1);
                    broken=true;
                }
            }
            if (broken) { CHECK(chips==6); compare_sounds(player,wall.argument,i); }
        }
        CHECK(broken);
        for (int i=0;i<120;++i) player.step({});
        for (auto& cell:wall.changes[1]) {
            CHECK(room.background[cell.index].pattern==cell.tile.pattern);
            CHECK(room.terrain[cell.index].attribute==cell.terrain.attribute);
        }
        Play reset(room);
        for (auto& cell:wall.changes[0]) CHECK(room.background[cell.index].pattern==cell.tile.pattern);
    }
    CHECK(walls==3);
    for (int x:{203,204,208,211,212}) for (int y:{169,170,171}) for (unsigned held:{0,16}) {
        Entity secret{Role::decoration,0,0x3c,0,2,1056*256,352*256};
        for (int t=0;t<170;++t) {
            auto pressed=t==1 ? held : 0;
            auto r=reference_secret(t,x,y,pressed);
            ++secret.age;
            CHECK(secret.step_secret(x+1024,y+224,pressed)==bool(r.forced));
            CHECK(secret.secret_sound==reference_sound(0));
            CHECK(int(secret.debris.frame)==r.frame && int(secret.debris.timer)==r.timer && int(secret.debris.step)==r.step);
            CHECK(secret.x()==1024+r.x && secret.y()==224+r.y);
        }
    }
    int passages=0;
    for (const auto& wall:castle.events) if (wall.type==Type::object && wall.behavior==0xc2) {
        auto area=castle;
        auto& events=area.events;
        events.erase(std::remove_if(events.begin(),events.end(),[&](const Event& e){
            return e.type!=Type::start && e.id!=wall.id;
        }),events.end());
        for (auto& e:events) if (e.type==Type::start) { e.x=wall.x-48; e.y=wall.y+48; }
        Play player(area);
        auto initial=reference_passage(wall.argument,0);
        auto verify=[&](unsigned pass) {
            CHECK(wall.changes[pass].size()==32);
            for (const auto& c:wall.changes[pass]) {
                CHECK(area.background[c.index].pattern==c.tile.pattern);
                CHECK(area.background[c.index].palette==c.tile.palette);
                CHECK(area.terrain[c.index].attribute==c.terrain.attribute);
            }
        };
        verify(0);
        for (int pass=1;pass<=2;++pass) {
            auto expected=reference_passage(wall.argument,pass);
            CHECK(expected.script==initial.script+pass);
            bool changed=false;
            for (int i=0;i<90 && !changed;++i) {
                player.step({0,0,false,i==0});
                const Entity* piece=nullptr;
                int chips=0;
                for (const auto& o:player.entities()) {
                    if (o.role==Role::masonry) piece=&o;
                    if (o.role==Role::rubble && !o.age) ++chips;
                }
                if (!chips) continue;
                compare_sounds(player,wall.argument,i);
                CHECK(chips==expected.chips && bool(piece)==bool(expected.kind));
                if (piece) {
                    CHECK(piece->px-int(wall.x)*256==expected.x-initial.x);
                    CHECK(piece->py-int(wall.y)*256==expected.y-initial.y);
                    CHECK(int(piece->immunity)==expected.delay-1);
                }
                changed=true;
            }
            CHECK(changed);
            verify(pass);
            for (int i=0;i<60;++i) player.step({});
        }
        verify(2);
        Play reset(area);
        verify(0);
        ++passages;
    }
    CHECK(passages==3);
    static int ox,oy;
    auto stair_grid=[](int x,int y)->unsigned char {
        return Footing{castle}.tile(x+ox,y+oy);
    };
    {
        auto area=castle;
        area.events.erase(std::remove_if(area.events.begin(),area.events.end(),
            [](const Event& e){return e.type!=Type::start;}),area.events.end());
        ox=1024; oy=224;
        std::ifstream fixture("stage1-test.world",std::ios::binary);
        static const auto original=World::read(fixture);
        static int row,origin;
        auto source_grid=[](int x,int y)->unsigned char {
            return Footing{original}.tile(origin+x,row*256+y);
        };
        // Check every centre height along each stair, with independent camera positions.
        for (const auto& stair:castle.events) if (stair.type==Type::stair) {
            for (int d=0;d<=int(stair.argument);++d) {
                const int feet=stair.y+d;
                const int x=stair.x+(stair.behavior ? d : -d);
                const bool street=x<1024;
                row=street ? 0 : (feet-22)/224;
                origin=(street ? 0 : 1792-1024)+(x&~255);
                const int top=street ? 216 : 224*row;
                const bool expected=reference_drop(x&255,feet-top,source_grid);
                for (int camera:{feet-200,feet-112,feet-40})
                    CHECK(Footing{area}.stair_drop(x,feet,camera)==expected);
            }
        }
        row=1;
        origin=1792;
        area.events.front().x=1116;
        area.events.front().y=416;
        for (int hold:{1,12}) for (int strike:{-1,5,13,23,30,33,35,39,46,54})
        for (int launch:{34,39,46,54,65,80}) for (int dx:{0,-1,1}) for (int dy:{0,-1,1}) {
            Play leap(area);
            reference_ground_start(source_grid);
            reference_place(1116-ox,416-oy);
            for (int i=0;i<launch+35;++i) {
                int horizontal=i<34 ? 1 : i<launch ? 0 : dx;
                int vertical=i<4 ? 0 : i<launch ? -1 : dy;
                bool jump=i<3 || (i>=launch && i<launch+3);
                bool press=strike>=0 && i>=strike && i<strike+hold;
                auto r=reference_ground(jump | (press ? 2 : 0) | (horizontal>0 ? 32 : horizontal<0 ? 128 : 0) |
                                        (vertical<0 ? 16 : vertical>0 ? 64 : 0));
                leap.step({horizontal,vertical,jump,press});
                auto k=leap.kinematics();
                CHECK(k.x==r.px+ox*256 && k.y==r.py+oy*256);
                CHECK(leap.current_whip().frame==r.whip);
                CHECK(leap.pose()==r.frame && leap.facing_left()==bool(r.left));
                CHECK(leap.climbing()==(r.state>=5 && r.state<=8));
                compare_sounds(leap,0,i);
            }
        }
    }
    int climbs=0;
    for (const auto& event:castle.events) if (event.type==Type::stair) {
        const int length=event.argument,dir=event.behavior ? 1 : -1;
        ox=(int(event.x)+std::min(0,dir*length)-40)&~7;
        for (int d=8;d<length-8;d+=8) for (int offset=0;offset<8;++offset)
        for (int facing:{-1,1}) for (int held:{0,16}) for (bool strike:{false,true})
        for (int lift:{0,8}) {
            const int x=int(event.x)+dir*d+offset,feet=int(event.y)+d+3-lift;
            oy=x<1024 ? 216 : ((feet-22)/224)*224;
            int px=x*256+128,py=feet*256+64;
            Animation a;
            a.number=strike ? 11 : 1;
            a.timer=3;
            Stair landing;
            auto r=reference_mark(x-ox,feet-oy,facing<0,held,strike,stair_grid);
            const bool eligible=Footing{castle}.can_land_on_mark(x,feet,feet-112);
            CHECK(eligible==Footing{castle}.can_land_on_mark(x,feet,feet-24));
            bool landed=eligible && landing.land(castle,px,py,facing,held,strike,a);
            CHECK(landed==(r.state!=3));
            CHECK(px==r.px+ox*256 && py==r.py+oy*256);
            if (!strike && (!eligible || landing.state) && Footing{castle}.floor(x,feet,facing<0)<0) {
                int hx=x*256+128,hy=feet*256+64;
                Hurt knock;
                knock.start(3,0,false);
                knock.phase=2; knock.vy=256; knock.right=false;
                Animation pose;
                auto result=knock.step(castle,hx,hy,facing,pose,held,feet-112);
                auto original=reference_hurt_mark(x-ox,feet-oy,facing<0,held,stair_grid);
                if (eligible) {
                    CHECK(result && result->state==original.state && int(pose.frame)==original.frame);
                } else {
                    CHECK(!result && knock.active && knock.phase==original.phase);
                }
                CHECK(hx==original.px+ox*256 && hy==original.py+oy*256);
                CHECK(knock.vx==original.vx && knock.vy==original.vy);
            }
            if (!landed) continue;
            CHECK(landing.state==r.state);
            if (!landing.state) continue;
            CHECK(landing.phase==r.phase && a.number==unsigned(r.animation));
            CHECK(a.frame==unsigned(r.frame) && a.timer==unsigned(r.timer));
        }
        oy=int(event.y)-48;
        for (bool down:{false,true}) for (bool reverse:{false,true}) for (bool strike:{false,true}) {
            int x=int(event.x)+(down ? 0 : dir*length);
            int feet=int(event.y)+(down ? 0 : length);
            int facing=down ? dir : -dir;
            int held=down ? 64 : 16;
            Animation a; a.start(1);
            Stair stair;
            bool active=stair.start(castle,x,feet,facing,held,a);
            auto r=reference_climb(x-ox,feet-oy,facing<0,held,stair_grid);
            CHECK(active==bool(r.state));
            if (!active) continue;
            int px=x*256,py=feet*256;
            for (int i=0;i<650 && active;++i) {
                if (reverse && i==64) held=held==64 ? 16 : 64;
                if (i>=40 && i<50) held=0;
                if (i==50) held=down ? 64 : 16;
                unsigned buttons=strike && i==35 ? 2 : 0;
                r=reference_climb(0,0,0,held|buttons,nullptr);
                active=stair.step(castle,px,py,facing,held|buttons,a,buttons);
                CHECK(active==bool(r.state));
                CHECK(r.px+ox*256==px && r.py+oy*256==py);
                CHECK(r.left==(facing<0));
                CHECK(r.animation==int(a.number) && r.frame==int(a.frame));
                CHECK(r.step==int(a.step) && r.timer==int(a.timer));
                if (active) {
                    CHECK(r.state==stair.state && r.phase==stair.phase);
                    CHECK(r.reach==stair.reach && r.turn==stair.turn);
                }
            }
            CHECK(!active);
            ++climbs;
        }
    }
    CHECK(climbs==56);
    World flat=room;
    for (int y=0;y<25;++y) flat.terrain[y*64+10].attribute=0;
    auto plain=[](int,int y)->unsigned char {return y>=200 ? 3 : 0;};
    for (int kind:{1,2,3}) for (int state:{0,1,2,3,4,5,6,7,8,10}) for (int phase:{0,1}) for (bool left:{false,true}) {
        int feet=(state==3 || state==4) ? 152 : 200;
        int px=(kind==3 ? (left ? 40 : 216) : 152)*256,py=feet*256;
        Animation pose;
        Hurt hurt;
        hurt.start(state,phase,left,kind);
        for (int i=0;i<100 && hurt.active;++i) {
            auto r=reference_hurt(kind,i,state,phase,left,feet,kind==3 ? +plain : +terrain);
            hurt.step(kind==3 ? flat : room,px,py,1,pose);
            CHECK(reference_sound(0)==hurt.sound);
            CHECK(px==r.px && py==r.py);
            CHECK(hurt.vx==r.vx && hurt.vy==r.vy);
            CHECK(int(pose.frame)==r.frame);
            CHECK(hurt.active==(r.state==9 || r.state==10));
        }
        CHECK(!hurt.active);
    }
    grid=&flat;
    for (unsigned piece:{0,1}) for (bool left:{false,true}) {
        Entity part{Role::remains,0,0x4f,piece,2,128*256,176*256};
        auto first=reference_remains(0,piece,left,terrain);
        part.vx=first.vx; part.vy=first.vy; part.delay=piece ? 112 : 240;
        for (int tick=1;tick<=240;++tick) {
            auto r=reference_remains(tick,piece,left,terrain);
            CHECK(part.step_remains(flat)==bool(r.puff));
            CHECK((part.age<0)==(r.kind==0));
            if (!r.kind) break;
            CHECK(part.px==r.x && part.py==r.y && part.vx==r.vx && part.vy==r.vy);
            CHECK(part.kind==unsigned(r.kind) && part.debris.frame==unsigned(r.frame));
            if (part.kind!=0x4f) break;
        }
    }
    for (int mode=0;mode<16;++mode) {
        Entity e{Role::walker,1,0x4e,0xcc,2,176*256,104*256};
        auto& w=e.walker;
        for (int t=0;t<420;++t) {
            const int x=(mode&1) ? 200 : 56+(t/35%3)*40;
            const int speed=(mode&2) ? (t%140<70 ? -256 : 256) : 0;
            bool left=mode&4, air=mode&8, attack=t%53<32,down=t%71<30;
            auto r=reference_big(t,x,speed,left,air,attack,down,terrain);
            auto a=w.big(e,flat,x,speed,0,left,air,attack,down);
            CHECK(r.script==(a==Walker::conceal ? 4 : a==Walker::emerge ? 5 : -1));
            CHECK(e.px==r.x && e.py==r.y && e.vx==r.vx && e.vy==r.vy);
            CHECK(int(w.state)==r.state && int(w.phase)==r.phase && w.left==r.left);
            CHECK(int(w.pose.frame)==r.frame && int(w.pose.step)==r.step && int(w.pose.timer)==r.timer);
            CHECK(w.dx==r.dx && w.dy==r.dy && w.half_w==r.w && w.half_h==r.h);
            if (e.x()<32 || e.x()>225) break;
        }
    }
    grid=&room;
    Footing footing{room};
    for (int x=56;x<=112;++x) for (int y=160;y<224;++y)
        for (bool left:{false,true}) for (int posture=0;posture<3;++posture) {
            auto r=reference_terrain(x,y,left,posture,terrain);
            CHECK(r.raw==footing.floor(x,y,left,false));
            CHECK(r.depth==footing.floor(x,y,left));
            CHECK(r.wall==footing.wall(x,y,left,Posture(posture)));
        }
    for (int x=56;x<=112;++x) for (int y=164;y<=208;y+=2)
    for (int speed:{-320,320}) for (int vy:{-256,0,384,1792}) for (int state:{0,1,2}) {
        int px=x*256+199,py=y*256+99,vx=speed;
        auto r=reference_move(px,py,vx,vy,state,terrain);
        footing.move(px,py,vx,vy,false,state==2,state==1);
        CHECK(px==r.px && py==r.py && vx==r.vx);
    }
    for (unsigned kind:{0x83u,0x84u}) for (int start:{5,97,99}) for (int y:{120,198}) for (int touch:{0,75,400}) {
        Stats stats; stats.hearts=start;
        Entity e{Role::drop,1,kind,0,1,150*256,y*256};
        reference_pickup_start(kind,e.x(),e.y(),stats.hearts,terrain);
        e.delay=16;
        e.pickup.overlap(e,0,0,8,20,0,0);
        bool alive=true;
        for (int i=0;i<400 && alive;++i) {
            int edge=kind==0x83 ? 12 : 32;
            int dx=i>=touch ? 11 : (i%2 ? edge : 0);
            int dy=i>=touch ? 23 : (i%2 ? 0 : edge+12);
            auto r=reference_pickup_tick(dx,dy);
            auto& h=e.pickup;
            alive=h.tick(e,room,0,stats,0,0,false);
            CHECK(reference_sound(0)==h.sound);
            CHECK(alive==bool(r.alive) && stats.hearts==r.hearts);
            if (!alive) break;
            h.overlap(e,e.x()+dx,e.y()+dy,8,20,0,0);
            CHECK(r.taken==h.taken && r.delay==e.delay);
            CHECK(r.state==int(h.state) && r.frame==int(h.frame));
            CHECK(r.timer==int(h.timer) && r.angle==h.angle);
            CHECK(r.x==e.px && r.y==e.py && r.vx==e.vx && r.vy==e.vy);
        }
        CHECK(!alive);
        if (y==120) {
            int gain=touch<400 ? (kind==0x83 ? 1 : 5) : 0;
            CHECK(stats.hearts==std::min(99,start+gain));
        }
    }
    // A later 1-up converts to a large heart at initialization.
    for (bool previous:{false,true}) for (int touch:{20,300,400}) {
        Stats stats;
        stats.extra_life=previous;
        Entity e{Role::drop,1,0x93,0,1,150*256,120*256};
        reference_pickup_start(e.kind,e.x(),e.y(),stats.hearts,terrain);
        reference_life_taken(previous);
        e.delay=16;
        auto& h=e.pickup;
        h.overlap(e,0,0,8,20,0,0);
        bool alive=true;
        for (int i=0;i<400 && alive;++i) {
            int dx=i>=touch ? 0 : 40;
            auto r=reference_pickup_tick(dx,0);
            alive=h.tick(e,room,0,stats,0,0,false);
            CHECK(reference_sound(0)==h.sound);
            CHECK(alive==bool(r.alive));
            CHECK(r.stock==stats.stock && r.hearts==stats.hearts && r.score==stats.score);
            if (!alive) break;
            if (e.kind!=0x9f) h.overlap(e,e.x()+dx,e.y(),8,20,0,0);
            CHECK(r.kind==int(e.kind) && r.state==int(h.state) && r.frame==int(h.frame));
            CHECK(r.x==e.px && r.y==e.py && r.vx==e.vx && r.vy==e.vy);
        }
        CHECK(!alive && stats.extra_life==(previous || touch<400));
    }
    for (unsigned kind=0x85;kind<=0x88;++kind)
    for (int score:{0,1999,3999,5999,7999,9999,999998})
    for (int touch:{20,300,400}) for (int stock:{3,99}) {
        Stats stats;
        stats.score=score;
        stats.stock=stock;
        stats.score_add=stock==99 ? 9998 : 0;
        reference_pickup_start(kind,150,120,stats.hearts,terrain);
        reference_score_start(score,stats.score_add,stock);
        Entity e{Role::drop,1,kind,0,1,150*256,120*256};
        e.delay=16;
        auto& h=e.pickup;
        h.overlap(e,0,0,8,20,0,0);
        bool alive=true,marker=false;
        for (int i=0;i<400 && alive;++i) {
            int dx=i>=touch ? 0 : 40;
            auto r=reference_pickup_tick(dx,0);
            alive=h.tick(e,room,0,stats,0,0,false);
            CHECK(reference_sound(0)==h.sound);
            CHECK(alive==bool(r.alive));
            CHECK(r.score==stats.score && r.add==stats.score_add && r.stock==stats.stock);
            if (!alive) break;
            if (e.kind!=0x9f) h.overlap(e,e.x()+dx,e.y(),8,20,0,0);
            else marker=true;
            CHECK(r.kind==int(e.kind) && r.state==int(h.state));
            CHECK(r.frame==int(h.frame) && r.picture==int(h.picture));
            CHECK(r.timer==int(h.timer) && r.delay==e.delay);
            CHECK(r.x==e.px && r.y==e.py && r.vx==e.vx && r.vy==e.vy);
        }
        CHECK(!alive && marker==(touch<400));
    }
    for (unsigned kind:{0x8cu,0x8du}) for (int held=0;held<=8;++held)
    for (bool left:{false,true}) for (int touch:{20,100}) {
        reference_pickup_start(kind,150,120,5,terrain);
        reference_item_start(held,left);
        Stats stats;
        stats.item=held;
        Entity e{Role::drop,1,kind,0,1,150*256,120*256};
        e.delay=16;
        auto& h=e.pickup;
        h.overlap(e,0,0,8,20,0,0);
        int player_x=0,player_y=0;
        bool alive=true;
        int swaps=0;
        for (int i=0;i<300 && alive;++i) {
            int dx=i>=touch ? 0 : 40;
            auto r=reference_pickup_tick(dx,0);
            int old=stats.item;
            alive=h.tick(e,room,0,stats,player_x,player_y,left);
            CHECK(reference_sound(0)==h.sound);
            if (old!=stats.item) ++swaps;
            CHECK(alive==bool(r.alive));
            CHECK(r.item==stats.item && r.first_use==stats.first_use && r.hearts==stats.hearts);
            if (!alive) break;
            player_x=e.px+dx*256;
            player_y=e.py;
            h.overlap(e,player_x/256,player_y/256,8,20,0,0);
            CHECK(r.kind==int(e.kind) && r.state==int(h.state));
            CHECK(r.frame==int(h.frame) && r.picture==int(h.picture));
            CHECK(r.timer==int(h.timer) && r.delay==e.delay);
            CHECK(r.x==e.px && r.y==e.py && r.vx==e.vx && r.vy==e.vy);
            if (swaps==2) break;
        }
        CHECK(!alive || swaps==2);
    }
    // The original works in screen coordinates. Translate the same test
    // into the large map and move the logical camera by the same amount.
    World shifted(128,64);
    for (unsigned y=0;y<32;++y) for (unsigned x=0;x<64;++x)
        shifted.terrain[(y+32)*128+x+64]=room.terrain[y*64+x];
    for (unsigned kind:{0x83u,0x84u}) for (int axis:{0,1}) for (int d=-36;d<=36;++d) {
        Stats stats;
        reference_pickup_start(kind,150,120,stats.hearts,terrain);
        Entity e{Role::drop,1,kind,0,1,(150+512)*256,(120+256)*256};
        e.delay=16;
        e.pickup.overlap(e,0,0,8,20,512,256);
        for (int i=0;i<18;++i) {
            const int dx=axis ? 0 : d, dy=axis ? d : 0;
            auto r=reference_pickup_tick(dx,dy);
            bool alive=e.pickup.tick(e,shifted,256,stats,0,0,false);
            CHECK(reference_sound(0)==e.pickup.sound);
            CHECK(alive==bool(r.alive) && stats.hearts==r.hearts);
            if (!alive) break;
            CHECK(e.px==r.x+512*256 && e.py==r.y+256*256);
            e.pickup.overlap(e,e.x()+dx,e.y()+dy,8,20,512,256);
            CHECK(r.taken==e.pickup.taken && r.delay==e.delay);
        }
    }
    for (unsigned arg:{0x86u,0xadu}) for (int player:{24,235}) {
        Entity e{Role::walker,1,0x22,arg,1,0,80*256};
        auto& w=e.walker;
        std::vector<Entity> pieces;
        int threshold=(arg&15)*16;
        for (int tick=0;tick<48;++tick) {
            int x=threshold+4-tick;
            if (tick<=5) e.px=x*256;
            auto r=reference_hidden(tick,x,player,arg,terrain);
            auto action=w.tick(e,room,player,178,0,0,true);
            CHECK(r.px==e.px && r.py==e.py && r.vx==e.vx && r.vy==e.vy);
            CHECK(r.state==int(w.state) && r.phase==int(w.phase) && r.frame==int(w.pose.frame));
            CHECK(r.left==w.left && bool(r.box)==(w.state!=4 || w.phase>=2));
            CHECK((action==Walker::emerge)==(tick==5));
            CHECK((action==Walker::conceal)==(tick==1));
            CHECK(r.script==((tick==1 || tick==5) ? int((arg>>4)&7)+(tick==5) : -1));
            if (action==Walker::emerge)
                for (unsigned i=0;i<4;++i) pieces.push_back({Role::fragment,1,0x33,i,1,e.px,e.py});
            for (auto& f:pieces) {
                auto b=reference_fragment(f.argument);
                f.step_fragment();
                CHECK(b.script==int(f.argument) && b.frame==int(f.debris.frame));
                CHECK(b.px==f.px && b.py==f.py && b.vx==f.vx && b.vy==f.vy);
            }
        }
    }
    bool bounced=false,expired=false,launched=false;
    for(unsigned arg : {0u,16u,18u}) for(int hit : {8,180,520,1200}) {
        Entity e{Role::walker,1,34,arg,1,204*256,(arg ? 176 : 160)*256};
        reference_walker_start(e.x(),e.y(),arg,terrain);
        Entity block{Role::block,1,0x32,0,1,0,0};
        bool active=false;
        for(int i=0;i<1400;++i) {
            int player=i<64 ? 16 : (i<220 ? 210 : 8);
            auto r=reference_walker_tick(player,178,i==hit);
            auto& w=e.walker;
            if(i==hit) w.hit=true;
            auto action=w.tick(e,room,player,178,0,0,true);
            if (arg && (active || action==Walker::follow)) {
                if (!active) { block.px=e.px; block.py=e.py; }
                bool strike=i==100 && hit==520;
                auto b=reference_block_tick(strike);
                auto& state=block.block;
                if (strike) state.hit=true;
                active=state.tick(block,room,&e);
                CHECK(active==bool(b.alive));
                launched |= b.state==3;
                bounced |= b.bounces>0;
                expired |= !active;
                if (active) {
                    CHECK(b.state==int(state.state));
                    CHECK(b.x==block.px && b.y==block.py);
                    CHECK(b.vx==block.vx && b.vy==block.vy);
                    CHECK(b.frame==int(state.pose.frame) && b.timer==int(state.pose.timer));
                    CHECK(b.step==int(state.pose.step));
                    CHECK(b.bounces==int(state.bounces) && b.count==int(state.remaining));
                }
            }
            CHECK((action!=Walker::clear)==bool(r.alive));
            if (!r.alive) break;
            CHECK(r.state==int(w.state) && r.phase==int(w.phase));
            CHECK(r.x==e.px && r.y==e.py && r.vx==e.vx && r.vy==e.vy);
            CHECK(r.frame==int(w.pose.frame) && r.timer==int(w.pose.timer) && r.step==int(w.pose.step));
            if (r.dx!=w.dx || r.dy!=w.dy || r.w!=w.half_w || r.h!=w.half_h) std::cerr<<i<<" "<<r.dx<<" "<<r.dy<<" "<<r.w<<" "<<r.h<<" vs "<<w.dx<<" "<<w.dy<<" "<<w.half_w<<" "<<w.half_h<<"\n";
            CHECK(r.dx==w.dx && r.dy==w.dy && r.w==w.half_w && r.h==w.half_h);
        }
    }
    CHECK(launched && bounced && expired);
    for (int i=0;i<65536;++i) {
        auto expected=reference_random(seed);
        advance_random(seed);
        CHECK(seed==expected);
    }
    for (unsigned used=0;used<64;++used) for (unsigned state:{0u,1u})
        for (int speed:{-2,0,1,2}) for (unsigned wait:{0u,1u,128u,65535u}) {
            if (!state && wait) continue;
            auto original=reference_spawn({seed,wait,state,used},speed);
            SpawnerState spawner{bool(state),wait};
            int slot=spawner.tick(speed,used,seed);
            CHECK(original.random==seed && original.wait==spawner.wait);
            CHECK(original.state==spawner.initialized);
            CHECK(original.mask==(slot<0 ? used : used|(1u<<slot)));
            advance_random(seed);
        }
    for (unsigned kind:{0x9bu,0x9cu}) {
        reference_debris_start(kind);
        Entity e{Role::debris,1,kind,0,1,0,160*256};
        bool alive=true;
        for (int i=0;i<100 && alive;++i) {
            auto r=reference_debris_tick();
            alive=e.step_debris();
            CHECK(alive==bool(r.alive));
            if (!alive) break;
            CHECK(r.y==e.py && r.vy==e.vy);
            CHECK(r.frame==int(e.debris.frame) && r.step==int(e.debris.step));
            CHECK(r.timer==int(e.debris.timer));
        }
        CHECK(!alive);
    }
    for (unsigned kind:{0x81u,0xb0u,0xb1u})
    for (unsigned flags:{0u,128u}) for (unsigned used=0;used<16;++used)
        for (unsigned argument:{0x83u,0x84u,0x85u,0x86u,0x87u,0x8cu,0x8du}) {
            reference_light_start(kind,argument,flags);
            Light light; light.kind=kind;
            for (int i=0;i<50;++i) {
                unsigned hit=i==49 ? 5 : i%5;
                auto original=reference_light_tick(hit,used);
                int slot=light.tick(hit,argument,flags,used);
                CHECK(original.kind==light.kind && original.state==light.state);
                CHECK(original.frame==light.pose.frame && original.timer==light.pose.timer);
                CHECK(original.step==light.pose.step && original.invulnerable==light.immunity);
                CHECK(original.marked==light.marked);
                CHECK(original.piece==unsigned(slot<0 ? 0 : 0x50+slot));
                if (slot>=0) {
                    CHECK(original.piece_y==unsigned(160+light.piece_y));
                    CHECK(original.piece_kind==light.piece_kind);
                }
            }
        }
    std::cout<<comparisons<<" field checks against native C passed\n";
}
