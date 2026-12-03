/*
 * stage12_more_tables.c: the tables of stage 12's objects' overlay (stage12_more_tables.h), at the addresses the original's code read
 * them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage12_more_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

/* ---- kind $23 ---- */
#define ARENA_HOLD_LIST 0xB168u
#define ARENA_SHOOT_LIST 0xB1B4u

const uint8_t *stage12_arena_hold_list(void) { return overlay_bytes(ARENA_HOLD_LIST); }
const uint8_t *stage12_arena_shoot_list(void) { return overlay_bytes(ARENA_SHOOT_LIST); }

/* ---- kind $25 ---- */
#define TOSS_COUNTS 0xB387u
#define TOSS_SPEEDS 0xB38Fu             /* X then Y, a pair an entry */

uint8_t stage12_toss_count(unsigned entry) { return overlay_bytes(TOSS_COUNTS)[entry & 0xFFu]; }
uint8_t stage12_toss_vx(unsigned entry) { return overlay_bytes(TOSS_SPEEDS)[(entry << 1) & 0xFFu]; }
uint8_t stage12_toss_vy(unsigned entry) { return overlay_bytes(TOSS_SPEEDS)[((entry << 1) & 0xFFu) + 1u]; }

/* ---- kind $27 ---- */
#define RUSH_ADPCM 0xB041u
#define RUSH_KINDS 0xB047u
#define RUSH_SCRIPTS 0xB04Cu

uint8_t stage12_rush_adpcm(unsigned boss) { return overlay_bytes(RUSH_ADPCM)[boss & 0xFFu]; }
uint8_t stage12_rush_kind(unsigned boss) { return overlay_bytes(RUSH_KINDS)[boss & 0xFFu]; }
uint8_t stage12_rush_script(unsigned boss) { return overlay_bytes(RUSH_SCRIPTS)[boss & 0xFFu]; }

/* ---- kind $28 ---- */
#define BOSS_FLASH_LIST 0xB4A3u
#define BOSS_SPAWN_LIST 0xB5A6u
#define BOSS_BOX_LIST 0xB5E5u
#define BOSS_MOVE_LIST 0xB682u
#define BOSS_END_LIST 0xB763u
#define BOSS_FLICKER_MASKS 0xB49Bu
#define BOSS_POINTS 0xB523u             /* X then Y, a byte each, a pair a pick */
#define BOSS_RATES 0xB52Bu
#define BOSS_CYCLE 0xB570u
#define BOSS_THROW_COUNTS 0xB816u
#define BOSS_THROW_SPEEDS 0xB81Eu       /* X then Y, a pair an entry */

const uint8_t *stage12_boss_flash_list(void) { return overlay_bytes(BOSS_FLASH_LIST); }
const uint8_t *stage12_boss_spawn_list(void) { return overlay_bytes(BOSS_SPAWN_LIST); }
const uint8_t *stage12_boss_box_list(void) { return overlay_bytes(BOSS_BOX_LIST); }
const uint8_t *stage12_boss_move_list(void) { return overlay_bytes(BOSS_MOVE_LIST); }
const uint8_t *stage12_boss_end_list(void) { return overlay_bytes(BOSS_END_LIST); }
uint8_t stage12_boss_flicker_mask(unsigned sixteenth) { return overlay_bytes(BOSS_FLICKER_MASKS)[sixteenth & 0xFFu]; }
uint16_t stage12_boss_point_x(unsigned pick) { return overlay_bytes(BOSS_POINTS)[(pick << 1) & 0xFFu]; }
uint16_t stage12_boss_point_y(unsigned pick) { return overlay_bytes(BOSS_POINTS)[((pick << 1) & 0xFFu) + 1u]; }
uint8_t stage12_boss_rate(unsigned pick) { return overlay_bytes(BOSS_RATES)[pick & 0xFFu]; }
uint8_t stage12_boss_cycle(unsigned place) { return overlay_bytes(BOSS_CYCLE)[place & 0xFFu]; }
uint8_t stage12_boss_throw_count(unsigned entry) { return overlay_bytes(BOSS_THROW_COUNTS)[entry & 0xFFu]; }
uint8_t stage12_boss_throw_vx(unsigned entry) { return overlay_bytes(BOSS_THROW_SPEEDS)[(entry << 1) & 0xFFu]; }
uint8_t stage12_boss_throw_vy(unsigned entry) { return overlay_bytes(BOSS_THROW_SPEEDS)[((entry << 1) & 0xFFu) + 1u]; }

