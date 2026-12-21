#include "render.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace singular;
int main(int argc, char** argv) try {
    if (argc != 3 && argc != 9 && argc != 11 && argc != 12)
        throw std::runtime_error("usage: preview input.world output.ppm [x y span_x span_y width height [tick wave [follow_x]]]");
    std::ifstream in(argv[1], std::ios::binary);
    auto world = World::read(in);
    View view{0,0,world.width*8,world.height*8};
    Word width = view.width, height = view.height;
    if (argc >= 11) world.animate(std::stoull(argv[9]), std::stoul(argv[10]));
    if (argc >= 9) {
        auto positive = [](const char* s) {
            int n = std::stoi(s);
            if (n <= 0) throw std::invalid_argument("nonpositive size");
            return Word(n);
        };
        view = {std::stoi(argv[3]),std::stoi(argv[4]),positive(argv[5]),positive(argv[6])};
        // Centre the original 256-pixel play camera inside the crop.
        view.follow_x=argc==12 ? std::stoi(argv[11]) : std::max(0,view.x+int(view.width)/2-128);
        width = positive(argv[7]);
        height = positive(argv[8]);
    }
    const auto frame = render(world,view,width,height);
    std::ofstream out(argv[2], std::ios::binary);
    out << "P6\n" << width << " " << height << "\n255\n";
    out.write(reinterpret_cast<const char*>(frame.data()),frame.size());
    out.close();
    if (!out) throw std::runtime_error("image write failed");
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
