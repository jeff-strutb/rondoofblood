/*
 * stage8_tables.c: the tables of stage 8's objects' overlay (stage8_tables.h), at the addresses the original's code read them at,
 * in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage8_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

#define LEAPER_LIST 0xB17Bu
#define LEAPER_CHOICES 0xB1B8u          /* sixteen bytes */
#define LEAPER_BLOCKS 0xB23Fu           /* the leaps' first byte for each facing */
#define LEAPER_LEAPS 0xB241u            /* four bytes a leap: X speed, then Y speed, low bytes first */
#define LEAPER_FRAMES 0xB284u           /* falling, then rising */

const uint8_t *stage8_leaper_list(void)
{
    return overlay_bytes(LEAPER_LIST);
}

uint8_t stage8_leaper_choice(unsigned distance_step)
{
    return overlay_bytes(LEAPER_CHOICES)[distance_step & 0x0Fu];
}

Stage8Speed stage8_leaper_leap(unsigned facing_left, unsigned leap)
{
    uint8_t at = (uint8_t)((uint8_t)(leap << 2) + overlay_bytes(LEAPER_BLOCKS)[facing_left & 1u]);
    const uint8_t *r = overlay_bytes(LEAPER_LEAPS) + at;
    Stage8Speed speed = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return speed;
}

uint8_t stage8_leaper_frame(bool rising)
{
    return overlay_bytes(LEAPER_FRAMES)[rising ? 1 : 0];
}


#define NEST_TURN_COLUMNS 0xBAACu
#define NEST_BOUNCES 0xBAEBu            /* a word each, low byte first */
#define NEST_OPEN_LIST 0xBB4Fu
#define NEST_HOME_LIST 0xBBDBu
#define NEST_BURST_WAITS 0xBA4Cu
#define WHIP_FRAMES 0xBC2Du
#define WHIP_PHASE_STEPS 0xBCB6u        /* a word each, low byte first */

uint8_t stage8_nest_turn_column(unsigned arg)
{
    return overlay_bytes(NEST_TURN_COLUMNS)[arg & 0x7Fu];
}

int16_t stage8_nest_bounce(unsigned bounce)
{
    return (int16_t)word_of(overlay_bytes(NEST_BOUNCES) + (uint8_t)(bounce << 1));
}

const uint8_t *stage8_nest_open_list(void)
{
    return overlay_bytes(NEST_OPEN_LIST);
}

const uint8_t *stage8_nest_home_list(void)
{
    return overlay_bytes(NEST_HOME_LIST);
}

uint8_t stage8_nest_burst_wait(unsigned piece)
{
    return overlay_bytes(NEST_BURST_WAITS)[piece % STAGE8_WHIP_PIECES];
}

uint8_t stage8_whip_frame(unsigned piece)
{
    return overlay_bytes(WHIP_FRAMES)[piece & 0xFFu];
}

uint16_t stage8_whip_phase_step(unsigned phase)
{
    return word_of(overlay_bytes(WHIP_PHASE_STEPS) + ((phase & 3u) << 1));
}

#define DECORATION_LIST 0xBD3Du

const uint8_t *stage8_decoration_list(void)
{
    return overlay_bytes(DECORATION_LIST);
}

#define GROWER_LIST 0xC1CEu
#define GROWER_HALF_HEIGHTS 0xC1C6u     /* from frame 3 */
#define GROWER_FIRST_FRAME 3u
#define RIDER_LIST 0xD9F0u

const uint8_t *stage8_grower_list(void)
{
    return overlay_bytes(GROWER_LIST);
}

uint8_t stage8_grower_half_height(uint8_t frame)
{
    return overlay_bytes(GROWER_HALF_HEIGHTS)[(uint8_t)(frame - GROWER_FIRST_FRAME)];
}

const uint8_t *stage8_rider_list(void)
{
    return overlay_bytes(RIDER_LIST);
}

static const uint16_t thrower_lists[STAGE8_THROWER_LISTS] = {
    [STAGE8_THROWER_WALK] = 0xC4F0u,
    [STAGE8_THROWER_THROW_A] = 0xC60Fu,
    [STAGE8_THROWER_THROW_B] = 0xC653u,
    [STAGE8_THROWER_THROW_C] = 0xC671u,
    [STAGE8_THROWER_STRIDE] = 0xC6B0u,
    [STAGE8_THROWER_DYING] = 0xC71Bu,
    [STAGE8_AXE_SPIN] = 0xC847u,
};

