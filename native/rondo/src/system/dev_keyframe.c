/*
 * dev_keyframe.c: the recorded runs' keyframe start (dev_keyframe.h). Not part of the game.
 *
 * RONDO_TRACE_KEYS names a run's keyframes, uncompressed (gunzip of keys.gz; rondoplay.c says the form): "RONDOKEYS1\n", then a
 * record a keyframe: u32 the logic frame about to run, u64 the video frame, the eight MPRs, the 8 KB of each bank MPR1 to MPR6 map,
 * u32 the backup memory's length and its bytes. The keyframe is the original's memory; each field of g is taken from the address its
 * comment in system/state.h gives, as the trace's writer (dev_trace.c values_of) gives it back the other way: packed decimal made a
 * number, the 16.8 places from their screen, pixel and fraction columns, the stage from its byte.
 *
 * What is taken: the game's own state that lasts past a mode's start (the system's, the stage's, the player's progress, the camera,
 * the save file) and every object slot's columns. A keyframe at a mode's start (sub-mode 0) is where the game sets up the rest
 * itself; at another keyframe the port's own state (its pictures, its waits) is what its boot left, and the trace says how far that
 * carries.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/object_tables.h"
#include "data/system_lists_tables.h"
#include "object/object.h"
#include "object/object_own.h"
#include "object/item_views_h_own.h"
#include "object/stage1_boss_h_own.h"
#include "object/stage2_a_h_own.h"
#include "object/stage4_a_own.h"
#include "object/stage4_s2_e_own.h"
#include "object/terrain_grid.h"
#include "system/dev_keyframe.h"
#include "system/dev_stage.h"
#include "system/mode.h"
#include "system/pad.h"
#include "system/save.h"
#include "system/scene.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define SCENE_COMMON 5                      /* the scene every stage loads first (system/stage_modes.c) */

#define MAGIC "RONDOKEYS1\n"
#define BANK_BYTES 8192u
#define KEY_BANKS 6u
#define HEAD_BYTES 20u

static uint8_t ram[KEY_BANKS][BANK_BYTES];  /* what MPR1 to MPR6 mapped: $2000 to $DFFF */

/* The original's byte at a logical address from $2000 to $DFFF. */
static uint8_t b(unsigned address)
{
    unsigned m = address >> 13;

    if (m < 1 || m > KEY_BANKS) {
        fprintf(stderr, "rondo: keyframe: address $%04X is outside the keyframe's memory\n", address);
        exit(1);
    }
    return ram[m - 1][address & (BANK_BYTES - 1)];
}

static uint16_t le16(unsigned address)
{
    return (uint16_t)(b(address) | b(address + 1) << 8);
}

/* Two columns, high and low: an 8.8 number. */
static int16_t speed(unsigned high, unsigned low)
{
    return (int16_t)(uint16_t)(b(high) << 8 | b(low));
}

/* Three columns: a 16.8 place (bits 16 to 23 the screen, 8 to 15 the pixel, 0 to 7 the fraction). */
static uint32_t place(unsigned high, unsigned low, unsigned fraction)
{
    return (uint32_t)b(high) << 16 | (uint32_t)b(low) << 8 | b(fraction);
}

static StageId stage_of(uint8_t byte)
{
    return STAGE_ID((uint8_t)((byte & 0x3Fu) >> 1), (byte & 1u) != 0, (byte & 0x80u) != 0, (byte & 0x40u) != 0);
}

/* The way out's byte as exit_route_value_ makes it (exit_route.h): the section code times 16 plus the number (1 to 16), and 128 for
   the arrived flag on a section under 8. Bit 7 is read as the arrived flag on a plain number (section 0), else as a section of 8 up. */
static ExitRoute exit_route_of(uint8_t byte)
{
    ExitRoute r = EXIT_ROUTE_NONE;
    unsigned value = byte;

    if (byte == 0)
        return r;
    if ((byte & 0x80u) != 0 && (byte & 0x7Fu) != 0 && ((byte & 0x7Fu) - 1u) >> 4 == 0) {
        r.arrived = true;
        value = byte & 0x7Fu;
    }
    r.section = (uint8_t)((value - 1u) >> 4);
    r.number = (uint8_t)(value - r.section * 16u);
    return r;
}

