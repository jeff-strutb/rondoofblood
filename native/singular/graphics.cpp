#include "import.hpp"
#include <array>
#include <stdexcept>
extern "C" {
#include "data/scene_call_data.h"
#include "data/system_lists_data.h"
#include "data/system_data.h"
#include "data/stage2_data.h"
}

namespace singular {
namespace {
Word decode(Word planes) {
    Word row = 0;
    for (unsigned x = 0; x < 8; ++x)
        for (unsigned bit = 0; bit < 4; ++bit)
            row |= ((planes >> (bit*8+7-x)) & 1u) << (x*4+bit);
    return row;
}

void cycle(Graphics& g, const EffectPaletteList* script) {
    if (!script || !script->forever || !script->count)
        throw std::runtime_error("expected looping palette");
    const auto& first = script->palettes[0];
    for (unsigned j = 0; j < first.blocks*8u; ++j) {
        Track track{Target::colour,first.first+j,script->hold ? Word(script->hold) : 1u,{}};
        for (unsigned i = 0; i < script->count; ++i) {
            const auto& step = script->palettes[i];
            if (step.first != first.first || step.blocks != first.blocks)
                throw std::runtime_error("nonuniform palette cycle");
            track.samples.push_back(step.colours[j]);
        }
        g.tracks.push_back(std::move(track));
    }
}
using Patterns = std::array<std::uint16_t, 2048 * 16>;
void apply(Patterns& patterns, const VramPieceList& list) {
    if (!list.busy) throw std::runtime_error("missing graphics upload");
    for (unsigned i = 0; i < list.busy->count; ++i) {
        const auto& p = list.busy->pieces[i];
        if (p.in_map || p.kept || !p.words)
            throw std::runtime_error("unsupported graphics upload");
        for (unsigned j = 0; j < p.count; ++j)
            patterns.at(p.tile.tile * 16 + p.tile.word + j) = p.words[j];
    }
}
}

Graphics graphics(const Placement& p) {
    if (p.level != 1 || p.alternate || p.secret || p.layout > 2)
        throw std::runtime_error("no graphics mapping for this source");
    Graphics g{};
    g.id = p.resource;
    Patterns patterns{};
    const auto& scene = scene_calls[0x15];
    for (unsigned i = 0; i < scene.count; ++i) apply(patterns, scene.calls[0][i]);
    const auto& lists = system_lists[0][1];
    const auto& stage = system_stages[1];
    if (lists.stage.level != 1 || !stage_same_route(stage.stage, lists.stage))
        throw std::runtime_error("unexpected Stage 1 graphics tables");
    // Later uploads replace only part of the previous pattern and colour banks.
    for (Word layout = 0; layout <= p.layout; ++layout) {
        auto n = stage.section_lists[layout];
        const auto* upload = lists.vram[n >> 7][n & 127].list;
        if (!upload) throw std::runtime_error("missing tile list");
        apply(patterns, *upload);
        n = stage.section_scripts[layout * 2];
        const auto* script = lists.effect[n >> 7][n & 127];
        if (!script) throw std::runtime_error("missing palette list");
        for (unsigned i = 0; i < script->count; ++i) {
            const auto& palette = script->palettes[i];
            for (unsigned j = 0; j < palette.blocks * 8u; ++j)
                g.colours.at(palette.first + j) = palette.colours[j];
        }
    }
    for (unsigned t = 0; t < 2048; ++t) {
        for (unsigned y = 0; y < 8; ++y) {
            const Word planes = patterns[t*16+y] | (Word(patterns[t*16+y+8]) << 16);
            g.rows[t*8+y] = decode(planes);
        }
    }
    if (p.layout == 0) {
        cycle(g, lists.effect[1][8]);
        // The water writer replaces two low planes on ten patterns and
        // only the lowest plane on the following five.
        for (Word i = 0; i < 15; ++i) for (Word y = 0; y < 8; ++y) {
            const Word tile = 0x180+i;
            Track t{Target::wave,tile*8+y,1,{}};
            for (Word phase = 0; phase < 16; ++phase) {
                const Word low = i < 10 ? stage2_data.b_water_wave_rows[phase][i%8].words[y] :
                    (patterns[tile*16+y] & 0xff00) | (stage2_data.b_water_merge_rows[phase%4].words[y] & 255);
                t.samples.push_back(decode(low | (Word(patterns[tile*16+y+8]) << 16)));
            }
            g.tracks.push_back(std::move(t));
        }
        // Each flicker step changes two colours. Retain all other writes
        // from the previous step, including across the cycle boundary.
        auto colours = g.colours;
        std::array<bool,512> changed{};
        auto flicker = [&](Word n) {
            for (Word j = 0; j < 2; ++j) {
                auto* c = lists.colour[1][stage2_data.b_flicker_scripts[n]+j];
                if (!c) throw std::runtime_error("missing flicker colour");
                colours.at(c->at) = c->colour;
                changed.at(c->at) = true;
            }
        };
        for (Word n = 0; n < 16; ++n) flicker(n);
        for (Word i = 0; i < changed.size(); ++i) if (changed[i]) {
            Track t{Target::colour,i,2,{}};
            for (Word n = 0; n < 16; ++n) {
                flicker(n);
                t.samples.push_back(colours[i]);
            }
            g.tracks.push_back(std::move(t));
        }
    } else if (p.layout == 1) {
        for (auto n : {9,6,7}) cycle(g, lists.effect[1][n]);
    } else cycle(g, lists.effect[1][10]);
    for (auto& colour:g.colours) colour=source_rgb(colour);
    for (auto& t:g.tracks) if (t.target==Target::colour)
        for (auto& colour:t.samples) colour=source_rgb(colour);
    return g;
}
}