#define THROWER_FACING_STATES 0xC40Cu
#define THROWER_WALK_SPEEDS 0xC4ECu     /* a word each, low byte first */
#define THROWER_STRIDE_SPEEDS 0xC6C9u   /* a word each, low byte first */
#define THROWER_WAITS 0xC52Eu           /* eight for each start argument */
#define THROWER_MOVES 0xC5BDu           /* sixteen for each start argument */
#define THROWER_PART_KICKS 0xC8E4u      /* two bytes a frame from $1E: X, then Y */
#define THROWER_PART_FIRST_FRAME 0x1Eu
#define THROWER_BOUNCES 0xC70Du         /* a word each, low byte first */
#define THROWER_PIECE_COUNTS 0xC75Eu
#define THROWER_PIECE_KICKS 0xC766u     /* two bytes a count: X, then Y */
#define AXE_FIRST_KICKS 0xC811u         /* two bytes a throw: X, then Y */
#define AXE_SPEEDS 0xC7E1u              /* a word each, low byte first */
#define AXE_LOB_SPEEDS 0xC7E5u          /* a word each, low byte first */
#define AXE_RETURNS 0xC890u             /* four bytes a facing: the step, then the target, low bytes first */
#define PART_LEAP_HIGHS 0xC924u

const uint8_t *stage8_thrower_list(Stage8ThrowerList list)
{
    return overlay_bytes(thrower_lists[list]);
}

bool stage8_thrower_faces_in_state(uint8_t state)
{
    return overlay_bytes(THROWER_FACING_STATES)[state] != 0;
}

int16_t stage8_thrower_walk_speed(unsigned left)
{
    return (int16_t)word_of(overlay_bytes(THROWER_WALK_SPEEDS) + (uint8_t)(left << 1));
}

int16_t stage8_thrower_stride_speed(unsigned left)
{
    return (int16_t)word_of(overlay_bytes(THROWER_STRIDE_SPEEDS) + (uint8_t)(left << 1));
}

uint8_t stage8_thrower_wait(uint8_t arg, uint8_t count)
{
    return overlay_bytes(THROWER_WAITS)[(uint8_t)((uint8_t)(arg << 3) + (count & 7u))];
}

uint8_t stage8_thrower_move(uint8_t arg, uint8_t count)
{
    return overlay_bytes(THROWER_MOVES)[(uint8_t)((uint8_t)(arg << 4) + (count & 0x0Fu))];
}

static Stage8Kick kick_at(uint16_t place, uint8_t index)
{
    const uint8_t *r = overlay_bytes(place) + (uint8_t)(index << 1);
    Stage8Kick kick = { (int8_t)r[0], (int8_t)r[1] };

    return kick;
}

Stage8Kick stage8_thrower_part_kick(uint8_t frame)
{
    return kick_at(THROWER_PART_KICKS, (uint8_t)(frame - THROWER_PART_FIRST_FRAME));
}

int16_t stage8_thrower_bounce(unsigned bounce)
{
    return (int16_t)word_of(overlay_bytes(THROWER_BOUNCES) + (uint8_t)(bounce << 1));
}

uint8_t stage8_thrower_piece_count(unsigned index)
{
    return overlay_bytes(THROWER_PIECE_COUNTS)[index % STAGE8_DYING_PIECES];
}

Stage8Kick stage8_thrower_piece_kick(unsigned index)
{
    return kick_at(THROWER_PIECE_KICKS, (uint8_t)(index % STAGE8_DYING_PIECES));
}

Stage8Kick stage8_axe_first_kick(unsigned throw_kind)
{
    return kick_at(AXE_FIRST_KICKS, (uint8_t)throw_kind);
}

int16_t stage8_axe_speed(unsigned throw_kind)
{
    return (int16_t)word_of(overlay_bytes(AXE_SPEEDS) + (uint8_t)(throw_kind << 1));
}

int16_t stage8_axe_lob_speed(unsigned distance_step)
{
    return (int16_t)word_of(overlay_bytes(AXE_LOB_SPEEDS) + (uint8_t)(distance_step << 1));
}