static void load_system(void)
{
    g.idle_flag = b(0x202F);
    g.game_mode = b(0x2030);
    g.game_sub_mode = b(0x2031);
    g.frame_tick = b(0x2032);
    g.game_running = b(0x2035);
    g.mode_done = b(0x2037);
    g.sub_step = b(0x2038);
    g.display_delay = b(0x2039);
    g.paused = b(0x203B);
    g.fade_active = b(0x203C);
    g.attract_step = b(0x203E);
    g.frame_count = b(0x2047);
    g.menu_scroll_kept = (int16_t)(uint16_t)(b(0x3E9E) | b(0x3EA6) << 8);
    g.scene_counter = le16(0x207A);
    for (unsigned i = 0; i < 4; i++)
        g.wait_timer[i] = (int8_t)b(0x2078 + i);
    g.demo_pad_last = b(0x207C);
    g.demo_pad_frames = b(0x207D);
    g.wave_counter = b(0x208B);
    g.mode_events = b(0x209A);
    g.fade_count = b(0x209B);
    g.cd_track = b(0x209C);
    g.fade_sound = b(0x209D);
    g.music_wanted = b(0x20A2);
    g.random = (uint32_t)b(0x2020) | (uint32_t)b(0x2021) << 8 | (uint32_t)b(0x2022) << 16 | (uint32_t)b(0x2023) << 24;
    g.raster_effect = b(0x2045);
    g.raster_arg = b(0x2046);
    g.raster_stage = b(0x209E);
}

static void load_stage(void)
{
    uint8_t slot = b(0x2027);

    g.score = decimal_number(b(0x2024)) + 100u * decimal_number(b(0x2025)) + 10000u * decimal_number(b(0x2026));
    g.save_slot.chosen = (slot & 0x80u) == 0;
    g.save_slot.index = g.save_slot.chosen ? slot : 0;
    g.mode_step = b(0x2080);
    g.stage = stage_of(b(0x2081));
    g.section_index = b(0x2082);
    g.section_entry = b(0x2083);
    g.clear_kind = b(0x2084);
    g.exit_step = b(0x2085);
    g.restart_entry = b(0x2086);
    g.entrance_kind = b(0x2087);
    g.fall_step = b(0x2088);
    g.death_done = b(0x2089);
    g.stage_start = b(0x208A);
    g.exit_route = exit_route_of(b(0x208C));
    g.stock = (uint8_t)decimal_number(b(0x208D));
    g.stage_flags = b(0x208E);
    g.pieces_broken = b(0x208F);
    g.extra_life_taken = b(0x2090);
    g.boss_beaten = b(0x2092);
    g.item_in_hand = b(0x2093);
    g.hearts = (uint8_t)decimal_number(b(0x2094));
    g.hearts_shown = (uint8_t)decimal_number(b(0x2095));
    g.score_add = (uint16_t)(decimal_number(b(0x2096)) + 100u * decimal_number(b(0x2097)));
    g.player_health = b(0x2098);
    g.health_shown = b(0x2099);
    g.character = b(0x209F);
    g.character_loaded = b(0x20A0);
    g.stage_requested = stage_of(b(0x20A1));
    g.entry_after_screen = b(0x20A3);
    g.raft_rider = b(0x20D5);
    g.richter_object = b(0x20D9);
    g.hit_slot = b(0x20DA);
    for (unsigned i = 0; i < sizeof g.event_flags; i++)
        g.event_flags[i] = b(0x26D3 + i);
}

/* Two bytes, low first. */
static uint16_t word_le(unsigned low, unsigned high)
{
    return (uint16_t)(b(low) | b(high) << 8);
}

static void bytes_at(uint8_t *to, unsigned address, unsigned count)
{
    for (unsigned i = 0; i < count; i++)
        to[i] = b(address + i);
}

