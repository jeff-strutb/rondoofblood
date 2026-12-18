#pragma once
#include "rules.hpp"

namespace singular {
struct Entity;
unsigned moveWithProbes(Entity&,const World&,unsigned probe,bool stop);
struct PlatformPush {
    bool top=false;
    int depth=0,speed=0,side=0,wall=0,vertical=0,fraction=0;
};
struct RaftMotion {
    unsigned angle=0,bob=0,pieces=0;
    bool touching=false,carrying=false;
    enum Action { idle,shed,breakup };
    Action step(Entity&,PlatformPush&,int x,int y,int vx,int vy,bool column,bool scrolling,bool available);
};
struct EnemyHit {
    unsigned immunity=0,pause=0,flash=0,pending=0;
    int health=0;
    std::uint8_t sound=0;
    bool apply(unsigned kind,Family family=Family::town);
    void finish(unsigned hit);
};
struct Serpent {
    unsigned state=0,phase=0,clock=0,next=0,moves=0,side=0,remaining=0,drip=0;
    int dx=0,dy=0,w=0,h=0,base_x=0,base_y=0;
    EnemyHit damage;
    bool dead=false;
    Sequence head,base;
    enum Action { none, launch, splash, clear };
    Action tick(Entity&,int distance,Word& random,unsigned wave);
};
struct Flight {
    EnemyHit damage;
    bool process_hit(Entity&);
    bool left=false;
    unsigned angle=0;
    Sequence pose;
    void tick(Entity&,int camera,int limit,int player_x,int player_y,bool facing_left);
};
struct FlightSource {
    bool loaded=false;
    unsigned wait=0;
    bool tick(bool occupied,bool free_slot);
};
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
    EnemyHit damage;
    unsigned place=0,touch=2,value=16;
    Action big(Entity&,const World&,int player,int speed,int camera,bool faces_left,bool airborne,bool attacking,bool down);
    void debris(Entity&) const;
};
}
