#pragma once
#include "world.hpp"
namespace singular {
enum class Posture { standing, crouching, airborne };
struct Footing {
    const World& world;
    int side=0,wall_depth=0,scroll_fraction=0;
    bool can_land_on_mark(int x,int feet,int camera_y) const;
    bool stair_drop(int x,int feet,int camera_y) const;
    // Returns penetration depth in pixels, or -1 when clear.
    int floor(int x,int feet,bool left,bool check_above=true) const;
    int wall(int x,int feet,bool left,Posture posture) const;
    void move(int& px,int& py,int vx,int vy,bool left_facing,bool jumping,bool falling) const;
    int drift(bool left) const;
    Word tile(int x,int y) const;
};
}
