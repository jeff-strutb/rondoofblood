#pragma once
#include "rules.hpp"

namespace singular {
struct Entity;
unsigned moveWithProbes(Entity&,const World&,unsigned probe,bool stop);
struct Block {
    unsigned state=0,remaining=0,bounces=0;
    bool hit=false;
    Sequence pose;
    bool tick(Entity&,const World&,const Entity* parent);
};
struct Walker {
    unsigned state=0, phase=0, clock=0, side=0, wait=0, throws=0;
    int dx=0,dy=0,half_w=10,half_h=24;
    bool hit=false,left=false;
    Sequence pose;
    enum Action { none, follow, burst, clear, conceal, emerge };
    Action tick(Entity&,const World&,int player_x,int player_y,int scroll_x,int scroll_y,bool free_slot);
    void debris(Entity&) const;
};
}
