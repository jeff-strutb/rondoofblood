/*
 * object_tables.c: the object overlays' tables. A table's place is its bank (counted from the game's first RAM bank, as
 * the scene scripts count them) and the address the original's code reads it at, in that bank's window.
 */
#include <stdio.h>
#include <stdlib.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#include <stdlib.h>

#include "data/data_internal.h"
#include "data/object_tables.h"
#include "system/dev_state.h"

#define BANK_STAGE_OVERLAY 3u           /* the stage overlay's bank (hex 6B), mapped at $8000 */
#define BANK_STAGE_OBJECTS 8u           /* the objects' overlay bank (hex 70), mapped at $A000 */
#define OBJECT_RECORDS_POINTER 0x8012u  /* OverlayObjectRecords: the stage overlay's pointer to its records */
#define BANKS DATA_BANKS                /* the game's RAM banks */
#define BANK_WINDOW_BYTES 0x2000u       /* each bank is 8 KB, mapped at a window whose address the table's address carries */

/* A table read the object system cannot answer (a place outside the banks): said once on stderr and read as zeros, as the stand-ins
   of the rest of the game do. */
static uint8_t zeros[BANK_WINDOW_BYTES];

static void unreadable(const char *what, unsigned where)
{
    /* tablegen: a table that reads outside the banks is a generator's domain wrong; it stops the generator */
    fprintf(stderr, "tablegen: the object tables cannot read %s %04X (outside the banks)\n", what, where);
    abort();
}

static uint8_t bank_byte(unsigned bank, uint16_t address)
{
    if (bank >= BANKS) {
        unreadable("bank", bank);
        return 0;
    }
    return loaded_bank((uint8_t)bank)[address & (BANK_WINDOW_BYTES - 1u)];
}

static uint16_t bank_word(unsigned bank, uint16_t address)
{
    return (uint16_t)(bank_byte(bank, address) | bank_byte(bank, (uint16_t)(address + 1u)) << 8);
}

/*
 * LoadObjectRecord (0047:0E6): the overlay's pointer at OBJECT_RECORDS_POINTER gives a table of words by kind less one;
 * each word points to the kind's twelve bytes. All of it lies in the stage overlay's bank.
 */
/* A byte of the object overlay's address space: $8000 to $9FFF is the stage overlay's bank, $A000 and on the objects' two banks (the
   original reads both through the same mapping, so a pointer may name either). */
static const uint8_t *object_bytes(uint16_t address);

static uint8_t overlay_byte(uint16_t address)
{
    return address >= 0xA000u ? object_bytes(address)[0] : bank_byte(BANK_STAGE_OVERLAY, address);
}

static uint16_t overlay_word(uint16_t address)
{
    return (uint16_t)(overlay_byte(address) | overlay_byte((uint16_t)(address + 1u)) << 8);
}

ObjectRecord object_record(unsigned kind)
{
    ObjectRecord r;
    uint16_t table = overlay_word(OBJECT_RECORDS_POINTER);
    uint16_t at = overlay_word((uint16_t)(table + (uint8_t)(2u * (kind - 1u))));
    uint8_t packed;

    r.byte_0 = overlay_byte(at);
    r.byte_1 = overlay_byte((uint16_t)(at + 1u));
    r.health = overlay_byte((uint16_t)(at + 2u));
    packed = overlay_byte((uint16_t)(at + 3u));
    r.hitbox_on = packed & 0x0Fu;
    r.nibble = packed >> 4;
    r.flag = (packed & 0x08u) != 0;
    r.hitbox_half_w = overlay_byte((uint16_t)(at + 4u));
    r.hitbox_half_h = overlay_byte((uint16_t)(at + 5u));
    r.sprite_set = overlay_byte((uint16_t)(at + 6u));
    r.frame = overlay_byte((uint16_t)(at + 7u));
    r.loop_flags = overlay_byte((uint16_t)(at + 8u));
    r.pace = overlay_byte((uint16_t)(at + 9u));
    r.hit_status = overlay_byte((uint16_t)(at + 10u));
    r.hit_reaction = overlay_byte((uint16_t)(at + 11u));
    return r;
}

/* The places of the tables in each copy of the object overlay: the address each routine of the copy reads. Sector 0259's
   copy is the one in the record's hit_handling.c; the others are added when their stages convert. */
typedef struct HitPlaces {
    uint16_t damage;                    /* HitDamage's table, indexed by the record nibble * 16 + hit (hit_damage_at) */
    uint16_t invulnerable;              /* ObjectHit's byte by hit (hit_taken): the invulnerable frames */
    uint16_t hurt;                      /* and the hurt frames */
    uint16_t sound;                     /* the sound command by the death-sound bits */
    uint16_t score;                     /* ScoreForKind's table: two bytes by kind less $20 */
    uint16_t hit_sound;                 /* PlayHitSound's table of sound commands by its bits less one */
    uint16_t drop_limits;               /* DropItemWhenHit's random limits by the drop bits less one */
    uint16_t drop_items;                /* and its items, 16 for each of those bits, by the player-distance nibble */
    uint16_t cue_scripts;               /* RunObjects' table of scripts started every fourth wave tick */
    uint16_t pace_slow_1;               /* RunObjects' skip table for the time-slowing mode 1 (16 bytes) */
    uint16_t pace_slow_2;               /* and for mode 2 */
} HitPlaces;

