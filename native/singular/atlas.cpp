#include "actor.hpp"
#include "import.hpp"
#include <fstream>
#include <algorithm>
#include <stdexcept>
extern "C" {
#include "data/sprite_data.h"
#include "data/object_data.h"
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
    // The three town streams write different artwork into shared cells.
    // Compile each pose with its source upload so they can coexist.
    auto stream_upload=[&](unsigned entry) -> const VramPieceList& {
        const auto& stream=object_data_stage2.sections[entry];
        const VramPieceList* upload=nullptr;
        for (unsigned i=0;i+1<stream.count;++i) {
            const auto& r=stream.records[i];
            if (r.handler!=2) continue;
            if (upload) throw std::runtime_error("ambiguous town upload");
            upload=lists.vram[r.number>>7][r.number&127].list;
        }
        if (!upload) throw std::runtime_error("missing town upload");
        return *upload;
    };
    const auto& roof=stream_upload(3);
    const auto& middle=stream_upload(5);
    const auto& lower=stream_upload(7);
    Store base{};

    const auto& scene=scene_calls[0x15];
    for (unsigned i=0; i<scene.count; ++i) upload(base,scene.calls[0][i]);
    std::ofstream out(argv[1],std::ios::binary);
    auto put=[&](unsigned value) { out.put(char(value&255)); out.put(char(value>>8)); };
    put(0x5341); put(2); put(frame_count);
    for (Word n = 0; n < frame_count; ++n) {
        Frame image{};
        int set=-1;
        Word index=n;
        if (n && (n<=0x31 || (n>=0x52 && n<=0x54) || n==0x45 || n==0x51 || n==0x46 || n==0x47 || n==0x72 || (n>=0x62 && n<=0x65) || n==0x66 || n==0x67 || n==0x32 || n==0x33 || (n>=0x42 && n<=0x44) ||
            (n>=0x73 && n<=0x76))) set=0;
        if (n>whip_base && n<=whip_base+31) { set=1; index-=whip_base; }
        if (n>item_base && ((n<=item_base+0x24 || (n>=item_base+0x2c && n<=item_base+0x37)) || (n>=item_base+0x38 && n<=item_base+0x4d))) { set=3; index-=item_base; }
        if (n>walker_base && n<=walker_base+0x31) { set=4; index-=walker_base; }
        if (n>street_base && n<=street_base+30) { set=7; index-=street_base; }
        if ((n>=picture_base+5 && n<=picture_base+11) || n==picture_base+13 || n==picture_base+19) { set=6; index-=picture_base; }
        if (n>=mote_base) { set=6; index=0x0e + n-mote_base; }
        else if (n>=head_base) { set=6; index=0x24+n-head_base; }
        else if (n>=chain_base) { set=6; index=0x14+n-chain_base; }
        else if (n>=plank_base) { set=6; index=0x31+n-plank_base; }
        else if (n>=raft_base) { set=6; index=1+n-raft_base; }
        else if (n>=secret_base) { set=6; index=0x1c+n-secret_base; }
        else if (n>=big_base) { set=8; index=n-big_base; }
        else if (n>=serpent_base) { set=8; index=n-serpent_base; }
        else if (n>=flight_base) { set=4; index=0x45+n-flight_base; }
        else if (n>=rise_base) { set=3; index=0x4e + n-rise_base; }
        else if (n>=spark_base) { set=1; index=0x7d+n-spark_base; }
        else if (n>=flash_base) { set=1; index=0x8e + n-flash_base; }
        if (set>=0) {
            const auto& frame=sets[set][index];
            Store words=base;
            const int layout=n>=big_base ? 1 : n>=flight_base || (set==6 && index<=11) ? 2 :
                ((set==4 && index>=0x28) || (set==7 && index>=7) || n>=rise_base ? 1 : 0);
            for (int area=0;area<=layout;++area) {
                auto id=system_stages[1].section_lists[area];
                upload(words,*lists.vram[id>>7][id&127].list);
            }
            if (n>=head_base && n<mote_base) upload(words,middle);
            else if (n>=chain_base) upload(words,lower);
            else if (n>=big_base && n<secret_base) upload(words,roof);
            if (!set) {
                const auto* list=lists.vram[0][player_data.animation_sounds[index]].list;
                if (!list || !frame.count) throw std::runtime_error("missing player pose " + std::to_string(index));
                upload(words,*list);
            }
            if (frame.count) {
                int right=-128,bottom=-128;
                image.x=image.y=127;
                for (unsigned i=0;i<frame.count;++i) {
                    const auto& part=frame.parts[i];
                    image.x=std::min(image.x,int(part.x));
                    image.y=std::min(image.y,int(part.y));
                    right=std::max(right,part.x+(part.wide ? 32 : 16));
                    bottom=std::max(bottom,part.y+(16<<std::min(2,int(part.height_code))));
                }
                image.width=right-image.x;
                image.height=bottom-image.y;
                image.pixels.resize(image.width*image.height);
            }
            for (int i=frame.count-1; i>=0; --i) {
                const auto& part = frame.parts[i];
                const int w = part.wide ? 32 : 16;
                const int h = 16 << std::min(2,int(part.height_code));
                // NativePCE aligns the first cell to the sprite dimensions.
                const int first=part.cell & ~((w==32 ? 1 : 0) | (h==64 ? 6 : h==32 ? 2 : 0));
                for (int y=0; y<h; ++y) for (int x=0; x<w; ++x) {
                    int u = part.flip_x ? w-1-x : x;
                    int v = part.flip_y ? h-1-y : y;
                    int cell = first + u/16 + 2*(v/16);
                    unsigned index = 0;
                    for (int plane=0; plane<4; ++plane)
                        index |= ((words.at(cell*64+plane*16+v%16) >> (15-u%16)) & 1) << plane;
                    if (!index) continue;
                    int dx=x+part.x-image.x, dy=y+part.y-image.y;
                    image.pixels.at(dy*image.width+dx) = (part.front ? 0 : 256) | (part.palette*16+index);
                }
            }
        }
        put(image.x+128); put(image.y+128); put(image.width); put(image.height);
        for (auto ink:image.pixels) put(ink);
    }
    for (unsigned script:player_scripts) {
        const auto* cycle=lists.effect[0][script];
        if (!cycle) throw std::runtime_error("missing player palette");
        put(cycle->hold);
        put(cycle->forever ? 0 : cycle->rounds+1);
        put(cycle->count);
        for (unsigned i=0;i<cycle->count;++i) {
            const auto& entry=cycle->palettes[i];
            if ((entry.first&511)!=256 || entry.blocks!=2)
                throw std::runtime_error("unexpected player palette range");
            for (int k=0;k<16;++k) {
                Word colour=source_rgb(entry.colours[k]);
                put(colour&65535);
                put(colour>>16);
            }
        }
    }
    out.close();
    return !out;
}
