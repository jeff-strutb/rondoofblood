/*
 * object_tables.c: the readers of the object core's tables (object_tables.h), over the tables as the game holds them (object_data.h,
 * written by tools/tablegen from the disc: one ObjectData for each stage that has objects (ObjectTablesStage), one ObjectStage1Data for the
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

static ObjectTablesStage selected_stage;
STATE_KEEP(selected_stage);

static const ObjectData *const stage_data[OBJECT_TABLES_STAGES] = {
    [OBJECT_TABLES_STAGE1] = &object_data_stage1, [OBJECT_TABLES_STAGE2] = &object_data_stage2, [OBJECT_TABLES_STAGE4] = &object_data_stage4,
    [OBJECT_TABLES_STAGE8] = &object_data_stage8, [OBJECT_TABLES_STAGE7] = &object_data_stage7, [OBJECT_TABLES_STAGE6] = &object_data_stage6,
    [OBJECT_TABLES_STAGE5] = &object_data_stage5, [OBJECT_TABLES_STAGE9] = &object_data_stage9, [OBJECT_TABLES_STAGE10] = &object_data_stage10,
    [OBJECT_TABLES_STAGE11] = &object_data_stage11, [OBJECT_TABLES_STAGE12] = &object_data_stage12, [OBJECT_TABLES_STAGE14] = &object_data_stage14,
    [OBJECT_TABLES_STAGE16] = &object_data_stage16, [OBJECT_TABLES_STAGE2S] = &object_data_stage2s, [OBJECT_TABLES_STAGE3S] = &object_data_stage3s,
    [OBJECT_TABLES_STAGE4S] = &object_data_stage4s, [OBJECT_TABLES_STAGE5S] = &object_data_stage5s, [OBJECT_TABLES_STAGE6S] = &object_data_stage6s,
    [OBJECT_TABLES_STAGE7S] = &object_data_stage7s, [OBJECT_TABLES_STAGE8S] = &object_data_stage8s, [OBJECT_TABLES_STAGE9S] = &object_data_stage9s,
    [OBJECT_TABLES_STAGE10S] = &object_data_stage10s, [OBJECT_TABLES_STAGE12S] = &object_data_stage12s, [OBJECT_TABLES_STAGE14S] = &object_data_stage14s,
};

void object_tables_select(ObjectTablesStage stage)
{
    selected_stage = stage;
}

const char *object_tables_stage_name(ObjectTablesStage stage)
{
    static const char *const names[OBJECT_TABLES_STAGES] = {
        [OBJECT_TABLES_STAGE1] = "stage 1", [OBJECT_TABLES_STAGE2] = "stage 2", [OBJECT_TABLES_STAGE4] = "stage 4",
        [OBJECT_TABLES_STAGE8] = "stage 8", [OBJECT_TABLES_STAGE7] = "stage 7", [OBJECT_TABLES_STAGE6] = "stage 6",
        [OBJECT_TABLES_STAGE5] = "stage 5", [OBJECT_TABLES_STAGE9] = "stage 9", [OBJECT_TABLES_STAGE10] = "stage 10",
        [OBJECT_TABLES_STAGE11] = "stage 11", [OBJECT_TABLES_STAGE12] = "stage 12", [OBJECT_TABLES_STAGE14] = "stage 14",
        [OBJECT_TABLES_STAGE16] = "stage 16", [OBJECT_TABLES_STAGE2S] = "stage 2 secret", [OBJECT_TABLES_STAGE3S] = "stage 3 secret",
        [OBJECT_TABLES_STAGE4S] = "stage 4 secret", [OBJECT_TABLES_STAGE5S] = "stage 5 secret", [OBJECT_TABLES_STAGE6S] = "stage 6 secret",
        [OBJECT_TABLES_STAGE7S] = "stage 7 secret", [OBJECT_TABLES_STAGE8S] = "stage 8 secret", [OBJECT_TABLES_STAGE9S] = "stage 9 secret",
        [OBJECT_TABLES_STAGE10S] = "stage 10 secret", [OBJECT_TABLES_STAGE12S] = "stage 12 secret", [OBJECT_TABLES_STAGE14S] = "stage 14 secret",
    };

    return (unsigned)stage < OBJECT_TABLES_STAGES ? names[stage] : "an unknown stage";
}

/* A table read the generator has no entry for: an index the game does not give (tools/tablegen/gen_object.c names the domain). */
static void outside(const char *what, unsigned index)
{
    fprintf(stderr, "rondo: the object tables of %s have no %s %u\n", object_tables_stage_name(selected_stage), what, index);
    exit(1);
}

static unsigned below(unsigned index, unsigned count, const char *what)
{
    if (index >= count)
        outside(what, index);
    return index;
}

