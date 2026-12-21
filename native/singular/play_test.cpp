#include <algorithm>
#include "play.hpp"
#include "hud.hpp"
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
    std::ifstream poses("player.atlas",std::ios::binary);
    Atlas atlas(poses);
    {
        auto copy=world;
        for (auto& e:copy.events) if (e.type==Type::start) { e.x=2240; e.y=768; }
        Stats stored; stored.item=4; stored.hearts=99; Play cache(copy,stored);
        for (int t=0;t<180;++t) {
            cache.step({0,0,false,false,t==0});
            cache.actors(atlas);
            if (t!=24) continue;
            int hearts=0,chips=0;
            for (const auto& e:cache.entities()) if (e.id==505) {
                hearts+=e.kind==0x84;
                chips+=e.kind==0x9a;
            }
            if (hearts!=3 || chips!=6) throw std::runtime_error("shaft cache burst");
        }
    }
    {
        auto copy=world;
        for (auto& e:copy.events) if (e.type==Type::start) { e.x=1940; e.y=656; }
        Stats inventory;
        inventory.hearts=99; inventory.item=4;
        Play shaft(copy,inventory);
        int transfers=0,rides=0;
        for (unsigned t=0;t<1340;++t) {
            const int before=shaft.x(),y=shaft.feet();
            shaft.step({shaft.x()<2151 || t>=969 ? 1 : 0,0,t>=981 && t<1009});
            if (shaft.x()-before>2) {
                if (shaft.x()!=2081 || shaft.feet()!=880) throw std::runtime_error("shaft destination");
                ++transfers;
            }
            if (shaft.on_ground() && y==shaft.feet()+1) ++rides;
            copy.animate(t,shaft.wave(),shaft.shaft_phase());
            if (transfers && shaft.shaft_phase()!=unsigned(shaft.camera(400,224,false).y&15))
                throw std::runtime_error("shaft scroll phase");
            shaft.actors(atlas);
        }
        if (transfers!=1 || rides<300 || shaft.x()<2560 || shaft.feet()!=576)
            throw std::runtime_error("lower gate, lift and bridge traversal");
        const auto* arena=shaft.active_arena();
        if (!arena || !arena->bridge) throw std::runtime_error("bridge activation");
        for (int t=0;t<7000 && !shaft.dying() && !arena->reward.done;++t) {
            const auto& b=*arena->bridge;
            const int dx=2688-shaft.x();
            shaft.step({(dx>1)-(dx< -1),0,false,false,b.gauge && b.head.state==2 && !(t%30)});
            copy.animate(t+1340,shaft.wave(),shaft.shaft_phase());
            const auto actors=shaft.actors(atlas);
            auto view=shaft.camera(400,224,false);
            if (view.x+400>2816 || view.y!=448)
                throw std::runtime_error("bridge widescreen camera bounds");
            if (t==520 || t==900) {
                auto pixels=render(copy,view,400,224,actors);
                if (std::all_of(pixels.begin(),pixels.end(),[](auto v){return v==0;}))
                    throw std::runtime_error("empty bridge frame");
            }
        }
        if (shaft.dying() || !arena->reward.done || !arena->gauge.done || arena->damage.health>=0)
            throw std::runtime_error("bridge fight and reward");
    }
    {
        auto copy=world;
        for (auto& e:copy.events) if (e.type==Type::start) { e.x=3250; e.y=408; }
        const auto watcher=std::find_if(copy.events.begin(),copy.events.end(),[](const Event& e){
            return e.family==Family::courtyard && e.behavior==0x21;
        });
        if (watcher==copy.events.end() || watcher->changes[1].size()!=36)
            throw std::runtime_error("missing courtyard tile script");
        auto check_tiles=[&](unsigned pass) {
            for (const auto& c:watcher->changes[pass]) {
                const auto& tile=copy.background.at(c.index);
                if (tile.pattern!=c.tile.pattern || tile.palette!=c.tile.palette ||
                    copy.terrain.at(c.index).material!=c.terrain.material)
                    throw std::runtime_error("courtyard tile script");
            }
        };
        // Exercise overlapping activation windows without moving the actual
        // map. A second, lower boss comes into range during the approach.
        {
            auto adjacent=copy;
            auto bridge=std::find_if(adjacent.events.begin(),adjacent.events.end(),[](const Event& e){
                return e.family==Family::bridge && e.behavior==0x24;
            });
            if (bridge==adjacent.events.end()) throw std::runtime_error("missing bridge boss");
            bridge->x=3550; bridge->y=450;
            bridge->scroll_start=3418; bridge->scroll_end=3674;
            Play approach(adjacent);
            const auto* first=approach.active_arena();
            if (!first || first->bridge) throw std::runtime_error("wrong initial arena");
            for (int t=0;t<250;++t) {
                approach.step({1});
                if (approach.active_arena()!=first) throw std::runtime_error("arena replaced");
            }
            const auto& areas=approach.encounters_by_area();
            if (areas.size()!=2 || !first->boss.state || !areas.back().bridge ||
                areas.back().bridge->head.state)
                throw std::runtime_error("neighboring boss activation");
            approach.actors(atlas);
        }
        Play fight(copy);
        Hud panel(atlas,copy);
        bool saw_shot=false,entered=false;
        for (unsigned t=0;t<2400 && !fight.dying();++t) {
            fight.step({fight.x()<3970 ? 1 : 0});
            copy.animate(t,fight.wave());
            panel.step(atlas,fight.stats(),t);
            auto actors=fight.actors(atlas);
            auto view=fight.camera(400,224,false);
            const auto hud_start=actors.size();
            panel.append(actors,atlas,fight.stats(),view,fight.active_arena());
            const auto a=fight.active_arena();
            if (!a) throw std::runtime_error("courtyard activation");
            check_tiles(a->locked);
            if (a->locked && a->origin!=3840) throw std::runtime_error("courtyard lock");
            if (a->gauge.started && !a->gauge.done) {
                if (actors.at(hud_start).x-view.x!=int(view.width)-256+a->gauge.x ||
                    actors.at(hud_start).frame.width!=32 || actors.at(hud_start).frame.height!=96)
                    throw std::runtime_error("widescreen gauge placement");
                if (!entered) render(copy,view,400,224,actors);
            }
            entered|=a->boss.gauge;
            saw_shot|=!a->shots.empty();
            if (entered && saw_shot && fight.stats().health<92) break;
        }
        if (!entered || !saw_shot || fight.stats().health>=92)
            throw std::runtime_error("courtyard fight");
        // Controlled inventory. Only movement and crash input after spawn.
        for (int item:{1,3,4,6,8}) {
            Stats initial;
            initial.item=item; initial.hearts=99;
            Play attempt(copy,initial);
            int cue=0;
            for (int t=0;t<5500 && !attempt.dying();++t) {
                const auto& a=*attempt.active_arena();
                if (a.reward.done) break;
                const int target=a.boss.gauge ? 3968 : 3970;
                const int dx=target-attempt.x();
                attempt.step({(dx>1)-(dx< -1),0,false,false,a.boss.gauge && a.boss.state<5 && t%30==0});
                attempt.actors(atlas);
                if (int(attempt.score())!=cue && int(attempt.score())!=++cue)
                    throw std::runtime_error("courtyard cue order");
            }
            const auto& a=*attempt.active_arena();
            if (cue!=4 || attempt.dying() || a.damage.health>=0 || !a.gauge.done || !a.reward.done)
                throw std::runtime_error("courtyard defeat and reward");
        }
        Play restart(copy);
        check_tiles(0);
    }
    {
        auto copy=world;
        copy.events.erase(std::remove_if(copy.events.begin(),copy.events.end(),[](const Event& e) {
            return e.type!=Type::start && e.behavior!=0x2b && e.behavior!=0x29;
        }),copy.events.end());
        for (auto& e:copy.events) if (e.type==Type::start) { e.x=1352; e.y=352; }
        Play ride(copy);
        int touches=0,broken=0,carried=0,prior=0,older=0;
        for (int t=0;t<305;++t) {
            const int before=ride.x(),feet=ride.feet(),top=ride.camera(400,224,false).y;
            ride.step({t<47 ? 1 : 0,0,t<4 || (t>=75 && t<200 && (t-75)%60<4)});
            const auto actors=ride.actors(atlas);
            if (actors.empty() || (t<75 && actors.back().flip_priority) ||
                (ride.feet()==656 && !actors.back().flip_priority))
                throw std::runtime_error("incorrect priority during raft descent");
            const int next=ride.camera(400,224,false).y;
            if (ride.feet()>next+224 || next-top>std::max(2,ride.feet()-feet) || top-next>2)
                throw std::runtime_error("camera lost the player or jumped during raft descent");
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
    {
        auto copy=world;
        for (auto& e:copy.events) if (e.type==Type::start) { e.x=1200; e.y=640; }
        Play lower(copy);
        auto segments=[&](const Play& game) {
            int count=0;
            for (const auto& actor:game.actors(atlas))
                for (Word n=chain_base;n<=chain_base+4;n++) if (&actor.frame==&atlas.at(n)) ++count;
            return count;
        };
        if (segments(lower)!=8) throw std::runtime_error("missing lower town segments");
        for (int i=0;i<70;i++) lower.step({});
        auto pixels=render(copy,lower.camera(400,224,false),400,224,lower.actors(atlas));
        std::ofstream out("chain.ppm",std::ios::binary);
        out<<"P6\n400 224\n255\n";
        out.write(reinterpret_cast<char*>(pixels.data()),pixels.size());
        bool bouncing=false,wobbling=false;
        for (int t=0;t<1500;++t) {
            const int phase=t%58;
            lower.step({lower.on_ground() && lower.x()>1180 ? -1 : 0,0,phase<4,phase>=9 && phase<13});
            for (const auto& o:lower.entities()) if (o.role==Role::chain_shot) {
                bouncing|=o.kind==0x3a;
                wobbling|=o.kind==0x3b;
            }
        }
        if (!bouncing || !wobbling || segments(lower) || lower.stats().score<30 || !lower.stats().health)
            throw std::runtime_error("lower town fight failed");
        Play restarted(copy);
        if (segments(restarted)!=8) throw std::runtime_error("lower town restart failed");
    }
    {
        auto copy=world;
        for (auto& e:copy.events) if (e.type==Type::start) { e.x=1504; e.y=352; }
        Play middle(copy);
        bool expanded=false,hit=false,falling=false,bubbles=false;
        for (int t=0;t<320;++t) {
            middle.step({0,0,false,t>40 && t%32<4});
            for (const auto& a:middle.actors(atlas)) {
                for (Word n=head_base;n<head_base+6;++n) if (&a.frame==&atlas.at(n)) {
                    expanded|=std::abs(a.x-1536)>32;
                    hit|=a.attribute==0x86;
                    falling|=a.y>384;
                    if (t>280) throw std::runtime_error("flying head did not clear");
                }
            }
            for (const auto& e:middle.entities()) bubbles|=e.role==Role::bubble;
            if (t!=40) continue;
            auto pixels=render(copy,middle.camera(400,224,false),400,224,middle.actors(atlas));
            std::ofstream out("head.ppm",std::ios::binary);
            out<<"P6\n400 224\n255\n";
            out.write(reinterpret_cast<char*>(pixels.data()),pixels.size());
        }
        if (!expanded || !hit || !falling || !bubbles)
            throw std::runtime_error("incomplete flying head combat sequence");
    }
    int records=0,stairs=0;
    for (const auto& e : world.events) {
        if (e.type==Type::stair) ++stairs;
        else if (e.type!=Type::start) ++records;
    }
    if (!poses || records!=136 || stairs!=7) throw std::runtime_error("incomplete assets");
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
    Play p(world,Stats::new_run(),Play::StageOpening{});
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
        // Let an incoming barrel descend into whip range before approaching.
        if (p.on_ground() && pad.horizontal>0 && p.x()<2048) {
            for (const auto& o:p.entities()) if (o.role==Role::block && o.block.state==3 &&
                o.x()>x && o.x()-x<104 && o.y()<y && o.y()>y-112) {
                pad.horizontal=0;
                pad.attack=o.vy>0 && o.y()>y-84 && !p.current_whip().active;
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
        ++ticks;
        world.animate(p.elapsed(),p.wave());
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
