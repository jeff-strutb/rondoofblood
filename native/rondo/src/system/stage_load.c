/*
 * stage_load.c: entering a stage (src/rondo/system/stage_load.c): what the requested stage turns into, the scenes and
 * sounds it loads, and the copy of video memory some stages keep.
 */
#include <stdio.h>

#include "audio/audio.h"
#include "data/data.h"
#include "data/system_tables.h"
#include "system/overlay.h"
#include "system/reset.h"
#include "system/dev_start.h"
#include "system/layers.h"
#include "system/scene.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define SCENE_MENU_A 4
#define SCENE_MENU_B 6
#define ADPCM_MENU 0x24
#define STAGE_AFTER_LAST_SECRET 0x80    /* the request past the last secret stage: on to stage 2's slot (the title's) */
#define STAGE_TITLE 0x02                /* stage 2 is the title's load, not a stage */
#define ROUTE_SECOND 0x05               /* g.exit_route: the second route from here on */
#define STAGE_KEEPS_VRAM_A 0x10
#define STAGE_KEEPS_VRAM_B 0x0C
#define KEPT_WORDS 0x200u               /* $400 bytes */
#define KEPT_FIRST_TILE (63u * 512u / 16u)  /* the tile words kept: the last 512 of the sprite cells' range, from this tile */

static uint16_t kept[KEPT_WORDS];

const uint16_t *stage_kept_vram(void)
{
    return kept;
}

#define KEPT_BANK 0                     /* the base RAM bank (zRamBaseBank), mapped at $8000 */
#define KEPT_OFFSET 0x1C00u             /* $9C00 in it: the stage's VRAM list reads it back at $BC00 of bank 0 into $7E00 */

/*
 * @routine 0048:60A SaveVramToRam
 * WHAT IT DOES: Keeps the $400 bytes of video memory from $7E00 (512 pattern words) in the base RAM bank at $9C00, low byte first,
 * for the stage's VRAM list to put back ("bank 0, to $7E00, from $BC00, 32 blocks").
 */
static void save_vram(void)
{
    uint8_t bytes[KEPT_WORDS * 2u];

    for (unsigned i = 0; i < KEPT_WORDS; i++) {
        kept[i] = tile_word(KEPT_FIRST_TILE, i);
        bytes[2u * i] = (uint8_t)kept[i];
        bytes[2u * i + 1u] = (uint8_t)(kept[i] >> 8);
    }
    loaded_bank_put(KEPT_BANK, KEPT_OFFSET, bytes, sizeof bytes);
}

/* A stage's request turned into the stage to run where its end leads elsewhere (the record's stage_redirect); true when
   the stage is the title's, which loads the menu's scenes and has no stage to load. */
static bool redirect(uint8_t stage)
{
    uint8_t next = stage;

    switch (stage) {
    case STAGE_AFTER_LAST_SECRET:
        g.stage_start = 1;
        next = STAGE_TITLE;
        break;
    case STAGE_TITLE:
        g.stage = 0;
        return true;
    case 0x85:
        if (g.section_entry == 0x0A) {
            g.stage_start = 1;
            next = 0x07;
        }
        break;
    case 0x0B:
        if (((g.stages_visited[4] | g.stages_visited[9]) & 0x01) == 0) {
            g.stage_requested = 0x4A;
            next = 0x0A;
        }
        break;
    case 0x8B:
        g.stage_start = 1;
        g.stage_requested = 0x4C;
        next = 0x0C;
        break;
    case 0x8C:
        g.stage_start = 1;
        g.stage_requested = 0x4E;
        next = 0x0E;
        break;
    default:
        return false;
    }
    g.stage = next;
    return false;
}

/*
 * @routine 0048:57C StageLoad
 * WHAT IT DOES: Loads the stage in g.stage: the character's scene if another is loaded, the stage's two scenes, its ADPCM
 * and its CD track, so the stage can start with its music at once.
 * HOW: The scene numbers, the ADPCM and the track come from data/'s stage tables by the stage (its index without the secret
 * bit) and whether it is secret; the first scene is the table's number plus the character, the second the number plus 2.
 */
