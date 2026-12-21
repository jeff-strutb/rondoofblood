#include "world.hpp"
#include <istream>
#include <algorithm>
#include <ostream>
#include <stdexcept>
#include <unordered_set>
#include <unordered_map>

namespace singular {
namespace {
constexpr Word magic = 0x4c475353; // SSGL
constexpr Word version = 11;
constexpr Word max_colours=1u<<24;
constexpr Word max_events = 1u << 20;

void require(bool valid, const char* reason) {
    if (!valid) throw std::runtime_error(reason);
}

std::size_t cells(Word w, Word h) {
    require(w && h && w <= (1u << 26) / h, "invalid world dimensions");
    return std::size_t(w) * h;
}

void validate(const World& w) {
    const auto n = cells(w.width, w.height);
    require(w.background.size() == n && w.terrain.size() == n, "grid size mismatch");
    require(w.events.size() <= max_events, "too many events");
    std::unordered_set<Word> ids;
    std::unordered_map<Word,std::size_t> palettes;
    for (const auto& g : w.graphics) {
        require(g.colours.size()>=512 && g.colours.size()<=max_colours && !(g.colours.size()%16),
                "invalid colour count");
        palettes.emplace(g.id,g.colours.size()/16);
        require(g.id && ids.insert(g.id).second, "duplicate graphics resource");
        for (const auto& track : g.tracks) {
            require(track.ticks && !track.samples.empty() && track.samples.size() <= 65536,
                    "invalid animation length");
            if (track.target == Target::colour) {
                require(track.index < g.colours.size(), "invalid colour index");
                for (auto c : track.samples) require(c <= 0xffffff, "invalid animated colour");
            } else {
                require(track.index<g.rows.size(),"invalid animated row");
                require(track.target==Target::wave || track.target==Target::pattern ||
                        (track.target==Target::vertical && track.samples.size()==16 && track.ticks==1),
                        "invalid row animation");
            }
        }
        require(g.scroll.size()<=512,"too many scroll bands");
        for (const auto& b:g.scroll) {
            require(b.left<b.right && b.right<=w.width*8 && b.top<b.bottom && b.bottom<=w.height*8 &&
                    b.rate<=8 && b.speed<=256 && b.period && b.period<=b.right-b.left && b.travel<=b.right-b.left,
                    "invalid scroll band");
        }
        require(g.bands.size()<=512,"too many palette bands");
        for (const auto& band:g.bands) {
            require(band.top<band.bottom && band.bottom<=w.height*tile_size &&
                    band.first<g.colours.size() && !band.values.empty() && band.values.size()<=g.colours.size()-band.first,
                    "invalid palette band");
            for (auto c:band.values) require(c<=0xffffff,"invalid band colour");
        }
        for (auto c : g.colours) require(c <= 0xffffff, "invalid colour");
    }
    for (auto t : w.background)
        require((!t.resource || (ids.count(t.resource) && t.palette<palettes.at(t.resource))) && t.pattern < 2048,
                "invalid tile reference");
    for (std::size_t i=0;i<n;++i) {
        const auto& cell=w.terrain[i];
        require(cell.rows_left<=28 && cell.rows_left<=w.height-i/w.width &&
                (cell.rows_left<=1 || w.terrain[i+w.width].rows_left==cell.rows_left-1) &&
                (cell.rows_left==1 || cell.drop_end==DropEnd::blocked) &&
                cell.drop_end<=DropEnd::clear,"invalid stair probe");
    }
    ids.clear();
    for (const auto& e : w.events) {
        require(e.id && ids.insert(e.id).second, "invalid or duplicate event ID");
        require(e.type >= Type::enemy && e.type <= Type::stair, "unknown event type");
        require(e.width && e.height && e.x < w.width * tile_size && e.y < w.height * tile_size &&
                e.width <= w.width * tile_size - e.x && e.height <= w.height * tile_size - e.y,
                "event outside world");
        for (const auto& cells:e.changes) {
            require(cells.size()<=n,"too many tile changes");
            for (const auto& c:cells)
                require(c.index<n && c.tile.resource==e.resource && e.resource &&
                    w.background[c.index].resource==e.resource && c.tile.pattern<2048 &&
                    c.tile.palette<palettes.at(e.resource) && (c.terrain.material>>8)==e.resource &&
                    c.terrain.attribute<256,"invalid tile change");
        }
        const auto& to=e.destination;
        if (to.x || to.feet || to.left || to.top) {
            require(e.type==Type::object && e.behavior==0x99 && to.x<w.width*8 &&
                    to.feet<w.height*8 && to.left<=to.x && to.x-to.left<256 &&
                    to.top<=to.feet && to.feet-to.top<256 &&
                    (w.terrain[w.index(to.x,to.feet)].attribute&1),"invalid door destination");
        }
        require(e.family<=Family::bridge,"invalid object family");
        require(e.effect_top<=e.y,"invalid effect origin");
        require(e.scroll_start<=e.scroll_end && e.scroll_end<w.width*8,"invalid scroll interval");
        if (e.type == Type::stair)
            require(e.behavior <= 1 && e.argument && e.argument % 8 == 0 &&
                e.argument < w.height*8-e.y &&
                (e.behavior ? e.argument < w.width*8-e.x : e.argument <= e.x),
                "invalid stair endpoints");
    }
}
}

World::World(Word w, Word h) : width(w), height(h), background(cells(w,h)), terrain(background.size()) {}

std::size_t World::index(Word x, Word y) const {
    if (x / tile_size >= width || y / tile_size >= height)
        throw std::out_of_range("world position");
    return std::size_t(y / tile_size) * width + x / tile_size;
}

void World::apply(const Event& event,unsigned pass) {
    for (const auto& c:event.changes.at(pass)) {
        background.at(c.index)=c.tile;
        auto& cell=terrain.at(c.index);
        cell.material=c.terrain.material;
        cell.attribute=c.terrain.attribute;
    }
}

int ScrollBand::offset(int camera,std::uint64_t tick,unsigned fraction) const {
    const auto move=std::clamp<std::int64_t>((std::int64_t(camera)-left)*256+fraction,
                                             0,std::int64_t(travel)*256);
    const auto drift=(tick%(std::uint64_t(period)*256))*speed;
    const auto sample=(move*rate/8+drift)/256;
    return int(sample%period)-int(move/256)+wave[(tick>>3)&7];
}

void World::animate(std::uint64_t tick, Word wave, Word vertical) {
    animation_tick=tick;
    for (auto& g : graphics) for (const auto& t : g.tracks) {
        const auto clock = t.target==Target::vertical ? vertical : t.target==Target::wave ? wave : tick;
        const auto value = t.samples[(clock / t.ticks) % t.samples.size()];
        if (t.target != Target::colour) g.rows[t.index] = value;
        else g.colours[t.index] = value;
    }
}

void World::write(std::ostream& out) const {
    validate(*this);
    auto put = [&](Word v) {
        for (unsigned shift = 0; shift < 32; shift += 8)
            out.put(static_cast<char>((v >> shift) & 255));
    };
    put(magic); put(version); put(width); put(height); put(Word(events.size())); put(Word(graphics.size()));
    for (auto t : background) { put(t.resource); put(t.pattern); put(t.palette); }
    for (auto t : terrain) { put(t.material); put(t.attribute); put(t.rows_left); put(Word(t.drop_end)); }
    for (const auto& e : events) {
        put(e.id); put(Word(e.type)); put(e.x); put(e.y);
        put(e.width); put(e.height); put(e.behavior); put(e.argument);
        put(e.resource); put(e.handler); put(e.slot); put(e.flags); put(e.progress); put(e.scroll_start); put(e.scroll_end); put(e.effect_top); put(Word(e.family));
        put(e.destination.x); put(e.destination.feet); put(e.destination.left); put(e.destination.top);
        for (const auto& cells:e.changes) {
            put(Word(cells.size()));
            for (const auto& c:cells) {
                put(c.index); put(c.tile.resource); put(c.tile.pattern); put(c.tile.palette);
                put(c.terrain.material); put(c.terrain.attribute);
            }
        }
    }
    for (const auto& g : graphics) {
        put(g.id);
        put(Word(g.colours.size()));
        for (auto c : g.colours) put(c);
        for (auto row : g.rows) put(row);
        put(Word(g.scroll.size()));
        for (const auto& b:g.scroll) {
            put(b.left); put(b.right); put(b.top); put(b.bottom);
            put(b.period); put(b.travel); put(b.rate); put(b.speed);
            for (auto value:b.wave) put(int(value)+32768);
        }
        put(Word(g.bands.size()));
        for (const auto& band:g.bands) {
            put(band.top); put(band.bottom); put(band.first); put(Word(band.values.size()));
            for (auto c:band.values) put(c);
        }
        put(Word(g.tracks.size()));
        for (const auto& t : g.tracks) {
            put(Word(t.target)); put(t.index); put(t.ticks); put(Word(t.samples.size()));
            for (auto v : t.samples) put(v);
        }
    }
    require(bool(out), "world write failed");
}

World World::read(std::istream& in) {
    auto get = [&]() {
        Word v = 0;
        for (unsigned shift = 0; shift < 32; shift += 8) {
            int b = in.get();
            require(b != std::char_traits<char>::eof(), "truncated world");
            v |= Word(b) << shift;
        }
        return v;
    };
    require(get() == magic && get() == version, "unsupported world format");
    const Word w = get(), h = get(), count = get(), banks = get();
    require(count <= max_events, "too many events");
    const auto bytes = cells(w,h) * std::uint64_t(28) + count * std::uint64_t(96)
        + banks * std::uint64_t(4 * (5 + 512 + 2048 * 8));
    const auto start = in.tellg();
    in.seekg(0, std::ios::end);
    require(start >= 0 && in.tellg() - start >= std::streamoff(bytes), "wrong world size");
    in.seekg(start);
    World world(w,h);
    for (auto& t : world.background) t = {get(), get(), get()};
    for (auto& t : world.terrain) t = {get(), get(), get(), DropEnd(get())};
    world.events.resize(count);
    for (auto& e : world.events) {
        e = {get(), Type(get()), get(), get(), get(), get(), get(), get(),
             get(), get(), get(), get(), get()};
        e.scroll_start=get(); e.scroll_end=get(); e.effect_top=get(); e.family=Family(get());
        e.destination={get(),get(),get(),get()};
        for (auto& cells:e.changes) {
            Word size=get();
            require(size<=world.background.size(),"too many tile changes");
            for (Word i=0;i<size;++i)
                cells.push_back({get(),{get(),get(),get()},{get(),get()}});
        }
    }
    world.graphics.resize(banks);
    for (auto& g : world.graphics) {
        g.id = get();
        const Word colours=get();
        require(colours>=512 && colours<=max_colours && !(colours%16),"invalid colour count");
        for (Word i=0;i<colours;++i) {
            auto c=get();
            if (i<g.colours.size()) g.colours[i]=c;
            else g.colours.push_back(c);
        }
        for (auto& row : g.rows) row = get();
        const Word scrolling=get();
        require(scrolling<=512,"too many scroll bands");
        for (Word i=0;i<scrolling;++i) {
            ScrollBand b{get(),get(),get(),get(),get(),get(),get(),get()};
            for (auto& value:b.wave) {
                auto sample=get();
                require(sample<=65535,"invalid raster displacement");
                value=int(sample)-32768;
            }
            g.scroll.push_back(b);
        }
        const Word bands=get();
        require(bands<=512,"too many palette bands");
        for (Word i=0;i<bands;++i) {
            PaletteBand band{get(),get(),get(),{}};
            const Word size=get();
            require(size && size<=colours,"invalid palette band length");
            for (Word j=0;j<size;++j) band.values.push_back(get());
            g.bands.push_back(std::move(band));
        }
        const Word tracks = get();
        require(tracks <= 65536, "too many tracks");
        for (Word i = 0; i < tracks; ++i) {
            Track t{Target(get()),get(),get(),{}};
            const Word length = get();
            require(length && length <= 65536, "invalid sample count");
            for (Word j = 0; j < length; ++j) t.samples.push_back(get());
            g.tracks.push_back(std::move(t));
        }
    }
    require(in.peek() == std::char_traits<char>::eof(), "trailing world data");
    validate(world);
    return world;
}
}
