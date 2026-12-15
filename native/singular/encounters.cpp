#include "play.hpp"
#include <algorithm>
#include <cmath>
extern "C" {
#include "data/player_data.h"
#include "data/stage2_data.h"
#include "data/object_data.h"
}

namespace singular {
namespace {
constexpr int unit=256;
Word frame(const Entity& e) {
    switch (e.role) {
    case Role::decoration:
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
    case Role::walker: return walker_base+e.walker.pose.frame;
    }
    throw std::runtime_error("unknown pose");
}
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
        if (debris.play(stage2_data.c_sink_list)==Sequence::ended)
            py=rest_y*256+(py&255);
    }
}

bool Entity::step_debris() {
    const unsigned index=kind-0x9b;
    if (index>=OBJECT_DEBRIS_KINDS) throw std::runtime_error("invalid debris kind");
    if (!age++) {
        debris.frame=object_data_stage2.records[(kind-1)&127].frame;
        vy=std::int16_t(object_data_stage2.debris_speeds[index]);
        return true;
    }
    py+=vy;
    return debris.play(object_data_stage2.debris_lists[index])!=Sequence::ended;
}

namespace {
bool intersects(const Entity& e,int x,int y,int facing,const PlayerHitbox& box) {
    const auto& record=object_data_stage2.records[e.kind-1];
    const bool walker=e.kind==0x22;
    int ox=e.x()+(walker ? (e.walker.left ? -e.walker.dx : e.walker.dx) : 0);
    int oy=e.y()+(walker ? e.walker.dy : 0);
    int w=walker ? e.walker.half_w : record.hitbox_half_w;
    int h=walker ? e.walker.half_h : (e.kind==0x30 || e.kind==0x9c) ? 22 : record.hitbox_half_h;
    return std::abs(ox-x-facing*box.dx)<w+box.half_w && std::abs(oy-y-box.dy)<h+box.half_h;
}
}
bool Play::strikes(const Entity& e) {
    if (!whip.box) return false;
    const auto& box=player_data.object_hitboxes[whip.box];
    if (!intersects(e,x(),feet()-22,facing,box)) return false;
    const auto& record=object_data_stage2.records[e.kind-1];
    if (record.hitbox_on>=2) {
        whip.pending=true;
        whip.ox=e.x()+(e.kind==0x22 ? (e.walker.left ? -e.walker.dx : e.walker.dx) : 0);
        whip.oy=e.y()+(e.kind==0x22 ? e.walker.dy : 0);
        whip.wx=x()+facing*box.dx;
        whip.wy=feet()-22+box.dy;
    }
    return true;
}

void Play::contact(const Entity& e) {
    const auto& box=player_data.animation_hitbox[player_data.animation_hitbox_index[pose()]];
    if (recovery || pending_damage || !intersects(e,x(),feet()-22,facing,box)) return;
    const auto& record=object_data_stage2.records[e.kind-1];
    hitter_x=e.x();
    pending_damage=record.byte_1;
    pending_time=player_data.hit_invulnerable_frames[record.byte_0&7];
}

