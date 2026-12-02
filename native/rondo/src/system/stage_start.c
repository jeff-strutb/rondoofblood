/*
 * stage_start.c: a stage's start (src/rondo/system/stage_flow.c StageStart, stage_start.c, stage_lists.c, stage_vram_runs.c,
 * stage_init.c, stage_entry.c, stage_spawn.c): the game state wiped, the stage's lists and VRAM runs expanded, the section's
 * entry loaded into the scroll state, the objects set up, the player placed, the music started.
 *
 * Written for the first stage's overlay (the record's 024E copy): the tables it reads lie in its overlay at the addresses
 * below. The other stage overlays carry the same code with other table addresses and are added as their layouts.
 */
#include <string.h>

#include "audio/audio.h"
#include "data/data.h"
#include "system/channels.h"
#include "system/reset.h"
#include "system/scene.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

/* The first stage's layout: the addresses of the tables in its overlay. */
#define LISTS_BY_SECTION 0x9B86u        /* the list channel's list, a byte a section */
#define SCRIPTS_BY_SECTION 0x9B8Eu      /* the section's script, two a section (a character each) */
#define SECTION_ORDER 0x9B90u           /* the section record by the step through the stage */
#define LIST_RECORDS 0x9B98u            /* the stage lists' records, a word a section */
#define VRAM_RUN_LISTS 0x9BA0u          /* the VRAM runs' lists, a word a section */
#define ENTRY_RECORDS 0x9BC2u           /* the section entry records, a word a section */
#define EFFECT_SECOND_SETUP 0x88CEu     /* a byte by raster effect: non-zero, the effect has a second set-up */
#define CHARACTER_OFFSETS 0x8A32u       /* the second character's start moved by the first object's kind */

#define STAGE_BANK 3                    /* the stage overlay's bank above the RAM base */
#define WINDOW_BASE (32u * 1024u)
#define WINDOW_BYTES (8u * 1024u)
#define BUFFER_ADDRESS (31u * 1024u + 0x100u)   /* where the stage's list records say their destinations begin */
#define SCRIPT_SLOT 6
#define LIST_CHANNEL_KIND 2
#define LIST_END 0xFF
#define SET_DESTINATION 0
#define HEADER_BYTES 8
#define SKIP_BIT 0x02                   /* g.stage_flags_8e */
#define FIELD_RIGHT 0x80
#define KIND_FIRST 5
#define KIND_SPAN 4
#define RUN_END 0xFF

static uint8_t buffer[STAGE_BUFFER_BYTES];

uint8_t *stage_buffer(void)
{
    return buffer;
}

const uint8_t *stage_at(uint16_t address)
{
    if (address < WINDOW_BASE || address - WINDOW_BASE >= WINDOW_BYTES)
        return 0;
    return data_bank(STAGE_BANK) + (address - WINDOW_BASE);
}

/* The word at table + 2 * index of the stage overlay, as the overlay's address, resolved. */
static const uint8_t *record(uint16_t table, unsigned index)
{
    const uint8_t *w = stage_at((uint16_t)(table + 2 * index));

    return w ? stage_at((uint16_t)(w[0] | w[1] << 8)) : 0;
}

/*
 * @routine 024F:277 ExpandStageLists
 * WHAT IT DOES: Builds the stage's list buffer from the record of the current stage section (g.stage_field_82): the record's
 * first eight bytes, then runs of one value stored at the places the record names.
 * HOW: A zero byte sets the destination from the word that follows; any other byte is a count of times to store the value
 * after it, moving the destination on past them; $FF ends the record.
 */
static void expand_stage_lists(void)
{
    const uint8_t *p = record(LIST_RECORDS, g.stage_field_82);
    unsigned destination = 0;
    unsigned step = HEADER_BYTES;

    memset(buffer, 0, sizeof buffer);
    if (!p)
        return;
    memcpy(buffer, p, HEADER_BYTES);
    for (;;) {
        p += step;
        if (p[0] == SET_DESTINATION) {
            destination = (unsigned)(p[1] | p[2] << 8) - BUFFER_ADDRESS;
            step = 3;
        } else if (p[0] == LIST_END) {
            return;
        } else {
            for (unsigned i = 0; i < p[0]; i++)
                if (destination + i < sizeof buffer)
                    buffer[destination + i] = p[1];
            destination += p[0];
            step = 2;
        }
    }
}

/*
 * @routine 024E:082 ExpandStageVramRuns
 * WHAT IT DOES: Builds the stage's VRAM copy buffer from a compressed list: clears it, then fills the runs the list for the
 * current stage section holds.
 * HOW: A run starts with the buffer index it fills from; its bytes follow, each stored with bit 7 dropped, and bit 7 set on
 * the run's last byte. An $FF where a byte is expected ends the list.
 */
