#pragma once
#include "rules.hpp"

namespace singular {
struct BridgePart {
    int px=0,py=0,vx=0,vy=0;
    Sequence pose{};
    unsigned attr=0,hit=0,w=0,h=0,state=0;
    bool left=false,behind=false,burst=false;
    void layer(unsigned mask,unsigned head_state,bool flash);
    void fall();
    bool past_edge() const;
    void spark(const BridgePart&,Word& random);
    void projectile(unsigned index,bool facing);
};
struct BridgeBoss {
    BridgePart head;
    std::array<BridgePart,22> parts{};
    struct Speed { int x=0,y=0; };
    std::array<Speed,192> history{};
    unsigned cursor=0,phase=0,mode=0,mask=0,side=0,count=0,thrown=0,fade=0;
    std::uint8_t frames=0,picks=0,angle=0;
    bool gauge=false,spawned=false;
    std::uint8_t sound=0;
    enum Action { none,shot,spark,reward };
    Action step(int player_px,int player_py,bool killed,bool flash,Word& random,bool skip=false);
    void start();
    void segment(unsigned index,bool flash);
};
}