void Play::encounters(int previous_scroll) {

    for (Word id : activation.advance({scroll_x,scroll_y})) {
        const auto& e=*std::find_if(world.events.begin(),world.events.end(),
            [id](const Event& e){return e.id==id;});
        if (e.type!=Type::object && e.type!=Type::candle) continue;
        const Word kind=e.behavior&127;
        Role role;
        if (kind==1 || kind==0x30 || kind==0x31) role=Role::breakable;
        else if (kind==0x20 || kind==0x3f || kind==0x2d) role=Role::decoration;
        else if (kind==0x22) role=e.argument && e.argument<128 ? Role::guard : Role::walker;
        else if (kind==0x21) { spawners.push_back({&e,{}}); continue; }
        else continue;
        objects.push_back({role,id,kind,e.argument,e.resource,int(e.x)*unit,int(e.y)*unit});
        objects.back().flags=e.flags;
        if (role==Role::breakable) objects.back().light.kind=e.behavior;
    }
    unsigned loose=0,released=0;
    for (const auto& obj:objects) if (obj.slot>=0) {
        if (obj.role==Role::walker || obj.role==Role::fragment) loose|=1u<<obj.slot;
        if (obj.role==Role::debris) {
            if (obj.slot>=16) released|=1u<<(obj.slot-16);
            else loose|=1u<<obj.slot;
        }
    }
    for (auto& s : spawners) {
        const auto& e=*s.source;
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

    std::vector<Entity> created;
    for (auto& e : objects) {
        if (e.age<0) continue;
        if (e.role==Role::fragment) { e.step_fragment(); continue; }
        if (e.role==Role::debris) {
            if (!e.step_debris()) e.age=-1;
            continue;
        }
        ++e.age;
        if (e.role==Role::decoration) { e.animate_picture(random); continue; }
        if (e.role==Role::guard || e.role==Role::walker) {
            int slot=0;
            while (slot<16 && (loose&(1u<<slot))) ++slot;
            auto& w=e.walker;
            auto action=w.tick(e,world,x(),feet()-22,scroll_x,scroll_y,slot<16);
            if (action==Walker::conceal || action==Walker::emerge) {
                const auto& source=*std::find_if(world.events.begin(),world.events.end(),
                    [&](const Event& event){ return event.id==e.id; });
                world.apply(source,action==Walker::emerge);
                if (action==Walker::emerge) {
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
            if (action==Walker::clear) { e.age=-1; continue; }
            if (action==Walker::follow) {
                Entity block{Role::block,e.id,0x32,0,e.bank,e.px,e.py};
                block.block.tick(block,world,&e);
                created.push_back(block);
            }
            if (action==Walker::burst) {
                Entity piece{Role::debris,e.id,0,0,e.bank,e.px,e.py};
                w.debris(piece);
                piece.step_debris();
                piece.slot=slot;
                loose|=1u<<slot;
                created.push_back(piece);
            }
            if (!w.hit) {
                if (strikes(e)) w.hit=true;
                else contact(e);
            }
            continue;
        }
        if (e.role==Role::block) {
            const Entity* parent=nullptr;
            if (e.block.state==1) for (const auto& candidate:objects)
                if (candidate.role==Role::guard && candidate.id==e.id) { parent=&candidate; break; }
            if (!e.block.tick(e,world,parent)) e.age=-1;
            else if (e.block.state<4 && !e.block.hit) {
                if (strikes(e)) e.block.hit=true;
                else contact(e);
            }
            continue;
        }
        if (e.role==Role::breakable) {
            // Hit testing writes the hit consumed on the next object update.
            const int piece=e.light.tick(e.delay,e.argument,e.flags,released);
            if (e.light.state) {
                e.delay=strikes(e) ? 5 : 0;
                continue;
            }
            if (e.light.kind) {
                Entity drop{Role::drop,e.id,e.light.kind,0,e.bank,e.px,e.py};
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
        e.light.kind=0;
        if (!e.pickup.tick(e,world,scroll_y,counters,px,py-22*unit,facing_left())) e.age=-1;
    }
    objects.erase(std::remove_if(objects.begin(),objects.end(),[&](const Entity& e) {
        return e.age<0 || e.y()>int(world.height*8)+64;
    }),objects.end());
    objects.insert(objects.end(),created.begin(),created.end());
    // Hit testing follows object updates, including the transformation tick.
    const auto& body=player_data.animation_hitbox[player_data.animation_hitbox_index[pose()]];
    const int bx=x()+facing*body.dx, by=feet()-22+body.dy;
    for (auto& e:objects) if (e.role==Role::drop && e.kind!=0x9f) {
        e.pickup.overlap(e,bx,by,body.half_w,body.half_h,scroll_x,scroll_y);
    }
}

std::vector<Actor> Play::actors(const Atlas& atlas) const {
    std::vector<Actor> result;
    for (const auto& e : objects) {
        result.push_back({atlas.at(frame(e)),e.x(),e.y(),e.walker.left,e.bank,0,e.kind==0x2d});
    }
    if (spark.frame)
        result.push_back({atlas.at(spark_base+spark.frame-0x7d),spark.x,spark.y,false});
    if (!(recovery&2)) {
        result.push_back({atlas.at(pose()),x(),feet()-22,facing_left()});
        if (whip.frame) {
            Word index=whip.frame>=0x8e ? flash_base+whip.frame-0x8e : whip_base+whip.frame;
            result.push_back({atlas.at(index),x(),feet()-22,facing_left(),1,whip.attribute});
        }
    }
    return result;
}
}
