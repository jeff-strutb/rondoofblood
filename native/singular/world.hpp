#pragma once
#include <array>
#include <cstdint>
#include <iosfwd>
#include <vector>

namespace singular {
using Word = std::uint32_t;
constexpr Word tile_size = 8;
enum class Target : Word { colour, wave };
struct Track {
    Target target;
    Word index, ticks;
    std::vector<Word> samples;
};
struct PaletteBand {
    Word top,bottom,first;
    std::vector<Word> values;
};
struct Graphics {
    Word id;
    std::vector<PaletteBand> bands;
    Word colour(Word index,int y) const {
        for (const auto& b:bands)
            if (y>=int(b.top) && y<int(b.bottom) && index>=b.first && index-b.first<b.values.size())
                return b.values[index-b.first];
        return colours.at(index);
    }
    std::vector<Track> tracks;
    std::vector<Word> colours=std::vector<Word>(512); // RGB888
    std::array<Word, 2048 * 8> rows; // eight four-bit indices per row, leftmost first
};
struct Tile {
    Word resource, pattern, palette;
};
struct Terrain {
    Word material, attribute;
};
enum class Type : Word { enemy = 1, candle, item, trigger, effect, music, arena, transfer, object, start, stair };
struct CellChange {
    Word index;
    Tile tile;
    Terrain terrain;
};
struct Event {
    Word id;
    Type type;
    Word x, y, width, height; // pixels, half-open bounds
    Word behavior, argument;
    Word resource = 0, handler = 0, slot = 0, flags = 0, progress = 0;
    std::array<std::vector<CellChange>,3> changes{};
    Word scroll_start=0,scroll_end=0,effect_top=0;
};
struct World {
    Word width, height; // tiles
    std::vector<Tile> background;
    std::vector<Terrain> terrain;
    std::vector<Event> events;
    std::vector<Graphics> graphics;

    World(Word columns, Word rows);
    std::size_t index(Word pixel_x, Word pixel_y) const;
    void apply(const Event&,unsigned pass);
    void animate(std::uint64_t tick, Word wave);
    void write(std::ostream&) const;
    static World read(std::istream&);
};
}