Stage8Ease stage8_axe_return(unsigned left)
{
    const uint8_t *r = overlay_bytes(AXE_RETURNS) + (uint8_t)(left << 2);
    Stage8Ease ease = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return ease;
}

uint8_t stage8_part_leap_high(unsigned left)
{
    return overlay_bytes(PART_LEAP_HIGHS)[left & 0xFFu];
}

/* The list a table of list addresses (a word each, low byte first) names at `index`. */
static const uint8_t *list_at(uint16_t table, uint8_t index)
{
    return overlay_bytes(word_of(overlay_bytes(table) + (uint8_t)(index << 1)));
}

#define BONES_FIRST_FRAMES 0xCCC7u
#define BONES_RISE_LISTS 0xCD0Fu
#define BONES_WALK_SPEEDS 0xCDABu       /* four bytes a start argument: two words, low bytes first */
#define BONES_FALL_LISTS 0xCE34u
#define BONES_RISE_AGAIN_LISTS 0xCE38u
#define BONES_WALK_LIST 0xCDB3u
#define BONES_BOXES 0xCF12u             /* four bytes a frame: X offset, Y offset, half width, half height */

uint8_t stage8_bones_first_frame(bool bit4)
{
    return overlay_bytes(BONES_FIRST_FRAMES)[bit4 ? 1 : 0];
}

const uint8_t *stage8_bones_rise_list(bool bit4)
{
    return list_at(BONES_RISE_LISTS, bit4 ? 1 : 0);
}

int16_t stage8_bones_walk_speed(uint8_t arg, unsigned left)
{
    return (int16_t)word_of(overlay_bytes(BONES_WALK_SPEEDS) + (uint8_t)(((arg & 0x0Fu) << 2) + (uint8_t)(left << 1)));
}

const uint8_t *stage8_bones_fall_list(uint8_t arg)
{
    return list_at(BONES_FALL_LISTS, arg & 0x0Fu);
}

const uint8_t *stage8_bones_rise_again_list(uint8_t arg)
{
    return list_at(BONES_RISE_AGAIN_LISTS, arg & 0x0Fu);
}

const uint8_t *stage8_bones_walk_list(void)
{
    return overlay_bytes(BONES_WALK_LIST);
}

Stage8Box stage8_bones_box(uint8_t frame)
{
    const uint8_t *r = overlay_bytes(BONES_BOXES) + (uint8_t)((uint8_t)(frame - STAGE8_BONES_BOX_FIRST_FRAME) << 2);
    Stage8Box box = { r[0], r[1], r[2], r[3] };

    return box;
}

#define SECTIONS_BY_SIDE 0xB0E4u        /* right, left */

uint8_t stage8_section_by_side(unsigned left)
{
    return overlay_bytes(SECTIONS_BY_SIDE)[left & 1u];
}

#define SPAWNER_WAITS 0xD172u           /* a word each by the start argument, low byte first */
#define SPAWNER_RETRIES 0xD176u
#define FOLLOWER_LISTS 0xD743u          /* a list's address each, low byte first */
#define SENDER_MIN_X 0xDDC0u
#define SENDER_MIN_Y 0xDDC2u
#define SENDER_X 0xDDC4u                /* by the scroll's Y over 8 */
#define SENDER_Y_LOW 0xDE05u
#define SENDER_Y_SCREEN 0xDE46u
#define SENDER_ARGS 0xDE87u

uint16_t stage8_spawner_wait(uint8_t arg)
{
    return word_of(overlay_bytes(SPAWNER_WAITS) + (uint8_t)(arg << 1));
}

uint16_t stage8_spawner_retry(uint8_t arg)
{
    return word_of(overlay_bytes(SPAWNER_RETRIES) + (uint8_t)(arg << 1));
}

const uint8_t *stage8_follower_list(uint8_t pick)
{
    return overlay_bytes(word_of(overlay_bytes(FOLLOWER_LISTS) + (uint8_t)(pick << 1)));
}

uint8_t stage8_sender_min_x(uint8_t arg)
{
    return overlay_bytes(SENDER_MIN_X)[arg];
}

uint8_t stage8_sender_min_y(uint8_t arg)
{
    return overlay_bytes(SENDER_MIN_Y)[arg];
}

