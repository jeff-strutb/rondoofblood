/*
 * object_tables.c: the readers of the object core's tables (object_tables.h), over the tables as the game holds them (object_data.h,
 * written by tools/tablegen from the disc: one ObjectData for each stage that has objects (ObjectTablesStage), one ObjectStage1Data for the
 * kinds only stage 1 has and one ObjectKernelData). Each indexes as the original's code did: an index in a byte where it took one,
 * so a reader gives what the original read for every index the game can pass. A table the generator is written for a narrower set of
 * indexes (tools/tablegen/gen_object.c says each) takes an index outside it as a fault (system/fault.h) and reads its first entry.

 */
#include "data/data_internal.h"
#include "data/object_data.h"
#include "data/object_tables.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "world/place.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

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

static const ObjectData *data_of(ObjectTablesStage stage)
{
    return stage_data[fault_index("data_of", "stage", (unsigned)stage, OBJECT_TABLES_STAGES)];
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

    entry = fault_index("object_record", "kind less 1", entry, d->record_count);
    return d->records[entry];
}

/* ---- what a hit does ---- */
uint8_t hit_damage(ObjectTablesStage stage, uint8_t row, uint8_t hit)
{
    const ObjectData *d = data_of(stage);

    return d->hit_damage[fault_index("hit_damage", "hit damage", (uint8_t)((uint8_t)(row << 4) + hit), d->hit_damage_count)];
}

uint8_t hit_invulnerable_frames(ObjectTablesStage stage, uint8_t hit)
{
    return data_of(stage)->hit_invulnerable_frames[fault_index("hit_invulnerable_frames", "hit", hit, OBJECT_HIT_FRAMES)];
}

uint8_t hit_hurt_frames(ObjectTablesStage stage, uint8_t hit)
{
    return data_of(stage)->hit_hurt_frames[fault_index("hit_hurt_frames", "hit", hit, OBJECT_HIT_FRAMES)];
}

/* The death-sound bits: object_hit passes (hit_status >> 3) & 3. */
uint8_t hit_sound_command(ObjectTablesStage stage, uint8_t bits)
{
    return data_of(stage)->hit_sound_commands[fault_index("hit_sound_command", "death sound", bits, 4)];
}

/* Two bytes by (kind less $20) doubled in a byte: a word by the kind less $20 in seven bits. */
uint16_t kind_score(ObjectTablesStage stage, uint8_t kind)
{
    const ObjectData *d = data_of(stage);
    unsigned index = (uint8_t)(kind - 0x20u) & 0x7Fu;

    /* a kind past the table has health bit 7 and cannot be killed by a hit, so never scores (gen_object.c score_domain_check) */
    index = fault_index("kind_score", "kind less $20", index, d->kind_score_count);
    return d->kind_scores[index];
}

/* The hit-reaction bits 5 to 7, not 0, less one (play_hit_sound). */
uint8_t hit_play_sound_command(ObjectTablesStage stage, uint8_t index)
{
    return data_of(stage)->hit_play_sound_commands[fault_index("hit_play_sound_command", "hit sound", index, OBJECT_PLAY_SOUNDS)];
}

/* The hit-reaction bits 2 to 4, not 0, less one (drop_item_when_hit), and that row times 16 plus the player-distance nibble. */
uint8_t drop_chance_limit(ObjectTablesStage stage, uint8_t index)
{
    return data_of(stage)->drop_chance_limits[fault_index("drop_chance_limit", "drop row", index, OBJECT_DROP_ROWS)];
}

uint8_t drop_item_kind(ObjectTablesStage stage, uint8_t index)
{
    const ObjectData *d = data_of(stage);

    return d->drop_item_kinds[fault_index("drop_item_kind", "drop item", index, d->drop_item_count)];
}

/* ---- the object loop ---- */
uint8_t loop_cue_script(ObjectTablesStage stage, uint8_t index)
{
    return data_of(stage)->cue_scripts[fault_index("loop_cue_script", "cue", index, OBJECT_CUES)];
}

uint8_t loop_slow_skip(ObjectTablesStage stage, unsigned mode, uint8_t index)
{
    return data_of(stage)->slow_skips[mode == 2 ? 1 : 0][fault_index("loop_slow_skip", "slow skip", index, OBJECT_SLOW_SKIPS)];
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
    *frame = object_stage1_data.kind21_frames[fault_index("kind21_place", "kind $21 place", start_arg, OBJECT_KIND21_PLACES)];
    *y_in_screen = object_stage1_data.kind21_y_lows[start_arg];
}