static const HitPlaces hit_places[OBJECT_OVERLAYS] = {
    [OVERLAY_SECTOR_0259] = { 0xABA6u, 0xA26Du, 0xA27Du, 0xA269u, 0xABF5u, 0xABEEu, 0xABC6u, 0xABCEu, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_0519] = { 0xABDBu, 0xA26Du, 0xA27Du, 0xA269u, 0xAC2Au, 0xAC23u, 0xABFBu, 0xAC03u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_07D9] = { 0xAB0Du, 0xA26Du, 0xA27Du, 0xA269u, 0xAB7Cu, 0xAB75u, 0xAB3Du, 0xAB45u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_0D59] = { 0xACA2u, 0xA26Du, 0xA27Du, 0xA269u, 0xAD11u, 0xAD0Au, 0xACD2u, 0xACDAu, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_0BF9] = { 0xABE8u, 0xA26Du, 0xA27Du, 0xA269u, 0xAC47u, 0xAC40u, 0xAC08u, 0xAC10u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_0A99] = { 0xAC14u, 0xA26Du, 0xA27Du, 0xA269u, 0xAC83u, 0xAC7Cu, 0xAC44u, 0xAC4Cu, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_0939] = { 0xABCDu, 0xA26Du, 0xA27Du, 0xA269u, 0xAC3Cu, 0xAC35u, 0xABFDu, 0xAC05u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_05C9] = { 0xAB8Fu, 0xA26Du, 0xA27Du, 0xA269u, 0xABEEu, 0xABE7u, 0xABBFu, 0xABC7u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_0729] = { 0xAB97u, 0xA26Du, 0xA27Du, 0xA269u, 0xABF6u, 0xABEFu, 0xABC7u, 0xABCFu, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_0889] = { 0xAA94u, 0xA26Du, 0xA27Du, 0xA269u, 0xAAE3u, 0xAADCu, 0xAAC4u, 0xAACCu, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_09E9] = { 0xAB9Fu, 0xA26Du, 0xA27Du, 0xA269u, 0xAC1Eu, 0xAC17u, 0xABEFu, 0xABF7u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_0B49] = { 0xAA98u, 0xA26Du, 0xA27Du, 0xA269u, 0xAAE7u, 0xAAE0u, 0xAAC8u, 0xAAD0u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_0CA9] = { 0xABFCu, 0xA26Du, 0xA27Du, 0xA269u, 0xAC6Bu, 0xAC64u, 0xAC3Cu, 0xAC44u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_0E09] = { 0xAB01u, 0xA26Du, 0xA27Du, 0xA269u, 0xAB50u, 0xAB49u, 0xAB31u, 0xAB39u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_0F69] = { 0xAA98u, 0xA26Du, 0xA27Du, 0xA269u, 0xAB07u, 0xAB00u, 0xAAD8u, 0xAAE0u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_10C9] = { 0xABABu, 0xA26Du, 0xA27Du, 0xA269u, 0xAC29u, 0xAC22u, 0xABFAu, 0xAC02u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_13F9] = { 0xAC38u, 0xA26Du, 0xA27Du, 0xA269u, 0xAC97u, 0xAC90u, 0xAC68u, 0xAC70u, 0xA13Cu, 0xA146u, 0xA166u },
    [OVERLAY_SECTOR_16C9] = { 0xAB66u, 0xA26Du, 0xA27Du, 0xA269u, 0xABC5u, 0xABBEu, 0xAB96u, 0xAB9Eu, 0xA13Cu, 0xA146u, 0xA166u },
    /* stage 9: the operands of the same code (at $A29E, $A2B3, $A30D, $A2E1, $A2EF in every copy) read in its copy */
    [OVERLAY_SECTOR_0EB9] = { 0xAC50u, 0xA26Du, 0xA27Du, 0xA269u, 0xAC9Fu, 0xAC98u, 0xAC70u, 0xAC78u, 0xA13Cu, 0xA146u, 0xA166u },
    /* stage 10: the same operands read in its copy */
    [OVERLAY_SECTOR_1019] = { 0xAC0Cu, 0xA26Du, 0xA27Du, 0xA269u, 0xAC7Bu, 0xAC74u, 0xAC4Cu, 0xAC54u, 0xA13Cu, 0xA146u, 0xA166u },
    /* stage 11: its copy's operands (A29E, A2B3, A2B8, A2E1, A2EF, A30D) */
    [OVERLAY_SECTOR_1179] = { 0xAC16u, 0xA26Du, 0xA27Du, 0xA269u, 0xAC96u, 0xAC8Eu, 0xAC56u, 0xAC5Eu, 0xA13Cu, 0xA146u, 0xA166u },
    /* stage 12: its copy's operands (A29E, A2B3, A2B8, A2E1, A2EF, A30D) */
    [OVERLAY_SECTOR_12D9] = { 0xAC28u, 0xA26Du, 0xA27Du, 0xA269u, 0xACB7u, 0xACB0u, 0xAC88u, 0xAC90u, 0xA13Cu, 0xA146u, 0xA166u },
    /* stage 14: its copy's operands (A29E, A2B3, A2E1, A2EF, A30D) */
    [OVERLAY_SECTOR_1619] = { 0xAC22u, 0xA26Du, 0xA27Du, 0xA269u, 0xAC91u, 0xAC8Au, 0xAC62u, 0xAC6Au, 0xA13Cu, 0xA146u, 0xA166u },
    /* stage 16: the same operands in its copy */
    [OVERLAY_SECTOR_18D9] = { 0xAB3Au, 0xA26Du, 0xA27Du, 0xA269u, 0xABA9u, 0xABA2u, 0xAB7Au, 0xAB82u, 0xA13Cu, 0xA146u, 0xA166u },
};

/*
 * @routine 0259:28D HitDamage
 * @routine 0BF9:28D HitDamage0BF9 (stage 7's copy of HitDamage: its table at $ABE8, in the overlay's places)
 * @routine 09E9:28D HitRowByKindAndHits
 * @routine 0519:28D HitDamage0519
 * @routine 05C9:28D HitDamage05C9
 * @routine 0729:28D HitDamage0729
 * @routine 07D9:28D HitDamage07D9
 * @routine 0889:28D HitDamage0889
 * @routine 0939:28D HitDamage0939
 * @routine 0A99:28D HitDamage0A99
 * @routine 0B49:28D HitDamage0B49
 * @routine 0CA9:28D HitDamage0CA9
 * @routine 0D59:28D HitDamage0D59
 * @routine 0E09:28D HitDamage0E09
 * @routine 0EB9:28D HitDamage0EB9
 * @routine 0F69:28D HitDamage0F69
 * @routine 1019:28D HitDamage1019
 * @routine 10C9:28D HitDamage10C9
 * @routine 1179:28D HitDamage1179
 * @routine 12D9:28D HitDamage12D9
 * @routine 13F9:28D HitDamage13F9
 * @routine 1619:28D HitDamage1619
 * @routine 16C9:28D HitDamage16C9
 * @routine 18D9:28D HitDamage18D9
 * The damage the object takes from the hit it has taken: the overlay's table by its record nibble and the hit.
 */