void stage_vram_runs_expand(void)
{
    const uint8_t *p = record(VRAM_RUN_LISTS, g.stage_field_82);
    unsigned y = 0;

    memset(g.stage_vram_buffer, 0, sizeof g.stage_vram_buffer);
    if (!p)
        return;
    for (;;) {
        unsigned x = p[y++];
        bool last;

        do {
            uint8_t value = p[y++];

            if (value == RUN_END)
                return;
            g.stage_vram_buffer[x & 0xFF] = value & 0x7F;
            x++;
            last = (value & 0x80) != 0;
        } while (!last);
    }
}

/*
 * @routine 024E:0B1 StartStageLists
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists built into the list
 * buffer, and the section's script in script slot 6.
 */
void stage_lists_start(void)
{
    const uint8_t *lists = stage_at(LISTS_BY_SECTION);
    const uint8_t *scripts = stage_at(SCRIPTS_BY_SECTION);

    list_channels_clear();
    if (lists)
        list_channel_start(0, LIST_CHANNEL_KIND, lists[g.stage_field_82]);
    expand_stage_lists();
    if (scripts)
        script_slot_start(SCRIPT_SLOT, 1, scripts[(g.stage_field_82 << 1) + g.character]);
}

/* The scroll state zeroed, as InitStage does between its steps: the scroll columns, then the camera's. */
static void clear_scroll_state(void)
{
    memset(g.scroll_x_frac, 0, sizeof g.scroll_x_frac);
    memset(g.scroll_x_lo, 0, sizeof g.scroll_x_lo);
    memset(g.scroll_x_hi, 0, sizeof g.scroll_x_hi);
    memset(g.scroll_y_frac, 0, sizeof g.scroll_y_frac);
    memset(g.scroll_y_lo, 0, sizeof g.scroll_y_lo);
    memset(g.scroll_y_hi, 0, sizeof g.scroll_y_hi);
    memset(g.column_blocks, 0, sizeof g.column_blocks);
    memset(g.step_y_lo, 0, sizeof g.step_y_lo);
    memset(g.step_y_hi, 0, sizeof g.step_y_hi);
    memset(g.step_x_lo, 0, sizeof g.step_x_lo);
    memset(g.step_x_hi, 0, sizeof g.step_x_hi);
    memset(g.y_hi_screen, 0, sizeof g.y_hi_screen);
    memset(g.x_hi_screen, 0, sizeof g.x_hi_screen);
    memset(g.speed_x, 0, sizeof g.speed_x);
    memset(g.speed_y, 0, sizeof g.speed_y);
    g.camera_screen_byte = 0;
    g.camera_mode = 0;
    g.level_y_word = 0;
    g.scroll_y_offset = 0;
    g.water_line = 0;
    g.camera_wave_phase = 0;
    g.scroll_x_min_hi = 0;
    g.scroll_x_max = 0;
    g.scroll_y_min_hi = 0;
    g.scroll_y_max = 0;
    memset(g.band_y_frac_step, 0, sizeof g.band_y_frac_step);
}

/*
 * @routine 024E:152 LoadStageEntry
 * WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
 * the player's start position and the raster effect.
 * HOW: The record is the word of the overlay's table by g.stage_field_83; its bytes go to the scroll state, the camera's limits
 * and the player's slot in the order the record keeps them. `saved_screen` and `saved_x` are the camera's X kept by
 * InitStage before the screen was cleared, which a record with no start X takes.
 */
static void load_stage_entry(uint8_t saved_screen, uint8_t saved_x)
{
    const uint8_t *p = record(ENTRY_RECORDS, g.stage_field_83);
    unsigned y = 0;
    uint8_t a;

    g.raster_stage = 0;
    if (!p)
        return;
    a = p[y++];
    for (unsigned s = 0; s < SCROLL_ENTRIES; s++) {
        g.x_hi_screen[s] = a;
        g.scroll_x_hi[s] = a & 1;
    }
    a = p[y++];
    g.y_hi_screen[0] = a;
    g.scroll_y_hi[0] = a & 1;
    g.scroll_x_lo[0] = p[y++];
    g.scroll_y_lo[0] = p[y++];
    g.camera_mode = p[y++];
    g.column_blocks[0] = p[y++];
    g.scroll_x_min_hi = p[y++];
    g.scroll_x_max = (uint16_t)((g.scroll_x_max & 0x00FF) | p[y++] << 8);
    g.scroll_y_min_hi = p[y++];
    g.scroll_y_max = (uint16_t)((g.scroll_y_max & 0x00FF) | p[y++] << 8);
    if (g.stage_flags_8e & SKIP_BIT) {
        g.stage_flags_8e &= (uint8_t)~SKIP_BIT;
        y += 2;
    } else {
        a = p[y];
        if (a != 0) {
            y++;
            g.objects[0].x_lo = a;
        } else {
            g.x_hi_screen[0] = saved_screen;
            g.scroll_x_hi[0] = saved_screen & 1;
            g.scroll_x_lo[0] = saved_x;
            y++;
        }
        g.objects[0].y_lo = p[y++];
        g.objects[0].y_hi = 0;
        g.objects[0].x_hi = 0;
        if (g.character != 0) {
            unsigned kind = g.objects[0].state;

            if (kind >= KIND_FIRST && kind - KIND_FIRST < KIND_SPAN) {
                const uint8_t *offsets = stage_at(CHARACTER_OFFSETS);

                if (offsets)
                    g.objects[0].x_lo = (uint8_t)(g.objects[0].x_lo + offsets[kind - KIND_FIRST]);
            }
        }
    }
    g.raster_effect = p[y++];
    g.raster_arg = 0;
    a = p[y++];
    if (!(a & FIELD_RIGHT))
        g.objects[0].facing_left = a;
}