FrameList kind22_list(unsigned entry)
{
    FrameList found = entry < OBJECT_KIND22_LISTS ? object_stage1_data.kind22_lists[entry] : 0;

    if (!found) {
        fault("kind22_list", "kind $22 list", entry, OBJECT_KIND22_LISTS);
        found = no_list;
    }
    return found;
}

FrameList kind23_list(unsigned start_arg)
{
    FrameList found = start_arg < OBJECT_KIND23_LISTS ? object_stage1_data.kind23_lists[start_arg] : 0;

    if (!found) {
        fault("kind23_list", "kind $23 list", start_arg, OBJECT_KIND23_LISTS);
        found = no_list;
    }
    return found;
}

FrameList kind25_list(bool slow)
{
    return object_stage1_data.kind25_lists[slow ? 1 : 0];
}

/* ---- stage 1's sequence object (kind $20) ---- */
int16_t sequence_scroll_step(unsigned index)
{
    return object_stage1_data.scroll_steps[fault_index("sequence_scroll_step", "scroll step", index, OBJECT_SCROLL_STEPS)];
}

/* ---- the stage overlays' small tables the hand-over's routines read ---- */
/* ---- stage 1's boss (kind $27) ---- */
uint8_t boss_random_script(unsigned pick)
{
    return object_stage1_data.boss_random_scripts[fault_index("boss_random_script", "boss script", pick, 4)];
}

uint8_t boss_mark(unsigned index)
{
    return object_stage1_data.boss_marks[fault_index("boss_mark", "boss mark", index, OBJECT_BOSS_MARKS)];
}

uint8_t boss_mark_script(unsigned index)
{
    return object_stage1_data.boss_mark_scripts[fault_index("boss_mark_script", "boss mark", index, OBJECT_BOSS_MARKS)];
}

FrameList boss_list(BossList which)
{
    return object_stage1_data.boss_lists[fault_index("boss_list", "boss list", (unsigned)which, OBJECT_BOSS_LISTS)];
}

/* ---- kind $28 (025C:5F8): the boss's modes 0 to 8 ---- */
uint8_t kind28_entry(uint8_t mode)
{
    return object_stage1_data.kind28_entries[fault_index("kind28_entry", "boss mode", mode, OBJECT_KIND28_MODES)];
}

FrameList kind28_list(unsigned list)
{
    FrameList found = list < OBJECT_KIND28_LISTS ? object_stage1_data.kind28_lists[list] : 0;

    if (!found) {
        fault("kind28_list", "kind $28 list", list, OBJECT_KIND28_LISTS);
        found = no_list;
    }
    return found;
}

/* ---- kinds $2F and $30 (025D:040, 025D:0C0) ---- */
uint8_t kind2f_attribute(uint8_t number)
{
    return object_stage1_data.kind2f_attributes[fault_index("kind2f_attribute", "kind $2F piece", number, OBJECT_KIND2F_ATTRIBUTES)];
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
    return object_stage1_data.kind2a_throws[fault_index("kind2a_throw", "kind $2A piece", number, OBJECT_KIND2A_THROWS)];
}

FrameList kind2a_list(void)
{
    return object_stage1_data.kind2a_list;
}

/* ---- the common items ---- */
uint8_t item_heart_sound(unsigned index) { return selected()->item_heart_sound[fault_index("item_heart_sound", "item heart", index, OBJECT_ITEM_HEARTS)]; }
uint8_t item_heart_add(unsigned index) { return selected()->item_heart_add[fault_index("item_heart_add", "item heart", index, OBJECT_ITEM_HEARTS)]; }
uint8_t item_score_add(unsigned index) { return selected()->item_score_add[fault_index("item_score_add", "item score", index, OBJECT_ITEM_SCORES)]; }
uint8_t item_change_field(unsigned index) { return selected()->item_change_field[fault_index("item_change_field", "item change", index, OBJECT_ITEM_CHANGE_FIELDS)]; }
uint8_t item_change_kind(unsigned index) { return selected()->item_change_kind[fault_index("item_change_kind", "item in hand", index, OBJECT_ITEM_CHANGE_KINDS)]; }
int16_t item_change_throw(unsigned facing_left) { return selected()->item_change_throw[fault_index("item_change_throw", "item facing", facing_left, 2u)]; }
uint8_t item_frame_by_character(unsigned index)
{
    return selected()->item_frame_by_character[fault_index("item_frame_by_character", "item frame", index, OBJECT_ITEM_KIND_FRAMES)];
}
uint8_t item_thrown_frame(unsigned index) { return selected()->item_thrown_frame[fault_index("item_thrown_frame", "item number", index, OBJECT_ITEM_THROWN_FRAMES)]; }