uint8_t hit_damage(ObjectOverlay overlay, uint8_t row, uint8_t hit)
{
    return bank_byte(BANK_STAGE_OBJECTS, (uint16_t)(hit_places[overlay].damage + (uint8_t)((uint8_t)(row << 4) + hit)));
}

uint8_t hit_invulnerable_frames(ObjectOverlay overlay, uint8_t hit)
{
    return bank_byte(BANK_STAGE_OBJECTS, (uint16_t)(hit_places[overlay].invulnerable + hit));
}

uint8_t hit_hurt_frames(ObjectOverlay overlay, uint8_t hit)
{
    return bank_byte(BANK_STAGE_OBJECTS, (uint16_t)(hit_places[overlay].hurt + hit));
}

uint8_t hit_sound_command(ObjectOverlay overlay, uint8_t bits)
{
    return bank_byte(BANK_STAGE_OBJECTS, (uint16_t)(hit_places[overlay].sound + bits));
}

uint16_t kind_score(ObjectOverlay overlay, uint8_t kind)
{
    uint8_t index = (uint8_t)((uint8_t)(kind - 0x20u) << 1);
    uint16_t at = (uint16_t)(hit_places[overlay].score + index);

    return (uint16_t)(bank_byte(BANK_STAGE_OBJECTS, at) | bank_byte(BANK_STAGE_OBJECTS, (uint16_t)(at + 1u)) << 8);
}

uint8_t hit_play_sound_command(ObjectOverlay overlay, uint8_t index)
{
    return bank_byte(BANK_STAGE_OBJECTS, (uint16_t)(hit_places[overlay].hit_sound + index));
}

uint8_t drop_chance_limit(ObjectOverlay overlay, uint8_t index)
{
    return bank_byte(BANK_STAGE_OBJECTS, (uint16_t)(hit_places[overlay].drop_limits + index));
}

uint8_t drop_item_kind(ObjectOverlay overlay, uint8_t index)
{
    return bank_byte(BANK_STAGE_OBJECTS, (uint16_t)(hit_places[overlay].drop_items + index));
}

uint8_t loop_cue_script(ObjectOverlay overlay, uint8_t index)
{
    return bank_byte(BANK_STAGE_OBJECTS, (uint16_t)(hit_places[overlay].cue_scripts + index));
}

uint8_t loop_slow_skip(ObjectOverlay overlay, unsigned mode, uint8_t index)
{
    uint16_t table = mode == 2 ? hit_places[overlay].pace_slow_2 : hit_places[overlay].pace_slow_1;

    return bank_byte(BANK_STAGE_OBJECTS, (uint16_t)(table + index));
}

/* ---- the stage overlay's hit handlers (HitTestObject, src/rondo/object/hit_test.c) ---- */
#define HIT_HANDLER_TABLE 0x9525u       /* the stage overlay's table: a word per hit kind from 1, 15 of them (024F:525) */
#define HIT_HANDLER_KINDS 15u

/* What the original's handler addresses are: the routines of 024F:543 to 024F:5A9 (hit_test.c, stage_attack.c, and the
   bytes at $9580, which the record has no routine for: LDA byte N,Y; STA hit_taken,X; RTS, read from the disc). */
static const struct { uint16_t address; HitHandlerKind kind; } hit_handlers[] = {
    { 0x9543u, HIT_HANDLER_STORE }, { 0x9568u, HIT_HANDLER_REPORT }, { 0x955Bu, HIT_HANDLER_REPORT_LOW },
    { 0x9580u, HIT_HANDLER_TAKE }, { 0x9587u, HIT_HANDLER_REPORT_HIGH }, { 0x9593u, HIT_HANDLER_REPORT_TOP },
};

HitHandlerKind hit_handler_kind(uint8_t hit_kind)
{
    uint16_t address;

    if (hit_kind == 0 || hit_kind > HIT_HANDLER_KINDS)
        return HIT_HANDLER_NONE;
    address = bank_word(BANK_STAGE_OVERLAY, (uint16_t)(stage_overlay_place(HIT_HANDLER_TABLE) + 2u * (hit_kind - 1u)));
    for (unsigned i = 0; i < sizeof hit_handlers / sizeof hit_handlers[0]; i++)
        if (stage_overlay_place(hit_handlers[i].address) == address)
            return hit_handlers[i].kind;
    return HIT_HANDLER_NONE;
}

/* ---- stage 1's object kinds of the overlay at sector 025B (src/rondo/object/enemies_l8_st12.c) ---- */
/* The object overlay's addresses $A000 to $BFFF are bank 8 (hex 70) and $C000 to $DFFF bank 9 (hex 71): the pair the stage
   maps at $A000, which the stream's banks (from the overlay's byte at $AC95) also follow. */
static const uint8_t *object_bytes(uint16_t address)
{
    unsigned bank = BANK_STAGE_OBJECTS + (unsigned)((address - 0xA000u) >> 13);

    if (bank >= BANKS) {
#ifdef __APPLE__
        if (getenv("RONDO_DEV_TRACE"))           /* a development aid: who asked */
            fprintf(stderr, "trace: object_bytes %04X from %p load %p\n", address, __builtin_return_address(0),
                    (const void *)_dyld_get_image_header(0));
#endif
        unreadable("address", address);
        return zeros;
    }
    return loaded_bank((uint8_t)bank) + (address & (BANK_WINDOW_BYTES - 1u));
}

