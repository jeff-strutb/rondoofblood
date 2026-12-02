/*
 * cutscene_overlays.c: which overlay the cutscene scenes have (menu/cutscene.h): the scene's one call, and the two calls the
 * frame makes before it (the palette effects' step and the list channels' run, which stay the title overlay's).
 */
#include "menu/cutscene.h"
#include "menu/menu.h"
#include "menu/scene_after.h"

#define CUTSCENE_02 0x02
#define CUTSCENE_03 0x03
#define CUTSCENE_0A 0x0A
#define CUTSCENE_0B 0x0B
#define CUTSCENE_0C 0x0C
#define CUTSCENE_5C 0x5C
#define CUTSCENE_5D 0x5D
#define CUTSCENE_0E 0x0E
#define CUTSCENE_0F 0x0F
#define CUTSCENE_0D 0x0D

static const Overlay overlay_02 = {
    { scene_02_step, 0, 0, 0, 0 },
    { effects_frame, list_channels_frame, 0 }
};

static const Overlay overlay_0a = {
    { scene_0a_step, 0, 0, 0, 0 },
    { effects_frame, list_channels_frame, 0 }
};

static const Overlay overlay_0e = {
    { scene_0e_step, 0, 0, 0, 0 },
    { effects_frame, list_channels_frame, 0 }
};

static const Overlay overlay_5c = {
    { scene_5c_step, 0, 0, 0, 0 },
    { effects_frame, list_channels_frame, 0 }
};

static const Overlay overlay_58 = {
    { scene_58_step, 0, 0, 0, 0 },
    { effects_frame, list_channels_frame, 0 }
};

static const Overlay overlay_5a = {
    { scene_5a_step, 0, 0, 0, 0 },
    { effects_frame, list_channels_frame, 0 }
};

static const Overlay overlay_0c = {
    { scene_0c_step, 0, 0, 0, 0 },
    { effects_frame, list_channels_frame, 0 }
};

const Overlay *cutscene_overlay(uint8_t scene)
{
    switch (scene) {
    case CUTSCENE_02:
    case CUTSCENE_03:
        return &overlay_02;
    case CUTSCENE_0A:
    case CUTSCENE_0B:
        return &overlay_0a;
    case CUTSCENE_0C:
    case CUTSCENE_0D:
        return &overlay_0c;
    case CUTSCENE_0E:
    case CUTSCENE_0F:
        return &overlay_0e;
    case CUTSCENE_5C:
    case CUTSCENE_5D:
        return &overlay_5c;
    case 0x58:
    case 0x59:
        return &overlay_58;
    case 0x5A:
    case 0x5B:
        return &overlay_5a;
    default:
        return 0;
    }
}
