#include "hud.hpp"
#include "play.hpp"
#include <fstream>
#include <algorithm>
#include <stdexcept>
using namespace singular;

void check(bool ok, const char* error) {
    if (!ok) throw std::runtime_error(error);
}
int main() {
    std::ifstream file("stage1.world",std::ios::binary), images("player.atlas",std::ios::binary);
    const Atlas atlas(images);
    World world=World::read(file);
    // Exercise each crash against the active street population, including
    // the slow-mode target search and hits on scenery and enemies.
    for (int item=0;item<=8;++item) {
        auto street=world;
        Stats initial;
        initial.item=item; initial.hearts=99;
        Play fight(street,initial);
        Hud hud(atlas,street);
        for (int t=0;t<540;++t) {
            fight.step({0,0,false,false,t==0});
            street.animate(t+1,fight.wave());
            hud.step(atlas,fight.stats(),t+1);
            auto actors=fight.actors(atlas);
            if (t==35 || t==89 || t==150) {
                const auto view=fight.camera(400,224,false);
                auto overview=render(street,fight.camera(400,224,true),400,224,actors);
                hud.append(actors,atlas,fight.stats(),view);
                auto pixels=render(street,view,400,224,actors);
                check(overview.size()==pixels.size(),"crash overview");
                std::ofstream out("crash-"+std::to_string(item)+"-"+std::to_string(t)+".ppm",std::ios::binary);
                out<<"P6\n400 224\n255\n";
                out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
            }
        }
        check(!fight.slowed(),"time did not resume");
    }
    {
        auto street=world;
        Stats initial;
        initial.item=2;
        initial.first_use=true;
        Play throwing(street,initial);
        // Leave room for the descending arc to reach the first street light.
        for (int i=0;i<26;++i) throwing.step({1,0});
        bool hit=false,visible=false;
        for (int t=0;t<90;++t) {
            throwing.step({0,t==0 ? -1 : 0,false,t==0});
            check(throwing.stats().hearts==4 && !throwing.stats().first_use,"arcing throw cost or first use");
            check(!throwing.current_whip().active,"whip during throw");
            auto actors=throwing.actors(atlas);
            for (const auto& a:actors) if (a.palette==&atlas.projectile_palettes[0] && !visible) {
                check(t==8,"arcing throw release timing");
                visible=true;
                for (bool overview:{true,false}) {
                    auto view=throwing.camera(400,224,overview);
                    auto pixels=render(street,view,400,224,actors);
                    std::vector<Actor> others;
                    for (const auto& actor:actors)
                        if (actor.palette!=&atlas.projectile_palettes[0]) others.push_back(actor);
                    check(pixels!=render(street,view,400,224,others),"arcing throw invisible");
                }
            }
            for (const auto& e:throwing.entities()) if (e.id==103 && e.role==Role::drop) hit=true;
        }
        check(visible && hit,"arcing throw did not break the street light");
    }
    Play p(world);
    auto count=[&](Role role, Word id){
        return std::count_if(p.entities().begin(),p.entities().end(),
            [&](const auto& e){return e.id==id && e.role==role;});
    };
    auto save=[&](const char* name){
        auto pixels=render(world,p.camera(400,224,false),400,224,p.actors(atlas));
        std::ofstream out(name,std::ios::binary);
        out<<"P6\n400 224\n255\n";
        out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
    };
    check(count(Role::walker,104)==1 && count(Role::breakable,103)==1,"opening population");
    for (int i=0;i<66;++i) p.step({1,0});
    check(p.x()==113,"attack position");
    p.step({0,0,false,true});
    for (int i=1;i<11;++i) p.step({});
    check(count(Role::breakable,103)==1,"early hit");
    p.step({});
    check(count(Role::breakable,103)==0 && count(Role::drop,103)==1,"missing heart");
    for (int i=0;i<4;++i) p.step({});
    save("strike.ppm");
    for (int i=0;i<12;++i) p.step({});
    check(count(Role::drop,103)==1 && count(Role::debris,103)==1,"duplicate drop");
    for(int i=0;i<3;++i) p.step({1,0,true});
    for (int i=0;i<49;++i) p.step({1,0});
    check(p.x()==175 && count(Role::drop,103)==1 && p.stats().hearts==10,"early pickup");
    p.step({1,0});
    check(p.stats().hearts==11 && !count(Role::drop,103),"pickup did not resolve after overlap");
    check(!count(Role::debris,103),"street burst did not finish");
    save("pickup.ppm");
    bool reacted=false;
    for (int i=0;i<400;++i) {
        p.step({0,0,false,i%24==0});
        if (i==179) check(count(Role::walker,104)==1 && !reacted,"premature walker hit");
        for (const auto& e:p.entities())
            if (e.id==104 && e.role==Role::walker && e.walker.state==6) reacted=true;
    }
    check(reacted,"walker skipped hit reaction");
    check(p.stats().health==0x5c && !count(Role::walker,104),"walker not defeated");
    for (int i=0;i<60;++i) {
        auto view=p.camera(400,224,i%2);
        render(world,view,400,224,p.actors(atlas));
        p.step({});
    }
    check(!count(Role::breakable,103) && !count(Role::walker,104),"zoom respawn");
    for (int i=0;i<200;++i) p.step({1,0});
    check(p.x()>365,"did not leave pickup range");
    for (int i=0;i<240;++i) p.step({-1,0,i>=136 && i<=138});
    check(p.x()<180,"did not return to pickup");
    check(!count(Role::breakable,103) && !count(Role::drop,103) &&
          p.stats().hearts==11,"consumed object returned");
    // A lethal walker hit must finish the leap and dissolve before charging
    // stock. A last life cannot silently give the player another run.
    for (int stock:{0,1,3}) {
        auto street=world;
        auto initial=Stats::new_run();
        initial.health=1; initial.stock=stock; initial.score=1234;
        Play dying(street,initial);
        for (int t=0;t<1800 && !dying.dying();++t) dying.step({});
        check(dying.dying() && !dying.stats().health,"missing lethal contact");
        int lost=0,frames=0;
        while (!dying.restart_due() && !dying.game_over() && frames<450) {
            dying.step({1,1,true,true,true});
            ++frames;
            if (!lost && dying.stats().stock!=stock) lost=frames;
            auto actors=dying.actors(atlas);
            if (frames==104 && stock==1) {
                auto pixels=render(street,dying.camera(400,224,false),400,224,actors);
                std::ofstream out("death.ppm",std::ios::binary);
                out<<"P6\n400 224\n255\n";
                out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
            }
        }
        check(dying.game_over()==!stock && dying.restart_due()==bool(stock),"life outcome");
        if (stock) {
            check(lost>200 && frames==lost+96,"life deducted early or wrong wait");
            const auto next=dying.next_life();
            check(next.health==92 && next.hearts==10 && next.score==1234 &&
                  next.stock==stock-1 && !next.item,"next life counters");
        }
    }
    for (int stock:{0,1}) {
        World pit(64,28);
        pit.events.push_back({1,Type::start,100,200,1,1,0,0});
        for (int x=0;x<16;++x) pit.terrain[25*64+x].attribute=3;
        Stats initial; initial.stock=stock;
        Play fall(pit,initial);
        for (int t=0;t<240 && !fall.dying();++t) fall.step({1,0});
        check(fall.dying() && fall.feet()-22>=255,"fall did not reach world bottom");
        for (int t=1;t<=194;++t) {
            fall.step({});
            check(!fall.pose(),"off-map fall showed the leap");
            check(fall.stats().stock==(t<98 ? stock : 0),"fall stock timing");
            check(fall.game_over()==(!stock && t==194),"last fall wait");
            check(fall.restart_due()==(stock && t==194),"fall restart wait");
        }
    }
    Play idle(world);
    for (int i=0;i<1800 && idle.stats().health==0x5c;++i) idle.step({});
    check(idle.stats().health==0x5c-14,"unexpected contact damage");
}
