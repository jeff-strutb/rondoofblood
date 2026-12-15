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
constexpr Word flash_base=356, spark_base=360, rise_base=362, flight_base=386, serpent_base=391, big_base=432, secret_base=552, raft_base=560, plank_base=564, frame_count=571;
class Atlas {
    std::vector<Frame> frames;
public:
    explicit Atlas(std::istream& in) : frames(frame_count) {
        auto read=[&]() {
            unsigned lo=in.get(),hi=in.get();
            if (!in) throw std::runtime_error("truncated sprite atlas");
            return int(lo+256*hi);
        };
        if (read()!=0x5341 || read()!=1 || read()!=frame_count)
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
        if (in.peek()!=std::char_traits<char>::eof()) throw std::runtime_error("trailing sprite data");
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
};
}
