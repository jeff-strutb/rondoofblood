#include "reference.h"
#include "../play.hpp"
extern "C" {
#include "data/object_data.h"
}
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <set>
using namespace singular;

int main(int argc,char **argv) {
    if (argc!=6) return 2;
    std::ifstream pads(argv[4]);
    if (!pads) return 2;
    unsigned remaining=0,expected_pad=0;
    bool revealed=false,crossed=false;
    std::ifstream input("stage1.world",std::ios::binary), trace(argv[1]);
    auto world=World::read(input);
    const int entry=std::stoi(argv[3]);
    if (entry!=0 && entry!=1) return 2;
    // Independent placement checks for the original street and middle town.
    const int base_x=entry ? 1024 : 0;
    const int base_y=entry ? 224-256 : 216;
    if (entry) for (auto& e:world.events) if (e.type==Type::start) {
        e.x=1056;
        e.y=416;
    }
    Play play(world,Stats::new_run(),Play::StageOpening{static_cast<Word>(std::stoul(argv[2]))});
    // Adjacent streams coexist. Count only sources in the C run's stream
    // when checking premature or duplicate activations.
    std::set<Word> sources,lights;
    const auto& stream=object_data_stage2.sections[entry];
    for (const auto& e:world.events) {
        if (e.resource!=unsigned(entry+1)) continue;
        for (unsigned i=0;i+1<stream.count;++i) {
            const auto& r=stream.records[i];
            if (e.slot==r.slot && e.progress==r.event && e.behavior==r.kind &&
                e.handler==r.handler && e.argument==r.start_arg) sources.insert(e.id);
        }
    }
    static const World* grid=&world;
    auto terrain=[](int x,int y)->unsigned char {
        if (unsigned(x)>=grid->width*8 || unsigned(y)>=grid->height*8) return 0;
        return grid->terrain[grid->index(x,y)].attribute;
    };
    const std::string scenario=argv[5];
    bool on_stairs=false,launched=false,caught=false,turned=false,burst=false,joined=false;
    int thrown_slot=0;
    unsigned count=0, frame, held, wave, rng;
    while (trace>>frame) {
        int sx,sy,state,phase,pose,x,y,vx,vy,left,whip,box,health,hearts,item,score,add,stock;
        unsigned river,skyline,facade;
        trace>>held>>wave>>rng>>sx>>sy>>state>>phase>>pose>>x>>y>>vx>>vy>>left
             >>whip>>box>>health>>hearts>>item>>score>>add>>stock>>river>>skyline>>facade;
        if (!trace || ++count!=frame) return 2;
        if (!remaining && (!(pads>>std::dec>>remaining>>std::hex>>expected_pad) || !remaining)) return 2;
        if (held!=expected_pad) return 2;
        --remaining;
        const auto before=play.kinematics();
        play.step({bool(held&32)-bool(held&128),bool(held&64)-bool(held&16),
                   bool(held&1),bool(held&2),bool(held&4)});
        auto check=[&](const char *field,long expected,long actual) {
            if (expected==actual) return;
            std::cerr<<"frame "<<frame<<" input "<<held<<" state "<<state<<"."<<phase
                     <<" "<<field<<" expected "<<expected<<" got "<<actual<<"\n";
            throw std::runtime_error("gameplay divergence");
        };
        const auto k=play.kinematics();
        const auto& stats=play.stats();
        check("x",x+sx+base_x*256,k.x);
        int feet=y+sy+(base_y+22)*256;
        if (scenario=="stair_fall" && feet>=448*256) {
            // At the first pixel of the next row, the room trace still
            // sees the cropped strip. Probe the actual floor with C.
            auto lower=[](int x,int y)->unsigned char {
                return grid->terrain.at(grid->index(x+1024,y+224)).attribute;
            };
            auto r=reference_move(before.x-1024*256,before.y-224*256,vx,vy,2,lower);
            check("unobstructed descent",before.y+vy,feet);
            feet=r.py+224*256;
            joined=feet<before.y+vy;
        }
        check("feet",feet,k.y);
        if (state>=5 && state<=8) {
            on_stairs=true;
            if (launched && (scenario!="stair_whip" || phase==1)) caught=true;
            if (caught && state==8) turned=true;
        } else if (on_stairs && state==3) launched=true;
        check("vx",vx,k.vx);
        check("vy",vy,k.vy);
        // The town no longer snaps the camera to the old room boundary.
        if (!entry) {
            check("scroll",sx,play.horizontal_scroll());
            const auto view=play.camera(400,224,false);
            const auto& bands=world.graphics.front().scroll;
            auto sample=[&](const ScrollBand& band) {
                return (view.follow_x+band.offset(view.follow_x,play.elapsed(),view.fraction))%int(band.period);
            };
            check("skyline",(skyline>>8)%bands.at(0).period,sample(bands[0]));
            check("river",(river>>8)%bands.at(1).period,sample(bands[1]));
            check("facade",(facade>>8)%512,view.follow_x%512);
        }
        check("state",state,play.player_state().state);
        check("phase",phase,play.player_state().phase);
        check("pose",pose,play.pose());
        check("left",left,play.facing_left());
        check("whip",whip,play.current_whip().frame);
        check("hitbox",!!box,!!play.current_whip().box);
        check("health",health,stats.health);
        check("hearts",hearts,stats.hearts);
        check("item",item,stats.item);
        check("score",score,stats.score);
        check("pending score",add,stats.score_add);
        check("stock",stock,stats.stock);
        check("wave",wave,play.elapsed()&255);
        check("random",rng,play.random_state());
        // loop.c scroll_axis subtracts integer pixels from object positions.
        const int origin=(sx&~255)+base_x*256;
        unsigned matched=0,chips=0;
        int slot;
        while (trace>>slot && slot) {
            int kind,s,f,px,py,dx,dy,step,timer,hp;
            trace>>kind>>s>>f>>px>>py>>dx>>dy>>step>>timer>>hp;
            if (!trace) return 2;
            // Object coordinates are signed 16.8 relative to the original view.
            if (px>=0x800000) px-=0x1000000;
            if (py>=0x800000) py-=0x1000000;
            if (scenario=="stair_fall" && kind==0x9a) {
                const Entity* chip=nullptr;
                for (const auto& e:play.entities())
                    if (e.role==Role::rubble && e.id==0 && e.argument==chips) chip=&e;
                check("missing debris",1,chip!=nullptr);
                check("debris x",px+origin,chip->px);
                check("debris y",py+sy+base_y*256,chip->py);
                check("debris vx",dx,chip->vx);
                check("debris vy",dy,chip->vy);
                check("debris frame",f,chip->debris.frame);
                ++chips;
                continue;
            }
            if (entry && kind==0x3c) {
                const Entity* secret=nullptr;
                for (const auto& e:play.entities())
                    if (e.kind==kind && sources.count(e.id)) secret=&e;
                check("secret present",1,secret!=nullptr);
                check("secret x",px+origin,secret->px);
                check("secret y",py+sy+base_y*256,secret->py);
                revealed|=f!=0;
                check("secret frame",f,secret->debris.frame);
                check("secret timer",timer,secret->debris.timer);
                check("secret step",step,secret->debris.step);
                continue;
            }
            if (kind>=0x83 && kind<=0x93) {
                const Entity *drop=nullptr;
                for (const auto& e:play.entities()) if (e.role==Role::drop && e.kind==kind) {
                    if (e.slot>=0) { if (e.slot+48==slot) drop=&e; continue; }
                    for (const auto& source:world.events)
                        if (e.id==source.id && source.slot==slot) drop=&e;
                }
                check("pickup slot",slot,drop ? slot : -1);
                check("pickup x",px+origin,drop->px);
                check("pickup y",py+sy+base_y*256,drop->py);
                check("pickup vx",dx,drop->vx);
                check("pickup vy",dy,drop->vy);
                check("pickup state",s,drop->pickup.state);
                check("pickup frame",f,s ? drop->pickup.frame : drop->light.pose.frame);
                ++matched;
                continue;
            }
            if (kind!=0x22 && kind!=0xb0 && kind!=0x81 && kind!=0x32) continue;
            const Entity *match=nullptr;
            for (const auto& e:play.entities()) {
                if (kind==0x22 && e.role==Role::walker && e.slot==slot-48) match=&e;
                if ((kind==0x22 && e.role==Role::guard) || (kind==0x32 && e.role==Role::block))
                    for (const auto& source:world.events)
                        if (source.id==e.id && source.slot+(kind==0x32)==slot) match=&e;
                if ((kind==0xb0 || kind==0x81) && e.role==Role::breakable && e.kind==(kind&127) &&
                    e.x()==(px+origin)/256 && e.y()==py/256+sy/256+base_y) match=&e;
            }
            check("missing object slot",slot,match ? slot : -1);
            ++matched;
            const auto& e=*match;
            if (kind==0x81 || kind==0xb0) lights.insert(e.id);
            const auto& anim=kind==0x22 ? e.walker.pose : kind==0x32 ? e.block.pose : e.light.pose;
            check("actor x",px+origin,e.px);
            check("actor vx",dx,e.vx);
            // Replay the throw from launch with the original C routine on
            // connected terrain. The room trace has no floor past x=0.
            if (scenario=="town" && kind==0x32 && s==3) {
                if (!thrown_slot) {
                    thrown_slot=slot;
                    reference_throw(px+origin,py+sy+base_y*256,dx,dy,terrain);
                } else {
                    check("throw slot",thrown_slot,slot);
                    crossed|=px<0;
                    auto block=reference_block_tick(0);
                    check("throw x",block.x,e.px);
                    check("throw y",block.y,e.py);
                    check("throw vx",block.vx,e.vx);
                    check("throw vy",block.vy,e.vy);
                    check("throw bounces",block.bounces,e.block.bounces);
                }
            }
            if (!(scenario=="town" && kind==0x32 && s==3 && px<0)) {
                check("actor y",py+sy+base_y*256,e.py);
                check("actor vy",dy,e.vy);
            }
            check("actor state",s,kind==0x22 ? e.walker.state : kind==0x32 ? e.block.state : e.light.state);
            check("actor frame",f,anim.frame);
            check("actor step",step,anim.step);
            check("actor timer",timer,anim.timer);
            if (kind==0x22) check("walker health",hp,e.walker.damage.health&255);
        }
        if (!trace) return 2;
        if (scenario=="stair_fall") {
            unsigned actual=0;
            for (const auto& e:play.entities()) actual+=e.role==Role::rubble && !e.id;
            check("debris count",chips,actual);
            burst|=chips==6;
        }
        unsigned sounds;
        if (!(trace>>sounds)) return 2;
        check("sound count",sounds,play.sound_commands().size());
        for (unsigned i=0;i<sounds;++i) {
            unsigned command;
            if (!(trace>>command)) return 2;
            check("sound command",command,play.sound_commands()[i]);
        }
        unsigned population=0;
        for (const auto& e:play.entities()) {
            if (!sources.count(e.id)) continue;
            // The original clears a light when it leaves [-128,383].
            // The connected world keeps an already verified light alive.
            int screen=e.x()-(origin>>8);
            if (e.role==Role::breakable && lights.count(e.id) && (screen< -128 || screen>=384)) continue;
            population+=e.role==Role::block || e.role==Role::guard || e.role==Role::walker || (e.role==Role::drop && e.kind>=0x83 && e.kind<=0x93) || (e.role==Role::breakable && (e.kind==0x30 || e.kind==1));
        }
        if (population!=matched) for (auto& e:play.entities())
            std::cerr<<e.id<<" @"<<e.x()<<","<<e.y()<<" kind "<<e.kind<<"\n";
        check("active walkers, pickups and lights",matched,population);
    }
    if (scenario=="stair_fall" && !(launched && !caught && burst && joined)) return 2;
    if (scenario=="stair_turn" && !turned) return 2;
    if (scenario=="stair_whip" && !caught) return 2;
    pads>>std::ws;
    if (remaining || !pads.eof()) throw std::runtime_error("incomplete trace");
    if (std::string(argv[5])=="secret" && !revealed) throw std::runtime_error("secret never revealed");
    if (std::string(argv[5])=="town" && !crossed) throw std::runtime_error("block never crossed");
    std::cout<<count<<" original gameplay frames compared\n";
    return count && trace.eof() ? 0 : 2;
}
