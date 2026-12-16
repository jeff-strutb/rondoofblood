#include "play.hpp"
#include "pieces.hpp"
#include "footing.hpp"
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
    if (debris.play(stage2_data.c_wait_list)!=Sequence::ended) return true;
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
        const auto number=object_data_stage2.records[e.kind-1].hit_status&7;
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
    const bool walker=e.kind==0x22 || e.kind==0x4e || e.role==Role::segment;
    int ox=e.x()+(walker ? (e.walker.left ? -e.walker.dx : e.walker.dx) : 0);
    int oy=e.y()+(walker ? e.walker.dy : 0);
    int w=walker ? e.walker.half_w : record.hitbox_half_w;
    int h=walker ? e.walker.half_h : (e.kind==0x30 || e.kind==0x9c) ? 22 : record.hitbox_half_h;
    if (e.role==Role::serpent) {
        ox+=e.serpent.dx; oy+=e.serpent.dy;
        w=e.serpent.w; h=e.serpent.h;
    }
    if (e.role==Role::masonry) {
        const auto& piece=town_piece(e.argument);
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
    const auto& record=object_data_stage2.records[e.kind-1];
    if (record.hitbox_on>=2) {
        whip.pending=true;
        whip.ox=e.x()+((e.kind==0x22 || e.kind==0x4e || e.role==Role::segment) ? (e.walker.left ? -e.walker.dx : e.walker.dx) : 0);
        whip.oy=e.y()+((e.kind==0x22 || e.kind==0x4e || e.role==Role::segment) ? e.walker.dy : 0);
        whip.wx=x()+facing*box.dx;
        whip.wy=feet()-22+box.dy;
    }
    return true;
}

unsigned Play::attack_hit(const Entity& e) {
    if (strikes(e)) return 5;
    if (!counters.potion) return 0;
    const auto& box=player_data.animation_hitbox[player_data.animation_hitbox_index[pose()]];
    return intersects(e,x(),feet()-22,facing,box) ? 2 : 0;
}

