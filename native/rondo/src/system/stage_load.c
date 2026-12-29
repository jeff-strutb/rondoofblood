/*
 * stage_load.c: entering a stage (src/rondo/system/stage_load.c): what the requested stage turns into, the scenes and
 * sounds it loads, and the copy of video memory some stages keep.
 */
#include <stdio.h>

#include "audio/audio.h"
#include "data/data.h"
#include "data/system_tables.h"
#include "data/tally_tables.h"
#include "system/dev_state.h"
#include "system/overlay.h"
#include "system/reset.h"
#include "system/dev_start.h"
#include "system/layers.h"
#include "system/scene.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/picture_places.h"
#include "video/video.h"
#include "world/place.h"
#include "world/world.h"
#include "world/world_music.h"

#define SCENE_MENU_A 4
#define SCENE_MENU_B 6
#define ADPCM_MENU 0x24
/* The requests StageEnter turns elsewhere (the original's numbers in the comments). */
#define STAGE_AFTER_LAST_SECRET STAGE_SECRET_FIRST                  /* $80: the request past the last secret stage: on to stage 2's slot (the title's) */
#define STAGE_TITLE STAGE_ID(1, false, false, false)                /* $02: stage 2 is the title's load, not a stage */
#define STAGE_SECRET_SECOND_ROUTE_2 STAGE_ID(2, true, true, false)  /* $85 */
#define STAGE_AFTER_85 STAGE_ID(3, true, false, false)              /* $07 */
#define STAGE_SECOND_ROUTE_5 STAGE_ID(5, true, false, false)        /* $0B */
#define STAGE_5 STAGE_ID(5, false, false, false)                    /* $0A */
#define STAGE_5_RESTART STAGE_ID(5, false, false, true)             /* $4A */
#define STAGE_SECRET_5_SECOND STAGE_ID(5, true, true, false)        /* $8B */
#define STAGE_6 STAGE_ID(6, false, false, false)                    /* $0C */
#define STAGE_6_RESTART STAGE_ID(6, false, false, true)             /* $4C */
#define STAGE_SECRET_6 STAGE_ID(6, false, true, false)              /* $8C */
#define STAGE_7 STAGE_ID(7, false, false, false)                    /* $0E */
#define STAGE_7_RESTART STAGE_ID(7, false, false, true)             /* $4E */
#define ROUTE_SECOND 0x05               /* g.exit_route: the second route from here on */
#define STAGE_KEEPS_VRAM_A STAGE_BOSS
#define STAGE_KEEPS_VRAM_B STAGE_KEEPS_MUSIC
#define KEPT_WORDS 0x200u               /* 512 words (32 tiles), from tile KEPT_FIRST_TILE (video/picture_places.h) */

static uint16_t kept[KEPT_WORDS];
STATE_KEEP(kept);

/* Whether the boss rush's scene ($5E) is the last load over the stage's banks: StageLoad's third scene clears it. */
static bool boss_banks;
STATE_KEEP(boss_banks);

#define BOSS_BANKS_STAGE STAGE_ID(6, false, true, false)        /* the secret stage 12, whose third scene's sectors scene $5E reads */

bool stage_boss_banks(void)
{
    return boss_banks;
}

StageId stage_banks(void)
{
    return boss_banks ? BOSS_BANKS_STAGE : g.stage;
}

void stage_boss_scene_loaded(void)
{
    boss_banks = true;
    objects_stage_bind(stage_banks());
}

const uint16_t *stage_kept_vram(void)
{
    return kept;
}

/*
 * @routine 0048:60A SaveVramToRam
 * WHAT IT DOES: Keeps the 512 pattern words of video memory from $7E00, for the stage's VRAM list to put back (its kept pieces,
 * vram_pieces_run).
 */
static void save_vram(void)
{
    for (unsigned i = 0; i < KEPT_WORDS; i++)
        kept[i] = tile_word(KEPT_FIRST_TILE, i);
}

/* A stage's request turned into the stage to run where its end leads elsewhere (the record's stage_redirect); true when
   the stage is the title's, which loads the menu's scenes and has no stage to load. */
