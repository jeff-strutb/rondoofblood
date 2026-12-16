#include "footing.hpp"
#include "play.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace singular {
Play::Play(World& w) : world(w), activation(w) {
    for (const auto& e:w.events) w.apply(e,false);
    bool found = false;
    for (const auto& e : w.events) if (e.type==Type::start) {
        if (found || Footing{world}.floor(e.x,e.y,false)<0) throw std::runtime_error("invalid player start");
        px=int(e.x)*256;
        py=int(e.y)*256;
        scroll_x=std::max(0,x()-128);
        scroll_fixed=scroll_x*256;
        scroll_y=std::clamp(feet()-200,0,std::max(0,int(world.height*8)-224));
        found=true;
    }
    if (!found) throw std::runtime_error("no player start");
    for (const auto& e:w.events)
        if (e.type==Type::object && e.behavior==0x34) water=&e;
    motion.start(1);
    encounters(scroll_x);
}

void Play::move(Input pad) {
    Footing terrain{world,platform.side,platform.wall};
    bool entered_fall=false, entered_jump=false;
    looking=false;
    const bool jump = pad.jump && swing<0;
    const bool duck=crouch!=Crouch::none;
    if (grounded && !stair) {
        const bool walking=motion.number==0 || motion.number==0x32;
        int depth=terrain.floor(x(),feet(),facing<0,!walking);
        const bool riding=platform.top && depth<0;
        if (!riding && walking && depth<0) {
            py+=256;
            depth=terrain.floor(x(),feet(),facing<0,false);
        }
        if (riding) depth=platform.depth;
        if (!riding && depth<0) {
            fall_delay=crouch==Crouch::landed ? 255 : 4;
            crouch=Crouch::none; grounded=false; jumping=false; vx=0; vy=0x300;
            entered_fall=true; motion.start(16);
        } else if (!jump) py-=depth*256;
    }
    unsigned held=(pad.horizontal>0 ? 32 : pad.horizontal<0 ? 128 : 0) |
                  (pad.vertical>0 ? 64 : pad.vertical<0 ? 16 : 0) | (buttons.current&3);
    if (grounded && crouch==Crouch::landed) {
        motion.tick();
        if (motion.timer==255) { vx=0; crouch=Crouch::down; }
        terrain.move(px,py,vx,0,facing<0,false,false);
        return;
    }
    if (grounded && !stair && !jump) {
        if (swing>=0) {
            if (attack.step<3 && (pressed&(facing>0 ? 128 : 32))) facing=-facing;
            if (attack.step<6 && duck!=(pad.vertical>0)) {
                crouch=duck ? Crouch::none : Crouch::down;
                attack.number=duck ? 3 : 6;
            }
            ++swing;
            attack.tick();
            if (attack.timer==255) {
                swing=-1;
                if (crouch!=Crouch::none) { motion.frame=14; crouch=Crouch::down; }
                else motion.start(1);
            }
            return;
        }
        if (pressed&2) {
            if (crouch==Crouch::rising) crouch=Crouch::none;
            if (pad.horizontal) facing=pad.horizontal;
            vx=vy=0; swing=0;
            attack.start(crouch==Crouch::none ? 3 : 6);
            return;
        }
        if (duck) {
            if (crouch==Crouch::down) {
                if (pad.vertical<=0) { motion.start(13); crouch=Crouch::rising; }
                else if (pressed&0xa0) facing=pad.horizontal;
            } else {
                motion.tick();
                if (motion.timer==255) {
                    if (crouch==Crouch::lowering) crouch=Crouch::down;
                    else { motion.start(1); crouch=Crouch::none; }
                }
            }
            return;
        }
        Stair climb;
        if (climb.start(world,x(),feet(),facing,held,motion)) {
            stair=climb;
            grounded=false; vx=vy=0;
            return;
        }
    }
    if (stair && jump && stair->phase==0 && pad.vertical>0 &&
        terrain.can_drop(x(),feet(),scroll_y)) {
        px+=ledge_nudge(stair->state>=7,facing)*256;
        stair.reset();
        jumping=grounded=false;
        vx=0; vy=0x300;
        fall_delay=4;
        motion.start(16);
        terrain.move(px,py,vx,vy,facing<0,false,true);
        return;
    }
    if (stair && (!jump || stair->phase==4 || (stair->phase==0 && pad.vertical>0))) {
        if (stair->phase==1) motion=attack;
        if (!stair->step(world,px,py,facing,held,motion,pressed)) {
            stair.reset(); grounded=true;
        } else if (stair->phase==1) {
            attack=motion;
            ++swing;
        } else swing=-1;
        return;
    }
    if (jump && (grounded || stair)) {
        const bool ledge=stair && stair->phase==0;
        if (ledge) px+=ledge_nudge(stair->state>=7,facing)*256;
        crouch=Crouch::none;
        stair.reset(); grounded=false;
        entered_jump=true; jumping=true;
        air.start(pad.horizontal,facing);
        if (ledge) air.vy=-0x540;
        vx=air.vx; vy=air.vy;
        py-=3*256;
    } else if (grounded) {
        if (pad.vertical>0) {
            crouch=Crouch::lowering;
            motion.start(12); vx=vy=0;
        } else if (motion.number==0 || motion.number==0x32) {
            motion.tick();
            if (pad.horizontal==facing) { motion.number=0; vx=walking_speed(facing); }
            else if (pad.attack && pad.horizontal==-facing) {
                motion.number=0x32;
                vx=backstep_speed(facing);
            } else { motion.start(1); vx=0; }
        } else {
            looking=pad.vertical<0;
            if (!looking) motion.tick();
            if (pad.horizontal) {
                if (!pad.attack) facing=pad.horizontal;
                if (!(held&1)) { motion.start(pad.attack ? 0x32 : 0); looking=false; }
            }
            vx=0;
        }
    } else if (jumping) {
        if (jump && air.backflip()) {
            entered_jump=true;
            py-=3*256;
            vy=air.vy;
        } else if (swing<0 || attack.step<3) air.control(pad.horizontal,buttons.current&1,swing>=0);
        facing=air.facing;
        vx=air.vx;
    }
    if (!grounded && !entered_jump && !entered_fall) {
        int depth=vy>=0 ? terrain.floor(x(),feet(),facing<0) : -1;
        const bool riding=platform.top && vy>=0 && depth<0;
        Stair landing;
        if (!riding && depth<0 && vy>=0 && feet()-22-scroll_y>=16 &&
            landing.land(world,px,py,facing,held,swing>=0,swing>=0 ? attack : motion)) {
            if (vy/256==7) landing_lock=6;
            vx=vy=0;
            jumping=false;
            if (landing.state) {
                stair=landing;
                if (swing>=0) ++swing;
                return;
            }
            depth=0;
        }
        if (riding || depth>=0) {
            py-=(riding ? platform.depth : depth)*256;
            const bool flipped=jumping && air.kind==1 && (swing<0 || vy>=0x700);
            if (swing>=0) {
                attack.number=vy>=0x700 ? 6 : 3;
                attack.tick();
                ++swing;
                if (attack.timer==255) swing=-1;
                else if (vy>=0x700) { crouch=Crouch::down; forced_down=16; }
            }
            if (swing>=0) vx=0;
            else if (flipped || vy>=0x700) {
                crouch=Crouch::landed;
                motion.start(7);
                vx=flipped ? (facing<0 ? 256 : -256) : 0;
            } else { vx=0; motion.start(1); }
            vy=0;
            grounded=true; jumping=false;
        } else if (jumping) {
            air.gravity();
            air.pose.tick();
            vy=air.vy;
        } else {
            if (fall_delay && !--fall_delay) vx=terrain.drift(facing<0);
            vy=std::min(vy+0x48,0x700);
        }
    }
    if (!grounded && !entered_jump && !entered_fall) {
        if (swing>=0) {
            attack.tick();
            ++swing;
            if (attack.timer==255) {
                swing=-1; air.pose=attack; air.pose.frame=0x12;
            }
        } else if (pressed&2) {
            swing=0; attack.start(11);
        }
    }
    terrain.move(px,py,vx,vy,facing<0,jumping,!grounded && !jumping);
    if (jumping) air.vx=vx;
}