const uint8_t *overlay_bytes(uint16_t address)
{
    return object_bytes(address);
}

const uint8_t *object_bank_window(uint8_t bank)
{
    if (bank >= BANKS) {
        fprintf(stderr, "data: bank %u is outside the game's RAM\n", bank);
        exit(1);
    }
    return loaded_bank(bank);
}

uint8_t stage_overlay_byte(uint16_t address)
{
    return bank_byte(BANK_STAGE_OVERLAY, address);
}

#define LONG_BUILD_FROM 0x933Fu         /* where the long build's $312 more bytes begin */
#define LONG_BUILD_EXTRA 0x312u
#define SPAWN_CODE_FIRST 0x93B0u        /* the first build's spawn code: LDA $93D0,X (BD D0 93) */

bool stage_overlay_long(void)
{
    return !(bank_byte(BANK_STAGE_OVERLAY, SPAWN_CODE_FIRST) == 0xBD && bank_byte(BANK_STAGE_OVERLAY, SPAWN_CODE_FIRST + 1u) == 0xD0
             && bank_byte(BANK_STAGE_OVERLAY, SPAWN_CODE_FIRST + 2u) == 0x93);
}

uint16_t stage_overlay_place(uint16_t first_build_address)
{
    if (first_build_address >= LONG_BUILD_FROM && first_build_address < 0xA000u && stage_overlay_long())
        return (uint16_t)(first_build_address + LONG_BUILD_EXTRA);
    return first_build_address;
}

#define KIND21_FRAMES 0xB17Eu           /* LoadRecordPlaceByKind: the frame by start_arg */
#define KIND21_Y 0xB180u                /* and the Y low byte */
#define KIND22_LISTS 0xB1F5u            /* LoadRecordThenStepListByKind: a word per entry (two per start_arg, then two more) */
#define KIND23_LISTS 0xB250u            /* LoadRecordSinkThenStepListByKind: a word per start_arg */
#define KIND25_LIST_FAST 0xB2FAu        /* StateMachineWithSoundAndList: the two lists */
#define KIND25_LIST_SLOW 0xB2FFu

void kind21_place(uint8_t start_arg, uint8_t *frame, uint8_t *y_low)
{
    *frame = object_bytes(KIND21_FRAMES)[start_arg];
    *y_low = object_bytes(KIND21_Y)[start_arg];
}

static const uint8_t *list_by_word(uint16_t table, unsigned entry)
{
    const uint8_t *at = object_bytes((uint16_t)(table + 2u * entry));

    return object_bytes((uint16_t)(at[0] | at[1] << 8));
}

const uint8_t *kind22_list(unsigned entry)
{
    return list_by_word(KIND22_LISTS, entry);
}

const uint8_t *kind23_list(unsigned start_arg)
{
    return list_by_word(KIND23_LISTS, start_arg);
}

const uint8_t *kind25_list(bool slow)
{
    return object_bytes(slow ? KIND25_LIST_SLOW : KIND25_LIST_FAST);
}

/* ---- the stage overlay's spawn rows (SpawnStageObject, src/rondo/system/stage_setup.c, 024F:3B0) ---- */
#define SPAWN_ROWS 8u                   /* each of the five tables has eight rows, one after the other */
#define SPAWN_SLOTS 0x93D0u
#define SPAWN_FRAMES 0x93D8u
#define SPAWN_SPRITE_SETS 0x93E0u       /* the record's "kind" table: it is stored to the object's sprite set field */
#define SPAWN_X_LOW 0x93E8u
#define SPAWN_Y_LOW 0x93F0u

StageSpawnRow stage_spawn_row(unsigned row)
{
    StageSpawnRow r;

    row %= SPAWN_ROWS;
    r.slot = bank_byte(BANK_STAGE_OVERLAY, (uint16_t)(stage_overlay_place(SPAWN_SLOTS) + row));
    r.frame = bank_byte(BANK_STAGE_OVERLAY, (uint16_t)(stage_overlay_place(SPAWN_FRAMES) + row));
    r.sprite_set = bank_byte(BANK_STAGE_OVERLAY, (uint16_t)(stage_overlay_place(SPAWN_SPRITE_SETS) + row));
    r.x_low = bank_byte(BANK_STAGE_OVERLAY, (uint16_t)(stage_overlay_place(SPAWN_X_LOW) + row));
    r.y_low = bank_byte(BANK_STAGE_OVERLAY, (uint16_t)(stage_overlay_place(SPAWN_Y_LOW) + row));
    return r;
}

/* ---- the object stream (src/rondo/object/stream.c, system/stage_objects.c SetUpObjectsBody) ---- */
/* The stream lies in the pair of banks the stage maps at $A000 while the stream is walked: the first is named by a byte of
   the object overlay ($AC95, read under the object overlay's own mapping) and the second follows it. */
