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
    check(p.x()==175 && count(Role::drop,103)==1 && p.stats().hearts==5,"early pickup");
    p.step({1,0});
    check(p.stats().hearts==6 && !count(Role::drop,103),"pickup did not resolve after overlap");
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
          p.stats().hearts==6,"consumed object returned");
    Play idle(world);
    for (int i=0;i<1800 && idle.stats().health==0x5c;++i) idle.step({});
    check(idle.stats().health==0x5c-14,"unexpected contact damage");
}
