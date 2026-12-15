#include "world.hpp"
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
}
