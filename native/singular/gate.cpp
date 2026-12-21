#include "world.hpp"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace singular {
namespace {
constexpr int width=160, height=224;
constexpr int centre=96;

// The upper sixteen tile rows use the red of the burning sky and the
// indigo of the courtyard. Stagger the cloud edges on whole pixels.
int grain(int x,int y) {
    Word n=Word(x)*12347u+Word(y)*71333u;
    n=(n^(n>>7))*2654435761u;
    return int(n>>27);
}
// The last town roof recedes behind the stone turret. Draw it on the
// town plane so that its eaves keep pace with the windows beneath.
int roof(int x,int y) {
    int slope=70-std::abs(x-11)/2;
    if (y<slope) return 2;
    if (y==slope || y==80 || y==83) return 1;
    if (y==slope+1 || y==82) return 4;
    if (y<80) return (x+y/3)%5 && y%3 ? 3 : 2;
    return x%8==0 ? 2 : 3;
}

// Grey ashlar on the same course as the far curtain wall. The first
// column of the drum catches a little light from the burning street.
int turret(int x,int y) {
    const int u=x-54,d=std::abs(2*u-49)/2;
    if (d>=25 || y<64) return 0;
    const int h=y-(d<16 ? 2 : d<21 ? 1 : 0);
    const int n=grain(x,y);
    if (h<64 || (h<71 && u%10>=6 && u<46)) return 0;
    if (h<72) {
        if (h==64) return 13;
        if (h==65 || h==71 || u%10==5) return 1;
        return u%10==0 || h==66 ? 12 : 11;
    }
    if (h<82) {
        const int ledge[]={1,13,12,11,1,1,11,12,11,1};
        return h>76 && u%6<2 ? 1 : ledge[h-72];
    }
    if (d>=22) return 0;
    if (d==21) return 1;
    if (h==104 || h==106) return 1;
    if (h==105) return d<16 ? 13 : 12;
    for (int slit:{10,24,38}) {
        const int dx=std::abs(u-slit);
        if (dx<3 && h>=86+dx && h<100) {
            if (dx==2) return u<slit ? 1 : 12;
            if (h==99) return 13;
            return 1;
        }
    }
    const int v=(h-82)%4;
    const int joint=(u+(h/4%2)*4)%8;
    if (!v || !joint) return 1;
    if (u<=5 && v==1) return 3;
    if (d>16 || h>119) return v==1 || n<6 ? 11 : 1;
    if (v==1) return n<4 ? 11 : d<10 && n<13 ? 13 : 12;
    return n<5 ? 1 : n<10 && d<10 ? 12 : 11;
}
int sky(int x,int y,int phase) {
    const int noise=grain(x,y);
    if (int stone=turret(x,y)) return stone;
    if (y>=104 && x>=48) {
        const int h=y-104;
        if (!h || h==4 || h==11) return 1;
        if (h<4) return h==1 ? 13 : 12;
        if (h<10) return x%8<3 ? 1 : h==5 ? 13 : 12;
        if (h<22) return noise<8 ? 1 : noise<22 ? 11 : 12;
        return 1;
    }
    const int red=y<24 ? 1 : 2;
    // Short, broken contours follow the two cloud speeds of effect 13.
    const int u=x+phase;
    const int curl=std::abs(8-u%16)/2+std::abs(4-(u+3)%8)/2;
    const int mist=grain(u%32,y);
    int blue=1;
    if (y<22) {
        if (y>=8 && (y+curl+mist/5>24 || (mist<3 && y+curl>13)))
            blue=mist<9 ? 7 : 6;
    } else if (y<32) {
        int ridge=(y+curl+mist/13)%7;
        blue=ridge<2 ? 9 : ridge==2 ? 10 : ridge==6 ? 7 : 8;
    } else {
        const int rise=std::abs(16-u%32)/3+curl/2+mist/15;
        const int line=y-rise;
        blue=line<36 ? 8 : line<71 ? 9 : 8;
        if (y>=32 && y<48 && line>=34 && line<40 && mist>7)
            blue=(line==35 || line==39) ? 10 : 9;
        if (y>=72 && y<80 && line>=70 && line<=73) blue=line==71 ? 8 : 9;
        if (y>=88 && y<96 && line>=86 && line<89) blue=9;
    }
    const int edge=x-5+((noise&3)-2)+std::abs(8-(y+x/3)%16)-4;
    if (edge<16 || (y<24 && edge<60-y)) return red;
    if (y>=24) {
        const int shade=edge+(y-24)/6+((x^y)&1)*8+noise/5;
        if (shade<49) return red;
        if (shade<59) return 14;
        if (shade<74) return 15;
    }
    return blue;
}

// The wall has a four-pixel brick course and a stepped round arch.
// The flanking rubble is laid in irregular courses with dark mortar.
int town_edge(int y) {
    if (y<64) return 0;
    if (y<72) return 54;
    if (y<82) return 53;
    if (y<104) return 57;
    if (y<136) return 48;
    // Each step is a course of broken brick. Fire remains on the
    // original twenty two-line wave bands up to the base of the wall.
    constexpr int edge[]={48,48,51,51,48,45,42,42,39,34,34,30,26,26,24,19,19,13};
    return edge[(y-136)/4];
}
int wall(int x,int y) {
    const int dx=std::abs(x-centre), n=grain(x,y);
    const int end=town_edge(y);
    const int ledge=dx<32 ? 128 : 136;
    if (y<ledge) return x<54 ? (y%5==0 ? 2 : 3) : 1;
    if (x<end) return 1;
    if (dx<32) {
        if (y<136) {
            if ((x+4)%24>=16) return 1;
            if (y==128) return n<8 ? 8 : 7;
            if (y==131 || y==132 || y==135) return 1;
        }
        if (dx<24 && y>=144) {
            const int rise=std::max(0,166-y);
            const int r=dx*dx+rise*rise;
            if (r<16*16) return y>=205 && dx<14 ? 14 : 1;
            if (r<22*22) {
                const bool joint=rise ? std::abs(2*dx-rise)<3 || std::abs(dx-2*rise)<3 || !dx
                                      : y%8==0;
                if (joint) return 1;
                if (r<17*17) return 2;
                if (r<18*18) return 3;
                if (r<19*19) return 5;
                if (r<20*20) return 7;
                return r<21*21 ? 6 : 1;
            }
        }
        const int u=(x+(y/4%2)*4)%8;
        if (y%4==3 || !u) return 1;
        if (y%4==0) return u==1 || u==7 ? 6 : 7;
        return n<6 ? 3 : n<15 ? 5 : 4;
    }
    if (y<144) {
        const int u=(x+4)%16;
        if (y==136) return u<8 ? 3 : 1;
        if (y==137) return u<8 ? 8 : 1;
        if (y==138 || y==140) return u<8 ? 3 : y==138 ? 6 : 8;
        return n<14 ? 2 : 3;
    }
    if (y<147 || y==151) return 1;
    if (y<151) return x%4==3 ? 1 : y-145;
    const int bx=x+((y-152)/8%2)*6;
    const int block=grain(bx/12,y/8);
    const int u=bx%12,v=(y-152)%8;
    const int joint=3+(block%3);
    const bool split=block<13 || (u>7 && block<23);
    if (!v || !u || (v==1 && (u<2 || u>9)) || (v==7 && (u<2 || u>10)) ||
        (split && v==joint) || (block>=13 && block<23 && u==7)) return 1;
    if (x<end+4) return u<5 ? 9 : 6;
    if (v==1 || (v==2 && u==2) || (split && v==joint+1)) return y>=192 ? 3 : block<9 ? 5 : n<12 ? 7 : 6;
    if (v==7 || u==11 || n<2) return 1;
    if (v>5 || y>=192) return n<15 ? 2 : 3;
    return block<9 ? 3 : n<14 ? 3 : n<28 ? 4 : 5;
}

int paving(int x,int y) {
    const int u=(x+(y/8%2)*7)%16,v=y%8;
    int shade=std::clamp(7-(v+std::abs(u-7))/2+grain(x,y)%3,1,8);
    if (!u || (u<3 && v>5) || (u>13 && v>6)) shade=1;
    if (y>215 && shade>2) shade-=2;
    return x<38+(y-208)/2 ? 8+(shade+1)/2 : shade;
}
Word pattern_row(int x,int y,int phase) {
    Word row=0;
    for (int i=0;i<8;++i) {
        int ink=y<128 ? sky(x+i,y,phase) : y<208 ? wall(x+i,y) : paving(x+i,y);
        row|=Word(ink)<<(4*i);
    }
    return row;
}
}

