#pragma once
#include "world.hpp"
#include <istream>
#include <stdexcept>
namespace singular {
constexpr int frame_width=192, frame_height=256, origin_y=128;
using Frame = std::array<std::uint16_t,frame_width*frame_height>;
constexpr Word whip_base=128, item_base=160, walker_base=240, street_base=304, picture_base=336;
constexpr Word flash_base=356, spark_base=360, rise_base=362, frame_count=386;
class Atlas {
    std::vector<Frame> frames;
public:
    explicit Atlas(std::istream& in) : frames(frame_count) {
        if (!in.read(reinterpret_cast<char*>(frames.data()),frames.size()*sizeof(Frame)) ||
            in.peek()!=std::char_traits<char>::eof())
            throw std::runtime_error("invalid sprite atlas");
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
