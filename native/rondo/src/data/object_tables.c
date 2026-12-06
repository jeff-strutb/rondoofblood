/*
 * object_tables.c: the readers of the object core's tables (object_tables.h), over the tables as the game holds them (object_data.h,
 * written by tools/tablegen from the disc: one ObjectData for each copy of the objects' overlay, one ObjectStage1Data for the
 * kinds only stage 1 has and one ObjectKernelData). Each indexes as the original's code did: an index in a byte where it took one,
 * so a reader gives what the original read for every index the game can pass. A table the generator is written for a narrower set of
 * indexes (tools/tablegen/gen_object.c says each) stops with a message on an index outside it.

 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data_internal.h"
#include "data/object_data.h"
#include "data/object_tables.h"
#include "system/dev_state.h"

static ObjectOverlay selected_overlay;
STATE_KEEP(selected_overlay);

static const ObjectData *const overlay_data[OBJECT_OVERLAYS] = {
    [OVERLAY_SECTOR_0259] = &object_data_0259, [OVERLAY_SECTOR_0519] = &object_data_0519, [OVERLAY_SECTOR_07D9] = &object_data_07D9,
    [OVERLAY_SECTOR_0D59] = &object_data_0D59, [OVERLAY_SECTOR_0BF9] = &object_data_0BF9, [OVERLAY_SECTOR_0A99] = &object_data_0A99,
    [OVERLAY_SECTOR_0939] = &object_data_0939, [OVERLAY_SECTOR_0EB9] = &object_data_0EB9, [OVERLAY_SECTOR_1019] = &object_data_1019,
    [OVERLAY_SECTOR_1179] = &object_data_1179, [OVERLAY_SECTOR_12D9] = &object_data_12D9, [OVERLAY_SECTOR_1619] = &object_data_1619,
    [OVERLAY_SECTOR_18D9] = &object_data_18D9, [OVERLAY_SECTOR_05C9] = &object_data_05C9, [OVERLAY_SECTOR_0729] = &object_data_0729,
    [OVERLAY_SECTOR_0889] = &object_data_0889, [OVERLAY_SECTOR_09E9] = &object_data_09E9, [OVERLAY_SECTOR_0B49] = &object_data_0B49,
    [OVERLAY_SECTOR_0CA9] = &object_data_0CA9, [OVERLAY_SECTOR_0E09] = &object_data_0E09, [OVERLAY_SECTOR_0F69] = &object_data_0F69,
    [OVERLAY_SECTOR_10C9] = &object_data_10C9, [OVERLAY_SECTOR_13F9] = &object_data_13F9, [OVERLAY_SECTOR_16C9] = &object_data_16C9,
};

void object_tables_overlay(ObjectOverlay overlay)
{
    selected_overlay = overlay;
}

/* A table read the generator has no entry for: an index the game does not give (tools/tablegen/gen_object.c names the domain). */
static void outside(const char *what, unsigned index)
{
    fprintf(stderr, "rondo: the object tables of overlay %d have no %s %u\n", (int)selected_overlay, what, index);
    exit(1);
}

static unsigned below(unsigned index, unsigned count, const char *what)
{
    if (index >= count)
        outside(what, index);
    return index;
}

static const ObjectData *data_of(ObjectOverlay overlay)
{
    if ((unsigned)overlay >= OBJECT_OVERLAYS)
        outside("overlay", (unsigned)overlay);
    return overlay_data[overlay];
}

static const ObjectData *selected(void)
{
    return data_of(selected_overlay);
}

/* ---- LoadObjectRecord (0047:0E6) ---- */
/* The stage overlay's table of words by the kind less one, doubled in a byte (so in seven bits), each pointing to the kind's twelve bytes:
   the generator unpacked them. The table has the entries its records' places show (gen_object.c record_count). */
ObjectRecord object_record(unsigned kind)
{
    const ObjectData *d = selected();
    unsigned entry = (kind - 1u) & 0x7Fu;

    if (entry >= d->record_count)
        outside("record for kind", (unsigned)kind);
    return d->records[entry];
}

/* ---- what a hit does ---- */
uint8_t hit_damage(ObjectOverlay overlay, uint8_t row, uint8_t hit)
{
    return data_of(overlay)->hit_damage[(uint8_t)((uint8_t)(row << 4) + hit)];
}

uint8_t hit_invulnerable_frames(ObjectOverlay overlay, uint8_t hit)
{
    return data_of(overlay)->hit_invulnerable_frames[hit];
}

uint8_t hit_hurt_frames(ObjectOverlay overlay, uint8_t hit)
{
    return data_of(overlay)->hit_hurt_frames[hit];
}

/* The death-sound bits: object_hit passes (hit_status >> 3) & 3. */
uint8_t hit_sound_command(ObjectOverlay overlay, uint8_t bits)
{
    return data_of(overlay)->hit_sound_commands[below(bits, 4, "death sound")];
}

