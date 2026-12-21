#include "render.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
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
    // Exercise camera mode $12 and raster effect 21 with the connected map.
    // The original 256-pixel view never needs the widescreen extensions.
    std::ifstream street_file("stage1.world",std::ios::binary);
    auto street=World::read(street_file);
    const auto gate=[](const World& map,int follow) {
        return render(map,{3224,328,104,96,0,follow},104,96);
    };
    street.animate(0,0);
    const auto still=gate(street,2048);
    for (int follow:{2049,2591,3071,3072,3328})
        check(gate(street,follow)==still,"gate moved with parallax");
    // The existing fire bands continue around the broken edge of the
    // courtyard. Their samples repeat every sixteen horizontal pixels.
    for (unsigned t:{0,7,37,81}) {
        street.animate(t,0);
        const auto flames=render(street,{3152,368,24,40,0,3072},24,40);
        for (int y=0;y<40;++y) {
            const auto first=flames.begin()+y*24*3;
            check(std::equal(first,first+8*3,first+16*3),"fire stops at courtyard join");
        }
    }
    street.animate(0,0);
    auto& bands=street.graphics.front().scroll;
    check(bands.size()==2,"street bands missing");
    auto source=street;
    source.graphics.front().scroll.clear();
    const auto raw=render(source,{0,216,1024,224},1024,224);
    for (int x:{0,1,2,3,7,8,127,255,512,767,768,512,8,0}) {
        const auto frame=render(street,{x,216,256,224,0,x},256,224);
        const auto scaled=render(street,{0,216,1024,224,0,x},512,112);
        for (int y:{0,1,62,63,64,65,70,71,72,73,191,192,199,200,223}) {
            const int sx=y<64 ? x*3/8 : y<72 ? x/2 : x;
            auto row=frame.begin()+y*256*3;
            check(std::equal(row,row+256*3,raw.begin()+(y*1024+sx)*3),"street scroll rate");
            if (y%2) for (int i=1-x%2;i<256;i+=2)
                check(std::equal(row+3*i,row+3*i+3,scaled.begin()+3*((y/2)*512+(x+i)/2)),
                      "street scroll changed on zoom");
        }
    }
    // Known planar pattern with the leftmost pixel selecting red, then
    // green and blue. Index zero uses the global backdrop.
    World test(1,1);
    test.background[0] = {1,0,1};
    test.graphics.resize(1);
    auto& g = test.graphics[0];
    g.id = 1;
    g.rows[0] = 0x321;
    g.colours[17] = 0xff0000;
    g.colours[18] = 0x00ff00;
    g.colours[19] = 0xff;
    g.colours[16] = 0xffffff;
    check(render(test, {0,0,4,1},4,1) ==
        std::vector<std::uint8_t>{255,0,0,0,255,0,0,0,255,0,0,0}, "incorrect colour channels");
    g.colours.resize(528);
    g.colours[513]=0x123456;
    test.background[0].palette=32;
    g.bands.push_back({1,3,513,{0x987654}});
    g.rows[1]=1;
    std::stringstream bytes;
    test.write(bytes);
    auto rgb=World::read(bytes);
    check(render(rgb,{0,0,1,2},1,2)==std::vector<std::uint8_t>{18,52,86,152,118,84},
          "expanded colours or band boundaries lost");
    test.background[0].palette=1;
    Frame sprite{0,0,4,1,{1,0,0,1}};
    g.colours[257]=0xff;
    Actor behind{sprite,0,0,false,1,0,true};
    auto image=render(test,{0,0,4,1},4,1,{behind});
    check(image[0]==255 && image[2]==0 && image[11]==255,"sprite background priority");
    behind.attribute=0x81;
    g.colours[273]=0xff00;
    behind.flip_priority=false;
    image=render(test,{0,0,4,1},4,1,{behind});
    check(image[1]==255 && image[10]==255,"sprite palette override");

    // One scanline of distinct RGB colours and another of independent actors.
    World dense(128,1);
    dense.graphics.resize(1);
    auto& art=dense.graphics.front();
    art.id=1;
    art.colours.resize(512+128*16);
    art.colours[257]=0x2468ac;
    art.rows[0]=0x87654321;
    for (Word i=0;i<128;++i) {
        dense.background[i]={1,0,32+i};
        for (Word j=0;j<8;++j) art.colours[512+i*16+j+1]=0x100000+i*8+j;
    }
    Frame dot{0,0,1,1,{1}};
    std::vector<Actor> actors;
    for (int i=0;i<1024;++i) actors.push_back({dot,i,1,false});
    const auto scene=render(dense,{0,0,1024,2},1024,2,actors);
    for (int i=0;i<1024;++i) {
        const int j=3*i,k=j+3072;
        check(scene[j]==16 && scene[j+1]==i/256 && scene[j+2]==i%256,"RGB colour lost");
        check(scene[k]==36 && scene[k+1]==104 && scene[k+2]==172,"sprite lost");
    }
}