Stage8SendPlace stage8_sender_place(uint8_t row)
{
    Stage8SendPlace p = { overlay_bytes(SENDER_X)[row], overlay_bytes(SENDER_Y_LOW)[row], overlay_bytes(SENDER_Y_SCREEN)[row],
                          overlay_bytes(SENDER_ARGS)[row] };

    return p;
}

#define ROAMER_OFFSETS 0xD063u          /* four bytes a point: X offset, then Y offset, low bytes first */
#define ROAMER_PART_DELAYS 0xD0E8u

Stage8Offset stage8_roamer_offset(unsigned pick)
{
    const uint8_t *r = overlay_bytes(ROAMER_OFFSETS) + (uint8_t)(pick << 2);
    Stage8Offset offset = { word_of(r), word_of(r + 2) };

    return offset;
}

uint8_t stage8_roamer_part_delay(unsigned part)
{
    return overlay_bytes(ROAMER_PART_DELAYS)[part & 0xFFu];
}

/* The lift's program: the stage's bank four, which its stubs map at $8000. */
#define LIFT_BANK 4u
#define LIFT_BANK_BASE 0x8000u
#define OWN_RECORDS 0xAD92u             /* in the objects' overlay: a record's address for each kind less one, low byte first */
#define CARRIER_LISTS 0x8FADu           /* a list's address each, low byte first */
#define CARRIER_BOX_ROWS 0x8F90u        /* a row by the frame from $43 */
#define CARRIER_BOX_DX 0x8F9Fu
#define CARRIER_BOX_DY 0x8FA6u
#define CARRIER_TOUCH_HITS 0x8F8Cu      /* by whether the row is not 0 */
#define CARRIER_TOUCH_VALUES 0x8F8Eu
#define CARRIER_FIRST_FRAME 0x43u
#define LIFT_SPEEDS_VX_LOW 0x90BFu      /* by the state, three bytes each table */
#define LIFT_SPEEDS_VY_LOW 0x90C2u
#define LIFT_SPEEDS_VY_HIGH 0x90C5u
#define LIFT_LIST 0x9203u
#define LIFT_ROOM_X 0x9040u             /* by the slot, $10 to $1F */
#define LIFT_ROOM_Y_LOW 0x9050u
#define LIFT_ROOM_Y_HIGH 0x9060u
#define LIFT_ROOM_ARGS 0x9070u
#define BLOCK_LINES 0x9340u
#define BLOCK_WAITS 0x934Bu
#define BLOCK_TILE_ADDRESSES 0x938Fu    /* a video memory word address each, low byte first */
#define STAGE_MAP_COLUMNS 64u

static uint8_t lift_byte(uint16_t address)
{
    return object_bank_window(LIFT_BANK)[address - LIFT_BANK_BASE];
}

static uint16_t lift_word(uint16_t address)
{
    return (uint16_t)(lift_byte(address) | lift_byte((uint16_t)(address + 1u)) << 8);
}

Stage8OwnRecord stage8_own_record(uint8_t kind)
{
    const uint8_t *r = overlay_bytes(word_of(overlay_bytes(OWN_RECORDS) + (uint8_t)((uint8_t)(kind - 1u) << 1)));
    Stage8OwnRecord record = { r[0], r[1], r[2], (uint8_t)(r[3] & 0x0Fu), (uint8_t)(r[3] >> 4), r[4], r[5], r[6], r[7], r[8], r[9],
                               r[10], r[11] };

    return record;
}

const uint8_t *stage8_carrier_list(unsigned list)
{
    return object_bank_window(LIFT_BANK) + (lift_word((uint16_t)(CARRIER_LISTS + 2u * list)) - LIFT_BANK_BASE);
}

Stage8CarrierBox stage8_carrier_box(uint8_t frame)
{
    uint8_t row = lift_byte((uint16_t)(CARRIER_BOX_ROWS + (uint8_t)(frame - CARRIER_FIRST_FRAME)));
    unsigned touched = row != 0;
    Stage8CarrierBox box = { lift_byte((uint16_t)(CARRIER_BOX_DX + row)), lift_byte((uint16_t)(CARRIER_BOX_DY + row)),
                             lift_byte((uint16_t)(CARRIER_TOUCH_HITS + touched)), lift_byte((uint16_t)(CARRIER_TOUCH_VALUES + touched)) };

    return box;
}

