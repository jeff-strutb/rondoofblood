/*
 * stage9_tables.c: the tables of stage 9's objects' overlay (stage9_tables.h), at the addresses the original's code read them at,
 * in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage9_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

#define TOSS_LISTS 0xCE4Au              /* a list's address by its index */
#define CHAIN_HANG_LIST 0xC14Bu
#define CHAIN_END_LIST 0xC150u
#define CHAIN_SWING_LIST 0xC16Au
#define SHARDS 0xC065u                  /* six bytes a shard */
#define SHARD_FRAMES 0xC0CEu

const uint8_t *stage9_toss_list(unsigned index)
{
    return overlay_bytes(word_of(overlay_bytes(TOSS_LISTS) + (uint8_t)(index << 1)));
}

const uint8_t *stage9_chain_hang_list(void) { return overlay_bytes(CHAIN_HANG_LIST); }
const uint8_t *stage9_chain_end_list(void) { return overlay_bytes(CHAIN_END_LIST); }
const uint8_t *stage9_chain_swing_list(void) { return overlay_bytes(CHAIN_SWING_LIST); }

Stage9Shard stage9_shard(unsigned piece)
{
    const uint8_t *p = overlay_bytes(SHARDS) + (uint8_t)(piece * 6u);
    Stage9Shard s = { p[0], p[1], (int16_t)(p[2] << 8 | p[3]), (int16_t)(p[4] << 8 | p[5]) };

    return s;
}

uint8_t stage9_shard_frame(unsigned choice) { return overlay_bytes(SHARD_FRAMES)[choice & 0xFFu]; }

#define HANGER_LIST 0xC767u
#define HANGER_KINDS 0xC770u

const uint8_t *stage9_hanger_list(void) { return overlay_bytes(HANGER_LIST); }
uint8_t stage9_hanger_shed_kind(unsigned pick) { return overlay_bytes(HANGER_KINDS)[pick & 0x0Fu]; }

#define SIDE_LIST 0xC417u
#define SIDE_WAITS 0xC420u
#define SIDE_RISES 0xC424u

uint8_t stage9_side_wait(unsigned pick) { return overlay_bytes(SIDE_WAITS)[pick & 0xFFu]; }
uint8_t stage9_side_rise_high(unsigned pick) { return overlay_bytes(SIDE_RISES)[pick & 0xFFu]; }
const uint8_t *stage9_side_list(void) { return overlay_bytes(SIDE_LIST); }

#define RAFT_WAVE_STEPS 0xB94Fu         /* words */
#define RAFT_BOB_STEPS 0xB91Cu
#define RAFT_SWING_AMPLITUDES 0xBAB6u   /* words */
#define RAFT_SWING_RATES 0xBABAu        /* words */

int16_t stage9_raft_wave_step(unsigned step)
{
    return (int16_t)word_of(overlay_bytes(RAFT_WAVE_STEPS) + (uint8_t)((step & 0x0Fu) << 1));
}

uint8_t stage9_raft_bob_step(unsigned step) { return overlay_bytes(RAFT_BOB_STEPS)[step & 0xFFu]; }

uint16_t stage9_raft_swing_amplitude(unsigned arg)
{
    return word_of(overlay_bytes(RAFT_SWING_AMPLITUDES) + (uint8_t)(arg << 1));
}

uint16_t stage9_raft_swing_rate(unsigned arg)
{
    return word_of(overlay_bytes(RAFT_SWING_RATES) + (uint8_t)(arg << 1));
}

#define BELL_LIST 0xB42Cu
#define BELL_SLOPES 0xB61Bu             /* words */
#define BELL_PATH 0xB6CFu               /* words */

const uint8_t *stage9_bell_list(void) { return overlay_bytes(BELL_LIST); }
uint16_t stage9_bell_slope(unsigned path) { return word_of(overlay_bytes(BELL_SLOPES) + (uint8_t)(path << 1)); }
uint16_t stage9_bell_path_end(unsigned path) { return word_of(overlay_bytes(BELL_PATH) + (uint8_t)(path << 1)); }

#define FLYER_SPIN_LIST 0xC52Du
#define FLYER_WAIT_LIST 0xC56Eu

const uint8_t *stage9_flyer_spin_list(void) { return overlay_bytes(FLYER_SPIN_LIST); }
const uint8_t *stage9_flyer_wait_list(void) { return overlay_bytes(FLYER_WAIT_LIST); }