/* wanted from the stage's camera (core, stage_camera.c): the overlay's first and second scroll set-up. */
void stage_setup_scroll_first(void);
void stage_setup_scroll_second(void);

/*
 * @routine 024E:0EC InitStage
 * WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry record, and runs the
 * camera's set-up; when the section's effect has a second set-up, clears and loads again and runs that; then clears the
 * scroll state once more and loads the entry.
 * WAITS: the screen clear's blank.
 */
WaitRun stage_init(void)
{
    static uint8_t at;
    static uint8_t screen, x;
    WaitRun run;

    if (at == 0) {
        screen = g.x_hi_screen[0];
        x = g.scroll_x_lo[0];
        at = 1;
    }
    run = screen_clear();
    if (run == WAIT_ON)
        return run;
    at = 0;
    clear_scroll_state();
    g.objects[0].sprite_flip = 0;
    load_stage_entry(screen, x);
    stage_setup_scroll_first();
    {
        const uint8_t *effects = stage_at(EFFECT_SECOND_SETUP);

        if (effects && effects[g.raster_effect] != 0) {
            clear_scroll_state();
            load_stage_entry(screen, x);
            stage_setup_scroll_second();
        }
    }
    clear_scroll_state();
    load_stage_entry(screen, x);
    return WAIT_DONE;
}

/* wanted from n-object (the object system): the pieces of the stage's object set-up and first spawns. */
void object_clear_enemies(void);                       /* @routine 0046:28D ClearEnemySlots */
void object_spawn_stage_row(unsigned row);             /* the stage overlay's SpawnStageObject */
void object_stream_full_walk(void);                    /* @routine 0046:53E StreamFullWalk */
void object_stream_section(unsigned section);          /* the object core: the section's stream record */
/* wanted from n-front (the player): @routine 024D:0CB PlayerStageStart. */
void player_start(void);                            /* @routine 01B9:... RichterStart (the player program's start vector) */
void player_stage_start(void);

#define ANCHOR_X 0x54
#define ANCHOR_Y 0x55
#define FIELD8E_SKIP_SECOND_PAIR 0x01
#define FIELD8E_PAIR 0x20
#define LIST_FOR_PAIR 0x65
#define PAIR_LIST_CHANNEL 2
#define FLAG_MARK 0xC0

/*
 * @routine 024E:353 SpawnStageObjectsRows01
 * WHAT IT DOES: Puts the stage's first two spawn rows in their slots, sets the two stage bytes (0 and $C0), clears bit 5 of
 * g.stage_flags_8e and starts list channel 2 with list $65.
 */
void stage_spawn_rows01(void)
{
    object_spawn_stage_row(0);
    object_spawn_stage_row(1);
    g.objects[86].work_g = 0;                       /* the two stage bytes the first pair sets: 0 and $C0 */
    g.objects[87].work_g = FLAG_MARK;
    g.stage_flags_8e &= (uint8_t)~FIELD8E_PAIR;
    list_channel_start(PAIR_LIST_CHANNEL, LIST_CHANNEL_KIND, LIST_FOR_PAIR);
}

/*
 * @routine 024E:798 SpawnStageObjectsRows34
 * WHAT IT DOES: Unless g.stage_flags_8e's bit 0 is set, spawns rows 3 and 4, backs the two anchor objects' high position bytes
 * off by one, gives them speed 4 and a hold of $20, and sets the time-slowing mode to 2.
 */
void stage_spawn_rows_34(void)
{
    if (g.stage_flags_8e & FIELD8E_SKIP_SECOND_PAIR)
        return;
    object_spawn_stage_row(3);
    object_spawn_stage_row(4);
    g.objects[ANCHOR_X].x_hi--;
    g.objects[ANCHOR_Y].y_hi--;
    g.objects[ANCHOR_X].vx_hi = 4;
    g.objects[ANCHOR_Y].vy_hi = 4;
    g.objects[ANCHOR_X].work_e = 0x20;
    g.objects[ANCHOR_Y].work_e = 0x20;
    g.time_slow_mode = 2;
}

