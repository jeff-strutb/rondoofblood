/*
 * cutscene_overlays.c: which overlay the cutscene scenes have (menu/cutscene.h): the scene's one call, and the two calls the
 * frame makes before it (the palette effects' step and the list channels' run). Those two run the copy of the title's effect
 * and list code that the pair's second scene loaded over the title's, with that copy's tables (data/scene_bank_tables.c).
 */
#include "data/scene_bank_tables.h"
#include "menu/cutscene.h"
#include "menu/menu.h"
#include "menu/overlay_tables.h"
#include "menu/scene_after.h"
#include "system/dev_state.h"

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

/* The tables the copy in the effects bank reads: kinds 1 to 3 of the effects and the video-memory lists, which the tables
   generator (tools/tablegen/gen_scene_bank.c) finds the cutscenes' scripts reach. The other readers are absent; an effect or a
   channel that needs one stops the run with a message (effects.c, list_channels.c). */
static const OverlayTables scene_bank_tables = {
    .effect_list = scene_bank_effect_list,
    .effect_fade_list = scene_bank_effect_fade_list,
    .effect_shade_list = scene_bank_effect_shade_list,
    .vram_list = scene_bank_vram_list
};

/*
 * @routine 267F:003 SceneEffectsVecStep
 * @routine 2707:362 EffectFade2707
 * WHAT IT DOES: The palette effects' step with the tables of the copy in the effects bank (the code is the title's, effects.c;
 * each pair's copy is its bytes with its own tables).
 */
static WaitRun scene_effects_frame(void)
{
    return effects_run(&scene_bank_tables);
}

/*
 * The list channels' copy in each pair's program (VecRunListChannels00C5's bytes, with the copy's tables).
 * WHAT IT DOES: The list channels' run with the tables of the copy in the effects bank (list_channels.c's code).
 */
static WaitRun scene_list_channels_frame(void)
{
    return list_channels_run(&scene_bank_tables);
}

static const Overlay overlay_02 = {
    { scene_02_step, 0, 0, 0, 0 },
    { scene_effects_frame, scene_list_channels_frame, 0 }
};
STATE_TARGET(overlay_02);

static const Overlay overlay_0a = {
    { scene_0a_step, 0, 0, 0, 0 },
    { scene_effects_frame, scene_list_channels_frame, 0 }
};
STATE_TARGET(overlay_0a);

static const Overlay overlay_0e = {
    { scene_0e_step, 0, 0, 0, 0 },
    { scene_effects_frame, scene_list_channels_frame, 0 }
};
STATE_TARGET(overlay_0e);

static const Overlay overlay_5c = {
    { scene_5c_step, 0, 0, 0, 0 },
    { scene_effects_frame, scene_list_channels_frame, 0 }
};
STATE_TARGET(overlay_5c);

static const Overlay overlay_58 = {
    { scene_58_step, 0, 0, 0, 0 },
    { scene_effects_frame, scene_list_channels_frame, 0 }
};
STATE_TARGET(overlay_58);

static const Overlay overlay_5a = {
    { scene_5a_step, 0, 0, 0, 0 },
    { scene_effects_frame, scene_list_channels_frame, 0 }
};
STATE_TARGET(overlay_5a);

static const Overlay overlay_0c = {
    { scene_0c_step, 0, 0, 0, 0 },
    { scene_effects_frame, scene_list_channels_frame, 0 }
};
STATE_TARGET(overlay_0c);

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
        return 0;           /* a scene with no front-end overlay: scene_load keeps the overlay set for it (system/scene.c) */
    }
}
