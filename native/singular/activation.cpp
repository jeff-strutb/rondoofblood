#include "activation.hpp"
#include <algorithm>

namespace singular {
Activation::Activation(const World& world) {
    for (const auto& e : world.events) {
        if (e.type == Type::object || e.type == Type::candle || e.type == Type::enemy ||
            e.type == Type::item || e.type == Type::trigger)
            ordered.push_back(&e);
    }
    std::stable_sort(ordered.begin(), ordered.end(),
        [](auto a, auto b) { return a->x < b->x; });
}

void Activation::retire(Word id) {
    issued.erase(id);
}

std::vector<Word> Activation::advance(PlayPosition now) {
    using Position = std::int64_t;
    constexpr Position behind = 64, ahead = 320;
    const Position left = now.left, top = now.top;
    const bool reverse = started && left < previous.left;
    std::vector<Word> result;
    auto visit = [&](const Event& e) {
        const Position y = e.y, bottom = y + e.height;
        // The source stream spans a 256-pixel row, including pixels
        // outside the rendered picture. Stay independent of display crops.
        if (bottom <= top || y >= top + 256) return;
        const Position x = e.x;
        const bool was_inside = started && x >= Position(previous.left) - behind &&
            x <= Position(previous.left) + ahead && bottom > previous.top &&
            y < Position(previous.top) + 256;
        if (was_inside) return;
        if (issued.insert(e.id).second) result.push_back(e.id);
    };
    auto lower = [&](Position x) {
        return std::lower_bound(ordered.begin(), ordered.end(), x,
            [](const Event* e, Position value) { return e->x < value; });
    };
    const auto first = lower(left - behind), end = lower(left + ahead + 1);
    if (!started) {
        // Initial walk is forward from the scroll, then backward behind it.
        const auto center = lower(left);
        for (auto i = center; i != end; ++i) visit(**i);
        for (auto i = center; i != first;) visit(**--i);
    } else if (reverse) {
        for (auto i = end; i != first;) visit(**--i);
    } else {
        for (auto i = first; i != end; ++i) visit(**i);
    }
    previous = now;
    started = true;
    return result;
}
}