/* ---- kind $2A ---- */
#define DEBRIS_FIRST_STEPS 0xB91Bu      /* X then Y whole speeds, a pair a number */
#define DEBRIS_SPEEDS 0xB935u           /* four bytes a number: the Y speed word, then two bytes nothing reads here */
#define DEBRIS_WAITS 0xB963u
#define DEBRIS_LIST 0xB9EAu
#define DEBRIS_STEPS 0xB9EFu            /* a word a number */
#define DEBRIS_LIFTS 0xBA07u            /* a word a number, its low byte read */

uint8_t stage12_debris_wait(unsigned number) { return overlay_bytes(DEBRIS_WAITS)[number & 0xFFu]; }
uint8_t stage12_debris_step_x(unsigned number) { return overlay_bytes(DEBRIS_FIRST_STEPS)[(number << 1) & 0xFFu]; }
uint8_t stage12_debris_step_y(unsigned number) { return overlay_bytes(DEBRIS_FIRST_STEPS)[((number << 1) & 0xFFu) + 1u]; }
int16_t stage12_debris_vy(unsigned number) { return (int16_t)word_of(overlay_bytes(DEBRIS_SPEEDS) + ((number << 2) & 0xFFu)); }
int16_t stage12_debris_step(unsigned number) { return (int16_t)word_of(overlay_bytes(DEBRIS_STEPS) + ((number << 1) & 0xFFu)); }
uint8_t stage12_debris_lift(unsigned number) { return overlay_bytes(DEBRIS_LIFTS)[(number << 1) & 0xFFu]; }
const uint8_t *stage12_debris_list(void) { return overlay_bytes(DEBRIS_LIST); }

/* ---- kind $2C ---- */
#define LEAD_WALK_LIST 0xBC88u
#define LEAD_WALK_SPEEDS 0xBC84u        /* words */
#define LEAD_FACING_ANGLES 0xBCD9u
#define LEAD_CYCLE 0xBD61u
#define LEAD_SPIT_LIST 0xBDA4u
#define LEAD_BOB_LIST 0xBDE4u
#define LEAD_LAUNCH_SPEEDS 0xBEE2u      /* a word each, its first byte read */
#define LEAD_CHARGE_LIST 0xBF4Eu
#define LEAD_CHARGE_SPEEDS 0xBF55u      /* words */
#define LEAD_FALL_LIST 0xBFA9u
#define LEAD_SCRIPT_COUNTS 0xBFDFu
#define LEAD_PATTERNS 0xC01Du           /* the pattern store's word address of each pattern, words */

const uint8_t *stage12_lead_walk_list(void) { return overlay_bytes(LEAD_WALK_LIST); }
int16_t stage12_lead_walk_speed(unsigned way) { return (int16_t)word_of(overlay_bytes(LEAD_WALK_SPEEDS) + ((way << 1) & 0xFFu)); }
uint8_t stage12_lead_facing_angle(unsigned facing) { return overlay_bytes(LEAD_FACING_ANGLES)[facing & 0xFFu]; }
uint8_t stage12_lead_cycle(unsigned place) { return overlay_bytes(LEAD_CYCLE)[place & 0xFFu]; }
const uint8_t *stage12_lead_spit_list(void) { return overlay_bytes(LEAD_SPIT_LIST); }
const uint8_t *stage12_lead_bob_list(void) { return overlay_bytes(LEAD_BOB_LIST); }
uint8_t stage12_lead_launch(unsigned facing) { return overlay_bytes(LEAD_LAUNCH_SPEEDS)[(facing << 1) & 0xFFu]; }
const uint8_t *stage12_lead_charge_list(void) { return overlay_bytes(LEAD_CHARGE_LIST); }
int16_t stage12_lead_charge_speed(unsigned facing) { return (int16_t)word_of(overlay_bytes(LEAD_CHARGE_SPEEDS) + ((facing << 1) & 0xFFu)); }
const uint8_t *stage12_lead_fall_list(void) { return overlay_bytes(LEAD_FALL_LIST); }
uint8_t stage12_lead_script_count(unsigned entry) { return overlay_bytes(LEAD_SCRIPT_COUNTS)[entry & 0xFFu]; }