Stage8LiftSpeed stage8_lift_speed(uint8_t state)
{
    Stage8LiftSpeed speed = { lift_byte((uint16_t)(LIFT_SPEEDS_VX_LOW + state)), lift_byte((uint16_t)(LIFT_SPEEDS_VY_LOW + state)),
                              lift_byte((uint16_t)(LIFT_SPEEDS_VY_HIGH + state)) };

    return speed;
}

const uint8_t *stage8_lift_list(void)
{
    return object_bank_window(LIFT_BANK) + (LIFT_LIST - LIFT_BANK_BASE);
}

Stage8LiftPiece stage8_lift_room_piece(unsigned slot)
{
    Stage8LiftPiece piece = { lift_byte((uint16_t)(LIFT_ROOM_X + slot)),
                              (uint16_t)(lift_byte((uint16_t)(LIFT_ROOM_Y_HIGH + slot)) << 8 | lift_byte((uint16_t)(LIFT_ROOM_Y_LOW + slot))),
                              lift_byte((uint16_t)(LIFT_ROOM_ARGS + slot)) };

    return piece;
}

uint8_t stage8_block_line(uint8_t number)
{
    return lift_byte((uint16_t)(BLOCK_LINES + number));
}

uint8_t stage8_block_wait(uint8_t number)
{
    return lift_byte((uint16_t)(BLOCK_WAITS + number));
}

MapPlace stage8_block_tiles_place(uint8_t number)
{
    return map_place_of(lift_word((uint16_t)(BLOCK_TILE_ADDRESSES + (uint8_t)(number << 1))), STAGE_MAP_COLUMNS);
}

/* The stage's bank $19, which its stubs map at $C000. */
#define BANK_19 0x19u
#define BANK_19_BASE 0xC000u
#define CHAIN_WAITS 0xC430u             /* eight by the start argument, one per link */
#define CHAIN_FOLLOW_SPEEDS 0xC46Fu
#define CHAIN_SWINGS 0xC4D0u            /* a word by the start argument, low byte first */
#define CHAIN_DROPS 0xC514u
#define HIDDEN_FRAMES 0xC194u           /* by the record, as the six below */
#define HIDDEN_RISES 0xC1A8u
#define HIDDEN_WAITS 0xC1BCu
#define HIDDEN_KINDS 0xC1D0u
#define HIDDEN_SIZES 0xC1E4u            /* half width, half height by twice the record */
#define HIDDEN_OFFSETS 0xC20Cu          /* X offset, Y offset by twice the record */
#define HIDDEN_CHECKS 0xC25Cu           /* the check's address by twice the record */
#define HIDDEN_CHECK_KNEEL 0xC39Du      /* the check: the player is in state 2 (it kneels) */
#define HIDDEN_KEYS_BY_ITEM 0xC374u

static uint8_t bank19_byte(uint16_t address)
{
    return object_bank_window(BANK_19)[address - BANK_19_BASE];
}

uint8_t stage8_chain_wait(uint8_t arg, uint8_t link)
{
    return bank19_byte((uint16_t)(CHAIN_WAITS + (uint8_t)((uint8_t)(arg << 3) + link)));
}

uint8_t stage8_chain_follow_speed(uint8_t link)
{
    return bank19_byte((uint16_t)(CHAIN_FOLLOW_SPEEDS + link));
}

uint16_t stage8_chain_swing(uint8_t arg)
{
    uint8_t at = (uint8_t)(arg << 1);

    return (uint16_t)(bank19_byte((uint16_t)(CHAIN_SWINGS + at)) | bank19_byte((uint16_t)(CHAIN_SWINGS + at + 1u)) << 8);
}

uint8_t stage8_chain_drop(uint8_t link)
{
    return bank19_byte((uint16_t)(CHAIN_DROPS + link));
}

