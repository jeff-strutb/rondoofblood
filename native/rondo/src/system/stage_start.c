/*
 * stage_start.c: a stage's start (src/rondo/system/stage_flow.c StageStart, stage_start.c, stage_lists.c, stage_vram_runs.c,
 * stage_init.c, stage_entry.c, stage_spawn.c): the game state wiped, the stage's lists and VRAM runs expanded, the section's
 * entry loaded into the scroll state, the objects set up, the player placed, the music started.
 *
 * The tables it reads lie in the stage's overlay, which data/ reads (data/system_lists_tables.h gives its records, tools/tablegen
 * having read them).
 */
#include <string.h>

#include "audio/audio.h"
#include "data/data.h"
#include "data/system_lists_tables.h"
#include "data/system_tables.h"
#include "hud/hud.h"
#include "hud/hud_internal.h"
#include "object/object.h"
#include "object/terrain_grid.h"
#include "player/player_internal.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "system/layers.h"
#include "system/reset.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"
#include "world/world.h"

#define SCRIPT_SLOT 6
#define LIST_CHANNEL_KIND LIST_KIND_ONCE
#define SKIP_BIT 0x02                   /* g.stage_flags */
#define FIELD_RIGHT 0x80
#define KIND_FIRST 5
#define KIND_SPAN 4
#define FLAG_FADE_SOUND 0x08            /* g.stage_flags: the fade's end sends a sound */

/*
 * @routine 024F:277 ExpandStageLists
 * @routine 050F:277 ExpandStageListsB
 * @routine 05BF:277 ExpandStageListsC
 * @routine 071F:277 ExpandStageListsD
 * @routine 087F:277 ExpandStageListsF
 * @routine 092F:277 ExpandStageListsG
 * @routine 09DF:277 ExpandStageListsH
 * @routine 0A8F:277 ExpandStageListsI
 * @routine 0B3F:277 ExpandStageListsJ
 * @routine 0BEF:277 ExpandStageListsK
 * @routine 0C9F:277 ExpandStageListsL
 * @routine 0D4F:277 ExpandStageListsM
 * @routine 0DFF:277 ExpandStageListsN
 * @routine 0EAF:277 ExpandStageListsO
 * @routine 0F5F:277 ExpandStageListsP
 * @routine 100F:277 ExpandStageListsQ
 * @routine 10BF:277 ExpandStageListsR
 * @routine 116F:277 ExpandStageListsS
 * @routine 12CF:277 ExpandStageListsT
 * @routine 160F:277 ExpandStageListsU
 * @routine 18CF:277 ExpandStageListsV
 * WHAT IT DOES: Builds the stage's list buffer from the record of the current stage section (g.section_index): the record's
 * first eight bytes, then runs of one value stored at the places the record names.
 * HOW: data/ reads the record (a zero byte sets the destination from the word that follows; any other byte is a count of times to
 * store the value after it, moving the destination on past them; $FF ends the record) and keeps the buffer, which the terrain reads.
 */
static void expand_stage_lists(void)
{
    terrain_record_load(g.section_index);
}

/*
 * @routine 024E:082 ExpandStageVramRuns
 * @routine 050E:082 ExpandStageVramRunsB
 * @routine 05BE:082 ExpandStageVramRunsC
 * @routine 071E:082 ExpandStageVramRunsD
 * @routine 07CE:082 ExpandStageVramRunsE
 * @routine 087E:082 ExpandStageVramRunsF
 * @routine 092E:082 ExpandStageVramRunsG
 * @routine 09DE:082 ExpandStageVramRunsH
 * @routine 0A8E:082 ExpandStageVramRunsI
 * @routine 0B3E:082 ExpandStageVramRunsJ
 * @routine 0BEE:082 ExpandStageVramRunsK
 * @routine 0C9E:082 ExpandStageVramRunsL
 * @routine 0D4E:082 ExpandStageVramRunsM
 * @routine 0DFE:082 ExpandStageVramRunsN
 * @routine 0EAE:082 ExpandStageVramRunsO
 * @routine 0F5E:082 ExpandStageVramRunsP
 * @routine 100E:082 ExpandStageVramRunsQ
 * @routine 10BE:082 ExpandStageVramRunsR
 * @routine 116E:082 ExpandStageVramRunsS
 * @routine 12CE:082 ExpandStageVramRunsT
 * @routine 160E:082 ExpandStageVramRunsU
 * @routine 18CE:082 ExpandStageVramRunsV
 * WHAT IT DOES: Builds the stage's VRAM copy buffer from a compressed list: clears it, then fills the runs the list for the
 * current stage section holds.
 * HOW: A run starts with the buffer index it fills from; its bytes follow, each stored with bit 7 dropped, and bit 7 set on
 * the run's last byte. An $FF where a byte is expected ends the list.
 */
