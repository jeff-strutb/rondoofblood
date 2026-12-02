/*
 * unit_system.c: the units of the stage 5 core's small routines (native/rondo/src/system/mode_state.c and channels.c)
 * against the record's src/rondo/system/game_mode.c and channels.c. Record side only: the native adapters are in
 * unit_system_native.c (the two state headers cannot be included together).
 *
 * Each unit stages the memory the routine reads and writes with junk first (a non-zero byte in every field it should
 * change or clear), so a routine that forgets one is caught; compare_state compares every field of g either side
 * wrote. Registers other than a result's are not compared (the native routines take arguments and return values).
 *
 * To wire in (the harness's, not this session's): `system_units` and `system_unit_count` into harness.h and run.c next to
 * math_units, and this file, unit_system_native.c, native/rondo/src/system/mode_state.c and channels.c into build.py's
 * lists. cases/system/system.cases says what each case must give.
 */
#include "access.h"
#include "harness.h"

void native_set_mode(const uint32_t *in, uint32_t *out);
void native_next_mode(const uint32_t *in, uint32_t *out);
void native_next_sub_mode(const uint32_t *in, uint32_t *out);
void native_reset_score(const uint32_t *in, uint32_t *out);
void native_clear_list_channels(const uint32_t *in, uint32_t *out);
void native_clear_script_slot(const uint32_t *in, uint32_t *out);
void native_list_kind1(const uint32_t *in, uint32_t *out);
void native_list_kind2(const uint32_t *in, uint32_t *out);
void native_list_kind3(const uint32_t *in, uint32_t *out);
void native_list0_kind1(const uint32_t *in, uint32_t *out);
void native_list0_kind2(const uint32_t *in, uint32_t *out);
void native_script_kind1(const uint32_t *in, uint32_t *out);
void native_script_kind2(const uint32_t *in, uint32_t *out);
void native_script_kind3(const uint32_t *in, uint32_t *out);
void native_script_kind4(const uint32_t *in, uint32_t *out);
void native_script_kind6(const uint32_t *in, uint32_t *out);
void native_script_kind7(const uint32_t *in, uint32_t *out);
void native_script0_kind1(const uint32_t *in, uint32_t *out);
void native_script0_kind2(const uint32_t *in, uint32_t *out);
void native_script0_kind3(const uint32_t *in, uint32_t *out);
void native_script_set(const uint32_t *in, uint32_t *out);
void native_script_sole(const uint32_t *in, uint32_t *out);
void native_scroll_speeds_clear(const uint32_t *in, uint32_t *out);
void native_scroll_speeds_from_bands(const uint32_t *in, uint32_t *out);
void native_scroll_y_from_level_word(const uint32_t *in, uint32_t *out);

void abi_SetGameMode(void);
void abi_NextGameMode(void);
void abi_NextSubMode(void);
void abi_ResetScoreCounters(void);
void abi_ClearListChannels(void);
void abi_ClearScriptSlot(void);
void abi_StartListChannelKind1(void);
void abi_StartListChannelKind2(void);
void abi_StartListChannelKind3(void);
void abi_StartListChannel0Kind1(void);
void abi_StartListChannel0Kind2(void);
void abi_StartScriptSlotKind1(void);
void abi_StartScriptSlotKind2(void);
void abi_StartScriptSlotKind3(void);
void abi_StartScriptSlotKind4(void);
void abi_StartScriptSlotKind6(void);
void abi_StartScriptSlotKind7(void);
void abi_StartScriptSlot0Kind1(void);
void abi_StartScriptSlot0Kind2(void);
void abi_StartScriptSlot0Kind3(void);
void abi_SetScriptSlotKindAndScript(void);
void abi_StartSoleScriptSlot(void);
void abi_ClearScrollSpeeds(void);
void abi_ScrollSpeedsFromBands(void);
void abi_ScrollYFromLevelWord(void);

#define LIST_SLOTS 8
#define SCRIPT_SLOT_COUNT 12