/* Each copy of the overlay has its own byte and its own record per section (pointer (word), axis, clear-the-flags byte). */
static const struct { uint16_t bank_byte, sections; } stream_places[OBJECT_OVERLAYS] = {
    [OVERLAY_SECTOR_0259] = { 0xAC95u, 0x9BD2u },
    [OVERLAY_SECTOR_0519] = { 0xACCAu, 0x9D01u },
    [OVERLAY_SECTOR_07D9] = { 0xABDCu, 0x9E19u },
    [OVERLAY_SECTOR_0D59] = { 0xAD91u, 0x9EA1u },
    [OVERLAY_SECTOR_0BF9] = { 0xACA7u, 0x9E05u },
    [OVERLAY_SECTOR_0A99] = { 0xACE3u, 0x9E30u },
    [OVERLAY_SECTOR_0939] = { 0xAC8Eu, 0x9E00u },
    [OVERLAY_SECTOR_05C9] = { 0xAC0Eu, 0x9EBDu },
    [OVERLAY_SECTOR_0729] = { 0xAC16u, 0x9F90u },
    [OVERLAY_SECTOR_0889] = { 0xAB03u, 0x9E90u },
    [OVERLAY_SECTOR_09E9] = { 0xAC5Eu, 0x9ED6u },
    [OVERLAY_SECTOR_0B49] = { 0xAB27u, 0x9EA1u },
    [OVERLAY_SECTOR_0CA9] = { 0xAC8Bu, 0x9EA4u },
    [OVERLAY_SECTOR_0E09] = { 0xAB70u, 0x9ED3u },
    [OVERLAY_SECTOR_0F69] = { 0xABA7u, 0x9F47u },
    [OVERLAY_SECTOR_10C9] = { 0xACC9u, 0x9F4Au },
    [OVERLAY_SECTOR_13F9] = { 0xAD57u, 0x9F7Eu },
    [OVERLAY_SECTOR_16C9] = { 0xAC65u, 0x9F6Du },
    [OVERLAY_SECTOR_0EB9] = { 0xAD3Fu, 0x9F36u },     /* stage 9: the stage overlay's operands at file offsets $2A41 and $2A6B */
    [OVERLAY_SECTOR_1019] = { 0xAD1Bu, 0x9D8Au },     /* stage 10: the same operands in its stage overlay */
    [OVERLAY_SECTOR_1179] = { 0xAD36u, 0x9D54u },     /* stage 11: SetUpStageObjectsS' operands (116E:25F) */
    [OVERLAY_SECTOR_12D9] = { 0xACF7u, 0x9F7Eu },     /* stage 12: SetUpStageObjects' operands (12CE:25F) */
    [OVERLAY_SECTOR_1619] = { 0xAD31u, 0x9E26u },     /* stage 14: its stage overlay's operands at image offsets $A41 and $A6B */
    [OVERLAY_SECTOR_18D9] = { 0xAC49u, 0x9F31u },     /* stage 16: SetUpStageObjectsW's operands (18CE:25F) */
};
#define STREAM_RECORD_BYTES 10u

static ObjectOverlay selected_overlay;
STATE_KEEP(selected_overlay);

/* The tile pieces' tables of each copy (the operands of the code of kind $17: 16-byte records by the tile row, and the entries):
   a copy that has none is not read. */
static const struct { uint16_t records, entries; } tile_places[OBJECT_OVERLAYS] = {
    [OVERLAY_SECTOR_0259] = { 0xAE9Au, 0xAE9Au },     /* stage 1: TilePieceObject025A's operands (both tables at $AE9A) */
    [OVERLAY_SECTOR_0519] = { 0xB07Eu, 0xB0DEu },
    [OVERLAY_SECTOR_07D9] = { 0xD39Au, 0xD3CAu },     /* stage 4: TilePieceObject07DA's operands */
    [OVERLAY_SECTOR_05C9] = { 0xAE60u, 0xAE70u },
    [OVERLAY_SECTOR_0729] = { 0xAE94u, 0xAEA4u },
    [OVERLAY_SECTOR_0889] = { 0xC221u, 0xC231u },
    [OVERLAY_SECTOR_09E9] = { 0xBCE1u, 0xBCF1u },
    [OVERLAY_SECTOR_0A99] = { 0xB677u, 0xB6C7u },     /* stage 6: TilePieceObject0A9A's records and DrawTilePiece0A9A's entries */
    [OVERLAY_SECTOR_0B49] = { 0xB36Eu, 0xB36Eu },
    [OVERLAY_SECTOR_0BF9] = { 0xB036u, 0xB0A6u },     /* stage 7: TilePieceObject0BFA's records ($B037 on) and DrawTilePiece0BFA's entries */
    [OVERLAY_SECTOR_0CA9] = { 0xAE9Cu, 0xAEBCu },
    [OVERLAY_SECTOR_0D59] = { 0xB01Bu, 0xB07Bu },     /* stage 8: TilePieceObject0D5A's records ($B01C on) and DrawTilePiece0D5A's entries */
    [OVERLAY_SECTOR_0E09] = { 0xAEF3u, 0xAF03u },
    [OVERLAY_SECTOR_0F69] = { 0xADBCu, 0xADBCu },
    [OVERLAY_SECTOR_10C9] = { 0xAEF3u, 0xAF03u },
    [OVERLAY_SECTOR_13F9] = { 0xAEA6u, 0xAEC6u },
    [OVERLAY_SECTOR_16C9] = { 0xAE7Cu, 0xAEBCu },
    [OVERLAY_SECTOR_0EB9] = { 0xAF1Cu, 0xAF3Cu },     /* stage 9: TilePieceObject0EBA's operands */
    [OVERLAY_SECTOR_1019] = { 0xB016u, 0xB046u },     /* stage 10: TilePieceObject101A's operands */
    [OVERLAY_SECTOR_1179] = { 0xB072u, 0xB0B2u },     /* stage 11: TilePieceObject117A's operands */
    [OVERLAY_SECTOR_12D9] = { 0xAEDEu, 0xAEFEu },     /* stage 12: TilePieceObject12DA's and DrawTilePiece12DA's operands */
    [OVERLAY_SECTOR_1619] = { 0xB0A2u, 0xB0F2u },     /* stage 14: TilePieceObject161A's operands */
    [OVERLAY_SECTOR_18D9] = { 0xAE84u, 0xAEC4u },     /* stage 16: TilePieceObject18DA's and DrawTilePiece18DA's operands */
};

/* The gate's two tables (kind $19's frames and lists by side) in the stage overlay: the normal stages' copy of its code is at
   $99BB, the secret routes' at $9CCD, with the same bytes and the tables $312 on. */
#define GATE_PLACE_NORMAL 0x99EBu

uint16_t gate_tables_place(void)
{
    return stage_overlay_place(GATE_PLACE_NORMAL);          /* $99EB, or $9CFD in the long build */
}

uint16_t tile_piece_records_place(void)
{
    return tile_places[selected_overlay].records;
}

