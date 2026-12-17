#pragma once
#include "play.hpp"

namespace singular {
class Hud {
    Frame panel,gauge;
    SpritePalette palette{};
    int health=0,score=0,blend=0;
    int shown_stock=0,stock_timer=192,sequence=-1;
    bool scoring=false,show_score=false;
    void numbers(const Stats&);
    void transition(const Atlas&,const Stats&);
    void digit(int step,int value,int previous,int offset);
    void pixel(int address,int bit,bool set);
public:
    Hud(const Atlas&,const World&);
    void step(const Atlas&,const Stats&,Word wave,bool playing=true);
    void append(std::vector<Actor>&,const Atlas&,const Stats&,View,const Arena* arena=nullptr);
};
}
