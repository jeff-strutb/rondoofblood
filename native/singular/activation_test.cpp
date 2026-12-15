#include "activation.hpp"
#include <fstream>
#include <stdexcept>

using namespace singular;
static void expect(std::vector<Word> got, std::vector<Word> wanted) {
    if (got != wanted) throw std::runtime_error("unexpected activation order");
}

int main() {
    std::ifstream file("stage1-test.world", std::ios::binary);
    auto world = World::read(file);
    Activation play(world);
    expect(play.advance({0,0}), {100,101,102,103,104});
    expect(play.advance({0,0}), {});
    expect(play.advance({47,0}), {});
    expect(play.advance({48,0}), {105});
    expect(play.advance({80,0}), {106});
    expect(play.advance({0,0}), {});
    expect(play.advance({48,0}), {});
    play.retire(105);
    expect(play.advance({48,0}), {});
    expect(play.advance({47,0}), {});
    expect(play.advance({48,0}), {105});

    World test(256,64);
    test.events = {
        {1,Type::object,64,0,1,1,0,0},
        {2,Type::object,64,0,1,1,0,0},
        {3,Type::object,448,255,1,1,0,0},
        {4,Type::object,448,256,1,1,0,0},
        {5,Type::music,448,0,1,256,0,0},
    };
    Activation back(test);
    expect(back.advance({129,0}), {3});
    expect(back.advance({128,0}), {2,1});
    expect(back.advance({128,1}), {4});
    expect(back.advance({128,0}), {});
    Activation initial(test);
    expect(initial.advance({128,0}), {3,2,1});
    expect(initial.advance({1600,0}), {});
    expect(initial.advance({128,0}), {});
}