/* The player's bytes ($20C0 to $20D3, $3BC3 to $3BFB): the pad as he reads it, the pushes, the climb and the item. */
static void load_player_work(void)
{
    g.pad_held = b(0x20C0);
    g.pad_pressed = b(0x20C1);
    g.pad_previous = b(0x20C2);
    g.climb_turn_count = b(0x20C4);
    g.air_turn_count = b(0x20C6);
    g.player_push = b(0x20C9);
    g.push_floor_depth = (int8_t)b(0x20CA);
    g.player_push_depth = b(0x20CB);
    g.push_x = (int16_t)word_le(0x20CC, 0x20CD);
    g.push_y = (int16_t)word_le(0x20CE, 0x20CF);
    g.crash_kind = b(0x20D0);
    g.crash_phase = b(0x20D1);
    g.crash_meeting = b(0x20D2);
    g.pad_override_spare = b(0x20D3);
    bytes_at(g.column_hit, 0x3BC3, sizeof g.column_hit);
    bytes_at(g.column_row, 0x3BC8, sizeof g.column_row);
    bytes_at(g.column_x, 0x3BCD, sizeof g.column_x);
    g.climb_reach = (int8_t)b(0x3BD2);
    g.may_leave_top = b(0x3BD3);
    g.climb_land_facing = b(0x3BD4);
    g.item_first_use = b(0x3BD6);
    g.door_ready = b(0x3BD7);
    g.time_slow_mode = b(0x3BD8);
    bytes_at(g.pad_overrides, 0x3BD9, sizeof g.pad_overrides);
    g.forced_press = b(0x3BDD);
    g.forced_press_b = b(0x3BDF);
    g.item_ready = b(0x3BE0);
    g.whip_struck = b(0x3BE1);
    g.held = b(0x3BE2);
    g.held_count = b(0x3BE3);
    g.feet_on_mark = b(0x3BE4) != 0;
    g.slow_timer = word_le(0x3BE8, 0x3BE9);
    g.kept_raster_stage = b(0x3BEA);
    bytes_at(g.stage_hit_report, 0x3BEB, sizeof g.stage_hit_report);
    g.kind7_caught = b(0x3BEF);
    g.start_pose = b(0x3BF0);
    g.jump_kind = b(0x3BF1);
    g.jump_start_y = word_le(0x3BF2, 0x3BF3);
    g.anchor_object = b(0x3BF6);
    g.keeps_last_point = b(0x3BF7);
    bytes_at(g.pad_history, 0x3BF8, sizeof g.pad_history);
}

/* The stage's work bytes: the object stream, the terrain lookups, the hit tests' centres and the stage overlay's flags. */
static void load_stage_work(void)
{
    uint8_t high = b(0x2730);                   /* the OR of the centres' high bytes: kept on both, so "off the first screen" reads the same */

    g.level_stream = word_le(0x26D0, 0x26D1);
    g.level_axis = b(0x26D2);
    bytes_at(g.tile_hit, 0x26F3, sizeof g.tile_hit);
    bytes_at(g.tile_depth_x, 0x26F7, sizeof g.tile_depth_x);
    for (unsigned i = 0; i < sizeof g.tile_depth_y; i++)
        g.tile_depth_y[i] = (int8_t)b(0x26FB + i);
    g.dissolve_first = b(0x26FF);
    g.dissolve_end = b(0x2700);
    g.stream_step = word_le(0x2701, 0x2702);
    g.object_cue_index = b(0x270F);
    for (unsigned i = 0; i < HITBOX_SLOTS; i++) {
        g.hitbox_pos.x[i] = (uint16_t)(b(0x2710 + i) | high << 8);
        g.hitbox_pos.y[i] = (uint16_t)(b(0x2720 + i) | high << 8);
    }
    g.hit_attack_flags = b(0x2740);
    g.stage_flash_active = b(0x2741);
    g.boss_gauge_shown = b(0x2742);
    g.stage_door_held = b(0x2743);
    g.level_full_walk = b(0x2744);
    g.hit_store_gate = b(0x2745);
    g.hit_store_gate_b = b(0x2748);
    bytes_at(g.stage_mask_buffer, 0x3B40, sizeof g.stage_mask_buffer);
    for (unsigned r = 0; r < SCREEN_MAP_SIDE; r++)
        bytes_at(g.screen_map[r], 0x3D00 + r * SCREEN_MAP_SIDE, SCREEN_MAP_SIDE);
}