void stage_vram_runs_expand(void)
{
    const StageVramRunsRecord *r = system_vram_runs_record(g.stage, g.section_index);

    memset(g.screen_map, 0, sizeof g.screen_map);
    if (r->present)
        for (unsigned i = 0; i < r->count; i++)
            g.screen_map[r->stores[i].row][r->stores[i].column] = r->stores[i].value;
    terrain_layout_load(g.section_index);       /* the section's terrain from the stage's own layout (the same stores, as the generator read them) */
}

/*
 * @routine 024E:0B1 StartStageLists
 * @routine 050E:0B1 StartStageListsB
 * @routine 05BE:0B1 StartStageListsC
 * @routine 071E:0B1 StartStageListsD
 * @routine 07CE:0B1 StartStageListsE
 * @routine 087E:0B1 StartStageListsF
 * @routine 092E:0B1 StartStageListsG
 * @routine 09DE:0B1 StartStageListsH
 * @routine 0A8E:0B1 StartStageListsI
 * @routine 0B3E:0B1 StartStageListsJ
 * @routine 0BEE:0B1 StartStageListsK
 * @routine 0C9E:0B1 StartStageListsL
 * @routine 0D4E:0B1 StartStageListsM
 * @routine 0DFE:0B1 StartStageListsN
 * @routine 0EAE:0B1 StartStageListsO
 * @routine 0F5E:0B1 StartStageListsP
 * @routine 100E:0B1 StartStageListsQ
 * @routine 10BE:0B1 StartStageListsR
 * @routine 116E:0B1 StartStageListsS
 * @routine 12CE:0B1 StartStageListsT
 * @routine 160E:0B1 StartStageListsU
 * @routine 16BE:0B1 StartStageListsV
 * @routine 18CE:0B1 StartStageListsW
 * WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists built into the list
 * buffer, and the section's script in script slot 6.
 */
void stage_lists_start(void)
{
    list_channels_clear();
    list_channel_start(0, LIST_CHANNEL_KIND, stage_section_list(g.stage, g.section_index));
    expand_stage_lists();
    script_slot_start(SCRIPT_SLOT, 1, stage_section_script(g.stage, g.section_index, g.character));
}

/* The scroll state zeroed, as InitStage does between its steps: the scroll columns, then the camera's. */
static void clear_scroll_state(void)
{
    memset(g.scroll_x, 0, sizeof g.scroll_x);
    memset(g.scroll_y, 0, sizeof g.scroll_y);
    memset(g.column_blocks, 0, sizeof g.column_blocks);
    memset(g.step_y, 0, sizeof g.step_y);
    memset(g.step_x, 0, sizeof g.step_x);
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
    g.scroll_x_min_screen = 0;
    g.scroll_x_max = 0;
    g.scroll_y_min_screen = 0;
    g.scroll_y_max = 0;
    memset(g.band_y_frac_step, 0, sizeof g.band_y_frac_step);
}

/*
 * @routine 024E:152 LoadStageEntry
 * @routine 050E:152 LoadStageEntryB
 * @routine 05BE:152 LoadStageEntryC
 * @routine 071E:152 LoadStageEntryD
 * @routine 07CE:152 LoadStageEntryE
 * @routine 087E:152 LoadStageEntryF
 * @routine 092E:152 LoadStageEntryG
 * @routine 09DE:152 LoadStageEntryH
 * @routine 0A8E:152 LoadStageEntryI
 * @routine 0B3E:152 LoadStageEntryJ
 * @routine 0BEE:152 LoadStageEntryK
 * @routine 0C9E:152 LoadStageEntryL
 * @routine 0D4E:152 LoadStageEntryM
 * @routine 0DFE:152 LoadStageEntryN
 * @routine 0EAE:152 LoadStageEntryO
 * @routine 0F5E:152 LoadStageEntryP
 * @routine 100E:152 LoadStageEntryQ
 * @routine 10BE:152 LoadStageEntryR
 * @routine 116E:152 LoadStageEntryS
 * @routine 12CE:152 LoadStageEntryT
 * @routine 160E:152 LoadStageEntryU
 * @routine 16BE:152 LoadStageEntryV
 * @routine 18CE:152 LoadStageEntryW
 * WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
 * the player's start position and the raster effect.
 * HOW: The record is the word of the overlay's table by g.section_entry; its bytes go to the scroll state, the camera's limits
 * and the player's slot in the order the record keeps them. `saved_screen` and `saved_x` are the camera's X kept by
 * InitStage before the screen was cleared, which a record with no start X takes.
 */