TileWord stage12_lead_pattern_word(unsigned pattern, unsigned word)
{
    uint16_t address = (uint16_t)(word_of(overlay_bytes(LEAD_PATTERNS) + ((pattern << 1) & 0xFFu)) + word);

    return tile_word_of(address);
}

/* ---- kind $2D ---- */
#define STREAMER_FRAMES 0xC06Bu
#define STREAMER_LAGS 0xC0A9u
#define STREAMER_OFFSETS_FOLLOW 0xC0DFu /* the first state's: X by number * 4 + facing, Y two bytes on */
#define STREAMER_OFFSETS_TURN 0xC179u   /* the second state's */

uint8_t stage12_streamer_frame(unsigned number) { return overlay_bytes(STREAMER_FRAMES)[number & 0xFFu]; }
uint8_t stage12_streamer_lag(unsigned number) { return overlay_bytes(STREAMER_LAGS)[number & 0xFFu]; }

static const uint8_t *streamer_offsets(unsigned table)
{
    return overlay_bytes(table == 0 ? STREAMER_OFFSETS_FOLLOW : STREAMER_OFFSETS_TURN);
}

uint8_t stage12_streamer_offset_x(unsigned table, unsigned index) { return streamer_offsets(table)[index & 0xFFu]; }
uint8_t stage12_streamer_offset_y(unsigned table, unsigned index) { return streamer_offsets(table)[(index & 0xFFu) + 2u]; }

/* ---- kind $2F ---- */
#define SPIT_LIST 0xC1EEu
#define SPIT_STEPS 0xC1F5u
#define SPIT_SPEEDS 0xC1F7u             /* words */
#define SPIT_FLY_LIST 0xC20Au

const uint8_t *stage12_spit_list(void) { return overlay_bytes(SPIT_LIST); }
uint8_t stage12_spit_step(unsigned facing) { return overlay_bytes(SPIT_STEPS)[facing & 0xFFu]; }
int16_t stage12_spit_speed(unsigned facing) { return (int16_t)word_of(overlay_bytes(SPIT_SPEEDS) + ((facing << 1) & 0xFFu)); }
const uint8_t *stage12_spit_fly_list(void) { return overlay_bytes(SPIT_FLY_LIST); }

/* ---- kind $31 ---- */
#define WALKER1_ARMS_LIST 0xC445u
#define WALKER1_WALK_SPEEDS 0xC4D2u     /* words */
#define WALKER1_WALK_LISTS 0xC4D6u      /* a list's address (a word) by the state less 2 */
#define WALKER1_CYCLE 0xC570u
#define WALKER1_ROAR_LIST 0xC5A1u
#define WALKER1_SMALL_LIST 0xC5F4u
#define WALKER1_BIG_LIST 0xC63Eu
#define WALKER1_SHOOT_LIST 0xC68Au

const uint8_t *stage12_walker1_arms_list(void) { return overlay_bytes(WALKER1_ARMS_LIST); }

const uint8_t *stage12_walker1_walk_list(unsigned state)
{
    return overlay_bytes(word_of(overlay_bytes(WALKER1_WALK_LISTS) + (uint8_t)((state - 2u) << 1)));
}

int16_t stage12_walker1_walk_speed(unsigned way) { return (int16_t)word_of(overlay_bytes(WALKER1_WALK_SPEEDS) + ((way << 1) & 0xFFu)); }
uint8_t stage12_walker1_cycle(unsigned place) { return overlay_bytes(WALKER1_CYCLE)[place & 0xFFu]; }
const uint8_t *stage12_walker1_roar_list(void) { return overlay_bytes(WALKER1_ROAR_LIST); }
const uint8_t *stage12_walker1_small_list(void) { return overlay_bytes(WALKER1_SMALL_LIST); }
const uint8_t *stage12_walker1_big_list(void) { return overlay_bytes(WALKER1_BIG_LIST); }
const uint8_t *stage12_walker1_shoot_list(void) { return overlay_bytes(WALKER1_SHOOT_LIST); }

/* ---- kind $34 ---- */
#define CARRIER_PLACES 0xC81Du          /* four bytes an argument: X word, Y word */
#define CARRIER_SPEEDS 0xC86Eu          /* words */