/* The raster effect's bytes and the scroll's columns past the scroll itself ($3E30 to $3EED). */
static void load_scroll_work(void)
{
    g.raster_effect_now = b(0x3F31);
    g.raster_line = b(0x3F32);
    g.raster_step = b(0x3F33);
    for (unsigned i = 0; i < RASTER_MARKS; i++) {
        g.raster_marks[i] = (uint8_t)(b(0x3F8F + i) & 0x7Fu);
        g.raster_marked[i] = (b(0x3F8F + i) & 0x80u) != 0;
    }
    for (unsigned i = 0; i < 16; i++)
        g.saved_colours[i] = word_le(0x3C60 + i, 0x3C70 + i);
    for (unsigned i = 0; i < SCROLL_BANDS; i++) {
        g.band_x[i] = place(0x3E42 + i, 0x3E39 + i, 0x3E30 + i);
        g.band_y[i] = place(0x3E5D + i, 0x3E54 + i, 0x3E4B + i);
    }
    for (unsigned e = 0; e < SCROLL_ENTRIES; e++) {
        g.column_blocks[e] = b(0x3E66 + e);
        g.step_y[e] = (int16_t)word_le(0x3E6E + e, 0x3E76 + e);
        g.step_x[e] = (int16_t)word_le(0x3E7E + e, 0x3E86 + e);
        g.y_hi_screen[e] = b(0x3E8E + e);
        g.x_hi_screen[e] = b(0x3E96 + e);
        g.speed_x[e] = (int8_t)b(0x3E9E + e);
        g.speed_y[e] = (int8_t)b(0x3EA6 + e);
    }
    g.camera_screen_byte = b(0x3EAE);
    g.level_y_word = word_le(0x3EB8, 0x3EB9);
    g.scroll_y_offset = b(0x3EBB);
    g.water_line = b(0x3EBC);
    g.camera_wave_phase = b(0x3EBD);
    g.scroll_x_min_screen = b(0x3EBE);
    g.scroll_x_max = word_le(0x3EC7, 0x3EC6);   /* high byte first */
    g.scroll_y_min_screen = b(0x3ECE);
    g.scroll_y_max = word_le(0x3ED7, 0x3ED6);
    bytes_at(g.band_y_frac_step, 0x3EE6, sizeof g.band_y_frac_step);
}

/* The script slots and the list channels ($3C00, $3C80), and the file menu's bytes ($7DDA to $7DFF). */
static void load_channels(void)
{
    for (unsigned s = 0; s < SCRIPT_SLOTS; s++) {
        ScriptSlot *c = &g.script_slots[s];

        c->kind = b(0x3C00 + s);
        c->script = b(0x3C0C + s);
        c->cursor = b(0x3C18 + s);
        c->rounds = b(0x3C24 + s);
        c->timer = b(0x3C30 + s);
        c->field_3c = b(0x3C3C + s);
        c->field_48 = b(0x3C48 + s);
        c->field_54 = b(0x3C54 + s);
    }
    for (unsigned s = 0; s < LIST_CHANNELS; s++) {
        ListChannel *c = &g.list_channels[s];

        c->kind = b(0x3C80 + s);
        c->list = b(0x3C88 + s);
        c->place = b(0x3C90 + s);
        c->hold = b(0x3C98 + s);
        c->word = word_le(0x3CA0 + s, 0x3CA8 + s);
    }
    g.menu_music_playing = b(0x7DDA);
    g.menu_show_records = b(0x7DDC);
    bytes_at(g.menu_slot_music, 0x7DDD, SAVE_SLOTS);
    bytes_at(g.menu_slot_character, 0x7DE0, SAVE_SLOTS);
    bytes_at(g.menu_slot_progress, 0x7DE3, SAVE_SLOTS);
    g.menu_copy_to = b(0x7DE6);
    g.menu_copy_from = b(0x7DE7);
    g.menu_name_length = b(0x7DE8);
    bytes_at(g.menu_name, 0x7DE9, sizeof g.menu_name);
    g.menu_selected_slot = b(0x7DF1);
    g.menu_pad_repeat_bits = b(0x7DFA);
    g.menu_chosen_item = b(0x7DFF);
}

