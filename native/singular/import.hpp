#pragma once
#include "world.hpp"

namespace singular {
// The destination is the top left of the source bounding box, in tiles.
struct Placement {
    Word level, alternate, secret, layout, column, row, resource;
    Word first_id = 0;
    Word left = 0, top = 0, columns = 0, rows = 0;
};
constexpr Word source_rgb(Word packed) {
    auto channel=[](Word v) { return ((v&7)*255+3)/7; };
    return (channel(packed>>3)<<16) | (channel(packed>>6)<<8) | channel(packed);
}
Graphics graphics(const Placement& source);
World compile(Word width, Word height, const std::vector<Placement>& placements);
}