void Play::contact(const Entity& e) {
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
    const auto& record=object_data_stage2.records[e.kind-1];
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
            const auto event=std::find_if(world.events.begin(),world.events.end(),
                [&](const Event& e){return e.id==o.id;});
            if (event==world.events.end()) continue;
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

void Play::encounters(int previous_scroll,bool scrolling) {

    for (Word id : activation.advance({scroll_x,scroll_y})) {
        const auto& e=*std::find_if(world.events.begin(),world.events.end(),
            [id](const Event& e){return e.id==id;});
        if (e.type!=Type::object && e.type!=Type::candle) continue;
        const Word kind=e.behavior&127;
        Role role;
        if (kind==0x29) { foreground.push_back(&e); continue; }
        if (kind==0x2e) {
            // Both ends of the roof start the same effect.
            const bool active=std::any_of(motes.begin(),motes.end(),[&](const MoteSource& m) {
                return m.source->resource==e.resource && m.source->progress==e.progress;
            });
            if (!active) motes.push_back({&e});
            continue;
        }
        if (kind==0x49) {
            Entity body{Role::head,id,0x4a,0,e.resource,scroll_x*unit,int(e.effect_top)*unit};
            body.effect_top=e.effect_top;
            heads.push_back({{int(e.x),int(e.y)},body});
            continue;
        }
        if (kind==0x35) { chains.emplace_back(e,x()); continue; }
        if (kind==0x2b) role=Role::raft;
        else if (kind==0x24) role=Role::serpent;
        else if (kind==0x17 || kind==0x42) role=Role::masonry;
        else if (kind==1 || kind==0x30 || kind==0x31) role=Role::breakable;
        else if (kind==0x20 || kind==0x3c || kind==0x3f || kind==0x2d) role=Role::decoration;
        else if (kind==0x4e) role=Role::walker;
        else if (kind==0x22) role=e.argument && e.argument<128 ? Role::guard : Role::walker;
        else if (kind==0x45) { emitters.push_back({&e,{}}); continue; }
        else if (kind==0x21) { spawners.push_back({&e,{}}); continue; }
        else continue;
        objects.push_back({role,id,kind,e.argument,e.resource,int(e.x)*unit,int(e.y)*unit});
        objects.back().flags=e.flags;
        if (kind==0x2d) objects.back().effect_top=e.effect_top;
        if (role==Role::breakable) objects.back().light.kind=e.behavior;
    }
    unsigned loose=0,released=0;
    for (const auto& obj:objects) if (obj.slot>=0) {
        if (obj.role==Role::bubble || obj.role==Role::chain_shot || obj.role==Role::flotsam || obj.role==Role::remains || obj.role==Role::puff || obj.role==Role::drop || obj.role==Role::flyer || obj.role==Role::walker || obj.role==Role::fragment || obj.role==Role::rubble) loose|=1u<<obj.slot;
        if (obj.role==Role::debris) {
            if (obj.slot>=16) released|=1u<<(obj.slot-16);
            else loose|=1u<<obj.slot;
        }
    }
    for (auto& m:motes) m.update(random,previous_scroll,scroll_x);
    update_chains(loose);
    update_heads(loose);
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

    unsigned shots=0;
    for (const auto& o:objects) if (o.role==Role::spit) shots|=1u<<o.flags;
    for (auto& emitter:emitters) {
        const auto& source=*emitter.source;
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
    auto reward_kill=[&](const Entity& e,Word kind,int camera,bool eligible) {
        counters.add_points(object_data_stage2.kind_scores[kind-0x20]);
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
    auto hurt=[&](Entity& e,EnemyHit& damage,bool& dead) {
        const bool eligible=damage.pending>=5;
        if (damage.apply(e.kind)) {
            reward_kill(e,e.kind,scroll_x,eligible);
            dead=true;
        }
        if (!damage.pause) return false;
        --damage.pause;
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
            auto action=s.tick(e,distance,random,tick);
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
            if (e.flight.damage.health<0) continue;
            if (source) {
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
            const auto& piece=town_piece(e.argument);
            const auto& route=town_route();
            const unsigned entry=piece.row*16+e.delay;
            if (entry>=route.piece_entry_bytes) throw std::runtime_error("bad masonry hit");
            const auto accepted=e.kind==0x42 ? stage2_data.c_piece_takes_hit[entry] : route.piece_entries[entry];
            if (!accepted) {
                if (e.immunity) --e.immunity;
                else e.delay=strikes(e) ? 5 : 0;
                continue;
            }
            const auto source=std::find_if(world.events.begin(),world.events.end(),
                [&](const Event& event){return event.id==e.id;});
            world.apply(*source,++e.breaks);
            int slot=0;
            for (Word row=0;row<6;++row) {
                while (slot<16 && (loose&(1u<<slot))) ++slot;
                if (slot==16) break;
                loose|=1u<<slot;
                Entity chip{Role::rubble,e.id,0x9a,row,e.bank,e.px,e.py};
                chip.slot=slot;
                chip.debris.frame=object_data_stage2.item_thrown_frame[1];
                chip.vx=object_data_stage2.item_thrown_vx[row];
                chip.vy=object_data_stage2.item_thrown_vy[row];
                created.push_back(chip);
            }
            if (e.breaks<piece.breaks) {
                const auto speed=stage2_data.c_piece_speeds[e.argument][e.breaks-1];
                e.vx=speed.vx; e.vy=speed.vy;
                e.px+=e.vx; e.py+=e.vy;
                e.delay=0; e.immunity=0x18-1;
                continue;
            }
            if (!piece.kind) { e.age=-1; continue; }
            e.kind=piece.kind;
            e.role=Role::drop;
            e.delay=0x18;
            e.age=0;
            continue;
        }
        if (e.role==Role::decoration) {
            if (e.kind==0x3c) secret_pad=e.step_secret(x(),feet()-22,pressed);
            else e.animate_picture(random);
            continue;
        }
        if (e.role==Role::guard || e.role==Role::walker) {
            if (hurt(e,e.walker.damage,e.walker.hit)) continue;
            int slot=0;
            while (slot<16 && (loose&(1u<<slot))) ++slot;
            auto& w=e.walker;
            const bool big=e.kind==0x4e;
            auto action=big ? w.big(e,world,x(),vx,scroll_x,facing_left(),jumping,whip.active,buttons.history&64) :
                              w.tick(e,world,x(),feet()-22,scroll_x,scroll_y,slot<16);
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
            if (!e.block.tick(e,world,parent)) e.age=-1;
            else if (e.block.state<4 && !e.block.hit) {
                const auto struck=attack_hit(e);
                e.walker.damage.finish(struck);
                if (!struck) contact(e);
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
        if (!e.pickup.state) e.flip_priority=behind_scenery(e.x(),e.y());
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
    if (spark.frame)
        result.push_back({atlas.at(spark_base+spark.frame-0x7d),spark.x,spark.y,false});
    const auto* palette=atlas.player_palette(palette_script,tick-palette_start);
    const bool behind=behind_scenery(x(),feet()-22);
    result.push_back({atlas.at(pose()),x(),feet()-22,facing_left(),1,0,behind,palette});
    if (whip.frame) {
        Word index=whip.frame>=0x8e ? flash_base+whip.frame-0x8e : whip_base+whip.frame;
        result.push_back({atlas.at(index),x(),feet()-22,facing_left(),1,whip.attribute,behind,palette});
    }
    return result;
}
}