static void load_stage_entry(uint8_t saved_screen, uint8_t saved_x)
{
    const StageEntryRecord *p = system_entry_record(g.stage, g.section_entry);
    uint8_t a;

    g.raster_stage = 0;
    if (!p->present)
        return;
    /* LoadStageEntryBody (stage_entry.c): the screen byte goes to every entry's x_hi_screen and its low bit to every x_hi (the pixel's high
       byte); entry 0's x_lo and y_lo (the in-screen bytes) come from the record; the other bytes of the positions stay as they are */
    a = level_screen(p->x);
    for (unsigned s = 0; s < SCROLL_ENTRIES; s++) {
        g.x_hi_screen[s] = a;
        g.scroll_x[s] = scroll_with_screen(g.scroll_x[s], (uint8_t)(a & 1u));
    }
    g.scroll_x[0] = scroll_with_px_in_screen(g.scroll_x[0], level_in_screen(p->x));
    a = level_screen(p->y);
    g.y_hi_screen[0] = a;
    g.scroll_y[0] = scroll_with_screen(g.scroll_y[0], (uint8_t)(a & 1u));
    g.scroll_y[0] = scroll_with_px_in_screen(g.scroll_y[0], level_in_screen(p->y));
    g.camera_mode = p->camera_mode;
    g.column_blocks[0] = p->column_blocks;
    g.scroll_x_min_screen = p->x_min_screen;
    g.scroll_x_max = scroll_limit_with_screen(g.scroll_x_max, p->x_max_screen);        /* x_max.hi only */
    g.scroll_y_min_screen = p->y_min_screen;
    g.scroll_y_max = scroll_limit_with_screen(g.scroll_y_max, p->y_max_screen);
    if (g.stage_flags & SKIP_BIT) {
        g.stage_flags &= (uint8_t)~SKIP_BIT;
    } else {
        a = p->start_x;
        if (a != 0) {
            object_set_px_x_in_screen(the_player(), a);
        } else {
            g.x_hi_screen[0] = saved_screen;
            g.scroll_x[0] = scroll_with_screen(g.scroll_x[0], (uint8_t)(saved_screen & 1u));
            g.scroll_x[0] = scroll_with_px_in_screen(g.scroll_x[0], saved_x);
        }
        object_set_px_y(the_player(), p->start_y);          /* the low byte set, the screen byte 0 */
        object_set_x_screen(the_player(), 0);
        if (g.character != 0) {
            unsigned kind = the_player()->state;

            if (kind >= KIND_FIRST && kind - KIND_FIRST < KIND_SPAN) {
                object_set_px_x_in_screen(the_player(), (uint8_t)(object_px_x_in_screen(the_player()) + stage_character_offset(kind - KIND_FIRST)));
            }
        }
    }
    g.raster_effect = p->raster_effect;
    g.raster_arg = 0;
    a = p->facing;
    if (!(a & FIELD_RIGHT))
        the_player()->facing_left = a;
}

/*
 * @routine 024E:0EC InitStage
 * @routine 050E:0FB SetUpStageScrollTwice
 * @routine 12CE:0FB SetUpStageScrollTwice12CE
 * @routine 116E:0FB SetUpStageScrollTwice116E
 * @routine 100E:0FB SetUpStageScrollTwice100E
 * @routine 160E:0FB ResetScrollAndSetUpSection160E
 * WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry record, and runs the
 * camera's set-up; when the section's effect has a second set-up, clears and loads again and runs that; then clears the
 * scroll state once more and loads the entry.
 * WAITS: the screen clear's blank.
 */