uint16_t stage12_carrier_x(unsigned arg) { return word_of(overlay_bytes(CARRIER_PLACES) + ((arg << 2) & 0xFFu)); }
uint16_t stage12_carrier_y(unsigned arg) { return word_of(overlay_bytes(CARRIER_PLACES) + ((arg << 2) & 0xFFu) + 2u); }
int16_t stage12_carrier_vx(unsigned arg) { return (int16_t)word_of(overlay_bytes(CARRIER_SPEEDS) + ((arg << 1) & 0xFFu)); }

/* ---- kind $35 ---- */
#define SPINNER_ANGLES 0xC8E0u
#define SPINNER_TURNS 0xC8F0u
#define SPINNER_SPEEDS 0xC8F2u          /* words */
#define SPINNER_WAITS 0xC912u
#define SPINNER_LISTS 0xC9B9u           /* a list's address (a word) by the angle's bits 4 to 6 halved */

uint8_t stage12_spinner_angle(unsigned arg) { return overlay_bytes(SPINNER_ANGLES)[arg & 0xFFu]; }
uint8_t stage12_spinner_wait(unsigned arg) { return overlay_bytes(SPINNER_WAITS)[arg & 0xFFu]; }
uint16_t stage12_spinner_speed(unsigned arg) { return word_of(overlay_bytes(SPINNER_SPEEDS) + ((arg << 1) & 0xFFu)); }
uint8_t stage12_spinner_turn(unsigned pick) { return overlay_bytes(SPINNER_TURNS)[pick & 0xFFu]; }

const uint8_t *stage12_spinner_list(unsigned pick)
{
    return overlay_bytes(word_of(overlay_bytes(SPINNER_LISTS) + ((pick << 1) & 0xFFu)));
}

/* ---- kind $37 ---- */
#define WALKER2_WALK_LIST 0xCB85u
#define WALKER2_WALK_SPEEDS 0xCB81u     /* words */
#define WALKER2_CYCLE 0xCC12u
#define WALKER2_CHASE_LIST 0xCC4Bu
#define WALKER2_STRIKE_LIST 0xCC8Fu
#define WALKER2_LEAP_LIST 0xCCCDu
#define WALKER2_CRASH_LIST 0xCD11u
#define WALKER2_QUAKE_LIST 0xCD3Cu
#define WALKER2_LEVEL_Y 0xCD59u         /* words */
#define WALKER2_DRIP_PLACES 0xCD96u
#define WALKER2_SHOOT_LIST 0xCDCBu
#define WALKER2_FALL_LIST 0xCE19u
#define WALKER2_PATTERNS 0xCE92u        /* the pattern store's word address of each pattern, words */

const uint8_t *stage12_walker2_walk_list(void) { return overlay_bytes(WALKER2_WALK_LIST); }
int16_t stage12_walker2_walk_speed(unsigned way) { return (int16_t)word_of(overlay_bytes(WALKER2_WALK_SPEEDS) + ((way << 1) & 0xFFu)); }
uint8_t stage12_walker2_cycle(unsigned place) { return overlay_bytes(WALKER2_CYCLE)[place & 0xFFu]; }
const uint8_t *stage12_walker2_chase_list(void) { return overlay_bytes(WALKER2_CHASE_LIST); }
const uint8_t *stage12_walker2_strike_list(void) { return overlay_bytes(WALKER2_STRIKE_LIST); }
const uint8_t *stage12_walker2_leap_list(void) { return overlay_bytes(WALKER2_LEAP_LIST); }
const uint8_t *stage12_walker2_crash_list(void) { return overlay_bytes(WALKER2_CRASH_LIST); }
const uint8_t *stage12_walker2_quake_list(void) { return overlay_bytes(WALKER2_QUAKE_LIST); }
const uint8_t *stage12_walker2_shoot_list(void) { return overlay_bytes(WALKER2_SHOOT_LIST); }
const uint8_t *stage12_walker2_fall_list(void) { return overlay_bytes(WALKER2_FALL_LIST); }
uint16_t stage12_walker2_level_y(unsigned pick) { return word_of(overlay_bytes(WALKER2_LEVEL_Y) + ((pick << 1) & 0xFFu)); }
uint8_t stage12_walker2_drip_place(unsigned place) { return overlay_bytes(WALKER2_DRIP_PLACES)[place & 0xFFu]; }

TileWord stage12_walker2_pattern_word(unsigned pattern, unsigned word)
{
    uint16_t address = (uint16_t)(word_of(overlay_bytes(WALKER2_PATTERNS) + ((pattern << 1) & 0xFFu)) + word);

    return tile_word_of(address);
}
