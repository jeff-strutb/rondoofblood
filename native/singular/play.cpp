#include "footing.hpp"
#include "play.hpp"
#include "dispatch.hpp"
extern "C" {
#include "data/player_data.h"
#include "data/system_data.h"
}
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace singular {
Play::Play(World& w,Stats initial,std::optional<StageOpening> opening) : world(w), activation(w), counters(initial) {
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
    for (const auto& e:w.events) if (e.type==Type::object) {
        const auto action=action_for(e);
        if (action==Action::water) water=&e;
        if (action==Action::transfer) shaft_gate=&e;
    }
    motion.start(1);
    if (opening) {
        random=opening->seed;
        advance_random(random); // frame.c advances before the initial object walk
    }
    encounters(scroll_x);
    if (!opening) return;

    // Stage 1 starts with the street already running. Advance the population
    // through the two synchronized title anchors before giving control to
    // the player. Their last step consumes one random number per fade column.
    const auto& stage=system_stages[1];
    unsigned step=0, hold=0x20;
    for (;;) {
        advance_random(random);
        ++tick;
        encounters(scroll_x,false,true);
        if (!--hold) {
            if (++step==SYSTEM_ENDING_STEPS) break;
            hold=stage.ending_timers[step];
        }
        if (step==SYSTEM_ENDING_STEPS-1) {
            const unsigned row=hold<32 ? hold/16 : 2+(hold&1);
            for (unsigned i=0;i<stage.ending_fade[row].columns;++i) advance_random(random);
        }
    }
}

void Play::move(Input pad) {
    Footing terrain{world,platform.side,platform.wall,scroll_fixed&255};
    bool entered_fall=false, entered_jump=false;
    looking=false;
    const bool jump = pad.jump && swing<0;
    if (barrage>=0) {
        if (!stair && pad.horizontal) facing=pad.horizontal;
        if (!barrage || jump || (!stair && !platform.top && terrain.floor(x(),feet(),facing<0)<0)) {
            barrage=-1;
            counters.first_use=true;
            if (stair) {
                motion.frame=player_data.crash_end_frames[stair->state>=7];
                motion.number=player_data.crash_end_animations[stair->state>=7];
                motion.timer=255;
            } else motion.start(1);
            if (!jump && (stair || terrain.floor(x(),feet(),facing<0)>=0)) return;
        } else {
            --barrage;
            motion.tick();
            for (auto& shot:projectiles) if (!shot.kind) { shot.kind=12; break; }
            return;
        }
    }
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
            if (!attack_kind && attack.step<6 && duck!=(pad.vertical>0)) {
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
        if (start_crash()) return;
        if (pressed&2) {
            if (crouch==Crouch::rising) crouch=Crouch::none;
            if (pad.horizontal) facing=pad.horizontal;
            vx=vy=0; swing=0;
            if (start_attack(false)) {
                crouch=Crouch::none;
                attack.start(player_data.attack_animations[attack_kind]);
            } else attack.start(crouch==Crouch::none ? 3 : 6);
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
        terrain.stair_drop(x(),feet(),scroll_y)) {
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
        if (!stair->phase && motion.timer==255 && start_crash()) return;
        if (stair->phase==1) motion=attack;
        if (!stair->step(world,px,py,facing,held,motion,pressed,swing>=0 ? attack_kind : 0)) {
            stair.reset(); grounded=true; vx=vy=0;
        } else if (stair->phase==1) {
            if (swing<0 && start_attack(true))
                motion.start(player_data.crash_frames[attack_kind+(stair->state>=7 ? 4 : 0)]);
            attack=motion;
            ++swing;
        } else swing=-1;
        if (stair) { vx=stair->vx; vy=stair->vy; }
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
        if (swing<0 && (pressed&4)) queued_crash=true;
        int depth=vy>=0 ? terrain.floor(x(),feet(),facing<0) : -1;
        const bool riding=platform.top && vy>=0 && depth<0;
        auto check_debris=[&] {
            for (int i=0;i<3;++i) {
                const int at=x()+player_data.column_offsets[2*i+(facing<0)];
                if (!(terrain.tile(at,feet())&8)) continue;
                sounds.push_back(0x23);
                const auto bank=world.terrain[world.index(at,feet())].material>>8;
                falling_debris=DebrisBurst{px,py-6*256,bank,in_shaft ? Family::shaft : Family::town};
                break;
            }
        };
        const bool probing=!riding && depth<0 && vy>=0;
        if (probing && !jumping) check_debris();
        Stair landing;
        if (probing && terrain.can_land_on_mark(x(),feet(),scroll_y) &&
            landing.land(world,px,py,facing,held,swing>=0,swing>=0 ? attack : motion,attack_kind)) {
            if (vy/256==7) { landing_lock=6; sounds.push_back(2); }
            vx=vy=0;
            jumping=false;
            if (landing.state) {
                stair=landing;
                if (swing>=0) ++swing;
                return;
            }
            depth=0;
        }
        if (probing && jumping) check_debris();
        if (riding || depth>=0) {
            py-=(riding ? platform.depth : depth)*256;
            const bool flipped=jumping && air.kind==1 && (swing<0 || vy>=0x700);
            if ((flipped || vy>=0x700) && (swing<0 || !attack_kind)) sounds.push_back(2);
            if (swing>=0) {
                attack.number=vy>=0x700 && !attack_kind ? 6 : player_data.land_attack_animations[attack_kind];
                attack.tick();
                ++swing;
                if (attack.timer==255) swing=-1;
                else if (!attack_kind && vy>=0x700) { crouch=Crouch::down; forced_down=16; }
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
        if (swing<0 && (pressed&4)) queued_crash=true;
        if (swing>=0) {
            attack.tick();
            ++swing;
            if (attack.timer==255) {
                swing=-1; air.pose=attack; air.pose.frame=0x12;
            }
        } else if (pressed&2) {
            swing=0; attack.start(player_data.air_attack_animations[start_attack(false)]);
        }
    }
    terrain.move(px,py,vx,vy,facing<0,jumping,!grounded && !jumping);
    if (jumping) air.vx=vx;
}

Play::PlayerState Play::player_state() const {
    if (hurt.active) return hurt.phase==4 ? PlayerState{10,0} : PlayerState{9,hurt.phase};
    if (stair) return {stair->state,stair->phase};
    if (crouch==Crouch::landed) return {10,0};
    const int phase=swing>=0 ? 1 : crouch==Crouch::lowering ? 3 : crouch==Crouch::rising ? 4 : 0;
    if (!grounded) return {jumping ? 3 : 4,phase};
    if (crouch!=Crouch::none) return {2,phase};
    return {swing<0 && (motion.number==0 || motion.number==0x32) ? 1 : 0,phase};
}

void Play::step(Input pad) {
    sounds.clear();
    check_gate();
    const int before=scroll_x, previous_fixed=scroll_fixed;
    ++tick;
    if (flash && !(++flash&15)) flash=0;
    advance_random(random);
    if (dying()) { step_death(); return; }
    // Apply the original off-bottom test only at the bottom of the world.
    if (feet()-22>=int(world.height*8)-224+255) {
        counters.health=0;
        sounds.push_back(0x60);
        life=Life::fall;
        life_timer=96;
        swing=-1;
        vx=0;
        pressed=0;
        update_attacks();
        encounters(scroll_x);
        return;
    }
    if (!(tick&3)) {
        if (counters.potion==128) sounds.push_back(0x31);
        if (counters.potion==16) sounds.push_back(0x32);
    }
    const auto* arena=active_arena();
    auto script=counters.potion_tick(tick,recovery);
    if (recovery) {
        if (!--recovery) script=9;
    }
    else if (pending_damage) {
        const bool preserve=arena && arena->bridge && arena->bridge->head.state>=3;
        counters.health=std::max(int(preserve),counters.health-pending_damage);
        if (!counters.health) {
            sounds.push_back(0x64);
            life=Life::leap;
            return;
        }
        recovery=pending_time;
        script=8;
        const auto [state,phase]=player_state();
        hurt.start(state,phase,hitter_x<x(),pending_kind);
        barrage=-1; queued_crash=false;
        swing=-1; jumping=false; looking=false; crouch=Crouch::none;
    }
    if (script) { palette_script=script; palette_start=tick; }
    pending_damage=0;
    const bool held_by_boss=arena && arena->forced;
    for (auto& a:arenas) if (a.forced) --a.forced;
    if (held_by_boss) {
        pad={}; pressed=buttons.current=0;
    } else if (secret_pad) {
        pad={0,-1}; pressed=buttons.current=16;
    } else if (landing_lock && --landing_lock) {
        pad={}; pressed=buttons.current=0;
    } else if (forced_down && --forced_down) {
        pad={0,1}; pressed=buttons.current=64;
    } else pressed=buttons.read(unsigned(pad.jump) | (unsigned(pad.attack)<<1) | (unsigned(pad.crash)<<2) |
        (pad.horizontal>0 ? 32 : pad.horizontal<0 ? 128 : 0) |
        (pad.vertical>0 ? 64 : pad.vertical<0 ? 16 : 0));
    pad.jump=pressed&1;
    if (crash_phase) crash_jump();
    else if (hurt.active) {
        auto landing=hurt.step(world,px,py,facing,motion,buttons.current&255,scroll_y,scroll_fixed&255);
        if (hurt.sound) sounds.push_back(hurt.sound);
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
    update_attacks();
    // Only velocity transfers to the scroll. Local corrections such as
    // the eight-pixel pull onto stairs change the player's screen position.
    px+=platform.speed;
    if (platform.vertical && grounded && !stair)
        py=(py&~255)+platform.fraction+platform.vertical;
    const int speed=vx+platform.speed;
    platform={};
    const int past=px-scroll_fixed-128*256;
    scroll_fixed+=std::clamp(past,std::min(speed,0),std::max(speed,0));
    scroll_fixed=std::clamp(scroll_fixed,0,std::max(0,int(world.width*8)-256)*256);
    if (in_shaft) {
        const auto& dest=shaft_gate->destination;
        const int left=dest.left, bottom=dest.top;
        // The shaft opens directly onto the bridge. Let horizontal travel
        // follow Richter out of the shaft and back without resetting scroll.
        scroll_fixed=std::clamp(px-128*256,left*256,(left+512)*256);
        if (px>=(left+512+240)*256 && speed>0) px=(left+512+240)*256;
        vertical_scroll=std::clamp(py-(22+128)*256,(bottom-256)*256,bottom*256);
        scroll_y=vertical_scroll>>8;
    }
    if (arena && arena->locked) {
        const int edge=arena->entry->scroll_end;
        scroll_fixed=edge*256;
        if (px<(edge+17)*256 && speed<0) px=(edge+16)*256;
        if (px>=(edge+240)*256 && speed>0) px=(edge+240)*256;
    }
    scroll_x=scroll_fixed/256;
    if (!in_shaft && (grounded || stair)) {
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
    for (auto& a:arenas) if (a.boss.gauge || (a.bridge && a.bridge->gauge))
        a.gauge.step(a.damage.health,tick,random);
}

int Play::pose() const {
    if (dying() && life!=Life::leap) return death.body.frame;
    if (swing>=0) return attack.frame;
    if (looking) return 0x47;
    return jumping ? air.pose.frame : motion.frame;
}

View Play::camera(Word width, Word height, bool overview) const {
    if (!width || !height) throw std::invalid_argument("empty viewport");
    const auto* arena=active_arena();
    const int right=in_shaft && arena && arena->bridge ?
        int(arena->entry->scroll_end)+256 : int(world.width*8);
    const int follow=std::clamp(scroll_x+128-int(width)/2,0,std::max(0,right-int(width)));
    if (!overview) return {follow,scroll_y,width,height,flash,scroll_x,unsigned(scroll_fixed&255)};
    const auto scale=std::max((world.width*8+width-1)/width,(world.height*8+height-1)/height);
    return {(int(world.width*8)-int(width*scale))/2,(int(world.height*8)-int(height*scale))/2,
            width*scale,height*scale,flash,scroll_x,unsigned(scroll_fixed&255)};
}
}
