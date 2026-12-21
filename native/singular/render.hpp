#pragma once
#include "actor.hpp"

namespace singular {
struct View {
    std::int32_t x, y;
    Word width, height; // extent in world pixels
    unsigned flash=0;
    // Original 16.8 play camera origin, shared with the overview.
    int follow_x=0;
    unsigned fraction=0;
};
// RGB8 pixels in row order. Sampling uses one world-space transform.
std::vector<std::uint8_t> render(const World&, View, Word width, Word height, const std::vector<Actor>& actors = {});
}