WaitRun stage_load(void)
{
    static uint8_t at;
    unsigned index = g.stage & STAGE_INDEX_MASK;
    bool secret = (g.stage & STAGE_SECRET_BIT) != 0;
    uint8_t base = stage_scene_base(index, secret);
    WaitRun run;

    if (at == 0) {
        g.stage_flags = secret ? 9 : 0;
        if (!secret && g.stage == 0)
            g.stage_flags++;
        if (g.character != g.character_loaded) {
            g.character_loaded = g.character;
            at = 1;
        } else {
            at = 2;
        }
    }
    if (at == 1) {
        run = scene_load(g.character);
        if (run == WAIT_ON)
            return run;
        at = 2;
    }
    if (at == 2) {
        run = scene_load((uint8_t)(base + g.character));
        if (run == WAIT_ON)
            return run;
        at = 3;
    }
    if (at == 3) {
        run = scene_load((uint8_t)(base + 2));
        if (run == WAIT_ON)
            return run;
        if (secret || g.stage == STAGE_KEEPS_VRAM_A || g.stage == STAGE_KEEPS_VRAM_B)
            save_vram();
        adpcm_load((uint8_t)(stage_adpcm_base(index, secret) + g.character));
        music_track_select(stage_cd_track(index, secret));
        overlay_set(stage_overlay());               /* from here the frame is the stage's */
        objects_stage_bind(index, secret);              /* the object core binds its tables to the stage's banks */
        layers_select(g.stage);                         /* the camera's tables are those of this stage's overlay */
        stage_effect_select(g.stage);                   /* and the effect and list channel steps read this stage's copy of their code */
        at = 0;
    }
    return WAIT_DONE;
}

/*
 * @routine 0048:4A6 StageEnter
 * WHAT IT DOES: Starts the stage asked for in g.stage. Clears the stage's counters and turns the request into the stage to
 * run: a request with bit 6 is a restart; otherwise a main stage leads to its secret version, and a secret to the next
 * stage on. Some stages go elsewhere when they end, and stage 2 goes back to the title's load. Then StageLoad.
 * WAITS: the two blanks of the game reset, then the loads.
 */
WaitRun stage_enter(void)
{
    static uint8_t at;
    WaitRun run;

    if (at == 0) {
        g.mode_step = 0;
        g.death_done = 0;
        g.exit_step = 0;
        g.section_index = 0;
        g.pieces_broken = 0;
        g.extra_life_taken = 0;
        g.spare_2091 = 0;
        g.boss_beaten = 0;
        g.health_shown = 0;
        g.hearts_shown = 5;
        g.exit_route &= 0x7F;
        at = 1;
    }
    if (at == 1) {
        run = game_reset();
        if (run == WAIT_ON)
            return run;
        sound_stop_all();
        g.stage_requested = g.stage;
        if (g.stage_requested & STAGE_RESTART_BIT) {
            g.stage &= (uint8_t)~STAGE_RESTART_BIT;
            g.stage_start = 0;
        } else {
            if (!(g.stage & STAGE_SECRET_BIT)) {
                uint8_t stage = (uint8_t)((g.stage | STAGE_SECRET_BIT) & ~STAGE_ROUTE_BIT);

                if (g.exit_route >= ROUTE_SECOND)
                    stage |= STAGE_ROUTE_BIT;
                g.stage = stage;
                g.stage_start = 3;
            } else {
                g.stage = (uint8_t)((g.stage & STAGE_INDEX_MASK) + 2);
                g.stage_start = 1;
            }
            g.exit_route = 0;
        }
        if (!(g.stage_requested & STAGE_RESTART_BIT) && redirect(g.stage)) {
            at = 2;                                 /* the title's: the menu's scenes, no stage */
        } else {
            g.section_entry = 0;
            dev_start_section();                    /* RONDO_START_SECTION: a development start at a later section */
            at = 4;
        }
    }
    if (at == 2) {
        run = scene_load(SCENE_MENU_A);
        if (run == WAIT_ON)
            return run;
        at = 3;
    }
    if (at == 3) {
        run = scene_load(SCENE_MENU_B);
        if (run == WAIT_ON)
            return run;
        adpcm_load(ADPCM_MENU);
        at = 0;
        return WAIT_DONE;
    }
    run = stage_load();
    if (run == WAIT_ON)
        return run;
    at = 0;
    return WAIT_DONE;
}
