#include "play.hpp"
#include <fstream>
#include <stdexcept>
#include <iostream>
#include <cmath>
using namespace singular;

int main() {
    std::ifstream input("stage1.world",std::ios::binary);
    auto world=World::read(input);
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
        for (const auto& e:world.events) if (!e.changes[0].empty()) {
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
        if (changed!=2) throw std::runtime_error("missing concealed walker");
    };
    check_scenery(false);
    Play p(world);
    unsigned ticks=0;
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
        if (pad.horizontal && p.on_ground() && !p.current_whip().active) {
            for (const auto& o:p.entities()) {
                const int ahead=(o.x()-p.x())*pad.horizontal;
                if ((o.kind==0x22 || o.kind==0x32) && !o.walker.hit &&
                    o.walker.state!=4 && std::abs(o.y()-p.feet()+22)<34 &&
                    ahead>0 && ahead<72) pad.attack=true;
            }
        }
        p.step(pad);
        world.animate(++ticks,p.wave());
        for (const auto& e:p.entities()) {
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
        if ((!pull && std::abs(p.x()-x)>2) || std::abs(p.feet()-y)>8 ||
            std::abs(view.x-next.x)>2 || std::abs(view.y-next.y)>2)
            {std::cerr<<ticks<<" "<<x<<","<<y<<" -> "<<p.x()<<","<<p.feet()<<" pose "<<p.pose()<<"\n";throw std::runtime_error("position discontinuity");}
    };
    auto until=[&](Input pad,auto done){
        for (int i=0; i<1800 && !done(); ++i) step(pad);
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
    auto jump=[&](int d){ for(int i=0;i<3;++i) step({d,0,true}); };
    frame("opening-play.ppm");
    walk(98); jump(1); walk(230);
    walk(1010); frame("town-join.ppm");
    walk(1116); climb(288);
    walk(1204); climb(176);
    walk(1500); frame("roof.ppm"); frame("overview.ppm",true);
    walk(1948); climb(288);
    walk(1876); climb(408);
    walk(2050); frame("fire-join.ppm");
    walk(3100); jump(1); walk(3250);
    if (!p.on_ground() || p.feet()!=408) throw std::runtime_error("missed final landing");
    walk(3170); jump(-1); walk(2200);
    walk(2142); jump(-1); walk(1996);
    climb(288); walk(1820); walk(1836); climb(176);
    walk(1092); climb(288); walk(1244); climb(416);
    walk(1000);
    check_scenery(true);
    if (!guard || !thrown || !bounced) throw std::runtime_error("missing guard behavior");
    if (!p.stats().health) throw std::runtime_error("player died during traversal");
    Play restarted(world);
    check_scenery(false);
    std::cout<<"Crossed both joins in both directions in "<<ticks<<" ticks\n";
}
