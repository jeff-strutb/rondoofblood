#include "footing.hpp"
extern "C" {
#include "data/player_data.h"
}
#include <algorithm>
namespace singular {
Word Footing::tile(int x,int y) const {
    if (unsigned(x)>=world.width*8 || unsigned(y)>=world.height*8) return 0;
    return world.terrain[world.index(x,y)].attribute;
}

bool Footing::can_land_on_mark(int x,int feet,int camera_y) const {
    const int y=feet-22;
    if (unsigned(x)>=world.width*8 || unsigned(y)>=world.height*8) return false;
    const auto rows=world.terrain[world.index(x,y)].rows_left;
    // Both original marked-floor probes skip the first sixteen pixels.
    return rows ? rows<=26 : y-camera_y>=16;
}

bool Footing::stair_drop(int x,int feet,int camera_y) const {
    const int y=feet-22;
    if (unsigned(x)>=world.width*8 || unsigned(y)>=world.height*8) return false;
    const auto index=world.index(x,y);
    const auto rows=world.terrain[index].rows_left;
    if (!rows) {
        if (unsigned(y-camera_y)>=0xb0) return false;
        for (int reach=24;y+reach<camera_y+256;reach+=8) {
            if (tile(x,y+reach)&1)
                return reach!=24 && !(tile(x,y+reach-8)&5);
        }
        return false;
    }
    if (rows<=6) return false; // player centre at or below source Y 0xb0
    for (Word offset=3;offset<rows;++offset) {
        const auto cell=index+offset*world.width;
        if (world.terrain[cell].attribute&1)
            return offset!=3 && !(world.terrain[cell-world.width].attribute&5);
    }
    const auto& last=world.terrain[index+(rows-1)*world.width];
    return last.drop_end==DropEnd::clear ||
           (last.drop_end==DropEnd::check_last_tile && !(last.attribute&5));
}

int Footing::floor(int x,int feet,bool left,bool check_above) const {
    for (int i=0;i<3;++i) {
        int at=x+player_data.column_offsets[i*2+left];
        Word hit=tile(at,feet)&0x81;
        if (!hit || (i && (hit&0x80))) continue;
        if (check_above && (tile(at,feet-8)&0x81)==1) return -1;
        return feet&7;
    }
    return -1;
}

int Footing::wall(int x,int feet,bool left,Posture posture) const {
    if (side==(left ? -1 : 1)) return wall_depth;
    const int at=x+player_data.wall_reach[left];
    const int first=posture==Posture::airborne ? 5 : posture==Posture::crouching ? 3 : 0;
    for (int i=first;i<6;++i)
        if (tile(at,feet-22+player_data.wall_lifts[i])&2) return at&7;
    return -1;
}

void Footing::move(int& px,int& py,int vx,int vy,bool left_facing,bool jumping,bool falling) const {
    // Follow mode corrects floor penetration before the horizontal move.
    py=std::max(22*256,py+vy);
    if (vy>0) py-=std::max(0,floor(px/256,py/256,left_facing))*256;
    const int feet=py/256;
    if (!vx) return;
    const bool left=vx<0;
    const auto posture=jumping || falling ? Posture::airborne : Posture::standing;
    // Wall correction snaps the player to a whole screen pixel. The
    // fractional part of the logical scroll remains in world coordinates.
    const int x=(px-scroll_fraction)/256;
    const int depth=wall(x,feet,left,posture);
    if (depth<0) px+=vx;
    else if (!jumping) {
        int pushed=x+(left ? 7-depth : -depth);
        px=(wall(pushed,feet,!left,posture)<0 ? pushed : x)*256+scroll_fraction;
    }
    // Apply the edge limits once, at the outer bounds of the world.
    int bounded=std::clamp(px,16*256,(int(world.width*8)-16)*256);
    px=bounded;
}
int Footing::drift(bool left) const { return player_data.fall_drift_speeds[left]; }
}