/* ---- the game mode ---- */

static void stage_mode(uint8_t mode, uint8_t prior_mode, uint8_t sub, uint8_t done, uint8_t step)
{
    wr8(zGameMode, prior_mode);
    wr8(zGameSubMode, sub);
    wr8(zModeDone, done);
    wr8(zSubStep, step);
    cpu.a = mode;
}

static void stage_set_mode(const uint32_t *in)
{
    stage_mode((uint8_t)in[0], (uint8_t)in[1], (uint8_t)in[2], (uint8_t)in[3], (uint8_t)in[4]);
}

static void stage_next_mode(const uint32_t *in)
{
    stage_mode(0, (uint8_t)in[0], (uint8_t)in[1], (uint8_t)in[2], (uint8_t)in[3]);
}

static void read_mode(uint32_t *out)
{
    out[0] = rd8(zGameMode);
}

static void read_sub_mode(uint32_t *out)
{
    out[0] = rd8(zGameSubMode);
}

static const Unit set_mode_unit = {
    "SetGameMode", "SetGameMode (0045:4BA)", "mode_set", 5,
    { { "mode", 0xFF }, { "prior_mode", 0xFF }, { "sub_mode", 0xFF }, { "mode_done", 0xFF }, { "sub_step", 0xFF } },
    0, { 0 }, 1, 0, stage_set_mode, abi_SetGameMode, 0, native_set_mode
};

static const Unit next_mode_unit = {
    "NextGameMode", "NextGameMode (0045:4B7)", "mode_next", 4,
    { { "prior_mode", 0xFF }, { "sub_mode", 0xFF }, { "mode_done", 0xFF }, { "sub_step", 0xFF } },
    1, { "mode" }, 1, 0, stage_next_mode, abi_NextGameMode, read_mode, native_next_mode
};

static void stage_next_sub(const uint32_t *in)
{
    wr8(zGameSubMode, (uint8_t)in[0]);
    wr8(zSubStep, (uint8_t)in[1]);
}

static const Unit next_sub_unit = {
    "NextSubMode", "NextSubMode (0045:4C1)", "sub_mode_next", 2,
    { { "sub_mode", 0xFF }, { "sub_step", 0xFF } },
    1, { "sub_mode" }, 1, 0, stage_next_sub, abi_NextSubMode, read_sub_mode, native_next_sub_mode
};

/* ---- the score ---- */

static void stage_score(const uint32_t *in)
{
    uint8_t junk = (uint8_t)in[0];

    wr8(zScoreAddLo, junk);
    wr8(zScoreAddHi, (uint8_t)(junk + 1));
    wr8(zScore0, (uint8_t)(junk + 2));
    wr8(zScore1, (uint8_t)(junk + 3));
    wr8(zScore2, (uint8_t)(junk + 4));
    wr8(zStock, (uint8_t)(junk + 5));
    wr8(zField93, (uint8_t)(junk + 6));
}

static const Unit score_unit = {
    "ResetScoreCounters", "ResetScoreCounters (0045:4C9)", "score_reset", 1, { { "junk", 0xFF } },
    0, { 0 }, 1, 0, stage_score, abi_ResetScoreCounters, 0, native_reset_score
};

/* ---- list channels ---- */

static void junk_list_channels(uint8_t junk)
{
    for (unsigned c = 0; c < LIST_SLOTS; c++) {
        WR8(LCH->kind[c], (uint8_t)(junk + c));
        WR8(LCH->list[c], (uint8_t)(junk + c + 1));
        WR8(LCH->place[c], (uint8_t)(junk + c + 2));
        WR8(LCH->hold[c], (uint8_t)(junk + c + 3));
    }
}

static void stage_clear_list(const uint32_t *in)
{
    junk_list_channels((uint8_t)in[0]);
}

static const Unit clear_list_unit = {
    "ClearListChannels", "ClearListChannels (0045:506)", "list_channels_clear", 1, { { "junk", 0xFF } },
    0, { 0 }, 1, 0, stage_clear_list, abi_ClearListChannels, 0, native_clear_list_channels
};

