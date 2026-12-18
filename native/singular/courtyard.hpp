#pragma once
#include "rules.hpp"
namespace singular {
struct CourtyardBoss;
struct Claw {
    int px=0,py=0,dx=0,dy=0;
    bool active=false,aimed=false,touched=false;
    bool step(const CourtyardBoss&,unsigned index,int& x,int& y,int& vx,int& vy);
};
struct CourtShot {
    unsigned kind;
    int px,py;
    bool left;
    int vx=0,vy=0;
    unsigned state=0,frames=0;
    Sequence pose{};
    bool alive=true;
    bool dangerous() const { return kind==0x28 || (kind==0x25 && state<3); }
    bool step(int player,Word& random);
};
// The arena origin stays fixed after the player's approach. Positions use
// signed 8.8 pixel offsets from that origin, including the offscreen leap.
struct CourtyardBoss {
    int px=0,py=64*256,vx=0,vy=0;
    unsigned state=0,phase=0,count=0,fade=0,attribute=0;
    std::uint8_t frames=0,attacks=0;
    bool left=false,outside=false,hittable=false,touch=true,gauge=false;
    Sequence pose;
    std::uint8_t sound=0;
    enum Action { none, bounce, runner, debris, reward };
    int piece=0;
    Action step(int player,bool locked,bool killed,Word& random);
};
}
