#pragma once
#include "world.hpp"

struct FrameListData;
namespace singular {
struct DropRoll {
    std::array<std::uint8_t,13> slots{};
    unsigned index(int x,int player,unsigned animation,unsigned timer) const;
};
struct Buttons {
    unsigned history=0,current=0;
    unsigned read(unsigned held);
};
struct Animation {
    unsigned number=0, frame=0, timer=0, step=0;
    void start(unsigned animation);
    void tick();
private:
    void read();
};
struct ChainPath {
    struct Speed { int vx,vy; };
    std::array<Speed,64> history{};
    unsigned angle=0,speed=0;
};
struct Projectile {
    unsigned kind=0,state=0,count=0,trail=0;
    int anchor=0,speed=0;
    bool marked=false;
    int px=0,py=0,vx=0,vy=0;
    unsigned animation=0,step=0,timer=0,frame=0,box=0;
    bool left=false,armed=false,deflected=false;
    void read_step();
    void animate();
    void begin(unsigned number);
    bool returning(int x,int y,int dy,int facing,unsigned attack_step,bool hurt,
                   int scroll_x,int scroll_y,Projectile* trails);
    bool chain(unsigned slot,ChainPath&,Projectile* first,int x,int y,int facing,
               unsigned attack_step,bool hurt,int scroll_x,int scroll_y);
    bool volley(unsigned slot,int x,int y,int facing,unsigned attack_step,bool hurt,
             int scroll_x,int scroll_y);
    bool struck=false;
    unsigned bounce_timer=0;
    std::uint8_t sound=0;
    bool flask(const World&,int x,int y,int facing,unsigned attack_step,bool hurt,
               int scroll_y,Projectile* next);
    bool tick_trail(int facing);
    bool tick(int x,int y,int facing,unsigned attack_step,bool hurt,bool deflected,
              int scroll_x,int scroll_y);
};
enum class SlowMode { normal, watch, strong };
bool skip_object(SlowMode mode,unsigned kind,unsigned wave,Family family=Family::town);
struct Stopwatch {
    std::array<Projectile,12> pieces{};
    bool active=false,crash=false;
    struct Target { int x,y; };
    void update(unsigned start,Target target);
    SlowMode mode() const { return !active ? SlowMode::normal : crash ? SlowMode::strong : SlowMode::watch; }
    bool skips(unsigned kind,unsigned wave,Family family=Family::town) const;
};
struct Spark {
    int x=0,y=0;
    unsigned frame=0,step=0,timer=0;
    void tick(bool hit,int ox,int oy,int wx,int wy);
};
struct Whip {
    int ox=0,oy=0,wx=0,wy=0;
    unsigned frame=0,step=0,timer=0,attribute=0,count=0,box=0;
    bool active=false,charged=false,extended=false,struck=false,pending=false;
    void tick(unsigned state,int swing,int facing,unsigned pressed,Animation& attack);
};
struct Air {
    int vx=0, vy=0, facing=1;
    unsigned kind=0;
    bool turned=false;
    Animation pose;
    void start(int direction,int facing);
    void control(int direction,bool jump,bool attacking);
    void gravity();
    bool backflip();
};
int walking_speed(int facing);
int backstep_speed(int facing);
int ledge_nudge(bool high,int facing);
unsigned aim(int dx,int dy);
int scaled_sine(unsigned phase,int scale);
Word advance_random(Word& state);
struct SpawnerState {
    bool initialized=false;
    unsigned wait=0;
    int tick(int speed,unsigned occupied,Word& random);
};
struct Sequence {
    unsigned frame=0, timer=0, step=0;
    enum Result { held, changed, ended };
    Result tick(unsigned list);
    Result play(const FrameListData* list);
};
struct Light {
    unsigned kind=0, state=0, immunity=0;
    unsigned piece_kind=0;
    int piece_y=0;
    bool marked=false;
    Sequence pose;
    int tick(unsigned hit,unsigned argument,unsigned flags,unsigned occupied,Family family=Family::town);
};
}
