#include "activation.hpp"
#include <algorithm>

namespace singular {
Activation::Activation(const World& world) {
    for (const auto& e : world.events) {
        by_id.emplace(e.id,&e);
        if (e.type == Type::object || e.type == Type::candle || e.type == Type::enemy ||
            e.type == Type::item || e.type == Type::trigger)
            (e.family==Family::shaft ? vertical : ordered).push_back(&e);
    }
    std::stable_sort(vertical.begin(),vertical.end(),[](auto a,auto b){ return a->y<b->y; });
    std::stable_sort(ordered.begin(), ordered.end(),
        [](auto a, auto b) { return a->x < b->x; });
}

const Event* Activation::find(Word id) const {
    auto it=by_id.find(id);
    return it==by_id.end() ? nullptr : it->second;
}

void Activation::retire(Word id) {
    issued.erase(id);
}

std::vector<Word> Activation::advance(PlayPosition now) {
    using Position = std::int64_t;
    constexpr Position behind = 64, ahead = 320;
    const Position left = now.left, top = now.top;
    // stream.c tests abs(record - leading edge) < abs(pixel speed).
    // A two-pixel scroll can therefore activate one pixel beyond the edge.
    auto extension=[](Position speed) {
        return speed>1 ? speed-1 : Position{0};
    };
    const Position dx=started ? left-previous.left : 0;
    const Position dy=started ? top-previous.top : 0;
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
    const auto first = lower(left - behind - extension(-dx));
    const auto end = lower(left + ahead + extension(dx) + 1);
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
    auto vertical_visit=[&](const Event& e) {
        // The shaft stream sorts by Y and can place objects beyond the
        // shaft itself. Its across coordinate does not gate activation.
        auto inside=[&](PlayPosition view,Position speed) {
            return Position(view.left)<Position(e.scroll_start)+256 &&
                Position(view.left)+256>e.scroll_start &&
                Position(e.y)>=Position(view.top)-behind-extension(-speed) &&
                Position(e.y)<=Position(view.top)+ahead+extension(speed);
        };
        if (inside(now,dy) && !(started && inside(previous,0)) && issued.insert(e.id).second)
            result.push_back(e.id);
    };
    if (started && top<previous.top) {
        for (auto i=vertical.rbegin();i!=vertical.rend();++i) vertical_visit(**i);
    } else {
        for (const auto* e:vertical) vertical_visit(*e);
    }
    previous = now;
    started = true;
    return result;
}
}