#define WALKER_END_LIST 0xC566u
#define WALKER_SIDES 0xC4F2u            /* four bytes a side: X, X speed */
#define WALKER_HEIGHTS 0xC4FAu
#define RIDER_WATCH_LIST 0xC846u
#define RIDER_ACTS 0xC8ADu
#define RIDER_ROWS 0xC934u              /* the first row by facing */
#define RIDER_SPEEDS 0xC936u            /* four bytes a row: X then Y speed */
#define RIDER_FRAMES 0xC97Cu

const uint8_t *stage9_walker_end_list(void) { return overlay_bytes(WALKER_END_LIST); }
uint16_t stage9_walker_side_x(unsigned side) { return word_of(overlay_bytes(WALKER_SIDES) + ((side & 1u) << 2)); }
int16_t stage9_walker_side_vx(unsigned side) { return (int16_t)word_of(overlay_bytes(WALKER_SIDES) + ((side & 1u) << 2) + 2u); }
uint8_t stage9_walker_height(unsigned pick) { return overlay_bytes(WALKER_HEIGHTS)[pick & 0x07u]; }
const uint8_t *stage9_rider_watch_list(void) { return overlay_bytes(RIDER_WATCH_LIST); }
uint8_t stage9_rider_act(unsigned sixteenths) { return overlay_bytes(RIDER_ACTS)[sixteenths & 0x0Fu]; }

static unsigned rider_row(unsigned facing_left, unsigned act)
{
    return (uint8_t)(overlay_bytes(RIDER_ROWS)[facing_left & 0xFFu] + (uint8_t)(act << 2));
}

int16_t stage9_rider_vx(unsigned facing_left, unsigned act)
{
    return (int16_t)word_of(overlay_bytes(RIDER_SPEEDS) + rider_row(facing_left, act));
}

int16_t stage9_rider_vy(unsigned facing_left, unsigned act)
{
    return (int16_t)word_of(overlay_bytes(RIDER_SPEEDS) + rider_row(facing_left, act) + 2u);
}

uint8_t stage9_rider_frame(unsigned rising) { return overlay_bytes(RIDER_FRAMES)[rising & 1u]; }

#define DOOR_FRAMES 0xB094u

uint8_t stage9_door_frame(unsigned section) { return overlay_bytes(DOOR_FRAMES)[section & 0xFFu]; }

#define LEAP_SPEEDS 0xCDDFu             /* words */
#define LEAP_LIST 0xCBD1u

int16_t stage9_leap_vx(unsigned band) { return (int16_t)word_of(overlay_bytes(LEAP_SPEEDS) + (uint8_t)(band << 1)); }
const uint8_t *stage9_leap_list(void) { return overlay_bytes(LEAP_LIST); }

#define DIVER_SPOTS 0xC9E7u             /* words */
#define DIVER_LIST 0xCB20u
#define DIVER_LIST_PLAIN 0xCB29u
#define DIVER_BOXES 0xCB0Au             /* two bytes a frame: X, Y */
#define DIVER_PACES 0xCB32u
#define DIVER_TURNS 0xCB34u
#define DIVER_HOPS 0xCB36u
#define DIVER_DIVES 0xCB53u
#define DIVER_DRIFTS 0xCB84u
#define DIVER_LISTS 0xCB9Bu             /* words */
#define DIVER_WAITS 0xCC9Au
#define DIVER_LEAPS 0xCCE5u
#define DIVER_PIECES 0xCD74u            /* eight bytes a piece */
#define AMBUSHER_LIST 0xC223u

uint16_t stage9_diver_spot_x(unsigned spot) { return word_of(overlay_bytes(DIVER_SPOTS) + ((spot & 3u) << 1)); }
const uint8_t *stage9_diver_pace_list(bool argued) { return overlay_bytes(argued ? DIVER_LIST : DIVER_LIST_PLAIN); }
uint8_t stage9_diver_box_dx(unsigned frame_step) { return overlay_bytes(DIVER_BOXES)[(uint8_t)(frame_step << 1)]; }
uint8_t stage9_diver_box_dy(unsigned frame_step) { return overlay_bytes(DIVER_BOXES)[(uint8_t)((frame_step << 1) + 1u)]; }
uint8_t stage9_diver_pace_high(unsigned facing_left) { return overlay_bytes(DIVER_PACES)[facing_left & 0xFFu]; }
uint8_t stage9_diver_turn_high(unsigned facing_left) { return overlay_bytes(DIVER_TURNS)[facing_left & 0xFFu]; }
uint8_t stage9_diver_hop_high(unsigned step) { return overlay_bytes(DIVER_HOPS)[step & 0xFFu]; }
uint8_t stage9_diver_dive_high(unsigned frame_step) { return overlay_bytes(DIVER_DIVES)[frame_step & 0xFFu]; }
uint8_t stage9_diver_drift_high(unsigned side) { return overlay_bytes(DIVER_DRIFTS)[side & 0xFFu]; }
const uint8_t *stage9_diver_list(unsigned pick) { return overlay_bytes(word_of(overlay_bytes(DIVER_LISTS) + ((pick & 3u) << 1))); }
uint8_t stage9_diver_wait(unsigned throws) { return overlay_bytes(DIVER_WAITS)[throws & 0x03u]; }
uint8_t stage9_diver_leap_high(unsigned half) { return overlay_bytes(DIVER_LEAPS)[half & 1u]; }

