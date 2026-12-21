#pragma once
#include <stdexcept>
#include <iterator>
#include "world.hpp"
extern "C" {
#include "data/gate_data.h"
#include "data/stage2_data.h"
}
namespace singular {
inline const GateRoute& town_route(Family family=Family::town) {
    for (const auto& route:gate_routes)
        if (route.stage.level==1 && route.stage.secret==(family==Family::shaft) &&
            route.stage.route_second==(family==Family::shaft) && route.has_pieces) return route;
    throw std::runtime_error("missing breakable records");
}
inline TilePieceRecord town_piece(unsigned index,Family family,unsigned kind) {
    if ((kind&127)==0x42) {
        if (index>=std::size(stage2_data.c_piece_records))
            throw std::runtime_error("invalid passage record");
        const auto& p=stage2_data.c_piece_records[index];
        return {p.hits,p.half_w,p.half_h,p.script,p.row,p.kind,{}};
    }
    const auto& r=town_route(family);
    if (index>=r.piece_count || r.piece_records[index].breaks<1 || r.piece_records[index].breaks>2)
        throw std::runtime_error("unsupported town breakable");
    return r.piece_records[index];
}
}
