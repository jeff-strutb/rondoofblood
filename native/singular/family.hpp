#pragma once
#include "world.hpp"
extern "C" {
#include "data/object_data.h"
}

namespace singular {
inline const ObjectData& object_tables(Family family) {
    switch (family) {
    case Family::courtyard: return object_data_stage2s;
    case Family::shaft: case Family::bridge: return object_data_stage3s;
    default: return object_data_stage2;
    }
}
}
