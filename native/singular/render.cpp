#include "render.hpp"
#include "import.hpp"
extern "C" {
#include "data/system_data.h"
}
#include <unordered_map>
#include <algorithm>
#include <stdexcept>

namespace singular {
std::vector<std::uint8_t> render(const World& world, View view, Word width, Word height, const std::vector<Actor>& actors) {
    if (!view.width || !view.height || !width || !height || width > (1u<<27) / height)
        throw std::invalid_argument("invalid viewport");
    std::vector<std::uint8_t> pixels(std::size_t(width)*height*3);
    const auto& stage=system_stages[1];
    std::array<bool,32> flashed{};
    if (view.flash) for (unsigned i=0;i<stage.flash_palette_count;++i)
        flashed.at(stage.flash_palettes[i]/16)=true;
    const auto flash_rgb=source_rgb(stage.flash_colours[view.flash&63]);
    std::vector<bool> opaque(std::size_t(width)*height);
    std::unordered_map<Word,const Graphics*> banks;
    for (const auto& g : world.graphics) banks.emplace(g.id, &g);
    const Graphics* bank = nullptr;
    auto position = [](std::int32_t start, Word span, Word i, Word size) {
        return start + std::int64_t((std::uint64_t(i)*span + span/2) / size);
    };
    auto write_rgb=[](std::uint8_t* dst,Word rgb) {
        dst[0]=rgb>>16; dst[1]=rgb>>8; dst[2]=rgb;
    };
    struct Span { int left,right,period,offset; Word top,bottom; };
    std::vector<Span> spans;
    for (const auto& g:world.graphics) for (const auto& b:g.scroll) {
        const int offset=b.offset(view.follow_x,world.animation_tick,view.fraction);
        spans.push_back({int(b.left),int(b.right),int(b.period),offset,b.top,b.bottom});
    }
    for (Word j = 0; j < height; ++j) {
        const auto y = position(view.y, view.height, j, height);
        if (y < 0 || y >= world.height*8) continue;
        std::vector<const Span*> active;
        for (const auto& b:spans) if (y>=b.top && y<b.bottom) active.push_back(&b);
        for (Word i = 0; i < width; ++i) {
            const auto x = position(view.x, view.width, i, width);
            if (x < 0 || x >= world.width*8) continue;
            auto sample=x;
            for (const auto* span:active) {
                const auto& b=*span;
                if (x<b.left || x>=b.right) continue;
                const int local=int(x)-b.left+b.offset;
                sample=b.left+(local%b.period+b.period)%b.period;
                break;
            }
            const auto& t = world.background[(y/8)*world.width + sample/8];
            Word colour = 0;
            if (t.resource) {
                if (!bank || bank->id != t.resource) bank = banks.at(t.resource);
                const Word row = bank->rows.at(t.pattern*8 + y%8);
                const Word index = (row >> (4*(sample%8))) & 15;
                opaque[j*width+i]=index!=0;
                const auto entry=index ? t.palette*16+index : 0;
                colour = view.flash && entry<512 && flashed[entry/16] ? flash_rgb : bank->colour(entry,int(y));
            }
            auto* dst = pixels.data() + (j*width+i)*3;
            write_rgb(dst,colour);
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
        const auto* sprites=banks.at(a.resource);
        for (Word j=edge(top,view.y,view.height,height); j<bottom; ++j) {
            const auto v=position(view.y,view.height,j,height)-top;
            for (Word i=first; i<right; ++i) {
                const auto u=position(view.x,view.width,i,width)-left;
                const auto ink=frame.pixels.at(v*frame.width+(a.left ? frame.width-1-u : u));
                if (!ink || (opaque[j*width+i] && (bool(ink&256)!=a.flip_priority))) continue;
                const auto colour=(a.attribute&128) ? ((a.attribute&15)*16+(ink&15)) : ink&255;
                const Word c=a.palette && colour-a.palette_base<16 ? (*a.palette)[colour-a.palette_base] : sprites->colour(256+colour,a.y);
                auto* dst=pixels.data()+(j*width+i)*3;
                write_rgb(dst,view.flash && flashed[16+colour/16] ? flash_rgb : c);
            }
        }
    }
    return pixels;
}
}