uint16_t tile_piece_entries_place(void)
{
    return tile_places[selected_overlay].entries;
}

void object_tables_overlay(ObjectOverlay overlay)
{
    selected_overlay = overlay;
}

static uint8_t stream_byte(uint16_t address)
{
    unsigned first = bank_byte(BANK_STAGE_OBJECTS, stream_places[selected_overlay].bank_byte);
    unsigned bank = first + (unsigned)((address - 0xA000u) >> 13);

    if (address < 0xA000u || bank >= BANKS) {
        unreadable("the stream's address", address);
        return 0xFF;
    }
    return loaded_bank((uint8_t)bank)[address & (BANK_WINDOW_BYTES - 1u)];
}

StreamSection stream_section(unsigned section)
{
    uint16_t at = (uint16_t)(stream_places[selected_overlay].sections + 4u * section);
    StreamSection s;

    s.pointer = bank_word(BANK_STAGE_OVERLAY, at);
    s.axis = bank_byte(BANK_STAGE_OVERLAY, (uint16_t)(at + 2u));
    s.clear_event_flags = bank_byte(BANK_STAGE_OVERLAY, (uint16_t)(at + 3u)) != 0;
    return s;
}

StreamRecord stream_record(uint16_t at)
{
    StreamRecord r;
    uint8_t b[STREAM_RECORD_BYTES];

    for (unsigned i = 0; i < STREAM_RECORD_BYTES; i++)
        b[i] = stream_byte((uint16_t)(at + i));
    r.position = (uint16_t)(b[0] | b[1] << 8);
    r.handler = b[2];
    r.arg_a = b[3];
    r.arg_b = b[4];
    r.slot = (uint8_t)(b[5] + 0x10u);
    r.kind = b[6];
    r.start_arg = b[7];
    r.flags = b[8];
    r.event = b[9];
    return r;
}

/* ---- the stage overlays' small tables read by the hand-over's routines (LoadRecordThenFrameByKind, StepStageTable9C20) ---- */
#define STAGE_STEP_TABLE 0x9C20u
#define FRAME_BY_KIND_TABLE 0x99EBu     /* the first build's place (LoadRecordThenFrameByKind at $99DB; the long build's $9CFD) */

uint8_t stage_step_table_byte(uint8_t index)
{
    return overlay_byte((uint16_t)(STAGE_STEP_TABLE + index));
}

uint8_t loaded_frame_by_kind(unsigned bit)
{
    return overlay_byte((uint16_t)(stage_overlay_place(FRAME_BY_KIND_TABLE) + (bit & 1u)));
}

/* ---- the common items (0519:58D, 0519:5B4, 0519:5EF, 0519:764, 051A:12E, 051A:1A8, 0519:329, 0519:72C) ---- */
uint8_t item_table_byte(ItemTable table, unsigned index)
{
    static const uint16_t base[] = {
        0xA5B0u, 0xA5B2u, 0xA5EBu, 0xA650u, 0xA668u, 0xA671u, 0xA79Eu, 0xA97Eu, 0xA95Eu, 0xA9DCu, 0xA9E1u,
    };

    return object_bytes((uint16_t)(base[table] + index))[0];
}

const uint8_t *item_list(ItemList which)
{
    return object_bytes(which == ITEM_LIST_RELEASE ? 0xA365u : 0xA745u);
}

/* ---- stage 1's sequence object (kind $20: src/rondo/object/enemies_l8_st11.c, enemies_l8_st24.c, enemies_l8_st27.c) ---- */
#define SEQUENCE_SCROLL_LOW 0xB129u     /* StepVerticalScrollTable's steps: the low byte by index (1 to 9) */
#define SEQUENCE_SCROLL_HIGH 0xB133u    /* and the high byte */

uint8_t sequence_scroll_step_low(unsigned index)
{
    return object_bytes(SEQUENCE_SCROLL_LOW)[index];
}

uint8_t sequence_scroll_step_high(unsigned index)
{
    return object_bytes(SEQUENCE_SCROLL_HIGH)[index];
}

/* ---- stage 1's boss (kind $27: src/rondo/object/enemies_l8_st12.c, enemies_l8_st24.c, enemies_l8_st27.c) ---- */
#define BOSS_RANDOM_SCRIPTS 0xB4E9u     /* StartRandomScriptWhenFlagged: four scripts */
#define BOSS_MARKS 0xB642u              /* StartScriptAtTimerMarks: eight timer values */
#define BOSS_MARK_SCRIPTS 0xB64Au       /* and the script of each */
#define BOSS_LIST_MARKS 0xB612u         /* the animation lists the states step */
#define BOSS_LIST_SPIN_OUT 0xB6A4u
#define BOSS_LIST_SPIN 0xB6DAu
#define BOSS_LIST_BURST 0xB79Au
#define BOSS_LIST_DROP 0xB921u          /* the death sequence's lists (025C) */
#define BOSS_LIST_WAIT 0xB995u
#define BOSS_LIST_TYPE_2E 0xBA0Eu
#define BOSS_LIST_SPIRAL 0xBA9Au

uint8_t boss_random_script(unsigned pick)
{
    return object_bytes(BOSS_RANDOM_SCRIPTS)[pick];
}

uint8_t boss_mark(unsigned index)
{
    return object_bytes(BOSS_MARKS)[index];
}

uint8_t boss_mark_script(unsigned index)
{
    return object_bytes(BOSS_MARK_SCRIPTS)[index];
}

const uint8_t *boss_list(BossList which)
{
    switch (which) {
    case BOSS_LIST_MARKS_STEP: return object_bytes(BOSS_LIST_MARKS);
    case BOSS_LIST_SPIN_OUT_STEP: return object_bytes(BOSS_LIST_SPIN_OUT);
    case BOSS_LIST_SPIN_STEP: return object_bytes(BOSS_LIST_SPIN);
    case BOSS_LIST_BURST_STEP: return object_bytes(BOSS_LIST_BURST);
    case BOSS_LIST_DROP_STEP: return object_bytes(BOSS_LIST_DROP);
    case BOSS_LIST_WAIT_STEP: return object_bytes(BOSS_LIST_WAIT);
    case BOSS_LIST_TYPE_2E_STEP: return object_bytes(BOSS_LIST_TYPE_2E);
    case BOSS_LIST_SPIRAL_STEP: return object_bytes(BOSS_LIST_SPIRAL);
    }
    return object_bytes(BOSS_LIST_SPIN);
}

