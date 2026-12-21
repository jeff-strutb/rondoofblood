#include "play.hpp"
#include "family.hpp"
#include "dispatch.hpp"
#include "courtyard_data.h"
#include "pieces.hpp"
#include "footing.hpp"
#include <algorithm>
#include <cmath>
extern "C" {
#include "data/player_data.h"
#include "data/stage2_data.h"
#include "data/stage3s_data.h"
#include "data/object_data.h"
}

namespace singular {
namespace {
constexpr int unit=256;
Word frame(const Entity& e) {
    if (e.family==Family::shaft && e.kind==0x9c && e.light.kind==0x2b && !e.age)
        return shaft_base+object_tables(e.family).records[e.light.kind-1].frame-0x12;
    if ((e.family==Family::shaft || e.family==Family::bridge) &&
        (e.kind==0x2b || e.kind==0x2c))
        return shaft_base+object_tables(e.family).records[e.kind-1].frame-0x12;
    if (e.family==Family::courtyard) {
        if (e.role==Role::debris && e.kind==0x9e && e.debris.frame)
            return court_burst+e.debris.frame-0x4e;
        if (e.role==Role::decoration) return court_base+e.argument-1;
        if (e.role==Role::breakable || (e.role==Role::drop && e.light.kind))
            return court_light+e.light.pose.frame-0x12;
    }
    switch (e.role) {
    case Role::boss: break;
    case Role::head:
    case Role::bubble: return e.debris.frame ? head_base+e.debris.frame-0x24 : 0;
    case Role::segment:
    case Role::chain_shot: return e.debris.frame ? chain_base+e.debris.frame-0x14 : 0;
    case Role::raft: return raft_base+e.debris.frame-1;
    case Role::flotsam: return plank_base+e.debris.frame-0x31;
    case Role::remains: return big_base+e.debris.frame;
    case Role::puff: return item_base+e.debris.frame;
    case Role::serpent: return serpent_base+e.serpent.head.frame;
    case Role::spit: return (e.delay ? item_base : serpent_base)+e.debris.frame;
    case Role::flyer: return flight_base+e.flight.pose.frame-0x45;
    case Role::masonry: return 0;
    case Role::rubble: return item_base+e.debris.frame;
    case Role::decoration:
        if (e.kind==0x3c) return e.debris.frame ? secret_base+e.debris.frame-0x1c : 0;
        if (e.kind==0x2d) return rise_base+e.debris.frame-0x4e;
        return picture_base+e.debris.frame;
    case Role::breakable:
        return (e.kind==1 ? item_base : street_base)+e.light.pose.frame;
    case Role::fragment: return street_base+e.debris.frame;
    case Role::debris: return item_base+e.debris.frame;
    case Role::drop:
        // Until the new record loads, the transformed object retains the
        // breakable's sprite set and frame for the rest of the hit tick.
        if (e.light.kind) return (e.light.kind==1 ? item_base : street_base)+e.light.pose.frame;
        return item_base+e.pickup.frame;
    case Role::block: return walker_base+e.block.pose.frame;
    case Role::guard:
    case Role::walker: return (e.kind==0x4e ? big_base : walker_base)+e.walker.pose.frame;
    }
    throw std::runtime_error("unknown pose");
}
}

bool Entity::step_secret(int player_x,int player_y,unsigned pressed) {
    secret_sound=0;
    if (age==1) { rest_x=x(); rest_y=y(); return false; }
    if (!delay) {
        // The controller is at (32,128) in the original entry. The trigger
        // uses the player centre at X 204..211 and Y 170 in that same row.
        const int local_x=player_x-rest_x+32;
        if (local_x>=204 && local_x<212 && player_y==rest_y+42 && (pressed&16)) {
            px=player_x*unit;
            py=(player_y-40)*unit;
            delay=1;
            debris={};
        }
        return false;
    }
    const auto result=debris.play(stage2_data.c_wait_list);
    if (result==Sequence::changed) secret_sound=0x3b;
    if (result!=Sequence::ended) return true;
    delay=0; debris.frame=0;
    return false;
}

void Entity::animate_picture(Word& random) {
    if (kind==0x20) debris.frame=argument;
    else if (kind==0x3f) {
        if (argument>=3) throw std::runtime_error("invalid picture list");
        debris.play(stage2_data.b_picture_lists[argument]);
    } else if (kind==0x2d) {
        if (age==1) {
            rest_y=y();
            debris.step=advance_random(random)&15;
        }
        py-=384;
        if (py<effect_top*unit) py+=256*unit;
        if (debris.play(stage2_data.c_sink_list)==Sequence::ended)
            py=rest_y*256+(py&255);
    }
}

bool Flight::process_hit(Entity& e) {
    const bool killed=damage.apply(e.kind);
    if (killed) {
        const auto number=object_tables(e.family).records[e.kind-1].hit_status&7;
        if (number==0 || number==7) throw std::runtime_error("unexpected flight death");
        e.kind=0x9b+number-1;
    }
    // Preserve the last pose until the object loop can dispatch debris.
    if (damage.pause) --damage.pause;
    else if (damage.health<0) {
        if (e.role==Role::spit) e.slot=17+e.flags;
        e.role=Role::debris;
        e.debris={};
        e.age=0;
        e.step_debris();
    }
    return killed;
}

bool Entity::step_debris() {
    const unsigned index=kind-0x9b;
    if (index>=OBJECT_DEBRIS_KINDS) throw std::runtime_error("invalid debris kind");
    if (!age++) {
        debris.frame=object_tables(family).records[(kind-1)&127].frame;
        vy=std::int16_t(object_tables(family).debris_speeds[index]);
        return true;
    }
    py+=vy;
    return debris.play(object_tables(family).debris_lists[index])!=Sequence::ended;
}

namespace {
bool intersects(const Entity& e,int x,int y,int facing,const PlayerHitbox& box) {
    const auto& record=object_tables(e.family).records[e.kind-1];
    const bool walker=e.kind==0x22 || e.kind==0x4e || e.role==Role::segment;
    int ox=e.x()+(walker ? (e.walker.left ? -e.walker.dx : e.walker.dx) : 0);
    int oy=e.y()+(walker ? e.walker.dy : 0);
    int w=walker ? e.walker.half_w : record.hitbox_half_w;
    int h=walker ? e.walker.half_h : (e.kind==0x30 || e.kind==0x9c) ? 22 : record.hitbox_half_h;
    if (e.family==Family::bridge && (e.kind==0x25 || e.kind==0x26)) {
        w=e.walker.half_w; h=e.walker.half_h;
    }
    if (e.role==Role::serpent) {
        ox+=e.serpent.dx; oy+=e.serpent.dy;
        w=e.serpent.w; h=e.serpent.h;
    }
    if (e.family==Family::courtyard && e.kind==0x27) h=20;
    if (e.role==Role::masonry) {
        const auto& piece=town_piece(e.argument,e.family,e.kind);
        w=piece.half_w;
        h=piece.half_h;
    }
    return std::abs(ox-x-facing*box.dx)<w+box.half_w && std::abs(oy-y-box.dy)<h+box.half_h;
}
}
bool Play::strikes(const Entity& e) {
    if (!whip.box) return false;
    const auto& box=player_data.object_hitboxes[whip.box];
    if (!intersects(e,x(),feet()-22,facing,box)) return false;
    const auto& record=object_tables(e.family).records[e.kind-1];
    if ((e.role==Role::boss || record.hitbox_on>=2)) {
        whip.pending=true;
        whip.ox=e.x()+((e.kind==0x22 || e.kind==0x4e || e.role==Role::segment) ? (e.walker.left ? -e.walker.dx : e.walker.dx) : 0);
        whip.oy=e.y()+((e.kind==0x22 || e.kind==0x4e || e.role==Role::segment) ? e.walker.dy : 0);
        whip.wx=x()+facing*box.dx;
        whip.wy=feet()-22+box.dy;
    }
    return true;
}

Stopwatch::Target Play::clock_target() const {
    Stopwatch::Target target{-1,0};
    unsigned best=0x58;
    auto consider=[&](const Entity& e,int health,unsigned offset) {
        const int sx=e.x()-scroll_x,sy=e.y()-scroll_y;
        if (e.age<0 || health<0 || unsigned(sx)>=256 || unsigned(sy)>=256) return;
        unsigned slot=0x30+e.slot;
        if (e.slot<0) {
            auto event=activation.find(e.id);
            if (!event) return;
            slot=event->slot+offset;
        }
        if (slot<best) { best=slot; target={sx,sy}; }
    };
    for (const auto& e:objects) {
        if (e.role==Role::walker || e.role==Role::guard) {
            if (!e.walker.hit && (e.walker.state!=4 || e.walker.phase>=2))
                consider(e,e.walker.damage.health,0);
        } else if (e.role==Role::block && !e.block.hit) consider(e,e.walker.damage.health,1);
        else if (e.role==Role::serpent) consider(e,e.serpent.damage.health,0);
        else if (e.role==Role::flyer || e.role==Role::chain_shot || (e.role==Role::spit && !e.delay))
            consider(e,e.flight.damage.health,0);
    }
    for (const auto& a:arenas)
        if (a.boss.hittable || (a.bridge && a.bridge->head.hit)) consider(a.body,a.damage.health,0);
    for (const auto& h:heads) if (h.body.debris.frame) consider(h.body,h.body.walker.damage.health,1);
    for (const auto& c:chains) consider(c.parts.back(),c.parts.back().walker.damage.health,7);
    return target;
}

unsigned Play::strike_kind(const Entity& e) {
    const auto& record=object_tables(e.family).records[e.kind-1];
    if (!(record.hitbox_on&0x80)) {
        if (stopwatch.active && stopwatch.crash) for (const auto& hand:stopwatch.pieces)
            if (hand.armed && intersects(e,scroll_x+(hand.px>>8),scroll_y+(hand.py>>8),1,
                                         player_data.object_hitboxes[hand.box&63])) return 12;
        for (auto it=projectiles.rbegin();it!=projectiles.rend();++it) {
            if (!it->armed) continue;
            if (projectiles.front().kind==18) {
                bool across=it->kind==18;
                const PlayerHitbox box{0,0,std::uint8_t(across ? 56 : 24),std::uint8_t(across ? 24 : 56)};
                if (intersects(e,scroll_x+(it->px>>8),scroll_y+(it->py>>8),1,box)) return 14;
                continue;
            }
            if (!it->box) continue;
            auto& k=*it;
            if (!intersects(e,k.px>>8,k.py>>8,k.left ? -1 : 1,player_data.object_hitboxes[k.box&63])) continue;
            if (!k.kind || (k.kind==13 && k.state==3)) return 13;
            if (k.kind==15) {
                k.struck=(e.role==Role::boss || record.hitbox_on>=2);
                k.anchor=e.x(); k.speed=e.y();
                return 11;
            }
            if (k.kind==20) { k.struck=(e.role==Role::boss || record.hitbox_on>=2); return 10; }
            if (k.kind==8) return 10;
            if (k.kind==7) {
                k.struck|=(e.role==Role::boss || record.hitbox_on>=2);
                return 13;
            }
            if (k.kind==5 || k.kind==12) {
                k.struck=(e.role==Role::boss || record.hitbox_on==2);
                k.deflected=record.pace&1;
                return k.deflected ? 0 : 6;
            }
            if (k.kind==3) {
                k.deflected=record.pace&2;
                return k.deflected ? 0 : 9;
            }
            if (k.kind==4 || k.kind==10) return 7;
            k.deflected=record.pace&128;
            return k.deflected ? 5 : 8;
        }
    }
    return strikes(e) ? 5 : 0;
}

unsigned Play::attack_hit(const Entity& e) {
    if (auto hit=strike_kind(e)) return hit;
    if (!counters.potion) return 0;
    const auto& box=player_data.animation_hitbox[player_data.animation_hitbox_index[pose()]];
    return intersects(e,x(),feet()-22,facing,box) ? 2 : 0;
}

void Play::contact(const Entity& e) {
    if (dying()) return;
    const auto& box=player_data.animation_hitbox[player_data.animation_hitbox_index[pose()]];
    if (e.role==Role::serpent && !recovery && !pending_damage && e.serpent.remaining==0) {
        const auto& s=e.serpent;
        const auto& base=object_data_stage2.records[0x24];
        if (std::abs(s.base_x/256-4-x()-facing*box.dx)<base.hitbox_half_w+box.half_w &&
            std::abs(s.base_y/256+32-feet()+22-box.dy)<base.hitbox_half_h+box.half_h) {
            hitter_x=s.base_x/256;
            pending_kind=base.byte_0&7;
            pending_damage=base.byte_1;
            pending_time=player_data.hit_invulnerable_frames[pending_kind];
            return;
        }
    }
    if (recovery || pending_damage || !intersects(e,x(),feet()-22,facing,box)) return;
    const auto& record=object_tables(e.family).records[e.kind-1];
    hitter_x=e.x();
    pending_kind=e.kind==0x4e ? e.walker.touch : record.byte_0&7;
    pending_damage=e.kind==0x4e ? e.walker.value : record.byte_1;
    pending_time=player_data.hit_invulnerable_frames[pending_kind];
}

Word Play::enemy_drop(const Entity& target,int camera,Word kind) {
    const auto& data=object_data_stage2;
    const auto group=(data.records[kind-1].hit_reaction>>2)&7;
    if (!group || advance_random(random)>=data.drop_chance_limits[group-1]) return 0;
    DropRoll roll;
    for (const auto& o:objects) {
        if (o.age<0) continue;
        if (o.slot>=0) {
            if (o.slot==0) roll.slots[9]=o.y()-scroll_y;
            if (o.slot==1) roll.slots[10]=&o==&target ? kind : o.kind;
            if (o.slot==2) roll.slots[11]=o.x()-camera;
            if (o.slot==3) roll.slots[12]=o.y()-scroll_y;
        } else if (o.bank==target.bank) {
            const auto event=activation.find(o.id);
            if (!event) continue;
            switch (event->slot) {
            case 0x10: roll.slots[0]=o.debris.step; break;
            case 0x20: roll.slots[1]=o.light.pose.timer; break;
            case 0x11: roll.slots[2]=o.y()-scroll_y; break;
            case 0x12: roll.slots[3]=o.px&255; break;
            case 0x13: roll.slots[4]=o.y()-scroll_y; break;
            case 0x14: roll.slots[5]=o.x()-camera; break;
            case 0x15: roll.slots[6]=o.kind; break;
            case 0x16: roll.slots[7]=o.kind; break;
            case 0x17: roll.slots[8]=o.px&255; break;
            }
        }
    }
    for (const auto& chain:chains) if (chain.parts.front().id==target.id) {
        const auto& p=chain.parts;
        roll.slots[0]=p[0].debris.step;
        roll.slots[2]=p[1].y()-scroll_y;
        roll.slots[3]=p[2].px&255;
        roll.slots[4]=p[3].y()-scroll_y;
        roll.slots[5]=p[4].x()-camera;
        roll.slots[6]=p[5].kind;
        roll.slots[7]=p[6].kind;
        roll.slots[8]=p[7].px&255;
    }
    const auto& animation=swing>=0 ? attack : jumping ? air.pose : motion;
    const unsigned index=(group-1)*16+roll.index(target.x()-camera,x()-camera,animation.number,animation.timer);
    if (index>=data.drop_item_count) throw std::runtime_error("invalid flight drop");
    return data.drop_item_kinds[index];
}

bool Play::behind_scenery(int x,int y) const {
    if (unsigned(x)>=world.width*8 || unsigned(y)>=world.height*8) return false;
    const auto bank=world.background[world.index(x,y)].resource;
    for (const auto* area:foreground) {
        if (area->resource==bank && unsigned(y)-area->effect_top<224) return true;
    }
    return false;
}

void Play::check_gate() {
    if (!shaft_gate || in_shaft || dying() || !grounded || stair || hurt.active ||
        crouch!=Crouch::none || swing>=0 || facing_left() || recovery) return;
    const auto& gate=*shaft_gate;
    const auto& box=player_data.animation_hitbox[player_data.animation_hitbox_index[pose()]];
    const auto& r=object_tables(gate.family).records[(gate.behavior&127)-1];
    if (std::abs(int(gate.x)-x()-box.dx)>=r.hitbox_half_w+box.half_w ||
        std::abs(int(gate.y)-feet()+22-box.dy)>=r.hitbox_half_h+box.half_h) return;
    const auto& dest=gate.destination;
    px=int(dest.x)*unit; py=int(dest.feet)*unit;
    scroll_x=dest.left; scroll_y=dest.top;
    scroll_fixed=scroll_x*unit;
    vertical_scroll=scroll_y*unit;
    platform={};
    activation.relocate();
    in_shaft=true;
}

void Play::update_reward(Arena& a) {
    const auto& source=*a.entry;
    const int now=a.origin;
    auto& r=a.reward;
    r.step(world,now,source.effect_top,tick,random);
    if (r.sound) sounds.push_back(r.sound);
    if (r.visible && r.state<6 && !dying()) {
        const auto& box=player_data.animation_hitbox[player_data.animation_hitbox_index[pose()]];
        const auto& record=object_tables(source.family).records[0x21];
        r.taken=std::abs(r.body.x()-x()-facing*box.dx)<record.hitbox_half_w+box.half_w &&
                std::abs(r.body.y()-feet()+22-box.dy)<record.hitbox_half_h+box.half_h;
    }
}

const Arena* Play::active_arena() const {
    // A nearby trigger can be in the activation window before Richter
    // reaches it. Only the local arena owns the HUD and camera.
    const Arena* approaching=nullptr;
    for (const auto& a:arenas) {
        const auto& source=*a.entry;
        if (unsigned(feet()-22-int(source.effect_top)) >= (a.bridge ? 256u : 224u)) continue;
        if (x()>=int(source.scroll_start) && x()<int(source.scroll_end)+256) return &a;
        if (scroll_x<int(source.scroll_start) && scroll_x+256>int(source.scroll_start))
            approaching=&a;
    }
    return approaching;
}

Score Play::score() const {
    if (const auto* arena=active_arena()) {
        if (arena->reward.state) return Score::clear;
        if (arena->boss.gauge || (arena->bridge && arena->bridge->gauge)) return Score::battle;
        if (arena->locked || (arena->bridge && arena->bridge->head.state==1 &&
            arena->bridge->head.pose.step>=2)) return Score::intro;
        if (!arena->bridge && x()>=int(arena->entry->scroll_start)) return Score::approach;
    }
    return in_shaft ? Score::approach : Score::town;
}

void Play::update_arena(Arena& a) {
    const auto& source=*a.entry;
    const bool local=active_arena()==&a;
    if (a.bridge) {
        if (a.bridge->head.state || (local && in_shaft && x()>=int(source.scroll_start)))
            update_bridge(a);
        return;
    }
    auto& b=a.boss;
    if (!b.state && (!local || x()<int(source.x))) return;
    const int start=source.scroll_start,end=source.scroll_end;
    const int now=std::clamp(scroll_x,start,end);
    if (b.state) {
        const auto band=source.flags&7;
        b.px-=unit*(((now-start)>>band)-((a.origin-start)>>band));
    }
    a.origin=now;
    if (local && !a.locked && now==end) {
        a.locked=true;
        for (const auto& e:world.events)
            if (e.resource==source.resource && e.family==source.family && e.behavior==0x21)
                world.apply(e,1);
    }
    auto& d=a.damage;
    if (b.state==6) update_reward(a);
    if (d.apply(a.body.kind,a.body.family))
        award(object_tables(a.body.family).kind_scores[a.body.kind-0x20]);
    hit_sound(a.body,d);
    if (d.pause) --d.pause;
    const bool paused=b.state && stopwatch.skips(a.body.kind,tick,source.family);
    const auto action=b.state==6 || paused ? CourtyardBoss::none :
        b.step(x()-now,a.locked,d.health<0,random);
    if (!paused && b.sound) sounds.push_back(b.sound);
    if (action==CourtyardBoss::bounce)
        a.shots.push_back({0x25,b.px,b.py,b.left});
    if (action==CourtyardBoss::runner)
        a.shots.insert(a.shots.begin(),CourtShot{0x28,b.px,b.py,b.left});
    a.body.px=now*unit+b.px;
    a.body.py=int(source.effect_top)*unit+b.py;
    if (action==CourtyardBoss::debris) {
        Entity piece{Role::debris,source.id,0x9e,0,source.resource,
                     a.body.px+courtyard_piece_speed(b.piece,0),
                     a.body.py+courtyard_piece_speed(b.piece,1)};
        piece.family=source.family;
        objects.push_back(piece);
    }
    const int top=source.effect_top;
    if (b.state<5) for (unsigned i=0;i<a.claws.size();++i) {
        auto& claw=a.claws[i];
        int local_x=px-now*unit,local_y=py-(top+22)*unit;
        if (claw.step(b,i,local_x,local_y,vx,vy)) {
            px=local_x+now*unit; py=local_y+(top+22)*unit;
            hurt.vx=air.vx=vx; hurt.vy=air.vy=vy;
            a.forced=2;
        }
    }
    // The runner dispatches before its loose children, including those
    // created on this tick. Copy the launch position before moving it.
    for (size_t i=0;i<a.shots.size();++i) {
        auto& shot=a.shots[i];
        const int sx=shot.px,sy=shot.py;
        const bool emit=(!shot.state || !stopwatch.skips(shot.kind,tick,source.family)) &&
                        shot.step(x()-now,random);
        if (shot.alive && shot.dangerous()) {
            Entity hazard{Role::boss,source.id,shot.kind,0,source.resource,
                          now*unit+shot.px,int(source.effect_top)*unit+shot.py};
            hazard.family=source.family;
            if (!attack_hit(hazard)) contact(hazard);
        }
        if (emit) a.shots.push_back({0x29,sx,sy,false});
    }
    if (b.state<5) for (auto it=a.claws.rbegin();it!=a.claws.rend();++it) {
        auto& claw=*it;
        claw.touched=false;
        if (!claw.active || unsigned(claw.px)>=65536 || unsigned(claw.py)>=65536) continue;
        Entity grip{Role::boss,source.id,0x26,0,source.resource,
                    now*unit+claw.px,top*unit+claw.py};
        grip.family=source.family;
        const auto hit=attack_hit(grip);
        if (!hit) {
            const bool eligible=!pending_damage;
            contact(grip);
            claw.touched=eligible && pending_damage;
        } else claw.touched=hit<5;
    }
    if (b.hittable) {
        const auto hit=unsigned(b.px)<65536 && unsigned(b.py)<65536 ? attack_hit(a.body) : 0;
        d.finish(hit);
        if (!hit && b.touch && unsigned(b.px)<65536 && unsigned(b.py)<65536) contact(a.body);
    }
    a.shots.erase(std::remove_if(a.shots.begin(),a.shots.end(),
        [](const CourtShot& s){return !s.alive;}),a.shots.end());
}

Word& Play::effect_random(const Event& source) {
    // Decorations outside the player's source bounds stay live without
    // consuming the random values that decide the local encounter.
    if (x()>=int(source.scroll_start) && x()<int(source.scroll_end)+256 &&
        unsigned(feet()-22-int(source.effect_top))<224) return random;
    return ambient_random.try_emplace(std::make_pair(source.scroll_start,source.effect_top),random).first->second;
}

void Play::encounters(int previous_scroll,bool scrolling,bool opening) {
    const auto mode=opening ? SlowMode::strong : stopwatch.mode();

    for (Word id : activation.advance({scroll_x,scroll_y})) {
        const auto& e=activation.source(id);
        const Word kind=e.behavior&127;
        const auto action=action_for(e);
        Role role;
        switch (action) {
        case Action::palette: case Action::upload: case Action::shaft_animation:
        case Action::old_transition: case Action::old_scroll_limit:
        case Action::water: case Action::transfer: case Action::courtyard_lock:
        case Action::platform_rider:
            continue;
        case Action::platform:
            lifts.push_back({&e,&lift_partner(world,e)});
            continue;
        case Action::boss: {
            Entity body{Role::boss,id,kind,e.argument,e.resource,int(e.x)*unit,int(e.y)*unit};
            body.family=e.family;
            arenas.push_back(Arena{&e,body});
            auto& arena=arenas.back();
            arena.damage.health=object_tables(e.family).records[kind-1].health;
            arena.origin=e.scroll_start;
            arena.reward.body.family=e.family;
            if (e.family==Family::bridge) {
                auto& b=arena.bridge.emplace();
                b.head.px=body.px-int(e.scroll_start)*unit;
                b.head.py=body.py-int(e.effect_top)*unit;
            } else arena.boss.py=body.py-int(e.effect_top)*unit;
            continue;
        }
        case Action::foreground: foreground.push_back(&e); continue;
        case Action::motes: {
            // Both ends of the roof start the same effect.
            const bool active=std::any_of(motes.begin(),motes.end(),[&](const MoteSource& m) {
                return m.source->resource==e.resource && m.source->progress==e.progress;
            });
            if (!active) motes.push_back({&e});
            continue;
        }
        case Action::head: {
            Entity body{Role::head,id,0x4a,0,e.resource,scroll_x*unit,int(e.effect_top)*unit};
            body.effect_top=e.effect_top;
            heads.push_back({{int(e.x),int(e.y)},body});
            continue;
        }
        case Action::chain: chains.emplace_back(e,x()); continue;
        case Action::flyer_source: emitters.push_back({&e,{}}); continue;
        case Action::walker_source: spawners.push_back({&e,{}}); continue;
        case Action::raft: role=Role::raft; break;
        case Action::serpent: role=Role::serpent; break;
        case Action::masonry: role=Role::masonry; break;
        case Action::light: case Action::cache: role=Role::breakable; break;
        case Action::scenery: role=Role::decoration; break;
        case Action::walker: role=Role::walker; break;
        case Action::guard: role=Role::guard; break;
        }
        Entity obj{role,id,kind,e.argument,e.resource,int(e.x)*unit,int(e.y)*unit};
        obj.family=e.family;
        obj.flags=e.flags;
        if (action==Action::scenery && e.family!=Family::town) {
            obj.rest_x=std::clamp(scroll_x,int(e.scroll_start),int(e.scroll_end));
            obj.effect_top=e.scroll_start;
            obj.rest_y=e.scroll_end;
        } else if (kind==0x2d || role==Role::walker) obj.effect_top=e.effect_top;
        if (role==Role::breakable) obj.light.kind=action==Action::cache ? kind : e.behavior;
        objects.push_back(obj);
    }
    unsigned loose=0,released=0;
    for (const auto& obj:objects) if (obj.slot>=0) {
        if (obj.role==Role::bubble || obj.role==Role::chain_shot || obj.role==Role::flotsam || obj.role==Role::remains || obj.role==Role::puff || obj.role==Role::drop || obj.role==Role::flyer || obj.role==Role::walker || obj.role==Role::fragment || obj.role==Role::rubble) loose|=1u<<obj.slot;
        if (obj.role==Role::debris) {
            if (obj.slot>=16) released|=1u<<(obj.slot-16);
            else loose|=1u<<obj.slot;
        }
    }
    for (auto& m:motes) m.update(effect_random(*m.source),previous_scroll,scroll_x,mode,tick);
    update_chains(loose);
    update_heads(loose);
    for (auto& s : spawners) {
        const auto& e=*s.source;
        if (s.state.initialized && skip_object(mode,0x21,tick)) continue;
        const auto travel=[&](int x) {
            return std::clamp(x,int(e.scroll_start),int(e.scroll_end))-int(e.scroll_start);
        };
        const int offset=travel(scroll_x);
        const int slot=s.state.tick(offset-travel(previous_scroll),loose,random);
        if (slot<0) continue;
        loose|=1u<<slot;
        objects.push_back({Role::walker,e.id,0x22,0,e.resource,(int(e.x)+offset)*unit,int(e.y)*unit});
        objects.back().slot=slot;
    }

    unsigned shots=0;
    for (const auto& o:objects) if (o.role==Role::spit) shots|=1u<<o.flags;
    for (auto& emitter:emitters) {
        const auto& source=*emitter.source;
        if (emitter.state.loaded && skip_object(mode,0x45,tick)) continue;
        if (x()<int(source.scroll_start) || x()>=int(source.scroll_end)+256) continue;
        const bool occupied=std::any_of(objects.begin(),objects.end(),[&](const Entity& o) {
            return o.kind==0x24 && o.bank==source.resource;
        });
        int slot=0;
        while (slot<16 && (loose&(1u<<slot))) ++slot;
        if (!emitter.state.tick(occupied,slot<16)) continue;
        loose|=1u<<slot;
        Entity flyer{Role::flyer,source.id,0x46,0,source.resource,0,0};
        flyer.slot=slot;
        objects.push_back(flyer);
    }
    std::vector<Entity> created;
    auto burst_pieces=[&](Word id,DebrisBurst burst,unsigned frame) {
        int slot=0;
        for (Word row=0;row<6;++row) {
            while (slot<16 && (loose&(1u<<slot))) ++slot;
            if (slot==16) break;
            loose|=1u<<slot;
            Entity chip{Role::rubble,id,0x9a,row,burst.bank,burst.x,burst.y};
            chip.slot=slot;
            chip.family=burst.family;
            const auto& tables=object_tables(burst.family);
            chip.debris.frame=tables.item_thrown_frame[frame];
            chip.vx=tables.item_thrown_vx[row];
            chip.vy=tables.item_thrown_vy[row];
            created.push_back(chip);
        }
    };
    if (falling_debris) {
        burst_pieces(0,*falling_debris,0);
        falling_debris.reset();
    }
    auto reward_kill=[&](const Entity& e,Word kind,int camera,bool eligible) {
        award(object_data_stage2.kind_scores[kind-0x20]);
        if (!eligible) return;
        Word reward=enemy_drop(e,camera,kind);
        if (!reward) return;
        int slot=0;
        while (slot<16 && (loose&(1u<<slot))) ++slot;
        if (slot==16) return;
        loose|=1u<<slot;
        Entity drop{Role::drop,e.id,reward,0,e.bank,e.px,e.py};
        drop.slot=slot;
        created.push_back(drop);
    };
    step_lifts();
    for (auto& a:arenas) update_arena(a);
    auto hurt=[&](Entity& e,EnemyHit& damage,bool& dead) {
        const bool eligible=damage.pending>=5;
        if (damage.apply(e.kind)) {
            reward_kill(e,e.kind,scroll_x,eligible);
            dead=true;
        }
        hit_sound(e,damage);
        if (!damage.pause) return false;
        --damage.pause;
        // hit.c keeps the actor's own death routine running for reaction
        // zero. loop.c counts down hurt time even when dispatch continues.
        const auto& record=object_tables(e.family).records[e.kind-1];
        if ((record.pace&4) || (dead && !(record.hit_status&7))) return false;
        damage.finish(0);
        if (!dead) contact(e);
        return true;
    };
    for (auto& e : objects) {
        if (e.age<0) continue;
        if (e.role==Role::bubble) {
            if (e.age++) {
                e.py-=unit;
                if (e.py<e.effect_top*unit) e.py+=256*unit;
            }
            if (e.debris.play(stage2_data.c_bubble_picture_list)==Sequence::ended) e.age=-1;
            continue;
        }
        if (e.role==Role::flotsam) {
            if (!e.step_plank()) e.age=-1;
            continue;
        }
        if (e.role==Role::raft) {
            int slot=0;
            while (slot<16 && (loose&(1u<<slot))) ++slot;
            const Footing terrain{world};
            bool column=false;
            for (int i:{0,-8,8}) column|=terrain.tile(x()+i,feet())!=0;
            auto action=e.raft.step(e,platform,x(),feet()-22,vx,vy,column,
                                    scrolling,slot<16);
            if (action==RaftMotion::idle) continue;
            const bool broken=action==RaftMotion::breakup;
            if (broken) e.age=-1;
            for (int i=0;i<(broken ? 6 : 1);++i) {
                Entity part{Role::flotsam,e.id,broken ? 0x4du : 0x4cu,0,e.bank,
                            e.x()*unit,e.y()*unit};
                part.start_plank(i,e.rest_y);
                if (!broken) {
                    part.slot=slot;
                    loose|=1u<<slot;
                }
                created.push_back(part);
            }
            continue;
        }
        if (e.role==Role::serpent) {
            auto& s=e.serpent;
            if (hurt(e,s.damage,s.dead)) continue;
            const int distance=unsigned(e.x()-scroll_x)<256 ? std::abs(x()-e.x()) : 255;
            auto action=s.state && skip_object(mode,e.kind,tick) ? Serpent::none : s.tick(e,distance,random,tick);
            if (action==Serpent::clear) { e.age=-1; continue; }
            if (action==Serpent::launch) {
                unsigned number=0;
                for (unsigned slot=0;slot<6 && number<3;++slot) {
                    if ((shots&(1u<<slot)) || (released&(2u<<slot))) continue;
                    shots|=1u<<slot;
                    Entity spit{Role::spit,e.id,0x43,number++,e.bank,e.px,e.py};
                    spit.flags=slot;
                    spit.step_spit(world);
                    created.push_back(spit);
                }
            }
            if (action==Serpent::splash) {
                int slot=0;
                while (slot<16 && (loose&(1u<<slot))) ++slot;
                if (slot<16) {
                    const auto& speed=stage2_data.a_drip_speeds[s.drip];
                    Entity drip{Role::debris,e.id,0x9e,0,e.bank,e.px+std::int8_t(speed.x)*unit,e.py+std::int8_t(speed.y)*unit};
                    loose|=1u<<slot;
                    drip.slot=slot;
                    drip.step_debris();
                    created.push_back(drip);
                }
            }
            const unsigned struck=s.dead ? 0 : attack_hit(e);
            s.damage.finish(struck);
            if (!s.dead && !struck) contact(e);
            continue;
        }
        if (e.role==Role::spit || e.role==Role::flyer || e.role==Role::chain_shot) {
            const auto original=e.kind;
            int camera=scroll_x;
            const Event* source=nullptr;
            if (e.role==Role::flyer) {
                source=std::find_if(emitters.begin(),emitters.end(),
                    [&](const Emitter& entry){return entry.source->id==e.id;})->source;
                camera=std::clamp(scroll_x,int(source->scroll_start),int(source->scroll_end));
            }
            const bool eligible=e.flight.damage.pending>=5;
            if (e.flight.process_hit(e)) {
                reward_kill(e,original,camera,eligible);
            }
            hit_sound(e,e.flight.damage);
            if (e.flight.damage.health<0) continue;
            if (e.age && skip_object(mode,e.kind,tick)) {
                // Motion pauses while the hit test below still runs.
            } else if (source) {
                e.flight.tick(e,camera,source->scroll_end,x(),feet()-22,facing_left());
                if (e.x() < -32 || e.x()>=int(world.width*8)+32) e.age=-1;
            } else if (e.role==Role::chain_shot) {
                if (!e.step_chain_shot(world,random)) e.age=-1;
            } else if (!e.step_spit(world) || e.x()<0) e.age=-1;
            if (e.age>=0 && (!e.delay || e.role==Role::chain_shot)) {
                const unsigned struck=attack_hit(e);
                e.flight.damage.finish(struck);
                if (!struck) contact(e);
            }
            continue;
        }
        if (e.role==Role::puff) {
            e.py-=3*unit;
            if (e.debris.play(stage2_data.b_puff_list)==Sequence::ended) e.age=-1;
            continue;
        }
        if (e.role==Role::remains) {
            if (e.step_remains(world)) {
                int slot=0;
                while (slot<16 && (loose&(1u<<slot))) ++slot;
                if (slot<16) {
                    Entity puff{Role::puff,e.id,0x50,0,e.bank,e.px,e.py};
                    puff.walker.left=e.walker.left;
                    puff.slot=slot;
                    loose|=1u<<slot;
                    created.push_back(puff);
                }
            }
            continue;
        }
        if (e.role==Role::fragment) { e.step_fragment(); continue; }
        if (e.role==Role::debris) {
            if (!e.step_debris()) e.age=-1;
            continue;
        }
        ++e.age;
        if (e.role==Role::rubble) {
            if (e.y()-scroll_y>=256) { e.age=-1; continue; }
            e.vy+=0x38;
            e.px+=e.vx;
            e.py+=e.vy;
            continue;
        }
        if (e.role==Role::masonry) {
            const auto& piece=town_piece(e.argument,e.family,e.kind);
            const unsigned entry=piece.row*16+e.delay;
            const bool passage=e.kind==0x42;
            const auto size=passage ? std::size(stage2_data.c_piece_takes_hit) : town_route(e.family).piece_entry_bytes;
            if (entry>=size) throw std::runtime_error("bad masonry hit");
            const auto accepted=passage ? stage2_data.c_piece_takes_hit[entry] : town_route(e.family).piece_entries[entry];
            if (!accepted) {
                if (e.immunity) --e.immunity;
                else e.delay=strike_kind(e);
                continue;
            }
            world.apply(activation.source(e.id),++e.breaks);
            sounds.push_back(passage ? 0x7f : 0x19);
            burst_pieces(e.id,{e.px,e.py,e.bank,e.family},1);
            if (e.breaks<piece.breaks) {
                if (e.kind==0x42) {
                    const auto speed=stage2_data.c_piece_speeds[e.argument][e.breaks-1];
                    e.vx=speed.vx; e.vy=speed.vy;
                } else {
                    const auto speed=piece.speeds[e.breaks-1];
                    e.vx=speed.vx*unit; e.vy=speed.vy*unit;
                }
                e.px+=e.vx; e.py+=e.vy;
                e.delay=0; e.immunity=0x18-1;
                continue;
            }
            if (!piece.kind) { e.age=-1; continue; }
            e.vx=e.vy=0;
            e.kind=piece.kind;
            e.role=Role::drop;
            e.delay=0x18;
            e.age=0;
            continue;
        }
        if (e.role==Role::decoration) {
            if (e.family!=Family::town) {
                const int band=e.flags&7;
                if (band==2 && std::any_of(arenas.begin(),arenas.end(),[&](const Arena& a){
                    return a.locked && a.entry->resource==e.bank && a.entry->family==e.family;
                })) { e.age=-1; continue; }
                const int now=std::clamp(scroll_x,e.effect_top,e.rest_y);
                e.px+=unit*((now-e.rest_x)-((now>>band)-(e.rest_x>>band)));
                e.rest_x=now;
                continue;
            }
            if (e.kind==0x3c) {
                secret_pad=e.step_secret(x(),feet()-22,pressed);
                if (e.secret_sound) sounds.push_back(e.secret_sound);
            }
            else if (e.kind==0x2d && e.age==1) {
                const auto& source=activation.source(e.id);
                e.animate_picture(effect_random(source));
            } else e.animate_picture(random);
            continue;
        }
        if (e.role==Role::guard || e.role==Role::walker) {
            if (hurt(e,e.walker.damage,e.walker.hit)) continue;
            int slot=0;
            while (slot<16 && (loose&(1u<<slot))) ++slot;
            auto& w=e.walker;
            const bool big=e.kind==0x4e;
            // The widening view can expose windows on another floor.
            // Keep the scenery intact until the player reaches its row.
            if (w.state==4 && w.phase==1 && unsigned(feet()-22-e.effect_top)>=224) continue;
            auto action=w.state && skip_object(mode,e.kind,tick) ? Walker::none : big ? w.big(e,world,x(),vx,scroll_x,facing_left(),jumping,whip.active,buttons.history&64) :
                              w.tick(e,world,x(),feet()-22,scroll_x,scroll_y,slot<16);
            if (action==Walker::conceal || action==Walker::emerge) {
                const auto& source=activation.source(e.id);
                world.apply(source,action==Walker::emerge);
                if (action==Walker::emerge) {
                    sounds.push_back(0x81);
                    for (const auto& sibling:world.events) {
                        if (sibling.resource!=source.resource || sibling.slot!=source.slot+1 ||
                            sibling.x!=source.x || sibling.behavior!=0xad) continue;
                        for (auto& picture:objects) if (picture.id==sibling.id) picture.age=-1;
                    }
                }
                if (action==Walker::emerge) for (unsigned i=0;i<4;++i) {
                    while (slot<16 && (loose&(1u<<slot))) ++slot;
                    if (slot==16) break;
                    Entity piece{Role::fragment,e.id,0x33,i,e.bank,e.px,e.py};
                    loose|=1u<<slot;
                    piece.slot=slot;
                    piece.step_fragment();
                    created.push_back(piece);
                }
            }
            if (w.state==4 && w.phase<2) continue;
            if (big) {
                if (action==Walker::burst) {
                    for (const auto& b:stage2_data.a_bursts) {
                        while (slot<16 && (loose&(1u<<slot))) ++slot;
                        if (slot==16) break;
                        Entity part{Role::remains,e.id,0x4f,b.start_arg,e.bank,e.px,e.py};
                        part.walker.left=w.left;
                        part.vx=e.x()<x() ? -b.vx : b.vx;
                        part.vy=b.vy; part.delay=b.count;
                        part.slot=slot;
                        loose|=1u<<slot;
                        created.push_back(part);
                    }
                    e.age=-1;
                } else {
                    unsigned struck=attack_hit(e);
                    w.damage.finish(struck);
                    if (!struck) contact(e);
                }
                continue;
            }
            if (action==Walker::clear) { e.age=-1; continue; }
            if (action==Walker::follow) {
                Entity block{Role::block,e.id,0x32,0,e.bank,e.px,e.py};
                block.block.tick(block,world,&e);
                created.push_back(block);
            }
            if (action==Walker::burst) {
                sounds.push_back(0x15);
                Entity piece{Role::debris,e.id,0,0,e.bank,e.px,e.py};
                w.debris(piece);
                piece.step_debris();
                piece.slot=slot;
                loose|=1u<<slot;
                created.push_back(piece);
            }
            if (!w.hit) {
                const auto struck=attack_hit(e);
                w.damage.finish(struck);
                if (!struck) contact(e);
            }
            continue;
        }
        if (e.role==Role::block) {
            if (hurt(e,e.walker.damage,e.block.hit)) continue;
            const Entity* parent=nullptr;
            if (e.block.state==1) for (const auto& candidate:objects)
                if (candidate.role==Role::guard && candidate.id==e.id) { parent=&candidate; break; }
            const unsigned before=e.block.bounces;
            if (!e.block.tick(e,world,parent)) e.age=-1;
            else if (e.block.state<4 && !e.block.hit) {
                const auto struck=attack_hit(e);
                e.walker.damage.finish(struck);
                if (!struck) contact(e);
            }
            if (!before && e.block.bounces) sounds.push_back(0x2c);
            continue;
        }
        if (e.role==Role::breakable && e.family==Family::shaft && e.kind==0x2b) {
            if (e.delay<5) {
                e.delay=strike_kind(e);
                continue;
            }
            sounds.push_back(0x19);
            for (const auto& speed:stage3s_data.break_speeds) {
                Entity heart{Role::drop,e.id,0x84,0,e.bank,e.px,e.py,speed.vx,speed.vy};
                heart.family=e.family;
                if (heart.pickup.tick(heart,world,scroll_y,counters,px,py-22*unit,facing_left()))
                    created.push_back(heart);
            }
            const auto& data=object_tables(e.family);
            for (unsigned i=0;i<6;++i) {
                Entity chip{Role::rubble,e.id,0x9a,i,e.bank,e.px,e.py,
                            data.item_thrown_vx[i],data.item_thrown_vy[i]};
                chip.family=e.family;
                chip.debris.frame=data.item_thrown_frame[1];
                created.push_back(chip);
            }
            e.kind=0x9c; e.role=Role::debris; e.age=0; e.delay=0;
            continue;
        }
        if (e.role==Role::breakable) {
            // Hit testing writes the hit consumed on the next object update.
            const int piece=e.light.tick(e.delay,e.argument,e.flags,released,e.family);
            if (e.light.state) {
                e.delay=strike_kind(e);
                continue;
            }
            if (e.light.kind) {
                Entity drop{Role::drop,e.id,e.light.kind,0,e.bank,e.px,e.py};
                drop.family=e.family;
                drop.delay=e.light.immunity;
                drop.light.kind=e.kind;
                drop.light.pose=e.light.pose;
                created.push_back(drop);
            }
            if (piece<0) { e.age=-1; continue; }
            released|=1u<<piece;
            e.slot=16+piece;
            e.kind=e.light.piece_kind;
            e.py+=e.light.piece_y*unit;
            e.role=Role::debris;
            e.age=0;
            e.step_debris();
            continue;
        }
        // A shattered light leaves its slot in state zero for one tick.
        // objects_run_with skips scroll_axis until the pickup has loaded.
        if (e.light.kind) e.px+=(scroll_x-previous_scroll)*unit;
        e.light.kind=0;
        if (!e.pickup.state) e.flip_priority=behind_scenery(e.x(),e.y());
        if (!e.pickup.tick(e,world,scroll_y,counters,px,py-22*unit,facing_left())) e.age=-1;
        if (e.pickup.sound) sounds.push_back(e.pickup.sound);
    }
    objects.erase(std::remove_if(objects.begin(),objects.end(),[&](const Entity& e) {
        return e.age<0 || e.y()>int(world.height*8)+64;
    }),objects.end());
    objects.insert(objects.end(),created.begin(),created.end());
    if (dying()) return;
    // Hit testing follows object updates, including the transformation tick.
    const auto& body=player_data.animation_hitbox[player_data.animation_hitbox_index[pose()]];
    const int bx=x()+facing*body.dx, by=feet()-22+body.dy;
    for (auto& e:objects) if (e.role==Role::drop && e.kind!=0x9f) {
        e.pickup.overlap(e,bx,by,body.half_w,body.half_h,scroll_x,scroll_y);
    }
}

std::vector<Actor> Play::actors(const Atlas& atlas) const {
    std::vector<Actor> result;
    if (shaft_gate) result.push_back({atlas.at(gate_frame),int(shaft_gate->x),int(shaft_gate->y),false,shaft_gate->resource});
    for (const auto& lift:lifts) {
        const auto& e=*lift.block;
        result.push_back({atlas.at(shaft_base+(e.behavior&127)-0x27),int(e.x),lift.base>>8,false,e.resource});
        result.push_back({atlas.at(shaft_base+lift.pose.frame-0x12),int(e.x),lift.surface>>8,false,e.resource});
    }
    for (const auto& d:drips)
        result.push_back({atlas.at(shaft_base+d.frame-0x12),d.x,d.py>>8,false,d.bank});
    for (const auto& a:arenas) {
        for (const auto& shot:a.shots) if (shot.pose.frame)
            result.push_back({atlas.at(wyvern_base+shot.pose.frame),a.origin+(shot.px>>8),
                              int(a.entry->effect_top)+(shot.py>>8),shot.left,a.body.bank});
        if (a.reward.state && !a.reward.done) {
            const auto& r=a.reward;
            const auto* palette=&atlas.reward_palettes.at(r.script-0x82);
            if (r.pose.frame && r.erosion<8)
                result.push_back({atlas.at(reward_base+17*r.erosion+r.pose.frame-1),
                                  r.body.x(),r.body.y(),false,a.body.bank,0,false,palette,112});
            for (const auto& p:r.pieces) if (p.pose.frame)
                result.push_back({atlas.at(reward_piece+p.pose.frame-0x67),
                                  p.px>>8,p.py>>8,false,a.body.bank,0,false,palette,112});
        }
        if (a.bridge) {
            const auto& b=*a.bridge;
            auto draw=[&](const BridgePart& p,unsigned fade) {
                if (!p.pose.frame || p.py<0 || p.py>=65536) return;
                const auto id=fade ? bridge_fade+std::min(fade,64u)-1 : bridge_base+p.pose.frame;
                result.push_back({atlas.at(id),a.origin+(p.px>>8),int(a.entry->effect_top)+(p.py>>8),
                                  p.left,a.body.bank,p.attr,p.behind});
            };
            for (const auto& p:a.missiles) draw(p,0);
            for (auto it=b.parts.rbegin();it!=b.parts.rend();++it) if (it->state==1) draw(*it,0);
            draw(b.head,b.fade);
        }
        if (a.boss.pose.frame) {
            const auto& b=a.boss;
            const auto sprite=b.fade ? wyvern_fade+std::min(b.fade,64u) : wyvern_base+b.pose.frame;
            result.push_back({atlas.at(sprite),a.body.x(),a.body.y(),b.left,a.body.bank,
                              a.damage.flash ? 0x86u : b.attribute});
        }
    }
    for (const auto& m:motes) for (const auto& p:m.particles) {
        if (!p.pose.frame || (p.fading && !((tick^p.order)&1))) continue;
        result.push_back({atlas.at(mote_base+p.pose.frame-0x0e),p.px/256,p.py/256,false,m.source->resource});
    }
    for (const auto& head:heads) {
        const auto& e=head.body;
        if (e.age<0 || !e.debris.frame || (e.delay && (tick&1))) continue;
        result.push_back({atlas.at(frame(e)),e.x(),e.y(),false,e.bank,e.walker.damage.flash ? 0x86u : 0u});
    }
    for (const auto& chain:chains) for (const auto& e:chain.parts) {
        if (e.age<0 || (e.delay && !((e.argument^tick)&1))) continue;
        result.push_back({atlas.at(frame(e)),e.x(),e.y(),e.walker.left,e.bank,
                          e.walker.damage.flash ? 0x86u : 0u,true});
    }
    for (const auto& e : objects) {
        if (e.role==Role::masonry || (e.role==Role::remains && e.flags && !((e.slot^tick)&1))) continue;
        if (e.role==Role::serpent) {
            const auto& s=e.serpent;
            if (s.base.frame && (!s.dead || (tick&1)))
                result.push_back({atlas.at(serpent_base+s.base.frame),s.base_x/256,s.base_y/256,false,e.bank});
            if (s.head.frame && (!s.dead || s.remaining==64 || (tick&1)))
                result.push_back({atlas.at(frame(e)),e.x(),e.y(),false,e.bank,s.damage.flash ? 0x86u : 0u});
            continue;
        }
        result.push_back({atlas.at(frame(e)),e.x(),e.y(),e.role==Role::flyer ? e.flight.left : e.walker.left,e.bank,(e.walker.damage.flash || e.flight.damage.flash) ? 0x86u : 0u,e.kind==0x2d || e.role==Role::chain_shot || e.flip_priority});
    }
    if (dying() && life!=Life::leap && life!=Life::fall) {
        const auto* palette=atlas.player_palette(11,tick-palette_start);
        for (unsigned i=1;i<death.parts.size();++i) {
            const auto& p=death.parts[i];
            if (!p.frame || !((tick^i)&1)) continue;
            const auto index=piece_base+p.frame-0x62+death.piece_fade;
            result.push_back({atlas.at(index),p.px>>8,p.py>>8,false,1,0,false,palette});
        }
        if (death.body.frame) {
            const auto index=death.scattered ? death_base+death.body_fade : death.body.frame;
            result.push_back({atlas.at(index),x(),feet()-22,facing_left(),1,0,false,palette});
        }
        return result;
    }
    if (spark.frame)
        result.push_back({atlas.at(spark_base+spark.frame-0x7d),spark.x,spark.y,false});
    const auto* palette=atlas.player_palette(palette_script,tick-palette_start);
    if (stopwatch.active) for (const auto& p:stopwatch.pieces) {
        if (!p.frame) continue;
        const bool fading=p.state==6;
        const auto index=fading ? item_base+p.frame : clock_base+p.frame-0x4a;
        result.push_back({atlas.at(index),scroll_x+(p.px>>8),scroll_y+(p.py>>8),false,
                          1,stopwatch.crash && p.state<5 ? 0x85u : 0u,false,
                          fading ? nullptr : &atlas.projectile_palettes[stopwatch.crash ? 1 : 5],0x50});
    }
    for (const auto& k:projectiles) if (k.kind && k.frame) {
        if (k.kind==18) {
            if (!k.marked || !(tick&1)) {
                const auto index=cross_base+k.frame-0x87+k.trail;
                result.push_back({atlas.at(index),scroll_x+(k.px>>8),scroll_y+(k.py>>8),k.left,
                                  1,0,false,&atlas.projectile_palettes[4],0x50});
            }
            continue;
        }
        if (k.kind==19 || k.kind==20) {
            result.push_back({atlas.at(k.frame==0x12 ? item_base+0x12 : chain_tail),k.px>>8,k.py>>8,
                              k.left,1,0,false,&atlas.projectile_palettes[4],0x50});
            continue;
        }
        if (k.kind==17) {
            result.push_back({atlas.at(shield_frame),k.px>>8,k.py>>8,k.left,1,k.trail,false,
                              &atlas.projectile_palettes[3],0x50});
            continue;
        }
        if (k.kind==15) {
            if (((unsigned(&k-projectiles.data())+5)^tick)&1)
                result.push_back({atlas.at(rain_base+(k.frame==0x75)),k.px>>8,k.py>>8,false,1,0,false,
                                  &atlas.projectile_palettes[1],0x50});
            continue;
        }
        if (k.kind==11 || k.kind==13) {
            const unsigned slot=unsigned(&k-projectiles.data())+5;
            if (k.count && !((slot^tick)&1)) continue;
            const auto index=k.kind==11 ? arc_base+k.frame-0x20 :
                k.frame<0x6e ? blade_base+k.frame-0x5b : blade_base+2+k.frame-0x6e;
            result.push_back({atlas.at(index),k.px>>8,k.py>>8,k.left,1,0,false,
                              &atlas.projectile_palettes[k.kind==11 ? 0 : 6],0x50});
            continue;
        }
        if (k.kind==8) {
            const auto slot=unsigned(&k-projectiles.data())+5;
            if (slot==5 || ((slot^tick)&1))
                result.push_back({atlas.at(slot==5 ? item_base+0x12 : chain_tail),k.px>>8,k.py>>8,
                                  k.left,1,0,false,&atlas.projectile_palettes[4],0x50});
            continue;
        }
        if (k.kind==7) {
            result.push_back({atlas.at(held_base+k.frame-0x52),k.px>>8,k.py>>8,k.left,1,0,
                              behind_scenery(k.px>>8,k.py>>8)});
            continue;
        }
        const auto item=k.kind==9 ? 3 : k.kind==10 ? 4 : k.kind==12 ? 5 : k.kind;
        const auto& palette=atlas.projectile_palettes.at(item-2);
        const auto index=item==4 ? flask_base+k.frame-0x55 :
                         item==5 ? volley_base+k.frame-0x39 : arc_base+k.frame-0x20;
        result.push_back({atlas.at(index),k.px>>8,k.py>>8,k.left,
                          1,0,false,&palette,0x50});
    }
    const bool behind=behind_scenery(x(),feet()-22);
    if (companion==129 || (companion && companion<129 && !(tick&1)))
        result.push_back({atlas.at(item_base+0x14),x(),feet()-22,false,1,0,behind});
    if (pose()) result.push_back({atlas.at(pose()),x(),feet()-22,facing_left(),1,0,behind,palette});
    if (whip.frame) {
        Word index=whip.frame>=0x8e ? flash_base+whip.frame-0x8e : whip_base+whip.frame;
        result.push_back({atlas.at(index),x(),feet()-22,facing_left(),1,whip.attribute,behind,palette});
    }
    return result;
}
}
