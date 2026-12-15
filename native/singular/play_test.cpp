#include <algorithm>
#include "play.hpp"
#include <fstream>
#include <stdexcept>
#include <iostream>
#include <cmath>
using namespace singular;

int main() {
    constexpr int reach=100;
    // The test player starts a vertical jump within whip range and
    // attacks after rising eight pixels above the corridor floor.
    constexpr int distance=95, height=416;
    std::ifstream input("stage1.world",std::ios::binary);
    auto world=World::read(input);
    {
        auto copy=world;
        copy.events.erase(std::remove_if(copy.events.begin(),copy.events.end(),[](const Event& e) {
            return e.type!=Type::start && e.behavior!=0x2b;
        }),copy.events.end());
        for (auto& e:copy.events) if (e.type==Type::start) { e.x=1352; e.y=352; }
        Play ride(copy);
        int touches=0,broken=0,carried=0,prior=0,older=0;
        for (int t=0;t<305;++t) {
            const int before=ride.x();
            ride.step({t<47 ? 1 : 0,0,t<4 || (t>=75 && t<200 && (t-75)%60<4)});
            int parts=0;
            for (const auto& obj:ride.entities()) {
                if (obj.kind==0x4c && !obj.age) ++touches;
                if (obj.kind==0x4d) ++parts;
                if (obj.role==Role::raft) {
                    const int expected=older+6;
                    older=prior; prior=obj.y();
                    if (t<52 || t>=74) continue;
                    if (!ride.on_ground() || ride.feet()!=expected)
                        throw std::runtime_error("lost raft contact");
                    carried+=ride.x()-before;
                }
            }
            broken=std::max(broken,parts);
        }
        if (touches!=4 || broken!=6 || carried>=0 || !ride.entities().empty() ||
            !ride.on_ground() || ride.feet()!=656)
            throw std::runtime_error("raft crossing or breakup failed");
    }
    std::ifstream poses("player.atlas",std::ios::binary);
    Atlas atlas(poses);
    int records=0,stairs=0;
    for (const auto& e : world.events) {
        if (e.type==Type::stair) ++stairs;
        else if (e.type!=Type::start) ++records;
    }
    if (!poses || records!=96 || stairs!=7) throw std::runtime_error("incomplete assets");
    auto check_scenery=[&](bool opened) {
        unsigned changed=0;
        for (const auto& e:world.events) if ((e.behavior==0x22 || e.behavior==0x4e) && !e.changes[0].empty()) {
            ++changed;
            if (e.changes[0].size()!=24 || e.changes[1].size()!=24)
                throw std::runtime_error("wrong concealed walker footprint");
            for (const auto& c:e.changes[opened]) {
                const auto& t=world.background.at(c.index);
                const auto& ground=world.terrain.at(c.index);
                if (t.pattern!=c.tile.pattern || t.palette!=c.tile.palette ||
                    ground.attribute!=c.terrain.attribute || ground.material!=c.terrain.material)
                    throw std::runtime_error("concealed walker tile state mismatch");
            }
        }
        if (changed!=3) throw std::runtime_error("missing concealed walker");
    };
    check_scenery(false);
    Play p(world);
    unsigned ticks=0;
    Word defeated=0,kills=0;
    bool pictured=false,emerged=false,burst=false;
    bool guard=false, thrown=false, bounced=false;
    auto frame=[&](const char* path,bool zoom=false){

        auto pixels=render(world,p.camera(400,224,zoom),400,224,p.actors(atlas));
        std::ofstream out(path,std::ios::binary);
        out<<"P6\n400 224\n255\n";
        out.write(reinterpret_cast<char*>(pixels.data()),pixels.size());
    };
    auto step=[&](Input pad){
        int x=p.x(), y=p.feet(), pose=p.pose();
        auto view=p.camera(400,224,false);
        // Test driver only. Fight approaching walkers instead of holding
        // Right into their knockback indefinitely.
        if (!pad.jump && pad.horizontal && p.on_ground() && !p.current_whip().active) {
            for (const auto& o:p.entities()) {
                const int ahead=(o.x()-p.x())*pad.horizontal;
                if ((o.kind==0x4e || o.kind==0x22 || o.kind==0x32 || o.role==Role::flyer) && !o.walker.hit &&
                    o.walker.state!=4 && std::abs(o.y()-p.feet()+22)<34 &&
                    ahead>0 && ahead<(o.kind==0x4e ? reach : 72)) pad.attack=true;
            }
        }
        if (p.x()>2200 && p.on_ground() && !pad.jump && pad.horizontal>0) {
            for (const auto& e:p.entities()) if (e.role==Role::serpent && !e.serpent.dead &&
                e.x()-x>0 && e.x()-x<distance) {
                if (!p.current_whip().active && p.facing_left()) break;
                pad.horizontal=0;
                pad.jump=true; pad.attack=false;
            }
        }
        if (x>2200 && !p.on_ground() && pad.horizontal>0) {
            for (const auto& e:p.entities()) if (e.role==Role::serpent && !e.serpent.dead && e.x()-x>0 && e.x()-x<112) {
                pad.horizontal=0; pad.attack=p.feet()<height;
            }
        }
        p.step(pad);
        world.animate(++ticks,p.wave());
        for (const auto& e:p.entities()) {
            if (e.role==Role::serpent) {
                if (!pictured && e.serpent.head.frame && e.x()-p.x()<130) {
                    frame("serpent.ppm");
                    pictured=true;
                }
                if (e.serpent.dead && defeated!=e.id) {
                    defeated=e.id;
                    ++kills;
                }
            }
            if (e.kind==0x4e && e.walker.pose.frame && !emerged) {
                frame("big.ppm");
                emerged=true;
            }
            if (e.role==Role::remains) burst=true;
            if (e.role==Role::guard) guard=true;
            if (e.role==Role::block && e.block.state==3) {
                if (!thrown || (!bounced && e.block.bounces)) {
                    const auto overview=p.camera(400,224,true);
                    render(world,overview,1200,672,p.actors(atlas));
                }
                thrown=true;
                if (e.block.bounces) bounced=true;
            }
        }
        auto next=p.camera(400,224,false);
        const bool pull=pose==6 && p.climbing() && std::abs(p.x()-x)==8 &&
                        y==p.feet() && view.x==next.x;
        const int limit=p.thrown() ? 3 : 2;
        if ((!pull && std::abs(p.x()-x)>limit) || std::abs(p.feet()-y)>8 ||
            std::abs(view.x-next.x)>limit || std::abs(view.y-next.y)>2)
            {std::cerr<<ticks<<" "<<x<<","<<y<<" -> "<<p.x()<<","<<p.feet()<<" pose "<<p.pose()<<"\n";throw std::runtime_error("position discontinuity");}
    };
    auto until=[&](Input pad,auto done){
        for (int i=0; i<5000 && !done(); ++i) step(pad);
        if (!done()) {
            std::cerr<<"stopped at "<<p.x()<<","<<p.feet()<<" after "<<ticks<<" frames\n";
            throw std::runtime_error("unreachable waypoint");
        }
    };
    auto walk=[&](int x){
        int d=p.x()<x ? 1 : -1;
        until({d,0},[&]{return d*(p.x()-x)>=0;});
    };
    auto climb=[&](int floor){
        until({0,floor<p.feet() ? -1 : 1},[&]{return p.on_ground() && p.feet()==floor;});
    };
    auto jump=[&](int d){ until({},[&]{return !p.current_whip().active;}); for(int i=0;i<3;++i) step({d,0,true}); };
    frame("opening-play.ppm");
    walk(98); jump(1); walk(230);
    walk(1010); frame("town-join.ppm");
    {
        auto area=world;
        auto& events=area.events;
        events.erase(std::remove_if(events.begin(),events.end(),[](const Event& e){
            return e.type!=Type::start && e.behavior!=0x3c;
        }),events.end());
        for (auto& e:events) if (e.type==Type::start) { e.x=1232; e.y=416; }
        Play secret(area);
        secret.step({0,-1});
        secret.step({});
        for (int i=0;i<152;++i) {
            secret.step({1,0,true,true});
            if (secret.x()!=1232 || secret.feet()!=416)
                throw std::runtime_error("secret input lock ended early");
        }
        for (int i=0;i<10;++i) secret.step({1});
        if (secret.x()<=1232) throw std::runtime_error("secret did not release movement");
    }
    walk(1116);
    {
        auto copy=world;
        for (auto& e:copy.events) if (e.type==Type::start) { e.x=1116; e.y=416; }
        for (bool catch_stair:{false,true}) {
            Play leap(copy);
            for (int i=0;i<34;++i)
                leap.step({1,catch_stair && i>3 ? -1 : 0,i<3});
            if (leap.climbing()!=catch_stair || leap.on_ground())
                throw std::runtime_error("airborne stair input ignored");
            if (!catch_stair) continue;
            if (leap.x()!=1160 || leap.feet()!=376)
                throw std::runtime_error("incorrect stair alignment");
            for (int i=0;i<3;++i) leap.step({0,0,true});
            if (leap.climbing() || leap.feet()>=376)
                throw std::runtime_error("failed to jump off stair");
        }
    }
    climb(288);
    walk(1204); climb(176);
    walk(1500); frame("roof.ppm"); frame("overview.ppm",true);
    walk(1948); climb(288);
    walk(1876); climb(408);
    walk(2050); frame("fire-join.ppm");
    walk(3100); jump(1); walk(3250);
    if (!p.on_ground() || p.feet()!=408) throw std::runtime_error("missed final landing");
    walk(3170); jump(-1); walk(2200);
    walk(2142); jump(-1);
    for (int i=0; i<1000 && p.x()>1996; ++i) {
        if (p.x()<=2142 && p.feet()==424 && p.on_ground()) { step({}); jump(-1); }
        else step({-1,0});
    }
    if (p.x()>1996) throw std::runtime_error("failed to return to town");
    climb(288); walk(1820); walk(1836); climb(176);
    walk(1092); climb(288); walk(1244); climb(416);
    walk(1000);
    check_scenery(true);
    if (!emerged || !burst) throw std::runtime_error("missing town ambush");
    if (!pictured || kills!=2) throw std::runtime_error("missed corridor encounter");
    if (!guard || !thrown || !bounced) throw std::runtime_error("missing guard behavior");
    if (!p.stats().health) throw std::runtime_error("player died during traversal");
    Play restarted(world);
    check_scenery(false);
    std::cout<<"Crossed both joins in both directions in "<<ticks<<" ticks\n";
}