void Play::step(Input pad) {

    const int before=scroll_x, previous_fixed=scroll_fixed;
    ++tick;
    advance_random(random);
    auto script=counters.potion_tick(tick,recovery);
    if (recovery) {
        if (!--recovery) script=9;
    }
    else if (pending_damage) {
        counters.health=std::max(0,counters.health-pending_damage);
        recovery=pending_time;
        script=8;
        const int state=stair ? stair->state : jumping ? 3 : !grounded ? 4 :
            crouch!=Crouch::none ? 2 : motion.number==0 ? 1 : 0;
        const int phase=stair ? stair->phase : swing>=0 ? 1 :
            crouch==Crouch::lowering ? 3 : crouch==Crouch::rising ? 4 : 0;
        hurt.start(state,phase,hitter_x<x(),pending_kind);
        swing=-1; jumping=false; looking=false; crouch=Crouch::none;
    }
    if (script) { palette_script=script; palette_start=tick; }
    pending_damage=0;
    if (secret_pad) {
        pad={0,-1}; pressed=buttons.current=16;
    } else if (landing_lock && --landing_lock) {
        pad={}; pressed=buttons.current=0;
    } else if (forced_down && --forced_down) {
        pad={0,1}; pressed=buttons.current=64;
    } else pressed=buttons.read(unsigned(pad.jump) | (unsigned(pad.attack)<<1) |
        (pad.horizontal>0 ? 32 : pad.horizontal<0 ? 128 : 0) |
        (pad.vertical>0 ? 64 : pad.vertical<0 ? 16 : 0));
    pad.jump=pressed&1;
    if (hurt.active) {
        auto landing=hurt.step(world,px,py,facing,motion,buttons.current&255,scroll_y);
        vx=hurt.vx; vy=hurt.vy;
        if (hurt.phase!=3) stair.reset();
        grounded=hurt.phase==1 || hurt.phase==11 || hurt.phase==6 || hurt.phase==8 || hurt.phase==4;
        if (landing) {
            landing_lock=6;
            crouch=Crouch::none;
            grounded=!landing->state;
            if (landing->state) stair=*landing;
        } else if (!hurt.active) {
            if (hurt.falling) {
                grounded=false;
                fall_delay=hurt.phase==4 ? 255 : 4;
            } else if (stair) {
                if (stair->phase==1) stair->phase=0;
            } else {
                grounded=true; crouch=hurt.phase==6 ? Crouch::none : Crouch::down;
            }
        }
    } else {
        move(pad);
    }
    const unsigned state=stair ? stair->state : jumping ? 3 : !grounded ? 4 :
                         crouch!=Crouch::none ? 2 : 0;
    const auto report=whip;
    whip.tick(state,swing,facing,pressed,attack);
    spark.tick(report.pending && whip.active,report.ox,report.oy,report.wx,report.wy);
    // Only velocity transfers to the scroll. Local corrections such as
    // the eight-pixel pull onto stairs change the player's screen position.
    px+=platform.speed;
    const int speed=(stair && !hurt.active ? stair->vx : vx)+platform.speed;
    platform={};
    const int past=px-scroll_fixed-128*256;
    scroll_fixed+=std::clamp(past,std::min(speed,0),std::max(speed,0));
    scroll_fixed=std::clamp(scroll_fixed,0,std::max(0,int(world.width*8)-256)*256);
    scroll_x=scroll_fixed/256;
    if (grounded || stair) {
        const int desired=std::clamp(feet()-200,0,std::max(0,int(world.height*8)-224));
        scroll_y+=std::clamp(desired-scroll_y,-2,2);
    }
    // A continuous fall can cross an entire former room. Follow the feet
    // at the bottom edge without panning during an ordinary jump.
    scroll_y=std::max(scroll_y,std::min(feet(),int(world.height*8))-224);
    // Kind 34 uses the previous camera sample. Mode 12 clears step 6
    // before the water runs, so it consumes no random number.
    if (water) {
        const int level=std::clamp(before,int(water->scroll_start),int(water->scroll_end))-int(water->scroll_start);
        water_phase=15^((level>>1)&15);
    }
    encounters(before,previous_fixed!=scroll_fixed);
}

int Play::pose() const {
    if (swing>=0) return attack.frame;
    if (looking) return 0x47;
    return jumping ? air.pose.frame : motion.frame;
}

View Play::camera(Word width, Word height, bool overview) const {
    if (!width || !height) throw std::invalid_argument("empty viewport");
    if (!overview) return {std::clamp(scroll_x+128-int(width)/2,0,std::max(0,int(world.width*8)-int(width))),
                           scroll_y,width,height};
    const auto scale=std::max((world.width*8+width-1)/width,(world.height*8+height-1)/height);
    return {(int(world.width*8)-int(width*scale))/2,(int(world.height*8)-int(height*scale))/2,
            width*scale,height*scale};
}
}