/* The entry loaded with g.stage_flags kept across it (the original saved the flags before LoadStageEntry and put them back after): the
   bit that keeps the player where he is stays set for a later load. */
static void load_entry_keeping_flags(uint8_t saved_screen, uint8_t saved_x)
{
    uint8_t flags = g.stage_flags;

    load_stage_entry(saved_screen, saved_x);
    g.stage_flags = flags;
}

/* InitStage's body from its block clears on, and SetUpStageScrollTwice's after it keeps the camera's X: the scroll state
   cleared and the entry loaded (flags kept) for the first set-up; when the raster effect has one, cleared and loaded (flags
   kept) again for the second; then cleared once more and loaded, this last load alone taking the bit that keeps the player. */
static void scroll_set_up_twice(uint8_t screen, uint8_t x)
{
    clear_scroll_state();
    the_player()->sprite_flip = 0;
    load_entry_keeping_flags(screen, x);
    stage_setup_scroll_first();
    if (stage_raster_has_second_setup(g.raster_effect)) {
        clear_scroll_state();
        load_entry_keeping_flags(screen, x);
        stage_setup_scroll_second();
    }
    clear_scroll_state();
    load_stage_entry(screen, x);
}

void stage_room_scroll_set_up(void)
{
    g.raster_effect = 0;
    clear_scroll_state();
    memset(g.band_x, 0, sizeof g.band_x);
    memset(g.band_y, 0, sizeof g.band_y);
    map_clear(map_entry(PIXEL_BLANK_TILE, 0));
    layers_ring_forget();
    scroll_set_up_twice(0, 0);
}

WaitRun stage_init(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    static uint8_t screen, x;
    STATE_KEEP_LOCAL(screen);
    STATE_KEEP_LOCAL(x);
    WaitRun run;

    if (at == 0) {
        screen = g.x_hi_screen[0];
        x = scroll_px_in_screen(g.scroll_x[0]);
        at = 1;
    }
    run = screen_clear();
    if (run == WAIT_ON)
        return run;
    at = 0;
    scroll_set_up_twice(screen, x);
    return WAIT_DONE;
}

#define ANCHOR_X 0x54
#define ANCHOR_Y 0x55
#include "system/stage_start_own.h"   /* its own state's view: AnchorOwn */

#define ANCHOR_HOLD(o) (OBJECT_OWN(AnchorOwn, o)->hold)
#define FIELD8E_SKIP_SECOND_PAIR 0x01
#define FIELD8E_PAIR 0x20
#define LIST_FOR_PAIR 0x65
#define PAIR_LIST_CHANNEL 2
#define FLAG_MARK 0xC0

/*
 * @routine 024E:353 SpawnStageObjectsRows01
 * @routine 05BE:353 SpawnStageObjectsRows01Long
 * WHAT IT DOES: Puts the stage's first two spawn rows in their slots, sets the two stage bytes (0 and $C0), clears bit 5 of
 * g.stage_flags and starts list channel 2 with list $65.
 */
void stage_spawn_rows01(void)
{
    object_spawn_stage_row(0);
    object_spawn_stage_row(1);
    SHOWN_STOCK = 0;                                /* the two stage bytes the first pair sets: 0 and $C0 */
    STOCK_TIMER = FLAG_MARK;
    g.stage_flags &= (uint8_t)~FIELD8E_PAIR;
    list_channel_start(PAIR_LIST_CHANNEL, LIST_CHANNEL_KIND, LIST_FOR_PAIR);
}

/*
 * @routine 024E:798 SpawnStageObjectsRows34
 * @routine 05BE:798 SpawnStageObjectsRows34Long
 * WHAT IT DOES: Unless g.stage_flags's bit 0 is set, spawns rows 3 and 4, backs the two anchor objects' high position bytes
 * off by one, gives them speed 4 and a hold of $20, and sets the time-slowing mode to 2.
 */