static void load_player(void)
{
    g.attack_kind = b(0x3BD5);
    g.invincible_timer = b(0x3BDE);
    g.dying = b(0x3BF4);
    g.dying_timer = b(0x3BF5);
    g.progress_character = b(0x3F40);
    g.continues = (uint16_t)(decimal_number(b(0x3F41)) + 100u * decimal_number(b(0x3F42)));
    for (unsigned i = 0; i < SAVE_STAGE_BYTES; i++) {
        g.stages_reached[i] = b(0x3F43 + i);
        g.stages_visited[i] = b(0x3F4D + i);
    }
    g.continue_choice = b(0x3F24);
    g.title_save_read = b(0x3F83);
    g.title_seen = b(0x3F84);
}

static void load_camera(void)
{
    g.camera_mode = b(0x3EB6);
    for (unsigned e = 0; e < SCROLL_ENTRIES; e++) {
        g.scroll_x[e] = place(0x3E10 + e, 0x3E08 + e, 0x3E00 + e);
        g.scroll_y[e] = place(0x3E28 + e, 0x3E20 + e, 0x3E18 + e);
    }
}

static void load_save_file(void)
{
    uint8_t bytes[SAVE_SLOT_BYTES];

    for (unsigned s = 0; s < SAVE_SLOTS; s++) {
        for (unsigned i = 0; i < SAVE_SLOT_BYTES; i++)
            bytes[i] = b(0x7D00 + s * SAVE_SLOT_BYTES + i);
        save_slot_unpack(&g.save_file.slots[s], bytes);
    }
}

/* The values the port holds otherwise than the original (dev_record.c, which writes them back as the original held them; this is its
   inverse): an entry number where the original held a byte offset, and the HUD's state, kept in its own struct. */
static unsigned dispatched_kind(const Object *o)
{
    return o->kind == 0 ? 0u : ((o->kind - 1u) & 0x7Fu) + 1u;
}

static void port_values(Object *o)
{
    unsigned stage = dev_stage_number(g.stage);
    unsigned kind = dispatched_kind(o);

    if (g.game_mode < MODE_STAGE_LOAD || g.game_mode > MODE_GAME_OVER)
        return;
    if (kind == 0x3F && stage == 2)
        o->start_arg = (uint8_t)(o->start_arg / 2u);
    if (kind == 0x17 || (kind == 0x42 && stage == 2))
        o->own.bytes[1] = (uint8_t)(o->own.bytes[1] >> 4);
    if ((kind == 0x3C && stage == 7) || (kind == 0x52 && stage == 8) || (kind == 0x26 && stage == 5))
        o->own.bytes[6] = (uint8_t)(o->own.bytes[6] / 2u);
    /* The kinds whose own view keeps a value otherwise than the original's column (object/\*_own.h says how), each as met in a run.
       Stage 4's lanterns (kind $42, stage4_a_own.h Lantern): the number, where the original kept the start argument times 8, and the
       home X and Y, which the original kept as one byte each in columns 1 and 2 (Y the row a screen above the first). */
    if (kind == 0x42 && stage == 4) {
        uint8_t times8 = o->own.bytes[0], x = o->own.bytes[1], y = o->own.bytes[2];
        Lantern *l = OBJECT_OWN(Lantern, o);

        memset(&o->own, 0, sizeof o->own);
        l->number = (uint8_t)((times8 >> 3) & 0x1Fu);
        l->home_x = x;
        l->home_y = (uint16_t)(y - 0x100u);
    }
    /* The common items (kinds $03 to $13 in every stage's dispatch, item_views_h_own.h ItemOwn): the bounce's angle, 8.8, which the
       original kept whole part first (column 2) and fraction after (column 3). */
    if (kind >= 0x03 && kind <= 0x13) {
        uint8_t whole = o->own.bytes[2], fraction = o->own.bytes[3];

        OBJECT_OWN(ItemOwn, o)->angle = (uint16_t)(whole << 8 | fraction);
    }
    /* Stage 1's boss (kind $27, stage1_boss_h_own.h Stage1Boss): the timer, which the original kept high byte first (columns 0 and 1). */
    if (kind == 0x27 && stage == 0) {
        uint8_t high = o->own.bytes[0], low = o->own.bytes[1];

        OBJECT_OWN(Stage1Boss, o)->timer = (uint16_t)(high << 8 | low);
    }
    /* Stage 2's waiters (kinds $21 and $45, stage2_a_h_own.h Stage2Waiter): the wait, which the original kept high byte first. */
    if ((kind == 0x21 || kind == 0x45) && stage == 2) {
        uint8_t high = o->own.bytes[0], low = o->own.bytes[1];

        OBJECT_OWN(Stage2Waiter, o)->wait = (uint16_t)(high << 8 | low);
    }
    /* Stage 4's emitter (kind $30, stage4_s2_e_own.h Emitter): the wait, which the original kept high byte first. */
    if (kind == 0x30 && stage == 4) {
        uint8_t high = o->own.bytes[0], low = o->own.bytes[1];

        OBJECT_OWN(Emitter, o)->wait = (uint16_t)(high << 8 | low);
    }
    /* Stage 4's swinging ball (kind $47, SwingingBall): side_before is the sign of the speed's high byte, which the original kept. */
    if (kind == 0x47 && stage == 4)
        o->own.bytes[4] = (o->own.bytes[4] & 0x80u) != 0 ? 1u : 0u;
}

