#include "activation.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace singular;
static void expect(std::vector<Word> got, std::vector<Word> wanted) {
    if (got==wanted) return;
    std::cerr<<"wanted";
    for (auto id:wanted) std::cerr<<" "<<id;
    std::cerr<<" got";
    for (auto id:got) std::cerr<<" "<<id;
    std::cerr<<"\n";
    throw std::runtime_error("unexpected activation order");
}

int main() {
    std::ifstream file("stage1-test.world", std::ios::binary);
    auto world = World::read(file);
    Activation play(world);
    expect(play.advance({0,0}), {100,101,102,103,104});
    expect(play.advance({0,0}), {});
    for (int x=1;x<48;++x) expect(play.advance({x,0}), {});
    expect(play.advance({48,0}), {105});
    for (int x=49;x<80;++x) expect(play.advance({x,0}), {});
    expect(play.advance({80,0}), {106});
    expect(play.advance({0,0}), {});
    expect(play.advance({48,0}), {});
    play.retire(105);
    expect(play.advance({48,0}), {});
    expect(play.advance({47,0}), {});
    expect(play.advance({48,0}), {105});

    Activation fast(world);
    expect(fast.advance({45,0}), {102,103,104,101,100});
    expect(fast.advance({47,0}), {105});
    expect(fast.advance({48,0}), {});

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
    Activation reverse(test);
    expect(reverse.advance({131,0}), {3});
    expect(reverse.advance({129,0}), {2,1});
    reverse.relocate();
    expect(reverse.advance({128,0}), {});
    Activation initial(test);
    expect(initial.advance({128,0}), {3,2,1});
    expect(initial.advance({1600,0}), {});
    expect(initial.advance({128,0}), {});
}