void courtyard_gate(World& world,Word column,Word row,Word bank,Word id) {
    if (column>=world.width || width/8>world.width-column || row>=world.height || height/8>world.height-row)
        throw std::runtime_error("gate outside world");
    Graphics gate{};
    gate.id=id;
    const Word colours[]={
        0,0,0x240000,0x492400,0x922400,0xff6d00,0x000024,0x000049,
        0x240049,0x24006d,0x240092,0x242424,0x494949,0x6d6d6d,0x490024,0x240024,
        0,0,0x240000,0x492400,0x6d2400,0x242400,0x6d4900,0x926d24,
        0xb66d24,0,0,0,0,0,0x24006d,0x920000,
        0,0,0x242400,0x494900,0x6d6d00,0x929200,0xb6b624,0xdbdb49,0xffff6d,
        0,0x240024,0x242449,0x49496d
    };
    std::copy(std::begin(colours),std::end(colours),gate.colours.begin());
    for (auto& g:world.graphics) if (g.id==bank) {
        for (auto t:g.tracks) if (t.target==Target::colour && t.index>=9 && t.index<=13) {
            t.index+=16;
            gate.colours[t.index]=t.samples.front();
            gate.tracks.push_back(std::move(t));
        }
        std::vector<ScrollBand> bands;
        for (const auto& b:g.scroll) {
            if (b.right!=(column+width/8)*8 || b.left+b.period>column*8 || b.left+b.travel>column*8)
                throw std::runtime_error("gate cuts a scroll source");
            for (Word line=b.top;line<b.bottom;) {
                auto span=b;
                span.top=line;
                const int end=town_edge(line-row*8);
                do { ++line; } while (line<b.bottom && town_edge(line-row*8)==end);
                span.bottom=line;
                span.right=column*8+end;
                bands.push_back(span);
            }
        }
        const auto& skyline=bands.at(0);
        if (skyline.top!=row*8+24 || skyline.rate!=3 || skyline.period<536)
            throw std::runtime_error("unexpected skyline");
        for (int y=0;y<88;y+=8) for (int x=0;x<24;x+=8) {
            auto& tile=world.background.at(world.index(skyline.left+512+x,skyline.top+y));
            if (tile.resource!=bank) throw std::runtime_error("town roof outside corridor");
            Word pattern=width*height/64+(y/8)*3+x/8;
            for (int j=0;j<8;++j) for (int i=0;i<8;++i)
                gate.rows[pattern*8+j]|=Word(roof(x+i,y+j))<<(4*i);
            tile={id,pattern,0};
        }
        g.scroll=std::move(bands);
    }
    if (gate.tracks.size()!=5) throw std::runtime_error("missing corridor fire colours");
    for (int y=0;y<height;y+=8) for (int x=0;x<width;x+=8) {
        auto& tile=world.background[(row+y/8)*world.width+column+x/8];
        if (tile.resource!=(y<24 ? 0 : bank)) throw std::runtime_error("unexpected gate site");
        const Word pattern=(y/8)*(width/8)+x/8;
        for (int j=0;j<8;++j) {
            Word index=pattern*8+j;
            gate.rows[index]=pattern_row(x,y+j,0);
            if (y>=48) continue;
            Track track{Target::pattern,index,y<32 ? 2u : 4u,{}};
            for (int phase=0;phase<32;++phase) track.samples.push_back(pattern_row(x,y+j,phase));
            if (std::any_of(track.samples.begin(),track.samples.end(),[&](Word v){return v!=gate.rows[index];}))
                gate.tracks.push_back(std::move(track));
        }
        tile={id,pattern,y<128 ? 0u : y<208 ? 1u : 2u};
    }
    // Pad the three parallax planes beyond the original final viewport.
    // The remaining columns wrap into view on the left as Richter advances.
    const Word start=(column+width/8)*8;
    const auto court=std::find_if(world.graphics.begin(),world.graphics.end(),[&](const Graphics& g) {
        return !g.scroll.empty() && g.scroll.front().left==start && g.scroll.front().top==row*8;
    });
    if (court==world.graphics.end()) throw std::runtime_error("missing courtyard planes");
    Word pattern=width*height/64+33;
    for (const auto& band:court->scroll) {
        if (band.speed) continue;
        const Word visible=256+band.travel*band.rate/8;
        if (visible%8 || band.top%8 || band.bottom%8 || band.period!=band.right-start)
            throw std::runtime_error("unexpected courtyard plane");
        for (Word y=band.top;y<band.bottom;y+=8) for (Word x=visible;x<band.period;x+=8) {
            auto& tile=world.background.at(world.index(start+x,y));
            if (tile.resource!=court->id || pattern>=gate.rows.size()/8)
                throw std::runtime_error("courtyard extension outside background");
            const int local=y-row*8;
            for (int j=0;j<8;++j)
                gate.rows[pattern*8+j]=pattern_row(160+x,local+j,0);
            tile={id,pattern++,local<128 ? 0u : 1u};
        }
    }
    world.graphics.push_back(std::move(gate));
}
}
