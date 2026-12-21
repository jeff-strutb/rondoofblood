#pragma once
#include "world.hpp"
#include <stdexcept>
#include <string>

namespace singular {
// Some stream records describe work owned by the map, atlas or another
// entity. Resolve those alongside spawns so no record falls through.
enum class Action {
    palette, upload, old_transition, old_scroll_limit, transfer,
    water, shaft_animation, courtyard_lock, platform_rider,
    platform, boss, scenery, light, cache, masonry, raft, serpent,
    walker, guard, flyer_source, walker_source, foreground, motes, head, chain
};

inline Action action_for(const Event& e) {
    if (e.type==Type::trigger && e.family==Family::town) {
        if (e.handler==1 && e.behavior>=0x86 && e.behavior<=0x8b) return Action::palette;
        if (e.handler==2 && e.behavior>=0x83 && e.behavior<=0x85) return Action::upload;
    }
    if ((e.type==Type::object || e.type==Type::candle) && (e.handler==0 || e.handler==5)) {
        switch (e.family) {
        case Family::town:
            switch (e.behavior) {
            case 0x81: case 0xb0: case 0xb1: return Action::light;
            case 0x97: case 0xc2: return Action::masonry;
            case 0xa0: case 0x3c: case 0xbf: case 0xad: return Action::scenery;
            case 0x22: return e.argument && e.argument<128 ? Action::guard : Action::walker;
            case 0x4e: return Action::walker;
            case 0x21: return Action::walker_source;
            case 0x45: return Action::flyer_source;
            case 0x24: return Action::serpent;
            case 0x29: return Action::foreground;
            case 0x2b: return Action::raft;
            case 0x34: return Action::water;
            case 0x35: return Action::chain;
            case 0x49: return Action::head;
            case 0xae: return Action::motes;
            case 0x99: return e.destination.feet ? Action::transfer : Action::old_transition;
            case 0xbe: return Action::old_scroll_limit;
            // Door controls, forced exit walk and script linked to the old door.
            case 0x41: case 0x48: case 0xa7: case 0xa8: case 0xaa: case 0xc4:
                return Action::old_transition;
            }
            break;
        case Family::courtyard:
            switch (e.behavior) {
            case 0x21: return Action::courtyard_lock;
            case 0x24: return Action::boss;
            case 0x27: return Action::light;
            case 0xa0: return Action::scenery;
            }
            break;
        case Family::shaft:
            switch (e.behavior) {
            case 0x81: return Action::light;
            case 0x97: return Action::masonry;
            case 0x99: return Action::old_transition;
            case 0xa1: return Action::shaft_animation;
            case 0xa7: case 0xa8: return Action::platform;
            case 0xa9: case 0xaa: return Action::platform_rider;
            case 0xab: return Action::cache;
            case 0xac: return Action::scenery;
            }
            break;
        case Family::bridge:
            if (e.behavior==0x24) return Action::boss;
            if (e.behavior==0xac) return Action::scenery;
            break;
        }
    }
    throw std::runtime_error("unmapped source event "+std::to_string(e.id)+
        " family "+std::to_string(Word(e.family))+" handler "+std::to_string(e.handler)+
        " behavior "+std::to_string(e.behavior));
}

inline const Event& lift_partner(const World& world,const Event& source) {
    const bool rider=action_for(source)==Action::platform_rider;
    const Event* match=nullptr;
    for (const auto& candidate:world.events) {
        if (candidate.family!=source.family || candidate.resource!=source.resource) continue;
        const auto& block=rider ? candidate : source;
        const auto& surface=rider ? source : candidate;
        if (block.slot+8!=surface.slot || block.behavior+2!=surface.behavior) continue;
        if (block.argument>=4 || block.x!=surface.x || block.y!=surface.y || match)
            throw std::runtime_error("invalid platform pair at event "+std::to_string(source.id));
        match=&candidate;
    }
    if (!match) throw std::runtime_error("unpaired platform event "+std::to_string(source.id));
    return *match;
}

inline void validate_streams(const World& world) {
    for (const auto& e:world.events) {
        if (e.type==Type::start || e.type==Type::stair) continue;
        const auto action=action_for(e);
        if (action==Action::platform || action==Action::platform_rider) lift_partner(world,e);
    }
}
}
