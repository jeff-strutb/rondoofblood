#pragma once
#include "play.hpp"

namespace singular {
class Music {
    Score current=Score::town;
    bool headless,slowed=false;
    int fade_count=0;
    unsigned long long frames=0;
public:
    explicit Music(bool smoke,const char* output=nullptr);
    Music(const Music&)=delete;
    ~Music();
    void restart();
    void step(const Play&);
};
}
