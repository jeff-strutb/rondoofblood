#include "render.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

using namespace singular;
void check(bool valid, const char* reason) {
    if (!valid) throw std::runtime_error(reason);
}

int main() {
    std::ifstream file("stage1-test.world", std::ios::binary);
    auto w = World::read(file);
    check(w.graphics.size() == 3, "missing graphics");
    // Compare a native viewport with the same world pixels in widescreen.
    const auto wide = render(w, {0,0,400,224},400,224);
    const auto native = render(w, {73,0,256,224},256,224);
    for (unsigned y = 0; y < 224; ++y) {
        auto row = native.begin() + y*256*3;
        check(std::equal(row,row+256*3,wide.begin()+(y*400+73)*3), "shifted camera");
    }
    const auto half = render(w, {0,0,400,224},200,112);
    for (unsigned y = 0; y < 112; ++y) for (unsigned x = 0; x < 200; ++x)
        for (unsigned c = 0; c < 3; ++c)
            check(half[(y*200+x)*3+c] == wide[((2*y+1)*400+2*x+1)*3+c], "zoom drift");
    const auto initial = render(w, {0,0,4864,1024},1216,256);
    w.animate(0,14);
    check(render(w, {0,0,400,224},400,224) != wide, "water phase did not change");
    w.animate(7,15);
    check(render(w, {0,0,4864,1024},1216,256) != initial, "palette animation missing");
    w.animate(0,15);
    check(render(w, {0,0,4864,1024},1216,256) == initial, "non-deterministic frame");
    // Known planar pattern with the leftmost pixel selecting red, then
    // green and blue. Index zero uses the global backdrop.
    World test(1,1);
    test.background[0] = {1,0,1};
    test.graphics.resize(1);
    auto& g = test.graphics[0];
    g.id = 1;
    g.rows[0] = 0x321;
    g.colours[17] = 7 << 3;
    g.colours[18] = 7 << 6;
    g.colours[19] = 7;
    g.colours[16] = 511;
    check(render(test, {0,0,4,1},4,1) ==
        std::vector<std::uint8_t>{255,0,0,0,255,0,0,0,255,0,0,0}, "incorrect colour channels");
    Frame sprite{};
    sprite[origin_y*frame_width+frame_width/2]=1;
    sprite[origin_y*frame_width+frame_width/2+3]=1;
    g.colours[257]=7;
    Actor behind{sprite,0,0,false,1,0,true};
    auto image=render(test,{0,0,4,1},4,1,{behind});
    check(image[0]==255 && image[2]==0 && image[11]==255,"sprite background priority");
    behind.attribute=0x81;
    g.colours[273]=7<<6;
    behind.flip_priority=false;
    image=render(test,{0,0,4,1},4,1,{behind});
    check(image[1]==255 && image[10]==255,"sprite palette override");
}
