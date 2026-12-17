#include "hud.hpp"
#include <algorithm>
#include "import.hpp"
extern "C" {
#include "data/hud_data.h"
#include "data/player_data.h"
#include "data/system_data.h"
#include "video/picture_places.h"
}

namespace singular {
namespace {
const auto& data=hud_routes[1].data;
}
Hud::Hud(const Atlas& atlas,const World& world):panel(atlas.at(stock_base)) {
    if (panel.width!=96 || panel.height!=96 || panel.x || panel.y)
        throw std::runtime_error("unexpected HUD geometry");
    for (unsigned i=0;i<16;++i) palette[i]=world.graphics.at(0).colour(0x120+i,0);
    const auto& last=data.sequence[SEQUENCE_STEPS-1];
    for (auto id:{last.first_script,last.second_script}) {
        const auto& tint=atlas.hud_tints.at(id);
        palette.at(tint.address-0x120)=source_rgb(tint.colour);
    }
}

// Map the source plane-zero word to its pixel in the four HUD sprite parts.
void Hud::pixel(int address,int bit,bool set) {
    const int cell=address/64;
    int x=15-bit,y=address%64;
    if (cell>=0x194) {
        x+=16*((cell-0x194)%2);
        y+=16*((cell-0x194)/2);
    } else {
        x+=cell>=0x190 ? 64+16*(cell-0x190) : 32+16*(cell-0x180);
    }
    auto& ink=panel.pixels.at(y*panel.width+x);
    const int index=(ink&14)|int(set);
    ink=index ? 32+index : 0;
}

void Hud::digit(int step,int value,int previous,int offset) {
    for (int row=0;row<5;++row) {
        const int k=row+offset;
        const auto bits=k<5 ? data.tile_rows[previous][k] : data.tile_rows[value][k-5];
        // The low two bits are padding. Odd digits straddle two cells.
        for (int b=2;b<8;++b) {
            const bool spill=(step&1) && b>=6;
            const auto& word=data.tile_step_words[step/2+spill];
            const int bit=!(step&1) ? b+2 : spill ? b-6 : b+10;
            pixel(word.tile*16+word.word+row,bit,bits&(1<<b));
        }
    }
}

void Hud::transition(const Atlas& atlas,const Stats& stats) {
    const int count=sequence++;
    if (count==26) {
        sequence=-1;
        show_score=!show_score;
    } else if (count==17) {
        scoring=!show_score;
        score=blend=0;
        if (scoring) blend=5;
        numbers(stats);
    } else if (!(count&1)) {
        const auto& step=data.sequence[count/2];
        for (auto id:{step.first_script,step.second_script}) {
            const auto& tint=atlas.hud_tints.at(id);
            palette.at(tint.address-0x120)=source_rgb(tint.colour);
        }
        if (step.list) {
            const auto frame=step.list&128 ? (show_score ? stock_base : hud_base) :
                                              stock_base+step.list-0x60;
            const auto& source=atlas.at(frame);
            // Lists $61 through $65 replace the top-right two sprite
            // parts. Keep the health and heart cells live throughout.
            for (int y=0;y<16;++y)
                std::copy_n(source.pixels.begin()+y*96+32,64,panel.pixels.begin()+y*96+32);
        }
    }
}

void Hud::step(const Atlas& atlas,const Stats& stats,Word wave,bool playing) {
    if (sequence<0 && stock_timer && !--stock_timer) sequence=0;
    if (sequence>=0) transition(atlas,stats);
    else {
        if (playing && scoring && shown_stock!=stats.stock) {
            sequence=0;
            stock_timer=192;
        }
        numbers(stats);
    }
    if (health!=stats.health) {
        const bool fill=health<stats.health;
        if (fill) ++health;
        const int cell=0x5e - health;
        const int address=(HEALTH_BAR_FIRST_TILE+(cell/16)*HEALTH_BAR_ROW_TILES)*16+cell%16;
        for (int bit=8;bit<12;++bit) pixel(address,bit,fill);
        if (!fill) --health;
    }
    digit(8,stats.hearts%10,0,5);
    digit(9,stats.hearts/10,0,5);
    const bool ready=stats.hearts>=player_data.item_costs[stats.item];
    const auto& tint=atlas.hud_tints.at(data.wave_scripts[ready ? wave&7 : 0]);
    if (tint.address/16==0x12) palette[tint.address%16]=source_rgb(tint.colour);
}

void Hud::numbers(const Stats& stats) {
    if (!scoring) {
        shown_stock=stats.stock;
        digit(0,stats.stock%10,0,5);
        digit(1,stats.stock/10,0,5);
        int value=stats.score_add;
        for (int i=3;i<=6;++i,value/=10) digit(i,value%10,0,5);
    } else if (blend || score!=stats.score) {
        if (!blend && score%10000==stats.score%10000) ++blend;
        int before=score,now=stats.score;
        for (int i=1;i<=6;++i,before/=10,now/=10)
            if (before%10!=now%10) digit(i,now%10,before%10,blend);
        if (++blend==6) { score=stats.score; blend=0; }
    }
}

void BossGauge::step(int health,Word wave,Word& random) {
    if (done) return;
    if (!started) {
        const auto& row=system_stages[13].spawn_rows[2];
        x=row.x_in_screen;
        py=row.y_in_screen*256;
        keep.fill(0xffff);
        started=true;
    }
    if (x!=0xd8) x=(x-1)&255;
    const auto& hud=hud_routes[13].data;
    if (falling) {
        for (unsigned i=wave&1;i<8;i+=2) {
            auto cell=hud.boss_flash_cells[i];
            unsigned first=(cell.tile-0x7e0)*16+cell.word;
            for (unsigned j=0;j<64;++j) {
                const auto sample=advance_random(random);
                const auto mask=std::uint8_t(sample|(random>>16)|(random>>8)|hud.boss_flash_masks[flash&7]);
                keep.at(first+j)&=mask*257;
                bits.at(first+j)&=mask*257;
            }
        }
        ++flash;
        vy+=12;
        py+=vy;
        done=py>=65536;
        return;
    }
    const bool fill=health>shown;
    if (std::max(0,health)!=shown) {
        if (fill) ++shown;
        const int cell=94-shown;
        const unsigned tile=GAUGE_FIRST_TILE+(cell/16)*GAUGE_ROW_TILES+
            (shown>=63 ? GAUGE_SECOND_HALF_TILES : 0);
        const unsigned index=(tile-0x7e0)*16+cell%16;
        keep.at(index)&=0xff0f;
        bits.at(index)=fill ? 0xf0 : 0;
        if (!fill) --shown;
    }
    falling=health<0 && !shown;
}

void BossGauge::draw(Frame& image,const Frame& base) const {
    image=base;
    // The first two 16x32 parts sit above one 16x64 part on the right.
    for (int y=0;y<96;++y) for (int u=y<32 ? 0 : 16;u<32;++u) {
        const int cell=y<32 ? (u/16)*4+2*(y/16) : 1+2*((y-32)/16);
        const int bit=15-u%16;
        auto& pixel=image.pixels.at(y*32+u);
        int value=pixel&15;
        for (int plane=0;plane<4;++plane) {
            const int word=cell*64+plane*16+y%16;
            if (!(keep[word]&(1<<bit))) value&=~(1<<plane);
            if (bits[word]&(1<<bit)) value|=1<<plane;
        }
        pixel=value ? 7*16+value : 0;
    }
}

void Hud::append(std::vector<Actor>& actors,const Atlas& atlas,const Stats& stats,View view,const Arena* arena) {
    if (arena && arena->gauge.started && !arena->gauge.done) {
        const auto& bar=arena->gauge;
        bar.draw(gauge,atlas.at(gauge_frame));
        actors.push_back({gauge,view.x+int(view.width)-256+bar.x,view.y+(bar.py>>8),false,arena->body.bank});
    }
    const auto& rows=system_stages[1].spawn_rows;
    const auto icon=data.frames_for_state[stats.item];
    actors.push_back({panel,view.x+rows[0].x_in_screen,view.y+rows[0].y_in_screen,false,1,0,false,&palette,32});
    if (icon) actors.push_back({atlas.at(item_base+icon),view.x+rows[1].x_in_screen,view.y+rows[1].y_in_screen,false});
}
}