Stage9Piece stage9_diver_piece(unsigned piece)
{
    const uint8_t *p = overlay_bytes(DIVER_PIECES) + (uint8_t)(piece << 3);
    Stage9Piece s = { p[0], p[1], (int16_t)(p[2] << 8 | p[3]), (int16_t)(p[4] << 8 | p[5]) };

    return s;
}

const uint8_t *stage9_ambusher_list(void) { return overlay_bytes(AMBUSHER_LIST); }

#define HOPPER_BOXES 0xCE8Fu            /* four bytes a row */
#define HOPPER_WATCH_LIST 0xCECFu
#define HOPPER_PHASES 0xCF0Eu
#define HOPPER_AIR_LISTS 0xCFA7u        /* words */
#define HOPPER_REST_LIST_A 0xCFD3u
#define HOPPER_REST_LIST_B 0xCFEDu

Stage9Box stage9_hopper_box(unsigned frame_step)
{
    const uint8_t *p = overlay_bytes(HOPPER_BOXES) + (uint8_t)(frame_step << 2);
    Stage9Box box = { p[0], p[1], p[2], p[3] };

    return box;
}

const uint8_t *stage9_hopper_watch_list(void) { return overlay_bytes(HOPPER_WATCH_LIST); }
uint8_t stage9_hopper_phase(unsigned pick) { return overlay_bytes(HOPPER_PHASES)[pick & 0x0Fu]; }
const uint8_t *stage9_hopper_air_list(unsigned hop) { return overlay_bytes(word_of(overlay_bytes(HOPPER_AIR_LISTS) + (uint8_t)(hop << 1))); }
const uint8_t *stage9_hopper_rest_list(unsigned which) { return overlay_bytes(which ? HOPPER_REST_LIST_B : HOPPER_REST_LIST_A); }

#define SWOOPER_SPARKS 0xD146u          /* four bytes a spark */
#define SWOOPER_LISTS 0xD1B1u           /* words */
#define SWOOPER_STATES 0xD20Au
#define SWOOPER_ROWS 0xD289u            /* four bytes a row */
#define SWOOPER_PULLS 0xD36Fu           /* words */
#define SWOOPER_AWAY 0xD422u            /* two bytes a side, high byte first */
#define SWOOPER_DELAYS 0xD426u

Stage9Spark stage9_swooper_spark(unsigned spark)
{
    const uint8_t *p = overlay_bytes(SWOOPER_SPARKS) + (uint8_t)(spark << 2);
    Stage9Spark s = { p[0], p[1], p[2], p[3] };

    return s;
}

const uint8_t *stage9_swooper_list(unsigned pick) { return overlay_bytes(word_of(overlay_bytes(SWOOPER_LISTS) + (uint8_t)(pick << 1))); }
uint8_t stage9_swooper_state(unsigned pick) { return overlay_bytes(SWOOPER_STATES)[pick & 0x0Fu]; }
int16_t stage9_swooper_row_vx(unsigned row) { return (int16_t)word_of(overlay_bytes(SWOOPER_ROWS) + (uint8_t)(row << 2)); }
int16_t stage9_swooper_row_vy(unsigned row) { return (int16_t)word_of(overlay_bytes(SWOOPER_ROWS) + (uint8_t)((row << 2) + 2u)); }
int16_t stage9_swooper_pull(unsigned side) { return (int16_t)word_of(overlay_bytes(SWOOPER_PULLS) + ((side & 1u) << 1)); }

int16_t stage9_swooper_away(unsigned side)
{
    const uint8_t *p = overlay_bytes(SWOOPER_AWAY) + ((side & 1u) << 1);

    return (int16_t)(p[0] << 8 | p[1]);
}

uint8_t stage9_swooper_delay(unsigned pick) { return overlay_bytes(SWOOPER_DELAYS)[pick & 0x07u]; }

