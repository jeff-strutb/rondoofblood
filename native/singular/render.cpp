#include "render.hpp"
#include <unordered_map>
#include <algorithm>
#include <stdexcept>

namespace singular {
std::vector<std::uint8_t> render(const World& world, View view, Word width, Word height, const std::vector<Actor>& actors) {
    if (!view.width || !view.height || !width || !height || width > (1u<<27) / height)
        throw std::invalid_argument("invalid viewport");
    std::vector<std::uint8_t> pixels(std::size_t(width)*height*3);
    std::vector<bool> opaque(std::size_t(width)*height);
    std::unordered_map<Word,const Graphics*> banks;
    for (const auto& g : world.graphics) banks.emplace(g.id, &g);
    const Graphics* bank = nullptr;
    auto position = [](std::int32_t start, Word span, Word i, Word size) {
        return start + std::int64_t((std::uint64_t(i)*span + span/2) / size);
    };
    auto channel = [](Word bits) { return std::uint8_t(((bits & 7) * 255 + 3) / 7); };
    for (Word j = 0; j < height; ++j) {
        const auto y = position(view.y, view.height, j, height);
        if (y < 0 || y >= world.height*8) continue;
        for (Word i = 0; i < width; ++i) {
            const auto x = position(view.x, view.width, i, width);
            if (x < 0 || x >= world.width*8) continue;
            const auto& t = world.background[(y/8)*world.width + x/8];
            Word colour = 0;
            if (t.resource) {
                if (!bank || bank->id != t.resource) bank = banks.at(t.resource);
                const Word row = bank->rows.at(t.pattern*8 + y%8);
                const Word index = (row >> (4*(x%8))) & 15;
                opaque[j*width+i]=index!=0;
                colour = bank->colours.at(index ? t.palette*16+index : 0);
            }
            auto* dst = pixels.data() + (j*width+i)*3;
            dst[0] = channel(colour >> 3);
            dst[1] = channel(colour >> 6);
            dst[2] = channel(colour);
        }
    }
    // Invert the same pixel-centre sampling used by the background.
    // Only visit output pixels covered by each sprite.
    auto edge=[](int coordinate,int start,Word span,Word size) {
        const auto n=(std::int64_t(coordinate)-start)*size-span/2;
        return Word(std::clamp<std::int64_t>((n+span-1)/span,0,size));
    };
    for (const auto& a : actors) {
        const auto& frame=a.frame;
        if (!frame.width) continue;
        const int left=a.x+(a.left ? -frame.x-frame.width : frame.x), top=a.y+frame.y;
        const Word right=edge(left+frame.width,view.x,view.width,width);
        const Word bottom=edge(top+frame.height,view.y,view.height,height);
        const Word first=edge(left,view.x,view.width,width);
        const auto& colours=banks.at(a.resource)->colours;
        for (Word j=edge(top,view.y,view.height,height); j<bottom; ++j) {
            const auto v=position(view.y,view.height,j,height)-top;
            for (Word i=first; i<right; ++i) {
                const auto u=position(view.x,view.width,i,width)-left;
                const auto ink=frame.pixels.at(v*frame.width+(a.left ? frame.width-1-u : u));
                if (!ink || (opaque[j*width+i] && (bool(ink&256)!=a.flip_priority))) continue;
                const auto colour=(a.attribute&128) ? ((a.attribute&15)*16+(ink&15)) : ink&255;
                const Word c=colours[256+colour];
                auto* dst=pixels.data()+(j*width+i)*3;
                dst[0]=channel(c>>3); dst[1]=channel(c>>6); dst[2]=channel(c);
            }
        }
    }
    return pixels;
}
}
