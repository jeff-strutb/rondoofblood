#pragma once
#include <stdexcept>
extern "C" {
#include "data/gate_data.h"
}
namespace singular {
inline const GateRoute& town_route() {
    static const auto& route=[]() -> const GateRoute& {
        for (const auto& r:gate_routes)
            if (r.stage.level==1 && !r.stage.secret && !r.stage.route_second && r.has_pieces) return r;
        throw std::runtime_error("missing town breakable records");
    }();
    return route;
}
inline const TilePieceRecord& town_piece(unsigned index) {
    const auto& r=town_route();
    if (index>=r.piece_count || r.piece_records[index].breaks<1 || r.piece_records[index].breaks>2)
        throw std::runtime_error("unsupported town breakable");
    return r.piece_records[index];
}
}