/* Two bytes by (kind less $20) doubled in a byte: a word by the kind less $20 in seven bits. */
uint16_t kind_score(ObjectOverlay overlay, uint8_t kind)
{
    const ObjectData *d = data_of(overlay);
    unsigned index = (uint8_t)(kind - 0x20u) & 0x7Fu;

    /* a kind past the table has health bit 7 and cannot be killed by a hit, so never scores (gen_object.c score_domain_check) */
    if (index >= d->kind_score_count)
        outside("score for kind", (unsigned)kind);
    return d->kind_scores[index];
}

/* The hit-reaction bits 5 to 7, not 0, less one (play_hit_sound). */
uint8_t hit_play_sound_command(ObjectOverlay overlay, uint8_t index)
{
    return data_of(overlay)->hit_play_sound_commands[below(index, OBJECT_PLAY_SOUNDS, "hit sound")];
}

/* The hit-reaction bits 2 to 4, not 0, less one (drop_item_when_hit), and that row times 16 plus the player-distance nibble. */
uint8_t drop_chance_limit(ObjectOverlay overlay, uint8_t index)
{
    return data_of(overlay)->drop_chance_limits[below(index, OBJECT_DROP_ROWS, "drop row")];
}

uint8_t drop_item_kind(ObjectOverlay overlay, uint8_t index)
{
    return data_of(overlay)->drop_item_kinds[below(index, OBJECT_DROP_ITEMS, "drop item")];
}

/* ---- the object loop ---- */
uint8_t loop_cue_script(ObjectOverlay overlay, uint8_t index)
{
    return data_of(overlay)->cue_scripts[below(index, OBJECT_CUES, "cue")];
}

uint8_t loop_slow_skip(ObjectOverlay overlay, unsigned mode, uint8_t index)
{
    return data_of(overlay)->slow_skips[mode == 2 ? 1 : 0][below(index, OBJECT_SLOW_SKIPS, "slow skip")];
}

/* ---- the stage overlay's hit handlers (HitTestObject) ---- */
HitHandlerKind hit_handler_kind(uint8_t hit_kind)
{
    if (hit_kind == 0 || hit_kind > OBJECT_HIT_HANDLER_KINDS)
        return HIT_HANDLER_NONE;
    return selected()->hit_handlers[hit_kind - 1u];
}

/* ---- stage 1's kinds of the overlay at sector 025B ---- */
void kind21_place(uint8_t start_arg, uint8_t *frame, uint8_t *y_in_screen)
{
    *frame = object_stage1_data.kind21_frames[start_arg];
    *y_in_screen = object_stage1_data.kind21_y_lows[start_arg];
}

/* A list a start argument or entry reaches that the tables have none for: one the game does not give (gen_object.c). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list)
        outside(what, index);
    return list;
}

FrameList kind22_list(unsigned entry)
{
    return present(entry < OBJECT_KIND22_LISTS ? object_stage1_data.kind22_lists[entry] : 0, "kind $22 list", entry);
}

FrameList kind23_list(unsigned start_arg)
{
    return present(start_arg < OBJECT_KIND23_LISTS ? object_stage1_data.kind23_lists[start_arg] : 0, "kind $23 list", start_arg);
}

FrameList kind25_list(bool slow)
{
    return object_stage1_data.kind25_lists[slow ? 1 : 0];
}

/* ---- the stage overlay's spawn rows (SpawnStageObject, 024F:3B0) ---- */
StageSpawnRow stage_spawn_row(unsigned row)
{
    return selected()->spawn_rows[row % OBJECT_SPAWN_ROWS];
}

/* ---- stage 1's sequence object (kind $20) ---- */
int16_t sequence_scroll_step(unsigned index)
{
    return object_stage1_data.scroll_steps[below(index, OBJECT_SCROLL_STEPS, "scroll step")];
}

/* ---- the stage overlays' small tables the hand-over's routines read ---- */
uint8_t stage_step_table_byte(uint8_t index)
{
    return selected()->step_table[index];
}

uint8_t loaded_frame_by_kind(unsigned bit)
{
    return selected()->frame_by_kind[bit & 1u];
}

/* ---- stage 1's boss (kind $27) ---- */
uint8_t boss_random_script(unsigned pick)
{
    return object_stage1_data.boss_random_scripts[below(pick, 4, "boss script")];
}

uint8_t boss_mark(unsigned index)
{
    return object_stage1_data.boss_marks[below(index, OBJECT_BOSS_MARKS, "boss mark")];
}

uint8_t boss_mark_script(unsigned index)
{
    return object_stage1_data.boss_mark_scripts[below(index, OBJECT_BOSS_MARKS, "boss mark")];
}

FrameList boss_list(BossList which)
{
    return object_stage1_data.boss_lists[below((unsigned)which, OBJECT_BOSS_LISTS, "boss list")];
}

/* ---- kind $28 (025C:5F8): the boss's modes 0 to 8 ---- */
uint8_t kind28_entry(uint8_t mode)
{
    return object_stage1_data.kind28_entries[below(mode, OBJECT_KIND28_MODES, "boss mode")];
}

FrameList kind28_list(unsigned list)
{
    return present(list < OBJECT_KIND28_LISTS ? object_stage1_data.kind28_lists[list] : 0, "kind $28 list", list);
}

