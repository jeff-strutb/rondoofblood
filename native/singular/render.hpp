#pragma once
#include "actor.hpp"

namespace singular {
struct View {
    std::int32_t x, y;
    Word width, height; // extent in world pixels
};
// RGB8 pixels in row order. Sampling uses one world-space transform.
std::vector<std::uint8_t> render(const World&, View, Word width, Word height, const std::vector<Actor>& actors = {});
}