/*
 * @routine 024E:25F SetUpStageObjects
 * WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the section's
 * record, clears the event flags when the record says to, walks the whole stream once.
 */
void stage_objects_set_up(void)
{
    object_clear_enemies();
    object_stream_section(g.stage_field_83);       /* the section's stream pointer, axis and event flags (the object core reads the stage's records) */
    object_stream_full_walk();
}

/* The stage start's sounds and its end (src/rondo/system/stage_flow.c StageStartSound, StageStartMusic*, StageStartDone). */
static void start_sound(uint8_t command)
{
    g.fade_sound = command;                         /* kept, and sent */
    sound_play(command);
}

static void music_by_stage(void)                    /* a stage of $80 or more: $80 itself nothing, else the music stopped and $5A */
{
    if (g.stage == 0x80)
        return;
    sound_stop_all();
    start_sound(0x5A);
}

static void music_keep(void)                        /* the same, the fade's end sending the sound (bit 3) */
{
    g.stage_flags_8e |= 0x08;
    music_by_stage();
}

static void music_boss(void)                        /* the music stopped and $5B kept and sent, with bit 3 */
{
    g.stage_flags_8e |= 0x08;
    sound_stop_all();
    start_sound(0x5B);
}

static void start_done(void)                        /* sub-mode 5, the forced pad's frames counted down, the start pose set */
{
    g.game_sub_mode = 5;
    g.objects[0].work_e--;
    g.start_pose = 1;
}

/*
 * The middle of @routine 024D:513 StageClearedNextRoom (not a routine of its own in the record).
 * WHAT IT DOES: The next room's set-up: the scroll state cleared, the section's entry loaded (the skip bit of g.stage_flags_8e kept
 * through it), then the camera's set-ups: the second one again for the raster effects $0E and $0F, else the first for the narrow
 * camera modes $0D and $11 (with the entry loaded again); bit 1 of g.stage_flags_8e is cleared at the end.
 */
void stage_entry_reload(void)
{
    uint8_t screen = g.x_hi_screen[0];
    uint8_t x = g.scroll_x_lo[0];
    uint8_t flags = g.stage_flags_8e;

    clear_scroll_state();
    load_stage_entry(screen, x);
    g.stage_flags_8e = flags;
    if (g.raster_effect == 0x0E || g.raster_effect == 0x0F) {
        clear_scroll_state();
        load_stage_entry(screen, x);
        stage_setup_scroll_second();
        clear_scroll_state();
        load_stage_entry(screen, x);
    } else if (g.camera_mode == 0x0D || g.camera_mode == 0x11) {
        stage_setup_scroll_first();
        load_stage_entry(screen, x);
    }
    g.stage_flags_8e &= (uint8_t)~SKIP_BIT;
}

/*
 * @routine 024D:02D StageStart
 * WHAT IT DOES: A stage's start: the game state wiped, its lists, VRAM runs, set-up, objects and player, then the music by
 * stage: with g.stage_flags_8e's bit 0 clear StageStartPlain; else the secret stages the by-stage music, stage $0C the same
 * kept, stage $10 the boss music, others the card's play-again (the first stage's).
 * WAITS: where the game reset, the screen clear and the player's calls wait.
 */
WaitRun stage_sub_start(void)
{
    static uint8_t at;
    WaitRun run;

    if (at == 0) {
        run = game_reset();
        if (run == WAIT_ON)
            return run;
        stage_lists_start();
        stage_vram_runs_expand();
        at = 1;
    }
    if (at == 1) {
        run = stage_init();
        if (run == WAIT_ON)
            return run;
        at = 2;
    }
    if (at == 2) {
        stage_player_start_character();                             /* the player program's start (RichterStart), the vector at its third entry */
        stage_spawn_rows01();
        stage_spawn_rows_34();
        stage_objects_set_up();
        g.paused = 0;
        g.fade_active = 0;
        g.game_sub_mode++;
        {
            const uint8_t *order = stage_at(SECTION_ORDER);

            if (order)
                g.stage_field_86 = order[g.stage_field_82];
        }
        player_stage_start();
        at = 0;
    }
    if (!(g.stage_flags_8e & 0x01)) {                /* StageStartPlain */
        if (g.stage == 0x10) {
            music_boss();
        } else if (g.stage == 0x0C) {
            music_keep();
        }
        start_done();
        return WAIT_DONE;
    }
    if (g.stage & 0x80)
        music_by_stage();
    else if (g.stage == 0x0C)
        music_keep();
    else if (g.stage == 0x10)
        music_boss();
    else
        music_track_again();                        /* the first stage: the track the load chose, from its start */
    return WAIT_DONE;
}
