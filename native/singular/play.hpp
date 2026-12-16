#pragma once
#include "render.hpp"
#include "activation.hpp"
#include "walker.hpp"
#include <optional>

namespace singular {
struct Input { int horizontal = 0, vertical = 0; bool jump = false, attack = false; };
struct Stair {
    int state=0,phase=0,reach=0,turn=0,vx=0,vy=0;
    bool latched=false;
    bool land(const World&,int& px,int& py,int facing,unsigned held,bool striking,Animation&);
    bool start(const World&,int x,int feet,int facing,unsigned held,Animation&);
    bool step(const World&,int& px,int& py,int& facing,unsigned held,Animation&,unsigned pressed=0);
};
enum class Role { head, bubble, segment, chain_shot, raft, flotsam, remains, puff, serpent, spit, flyer, masonry, rubble, decoration, breakable, drop, walker, guard, block, debris, fragment };
struct Hurt {
    bool active=false,right=false,falling=false;
    int hit=2,previous=0,before=0,phase=0,remaining=0,vx=0,vy=0;
    void start(int state,int substate,bool from_left,int kind=2);
    std::optional<Stair> step(const World&,int& px,int& py,int facing,Animation&,
                              unsigned held=0,int scroll_y=0);
};
struct Stats;
struct Pickup {
    Sequence sparkle{};
    unsigned picture=0;
    unsigned state=0,frame=0,timer=0;
    std::uint16_t angle=0;
    bool taken=false;
    bool tick(Entity&,const World&,int scroll_y,Stats& stats,int player_px,int player_py,bool left);
    void overlap(Entity&,int x,int y,int half_w,int half_h,int scroll_x,int scroll_y);
};
struct Entity {
    Role role;
    Word id, kind, argument, bank;
    int px, py, vx=0, vy=0, age=0, delay=0;
    RaftMotion raft{};
    Serpent serpent{};
    Flight flight{};
    Block block{};
    int slot=-1;
    Light light{};
    Walker walker{};
    unsigned flags=0;
    Pickup pickup{};
    Sequence debris{};
    unsigned breaks=0,immunity=0;
    int rest_x=0,rest_y=0,effect_top=0;
    bool flip_priority=false;
    bool step_secret(int player_x,int player_y,unsigned pressed);
    bool step_remains(const World&);
    void start_plank(int index,int origin_y);
    bool step_plank();
    bool step_chain_shot(const World&,Word& random);
    bool step_spit(const World&);
    void animate_picture(Word& random);
    bool step_debris();
    void step_fragment();
    int x() const { return px/256; }
    int y() const { return py/256; }
};
struct Mote {
    int px,py,vx=0,vy=0,drift=0;
    unsigned swing=0,angle=0,life=0;
    unsigned order=0;
    bool fading=false;
    Sequence pose;
    bool step(int left,int top,int camera_speed,bool rising);
};
struct MoteSource {
    const Event* source;
    unsigned timer=0,point=0;
    std::vector<Mote> particles;
    bool emit(Word& random,int left,bool available);
    void update(Word& random,int before,int now);
};
struct FlyingHead {
    int x,y,step=1,radius=8192,height=4096,growth=0;
    unsigned state=0,phase=0,saved=0,angle=0xc000,remaining=0;
    struct Effects {
        bool drip=false,splash=false;
        int x=0,y=0,dx=0,sx=0,sy=0;
    };
    Effects update(Entity&,int player_x,int player_y,bool attack,Word& random,unsigned wave,unsigned free);
};
struct Chain {
    std::array<Entity,8> parts{};
    std::array<unsigned,8> angles{};
    std::array<int,8> swing{};
    unsigned phase=0,remains=0,origin=0;
    bool dying=false;
    Chain(const Event&,int player_x);
    Word step(unsigned wave,bool loose,bool pool);
};
struct Stats {
    void add_points(int);
    int health=0x5c, hearts=5, score=0, item=0, score_add=0, stock=3;
    bool first_use=false,extra_life=false;
    unsigned potion=0;
    unsigned potion_tick(Word wave,int& recovery);
};
class Play {
public:
    explicit Play(World&);
    void step(Input);
    int x() const { return px / 256; }
    int feet() const { return py / 256; }
    struct Kinematics { int x,y,vx,vy; };
    Kinematics kinematics() const { return {px,py,vx,vy}; }
    int pose() const;
    const Whip& current_whip() const { return whip; }
    std::vector<Actor> actors(const Atlas&) const;
    const Stats& stats() const { return counters; }
    const std::vector<Entity>& entities() const { return objects; }
    bool facing_left() const { return facing < 0; }
    bool thrown() const { return hurt.active && hurt.phase==7; }
    bool climbing() const { return stair.has_value(); }
    bool on_ground() const { return grounded; }
    View camera(Word width, Word height, bool overview) const;
    Word wave() const { return water_phase; }
private:
    World& world;
    Activation activation;
    std::vector<Entity> objects;
    std::vector<Chain> chains;
    std::vector<MoteSource> motes;
    struct HeadEncounter { FlyingHead motion; Entity body; };
    std::vector<HeadEncounter> heads;
    void update_heads(unsigned& loose);
    std::vector<const Event*> foreground;
    bool behind_scenery(int x,int y) const;
    struct Spawner { const Event* source; SpawnerState state; };
    std::vector<Spawner> spawners;
    struct Emitter { const Event* source; FlightSource state; };
    std::vector<Emitter> emitters;
    PlatformPush platform;
    Stats counters;
    Hurt hurt;
    int pending_kind=0,hitter_x=0;
    Word palette_script=0,palette_start=0;
    int swing=-1, recovery=0, pending_damage=0, pending_time=0;
    Buttons buttons;
    bool secret_pad=false;
    Air air;
    Animation motion,attack;
    Word tick=0,random=0;
    void encounters(int previous_scroll,bool scrolling=false);
    void update_chains(unsigned& loose);
    void contact(const Entity&);
    Word enemy_drop(const Entity&,int camera,Word kind);
    bool strikes(const Entity&);
    unsigned attack_hit(const Entity&);
    Spark spark;
    Whip whip;
    int px = 0, py = 0, vx = 0, vy = 0, facing = 1;
    int scroll_x = 0, scroll_y = 0, scroll_fixed=0;
    bool grounded = true, jumping = false;
    const Event* water=nullptr;
    Word water_phase=15;
    std::optional<Stair> stair;
    int landing_lock=0,fall_delay=0,forced_down=0;
    enum class Crouch { none, lowering, down, rising, landed };
    Crouch crouch=Crouch::none;
    unsigned pressed=0;
    bool looking=false;
    void move(Input);
};
}