/* The HUD's state, as the original kept it in the own columns of slots 86 and 87 (asm/rondo/include/ram.inc StageShownScore0 to 2,
   StageShownStock, StageBlendOn, StageBlendStep; StageVar350F, StageSequenceToggle, StageSequenceDelay, $366F). */
static void load_hud(void)
{
    HudState *h = &g.hud;
    unsigned shown = 0x34B8 + HUD_SLOT_SHOWN, sequence = 0x34B8 + HUD_SLOT_SEQUENCE;

    h->shown_score = decimal_number(b(shown)) + 100u * decimal_number(b(shown + 0x58)) + 10000u * decimal_number(b(shown + 2 * 0x58));
    h->shown_stock = (uint8_t)decimal_number(b(shown + 3 * 0x58));     /* StageShownStock: zStock as drawn, BCD */
    h->blend_running = b(shown + 4 * 0x58) != 0;
    h->blend_step = b(shown + 5 * 0x58);
    h->sequence_count = b(sequence);
    h->script_shown = b(sequence + 0x58);
    h->sequence_flag = b(sequence + 2 * 0x58) != 0;
    h->stock_timer = b(sequence + 3 * 0x58);
    h->score_blend_on = b(sequence + 4 * 0x58) != 0;
}

/* Every slot's columns (state.h Object: slot s at the column's address plus s). */
static void load_objects(void)
{
    for (unsigned s = 0; s < OBJECT_SLOTS; s++) {
        Object *o = &g.objects[s];

        o->kind = b(0x2750 + s);
        o->state = b(0x27A8 + s);
        o->substate = b(0x2800 + s);
        o->sprite_set = b(0x2A10 + s);
        o->frame = b(0x2A68 + s);
        o->facing_left = b(0x2AC0 + s);
        o->sprite_attr = b(0x2B18 + s);
        o->x = place(0x2B70 + s, 0x2BC8 + s, 0x2C20 + s);
        o->y = place(0x2C78 + s, 0x2CD0 + s, 0x2D28 + s);
        o->vx = speed(0x2D80 + s, 0x2DD8 + s);
        o->vy = speed(0x2E30 + s, 0x2E88 + s);
        o->animation = b(0x2EE0 + s);       /* damage_row too: one byte */
        o->scroll_band = b(0x2F38 + s);
        o->hurt_timer = b(0x2F90 + s);
        o->sprite_flip = b(0x2FE8 + s);
        o->start_arg = b(0x3040 + s);       /* the stream's kind $3F of stage 2 below: its entry, where the original kept the offset */
        o->event_id = b(0x3098 + s);
        o->loop_flags = b(0x30F0 + s);
        o->pace = b(0x3148 + s);
        o->hit_status = b(0x31A0 + s);
        o->hit_reaction = b(0x31F8 + s);
        o->hitbox_on = b(0x3250 + s);
        o->health = b(0x32A8 + s);
        o->touch_value = b(0x3300 + s);
        o->touch_hit = b(0x3358 + s);
        o->hit_taken = b(0x33B0 + s);
        o->anim_step = b(0x3408 + s);
        o->anim_timer = b(0x3460 + s);
        for (unsigned n = 0; n < OBJECT_OWN_BYTES; n++)
            o->own.bytes[n] = b(0x34B8 + n * OBJECT_SLOTS + s);
        port_values(o);
        o->hitbox_dx = (int8_t)b(0x3930 + s);
        o->hitbox_half_w = b(0x3988 + s);
        o->hitbox_dy = (int8_t)b(0x39E0 + s);
        o->hitbox_half_h = b(0x3A38 + s);
        o->invuln_timer = b(0x3A90 + s);
        o->saved_attr = b(0x3AE8 + s);
    }
}

