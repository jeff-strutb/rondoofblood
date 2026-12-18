#include "actor.hpp"
#include "courtyard_data.h"
#include "import.hpp"
#include <fstream>
#include <algorithm>
#include <stdexcept>
extern "C" {
#include "data/sprite_data.h"
#include "data/gate_data.h"
#include "data/secret_pickup_data.h"
#include "data/stage3s_data.h"
#include "data/frame_list.h"
#include "data/object_data.h"
#include "data/player_data.h"
#include "data/scene_call_data.h"
#include "data/system_lists_data.h"
#include "data/system_data.h"
#include "data/standins_done_data.h"
}
using namespace singular;
int main(int argc, char** argv) {
    if (argc != 2) return 1;
    const auto& lists = system_lists[0][1];
    const auto& sets = sprite_tables_by_scene[0x15][0]->sets;
    using Store = std::array<std::uint16_t,32768>;
    auto upload=[](Store& words,const VramPieceList& list,const Store* kept=nullptr) {
        if (!list.busy) throw std::runtime_error("missing pose upload");
        for (unsigned i=0; i<list.busy->count; ++i) {
            const auto& p=list.busy->pieces[i];
            if (p.in_map || (p.kept ? !kept : !p.words)) throw std::runtime_error("invalid pose upload");
            for (unsigned k=0; k<p.count; ++k)
                words.at(p.tile.tile*16+p.tile.word+k)=p.kept ? kept->at(0x7e00+p.kept_from+k) : p.words[k];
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
    Store shaft{};
    const auto& vertical=scene_calls[0x1b];
    for (unsigned i=0;i<vertical.count;++i) upload(shaft,vertical.calls[0][i]);
    const auto shaft_saved=shaft;
    const auto load=system_stages[14].section_lists[0];
    upload(shaft,*system_lists[0][14].vram[load>>7][load&127].list,&shaft_saved);
    std::array<bool,129> bridge_frames{};
    for (unsigned i=1;i<=14;++i) bridge_frames[i]=true;
    for (auto list:stage3s_data.chain_lists)
        for (unsigned i=0;i<list->count;++i) bridge_frames.at(list->pairs[i].frame)=true;
    const auto& courtyard=system_lists[0][13];
    const auto& yard_scene=scene_calls[0x18];
    Store yard{};
    for (unsigned i=0;i<yard_scene.count;++i) upload(yard,yard_scene.calls[0][i]);
    const auto saved=yard;
    const auto boss=read_courtyard();
    std::array<bool,65> boss_frames{};
    for (auto list:{boss.enter,boss.swoop,boss.walk,boss.turn,boss.crouch,boss.rise,
                    boss.drop,boss.sweep,boss.throwing,boss.sink})
        for (unsigned i=0;i<list->count;++i) boss_frames.at(list->pairs[i].frame)=true;
    const auto yard_list=system_stages[13].section_lists[0];
    upload(yard,*courtyard.vram[yard_list>>7][yard_list&127].list,&saved);
    std::ofstream out(argv[1],std::ios::binary);
    auto put=[&](unsigned value) { out.put(char(value&255)); out.put(char(value>>8)); };
    put(0x5341); put(7); put(frame_count);
    for (Word n = 0; n < frame_count; ++n) {
        Frame image{};
        int set=-1;
        Word index=n;
        if ((n>=1 && n<=0x38) || (n>=0x3c && n<=0x3f) ||
            (n>=0x42 && n<=0x48) || (n>=0x51 && n<=0x59) ||
            (n>=0x5c && n<=0x6b) || (n>=0x72 && n<=0x79)) set=0;
        if (n>whip_base && n<=whip_base+31) { set=1; index-=whip_base; }
        if (n>item_base && ((n<=item_base+0x24 || (n>=item_base+0x2c && n<=item_base+0x37)) || (n>=item_base+0x38 && n<=item_base+0x4d))) { set=3; index-=item_base; }
        if (n>walker_base && n<=walker_base+0x31) { set=4; index-=walker_base; }
        if (n>street_base && n<=street_base+30) { set=7; index-=street_base; }
        if ((n>=picture_base+5 && n<=picture_base+11) || n==picture_base+13 || n==picture_base+19) { set=6; index-=picture_base; }
        if (n>=bridge_base) {
            index=n>=bridge_fade ? 0x5f : n-bridge_base;
            if (index && bridge_frames.at(index)) set=4;
        }
        else if (n==gate_frame) { set=5; index=gate_routes[1].first_frames[0]; }
        else if (n>=shaft_base) { set=7; index=0x12+n-shaft_base; }
        else if (n>=reward_piece) { set=3; index=0x67+n-reward_piece; }
        else if (n>=reward_base) { set=7; index=1+(n-reward_base)%17; }
        else if (n==gauge_frame) {
            const auto& row=system_stages[13].spawn_rows[2];
            set=row.sprite_set; index=row.frame;
        }
        else if (n>=court_burst) { set=3; index=0x4e + n-court_burst; }
        else if (n>=wyvern_base) {
            index=n>=wyvern_fade ? 0x20 : n-wyvern_base;
            if (boss_frames[index] || (index>=0x21 && index<=0x29) || (index>=0x3a && index<=0x3e)) set=4;
        }
        else if (n>=court_light) { set=7; index=0x12+n-court_light; }
        else if (n>=court_base) { set=6; index=1+n-court_base; }
        else if (n>=stock_base) { set=5; index=n==stock_base ? 1 : 2; }
        else if (n>=piece_base) { set=1; index=0x62+std::min(10u,n-piece_base); }
        else if (n>=death_base) { set=0; index=0x52; }
        else if (n==hud_base) { set=5; index=1; }
        else if (n>=cross_base) { set=1; index=0x87+std::min(5u,n-cross_base); }
        else if (n==shield_frame) { set=1; index=0x7a; }
        else if (n>=rain_base) { set=1; index=n==rain_base ? 0x61 : 0x75; }
        else if (n>=blade_base) { set=1; index=n-blade_base+(n<blade_base+2 ? 0x5b : 0x6c); }
        else if (n>=clock_base) { set=1; index=0x4a+n-clock_base; }
        else if (n==chain_tail) { set=1; index=0x2c; }
        else if (n>=held_base) { set=1; index=0x52+n-held_base; }
        else if (n>=volley_base) { set=1; index=0x39+n-volley_base; }
        else if (n>=flask_base) { set=1; index=0x55+n-flask_base; }
        else if (n>=arc_base) {
            if (n<arc_base+12 || n>=arc_base+15) set=1;
            index=0x20+n-arc_base;
        }
        else if (n>=mote_base) { set=6; index=0x0e + n-mote_base; }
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
            const auto& set_data=n==gate_frame ? sets :
                n>=shaft_base ? sprite_tables_by_scene[0x1b][0]->sets : n>=court_base ? sprite_tables_by_scene[0x18][0]->sets : sets;
            if (!set_data[set]) throw std::runtime_error("missing sprite set");
            const auto& frame=set_data[set][index];
            Store words=base;
            const int layout=n>=hud_base ? 0 : n>=big_base ? 1 : n>=flight_base || (set==6 && index<=11) ? 2 :
                ((set==4 && index>=0x28) || (set==7 && index>=7) || n>=rise_base ? 1 : 0);
            for (int area=0;area<=layout;++area) {
                auto id=system_stages[1].section_lists[area];
                upload(words,*lists.vram[id>>7][id&127].list);
            }
            if (n>=bridge_base) {
                words=shaft;
                if (n>=bridge_fade) for (unsigned i=0;i<=n-bridge_fade;++i) {
                    const unsigned step=((i+1)*19)&63;
                    for (const auto& pattern:stage3s_data.chain_patterns)
                        for (unsigned k=step>>4;k<STAGE3S_CHAIN_PATTERN_WORDS;k+=4) {
                            auto at=pattern[k];
                            words.at(at.tile*16+at.word)&=~(1u<<(step&15));
                        }
                }
            } else if (n==gate_frame) {
                const auto id=gate_routes[1].list_offsets[0]+index;
                upload(words,*lists.vram[0][id].list);
            } else if (n>=shaft_base) words=shaft;
            else if (n>=reward_base) {
                words=yard;
                upload(words,*courtyard.vram[1][1].list,&saved);
                const auto& d=*secret_pickup_tables[OBJECT_TABLES_STAGE2S];
                if (n<reward_piece) for (unsigned pass=0;pass<(n-reward_base)/17;++pass)
                    for (const auto& pattern:d.pattern_words) for (auto at:pattern) {
                        auto& word=words.at(at.tile*16+at.word);
                        word=((word>>1)&0x7f00)|((word<<1)&0xfe);
                    }
            } else if (n>=wyvern_base && n<court_burst) {
                words=yard;
                const auto id=boss_frames[index] ? boss.uploads[index-1] : 0;
                if (id) {
                    const auto* group=courtyard.vram[1][id+1].list;
                    if (!group) throw std::runtime_error("missing boss upload "+std::to_string(id));
                    upload(words,*group,&saved);
                }
                for (unsigned i=wyvern_fade;i<n;++i) {
                    const auto step=((i-wyvern_fade+1)*19)&63;
                    for (unsigned cell=0;cell<27;++cell)
                        for (unsigned j=step>>4;j<64;j+=4)
                            words.at(courtyard_pattern(cell,j))&=~(1u<<(step&15));
                }
            } else if (n>=court_base) words=yard;
            else if (n>=stock_base || n==hud_base) {
                const unsigned id=n==hud_base ? 0x64 : n==stock_base ? 0x65 : 0x60+n-stock_base;
                upload(words,*lists.vram[0][id].list);
            } else if (n>=piece_base) {
                upload(words,*lists.vram[0][0x60].list);
            } else if (n>=cross_base && n<hud_base) {
                upload(words,*lists.vram[0][player_data.item_crash_lists[3]].list);
            } else if (n>=blade_base && n<death_base) {
                const auto list=player_data.item_crash_lists[n>=rain_base ? 4 : 0];
                if (n!=shield_frame) upload(words,*lists.vram[0][list].list);
            }
            else if (n>=clock_base && n<death_base) upload(words,*lists.vram[0][player_data.item_use_lists[6]].list);
            else if (n==chain_tail) upload(words,*lists.vram[0][player_data.item_use_lists[8]].list);
            else if (n>=arc_base && n<held_base) {
                upload(words,*lists.vram[0][player_data.item_use_lists[index<0x28 ? 2 : index<0x39 ? 3 : index<0x55 ? 5 : 4]].list);
            } else if (n>=head_base && n<mote_base) upload(words,middle);
            else if (n>=chain_base && n<arc_base) upload(words,lower);
            else if (n>=big_base && n<secret_base) upload(words,roof);
            if (!set) {
                const auto* list=lists.vram[0][player_data.animation_sounds[index]].list;
                if (!list || !frame.count) throw std::runtime_error("missing player pose " + std::to_string(index));
                upload(words,*list);
            }
            // StageClearBitRowsAt visits four points per frame in each
            // sprite cell. The final cross and both death sprites share it.
            if (n>=cross_base && n!=hud_base && n<stock_base) {
                const bool body=n>=death_base && n<piece_base;
                const unsigned origin=body ? 0x608 : 0x6c0;
                const unsigned count=n>=death_base ? 6 : 11;
                const unsigned start=body ? death_base : n>=piece_base ? piece_base+10 : cross_base+5;
                for (unsigned i=start;i<n;++i) for (unsigned j=0;j<4;++j) {
                    const auto progress=std::uint8_t(((i-start)*4+j)*0x23);
                    for (unsigned cell=0;cell<count;++cell) for (unsigned plane=0;plane<4;++plane)
                        words.at(origin*16+cell*64+plane*16+(progress>>4))&=
                            standins_done_data.clear_bit_masks[progress&15];
                }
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
    for (unsigned item:{2,3,4,5,8,6,0}) {
        const auto& cycle=*lists.effect[0][item ? player_data.item_use_scripts[item] : player_data.item_crash_scripts[0]];
        if (cycle.count!=1 || cycle.palettes->first!=0x150 || cycle.palettes->blocks!=2)
            throw std::runtime_error("unexpected projectile palette");
        for (unsigned i=0;i<16;++i) {
            Word colour=source_rgb(cycle.palettes->colours[i]);
            put(colour&65535);
            put(colour>>16);
        }
    }
    for (unsigned i=6;i<=23;++i) {
        const auto& entry=*lists.colour[0][i];
        put(entry.at);
        put(entry.colour);
    }
    for (int i=2;i<=16;++i) {
        const auto* e=courtyard.effect[1][i];
        if (!e || e->count!=1 || e->palettes->first!=0x170 || e->palettes->blocks!=2)
            throw std::runtime_error("unexpected reward palette");
        for (int j=0;j<16;++j) {
            const auto colour=source_rgb(e->palettes->colours[j]);
            put(colour&65535); put(colour>>16);
        }
    }
    out.close();
    return !out;
}