Stage8HiddenRecord stage8_hidden_record(uint8_t record)
{
    uint8_t twice = (uint8_t)(record << 1);
    uint16_t check = (uint16_t)(bank19_byte((uint16_t)(HIDDEN_CHECKS + twice)) | bank19_byte((uint16_t)(HIDDEN_CHECKS + twice + 1u)) << 8);
    Stage8HiddenRecord r = {
        bank19_byte((uint16_t)(HIDDEN_SIZES + twice)), bank19_byte((uint16_t)(HIDDEN_SIZES + twice + 1u)),
        bank19_byte((uint16_t)(HIDDEN_OFFSETS + twice)), bank19_byte((uint16_t)(HIDDEN_OFFSETS + twice + 1u)),
        bank19_byte((uint16_t)(HIDDEN_WAITS + record)), bank19_byte((uint16_t)(HIDDEN_KINDS + record)),
        bank19_byte((uint16_t)(HIDDEN_FRAMES + record)), bank19_byte((uint16_t)(HIDDEN_RISES + record)),
        check == HIDDEN_CHECK_KNEEL,
    };

    return r;
}

uint8_t stage8_hidden_key_of_item(uint8_t item)
{
    return bank19_byte((uint16_t)(HIDDEN_KEYS_BY_ITEM + item));
}

/* The stage's bank $0C, which its stub maps at $C000. */
#define BANK_0C 0x0Cu
#define BANK_0C_BASE 0xC000u
#define SCENE_BLOCKS 0xC000u            /* 32 bytes a block: four rows of four map words, low byte first */
#define SCENE_BLOCK_LISTS 0xDC5Du       /* a list's address each, low byte first */
#define SCENE_LIST_NEW_RUN 0xFEu
#define SCENE_LIST_END 0xFFu
#define SCENE_LEVEL_WORDS 0xDB12u       /* eight words, low byte first */
#define SCENE_STEP_SOUNDS 0xDB52u
#define SCENE_DEBRIS_STEPS 0xDD1Au
#define SCENE_PIECE_SPEEDS_X 0xDED6u    /* a word by the slot's low two bits, low byte first */
#define SCENE_PIECE_SPEEDS_Y 0xDEDEu
#define SCENE_PIECE_STEPS 0xDE59u       /* X step, Y step by the row */
#define SCENE_MASK_RECORDS 0xDF83u      /* five bytes a record: the column, then the masks */
#define SCENE_MASKS_LOW 0xDF6Bu
#define SCENE_MASKS_HIGH 0xDF73u
#define SCENE_MASK_PAGE 0x3F00u         /* the masked words lie from here in video memory */
#define SCENE_MASK_UNUSED 0xFFu

static uint8_t bank0c_byte(uint16_t address)
{
    return object_bank_window(BANK_0C)[address - BANK_0C_BASE];
}

static uint16_t bank0c_word(uint16_t address)
{
    return (uint16_t)(bank0c_byte(address) | bank0c_byte((uint16_t)(address + 1u)) << 8);
}

unsigned stage8_block_list_cells(unsigned list, Stage8MapCell *out, unsigned max)
{
    uint16_t at = bank0c_word((uint16_t)(SCENE_BLOCK_LISTS + (uint8_t)(list << 1)));
    unsigned n = 0;
    uint8_t y = 0;

    for (;;) {
        uint8_t low = bank0c_byte((uint16_t)(at + y)), high = bank0c_byte((uint16_t)(at + (uint8_t)(y + 1u)));

        y = (uint8_t)(y + 2u);
        for (;;) {
            uint8_t block = bank0c_byte((uint16_t)(at + y));
            uint16_t address = (uint16_t)(high << 8 | low);
            uint16_t source = (uint16_t)(SCENE_BLOCKS + (uint16_t)(block << 5));

            y++;
            if (block == SCENE_LIST_END)
                return n;
            if (block == SCENE_LIST_NEW_RUN)
                break;
            for (unsigned row = 0; row < 4; row++) {
                for (unsigned col = 0; col < 4; col++) {
                    if (n < max) {
                        out[n].place = map_place_of((uint16_t)(address + col), STAGE_MAP_COLUMNS);
                        out[n].entry = map_entry_from_word(bank0c_word(source));
                        n++;
                    }
                    source = (uint16_t)(source + 2u);
                }
                address = (uint16_t)((address + 0x40u) & 0x0FFFu);
            }
            low = (uint8_t)(low + 4u);
        }
    }
}