/* ---- kinds $2F and $30 (025D:040, 025D:0C0) ---- */
uint8_t kind2f_attribute(uint8_t number)
{
    return object_stage1_data.kind2f_attributes[number];
}

FrameList kind2f_list(void)
{
    return object_stage1_data.kind2f_list;
}

FrameList kind30_list(void)
{
    return object_stage1_data.kind30_list;
}

/* ---- kind $2A, the thrown piece (025C:534) ---- */
Kind2aThrow kind2a_throw(uint8_t number)
{
    return object_stage1_data.kind2a_throws[number];
}

FrameList kind2a_list(void)
{
    return object_stage1_data.kind2a_list;
}

/* ---- the common items ---- */
uint8_t item_heart_sound(unsigned index) { return selected()->item_heart_sound[below(index, 256u, "item byte")]; }
uint8_t item_heart_add(unsigned index) { return selected()->item_heart_add[below(index, 256u, "item byte")]; }
uint8_t item_score_add(unsigned index) { return selected()->item_score_add[below(index, 256u, "item byte")]; }
uint8_t item_change_field(unsigned index) { return selected()->item_change_field[below(index, 256u, "item byte")]; }
uint8_t item_change_kind(unsigned index) { return selected()->item_change_kind[below(index, 256u, "item byte")]; }
int16_t item_change_throw(unsigned facing_left) { return selected()->item_change_throw[below(facing_left, 2u, "item facing")]; }
uint8_t item_frame_by_character(unsigned index) { return selected()->item_frame_by_character[below(index, 256u, "item byte")]; }
uint8_t item_thrown_frame(unsigned index) { return selected()->item_thrown_frame[below(index, 256u, "item byte")]; }
int16_t item_thrown_vx(unsigned row) { return selected()->item_thrown_vx[below(row, 64u, "item row")]; }
int16_t item_thrown_vy(unsigned row) { return selected()->item_thrown_vy[below(row, 64u, "item row")]; }
uint8_t item_pickup_frame(unsigned index) { return selected()->item_pickup_frame[below(index, 256u, "item byte")]; }
uint16_t item_pickup_score(unsigned timer) { return selected()->item_pickup_score[below(timer, 128u, "item timer")]; }

FrameList item_list(ItemList which)
{
    return selected()->item_lists[which == ITEM_LIST_RELEASE ? 0 : 1];
}

/* ---- the stage's tile read: the slope handlers of the attributes $80 to $9B and their tables ---- */
TileHandler tile_handler(uint8_t attribute)
{
    if (attribute < 0x80u || attribute - 0x80u >= OBJECT_TILE_HANDLERS)
        return TILE_HANDLER_NO_HANDLER;
    return selected()->tile_handlers[attribute - 0x80u];
}

#define TILE_TABLE(name, field) \
    int8_t name(uint8_t index) { return selected()->field[index]; }
TILE_TABLE(tile_half_step_a, tile_half_steps_a)
TILE_TABLE(tile_half_step_b, tile_half_steps_b)
TILE_TABLE(tile_step_c, tile_steps_c)
TILE_TABLE(tile_row_a, tile_rows_a)
TILE_TABLE(tile_row_b, tile_rows_b)
TILE_TABLE(tile_step_d, tile_steps_d)
TILE_TABLE(tile_row_c, tile_rows_c)
TILE_TABLE(tile_row_d, tile_rows_d)
TILE_TABLE(tile_row_e, tile_rows_e)
TILE_TABLE(tile_row_offset, tile_row_offsets)

/* ---- the objects the death of an enemy leaves (kinds $9B to $9E): the index is the kind less $9B, doubled in a byte ---- */
uint16_t debris_speed(uint8_t index)
{
    if ((index & 1u) != 0)
        outside("debris index", index);
    return selected()->debris_speeds[below(index >> 1, OBJECT_DEBRIS_KINDS, "debris")];
}

FrameList debris_list(uint8_t index)
{
    if ((index & 1u) != 0)
        outside("debris index", index);
    return selected()->debris_lists[below(index >> 1, OBJECT_DEBRIS_KINDS, "debris")];
}

/* ---- kind $29, the boss's fireball ---- */
FrameList fireball_list(FireballList which)
{
    return object_stage1_data.fireball_lists[below((unsigned)which, OBJECT_FIREBALL_LISTS, "fireball list")];
}

uint8_t fireball_hit_value(unsigned pick)
{
    return object_stage1_data.fireball_hit_values[below(pick, 4, "fireball value")];
}

/* ---- the objects' terrain lookups ---- */
/* The probe is taken in a byte, as the original doubled it; the table has the probes its pointers show (gen_object.c probe_count). */
ObjectProbeColumn object_probe_column(unsigned probe, unsigned column)
{
    const ObjectData *d = selected();

    return d->probes[below((uint8_t)probe, d->probe_count, "probe")][below(column, OBJECT_PROBE_COLUMNS, "probe column")];
}

uint8_t wall_push_pixels(uint8_t depth)
{
    return object_kernel_data.wall_push_pixels[depth];
}

/* ---- the object stream ---- */
StreamSection stream_section(unsigned section)
{
    const ObjectData *d = selected();

    return d->sections[below(section, d->section_count, "stream section")];
}