/* ---- kind $28, the boss's follower (025C:5F8 FollowObject19ThenStepListByMode) ---- */
#define KIND28_ENTRIES 0xBE33u          /* by the followed object's byte I: a frame, or bit 7 set and a list number in the low nibble */
#define KIND28_LISTS 0xBE3Cu            /* words: the animation lists, by list number */

uint8_t kind28_entry(uint8_t mode)
{
    return object_bytes(KIND28_ENTRIES)[mode];
}

const uint8_t *kind28_list(unsigned list)
{
    return list_by_word(KIND28_LISTS, list);
}

/* ---- kinds $2F and $30 (the overlay at sector 025D: src/rondo/object/enemies_l8_st14.c) ---- */
#define KIND2F_ATTRS 0xC061u            /* the flash attribute byte by byte D */
#define KIND2F_LIST 0xC076u
#define KIND30_LIST 0xC0FCu

uint8_t kind2f_attribute(uint8_t number)
{
    return object_bytes(KIND2F_ATTRS)[number];
}

const uint8_t *kind2f_list(void)
{
    return object_bytes(KIND2F_LIST);
}

const uint8_t *kind30_list(void)
{
    return object_bytes(KIND30_LIST);
}

/* ---- kind $2A (025C:534, 025C:58E, 025C:5B8: src/rondo/object/enemies_l8_st13.c): the thrown piece ---- */
#define KIND2A_SPEEDS 0xBD66u           /* four bytes by byte D: X speed low and high, Y speed low and high */
#define KIND2A_TIMERS 0xBD86u           /* the timer by byte D */
#define KIND2A_LIST 0xBDCBu

Kind2aThrow kind2a_throw(uint8_t number)
{
    const uint8_t *row = object_bytes(KIND2A_SPEEDS) + 4u * number;
    Kind2aThrow t;

    t.vx = (int16_t)(row[0] | row[1] << 8);
    t.vy = (int16_t)(row[2] | row[3] << 8);
    t.timer = object_bytes(KIND2A_TIMERS)[number];
    return t;
}

const uint8_t *kind2a_list(void)
{
    return object_bytes(KIND2A_LIST);
}

/* ---- the stage's tile read (TerrainTileRead, src/rondo/object/terrain.c, 024F:67F and its slope handlers) ---- */
#define TILE_HANDLER_TABLE 0x971Au      /* a word a tile attribute from $80 to $9B: the slope handler's code */
#define TILE_FIRST_HANDLED 0x80u
#define TILE_HANDLED_KINDS 0x1Cu        /* $80 to $9B */

static const struct { uint16_t address; TileHandler handler; } tile_handlers[] = {
    { 0x9752u, TILE_HANDLER_STEP_C }, { 0x975Fu, TILE_HANDLER_ROW_A }, { 0x9770u, TILE_HANDLER_ROW_B }, { 0x9781u, TILE_HANDLER_HALF_STEP_A },
    { 0x9795u, TILE_HANDLER_HALF_STEP_B }, { 0x97A9u, TILE_HANDLER_NUDGE }, { 0x97AEu, TILE_HANDLER_STEP_D }, { 0x97BBu, TILE_HANDLER_ROW_C },
    { 0x97CCu, TILE_HANDLER_ROW_D }, { 0x98FDu, TILE_HANDLER_STEP_TWICE }, { 0x9906u, TILE_HANDLER_ROW_OFFSET }, { 0x9914u, TILE_HANDLER_STEP_OFFSET },
    { 0x991Fu, TILE_HANDLER_ROW_E }, { 0x9970u, TILE_HANDLER_NUDGE }, { 0x9975u, TILE_HANDLER_LIFT_7 }, { 0x997Fu, TILE_HANDLER_LIFT_6 },
    { 0x9989u, TILE_HANDLER_LIFT_5 }, { 0x9993u, TILE_HANDLER_LIFT_4 }, { 0x999Du, TILE_HANDLER_LIFT_3 }, { 0x99A7u, TILE_HANDLER_LIFT_2 },
    { 0x99B1u, TILE_HANDLER_LIFT_1 },
};

TileHandler tile_handler(uint8_t attribute)
{
    uint16_t address;

    if (attribute < TILE_FIRST_HANDLED || attribute - TILE_FIRST_HANDLED >= (int)TILE_HANDLED_KINDS)
        return TILE_HANDLER_NO_HANDLER;
    address = bank_word(BANK_STAGE_OVERLAY, (uint16_t)(stage_overlay_place(TILE_HANDLER_TABLE) + 2u * (attribute - TILE_FIRST_HANDLED)));
    for (unsigned i = 0; i < sizeof tile_handlers / sizeof tile_handlers[0]; i++)
        if (stage_overlay_place(tile_handlers[i].address) == address)
            return tile_handlers[i].handler;
    return TILE_HANDLER_NO_HANDLER;
}

static const uint16_t tile_tables[] = {
    [TILE_TABLE_HALF_STEPS_A] = 0x97DDu, [TILE_TABLE_HALF_STEPS_B] = 0x97E5u, [TILE_TABLE_STEPS_C] = 0x97EDu,
    [TILE_TABLE_ROWS_A] = 0x97F5u, [TILE_TABLE_ROWS_B] = 0x9835u, [TILE_TABLE_STEPS_D] = 0x9875u,
    [TILE_TABLE_ROWS_C] = 0x987Du, [TILE_TABLE_ROWS_D] = 0x98BDu, [TILE_TABLE_ROWS_E] = 0x9930u,
    [TILE_TABLE_OFFSETS] = 0x9968u,
};