Stage8TileMask stage8_tile_mask(uint8_t record, unsigned which)
{
    uint16_t at = (uint16_t)(SCENE_MASK_RECORDS + (uint8_t)(record * 5u));
    uint8_t column = bank0c_byte(at);
    uint8_t spec = bank0c_byte((uint16_t)(at + (which == 0 ? 1u : 2u)));   /* the third mask is the second's byte again */
    uint8_t low = (uint8_t)((spec >> 4) + column);
    Stage8TileMask m;

    m.used = !(which == 2 && spec == SCENE_MASK_UNUSED);
    m.mask = (uint16_t)(bank0c_byte((uint16_t)(SCENE_MASKS_HIGH + (spec & 0x0Fu))) << 8 | bank0c_byte((uint16_t)(SCENE_MASKS_LOW + (spec & 0x0Fu))));
    for (unsigned i = 0; i < 4; i++) {
        m.words[i] = tile_word_of((uint16_t)((SCENE_MASK_PAGE & 0xFF00u) | low));
        low = (uint8_t)(low + 0x10u);
    }
    return m;
}

uint16_t stage8_scene_level_word(unsigned step)
{
    return bank0c_word((uint16_t)(SCENE_LEVEL_WORDS + 2u * (step & 7u)));
}

bool stage8_scene_step_sounds(void)
{
    return bank0c_byte(SCENE_STEP_SOUNDS) != 0;
}

uint8_t stage8_scene_debris_step(uint8_t arg)
{
    return bank0c_byte((uint16_t)(SCENE_DEBRIS_STEPS + (arg & 0x0Fu)));
}

Stage8Speed stage8_scene_piece_speed(unsigned slot)
{
    unsigned at = 2u * (slot & 3u);
    Stage8Speed speed = { (int16_t)bank0c_word((uint16_t)(SCENE_PIECE_SPEEDS_X + at)), (int16_t)bank0c_word((uint16_t)(SCENE_PIECE_SPEEDS_Y + at)) };

    return speed;
}

Stage8Step stage8_scene_piece_step(uint8_t row)
{
    uint16_t at = (uint16_t)(SCENE_PIECE_STEPS + (uint8_t)(row << 1));
    Stage8Step step = { bank0c_byte(at), bank0c_byte((uint16_t)(at + 1u)) };

    return step;
}

#define CART_WALL_PUSHES 0xDB02u        /* by the pixel into the tile, 0 to 7 */
#define CART_HEIGHTS 0xDB74u            /* sixteen */

uint8_t stage8_cart_wall_push(uint8_t across)
{
    return overlay_bytes(CART_WALL_PUSHES)[across];
}

uint8_t stage8_cart_height(unsigned distance_step)
{
    return overlay_bytes(CART_HEIGHTS)[distance_step & 0x0Fu];
}

#define PILLAR_HIT_DX 0xD273u           /* by the frame from $8A */
#define PILLAR_SHIFTS 0xD2EEu
#define PILLAR_WAITS 0xD304u            /* four words, low byte first */
#define PILLAR_TURN_WAITS 0xD320u       /* four words, low byte first */
#define PILLAR_TURN_LISTS 0xD3A8u       /* a list's address each, low byte first */
#define PILLAR_BREATHS 0xD420u          /* sixteen */
#define PILLAR_REPEATS 0xD430u          /* four by each breath */
#define PILLAR_VARIANTS 0xD43Cu
#define PILLAR_BREATH_KINDS 0xD480u
#define PILLAR_BREATH_LISTS 0xD49Fu     /* a list's address at each even byte offset, low byte first */
#define PILLAR_DYING_LISTS 0xD530u

uint8_t stage8_pillar_hit_dx(uint8_t frame)
{
    return overlay_bytes(PILLAR_HIT_DX)[(uint8_t)(frame - STAGE8_PILLAR_FIRST_BOX_FRAME)];
}

uint8_t stage8_pillar_shift(unsigned bit)
{
    return overlay_bytes(PILLAR_SHIFTS)[bit & 1u];
}

uint16_t stage8_pillar_wait(unsigned pick)
{
    return word_of(overlay_bytes(PILLAR_WAITS) + 2u * (pick & 3u));
}

uint16_t stage8_pillar_turn_wait(unsigned pick)
{
    return word_of(overlay_bytes(PILLAR_TURN_WAITS) + 2u * (pick & 3u));
}

const uint8_t *stage8_pillar_turn_list(unsigned bit)
{
    return overlay_bytes(word_of(overlay_bytes(PILLAR_TURN_LISTS) + 2u * (bit & 1u)));
}

uint8_t stage8_pillar_breath(unsigned pick)
{
    return overlay_bytes(PILLAR_BREATHS)[pick & 0x0Fu];
}

