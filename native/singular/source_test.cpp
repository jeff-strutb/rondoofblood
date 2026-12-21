#include "world.hpp"
#include "import.hpp"
#include "activation.hpp"
#include "dispatch.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>
extern "C" {
#include "data/object_data.h"
#include "data/system_lists_data.h"
}
using namespace singular;

// Independent expected translations for the test packing, in pixels.
// Iterate the source in entry order, looking each record up by ID.
int main() {
    std::ifstream file("stage1-test.world", std::ios::binary);
    const auto w = World::read(file);
    struct Source {
        Word entry, first, offset, line_y, resource;
    };
    const Source sources[] = {
        {0,100,0,0,1}, {1,200,1792,256,2}, {2,300,3072,256,3},
        {3,208,1792,0,2}, {5,238,1792,256,2}, {7,260,1792,512,2}
    };
    Word checked = 0;
    for (auto source : sources) {
        const auto& stream = object_data_stage2.sections[source.entry];
        for (Word i = 0; i < stream.count; ++i) {
            const auto& record = stream.records[i];
            if (record.position == 0xffff) break;
            const Event* found = nullptr;
            for (const auto& event : w.events)
                if (event.id == source.first + i) found = &event;
            if (!found) throw std::runtime_error("missing record");
            const auto& e = *found;
            const bool line = record.handler == 1 || record.handler == 2;
            if (e.x != source.offset + record.position ||
                e.y != (line ? source.line_y : record.across) ||
                e.width != 1 || e.height != (line ? 256u : 1u) ||
                (e.type == Type::trigger) != line ||
                e.resource != source.resource || e.handler != record.handler ||
                e.behavior != (line ? record.number : record.kind) ||
                e.argument != (line ? record.target : record.start_arg) ||
                e.slot != record.slot || e.flags != record.flags || e.progress != record.event)
                throw std::runtime_error("record differs from source");
            ++checked;
        }
    }
    if (checked != w.events.size()) throw std::runtime_error("unexpected additional records");

    std::ifstream game("stage1.world",std::ios::binary);
    auto connected=World::read(game);
    validate_streams(connected);
    auto reject=[](const World& bad) {
        try { validate_streams(bad); }
        catch (const std::runtime_error&) { return; }
        throw std::runtime_error("unmapped or unpaired record accepted");
    };
    for (const auto type:{Type::object,Type::trigger}) {
        auto bad=connected;
        auto it=std::find_if(bad.events.begin(),bad.events.end(),
            [type](const Event& e){return e.type==type;});
        if (it==bad.events.end()) throw std::runtime_error("missing source type");
        it->behavior=0xff;
        reject(bad);
    }
    for (const auto action:{Action::platform,Action::platform_rider}) {
        auto bad=connected;
        auto it=std::find_if(bad.events.begin(),bad.events.end(),[action](const Event& e){
            return e.family==Family::shaft && action_for(e)==action;
        });
        if (it==bad.events.end()) throw std::runtime_error("missing platform");
        bad.events.erase(it);
        reject(bad);
    }
    const auto bank=std::find_if(connected.graphics.begin(),connected.graphics.end(),
                                 [](const Graphics& g){ return g.id==5; });
    if (bank==connected.graphics.end()) throw std::runtime_error("missing shaft graphics");
    const auto& lists=system_lists[0][14];
    const auto& cycle=*lists.effect[1][0x11];
    for (unsigned t=0;t<48;++t) {
        unsigned phase=(31-t%16)&15;
        connected.animate(t,0,phase);
        const auto& palette=cycle.palettes[(t/cycle.hold)%cycle.count];
        for (unsigned j=0;j<palette.blocks*8u;++j)
            if (bank->colours.at(palette.first+j)!=source_rgb(palette.colours[j]))
                throw std::runtime_error("shaft palette mismatch");
        const auto& source=lists.vram[1][0x2e + phase].list->busy->pieces[0];
        for (unsigned tile=0;tile<4;++tile) for (unsigned y=0;y<8;++y) {
            auto row=bank->rows.at((source.tile.tile+tile)*8+y);
            for (unsigned x=0;x<8;++x) for (unsigned bit=0;bit<4;++bit) {
                auto plane=source.words[tile*16+y+(bit/2)*8];
                if (((row>>(4*x+bit))&1)!=((plane>>(7-x+8*(bit%2)))&1))
                    throw std::runtime_error("shaft tile mismatch");
            }
        }
    }
    int count=0;
    for (auto family:{Family::courtyard,Family::shaft,Family::bridge}) {
        const bool first=family==Family::courtyard,vertical=family==Family::shaft;
        const auto& stream=first ? object_data_stage2s.sections[0] : object_data_stage3s.sections[!vertical];
        for (unsigned i=0;i+1<stream.count;++i) {
            const auto& r=stream.records[i];
            const auto id=(first ? 400 : vertical ? 500 : 526)+i;
            const auto it=std::find_if(connected.events.begin(),connected.events.end(),
                [&](const Event& e){return e.id==id;});
            if (it==connected.events.end() || it->family!=family ||
                it->x!=(first ? 3328 : 2048)+(vertical ? r.across : r.position) ||
                it->y!=(first ? 200 : 448)+(vertical ? r.position : r.across) ||
                it->behavior!=r.kind || it->argument!=r.start_arg || it->flags!=r.flags ||
                it->handler!=r.handler || it->slot!=r.slot || it->progress!=r.event)
                throw std::runtime_error("boss route differs from source");
            ++count;
        }
    }
    if (count!=41) throw std::runtime_error("incomplete boss streams");
    Activation activation(connected);
    auto has=[](const std::vector<Word>& ids,Word id){
        return std::find(ids.begin(),ids.end(),id)!=ids.end();
    };
    if (!has(activation.advance({2048,704}),525)) throw std::runtime_error("missing shaft activation");
    activation.relocate();
    if (has(activation.advance({2048,564}),500) ||
        !has(activation.advance({2048,563}),500) || has(activation.advance({2048,560}),500))
        throw std::runtime_error("wrong vertical activation edge");
}
