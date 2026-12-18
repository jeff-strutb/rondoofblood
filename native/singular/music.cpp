#include "music.hpp"
#include <stdexcept>

extern "C" {
bool score_open(bool,const char*);
void score_close();
void score_command(unsigned);
void score_bank(unsigned);
void score_town();
void score_battle();
void score_fade();
void score_restore();
void score_frame(unsigned long long);
}

namespace singular {
Music::Music(bool smoke,const char* output):headless(smoke) {
    if (!score_open(smoke,output)) {
        score_close();
        throw std::runtime_error("Cannot open packaged CD audio");
    }
    restart();
}
Music::~Music() { score_close(); }
void Music::restart() {
    slowed=false;
    fade_count=0;
    current=Score::town;
    score_town();
}
void Music::step(const Play& play) {
    // StageFadeTimer runs before player objects. A stopwatch updates the
    // counter for the following frame, including during the reward.
    if (fade_count==1) {
        if (current==Score::town || current==Score::battle) score_fade();
    } else if (fade_count==2) {
        if (current==Score::approach) score_command(0x5a);
        else if (current==Score::clear) score_command(0x5c);
        else if (current!=Score::intro) score_restore();
    }
    fade_count=0;
    auto next=play.score();
    if (current!=next) {
        const bool second=play.alternate_route();
        switch (next) {
        case Score::town: restart(); break;
        case Score::approach:
            score_bank(second ? 2 : 1);
            score_fade();
            score_command(0xff);
            score_command(0x5a);
            break;
        case Score::intro: score_command(0xfe); break;
        case Score::battle: score_battle(); break;
        case Score::clear:
            score_fade();
            if (!play.slowed()) {
                score_command(0xff);
                score_command(0x5c);
            }
            break;
        }
        current=next;
    }
    for (auto command:play.sound_commands()) {
        if (command==0x60) {
            if (current!=Score::intro && current!=Score::clear) score_fade();
            score_command(0xff);
        }
        score_command(command);
    }
    if (play.slowed()!=slowed) {
        slowed=play.slowed();
        fade_count=slowed ? 1 : 2;
    }
    if (headless) score_frame(++frames);
}
}