void stage_spawn_rows_34(void)
{
    if (g.stage_flags & FIELD8E_SKIP_SECOND_PAIR)
        return;
    object_spawn_stage_row(3);
    object_spawn_stage_row(4);
    g.objects[ANCHOR_X].x = (g.objects[ANCHOR_X].x - 0x10000u) & OBJ_POS_MASK;      /* the screen byte down one */
    g.objects[ANCHOR_Y].y = (g.objects[ANCHOR_Y].y - 0x10000u) & OBJ_POS_MASK;
    object_set_vx_whole(&g.objects[ANCHOR_X], 4);   /* vx_hi and vy_hi 4 (stage_spawn.c SPEED_ONE) */
    object_set_vy_whole(&g.objects[ANCHOR_Y], 4);
    ANCHOR_HOLD(&g.objects[ANCHOR_X]) = 0x20;
    ANCHOR_HOLD(&g.objects[ANCHOR_Y]) = 0x20;
    OBJECT_OWN(AnchorOwn, &g.objects[ANCHOR_X])->angle = 0;        /* the first one's angle cleared (angle_lo, $35C0) */
    g.time_slow_mode = 2;
}

/*
 * @routine 024E:25F SetUpStageObjects
 * @routine 024E:24F StepScrollAndRunObjects
 * @routine 050E:25F SetUpStageObjectsB
 * @routine 05BE:25F SetUpStageObjectsC
 * @routine 071E:25F SetUpStageObjectsD
 * @routine 07CE:25F SetUpStageObjectsE
 * @routine 087E:25F SetUpStageObjectsF
 * @routine 092E:25F SetUpStageObjectsG
 * @routine 09DE:25F SetUpStageObjectsH
 * @routine 0A8E:25F SetUpStageObjectsI
 * @routine 0B3E:25F SetUpStageObjectsJ
 * @routine 0BEE:25F SetUpStageObjectsK
 * @routine 0C9E:25F SetUpStageObjectsL
 * @routine 0D4E:25F SetUpStageObjectsM
 * @routine 0DFE:25F SetUpStageObjectsN
 * @routine 0EAE:25F SetUpStageObjectsO
 * @routine 0F5E:25F SetUpStageObjectsP
 * @routine 100E:25F SetUpStageObjectsQ
 * @routine 10BE:25F SetUpStageObjectsR
 * @routine 116E:25F SetUpStageObjectsS
 * @routine 12CE:25F SetUpStageObjectsT
 * @routine 160E:25F SetUpStageObjectsU
 * @routine 16BE:25F SetUpStageObjectsV
 * @routine 18CE:25F SetUpStageObjectsW
 * @routine 13EE:24F StepThenBank8_13EE
 * @routine 13EE:25F LoadLevelStream13EE
 * WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the section's
 * record, clears the event flags when the record says to, walks the whole stream once, and then runs the objects' first frame
 * (the stream's scroll step and the objects), as its tail jump to StepScrollAndRunObjects does: before the caller moves the
 * sub-mode on, so objects that act in sub-mode 0 (stage 10's kind $46, which starts list $88) do so.
 * WAITS: no (neither the scroll step nor the objects wait).
 */
void stage_objects_set_up(void)
{
    object_clear_enemies();
    object_stream_section(g.section_entry);       /* the section's stream pointer, axis and event flags (the object core reads the stage's records) */
    object_stream_full_walk();
    (void)stage_scroll_step();
    (void)objects_run();
}

/* The stage start's sounds and its end (src/rondo/system/stage_flow.c StageStartSound, StageStartMusic*, StageStartDone).
   @routine 024D:06A StageStartBossMusic
   @routine 024D:06E StageStartMusicBoss
   @routine 024D:077 StageStartMusicKeep
   @routine 024D:079 StageStartMusicByStage
   @routine 024D:082 StageStartSound
   @routine 024D:087 StageStartPlain
   @routine 024D:093 StageStartDone */
static void start_sound(uint8_t command)
{
    g.fade_sound = command;                         /* kept, and sent */
    sound_play(command);
}

void stage_music_enter(void)
{
    start_sound(0x5A);
}

static void music_by_stage(void)                    /* a stage of $80 or more: $80 itself nothing, else the music stopped and $5A */
{
    if (stage_equal(g.stage, STAGE_SECRET_FIRST))
        return;
    sound_command_stop();
    start_sound(0x5A);
}

static void music_keep(void)                        /* the same, the fade's end sending the sound (bit 3) */
{
    g.stage_flags |= FLAG_FADE_SOUND;
    music_by_stage();
}

static void music_boss(void)                        /* the music stopped and $5B kept and sent, with bit 3 */
{
    g.stage_flags |= FLAG_FADE_SOUND;
    sound_command_stop();
    start_sound(0x5B);
}