/* in: the list, the channel, the junk */
static void stage_list_start(const uint32_t *in)
{
    junk_list_channels((uint8_t)in[2]);
    cpu.a = (uint8_t)in[0];
    cpu.x = (uint8_t)in[1];
}

#define LIST_UNIT(var, name, tag, native_name, abi, native) \
    static const Unit var = { name, tag, native_name, 3, \
        { { "list", 0xFF }, { "channel", LIST_SLOTS - 1 }, { "junk", 0xFF } }, 0, { 0 }, 1, 0, \
        stage_list_start, abi, 0, native }

LIST_UNIT(list_kind1_unit, "StartListChannelKind1", "StartListChannelKind1 (0045:50F)", "list_channel_start", abi_StartListChannelKind1, native_list_kind1);
LIST_UNIT(list_kind2_unit, "StartListChannelKind2", "StartListChannelKind2 (0045:51F)", "list_channel_start", abi_StartListChannelKind2, native_list_kind2);
LIST_UNIT(list_kind3_unit, "StartListChannelKind3", "StartListChannelKind3 (0045:526)", "list_channel_start", abi_StartListChannelKind3, native_list_kind3);
LIST_UNIT(list0_kind1_unit, "StartListChannel0Kind1", "StartListChannel0Kind1 (0045:50E)", "list_channel_start", abi_StartListChannel0Kind1, native_list0_kind1);
LIST_UNIT(list0_kind2_unit, "StartListChannel0Kind2", "StartListChannel0Kind2 (0045:51E)", "list_channel_start", abi_StartListChannel0Kind2, native_list0_kind2);

/* ---- script slots ---- */

static void junk_script_slots(uint8_t junk)
{
    for (unsigned s = 0; s < SCRIPT_SLOT_COUNT; s++) {
        WR8(SLOTS->kind[s], (uint8_t)(junk + s));
        WR8(SLOTS->script[s], (uint8_t)(junk + s + 1));
        WR8(SLOTS->f18[s], (uint8_t)(junk + s + 2));
        WR8(SLOTS->f24[s], (uint8_t)(junk + s + 3));
        WR8(SLOTS->timer[s], (uint8_t)(junk + s + 4));
        WR8(SLOTS->f3c[s], (uint8_t)(junk + s + 5));
        WR8(SLOTS->f48[s], (uint8_t)(junk + s + 6));
        WR8(SLOTS->f54[s], (uint8_t)(junk + s + 7));
    }
}

static void stage_clear_slot(const uint32_t *in)
{
    junk_script_slots((uint8_t)in[1]);
    cpu.x = (uint8_t)in[0];
}

static const Unit clear_slot_unit = {
    "ClearScriptSlot", "ClearScriptSlot (0045:56E)", "script_slot_clear", 2,
    { { "slot", SCRIPT_SLOT_COUNT - 1 }, { "junk", 0xFF } }, 0, { 0 }, 1, 0, stage_clear_slot, abi_ClearScriptSlot, 0,
    native_clear_script_slot
};

/* in: the script, the slot, the junk; the kinds 6 and 7 take the script in Y, as their entries do */
static void stage_slot_start(const uint32_t *in)
{
    junk_script_slots((uint8_t)in[2]);
    cpu.a = (uint8_t)in[0];
    cpu.y = (uint8_t)in[0];
    cpu.x = (uint8_t)in[1];
}

#define SLOT_UNIT(var, name, tag, native_name, abi, native) \
    static const Unit var = { name, tag, native_name, 3, \
        { { "script", 0xFF }, { "slot", SCRIPT_SLOT_COUNT - 1 }, { "junk", 0xFF } }, 0, { 0 }, 1, 0, \
        stage_slot_start, abi, 0, native }