#define HOVERER_SIDES 0xDAEBu           /* four bytes a side: speed, X */
#define HOVERER_HEIGHTS 0xDAF3u
#define HOVERER_LIST 0xDB5Du
#define HOVERER_SWOOPS 0xDB66u          /* four bytes a pick: X, Y speed */
#define FALL_CLEAR_LIST 0xD9F5u

int16_t stage9_hoverer_vx(unsigned side) { return (int16_t)word_of(overlay_bytes(HOVERER_SIDES) + ((side & 1u) << 2)); }
uint16_t stage9_hoverer_x(unsigned side) { return word_of(overlay_bytes(HOVERER_SIDES) + ((side & 1u) << 2) + 2u); }
uint8_t stage9_hoverer_y(unsigned pick) { return overlay_bytes(HOVERER_HEIGHTS)[pick & 0x03u]; }
const uint8_t *stage9_hoverer_list(void) { return overlay_bytes(HOVERER_LIST); }
int16_t stage9_hoverer_swoop_vx(unsigned pick) { return (int16_t)word_of(overlay_bytes(HOVERER_SWOOPS) + ((pick & 7u) << 2)); }
int16_t stage9_hoverer_swoop_vy(unsigned pick) { return (int16_t)word_of(overlay_bytes(HOVERER_SWOOPS) + ((pick & 7u) << 2) + 2u); }
const uint8_t *stage9_fall_clear_list(void) { return overlay_bytes(FALL_CLEAR_LIST); }

#define RISER_WEAVES 0xD640u
#define RISER_XS 0xD66Au
#define RISER_YS 0xD672u
#define RISER_DRIFTS 0xD695u            /* words */
#define RISER_LONG_WAITS 0xD747u        /* words */
#define RISER_WEAVE_LIST 0xD757u
#define RISER_RISE_LIST 0xD7A4u
#define RISER_WALK_LIST 0xD81Au
#define RISER_WALK_SPEEDS 0xD869u       /* words */
#define RISER_CHOICES 0xD8D2u
#define RISER_SLIDE_SPEEDS 0xD8E2u      /* words */
#define RISER_SPAWN_LIST 0xD90Eu
#define RISER_BOUNCES 0xD94Au           /* words */
#define RISER_DRAGS 0xD9B0u             /* words */

static int16_t word_by(uint16_t table, unsigned index) { return (int16_t)word_of(overlay_bytes(table) + (uint8_t)(index << 1)); }

uint8_t stage9_riser_weave(unsigned pick) { return overlay_bytes(RISER_WEAVES)[pick & 0x03u]; }
uint8_t stage9_riser_x(unsigned pick) { return overlay_bytes(RISER_XS)[pick & 0x07u]; }
uint8_t stage9_riser_y(unsigned pick) { return overlay_bytes(RISER_YS)[pick & 0x03u]; }
int16_t stage9_riser_drift(unsigned scroll_left) { return word_by(RISER_DRIFTS, scroll_left & 1u); }
uint16_t stage9_riser_long_wait(unsigned pick) { return word_of(overlay_bytes(RISER_LONG_WAITS) + (pick & 0x0Eu)); }
const uint8_t *stage9_riser_weave_list(void) { return overlay_bytes(RISER_WEAVE_LIST); }
const uint8_t *stage9_riser_rise_list(void) { return overlay_bytes(RISER_RISE_LIST); }
const uint8_t *stage9_riser_walk_list(void) { return overlay_bytes(RISER_WALK_LIST); }
int16_t stage9_riser_walk_vx(unsigned facing_left) { return word_by(RISER_WALK_SPEEDS, facing_left); }
uint8_t stage9_riser_choice(unsigned pick) { return overlay_bytes(RISER_CHOICES)[pick & 0x0Fu]; }
int16_t stage9_riser_slide_vx(unsigned facing_left) { return word_by(RISER_SLIDE_SPEEDS, facing_left); }
const uint8_t *stage9_riser_spawn_list(void) { return overlay_bytes(RISER_SPAWN_LIST); }
int16_t stage9_riser_bounce_vy(unsigned bounce) { return word_by(RISER_BOUNCES, bounce); }
int16_t stage9_riser_drag(unsigned facing_left) { return word_by(RISER_DRAGS, facing_left); }

#define SIDE_HOPPER_LIST 0xD0B8u
#define SIDE_HOPPER_XS 0xD0BDu          /* words */
#define SIDE_HOPPER_DRAGS 0xD0C1u       /* words */

const uint8_t *stage9_side_hopper_list(void) { return overlay_bytes(SIDE_HOPPER_LIST); }
uint16_t stage9_side_hopper_x(unsigned side) { return word_of(overlay_bytes(SIDE_HOPPER_XS) + ((side & 1u) << 1)); }
int16_t stage9_side_hopper_drag(unsigned facing_left) { return (int16_t)word_of(overlay_bytes(SIDE_HOPPER_DRAGS) + (uint8_t)(facing_left << 1)); }

