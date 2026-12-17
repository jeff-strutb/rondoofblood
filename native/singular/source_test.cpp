#include "world.hpp"
#include "activation.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>
extern "C" {
#include "data/object_data.h"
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
    const auto connected=World::read(game);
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
    if (!has(activation.advance({2048,704}),525) || has(activation.advance({2048,564}),500) ||
        !has(activation.advance({2048,563}),500) || has(activation.advance({2048,560}),500))
        throw std::runtime_error("wrong vertical activation edge");
}