SLOT_UNIT(slot_kind1_unit, "StartScriptSlotKind1", "StartScriptSlotKind1 (0045:52E)", "script_slot_start", abi_StartScriptSlotKind1, native_script_kind1);
SLOT_UNIT(slot_kind2_unit, "StartScriptSlotKind2", "StartScriptSlotKind2 (0045:53C)", "script_slot_start", abi_StartScriptSlotKind2, native_script_kind2);
SLOT_UNIT(slot_kind3_unit, "StartScriptSlotKind3", "StartScriptSlotKind3 (0045:544)", "script_slot_start", abi_StartScriptSlotKind3, native_script_kind3);
SLOT_UNIT(slot_kind4_unit, "StartScriptSlotKind4", "StartScriptSlotKind4 (0045:54B)", "script_slot_start", abi_StartScriptSlotKind4, native_script_kind4);
SLOT_UNIT(slot_kind6_unit, "StartScriptSlotKind6", "StartScriptSlotKind6 (0045:562)", "script_slot_start", abi_StartScriptSlotKind6, native_script_kind6);
SLOT_UNIT(slot_kind7_unit, "StartScriptSlotKind7", "StartScriptSlotKind7 (0045:568)", "script_slot_start", abi_StartScriptSlotKind7, native_script_kind7);
SLOT_UNIT(slot0_kind1_unit, "StartScriptSlot0Kind1", "StartScriptSlot0Kind1 (0045:52D)", "script_slot_start", abi_StartScriptSlot0Kind1, native_script0_kind1);
SLOT_UNIT(slot0_kind2_unit, "StartScriptSlot0Kind2", "StartScriptSlot0Kind2 (0045:53B)", "script_slot_start", abi_StartScriptSlot0Kind2, native_script0_kind2);
SLOT_UNIT(slot0_kind3_unit, "StartScriptSlot0Kind3", "StartScriptSlot0Kind3 (0045:543)", "script_slot_start", abi_StartScriptSlot0Kind3, native_script0_kind3);

/* SetScriptSlotKindAndScript: in the kind, the script, the slot, the junk; it keeps the slot's other fields */
static void stage_slot_set(const uint32_t *in)
{
    junk_script_slots((uint8_t)in[3]);
    cpu.a = (uint8_t)in[0];
    cpu.y = (uint8_t)in[1];
    cpu.x = (uint8_t)in[2];
}

static const Unit slot_set_unit = {
    "SetScriptSlotKindAndScript", "SetScriptSlotKindAndScript (0045:533)", "script_slot_set", 4,
    { { "kind", 0xFF }, { "script", 0xFF }, { "slot", SCRIPT_SLOT_COUNT - 1 }, { "junk", 0xFF } },
    0, { 0 }, 1, 0, stage_slot_set, abi_SetScriptSlotKindAndScript, 0, native_script_set
};

/* StartSoleScriptSlot: refused when slot 3's kind is not zero. in: the script, the slot, the junk, whether slot 3 is busy */
static void stage_sole(const uint32_t *in)
{
    junk_script_slots((uint8_t)in[2]);
    WR8(SLOTS->kind[3], in[3] ? 1 : 0);
    cpu.a = (uint8_t)in[0];
    cpu.x = (uint8_t)in[1];
}

static void read_started(uint32_t *out)
{
    out[0] = (cpu.p & P_C) != 0;
}

static const Unit sole_unit = {
    "StartSoleScriptSlot", "StartSoleScriptSlot (0045:552)", "script_slot_start_sole", 4,
    { { "script", 0xFF }, { "slot", SCRIPT_SLOT_COUNT - 1 }, { "junk", 0xFF }, { "busy", 1 } },
    1, { "started" }, 1, 0, stage_sole, abi_StartSoleScriptSlot, read_started, native_script_sole
};

/* ---- the layers' scroll speeds (the stage camera's calls on the scroll, src/rondo/system/layers.c) ---- */

#define SCROLL_ENTRY_COUNT 8
enum { ScrollYWantedLo = 0x3EB8, ScrollYWantedHi = 0x3EB9 };       /* the level's Y word, as the record's layers.c names it */

