#include "import.hpp"
#include <array>
#include <algorithm>
#include <stdexcept>
extern "C" {
#include "data/scene_call_data.h"
#include "data/system_lists_data.h"
#include "data/system_data.h"
#include "data/disc_data.h"
#include "data/video_data.h"
#include "video/picture_places.h"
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
using Kept = std::array<std::uint16_t,512>;
void apply(Patterns& patterns, const VramPieceList& list,const Kept* kept=nullptr) {
    if (!list.busy) throw std::runtime_error("missing graphics upload");
    for (unsigned i = 0; i < list.busy->count; ++i) {
        const auto& p = list.busy->pieces[i];
        if (p.in_map || (p.kept ? !kept : !p.words))
            throw std::runtime_error("invalid pattern upload");
        for (unsigned j = 0; j < p.count; ++j)
            patterns.at(p.tile.tile * 16 + p.tile.word + j) =
                p.kept ? kept->at(p.kept_from+j) : p.words[j];
    }
}
}

Graphics graphics(const Placement& p) {
    if (p.level!=1 || (p.secret ? p.layout!=0 : (p.alternate || p.layout>2)))
        throw std::runtime_error("no graphics mapping for this source");
    Graphics g{};
    g.id = p.resource;
    Patterns patterns{};
    const StageId id{std::uint8_t(p.level),bool(p.alternate),bool(p.secret),false};
    const DiscStage* disc=nullptr;
    for (const auto& source:disc_data.stages)
        if (stage_same_route(id,source.stage)) disc=&source;
    unsigned route=0;
    while (route<SYSTEM_LISTS_ROUTES && !stage_same_route(system_lists[0][route].stage,id)) ++route;
    if (!disc || !disc->scene || route>=SYSTEM_LISTS_ROUTES || route>=SYSTEM_STAGES ||
        !stage_same_route(system_stages[route].stage,id))
        throw std::runtime_error("missing route graphics data");
    const auto& scene = scene_calls[disc->scene+2];
    for (unsigned i = 0; i < scene.count; ++i) apply(patterns, scene.calls[0][i]);
    Kept kept;
    std::copy_n(patterns.begin()+KEPT_FIRST_TILE*16,kept.size(),kept.begin());
    const auto& lists = system_lists[0][route];
    const auto& stage = system_stages[route];
    // Later uploads replace only part of the previous pattern and colour banks.
    for (Word layout = 0; layout <= p.layout; ++layout) {
        auto n = stage.section_lists[layout];
        const auto* upload = lists.vram[n >> 7][n & 127].list;
        if (!upload) throw std::runtime_error("missing tile list");
        apply(patterns, *upload,&kept);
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
    const Word left=p.column*8,top=p.row*8,right=left+p.columns*8;
    if (p.secret && p.alternate) {
        const auto& entry=system_sections[route].entries[1];
        if (entry.camera_mode!=0x11 || entry.raster_effect!=17)
            throw std::runtime_error("unexpected bridge raster");
        const Word start=left+entry.x,finish=left+entry.x_max_screen*256+256;
        auto band=[&](Word first,Word last,Word rate,Word drift) {
            g.scroll.push_back({start,finish,top+first,top+last,512,finish-start-256,rate,drift});
        };
        band(0,40,4,64);
        Word y=40;
        for (const auto& split:video_data.effect17) {
            const Word end=split.line+1;
            if (split.y_add+1!=y) throw std::runtime_error("unexpected bridge split");
            if (split.band==5) band(y,end,2,32);
            else if (split.band==6) band(y,end,1,16);
            else if (split.band==3) band(y,end,1,0);
            else if (split.band) throw std::runtime_error("unknown bridge band");
            y=end;
        }
        band(y,224,2,0);
        // Kind $21 selects one upload for each low nibble of vertical scroll.
        cycle(g,lists.effect[1][0x11]);
        std::array<Track,32> rows{};
        for (unsigned i=0;i<rows.size();++i)
            rows[i]={Target::vertical,0x114*8+i,1,{}};
        for (unsigned phase=0;phase<16;++phase) {
            const auto* list=lists.vram[1][0x2e + phase].list;
            if (!list || !list->busy || list->busy->count!=1)
                throw std::runtime_error("unexpected shaft upload");
            const auto& run=list->busy->pieces[0];
            if (run.kept || run.in_map || !run.words || run.tile.tile!=0x114 || run.tile.word || run.count!=64)
                throw std::runtime_error("unexpected shaft pattern range");
            for (unsigned i=0;i<rows.size();++i) {
                const unsigned k=i/8*16+i%8;
                rows[i].samples.push_back(decode(run.words[k]|(Word(run.words[k+8])<<16)));
            }
        }
        for (auto& row:rows) g.tracks.push_back(std::move(row));
    }
    if (p.rows && p.secret && !p.alternate) {
        // Effect 13. The first two bands run continuously. The remaining
        // rates come from camera mode $10's three successive halvings.
        const auto& entry=system_sections[route].entries[0];
        if (entry.camera_mode!=16 || entry.raster_effect!=13 || p.columns!=96)
            throw std::runtime_error("unexpected courtyard raster");
        g.scroll.push_back({left,right,top,top+32,512,512,0,128});
        Word line=32;
        for (auto step:video_data.effect13) {
            if (step.y_add+1!=256+line || (step.band!=5 && (step.band<1 || step.band>3)))
                throw std::runtime_error("unexpected courtyard split");
            const Word end=step.line+1;
            const Word rate=step.band==5 ? 0u : 8u>>step.band;
            // The two clouds wrap in the original map. The remaining
            // planes have additional art beyond the original camera range.
            const Word period=step.band==5 ? 512 : right-left;
            g.scroll.push_back({left,right,top+line,top+end,period,512,
                                rate,step.band==5 ? 64u : 0u});
            line=end;
        }
    }
    if (p.rows && !p.secret && p.layout==2) {
        const auto& entry=system_sections[route].entries[2];
        if (entry.camera_mode!=19 || entry.raster_effect!=15 || p.columns!=160)
            throw std::runtime_error("unexpected corridor raster");
        // Effect 15's twenty two-line bands move at five eighths of
        // scroll plus $10 subpixels. Only the water samples the wave.
        g.scroll.push_back({left,right,top,top+144,768,1024,3});
        for (Word step=1;step<=20;++step) {
            ScrollBand b{left,right,top+142+2*step,top+144+2*step,16,1024,5,16};
            for (Word phase=0;phase<8;++phase)
                b.wave[phase]=std::int16_t(video_data.water_wave[(phase+step)&7]);
            g.scroll.push_back(b);
        }
    }
    if (!p.secret && p.layout == 0) {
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
    } else if (!p.secret) cycle(g, lists.effect[1][10]);
    for (auto& colour:g.colours) colour=source_rgb(colour);
    for (auto& t:g.tracks) if (t.target==Target::colour)
        for (auto& colour:t.samples) colour=source_rgb(colour);
    return g;
}
}