uint8_t tile_table_byte(TileTable table, uint8_t index)
{
    return bank_byte(BANK_STAGE_OVERLAY, (uint16_t)(stage_overlay_place(tile_tables[table]) + index));
}

/* ---- the objects the death of an enemy leaves (kinds $9B to $9E: StepFallingItem, 0519:36D) ---- */
#define DEBRIS_SPEEDS 0xA3B1u           /* the Y speed, low then high byte, by the kind less $9B */
#define DEBRIS_LISTS 0xA3B9u            /* a word by the kind less $9B: its animation list */

uint16_t debris_speed(uint8_t index)
{
    const uint8_t *at = object_bytes((uint16_t)(DEBRIS_SPEEDS + index));

    return (uint16_t)(at[0] | at[1] << 8);
}

const uint8_t *debris_list(uint8_t index)
{
    return list_by_word(DEBRIS_LISTS, index >> 1);
}

/* ---- kind $29, the boss's fireball (025C:2C9 and its states: src/rondo/object/enemies_l8_st13.c, stage_pickups.c) ---- */
#define FIREBALL_LIST_FLY 0xBB69u       /* the list its flying states step */
#define FIREBALL_LIST_FALL 0xBC98u
#define FIREBALL_LIST_END 0xBCCCu
#define FIREBALL_HIT_VALUES 0xBBE5u     /* four values, picked at random: what its hit sets in the boss */

const uint8_t *fireball_list(FireballList which)
{
    switch (which) {
    case FIREBALL_LIST_FLY_STEP: return object_bytes(FIREBALL_LIST_FLY);
    case FIREBALL_LIST_FALL_STEP: return object_bytes(FIREBALL_LIST_FALL);
    case FIREBALL_LIST_END_STEP: return object_bytes(FIREBALL_LIST_END);
    }
    return object_bytes(FIREBALL_LIST_FLY);
}

uint8_t fireball_hit_value(unsigned pick)
{
    return object_bytes(FIREBALL_HIT_VALUES)[pick];
}

/* ---- the objects' terrain lookups (TerrainLookupB, 024F:5AB, and the probes of src/rondo/object/sensing.c) ---- */
/* TerrainLookupB (024F:5AB, the stage overlay's code): LDA table,Y with the table's address as its operand at $95AE. Each stage's copy
   names its own objects' overlay table (stage 1's $C11F, stage 2's $CBE0, stage 12's $D09B ..., checked on the disc for every
   stage), so it is read from the loaded copy: a word per probe, each pointing to four columns of four bytes. */
#define OBJECT_PROBES_OPERAND 0x95AEu
#define PROBE_COLUMN_BYTES 4u
#define PROBE_ABSENT 0x80u              /* a column whose X offset high byte is this reads as nothing */
#define WALL_PUSH_TABLE 0x62C3u         /* the resident kernel's: pixels out of a wall by depth */

ObjectProbeColumn object_probe_column(unsigned probe, unsigned column)
{
    uint16_t probes = bank_word(BANK_STAGE_OVERLAY, stage_overlay_place(OBJECT_PROBES_OPERAND));
    const uint8_t *entry = object_bytes((uint16_t)(probes + 2u * (uint8_t)probe));
    const uint8_t *c = object_bytes((uint16_t)(entry[0] | entry[1] << 8)) + column * PROBE_COLUMN_BYTES;
    ObjectProbeColumn p;

    p.present = c[1] != PROBE_ABSENT;
    p.dx = (uint16_t)(c[0] | c[1] << 8);
    p.dy = (uint16_t)(c[2] | c[3] << 8);
    return p;
}

uint8_t wall_push_pixels(uint8_t depth)
{
    return kernel8(WALL_PUSH_TABLE + depth);
}

/* The stream calls met (the stream's first bank, bank 7, holds the four sectors before the objects' overlay: stage 5's 0935 to 0938,
   stage 10's 1015 to 1018, stage 11's 1175 to 1178; the bank byte and the code checked on the disc). */
StreamCall stream_call_target(uint16_t address)
{
    if (selected_overlay == OVERLAY_SECTOR_0939 && address == 0xBFF2u)
        return STREAM_CALL_RASTER_STAGE_1;
    if (selected_overlay == OVERLAY_SECTOR_0BF9 && address == 0xBA9Fu)   /* stage 7's: LDA #1, STA $3250, RTS (0BF8:29F on the disc) */
        return STREAM_CALL_PLAYER_HITBOX_ON;
    if (selected_overlay == OVERLAY_SECTOR_1619 && address == 0xBC38u)   /* stage $0E's: LDA $9F, BEQ, LDA $2C09, CLC, ADC #8, STA $2C09 (1618:438) */
        return STREAM_CALL_MARIA_NUDGE_41;
    if (selected_overlay == OVERLAY_SECTOR_07D9 && address == 0xBD8Bu)   /* stage 4's: LDA #1, STA $92, RTS (07D8:58B on the disc) */
        return STREAM_CALL_FIELD92_1;
    if (selected_overlay == OVERLAY_SECTOR_0A99 && address == 0xDFF8u)   /* stage 6's: LDA #1, STA $9E, RTS (bank $74 at $1FF8, read in the running original) */
        return STREAM_CALL_RASTER_STAGE_1;
    if (selected_overlay == OVERLAY_SECTOR_1019) {
        if (address == 0xBCD7u)
            return STREAM_CALL_SOUND_58;
        if (address == 0xBCDCu)
            return STREAM_CALL_MUSIC_FADE;
    }
    if (selected_overlay == OVERLAY_SECTOR_1179) {
        if (address == 0xBE7Au)
            return STREAM_CALL_SOUND_58;
        if (address == 0xBE7Fu)
            return STREAM_CALL_MUSIC_FADE;
    }
    return STREAM_CALL_UNKNOWN;
}
