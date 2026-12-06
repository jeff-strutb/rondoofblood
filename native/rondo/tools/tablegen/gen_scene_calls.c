/*
 * gen_scene_calls.c: the VRAM lists each scene's load runs (src/data/scene_call_data.h). LoadSceneScript (system/scene.c
 * scene_load) runs a scene's steps in order: its reads into the banks the last mapping step put at the windows, its tile copy, and
 * its calls, each of which runs the VRAM list at a pointer of the kernel's SceneCallTable (op $80 the offsets 0 then 4, op $83
 * offset 2, op $82 the offset its scene picks: scene_load's call_offset_by_scene) with the banks as they stand then.
 *
 * Context: each scene alone, its steps run over banks of the fill, as far as each call; except a stage's third scene (its scene
 * base plus 2), which StageLoad (system/stage_load.c) loads only after the character's scene and the stage's scene for the
 * character, and whose first call reads what those left: it runs after them (tg_load_stage's order), for each character, as what
 * it uploads differs by character (the scene's calls are written for both). The core's four runs then
 * show that no list reads a byte its context did not write: a list that read what an earlier load left would differ between the
 * fills and stop the build.
 */
#include <string.h>

#include "data/data.h"
#include "tablegen.h"

#define STEPS_MAX 64
#define CALL_FIRST 0u
#define CALL_ONE 2u
#define CALL_SECOND 4u
#define CALL_OTHER 0x10u
#define CALLS_MAX 16u

void loaded_fill(uint8_t value);        /* read/data/loaded.c */

static uint8_t fill;

static void load(unsigned character, uint8_t f)
{
    (void)character;
    fill = f;
}

/* The stage index and secret flag whose third scene `scene` is; false when it is none's. */
static bool third_scene_of(unsigned scene, unsigned *index, bool *secret)
{
    for (unsigned s = 0; s < 2; s++)
        for (unsigned i = 0; i < (s ? SECRET_STAGES : STAGES); i++)
            if ((unsigned)stage_scene_base(i, s != 0) + 2u == scene) {
                *index = i;
                *secret = s != 0;
                return true;
            }
    return false;
}

/* system/scene.c call_offset_by_scene */
static unsigned call_offset_by_scene(unsigned scene)
{
    static const struct { uint8_t scene; uint8_t offset; } cases[] = {
        { 0x02, 0x0C }, { 0x58, 0x0C }, { 0x5A, 0x0C }, { 0x5C, 0x0C },
        { 0x0E, 0x06 }, { 0x0C, 0x0A }, { 0x0A, 0x08 }, { 0x08, 0x0E }
    };

    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++)
        if (scene == cases[i].scene)
            return cases[i].offset;
    return CALL_OTHER;
}

/* One call's list, numbered `n` in the scene's load for character `ch`, printed. */
static void call(unsigned scene, unsigned ch, unsigned *n, unsigned offset)
{
    char name[40];

    if (*n == CALLS_MAX)
        tg_fail("scene %u makes more than %u calls", scene, CALLS_MAX);
    snprintf(name, sizeof name, "scene_%02X_c%u_call_%u", scene, ch, *n);
    tg_vram_list(name, scene_call_list(offset).entries);
    (*n)++;
}

/* Scene `scene`'s load for character `ch`, its calls' lists printed; returns how many calls it makes. */
static unsigned scene_load(unsigned scene, unsigned ch, bool third, unsigned index, bool secret)
{
    SceneStep steps[STEPS_MAX];
    unsigned count = scene_steps(scene, steps, STEPS_MAX), n = 0;
    bool mapped = false;

    if (count > STEPS_MAX)
        tg_fail("scene %u has %u steps, more than %u", scene, count, STEPS_MAX);
    loaded_fill(fill);
    if (third) {
        tg_load_scene(ch);
        tg_load_scene((unsigned)(stage_scene_base(index, secret) + ch));
        mapped = true;
    }
    for (unsigned i = 0; i < count; i++)
        switch (steps[i].kind) {
        case SCENE_STEP_MAP_BANKS:
            scene_map_banks(scene, i);
            mapped = true;
            break;
        case SCENE_STEP_READ:
            if (!mapped)
                tg_fail("scene %u reads before it maps its banks", scene);
            scene_read_step(scene, &steps[i]);
            break;
        case SCENE_STEP_COPY_TILES:
            scene_copy_tiles();
            break;
        case SCENE_STEP_CALL_TWO:
            call(scene, ch, &n, CALL_FIRST);
            call(scene, ch, &n, CALL_SECOND);
            break;
        case SCENE_STEP_CALL_BY_SCENE:
            call(scene, ch, &n, call_offset_by_scene(scene));
            break;
        case SCENE_STEP_CALL_ONE:
            call(scene, ch, &n, CALL_ONE);
            break;
        default:
            break;
        }
    if (n) {
        tg_print("static const VramPieceList scene_%02X_c%u_calls[] = {\n", scene, ch);
        for (unsigned c = 0; c < n; c++)
            tg_print("    { &scene_%02X_c%u_call_%u_busy, &scene_%02X_c%u_call_%u_idle },\n", scene, ch, c, scene, ch, c);
        tg_print("};\n\n");
    }
    return n;
}

static void emit(void)
{
    unsigned counts[SCENES];
    bool by_character[SCENES];

    tg_vram_reset();
    for (unsigned scene = 0; scene < SCENES; scene++) {
        unsigned index = 0;
        bool secret = false;

        by_character[scene] = third_scene_of(scene, &index, &secret);
        counts[scene] = scene_load(scene, 0, by_character[scene], index, secret);
        if (by_character[scene] && scene_load(scene, 1, true, index, secret) != counts[scene])
            tg_fail("scene %u makes different calls by character", scene);
    }
    tg_print("const SceneCalls scene_calls[SCENE_CALL_SCENES] = {\n");
    for (unsigned scene = 0; scene < SCENES; scene++)
        if (counts[scene])
            tg_print("    [0x%02X] = { { scene_%02X_c0_calls, scene_%02X_c%u_calls }, %u },\n", scene, scene, scene,
                     by_character[scene] ? 1u : 0u, counts[scene]);
    tg_print("};\n");
}

TG_UNIT(tg_scene_calls, "scene_call_data", "data/scene_call_data.h", load, emit, false);