uint8_t stage8_pillar_repeats(uint8_t index)
{
    return overlay_bytes(PILLAR_REPEATS)[index];
}

uint8_t stage8_pillar_variant(unsigned bit)
{
    return overlay_bytes(PILLAR_VARIANTS)[bit & 1u];
}

uint8_t stage8_pillar_breath_kind(uint8_t breath)
{
    return overlay_bytes(PILLAR_BREATH_KINDS)[breath];
}

const uint8_t *stage8_pillar_breath_list(uint8_t offset)
{
    return overlay_bytes(word_of(overlay_bytes(PILLAR_BREATH_LISTS) + offset));
}

const uint8_t *stage8_pillar_dying_list(unsigned bit)
{
    return overlay_bytes(word_of(overlay_bytes(PILLAR_DYING_LISTS) + 2u * (bit & 1u)));
}

#define FLIER_SPEEDS 0xD5AFu            /* eight bytes a pick: facing right, then left, each X speed then Y speed, low bytes first */
#define FLIER_LISTS 0xD61Cu             /* a list's address each, low byte first */
#define BURNER_STEPS 0xD67Du            /* right, left */
#define BURNER_LIST 0xD6AEu
#define BURNER_BOXES 0xD6F3u            /* X offset, Y offset, half width, half height, by the frame from $9C */

Stage8Speed stage8_flier_speed(uint8_t pick, unsigned left)
{
    const uint8_t *r = overlay_bytes(FLIER_SPEEDS) + (uint8_t)((uint8_t)(pick << 3) + (uint8_t)(left << 2));
    Stage8Speed speed = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return speed;
}

const uint8_t *stage8_flier_list(uint8_t pick)
{
    return overlay_bytes(word_of(overlay_bytes(FLIER_LISTS) + (uint8_t)(pick << 1)));
}

uint8_t stage8_burner_step(unsigned left)
{
    return overlay_bytes(BURNER_STEPS)[left & 0xFFu];
}

const uint8_t *stage8_burner_list(void)
{
    return overlay_bytes(BURNER_LIST);
}

Stage8Box stage8_burner_box(uint8_t frame)
{
    const uint8_t *r = overlay_bytes(BURNER_BOXES) + (uint8_t)((uint8_t)(frame - STAGE8_BURNER_BOX_FIRST_FRAME) << 2);
    Stage8Box box = { r[0], r[1], r[2], r[3] };

    return box;
}

#define LOBBER_FIRST_WAITS 0xC96Fu      /* by the start argument */
#define LOBBER_STEP_SPEEDS 0xC9A2u      /* right, left */
#define LOBBER_LISTS 0xC9B9u            /* a list's address each, low byte first */
#define LOBBER_RESTS 0xCAC7u            /* four bytes */
#define LOBBER_LEAP_SPEEDS 0xCB12u      /* a word each, low byte first */
#define LOBBER_PIECES 0xCB82u           /* eight bytes a piece: list, wait, X speed high, low, Y speed high, low, two unused */

uint8_t stage8_lobber_first_wait(uint8_t arg)
{
    return overlay_bytes(LOBBER_FIRST_WAITS)[arg];
}

uint8_t stage8_lobber_step_speed(unsigned way)
{
    return overlay_bytes(LOBBER_STEP_SPEEDS)[way & 0xFFu];
}

const uint8_t *stage8_lobber_list(Stage8LobberList list)
{
    return overlay_bytes(word_of(overlay_bytes(LOBBER_LISTS) + 2u * list));
}

uint8_t stage8_lobber_rest(unsigned throws)
{
    return overlay_bytes(LOBBER_RESTS)[throws & 3u];
}

int16_t stage8_lobber_leap_speed(unsigned way)
{
    return (int16_t)word_of(overlay_bytes(LOBBER_LEAP_SPEEDS) + (uint8_t)(way << 1));
}

Stage8LobberPiece stage8_lobber_piece(unsigned piece)
{
    const uint8_t *r = overlay_bytes(LOBBER_PIECES) + (uint8_t)(piece << 3);
    Stage8LobberPiece p = { r[0], r[1], (int16_t)(r[2] << 8 | r[3]), (int16_t)(r[4] << 8 | r[5]) };

    return p;
}