static void load_all(void)
{
    load_system();
    load_stage();
    load_player();
    load_camera();
    load_save_file();
    load_player_work();
    load_stage_work();
    load_scroll_work();
    load_channels();
    load_objects();
    load_hud();
}

/* The section's terrain as the stage's start builds it (StageStart: ExpandStageLists, ExpandStageVramRuns), then the screens the stage has
   changed since (g.screen_map, every writer of which sets the terrain's screen too). The kinds' values rewritten since the start
   (terrain_rewrite) are not in the keyframe's memory: they start as the section's record has them. */
static void section_terrain(void)
{
    uint8_t screens[SCREEN_MAP_SIDE][SCREEN_MAP_SIDE];

    memcpy(screens, g.screen_map, sizeof screens);
    terrain_record_load(g.section_index);
    stage_vram_runs_expand();
    for (unsigned r = 0; r < SCREEN_MAP_SIDE; r++)
        for (unsigned c = 0; c < SCREEN_MAP_SIDE; c++)
            if (screens[r][c] != g.screen_map[r][c]) {
                terrain_screen_set(r, c, screens[r][c]);
                g.screen_map[r][c] = screens[r][c];
            }
}

#define KIND_COPIES 3                       /* a list channel that steps a copy list (system/stage_channels.c) */
#define STREAM_RECORD_BYTES 10u

/* The places the port holds as an index where the original held an address: the object stream's (the record's index in its section)
   and each copy list channel's (the step's number). A place with no index to go to ends the run, naming it. */
/* The index of the record at the original's stream place `at` in section `s`, or -1 when the place is not one of its records. */
static long record_in(unsigned s, unsigned at)
{
    uint16_t first = stream_section_address(s);

    if (first == 0xFFFFu || at < first || (at - first) % STREAM_RECORD_BYTES != 0 || (at - first) / STREAM_RECORD_BYTES >= stream_section(s).count)
        return -1;
    return (long)((at - first) / STREAM_RECORD_BYTES);
}

static void port_places(void)
{
    unsigned at = g.level_stream, section = g.section_entry;
    long index = record_in(section, at);

    /* a section with no stream: its place is never read. Else the place is in the entry's section, or, where the stage has changed its
       section and not yet its stream (a section change's keyframe), in another of the stage's sections: the one it is a record of */
    if (stream_section_address(section) == 0xFFFFu) {
        index = 0;
    } else {
        for (unsigned s = 0; index < 0 && s < stream_section_count(); s++)
            if ((index = record_in(s, at)) >= 0)
                section = s;
        if (index < 0) {
            fprintf(stderr, "rondo: keyframe: the stream's place $%04X is no record of the stage's sections\n", at);
            exit(1);
        }
    }
    if (section != g.section_entry) {
        uint8_t axis = g.level_axis;
        uint8_t flags[sizeof g.event_flags];

        memcpy(flags, g.event_flags, sizeof flags);
        object_stream_section(section);     /* the stream stays on the section it walks */
        g.level_axis = axis;
        memcpy(g.event_flags, flags, sizeof flags);
    }
    g.level_stream = (uint16_t)index;
    for (unsigned c = 0; c < LIST_CHANNELS; c++) {
        ListChannel *ch = &g.list_channels[c];
        unsigned step;

        if (ch->kind != KIND_COPIES || ch->place == 0)    /* place 0: the list not loaded yet (its first run loads it) */
            continue;
        if (!system_copy_step_at(ch->list, ch->word, &step)) {
            fprintf(stderr, "rondo: keyframe: list channel %u's place $%04X is no step of copy list %02X\n", c, ch->word, ch->list);
            exit(1);
        }
        ch->word = (uint16_t)step;
    }
}

