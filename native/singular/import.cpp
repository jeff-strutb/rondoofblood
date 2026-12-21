#include "import.hpp"
#include "dispatch.hpp"
#include "pieces.hpp"
#include <stdexcept>
#include <optional>
extern "C" {
#include "data/terrain_data.h"
#include "data/system_lists_data.h"
#include "data/tile_script_data.h"
#include "data/camera_data.h"
#include "data/object_data.h"
}

namespace singular {
namespace {
// The regular route uses overlay 2. Entries 4, 6 and 8 return to the
// same streams as 1, 3 and 5. All three pairs share their source records.
struct Lane {
    Word layout, entry, screen_row;
};
constexpr Lane lanes[] = {{0,0,0}, {1,1,1}, {1,3,0}, {1,5,1}, {1,7,2}, {2,2,1}};

// Resolve the original 64-column video map addresses to absolute town cells.
void compile_changes(Event& e,const Placement& p,const TerrainRoute& route,Word width) {
    const TileScriptRoute* scripts=nullptr;
    for (const auto& r:tile_script_routes)
        if (stage_same_route(route.stage,r.stage)) scripts=&r;
    if (e.family==Family::courtyard) {
        if (!scripts || !scripts->count) throw std::runtime_error("missing courtyard script");
        const auto& script=scripts->scripts[0];
        auto line=script.start;
        Word x=line.column,page=16,colour=16;
        for (auto op=script.ops;op->kind!=TILE_OP_END;++op) {
            switch (op->kind) {
            case TILE_OP_SET_ADDRESS: line=op->place; x=line.column; break;
            case TILE_OP_NEXT_LINE: ++line.row; x=line.column; break;
            case TILE_OP_ATTRIBUTE_LOW: page=op->value&15; break;
            case TILE_OP_PALETTE: colour=op->value&15; break;
            case TILE_OP_ASCENDING:
                for (unsigned i=0;i<op->count;++i,++x) {
                    // Effect 13 samples the second 256-pixel background row.
                    if (line.row<32 || line.row>=60 || x>=64 || colour>=16 || page>=16)
                        throw std::runtime_error("invalid courtyard script address");
                    const Word index=(p.row+line.row-32)*width+p.column+x;
                    const Word kind=op->kinds[i];
                    e.changes[1].push_back({index,{p.resource,page*256+op->value+i,colour},
                        {(p.resource<<8)|kind,route.records[p.layout].values[kind]}});
                }
                break;
            default: throw std::runtime_error("unsupported courtyard tile operation");
            }
        }
        return;
    }
    std::optional<TilePieceRecord> piece;
    if (e.behavior==0x97 || e.behavior==0xc2)
        piece=town_piece(e.argument,e.family,e.behavior);
    const unsigned first=piece ? piece->script : (e.argument>>4)&7;
    const unsigned last=piece ? piece->breaks : 1;
    if (!scripts || first+last>=scripts->count || (p.layout!=1 && e.family!=Family::shaft))
        throw std::runtime_error("unmapped town tile script");
    for (unsigned pass=0;pass<=last;++pass) {
        const auto& script=scripts->scripts[first+pass];
        Word x=script.start.column, y=script.start.row;
        const Word anchor=e.x-p.column*8+p.left*8-(piece ? piece->half_w : 16);
        x+=anchor/512*64;
        const Word above=piece ? piece->half_h : e.behavior==0x4e ? 32 : 24;
        const Word source_y=e.y-p.row*8+p.top*8;
        const Word full_y=source_y+(p.rows ? 32*(source_y/224) : 0);
        y+=((full_y-above)/512)*64;
        if (e.family!=Family::shaft && (x*8!=anchor || y*8+above!=full_y))
            throw std::runtime_error("town script origin differs from source placement");
        const Word first_x=x;
        unsigned palette=16,page=16;
        for (auto op=script.ops;op->kind!=TILE_OP_END;++op) {
            switch (op->kind) {
            case TILE_OP_PALETTE: palette=op->value&15; continue;
            case TILE_OP_ATTRIBUTE_LOW: page=op->value&15; continue;
            case TILE_OP_NEXT_LINE: x=first_x; ++y; continue;
            case TILE_OP_ASCENDING: case TILE_OP_ALTERNATE_UP:
            case TILE_OP_LITERAL: case TILE_OP_REPEAT: case TILE_OP_TILES: break;
            default: throw std::runtime_error("unsupported town tile operation");
            }
            bool literal=op->kind==TILE_OP_LITERAL;
            for (unsigned i=0;i<(literal ? 1u : op->count);++i,++x) {
                if (x<p.left || y<p.top || (p.rows && (y%32>=28 || y/32>=p.rows)) || x>=width-p.column+p.left)
                    throw std::runtime_error("town tile outside source");
                Word index=(p.row+y-p.top-(p.rows ? 4*(y/32) : 0))*width+p.column+x-p.left;
                Word low=op->kind==TILE_OP_TILES ? op->tiles[i] : op->value;
                if (op->kind==TILE_OP_ASCENDING) low+=i;
                if (op->kind==TILE_OP_ALTERNATE_UP) low+=i&1;
                Word pattern=(literal ? op->high&15 : page)*256+low;
                Word colour=literal ? op->high>>4 : palette;
                Word kind=op->kinds[i];
                e.changes[pass].push_back({index,{p.resource,pattern,colour},
                    {(p.resource<<8)|kind,route.records[p.layout].values[kind]}});
            }
        }
    }
}

void import_events(World& world, const Placement& p, const TerrainSection& box,const TerrainRoute& route) {
    if (p.level==1 && p.secret && !p.layout) {
        const auto& objects=p.alternate ? object_data_stage3s : object_data_stage2s;
        Word id=p.first_id;
        if (objects.section_count!=1+p.alternate || p.left || p.top)
            throw std::runtime_error("unexpected boss route layout");
        for (unsigned s=0;s<objects.section_count;++s) {
            const auto& stream=objects.sections[s];
            if (!stream.count || stream.records[stream.count-1].position!=0xffff ||
                stream.axis!=(p.alternate && !s))
                throw std::runtime_error("unexpected boss stream");
            for (unsigned i=0;i+1<stream.count;++i) {
                const auto& r=stream.records[i];
                if (r.handler!=0 && r.handler!=5) throw std::runtime_error("unknown boss action");
                const Word x=stream.axis ? r.across : r.position;
                const Word y=stream.axis ? r.position : r.across;
                if (x>=(p.rows ? p.columns*8 : box.columns*256) ||
                    y>=(p.rows ? p.rows*224 : box.rows*256))
                    throw std::runtime_error("placement cuts a boss record");
                const Type type=(r.kind&127)==1 ? Type::candle : Type::object;
                Event e{id++,type,p.column*8+x,p.row*8+y,1,1,r.kind,r.start_arg,
                        p.resource,r.handler,r.slot,r.flags,r.event};
                e.family=!p.alternate ? Family::courtyard : stream.axis ? Family::shaft : Family::bridge;
                e.scroll_start=p.column*8+(e.family==Family::bridge ? 256 : 0);
                e.scroll_end=p.column*8+512;
                e.effect_top=p.row*8;
                if ((e.family==Family::courtyard && e.behavior==0x21) ||
                    (e.family==Family::shaft && e.behavior==0x97))
                    compile_changes(e,p,route,world.width);
                world.events.push_back(e);
            }
        }
        return;
    }
    if (p.level != 1 || p.alternate || p.secret || p.layout > 2)
        throw std::runtime_error("no stream mapping for this source");
    const auto& data = object_data_stage2;
    if (data.section_count != 9)
        throw std::runtime_error("unexpected Stage 1 entry count");
    for (auto entry : {4,6,8})
        if (data.sections[entry].records != data.sections[entry-3].records)
            throw std::runtime_error("return stream differs from original");

    Word id = p.first_id;
    for (auto lane : lanes) {
        if (lane.layout != p.layout) continue;
        const auto& stream = data.sections[lane.entry];
        if (stream.axis != 0 || !stream.count || stream.records[stream.count-1].position != 0xffff)
            throw std::runtime_error("unexpected Stage 1 stream");
        for (unsigned i = 0; i + 1 < stream.count; ++i) {
            const auto& r = stream.records[i];
            const bool spawn = r.handler == 0 || r.handler == 5;
            if (!spawn && r.handler != 1 && r.handler != 2)
                throw std::runtime_error("unknown Stage 1 action");
            // An object's across coordinate is absolute. A script or list
            // has no across coordinate and applies along its own row.
            const int x = int(r.position) - box.origin_column * 256;
            const int y = int(spawn ? r.across : lane.screen_row * 256) - box.origin_row * 256;
            if (x < 0 || y < 0 || x >= box.columns * 256 || y >= box.rows * 256 || !id)
                throw std::runtime_error("invalid stream coordinate or ID");
            int dx = x - int(p.left * 8);
            int dy = y - int(p.top * 8);
            if (p.rows) {
                // The door trigger at the street's right edge belongs
                // exactly on the first column of the adjoining town.
                if (dx < 0 || dy < 0 ||
                    dy >= int(p.rows * 256) || dy % 256 > 224)
                    throw std::runtime_error("strip cuts a stream record");
                dy -= 32 * (dy / 256);
            }
            Type type = Type::trigger;
            if (spawn) type = (r.kind & 0x7f) == 1 ? Type::candle : Type::object;
            world.events.push_back({id++, type, p.column * tile_size + Word(dx),
                p.row * tile_size + Word(dy), 1, spawn ? 1u : (p.rows ? 224u : 256u),
                Word(spawn ? r.kind : r.number), Word(spawn ? r.start_arg : r.target),
                p.resource, r.handler, r.slot, r.flags, r.event});
            // The lower-town stream replaces only the backdrop and two
            // sprite palettes. Keep the street colours live above it.
            if (r.handler==1 && r.number==0x8b) {
                const auto* script=system_lists[0][1].effect[r.number>>7][r.number&127];
                if (!script || script->forever) throw std::runtime_error("unexpected lower town palette");
                auto& g=world.graphics.back();
                const auto& event=world.events.back();
                for (unsigned k=0;k<script->count;++k) {
                    const auto& entry=script->palettes[k];
                    g.bands.push_back({event.y,event.y+event.height,entry.first,{}});
                    for (unsigned j=0;j<entry.blocks*8u;++j)
                        g.bands.back().values.push_back(source_rgb(entry.colours[j]));
                }
            }
            const bool concealed=(r.kind==0x22 || r.kind==0x4e) && (r.start_arg&128);
            if (spawn && (concealed || r.kind==0x29 || r.kind==0x49 || r.kind==0xad || r.kind==0xae))
                world.events.back().effect_top=world.events.back().y-(r.across&255);
            if (spawn && (concealed || r.kind==0x21 || r.kind==0x34 || r.kind==0x45 || r.kind==0xad || r.kind==0xae)) {
                const auto& source=system_sections[1];
                if (!stage_same_route(route.stage,source.stage) || lane.entry>=source.entry_count ||
                    !source.entries[lane.entry].present || (r.kind==0x21 && !(data.records[r.kind-1].loop_flags&1)))
                    throw std::runtime_error("missing source camera limits");
                const auto& entry=source.entries[lane.entry];
                auto& event=world.events.back();
                const int shift=int(p.column*8)-int(p.left*8)-box.origin_column*256;
                event.scroll_start=shift+entry.x_min_screen*256;
                event.scroll_end=shift+entry.x_max_screen*256;
                if (p.rows && r.kind==0x34) {
                    // Camera mode $12 halves the step three times, then adds
                    // the quarter and eighth for the skyline. Effect 21's
                    // compares at 63 and 71 take effect one scanline later.
                    if (entry.camera_mode!=0x12 || entry.raster_effect!=21)
                        throw std::runtime_error("unexpected street raster");
                    const Word x=event.scroll_start, travel=event.scroll_end-x;
                    const Word y=p.row*8;
                    auto& scroll=world.graphics.back().scroll;
                    scroll.push_back({x,x+travel+256,y,y+64,640,travel,3});
                    scroll.push_back({x,x+travel+256,y+64,y+72,64,travel,4});
                }
            }
            if (spawn && (r.kind==0x97 || r.kind==0xc2 || concealed))
                compile_changes(world.events.back(),p,route,world.width);
        }
    }
}
}

World compile(Word width, Word height, const std::vector<Placement>& placements) {
    World world(width, height);
    for (auto p : placements) {
        const TerrainRoute* route = nullptr;
        const CameraStage* art = nullptr;
        for (const auto& r : terrain_routes)
            if (r.stage.level == p.level && r.stage.route_second == p.alternate && r.stage.secret == p.secret)
                route = &r;
        if (route)
            for (const auto& a : camera_stages)
                if (stage_same_route(a.stage, route->stage)) art = &a;
        if (!art || !route || p.layout >= route->section_count || p.layout >= route->record_count ||
            !route->records[p.layout].present || !p.resource || p.resource > 0xffffff)
            throw std::runtime_error("unknown source or invalid resource");
        const auto& box = route->sections[p.layout];
        const Word source_w = box.columns * 32, source_h = box.rows * 32;
        if (p.rows && (p.top % 32 || p.top >= source_h || p.left >= source_w ||
            p.rows > (source_h - p.top)/32 || p.columns > source_w - p.left))
            throw std::runtime_error("strip outside source");
        const Word w = p.rows ? p.columns : source_w, h = p.rows ? p.rows * 28 : source_h;
        if (!w || !h || w > width || h > height || p.column > width - w || p.row > height - h)
            throw std::runtime_error("source does not fit");
        world.graphics.push_back(graphics(p));
        if (p.first_id) import_events(world, p, box,*route);
        for (Word y = 0; y < h; ++y) for (Word x = 0; x < w; ++x) {
            const Word sx = x + p.left;
            const Word sy = y + p.top + (p.rows ? (y / 28) * 4 : 0);
            const auto screen = box.screens[(sy / 32) * box.columns + sx / 32];
            if (screen >= route->set_count || screen >= art->block_set_count)
                throw std::runtime_error("unmapped source screen");
            const Word block = ((sy / 4) % 8) * 8 + (sx / 4) % 8;
            const Word cell = (sy % 4) * 4 + sx % 4;
            const auto& set = art->block_sets[screen];
            const auto bank = (set.bank_bits[block / 8] >> (block % 8)) & 1;
            const auto tile = art->banks[bank]->block[set.numbers[block]][cell];
            const auto kind = route->blocks[route->sets[screen].block[block]].kind[cell];
            const auto i = (p.row + y) * width + p.column + x;
            if (world.background[i].resource) throw std::runtime_error("overlapping placements");
            world.background[i] = {p.resource, tile.tile, tile.palette};
            auto& terrain=world.terrain[i];
            terrain={(p.resource << 8) | kind, route->records[p.layout].values[kind]};
            if (p.rows) {
                terrain.rows_left=28-y%28;
                if (terrain.rows_left!=1) continue;
                // Reduce the four cropped rows to the result of the downward
                // probe. The last visible tile can still change during play.
                Word above=0;
                for (Word row=28;row<32;++row) {
                    const auto below=route->sets[screen].block[(row/4)*8+(sx/4)%8];
                    const auto index=route->blocks[below].kind[4*(row%4)+sx%4];
                    const auto attr=route->records[p.layout].values[index];
                    if (attr&1) {
                        if (row==28) terrain.drop_end=DropEnd::check_last_tile;
                        else if (!(above&5)) terrain.drop_end=DropEnd::clear;
                        break;
                    }
                    above=attr;
                }
            }
        }
    }
    for (auto& e:world.events) if (e.family==Family::courtyard)
        for (const auto& c:e.changes[1])
            e.changes[0].push_back({c.index,world.background.at(c.index),world.terrain.at(c.index)});
    for (const auto& p:placements) if (p.level==1 && p.alternate && p.secret && p.first_id) {
        const auto& route=system_sections[14];
        const auto& start=route.entries[0];
        if (!route.stage.route_second || !route.stage.secret || !start.present || start.camera_mode!=1)
            throw std::runtime_error("invalid shaft entry");
        const Word left=p.column*8+start.x,top=p.row*8+start.y;
        for (auto& gate:world.events)
            if (gate.family==Family::town && gate.behavior==0x99 && gate.argument==4)
                gate.destination={left+start.start_x,top+start.start_y+22,left,top};
    }
    // The returning town stream preloads three objects in the first
    // corridor screen. Keep the corridor records after proving identity.
    for (const auto& p : placements) if (p.rows && p.first_id && p.layout == 1) {
        auto& events = world.events;
        for (auto it = events.begin(); it != events.end();) {
            if (it->resource != p.resource || it->x < (p.column+p.columns)*8) {
                ++it;
                continue;
            }
            bool matched = false;
            for (const auto& other : events)
                if (other.resource != it->resource && other.x == it->x && other.y == it->y &&
                    other.type == it->type && other.handler == it->handler &&
                    other.behavior == it->behavior && other.argument == it->argument &&
                    other.flags == it->flags) matched = true;
            if (!matched) throw std::runtime_error("unmatched overlap at corridor");
            it = events.erase(it);
        }
    }
    validate_streams(world);
    for (const auto& e:world.events) world.apply(e,false);
    world.animate(0,15);
    return world;
}
}