/* The music a stage starts with, when g.stage_flags lets it. */
void stage_music_start(void)
{
    if (g.stage.secret)
        music_by_stage();
    else if (stage_equal(g.stage, STAGE_KEEPS_MUSIC))
        music_keep();
    else if (stage_equal(g.stage, STAGE_BOSS))
        music_boss();
    else
        music_track_again();                        /* the first stage: the track the load chose, from its start */
}

static void start_done(void)                        /* sub-mode 5, the forced pad's frames counted down, the start pose set */
{
    g.game_sub_mode = 5;
    PAD_FORCE_FRAMES(the_player())--;
    g.start_pose = 1;
}

/*
 * The middle of @routine 024D:513 StageClearedNextRoom (not a routine of its own in the record).
 * WHAT IT DOES: The next room's set-up: the scroll state cleared, the section's entry loaded (the skip bit of g.stage_flags kept
 * through it), then the camera's set-ups: the second one again for the raster effects $0E and $0F, else the first for the narrow
 * camera modes $0D and $11 (with the entry loaded again); bit 1 of g.stage_flags is cleared at the end.
 */
void stage_entry_reload(void)
{
    uint8_t screen = g.x_hi_screen[0];
    uint8_t x = scroll_px_in_screen(g.scroll_x[0]);
    uint8_t flags = g.stage_flags;

    clear_scroll_state();
    load_stage_entry(screen, x);
    g.stage_flags = flags;
    if (g.raster_effect == 0x0E || g.raster_effect == 0x0F) {
        /* SetUpStageScrollTwice (050E:0FB): the camera's X kept as the entry just left it, then InitStage's body */
        scroll_set_up_twice(g.x_hi_screen[0], scroll_px_in_screen(g.scroll_x[0]));
    } else if (g.camera_mode == 0x0D || g.camera_mode == 0x11) {
        stage_setup_scroll_first();
        load_stage_entry(screen, x);
    }
    g.stage_flags &= (uint8_t)~SKIP_BIT;
}

/*
 * @routine 024D:02D StageStart
 * @routine 05BD:02D StageStart05BD
 * @routine 071D:02D StageStart071D
 * @routine 087D:02D StageStart087D
 * @routine 09DD:02D StageStart09DD
 * @routine 0B3D:02D StageStart0B3D
 * @routine 0C9D:02D StageStart0C9D
 * @routine 0DFD:02D StageStart0DFD
 * @routine 0EAD:02D StageStart0EAD
 * @routine 0F5D:02D StageStart0F5D
 * @routine 100D:02D StageStart100D
 * @routine 10BD:02D StageStart10BD
 * @routine 116D:02D StageStart116D
 * @routine 12CD:02D StageStart12CD
 * @routine 160D:02D StageStart160D
 * @routine 16BD:02D StageStart16BD
 * @routine 18CD:02D StageStart18CD
 * @routine 050D:02D StageStart050D
 * @routine 07CD:02D StageStart07CD
 * @routine 092D:02D StageStart092D
 * @routine 0A8D:02D StageStart0A8D
 * @routine 0BED:02D StageStart0BED
 * @routine 0D4D:02D StageStart0D4D
 * WHAT IT DOES: A stage's start: the game state wiped, its lists, VRAM runs, set-up, objects and player, then the music by
 * stage: with g.stage_flags's bit 0 clear StageStartPlain; else the secret stages the by-stage music, stage $0C the same
 * kept, stage $10 the boss music, others the card's play-again (the first stage's).
 * WAITS: where the game reset, the screen clear and the player's calls wait.
 */
WaitRun stage_sub_start(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    WaitRun run;

    if (at == 0) {
        world_stage_starting();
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
        g.restart_entry = stage_section_order(g.stage, g.section_index);
        player_stage_start();
        at = 0;
    }
    world_stage_started();
    if (!(g.stage_flags & FIELD8E_SKIP_SECOND_PAIR)) {                /* StageStartPlain */
        if (stage_equal(g.stage, STAGE_BOSS)) {
            music_boss();
        } else if (stage_equal(g.stage, STAGE_KEEPS_MUSIC)) {
            music_keep();
        }
        start_done();
        return WAIT_DONE;
    }
    stage_music_start();
    return WAIT_DONE;
}