static bool redirect(StageId stage)
{
    StageId next = stage;

    if (stage_equal(stage, STAGE_AFTER_LAST_SECRET)) {
        g.stage_start = 1;
        next = STAGE_TITLE;
    } else if (stage_equal(stage, STAGE_TITLE)) {
        g.stage = STAGE_FIRST;
        return true;
    } else if (stage_equal(stage, STAGE_SECRET_SECOND_ROUTE_2)) {
        if (g.section_entry == 0x0A) {
            g.stage_start = 1;
            next = STAGE_AFTER_85;
        }
    } else if (stage_equal(stage, STAGE_SECOND_ROUTE_5)) {
        if (((g.stages_visited[4] | g.stages_visited[9]) & 0x01) == 0) {
            g.stage_requested = STAGE_5_RESTART;
            next = STAGE_5;
        }
    } else if (stage_equal(stage, STAGE_SECRET_5_SECOND)) {
        g.stage_start = 1;
        g.stage_requested = STAGE_6_RESTART;
        next = STAGE_6;
    } else if (stage_equal(stage, STAGE_SECRET_6)) {
        g.stage_start = 1;
        g.stage_requested = STAGE_7_RESTART;
        next = STAGE_7;
    } else {
        return false;
    }
    g.stage = next;
    return false;
}

uint8_t stage_start_flags(StageId stage)
{
    return stage.secret ? 9 : stage_equal(stage, STAGE_FIRST) ? 1 : 0;
}

/* The stage's scenes are in: what is kept of them, and its code and tables. */
static void scenes_loaded(void)
{
    boss_banks = false;
    if (g.stage.secret || stage_equal(g.stage, STAGE_KEEPS_VRAM_A) || stage_equal(g.stage, STAGE_KEEPS_VRAM_B))
        save_vram();
}

/* Its sounds: the voices, and the track it plays. */
static void sounds_load(void)
{
    unsigned track;

    adpcm_load(stage_adpcm(g.stage, g.character));
    if (stage_cd_track(g.stage, &track))
        music_track_select(track);
}

static void code_bind(void)
{
    overlay_set(stage_overlay());               /* from here the frame is the stage's */
    objects_stage_bind(g.stage);                /* the object core binds its tables to the stage's banks */
}

void stage_art_load(StageId stage)
{
    g.stage = stage;
    (void)scene_load(stage_scene(stage, g.character));          /* a load from the program's own tables: nothing waits (scene.c) */
    (void)scene_load(stage_second_scene(stage));
    scenes_loaded();
    code_bind();
}

void stage_entered_on_foot(StageId from)
{
    stage_mark_passed(from);
    tally_scene_loaded(scene_number());
    sounds_load();
    world_music_goes_over(g.stage);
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
    STATE_KEEP_LOCAL(at);
    WaitRun run;

    if (at == 0) {
        g.stage_flags = stage_start_flags(g.stage);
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
        world_scenes_loading();
        run = scene_load(stage_scene(g.stage, g.character));
        if (run == WAIT_ON)
            return run;
        at = 3;
    }
    if (at == 3) {
        run = scene_load(stage_second_scene(g.stage));
        if (run == WAIT_ON)
            return run;
        scenes_loaded();
        world_scenes_loaded();
        sounds_load();
        code_bind();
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
    STATE_KEEP_LOCAL(at);
    WaitRun run;

    if (at == 0) {
        g.mode_step = 0;
        g.death_done = 0;
        g.exit_step = 0;
        g.section_index = 0;
        g.pieces_broken = 0;
        g.extra_life_taken = 0;
        g.boss_beaten = 0;
        g.health_shown = 0;
        g.hearts_shown = 5;
        exit_route_arrived_clear(&g.exit_route);
        at = 1;
    }
    if (at == 1) {
        run = game_reset();
        if (run == WAIT_ON)
            return run;
        sound_stop_all();
        g.stage_requested = g.stage;
        if (g.stage_requested.restart) {
            g.stage.restart = false;
            g.stage_start = 0;
        } else {
            if (!g.stage.secret) {
                /* a main stage leads to its secret version, on the second route when the way out was the second */
                g.stage.secret = true;
                g.stage.route_second = exit_route_at_least(g.exit_route, ROUTE_SECOND);
                g.stage_start = 3;
            } else {
                /* a secret stage leads to the next level, on the route it was on */
                g.stage = STAGE_ID(g.stage.level + 1u, g.stage.route_second, false, false);
                g.stage_start = 1;
            }
            g.exit_route = EXIT_ROUTE_NONE;
        }
        if (!g.stage_requested.restart && redirect(g.stage)) {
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

/* What of this is a room's own (world/place.h). */
void stage_load_place_parts(void)
{
    place_part(&kept, sizeof kept);
    place_part(&boss_banks, sizeof boss_banks);
}
