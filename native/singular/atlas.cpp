#include "actor.hpp"
#include <fstream>
#include <stdexcept>
extern "C" {
#include "data/sprite_data.h"
#include "data/player_data.h"
#include "data/scene_call_data.h"
#include "data/system_lists_data.h"
#include "data/system_data.h"
}
using namespace singular;
int main(int argc, char** argv) {
    if (argc != 2) return 1;
    const auto& lists = system_lists[0][1];
    const auto& sets = sprite_tables_by_scene[0x15][0]->sets;
    using Store = std::array<std::uint16_t,32768>;
    auto upload=[](Store& words,const VramPieceList& list) {
        for (unsigned i=0; i<list.busy->count; ++i) {
            const auto& p=list.busy->pieces[i];
            if (!p.words || p.in_map || p.kept) throw std::runtime_error("invalid pose upload");
            for (unsigned k=0; k<p.count; ++k)
                words.at(p.tile.tile*16+p.tile.word+k)=p.words[k];
        }
    };
    Store base{};
    const auto& scene=scene_calls[0x15];
    for (unsigned i=0; i<scene.count; ++i) upload(base,scene.calls[0][i]);
    std::ofstream out(argv[1],std::ios::binary);
    for (Word n = 0; n < frame_count; ++n) {
        Frame image{};
        int set=-1;
        Word index=n;
        if (n && (n<=0x31 || (n>=0x52 && n<=0x54) || n==0x46 || n==0x47 || n==0x72 || n==0x66 || n==0x67 || n==0x32 || n==0x33 || (n>=0x42 && n<=0x44) ||
            (n>=0x73 && n<=0x76))) set=0;
        if (n>whip_base && n<=whip_base+31) { set=1; index-=whip_base; }
        if (n>item_base && (n<=item_base+0x24 || (n>=item_base+0x38 && n<=item_base+0x4d))) { set=3; index-=item_base; }
        if (n>walker_base && n<=walker_base+0x31) { set=4; index-=walker_base; }
        if (n>street_base && n<=street_base+30) { set=7; index-=street_base; }
        if ((n>=picture_base+5 && n<=picture_base+11) || n==picture_base+13 || n==picture_base+19) { set=6; index-=picture_base; }
        if (n>=rise_base) { set=3; index=0x4e + n-rise_base; }
        else if (n>=spark_base) { set=1; index=0x7d+n-spark_base; }
        else if (n>=flash_base) { set=1; index=0x8e + n-flash_base; }
        if (set>=0) {
            const auto& frame=sets[set][index];
            Store words=base;
            const int layout=set==6 && index<=11 ? 2 :
                ((set==7 && index>=7) || n>=rise_base ? 1 : 0);
            for (int area=0;area<=layout;++area) {
                auto id=system_stages[1].section_lists[area];
                upload(words,*lists.vram[id>>7][id&127].list);
            }
            if (!set) {
                const auto* list=lists.vram[0][player_data.animation_sounds[index]].list;
                if (!list || !frame.count) throw std::runtime_error("missing player pose " + std::to_string(index));
                upload(words,*list);
            }
            for (int i=frame.count-1; i>=0; --i) {
                const auto& part = frame.parts[i];
                const int w = part.wide ? 32 : 16;
                const int h = 16 << std::min(2,int(part.height_code));
                for (int y=0; y<h; ++y) for (int x=0; x<w; ++x) {
                    int u = part.flip_x ? w-1-x : x;
                    int v = part.flip_y ? h-1-y : y;
                    int cell = part.cell + u/16 + 2*(v/16);
                    unsigned index = 0;
                    for (int plane=0; plane<4; ++plane)
                        index |= ((words.at(cell*64+plane*16+v%16) >> (15-u%16)) & 1) << plane;
                    if (!index) continue;
                    int dx = frame_width/2+x+part.x, dy = origin_y+y+part.y;
                    if (dx<0 || dx>=frame_width || dy<0 || dy>=frame_height) throw std::runtime_error("pose outside atlas " + std::to_string(n));
                    image[dy*frame_width+dx] = (part.front ? 0 : 256) | (part.palette*16+index);
                }
            }
        }
        out.write(reinterpret_cast<const char*>(image.data()), sizeof(image));
    }
    out.close();
    return !out;
}
