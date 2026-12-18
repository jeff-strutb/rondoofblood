#include "music.hpp"
#include <fstream>
#include <stdexcept>
#include <cstdio>
#include <iostream>

using namespace singular;
int main() {
    std::ifstream source("stage1.world",std::ios::binary);
    auto world=World::read(source);
    for (auto& e:world.events) if (e.type==Type::start) { e.x=1940; e.y=656; }
    Stats inventory;
    inventory.item=4; inventory.hearts=99;
    Play run(world,inventory);
    constexpr auto file="test-score.pcm";
    int change[5]={};
    int frame=0,index=0;
    {
        Music music(true,file);
        for (;frame<8400;++frame) {
            if (frame<1340)
                run.step({run.x()<2151 || frame>=969 ? 1 : 0,0,frame>=981 && frame<1009});
            else {
                const auto& a=*run.active_arena();
                const auto& b=*a.bridge;
                const int dx=2688-run.x();
                run.step({(dx>1)-(dx< -1),0,false,false,b.gauge && b.head.state==2 && !((frame-1340)%30)});
            }
            if (int(run.score())!=index) {
                if (int(run.score())!=++index) throw std::runtime_error("bridge cue order");
                change[index]=frame;
            }
            music.step(run);
            if (index==4 && frame>=change[4]+200) break;
        }
    }
    if (index!=4) throw std::runtime_error("missing bridge music");
    std::ifstream pcm(file,std::ios::binary);
    for (int cue:{0,1,3,4}) {
        // Leave enough time for the outgoing CD audio to reach silence.
        int first=change[cue]+((cue==1 || cue==4) ? 151 : 0);
        int last=cue==4 ? frame : change[cue+1];
        pcm.seekg(first*800*4);
        int peak=0;
        for (int i=first;i<last;++i) {
            std::int16_t block[1600];
            if (!pcm.read(reinterpret_cast<char*>(block),sizeof block)) throw std::runtime_error("short mix");
            for (int value:block) peak=std::max(peak,std::abs(value));
        }
        std::cout<<"cue "<<cue<<" at "<<change[cue]<<" peak "<<peak<<std::endl;
        if (!peak) throw std::runtime_error("silent cue");
    }
    pcm.close();
    std::remove(file);
}