/* A row of four bytes. Row 8 is read past the table's end: the original's stage 6 secret pieces pick row (random & 7) + facing
   (object/stage6s_kinds.c), so the ninth row is the two words that follow the table (reference 051A:12E StartThrownItem reads on). */
int16_t item_thrown_vx(unsigned row)
{
    if (row == OBJECT_ITEM_THROWN_ROWS)
        return selected()->item_thrown_vx_past;
    return selected()->item_thrown_vx[fault_index("item_thrown_vx", "item row", row, OBJECT_ITEM_THROWN_ROWS)];
}

int16_t item_thrown_vy(unsigned row)
{
    if (row == OBJECT_ITEM_THROWN_ROWS)
        return selected()->item_thrown_vy_past;
    return selected()->item_thrown_vy[fault_index("item_thrown_vy", "item row", row, OBJECT_ITEM_THROWN_ROWS)];
}
uint8_t item_pickup_frame(unsigned index) { return selected()->item_pickup_frame[fault_index("item_pickup_frame", "item marker", index, OBJECT_ITEM_PICKUPS)]; }
uint16_t item_pickup_score(unsigned timer) { return selected()->item_pickup_score[fault_index("item_pickup_score", "item timer", timer, OBJECT_ITEM_PICKUPS)]; }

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

/* Each table's own bytes (data/object_data.h gives each count); an index past them is a fault, and the first byte. */
#define TILE_TABLE(name, field, count) \
    int8_t name(uint8_t index) { return selected()->field[fault_index(#name, "index", index, count)]; }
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
    return selected()->tile_half_steps_a[fault_index("tile_half_step_a", "index less 8", (unsigned)index - OBJECT_TILE_HALF_STEPS_A_FROM,
                                                     OBJECT_TILE_HALF_STEPS)];
}

/* Seven rows of eight are the table's own bytes; the eighth row (index 56 to 63) lies where the offsets table begins, so it is that
   table's eight bytes (tools/tablegen/gen_object.c checks they are equal in every copy). */
int8_t tile_row_e(uint8_t index)
{
    const ObjectData *d = selected();

    if (index >= OBJECT_TILE_ROWS_E)
        return d->tile_row_offsets[fault_index("tile_row_e", "index less 56", index - OBJECT_TILE_ROWS_E, OBJECT_TILE_STEPS)];
    return d->tile_rows_e[index];
}

/* ---- the objects the death of an enemy leaves (kinds $9B to $9E): the index is the kind less $9B ---- */
uint16_t debris_speed(uint8_t index)
{
    return selected()->debris_speeds[fault_index("debris_speed", "debris", index, OBJECT_DEBRIS_KINDS)];
}

FrameList debris_list(uint8_t index)
{
    return selected()->debris_lists[fault_index("debris_list", "debris", index, OBJECT_DEBRIS_KINDS)];
}

/* ---- kind $29, the boss's fireball ---- */
FrameList fireball_list(FireballList which)
{
    return object_stage1_data.fireball_lists[fault_index("fireball_list", "fireball list", (unsigned)which, OBJECT_FIREBALL_LISTS)];
}

uint8_t fireball_hit_value(unsigned pick)
{
    return object_stage1_data.fireball_hit_values[fault_index("fireball_hit_value", "fireball value", pick, 4)];
}

/* ---- the objects' terrain lookups ---- */
/* The probe is taken in a byte, as the original doubled it; the table has the probes its pointers show (gen_object.c probe_count). */
ObjectProbeColumn object_probe_column(unsigned probe, unsigned column)
{
    const ObjectData *d = selected();

    return d->probes[fault_index("object_probe_column", "probe", (uint8_t)probe, d->probe_count)][fault_index("object_probe_column", "probe column", column, OBJECT_PROBE_COLUMNS)];
}

uint8_t wall_push_pixels(uint8_t depth)
{
    return object_kernel_data.wall_push_pixels[fault_index("wall_push_pixels", "wall depth", depth, OBJECT_WALL_PUSH_PIXELS)];
}

/* ---- the object stream ---- */
StreamSection stream_section(unsigned section)
{
    const ObjectData *d = selected();

    return d->sections[fault_index("stream_section", "stream section", section, d->section_count)];
}

#ifdef RONDO_DEV
uint16_t stream_section_address(unsigned section)
{
    const ObjectData *d = selected();

    return d->section_addresses[fault_index("stream_section_address", "stream section", section, d->section_count)];
}

unsigned stream_section_count(void)
{
    return selected()->section_count;
}
#endif

/* What of this is a room's own (world/place.h). */
void object_tables_place_parts(void)
{
    place_part(&selected_stage, sizeof selected_stage);
}