void dev_keyframe_apply(uint32_t frame)
{
    const char *path = getenv("RONDO_TRACE_KEYS");
    char magic[sizeof MAGIC - 1];
    uint8_t head[HEAD_BYTES], len[4];
    FILE *f;
    bool found = false;

    if (!path || !*path) {
        fprintf(stderr, "rondo: keyframe: RONDO_TRACE_START needs RONDO_TRACE_KEYS, the run's keyframes (gunzip of keys.gz)\n");
        exit(1);
    }
    if (!(f = fopen(path, "rb")) || fread(magic, 1, sizeof magic, f) != sizeof magic || memcmp(magic, MAGIC, sizeof magic) != 0) {
        fprintf(stderr, "rondo: keyframe: %s is not a run's keyframes\n", path);
        exit(1);
    }
    while (!found && fread(head, 1, sizeof head, f) == sizeof head) {
        uint32_t at = (uint32_t)head[0] | (uint32_t)head[1] << 8 | (uint32_t)head[2] << 16 | (uint32_t)head[3] << 24;
        uint32_t backup;

        if (fread(ram, 1, sizeof ram, f) != sizeof ram || fread(len, 1, sizeof len, f) != sizeof len)
            break;
        backup = (uint32_t)len[0] | (uint32_t)len[1] << 8 | (uint32_t)len[2] << 16 | (uint32_t)len[3] << 24;
        if (fseek(f, (long)backup, SEEK_CUR) != 0)
            break;
        found = at == frame;
    }
    fclose(f);
    if (!found) {
        fprintf(stderr, "rondo: keyframe: no keyframe at logic frame %u in %s (runs.py keys lists them)\n", (unsigned)frame, path);
        exit(1);
    }
    load_all();
    /* The port's own state that is not the original's memory: which overlay's code the frame runs, and the stage's scenes, tables
       and bindings. In the stage's modes it is the stage's (StageLoad, which needs no frames here); the load's own writes to g are
       then taken from the keyframe again. Other modes' scenes are not set up: their keyframes start with what the boot left. */
    if (g.game_mode >= MODE_STAGE && g.game_mode <= MODE_GAME_OVER) {
        map_shape_set(MAP_SHAPE_BOARD);     /* a stage's picture: the 64 x 64 map (ex_scrsiz(5)), where the boot leaves the title's */
        (void)scene_load(SCENE_COMMON);     /* as ModeStageLoad loads it before the stage */
        g.character_loaded = 0xFF;          /* and the character's scene, which the boot has not loaded */
        (void)stage_load();
        load_all();
        if (!(g.game_mode == MODE_STAGE && g.game_sub_mode == 0)) {
            section_terrain();              /* past the stage's start (StageStart), which builds it in its first frame */
            object_stream_section(g.section_entry);     /* the stream's section, as StageStart sets the objects up */
            load_all();
            port_places();
        }
    } else {
        fprintf(stderr, "rondo: keyframe: mode %02X: its scenes are not set up from a keyframe (start at a stage's keyframe)\n",
                g.game_mode);
    }
    display_set((b(0x3F30) & 0xC0) != 0);   /* the display as the keyframe's picture had it: VdcCrShadow's layer and sprite bits */
    pad_override(0, b(0x2228), 0);          /* the pad as the BIOS's last read left it (BiosPadState): the new presses are against it */
    fprintf(stderr, "rondo: keyframe: logic frame %u: mode %02X sub-mode %02X, stage %02X, character %u\n", (unsigned)frame, g.game_mode,
            g.game_sub_mode, b(0x2081), g.character);
}
