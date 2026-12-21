#include "import.hpp"
#include "dispatch.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
namespace singular { void courtyard_gate(World&,Word,Word,Word,Word); }
using namespace singular;

int main(int argc, char** argv) try {
    if (argc != 3) throw std::runtime_error("usage: mapc input.txt output.world");
    std::ifstream in(argv[1]);
    Word width = 0, height = 0;
    Word stair_id = 0;
    std::vector<Placement> sources;
    std::vector<Event> events;
    struct Passage { Word x, y, width, height, bank, pattern; };
    std::vector<Passage> passages;
    struct Gate { Word x,y,bank,id; };
    std::vector<Gate> gates;
    std::vector<Word> omit_scenery;
    std::string line;
    unsigned number = 0;
    while (std::getline(in, line)) {
        ++number;
        std::istringstream row(line.substr(0, line.find('#')));
        std::string op, extra;
        if (!(row >> op)) continue;
        if (op == "size" && !width) {
            row >> width >> height;
        } else if (op == "place" || op == "strip") {
            Placement p{};
            row >> p.level >> p.alternate >> p.secret >> p.layout >> p.column >> p.row >> p.resource >> p.first_id;
            if (op == "strip") {
                row >> p.left >> p.top >> p.columns >> p.rows;
                if (!p.columns || !p.rows) row.setstate(std::ios::failbit);
            }
            sources.push_back(p);
        } else if (op == "start") {
            Event spawn{0,Type::start,0,0,1,1,0,0};
            row >> spawn.id >> spawn.x >> spawn.y;
            events.push_back(spawn);
        } else if (op == "stairs" && !stair_id) {
            row >> stair_id;
            if (!stair_id) row.setstate(std::ios::failbit);
        } else if (op == "omit_scenery") {
            Word id=0;
            row >> id;
            omit_scenery.push_back(id);
        } else if (op == "courtyard_gate") {
            Gate gate{};
            row >> gate.x >> gate.y >> gate.bank >> gate.id;
            gates.push_back(gate);
        } else if (op == "passage") {
            Passage p{};
            row >> p.x >> p.y >> p.width >> p.height >> p.bank >> p.pattern;
            passages.push_back(p);
        } else if (op == "event") {
            Event e{};
            Word type = 0;
            row >> e.id >> type >> e.x >> e.y >> e.width >> e.height >> e.behavior >> e.argument;
            e.type = Type(type);
            events.push_back(e);
        } else row.setstate(std::ios::failbit);
        if (!row || (row >> extra))
            throw std::runtime_error("invalid directive at line " + std::to_string(number));
    }
    if (!in.eof() || sources.empty()) throw std::runtime_error("missing or unreadable source layout");
    auto world = compile(width, height, sources);
    for (Word id:omit_scenery) {
        auto it=std::find_if(world.events.begin(),world.events.end(),[&](const Event& e){return e.id==id;});
        if (it==world.events.end() || action_for(*it)!=Action::scenery || it->family!=Family::town ||
            it->behavior!=0xbf || it->changes[0].size())
            throw std::runtime_error("expected a decorative town picture");
        world.events.erase(it);
    }
    for (auto g:gates) courtyard_gate(world,g.x,g.y,g.bank,g.id);
    for (auto p : passages) {
        if (!p.width || !p.height || p.x >= width || p.y >= height ||
            p.width > width-p.x || p.height > height-p.y)
            throw std::runtime_error("passage outside map");
        for (Word y=p.y; y<p.y+p.height; ++y) for (Word x=p.x; x<p.x+p.width; ++x) {
            const auto i = y*width+x;
            const auto& t = world.background[i];
            if (t.resource != p.bank || t.pattern != p.pattern || world.terrain[i].attribute != 3)
                throw std::runtime_error("passage does not match source gate");
            world.terrain[i].material=world.terrain[i].attribute=0;
        }
    }
    if (stair_id) {
        auto terrain = [&](int x,int y) -> Word {
            if (x<0 || y<0 || x>=int(width*8) || y>=int(height*8)) return 0;
            return world.terrain[world.index(x,y)].attribute;
        };
        for (int y=0; y<int(height*8); y+=8) for (int x=4; x<int(width*8); x+=8) {
            if (terrain(x,y)!=5) continue;
            for (int d : {-1,1}) {
                int len=8;
                while (terrain(x+d*len,y+len)==4) len+=8;
                if (len==8) continue;
                if (!(terrain(x+d*len,y+len)&1)) throw std::runtime_error("stair misses floor");
                events.push_back({stair_id++,Type::stair,Word(x),Word(y),1,1,Word(d>0),Word(len)});
            }
        }
    }
    world.events.insert(world.events.end(), events.begin(), events.end());
    std::ostringstream bytes;
    world.write(bytes);
    std::ofstream out(argv[2], std::ios::binary);
    out << bytes.str();
    out.close();
    if (!out) throw std::runtime_error("cannot save world");
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
