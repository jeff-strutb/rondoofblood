#include "footing.hpp"
#include "play.hpp"
#include "reference.h"
#include "rules.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace singular;
static int comparisons;
#define CHECK(condition) do { ++comparisons; if (!(condition)) throw std::runtime_error(#condition); } while (false)

static void compare_pose(const Animation& a,JumpResult r) {
    CHECK(a.number==unsigned(r.animation));
    CHECK(a.frame==unsigned(r.frame));
    CHECK(a.step==unsigned(r.step));
    CHECK(a.timer==unsigned(r.timer));
}
int main() {
    Buttons buttons;
    for (unsigned sequence=0;sequence<256;++sequence)
        for (unsigned i=0;i<4;++i) {
            unsigned bits=(sequence>>(i*2))&3;
            const auto pressed=reference_pad(bits);
            CHECK(buttons.read(bits)==pressed);
        }
    for (int f:{-1,1}) for (int d:{-1,0,1}) for (int attack:{0,1})
        for (int held:{0,1,32,33,128,129}) {
            Air air;
            air.start(d,f);
            auto r=reference_jump(f<0,d<0 ? 128 : d>0 ? 32 : 0,178);
            CHECK(r.vx==air.vx && r.vy==air.vy && r.y==175);
            CHECK(r.kind==int(air.kind) && r.left==(air.facing<0));
            compare_pose(air.pose,r);
            for (int i=0;i<80;++i) {
                const auto pad=i<4 ? held : (held^0xa0)&(held&32 ? 129 : 33);
                air.control(pad&128 ? -1 : pad&32 ? 1 : 0,pad&1,attack);
                r=reference_control(pad,attack);
                CHECK(r.vx==air.vx && r.left==(air.facing<0));
                air.gravity();
                air.pose.tick();
                r=reference_player_tick();
                CHECK(r.vy==air.vy);
                compare_pose(air.pose,r);
            }
        }
    for (unsigned id:{0,1,2,3,4,5,8,9,10,11,16}) {
        Animation a;
        reference_animation(id);
        a.start(id);
        for(int i=0;i<256;++i) {
            a.tick();
            compare_pose(a,reference_player_tick());
        }
    }
    for (unsigned kind:{0x20u,0x2du,0x3fu}) for (unsigned arg:{0u,1u,2u,11u,13u,19u}) {
        if (kind==0x3f && arg>=3) continue;
        for (unsigned seed=0;seed<16;++seed) {
            Word random=seed;
            Entity e{Role::decoration,1,kind,arg,1,0,124*256};
            for (int i=0;i<160;++i) {
                auto r=reference_picture(i,kind,arg,seed);
                ++e.age;
                e.animate_picture(random);
                CHECK(r.frame==e.debris.frame && r.timer==e.debris.timer && r.step==e.debris.step);
                CHECK(r.y==unsigned(e.py) && r.seed==random);
                CHECK(r.set==(kind==0x2d ? 3u : 6u));
                CHECK((r.flip==128)==(kind==0x2d));
            }
        }
    }
    Word seed=0;
    World room(64,32);
    for (unsigned y=0;y<32;++y) for (unsigned x=0;x<64;++x)
        if (y>=25 || (x==10 && y>=22)) room.terrain[y*64+x].attribute=3;
    static const World* grid=&room;
    auto terrain=[](int x,int y)->unsigned char {
        if (unsigned(x)>=512 || unsigned(y)>=256) return 0;
        return grid->terrain[grid->index(x,y)].attribute;
    };
    for (int left:{0,1}) for (int x=60;x<100;++x) for (int dir:{16,64}) {
        Animation a; a.start(1);
        Stair stair;
        auto r=reference_climb(x,200,left,dir,terrain);
        CHECK(stair.start(room,x,200,left ? -1 : 1,dir,a)==bool(r.state));
    }
    room.events.push_back({1,Type::start,152,200,1,1,0,0});
    for (int direction:{-1,1}) for (int attack_at:{-1,2,15,36,52}) {
        reference_ground_start(terrain);
        Play play(room);
        for (int i=0;i<85;++i) {
            int dx=i<8 ? direction : (i>=18 && i<23) ? -direction : 0;
            int dy=i>=9 && i<35 ? 1 : i>=49 && i<57 ? -1 : 0;
            bool hit=attack_at>=0 && i>=attack_at && i<attack_at+5;
            unsigned held=(dx<0 ? 128 : dx>0 ? 32 : 0)|(dy<0 ? 16 : dy>0 ? 64 : 0)|(hit ? 2 : 0);
            auto r=reference_ground(held);
            play.step({dx,dy,false,hit});
            if (r.frame!=play.pose() || r.x!=play.x() || r.left!=play.facing_left())
                std::cerr<<"ground "<<i<<" attack "<<attack_at<<" original "<<r.x<<" "<<r.frame<<" "<<r.left<<" actual "<<play.x()<<" "<<play.pose()<<" "<<play.facing_left()<<"\n";
            CHECK(r.whip==int(play.current_whip().frame));
            CHECK(bool(r.hitbox)==bool(play.current_whip().box));
            CHECK(r.frame==play.pose() && r.x==play.x() && r.left==play.facing_left());
        }
    }
    for (int dir:{-1,0,1}) for (int hit:{-1,9,26,37})
    for (int second:{-1,7,14,21}) {
        reference_ground_start(terrain);
        Play play(room);
        for (int i=0;i<75;++i) {
            bool jump=(i>=2 && i<=4) || (second>=0 && i>=second && i<second+3);
            bool attack=i==hit;
            int dx=i>=4 && i<31 ? dir : 0;
            auto r=reference_ground((dx<0 ? 128 : dx>0 ? 32 : 0)|(attack ? 2 : 0)|jump);
            play.step({dx,0,jump,attack});
            if (r.frame!=play.pose() || r.x!=play.x() || r.feet!=play.feet() ||
                r.left!=play.facing_left() || r.whip!=int(play.current_whip().frame)) {
                std::cerr<<"jump tick "<<i<<" dir "<<dir<<" attack "<<hit<<" second "<<second
                         <<" expected "<<r.x<<","<<r.feet<<" pose "<<r.frame<<" whip "<<r.whip
                         <<" actual "<<play.x()<<","<<play.feet()<<" pose "<<play.pose()
                         <<" whip "<<play.current_whip().frame<<"\n";
                throw std::runtime_error("air sequence mismatch");
            }
            ++comparisons;
        }
    }
    for (int state:{0,2,3,4,5,6,7,8}) for (int left:{0,1})
    for (int press:{0,11,12,13,16,20}) for (int hit:{0,12,14,17}) {
        Whip whip; Spark spark;
        Animation attack;
        for (int i=0;i<32;++i) {
            unsigned pressed=press==i ? (left ? 128 : 32) : 0;
            whip.pending=hit && i==hit;
            auto r=reference_whip(i,state,left,pressed,whip.pending);
            whip.tick(state,i,left ? -1 : 1,pressed,attack);
            spark.tick(hit && i==hit && whip.active,161,145,126,110);
            CHECK(r.spark==spark.frame);
            if (r.spark) CHECK(int(r.sx)==spark.x && int(r.sy)==spark.y);
            CHECK(r.active==whip.active);
            if(r.frame!=whip.frame || r.attr!=whip.attribute) std::cerr<<i<<" state "<<state<<" expected "<<r.frame<<" "<<r.attr<<" actual "<<whip.frame<<" "<<whip.attribute<<"\n";
            CHECK(r.frame==whip.frame && r.attr==whip.attribute);
            CHECK(r.box==bool(whip.box));
            CHECK(r.step==whip.step && r.timer==whip.timer);
            CHECK(r.player_timer==attack.timer);
            if (!whip.active) break;
            CHECK(r.struck==whip.struck);
        }
        CHECK(!whip.active);
    }
    std::ifstream file("stage1.world",std::ios::binary);
    static World castle=World::read(file);
    {
        auto street=castle;
        auto& events=street.events; events.erase(std::remove_if(events.begin(),events.end(),[](const Event& e){
            return e.type!=Type::start && !(e.type==Type::object && e.behavior==0x34);
        }),events.end());
        CHECK(street.events.size()==2);
        Play play(street);
        reference_water(0,0);
        int max_camera=0;
        for (unsigned tick=1;tick<=1500;++tick) {
            play.step({tick<=750 ? 1 : -1,0,tick<=750 && play.x()>=98 && play.x()<103});
            int camera=std::min(768,play.camera(256,224,false).x);
            max_camera=std::max(max_camera,camera);
            auto original=reference_water(tick,camera);
            street.animate(tick,play.wave());
            for (unsigned i=0;i<15;++i) for (unsigned y=0;y<8;++y) {
                auto row=street.graphics.at(0).rows[(0x180+i)*8+y];
                unsigned planes=0;
                for (int x=0;x<8;++x) {
                    auto pixel=(row>>(4*x))&3;
                    planes|=(pixel&1)<<(7-x);
                    planes|=(pixel>>1)<<(15-x);
                }
                CHECK((planes & (i<10 ? 65535 : 255))==original.rows[i][y]);
            }
        }
        CHECK(max_camera==768);
    }
    static int ox,oy;
    auto stair_grid=[](int x,int y)->unsigned char {
        return Footing{castle}.tile(x+ox,y+oy);
    };
    int climbs=0;
    for (const auto& event:castle.events) if (event.type==Type::stair) {
        const int length=event.argument,dir=event.behavior ? 1 : -1;
        ox=(int(event.x)+std::min(0,dir*length)-40)&~7;
        oy=int(event.y)-48;
        for (bool down:{false,true}) for (bool reverse:{false,true}) for (bool strike:{false,true}) {
            int x=int(event.x)+(down ? 0 : dir*length);
            int feet=int(event.y)+(down ? 0 : length);
            int facing=down ? dir : -dir;
            int held=down ? 64 : 16;
            Animation a; a.start(1);
            Stair stair;
            bool active=stair.start(castle,x,feet,facing,held,a);
            auto r=reference_climb(x-ox,feet-oy,facing<0,held,stair_grid);
            CHECK(active==bool(r.state));
            if (!active) continue;
            int px=x*256,py=feet*256;
            for (int i=0;i<650 && active;++i) {
                if (reverse && i==64) held=held==64 ? 16 : 64;
                if (i>=40 && i<50) held=0;
                if (i==50) held=down ? 64 : 16;
                unsigned buttons=strike && i==35 ? 2 : 0;
                r=reference_climb(0,0,0,held|buttons,nullptr);
                active=stair.step(castle,px,py,facing,held|buttons,a,buttons);
                CHECK(active==bool(r.state));
                CHECK(r.px+ox*256==px && r.py+oy*256==py);
                CHECK(r.left==(facing<0));
                CHECK(r.animation==int(a.number) && r.frame==int(a.frame));
                CHECK(r.step==int(a.step) && r.timer==int(a.timer));
                if (active) {
                    CHECK(r.state==stair.state && r.phase==stair.phase);
                    CHECK(r.reach==stair.reach && r.turn==stair.turn);
                }
            }
            CHECK(!active);
            ++climbs;
        }
    }
    CHECK(climbs==56);
    for (int state:{0,1,2,3,4,5,6,7,8,10}) for (int phase:{0,1}) for (bool left:{false,true}) {
        int feet=(state==3 || state==4) ? 152 : 200;
        int px=152*256,py=feet*256;
        Animation pose;
        Hurt hurt;
        hurt.start(state,phase,left);
        for (int i=0;i<100 && hurt.active;++i) {
            auto r=reference_hurt(i,state,phase,left,feet,terrain);
            hurt.step(room,px,py,1,pose);
            CHECK(px==r.px && py==r.py);
            CHECK(hurt.vx==r.vx && hurt.vy==r.vy);
            CHECK(int(pose.frame)==r.frame);
            CHECK(hurt.active==(r.state==9 || r.state==10));
        }
        CHECK(!hurt.active);
    }
    Footing footing{room};
    for (int x=56;x<=112;++x) for (int y=160;y<224;++y)
        for (bool left:{false,true}) for (int posture=0;posture<3;++posture) {
            auto r=reference_terrain(x,y,left,posture,terrain);
            CHECK(r.raw==footing.floor(x,y,left,false));
            CHECK(r.depth==footing.floor(x,y,left));
            CHECK(r.wall==footing.wall(x,y,left,Posture(posture)));
        }
    for (int x=56;x<=112;++x) for (int y=164;y<=208;y+=2)
    for (int speed:{-320,320}) for (int vy:{-256,0,384,1792}) for (int state:{0,1,2}) {
        int px=x*256+199,py=y*256+99,vx=speed;
        auto r=reference_move(px,py,vx,vy,state,terrain);
        footing.move(px,py,vx,vy,false,state==2,state==1);
        CHECK(px==r.px && py==r.py && vx==r.vx);
    }
    for (unsigned kind:{0x83u,0x84u}) for (int start:{5,97,99}) for (int y:{120,198}) for (int touch:{0,75,400}) {
        Stats stats; stats.hearts=start;
        Entity e{Role::drop,1,kind,0,1,150*256,y*256};
        reference_pickup_start(kind,e.x(),e.y(),stats.hearts,terrain);
        e.delay=16;
        e.pickup.overlap(e,0,0,8,20,0,0);
        bool alive=true;
        for (int i=0;i<400 && alive;++i) {
            int edge=kind==0x83 ? 12 : 32;
            int dx=i>=touch ? 11 : (i%2 ? edge : 0);
            int dy=i>=touch ? 23 : (i%2 ? 0 : edge+12);
            auto r=reference_pickup_tick(dx,dy);
            auto& h=e.pickup;
            alive=h.tick(e,room,0,stats,0,0,false);
            CHECK(alive==bool(r.alive) && stats.hearts==r.hearts);
            if (!alive) break;
            h.overlap(e,e.x()+dx,e.y()+dy,8,20,0,0);
            CHECK(r.taken==h.taken && r.delay==e.delay);
            CHECK(r.state==int(h.state) && r.frame==int(h.frame));
            CHECK(r.timer==int(h.timer) && r.angle==h.angle);
            CHECK(r.x==e.px && r.y==e.py && r.vx==e.vx && r.vy==e.vy);
        }
        CHECK(!alive);
        if (y==120) {
            int gain=touch<400 ? (kind==0x83 ? 1 : 5) : 0;
            CHECK(stats.hearts==std::min(99,start+gain));
        }
    }
    for (unsigned kind=0x85;kind<=0x88;++kind)
    for (int score:{0,1999,3999,5999,7999,9999,999998})
    for (int touch:{20,300,400}) for (int stock:{3,99}) {
        Stats stats;
        stats.score=score;
        stats.stock=stock;
        stats.score_add=stock==99 ? 9998 : 0;
        reference_pickup_start(kind,150,120,stats.hearts,terrain);
        reference_score_start(score,stats.score_add,stock);
        Entity e{Role::drop,1,kind,0,1,150*256,120*256};
        e.delay=16;
        auto& h=e.pickup;
        h.overlap(e,0,0,8,20,0,0);
        bool alive=true,marker=false;
        for (int i=0;i<400 && alive;++i) {
            int dx=i>=touch ? 0 : 40;
            auto r=reference_pickup_tick(dx,0);
            alive=h.tick(e,room,0,stats,0,0,false);
            CHECK(alive==bool(r.alive));
            CHECK(r.score==stats.score && r.add==stats.score_add && r.stock==stats.stock);
            if (!alive) break;
            if (e.kind!=0x9f) h.overlap(e,e.x()+dx,e.y(),8,20,0,0);
            else marker=true;
            CHECK(r.kind==int(e.kind) && r.state==int(h.state));
            CHECK(r.frame==int(h.frame) && r.picture==int(h.picture));
            CHECK(r.timer==int(h.timer) && r.delay==e.delay);
            CHECK(r.x==e.px && r.y==e.py && r.vx==e.vx && r.vy==e.vy);
        }
        CHECK(!alive && marker==(touch<400));
    }
    for (unsigned kind:{0x8cu,0x8du}) for (int held=0;held<=8;++held)
    for (bool left:{false,true}) for (int touch:{20,100}) {
        reference_pickup_start(kind,150,120,5,terrain);
        reference_item_start(held,left);
        Stats stats;
        stats.item=held;
        Entity e{Role::drop,1,kind,0,1,150*256,120*256};
        e.delay=16;
        auto& h=e.pickup;
        h.overlap(e,0,0,8,20,0,0);
        int player_x=0,player_y=0;
        bool alive=true;
        int swaps=0;
        for (int i=0;i<300 && alive;++i) {
            int dx=i>=touch ? 0 : 40;
            auto r=reference_pickup_tick(dx,0);
            int old=stats.item;
            alive=h.tick(e,room,0,stats,player_x,player_y,left);
            if (old!=stats.item) ++swaps;
            CHECK(alive==bool(r.alive));
            CHECK(r.item==stats.item && r.first_use==stats.first_use && r.hearts==stats.hearts);
            if (!alive) break;
            player_x=e.px+dx*256;
            player_y=e.py;
            h.overlap(e,player_x/256,player_y/256,8,20,0,0);
            CHECK(r.kind==int(e.kind) && r.state==int(h.state));
            CHECK(r.frame==int(h.frame) && r.picture==int(h.picture));
            CHECK(r.timer==int(h.timer) && r.delay==e.delay);
            CHECK(r.x==e.px && r.y==e.py && r.vx==e.vx && r.vy==e.vy);
            if (swaps==2) break;
        }
        CHECK(!alive || swaps==2);
    }
    // The original works in screen coordinates. Translate the same test
    // into the large map and move the logical camera by the same amount.
    World shifted(128,64);
    for (unsigned y=0;y<32;++y) for (unsigned x=0;x<64;++x)
        shifted.terrain[(y+32)*128+x+64]=room.terrain[y*64+x];
    for (unsigned kind:{0x83u,0x84u}) for (int axis:{0,1}) for (int d=-36;d<=36;++d) {
        Stats stats;
        reference_pickup_start(kind,150,120,stats.hearts,terrain);
        Entity e{Role::drop,1,kind,0,1,(150+512)*256,(120+256)*256};
        e.delay=16;
        e.pickup.overlap(e,0,0,8,20,512,256);
        for (int i=0;i<18;++i) {
            const int dx=axis ? 0 : d, dy=axis ? d : 0;
            auto r=reference_pickup_tick(dx,dy);
            bool alive=e.pickup.tick(e,shifted,256,stats,0,0,false);
            CHECK(alive==bool(r.alive) && stats.hearts==r.hearts);
            if (!alive) break;
            CHECK(e.px==r.x+512*256 && e.py==r.y+256*256);
            e.pickup.overlap(e,e.x()+dx,e.y()+dy,8,20,512,256);
            CHECK(r.taken==e.pickup.taken && r.delay==e.delay);
        }
    }
    for (unsigned arg:{0x86u,0xadu}) for (int player:{24,235}) {
        Entity e{Role::walker,1,0x22,arg,1,0,80*256};
        auto& w=e.walker;
        std::vector<Entity> pieces;
        int threshold=(arg&15)*16;
        for (int tick=0;tick<48;++tick) {
            int x=threshold+4-tick;
            if (tick<=5) e.px=x*256;
            auto r=reference_hidden(tick,x,player,arg,terrain);
            auto action=w.tick(e,room,player,178,0,0,true);
            CHECK(r.px==e.px && r.py==e.py && r.vx==e.vx && r.vy==e.vy);
            CHECK(r.state==int(w.state) && r.phase==int(w.phase) && r.frame==int(w.pose.frame));
            CHECK(r.left==w.left && bool(r.box)==(w.state!=4 || w.phase>=2));
            CHECK((action==Walker::emerge)==(tick==5));
            CHECK((action==Walker::conceal)==(tick==1));
            CHECK(r.script==((tick==1 || tick==5) ? int((arg>>4)&7)+(tick==5) : -1));
            if (action==Walker::emerge)
                for (unsigned i=0;i<4;++i) pieces.push_back({Role::fragment,1,0x33,i,1,e.px,e.py});
            for (auto& f:pieces) {
                auto b=reference_fragment(f.argument);
                f.step_fragment();
                CHECK(b.script==int(f.argument) && b.frame==int(f.debris.frame));
                CHECK(b.px==f.px && b.py==f.py && b.vx==f.vx && b.vy==f.vy);
            }
        }
    }
    bool bounced=false,expired=false,launched=false;
    for(unsigned arg : {0u,16u,18u}) for(int hit : {8,180,520,1200}) {
        Entity e{Role::walker,1,34,arg,1,204*256,(arg ? 176 : 160)*256};
        reference_walker_start(e.x(),e.y(),arg,terrain);
        Entity block{Role::block,1,0x32,0,1,0,0};
        bool active=false;
        for(int i=0;i<1400;++i) {
            int player=i<64 ? 16 : (i<220 ? 210 : 8);
            auto r=reference_walker_tick(player,178,i==hit);
            auto& w=e.walker;
            if(i==hit) w.hit=true;
            auto action=w.tick(e,room,player,178,0,0,true);
            if (arg && (active || action==Walker::follow)) {
                if (!active) { block.px=e.px; block.py=e.py; }
                bool strike=i==100 && hit==520;
                auto b=reference_block_tick(strike);
                auto& state=block.block;
                if (strike) state.hit=true;
                active=state.tick(block,room,&e);
                CHECK(active==bool(b.alive));
                launched |= b.state==3;
                bounced |= b.bounces>0;
                expired |= !active;
                if (active) {
                    CHECK(b.state==int(state.state));
                    CHECK(b.x==block.px && b.y==block.py);
                    CHECK(b.vx==block.vx && b.vy==block.vy);
                    CHECK(b.frame==int(state.pose.frame) && b.timer==int(state.pose.timer));
                    CHECK(b.step==int(state.pose.step));
                    CHECK(b.bounces==int(state.bounces) && b.count==int(state.remaining));
                }
            }
            CHECK((action!=Walker::clear)==bool(r.alive));
            if (!r.alive) break;
            CHECK(r.state==int(w.state) && r.phase==int(w.phase));
            CHECK(r.x==e.px && r.y==e.py && r.vx==e.vx && r.vy==e.vy);
            CHECK(r.frame==int(w.pose.frame) && r.timer==int(w.pose.timer) && r.step==int(w.pose.step));
            if (r.dx!=w.dx || r.dy!=w.dy || r.w!=w.half_w || r.h!=w.half_h) std::cerr<<i<<" "<<r.dx<<" "<<r.dy<<" "<<r.w<<" "<<r.h<<" vs "<<w.dx<<" "<<w.dy<<" "<<w.half_w<<" "<<w.half_h<<"\n";
            CHECK(r.dx==w.dx && r.dy==w.dy && r.w==w.half_w && r.h==w.half_h);
        }
    }
    CHECK(launched && bounced && expired);
    for (int i=0;i<65536;++i) {
        auto expected=reference_random(seed);
        advance_random(seed);
        CHECK(seed==expected);
    }
    for (unsigned used=0;used<64;++used) for (unsigned state:{0u,1u})
        for (int speed:{-2,0,1,2}) for (unsigned wait:{0u,1u,128u,65535u}) {
            if (!state && wait) continue;
            auto original=reference_spawn({seed,wait,state,used},speed);
            SpawnerState spawner{bool(state),wait};
            int slot=spawner.tick(speed,used,seed);
            CHECK(original.random==seed && original.wait==spawner.wait);
            CHECK(original.state==spawner.initialized);
            CHECK(original.mask==(slot<0 ? used : used|(1u<<slot)));
            advance_random(seed);
        }
    for (unsigned kind:{0x9bu,0x9cu}) {
        reference_debris_start(kind);
        Entity e{Role::debris,1,kind,0,1,0,160*256};
        bool alive=true;
        for (int i=0;i<100 && alive;++i) {
            auto r=reference_debris_tick();
            alive=e.step_debris();
            CHECK(alive==bool(r.alive));
            if (!alive) break;
            CHECK(r.y==e.py && r.vy==e.vy);
            CHECK(r.frame==int(e.debris.frame) && r.step==int(e.debris.step));
            CHECK(r.timer==int(e.debris.timer));
        }
        CHECK(!alive);
    }
    for (unsigned kind:{0x81u,0xb0u,0xb1u})
    for (unsigned flags:{0u,128u}) for (unsigned used=0;used<16;++used)
        for (unsigned argument:{0x83u,0x84u,0x85u,0x86u,0x87u,0x8cu,0x8du}) {
            reference_light_start(kind,argument,flags);
            Light light; light.kind=kind;
            for (int i=0;i<50;++i) {
                unsigned hit=i==49 ? 5 : i%5;
                auto original=reference_light_tick(hit,used);
                int slot=light.tick(hit,argument,flags,used);
                CHECK(original.kind==light.kind && original.state==light.state);
                CHECK(original.frame==light.pose.frame && original.timer==light.pose.timer);
                CHECK(original.step==light.pose.step && original.invulnerable==light.immunity);
                CHECK(original.marked==light.marked);
                CHECK(original.piece==unsigned(slot<0 ? 0 : 0x50+slot));
                if (slot>=0) {
                    CHECK(original.piece_y==unsigned(160+light.piece_y));
                    CHECK(original.piece_kind==light.piece_kind);
                }
            }
        }
    std::cout<<comparisons<<" field checks against native C passed\n";
}
