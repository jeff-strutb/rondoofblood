/*
 * cutscene_overlays.c: which overlay the cutscene scenes have (menu/cutscene.h): the scene's one call, and the two calls the
 * frame makes before it (the palette effects' step and the list channels' run, which stay the title overlay's).
 */
#include "menu/cutscene.h"
#include "menu/menu.h"

#define CUTSCENE_0C 0x0C
#define CUTSCENE_0D 0x0D

static const Overlay overlay_0c = {
    { scene_0c_step, 0, 0, 0, 0 },
    { effects_frame, list_channels_frame, 0 }
};

const Overlay *cutscene_overlay(uint8_t scene)
{
    switch (scene) {
    case CUTSCENE_0C:
    case CUTSCENE_0D:
        return &overlay_0c;
    default:
        return 0;
    }
}