#define SWITCH_STEP_LIST 0xDD25u
#define SWITCH_RELEASES 0xDDF0u
#define SWITCH_RELEASES_BY_ITEM 0xDDF4u

const uint8_t *stage9_switch_step_list(void) { return overlay_bytes(SWITCH_STEP_LIST); }
uint8_t stage9_switch_release_kind(unsigned switches) { return overlay_bytes(SWITCH_RELEASES)[switches & 0xFFu]; }
uint8_t stage9_switch_release_by_item(unsigned holds_item_7) { return overlay_bytes(SWITCH_RELEASES_BY_ITEM)[holds_item_7 & 1u]; }

#define WATER_BANK 0x0Cu                /* the stage's bank 12, mapped at $C000 */
#define WATER_BANK_BASE 0xC000u

typedef struct RippleTables {
    uint16_t x_lo, x_hi, y_lo, y_hi, cells_up, cells_down;
} RippleTables;

static const RippleTables ripple_sets[2] = {
    { 0xD4FCu, 0xD513u, 0xD52Au, 0xD541u, 0xD5F6u, 0xD5C8u },
    { 0xD7ADu, 0xD7C1u, 0xD7D5u, 0xD7E9u, 0xD825u, 0xD7FDu },
};

static uint8_t water_byte(uint16_t address)
{
    return object_bank_window(WATER_BANK)[(uint16_t)(address - WATER_BANK_BASE) & 0x1FFFu];
}

uint16_t stage9_ripple_dx(bool second_set, unsigned column)
{
    const RippleTables *t = &ripple_sets[second_set ? 1 : 0];

    return (uint16_t)(water_byte((uint16_t)(t->x_lo + column)) | water_byte((uint16_t)(t->x_hi + column)) << 8);
}

uint16_t stage9_ripple_dy(bool second_set, unsigned column)
{
    const RippleTables *t = &ripple_sets[second_set ? 1 : 0];

    return (uint16_t)(water_byte((uint16_t)(t->y_lo + column)) | water_byte((uint16_t)(t->y_hi + column)) << 8);
}

unsigned stage9_ripple_cells(bool second_set, bool up, unsigned column, uint16_t *out, unsigned max)
{
    const RippleTables *t = &ripple_sets[second_set ? 1 : 0];
    uint16_t table = (uint16_t)((up ? t->cells_up : t->cells_down) + (uint8_t)(column << 1));
    uint16_t at = (uint16_t)(water_byte(table) | water_byte((uint16_t)(table + 1u)) << 8);
    unsigned n = 0;

    for (;;) {
        uint8_t low = water_byte(at);

        if (low == 0xFF || n >= max)
            return n;
        out[n++] = (uint16_t)(low | water_byte((uint16_t)(at + 1u)) << 8);
        at = (uint16_t)(at + 2u);
    }
}

#define MESSAGE_TEXTS 0xDA19u           /* words, in bank 12 */
#define MESSAGE_GLYPH_PLACES 0xDB53u    /* words, in bank 12 */

static uint16_t water_word(uint16_t address)
{
    return (uint16_t)(water_byte(address) | water_byte((uint16_t)(address + 1u)) << 8);
}

uint16_t stage9_message_text(uint8_t arg) { return water_word((uint16_t)(MESSAGE_TEXTS + (uint8_t)(arg << 1))); }
uint16_t stage9_message_code(uint16_t place) { return (uint16_t)(water_byte(place) << 8 | water_byte((uint16_t)(place + 1u))); }
uint16_t stage9_message_next(uint16_t place) { return (uint16_t)(place + 2u); }
TileWord stage9_message_glyph_place(uint8_t glyph) { return tile_word_of(water_word((uint16_t)(MESSAGE_GLYPH_PLACES + (uint8_t)(glyph << 1)))); }

#define RING_LIST 0xC780u

const uint8_t *stage9_ring_list(void) { return overlay_bytes(RING_LIST); }

#define WALKER_VX 0xDA5Bu               /* words */
#define WALKER_LIST 0xDA5Fu
#define PIECE_KINDS 0xD542u

int16_t stage9_walker_vx(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(WALKER_VX) + (uint8_t)(facing_left << 1));
}

const uint8_t *stage9_walker_list(void) { return overlay_bytes(WALKER_LIST); }
uint8_t stage9_piece_kind(unsigned count) { return overlay_bytes(PIECE_KINDS)[count & 0x07u]; }
