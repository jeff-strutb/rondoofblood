#pragma once
#include "world.hpp"
#include <unordered_set>

namespace singular {
// Position of the original gameplay view in world pixels, independent
// of render scale, window size and any overview camera movement.
struct PlayPosition {
    std::int32_t left, top;
};

class Activation {
public:
    // Keep the loaded map alive and its event array stable for this session.
    explicit Activation(const World& world);
    std::vector<Word> advance(PlayPosition position);
    // A retired entity is eligible on a later approach unless consumed.
    void retire(Word id);
private:
    std::vector<const Event*> ordered,vertical;
    std::unordered_set<Word> issued;
    bool started = false;
    PlayPosition previous{};
};
}
