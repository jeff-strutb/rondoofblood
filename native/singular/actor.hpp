#pragma once
#include "world.hpp"
#include <istream>
#include <stdexcept>
namespace singular {
struct Frame {
    int x=0,y=0,width=0,height=0;
    std::vector<std::uint16_t> pixels;
};
constexpr Word whip_base=128, item_base=160, walker_base=240, street_base=304, picture_base=336;
constexpr Word flash_base=356, spark_base=360, rise_base=362, flight_base=386, serpent_base=391, big_base=432, secret_base=552, raft_base=560, plank_base=564, chain_base=571, head_base=579, mote_base=592, arc_base=597, flask_base=622, volley_base=634, held_base=651, chain_tail=654, clock_base=655, blade_base=663, rain_base=672, shield_frame=674, cross_base=675, hud_base=744;
constexpr Word death_base=745, piece_base=death_base+65, stock_base=piece_base+75, court_base=stock_base+4, court_light=court_base+5, wyvern_base=court_light+4, wyvern_fade=wyvern_base+64, court_burst=wyvern_fade+65, gauge_frame=court_burst+24, reward_base=gauge_frame+1, reward_piece=reward_base+17*9, shaft_base=reward_piece+5, gate_frame=shaft_base+9, bridge_base=gate_frame+1;
constexpr Word bridge_fade=bridge_base+129, frame_count=bridge_fade+64;
using SpritePalette=std::array<Word,16>;
constexpr unsigned player_scripts[]={8,9,11,12,17,18,19,20};
class Atlas {
    struct Cycle {
        unsigned duration=0,rounds=0;
        std::vector<SpritePalette> frames;
    };
    std::array<Cycle,21> cycles;
    std::vector<Frame> frames;
public:
    std::array<SpritePalette,7> projectile_palettes{};
    std::array<SpritePalette,15> reward_palettes{};
    struct Tint { int address,colour; };
    std::array<Tint,24> hud_tints{};
    explicit Atlas(std::istream& in) : frames(frame_count) {
        auto read=[&]() {
            unsigned lo=in.get(),hi=in.get();
            if (!in) throw std::runtime_error("truncated sprite atlas");
            return int(lo+256*hi);
        };
        if (read()!=0x5341 || read()!=7 || read()!=frame_count)
            throw std::runtime_error("incompatible sprite atlas");
        for (auto& frame:frames) {
            frame.x=read()-128; frame.y=read()-128;
            frame.width=read(); frame.height=read();
            // Signed byte offsets and parts of at most 32 by 64 pixels.
            if (frame.x>127 || frame.y>127 || frame.x+frame.width>159 ||
                frame.y+frame.height>191 || (!frame.width)!=(!frame.height))
                throw std::runtime_error("invalid sprite bounds");
            frame.pixels.resize(frame.width*frame.height);
            for (auto& ink:frame.pixels) {
                int value=read();
                if (value>=512) throw std::runtime_error("invalid sprite pixel");
                ink=value;
            }
        }
        for (unsigned script:player_scripts) {
            auto& cycle=cycles[script];
            cycle.duration=read()+1;
            cycle.rounds=read();
            unsigned count=read();
            if (!count || count>63) throw std::runtime_error("bad palette cycle");
            cycle.frames.resize(count);
            for (auto& palette:cycle.frames) for (auto& colour:palette) {
                Word low=read();
                colour=low|(Word(read())<<16);
                if (colour>0xffffff) throw std::runtime_error("invalid sprite colour");
            }
        }
        for (auto& table:projectile_palettes) for (auto& colour:table) {
            Word low=read();
            colour=low|(Word(read())<<16);
            if (colour>0xffffff) throw std::runtime_error("invalid projectile colour");
        }
        for (unsigned i=6;i<=23;++i) {
            auto& tint=hud_tints[i];
            tint={read(),read()};
            if (tint.address>511 || tint.colour>511) throw std::runtime_error("invalid HUD tint");
        }
        for (auto& table:reward_palettes) for (auto& colour:table) {
            Word low=read();
            colour=low|(Word(read())<<16);
            if (colour>0xffffff) throw std::runtime_error("invalid reward colour");
        }
        if (in.peek()!=std::char_traits<char>::eof()) throw std::runtime_error("trailing sprite data");
    }
    const SpritePalette* player_palette(unsigned script,Word age) const {
        if (!script) return nullptr;
        const auto& cycle=cycles.at(script);
        if (cycle.frames.empty()) throw std::runtime_error("unknown player palette");
        const auto step=age/cycle.duration;
        // A finished list leaves its last palette in place.
        if (cycle.rounds && step/cycle.frames.size()>=cycle.rounds) return &cycle.frames.back();
        return &cycle.frames[step%cycle.frames.size()];
    }
    const Frame& at(Word i) const { return frames.at(i); }
};
struct Actor {
    const Frame& frame;
    int x, y;
    bool left;
    Word resource=1;
    unsigned attribute=0;
    bool flip_priority=false;
    const SpritePalette* palette=nullptr;
    unsigned palette_base=0;
};
}
