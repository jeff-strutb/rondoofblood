#include "import.hpp"
#include <sstream>
#include <fstream>
#include <stdexcept>
#include <set>
using namespace singular;

void check(bool ok) {
    if (!ok) throw std::runtime_error("world check failed");
}
template<class F> void reject(F f) {
    try { f(); } catch (const std::runtime_error&) { return; }
    throw std::runtime_error("unexpected success");
}

int main() {
    const Placement first{1,0,0,0,0,0,1,100};
    auto w = compile(608,128,{first,{1,0,0,1,224,0,2},{1,0,0,2,416,0,3}});
    check(w.background[w.index(1791,0)].resource == 1);
    check(w.background[w.index(1792,0)].resource == 2);
    check(w.background[w.index(3328,0)].resource == 3);
    check(w.background[w.index(0,512)].resource == 0);
    std::set<Word> tiles, values;
    for (auto t : w.background) if (t.resource) tiles.insert(t.pattern);
    for (auto t : w.terrain) if (t.material) values.insert(t.attribute);
    check(tiles.size() == 567 && values == std::set<Word>{0,1,3,4,5,8});
    std::ifstream file("stage1-test.world", std::ios::binary);
    auto disk = World::read(file);
    check(disk.events.size() == 99 && disk.events.at(11).x == 1024);
    check(disk.events.front().id == 100 && disk.events.back().id == 318);
    auto shifted = compile(225,66,{{1,0,0,0,1,2,5,200}});
    check(disk.events.at(12).y == 256 && disk.events.at(12).height == 256);
    check(disk.events.at(20).y == 128 && disk.events.at(20).x == 1792 + 16);
    check(disk.events.at(50).type == Type::candle && disk.events.at(50).y == 317);
    check(disk.events.at(74).handler == 2 && disk.events.at(74).y == 512);
    check(disk.events.at(80).x == 3328 + 0x202 - 256);
    check(disk.events.at(81).x == disk.events.at(80).x && disk.events.at(81).y == 384);
    check(disk.events.back().x == 3328 + 0x6fc - 256);
    check(shifted.events.at(3).x == 180 && shifted.events.at(3).y == 176);
    w.events.push_back({1,Type::trigger,1791,73,2,1,7,11});

    check(w.events.size() == 13);
    const auto& script = w.events[0];
    check(script.type == Type::trigger && script.x == 1 && script.behavior == 0x88 && script.argument == 5);
    const auto& object = w.events[3];
    check(object.x == 172 && object.y == 160 && object.behavior == 0xb0 &&
          object.argument == 0x83 && object.slot == 0x20 && object.progress == 4);
    std::ostringstream bytes;
    w.write(bytes);
    std::istringstream input(bytes.str());
    auto restored = World::read(input);
    check(restored.events.back().x == 1791);
    std::ostringstream again;
    restored.write(again);
    check(bytes.str() == again.str());
    reject([&]{ compile(224,64,{first,first}); });
    reject([&]{ compile(223,64,{first}); });
    reject([&]{ compile(224,64,{{1,0,0,99,0,0,1}}); });
    reject([&]{ std::istringstream bad(bytes.str().substr(0,100)); World::read(bad); });
    auto& probe=restored.terrain.front();
    probe.rows_left=2;
    reject([&]{ restored.write(again); });
    probe.rows_left=1;
    probe.drop_end=DropEnd(3);
    reject([&]{ restored.write(again); });
    probe.drop_end=DropEnd::check_last_tile;
    Event change{};
    change.changes[0].push_back({0,{}, {7,5}});
    restored.apply(change,0);
    check(probe.material==7 && probe.attribute==5);
    check(probe.rows_left==1 && probe.drop_end==DropEnd::check_last_tile);
    probe.rows_left=0;
    reject([&]{ restored.write(again); });
    w.events.push_back(w.events.front());
    reject([&]{ w.write(again); });
    w.events.back().id = 2;
    w.events.back().x = 0xffffffff;
    reject([&]{ w.write(again); });
}