static const ObjectData *data_of(ObjectTablesStage stage)
{
    if ((unsigned)stage >= OBJECT_TABLES_STAGES)
        outside("stage", (unsigned)stage);
    return stage_data[stage];
}

static const ObjectData *selected(void)
{
    return data_of(selected_stage);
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
uint8_t hit_damage(ObjectTablesStage stage, uint8_t row, uint8_t hit)
{
    const ObjectData *d = data_of(stage);

    return d->hit_damage[below((uint8_t)((uint8_t)(row << 4) + hit), d->hit_damage_count, "hit damage")];
}

uint8_t hit_invulnerable_frames(ObjectTablesStage stage, uint8_t hit)
{
    return data_of(stage)->hit_invulnerable_frames[below(hit, OBJECT_HIT_FRAMES, "hit")];
}

uint8_t hit_hurt_frames(ObjectTablesStage stage, uint8_t hit)
{
    return data_of(stage)->hit_hurt_frames[below(hit, OBJECT_HIT_FRAMES, "hit")];
}

/* The death-sound bits: object_hit passes (hit_status >> 3) & 3. */
uint8_t hit_sound_command(ObjectTablesStage stage, uint8_t bits)
{
    return data_of(stage)->hit_sound_commands[below(bits, 4, "death sound")];
}

/* Two bytes by (kind less $20) doubled in a byte: a word by the kind less $20 in seven bits. */
uint16_t kind_score(ObjectTablesStage stage, uint8_t kind)
{
    const ObjectData *d = data_of(stage);
    unsigned index = (uint8_t)(kind - 0x20u) & 0x7Fu;

    /* a kind past the table has health bit 7 and cannot be killed by a hit, so never scores (gen_object.c score_domain_check) */
    if (index >= d->kind_score_count)
        outside("score for kind", (unsigned)kind);
    return d->kind_scores[index];
}

/* The hit-reaction bits 5 to 7, not 0, less one (play_hit_sound). */
uint8_t hit_play_sound_command(ObjectTablesStage stage, uint8_t index)
{
    return data_of(stage)->hit_play_sound_commands[below(index, OBJECT_PLAY_SOUNDS, "hit sound")];
}

/* The hit-reaction bits 2 to 4, not 0, less one (drop_item_when_hit), and that row times 16 plus the player-distance nibble. */
uint8_t drop_chance_limit(ObjectTablesStage stage, uint8_t index)
{
    return data_of(stage)->drop_chance_limits[below(index, OBJECT_DROP_ROWS, "drop row")];
}

uint8_t drop_item_kind(ObjectTablesStage stage, uint8_t index)
{
    const ObjectData *d = data_of(stage);

    return d->drop_item_kinds[below(index, d->drop_item_count, "drop item")];
}

/* ---- the object loop ---- */
uint8_t loop_cue_script(ObjectTablesStage stage, uint8_t index)
{
    return data_of(stage)->cue_scripts[below(index, OBJECT_CUES, "cue")];
}

uint8_t loop_slow_skip(ObjectTablesStage stage, unsigned mode, uint8_t index)
{
    return data_of(stage)->slow_skips[mode == 2 ? 1 : 0][below(index, OBJECT_SLOW_SKIPS, "slow skip")];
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
    *frame = object_stage1_data.kind21_frames[below(start_arg, OBJECT_KIND21_PLACES, "kind $21 place")];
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

/* ---- stage 1's sequence object (kind $20) ---- */
int16_t sequence_scroll_step(unsigned index)
{
    return object_stage1_data.scroll_steps[below(index, OBJECT_SCROLL_STEPS, "scroll step")];
}

/* ---- the stage overlays' small tables the hand-over's routines read ---- */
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
    return object_stage1_data.kind2f_attributes[below(number, OBJECT_KIND2F_ATTRIBUTES, "kind $2F piece")];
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
    return object_stage1_data.kind2a_throws[below(number, OBJECT_KIND2A_THROWS, "kind $2A piece")];
}

FrameList kind2a_list(void)
{
    return object_stage1_data.kind2a_list;
}

/* ---- the common items ---- */
uint8_t item_heart_sound(unsigned index) { return selected()->item_heart_sound[below(index, OBJECT_ITEM_HEARTS, "item heart")]; }
uint8_t item_heart_add(unsigned index) { return selected()->item_heart_add[below(index, OBJECT_ITEM_HEARTS, "item heart")]; }
uint8_t item_score_add(unsigned index) { return selected()->item_score_add[below(index, OBJECT_ITEM_SCORES, "item score")]; }
uint8_t item_change_field(unsigned index) { return selected()->item_change_field[below(index, OBJECT_ITEM_CHANGE_FIELDS, "item change")]; }
uint8_t item_change_kind(unsigned index) { return selected()->item_change_kind[below(index, OBJECT_ITEM_CHANGE_KINDS, "item in hand")]; }
int16_t item_change_throw(unsigned facing_left) { return selected()->item_change_throw[below(facing_left, 2u, "item facing")]; }
uint8_t item_frame_by_character(unsigned index)
{
    return selected()->item_frame_by_character[below(index, OBJECT_ITEM_KIND_FRAMES, "item frame")];
}
uint8_t item_thrown_frame(unsigned index) { return selected()->item_thrown_frame[below(index, OBJECT_ITEM_THROWN_FRAMES, "item number")]; }

/* A row of four bytes. Row 8 is read past the table's end: the original's stage 6 secret pieces pick row (random & 7) + facing
   (object/stage6s_kinds.c), so the ninth row is the two words that follow the table (reference 051A:12E StartThrownItem reads on). */
int16_t item_thrown_vx(unsigned row)
{
    if (row == OBJECT_ITEM_THROWN_ROWS)
        return selected()->item_thrown_vx_past;
    return selected()->item_thrown_vx[below(row, OBJECT_ITEM_THROWN_ROWS, "item row")];
}

int16_t item_thrown_vy(unsigned row)
{
    if (row == OBJECT_ITEM_THROWN_ROWS)
        return selected()->item_thrown_vy_past;
    return selected()->item_thrown_vy[below(row, OBJECT_ITEM_THROWN_ROWS, "item row")];
}
uint8_t item_pickup_frame(unsigned index) { return selected()->item_pickup_frame[below(index, OBJECT_ITEM_PICKUPS, "item marker")]; }
uint16_t item_pickup_score(unsigned timer) { return selected()->item_pickup_score[below(timer, OBJECT_ITEM_PICKUPS, "item timer")]; }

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

/* Each table's own bytes (data/object_data.h gives each count); an index past them stops. */
#define TILE_TABLE(name, field, count) \
    int8_t name(uint8_t index) { return selected()->field[below(index, count, #name)]; }
TILE_TABLE(tile_half_step_b, tile_half_steps_b, OBJECT_TILE_HALF_STEPS)
TILE_TABLE(tile_step_c, tile_steps_c, OBJECT_TILE_STEPS)
TILE_TABLE(tile_row_a, tile_rows_a, OBJECT_TILE_ROWS)
TILE_TABLE(tile_row_b, tile_rows_b, OBJECT_TILE_ROWS)
TILE_TABLE(tile_step_d, tile_steps_d, OBJECT_TILE_STEPS)
TILE_TABLE(tile_row_c, tile_rows_c, OBJECT_TILE_ROWS)
TILE_TABLE(tile_row_d, tile_rows_d, OBJECT_TILE_ROWS)
TILE_TABLE(tile_row_offset, tile_row_offsets, OBJECT_TILE_STEPS)

/* The pairs of the tiles $87 to $8A: the caller's index is the pair's byte from the table's operand ($97DD in stage 2's overlay),
   and the pairs start 8 bytes on (the tile less $83, doubled, is 8 for tile $87): the index 8 to 15 is the table's entry 0 to 7. */
int8_t tile_half_step_a(uint8_t index)
{
    if (index < OBJECT_TILE_HALF_STEPS_A_FROM)
        outside("tile_half_step_a index", index);
    return selected()->tile_half_steps_a[below(index - OBJECT_TILE_HALF_STEPS_A_FROM, OBJECT_TILE_HALF_STEPS, "tile_half_step_a index")];
}

/* Seven rows of eight are the table's own bytes; the eighth row (index 56 to 63) lies where the offsets table begins, so it is that
   table's eight bytes (tools/tablegen/gen_object.c checks they are equal in every copy). */
int8_t tile_row_e(uint8_t index)
{
    const ObjectData *d = selected();

    if (index >= OBJECT_TILE_ROWS_E)
        return d->tile_row_offsets[below(index - OBJECT_TILE_ROWS_E, OBJECT_TILE_STEPS, "tile_row_e index")];
    return d->tile_rows_e[index];
}

/* ---- the objects the death of an enemy leaves (kinds $9B to $9E): the index is the kind less $9B ---- */
uint16_t debris_speed(uint8_t index)
{
    return selected()->debris_speeds[below(index, OBJECT_DEBRIS_KINDS, "debris")];
}

FrameList debris_list(uint8_t index)
{
    return selected()->debris_lists[below(index, OBJECT_DEBRIS_KINDS, "debris")];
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
    return object_kernel_data.wall_push_pixels[below(depth, OBJECT_WALL_PUSH_PIXELS, "wall depth")];
}

/* ---- the object stream ---- */
StreamSection stream_section(unsigned section)
{
    const ObjectData *d = selected();

    return d->sections[below(section, d->section_count, "stream section")];
}