/* ClearScrollSpeeds: in the junk every speed holds before */
static void stage_speeds_clear(const uint32_t *in)
{
    uint8_t junk = (uint8_t)in[0];

    for (unsigned e = 0; e < SCROLL_ENTRY_COUNT; e++) {
        WR8(SCROLLE->speed_x[e], (uint8_t)(junk + e + 1));
        WR8(SCROLLE->speed_y[e], (uint8_t)(junk + e + 9));
    }
}

static const Unit speeds_clear_unit = {
    "ClearScrollSpeeds", "ClearScrollSpeeds (0255:067)", "scroll_speeds_clear", 1, { { "junk", 0xFF } },
    0, { 0 }, 1, 0, stage_speeds_clear, abi_ClearScrollSpeeds, 0, native_scroll_speeds_clear
};

/* ScrollSpeedsFromBands: in the seed the scroll, band and old speeds are made from */
static void stage_speeds_from_bands(const uint32_t *in)
{
    uint8_t seed = (uint8_t)in[0];
    uint8_t step = (uint8_t)in[1] | 1u;

    for (unsigned e = 0; e < SCROLL_ENTRY_COUNT; e++) {
        WR8(SCROLL->x_lo[e], (uint8_t)(seed + e * step));
        WR8(BANDS->bgx_lo[e], (uint8_t)(seed * 3u + e * 5u));
        WR8(SCROLL->y_lo[e], (uint8_t)(seed + 0x40 + e * step));
        WR8(BANDS->bgy_lo[e], (uint8_t)(seed * 7u + e * 11u));
        WR8(SCROLLE->speed_x[e], (uint8_t)(seed + 0x77 + e));
        WR8(SCROLLE->speed_y[e], (uint8_t)(seed + 0x99 + e));
    }
}

static const Unit speeds_from_bands_unit = {
    "ScrollSpeedsFromBands", "ScrollSpeedsFromBands (0255:073)", "scroll_speeds_from_bands", 2,
    { { "seed", 0xFF }, { "step", 0xFF } }, 0, { 0 }, 1, 0, stage_speeds_from_bands, abi_ScrollSpeedsFromBands, 0,
    native_scroll_speeds_from_bands
};

/* ScrollYFromLevelWord: in the level's Y word (low, high) and the junk entry 0's scroll Y holds before */
static void stage_y_from_level_word(const uint32_t *in)
{
    wr8(ScrollYWantedLo, (uint8_t)in[0]);
    wr8(ScrollYWantedHi, (uint8_t)in[1]);
    WR8(SCROLL->y_lo[0], (uint8_t)in[2]);
    WR8(SCROLL->y_hi[0], (uint8_t)(in[2] + 1));
}

static const Unit y_from_level_word_unit = {
    "ScrollYFromLevelWord", "ScrollYFromLevelWord (0255:122)", "scroll_y_from_level_word", 3,
    { { "low", 0xFF }, { "high", 0xFF }, { "junk", 0xFF } }, 0, { 0 }, 1, 0, stage_y_from_level_word,
    abi_ScrollYFromLevelWord, 0, native_scroll_y_from_level_word
};

const Unit *const system_units[] = {
    &set_mode_unit, &next_mode_unit, &next_sub_unit, &score_unit, &clear_list_unit, &list_kind1_unit, &list_kind2_unit,
    &list_kind3_unit, &list0_kind1_unit, &list0_kind2_unit, &clear_slot_unit, &slot_kind1_unit, &slot_kind2_unit,
    &slot_kind3_unit, &slot_kind4_unit, &slot_kind6_unit, &slot_kind7_unit, &slot0_kind1_unit, &slot0_kind2_unit,
    &slot0_kind3_unit, &slot_set_unit, &sole_unit, &speeds_clear_unit, &speeds_from_bands_unit,
    &y_from_level_word_unit
};
const unsigned system_unit_count = sizeof system_units / sizeof system_units[0];
