/*
 * stage7_tables.c: the tables of zStage 7's objects' overlay (stage7_tables.h), at the addresses the original's code read them
 * at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage7_tables.h"

#define SINK_WIDTHS 0xB11Fu
#define SINK_HEIGHTS 0xB123u
#define SINK_DROPS 0xB198u
#define SHOVE_SPEEDS 0xB24Bu            /* a word for each side, low byte first */
#define SWING_FRAME_STEPS 0xB3B6u
#define SWING_PHASES 0xB3BAu            /* two bytes a phase: the angle's step, then the scale */
#define GUARD_STARTS 0xB62Du            /* four bytes a record: slot, kind, start argument, a spare; $FF ends */
#define GUARD_OFFSETS 0xB7FEu           /* two bytes a guard: X, then Y */
#define PIECE_COUNTS 0xB7A6u
#define PIECE_SPEEDS 0xB7AEu            /* two bytes a count: X, then Y */
#define LIST_END_MARK 0xFFu

static const uint16_t list_places[] = {
    [STAGE7_LIST_RISE] = 0xB5BEu,
    [STAGE7_LIST_OPEN] = 0xB5F8u,
    [STAGE7_LIST_STEER] = 0xB6A6u,
    [STAGE7_LIST_ORBIT] = 0xB8AAu,
    [STAGE7_LIST_SWING] = 0xB9F6u,
    [STAGE7_LIST_CRAWLER_RISE] = 0xBB4Bu,
    [STAGE7_LIST_CRAWLER_WALK] = 0xBB88u,
    [STAGE7_LIST_CRAWLER_SINK] = 0xBBA6u
};

#define THROWER_WAITS 0xBA3Fu           /* a word for each pick, low byte first */
#define CRAWLER_LUNGES 0xBB20u
#define CRAWLER_WALK_SPEEDS 0xBB28u     /* a word for each pick, low byte first */
#define CRAWLER_BOXES 0xBAC9u           /* two bytes a frame from $2A: half width, half height */
#define CRAWLER_FIRST_BOX_FRAME 0x2Au
#define CRAWLER_PIECES 0xBBF5u          /* eight bytes a piece: first rise, frame, X speed and Y speed low byte first */

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

uint16_t stage7_thrower_wait(unsigned pick)
{
    return word_of(overlay_bytes(THROWER_WAITS) + 2u * (pick & 3u));
}

uint8_t stage7_crawler_lunge(unsigned pick)
{
    return overlay_bytes(CRAWLER_LUNGES)[pick & 7u];
}

int16_t stage7_crawler_walk_speed(unsigned pick)
{
    return (int16_t)word_of(overlay_bytes(CRAWLER_WALK_SPEEDS) + 2u * (pick & 3u));
}

/* The row of the box table a frame picks: (frame less $2A) doubled, in a byte, as the original indexed it. */
static const uint8_t *crawler_box(uint8_t frame)
{
    return overlay_bytes(CRAWLER_BOXES) + (uint8_t)((uint8_t)(frame - CRAWLER_FIRST_BOX_FRAME) << 1);
}

uint8_t stage7_crawler_half_width(uint8_t frame)
{
    return crawler_box(frame)[0];
}

uint8_t stage7_crawler_half_height(uint8_t frame)
{
    return crawler_box(frame)[1];
}

#define THROWER_LISTS 0xBCE3u           /* a list's address for each of the four, low byte first */
#define THROWER_STEP_SPEEDS 0xBCBBu
#define THROWER_RESTS 0xBCBDu
#define THROWER_LEAP_SPEEDS 0xBE17u
#define THROWER_PIECES 0xBE85u          /* eight bytes a piece: its two bytes, X speed high and low, Y speed high and low */

const uint8_t *stage7_thrower_list(Stage7ThrowerList list)
{
    return overlay_bytes(word_of(overlay_bytes(THROWER_LISTS) + 2u * list));
}

uint8_t stage7_thrower_step_speed(unsigned way)
{
    return overlay_bytes(THROWER_STEP_SPEEDS)[way & 0xFFu];
}

uint8_t stage7_thrower_rest(unsigned turn)
{
    return overlay_bytes(THROWER_RESTS)[turn & 3u];
}

uint8_t stage7_thrower_leap_speed(unsigned way)
{
    return overlay_bytes(THROWER_LEAP_SPEEDS)[way & 0xFFu];
}

Stage7Burst stage7_thrower_piece(unsigned piece)
{
    const uint8_t *row = overlay_bytes(THROWER_PIECES) + (uint8_t)(piece << 3);
    Stage7Burst burst;

    burst.first = row[0];
    burst.second = row[1];
    burst.vx = (int16_t)(row[2] << 8 | row[3]);
    burst.vy = (int16_t)(row[4] << 8 | row[5]);
    return burst;
}

#define HOPPER_WOBBLE 0xB43Fu
#define HOPPER_LEAP_SPEEDS 0xB447u      /* a word for each 32 pixels of distance, low byte first */
#define HOPPER_LIST 0xB47Fu

uint8_t stage7_hopper_wobble(unsigned step)
{
    return overlay_bytes(HOPPER_WOBBLE)[step & 7u];
}

int16_t stage7_hopper_leap_speed(unsigned distance)
{
    return (int16_t)word_of(overlay_bytes(HOPPER_LEAP_SPEEDS) + (uint8_t)((distance >> 5) << 1));
}

const uint8_t *stage7_hopper_list(void)
{
    return overlay_bytes(HOPPER_LIST);
}

#define COLUMN_HITBOX_DX 0xC059u        /* by frame from $5C */
#define COLUMN_FIRST_BOX_FRAME 0x5Cu
#define COLUMN_SIDE_STEPS 0xC0D4u
#define COLUMN_WAITS 0xC0EAu            /* four words, low byte first */
#define COLUMN_STEPS 0xC106u            /* four words, low byte first */
#define COLUMN_STAND_LISTS 0xC18Eu      /* two list addresses */
#define COLUMN_THROW_PICKS 0xC206u      /* sixteen */
#define COLUMN_THROW_REPEATS 0xC216u    /* four for each pick */
#define COLUMN_THROW_WAYS 0xC222u
#define COLUMN_THROWN_KINDS 0xC266u
#define COLUMN_THROW_LISTS 0xC285u      /* list addresses by twice the pick plus the way */
#define COLUMN_LEAVE_LISTS 0xC316u      /* two list addresses */

/* The list a table of list addresses names at byte offset `at` (a byte, as the original indexed it). */
static const uint8_t *list_at(uint16_t table, unsigned at)
{
    return overlay_bytes(word_of(overlay_bytes(table) + (at & 0xFFu)));
}

uint8_t stage7_column_hitbox_dx(uint8_t frame)
{
    return overlay_bytes(COLUMN_HITBOX_DX)[(uint8_t)(frame - COLUMN_FIRST_BOX_FRAME)];
}

uint8_t stage7_column_side_step(unsigned arg)
{
    return overlay_bytes(COLUMN_SIDE_STEPS)[arg & 1u];
}

uint16_t stage7_column_wait(unsigned pick)
{
    return word_of(overlay_bytes(COLUMN_WAITS) + 2u * (pick & 3u));
}

uint16_t stage7_column_steps(unsigned pick)
{
    return word_of(overlay_bytes(COLUMN_STEPS) + 2u * (pick & 3u));
}

const uint8_t *stage7_column_stand_list(unsigned round)
{
    return list_at(COLUMN_STAND_LISTS, 2u * (round & 1u));
}

uint8_t stage7_column_throw_pick(unsigned pick)
{
    return overlay_bytes(COLUMN_THROW_PICKS)[pick & 0x0Fu];
}

uint8_t stage7_column_throw_repeats(unsigned index)
{
    return overlay_bytes(COLUMN_THROW_REPEATS)[index & 0xFFu];
}

uint8_t stage7_column_throw_way(unsigned round)
{
    return overlay_bytes(COLUMN_THROW_WAYS)[round & 1u];
}

uint8_t stage7_column_thrown_kind(unsigned pick)
{
    return overlay_bytes(COLUMN_THROWN_KINDS)[pick & 0xFFu];
}

const uint8_t *stage7_column_throw_list(unsigned pick, unsigned way)
{
    return list_at(COLUMN_THROW_LISTS, (uint8_t)((pick << 1) + way));
}

const uint8_t *stage7_column_leave_list(unsigned round)
{
    return list_at(COLUMN_LEAVE_LISTS, 2u * (round & 1u));
}

#define LAUNCH_SPEEDS 0xC395u           /* four bytes a record at eight times the pick plus four times the facing */
#define FLIGHT_LISTS 0xC402u
#define BOXED_STEPS 0xC463u
#define BOXED_LIST 0xC494u
#define BOXED_BOXES 0xC4D9u             /* four bytes a frame from $6E: X offset, Y offset, half width, half height */
#define BOXED_FIRST_FRAME 0x6Eu
#define TRAIL_LISTS 0xC529u

Stage7Launch stage7_launch_speeds(unsigned pick, unsigned facing_left)
{
    const uint8_t *record = overlay_bytes(LAUNCH_SPEEDS) + (uint8_t)((pick << 3) + (facing_left << 2));
    Stage7Launch launch;

    launch.vx = (int16_t)word_of(record);
    launch.vy = (int16_t)word_of(record + 2);
    return launch;
}

const uint8_t *stage7_flight_list(unsigned pick)
{
    return list_at(FLIGHT_LISTS, (uint8_t)(pick << 1));
}

uint8_t stage7_boxed_step(unsigned facing_left)
{
    return overlay_bytes(BOXED_STEPS)[facing_left & 0xFFu];
}

const uint8_t *stage7_boxed_list(void)
{
    return overlay_bytes(BOXED_LIST);
}

Stage7Box stage7_boxed_box(uint8_t frame)
{
    const uint8_t *box = overlay_bytes(BOXED_BOXES) + (uint8_t)((uint8_t)(frame - BOXED_FIRST_FRAME) << 2);
    Stage7Box b = { box[0], box[1], box[2], box[3] };

    return b;
}

const uint8_t *stage7_trail_list(unsigned pick)
{
    return list_at(TRAIL_LISTS, (uint8_t)(pick << 1));
}


#define KNIGHT_FACING_STATES 0xCC5Cu
#define KNIGHT_STEP_SPEEDS 0xCD04u
#define KNIGHT_PHASE_SUBSTATES 0xCDA0u
#define KNIGHT_PHASE_COUNTS 0xCDA4u
#define KNIGHT_SLIDE_SPEEDS 0xCDF7u     /* a word for each facing, low byte first */
#define KNIGHT_SLIDE_SLOWING 0xCE66u    /* a word for each facing, low byte first */
#define KNIGHT_JUMPS 0xCEC4u            /* four bytes a distance: X speed, then Y speed, low bytes first */
#define KNIGHT_HOPS 0xCF50u             /* a word for each distance, low byte first */
#define KNIGHT_AIR_FRAMES 0xCEFDu
#define KNIGHT_WEAPON_BOXES 0xD077u     /* four bytes a row: X offset, Y offset, half width, half height */

static const uint16_t knight_lists[] = {
    [STAGE7_KNIGHT_RISE] = 0xCCC0u,
    [STAGE7_KNIGHT_WALK] = 0xCD06u,
    [STAGE7_KNIGHT_SLIDE_A] = 0xCE2Bu,
    [STAGE7_KNIGHT_SLIDE_B] = 0xCE83u,
    [STAGE7_KNIGHT_RECOVER] = 0xCF1Bu,
    [STAGE7_KNIGHT_FALL] = 0xCFBCu
};

bool stage7_knight_faces_player(unsigned state)
{
    return overlay_bytes(KNIGHT_FACING_STATES)[state & 0xFFu] != 0;
}

const uint8_t *stage7_knight_list(Stage7KnightList list)
{
    return overlay_bytes(knight_lists[list]);
}

uint8_t stage7_knight_step_speed(unsigned way)
{
    return overlay_bytes(KNIGHT_STEP_SPEEDS)[way & 0xFFu];
}

uint8_t stage7_knight_phase_substate(unsigned phase)
{
    return overlay_bytes(KNIGHT_PHASE_SUBSTATES)[phase & 3u];
}

uint8_t stage7_knight_phase_count(unsigned phase)
{
    return overlay_bytes(KNIGHT_PHASE_COUNTS)[phase & 3u];
}

int16_t stage7_knight_slide_speed(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(KNIGHT_SLIDE_SPEEDS) + (uint8_t)(facing_left << 1));
}

int16_t stage7_knight_slide_slowing(unsigned facing_left)
{
    return (int16_t)word_of(overlay_bytes(KNIGHT_SLIDE_SLOWING) + (uint8_t)(facing_left << 1));
}

Stage7Launch stage7_knight_jump(unsigned distance)
{
    const uint8_t *r = overlay_bytes(KNIGHT_JUMPS) + (uint8_t)((distance >> 5) << 2);
    Stage7Launch jump = { (int16_t)word_of(r), (int16_t)word_of(r + 2) };

    return jump;
}

int16_t stage7_knight_hop_speed(unsigned distance)
{
    return (int16_t)word_of(overlay_bytes(KNIGHT_HOPS) + (uint8_t)((distance >> 5) << 1));
}

uint8_t stage7_knight_air_frame(unsigned rising)
{
    return overlay_bytes(KNIGHT_AIR_FRAMES)[rising & 1u];
}

Stage7Box stage7_knight_weapon_box(unsigned row)
{
    const uint8_t *box = overlay_bytes(KNIGHT_WEAPON_BOXES) + 4u * row;
    Stage7Box b = { box[0], box[1], box[2], box[3] };

    return b;
}

#define TILE_ANIM_DESTINATIONS 0xD569u  /* eight video-memory words, tile words all */
#define TILE_ANIM_RUNS 0xD579u          /* eight list addresses, each of eight source words */
#define TILE_SWAP_FRAMES 0xD175u

static const uint16_t wall_lists[] = {
    [STAGE7_WALL_DOOR_DROP] = 0xD391u,
    [STAGE7_WALL_GRABBER] = 0xD25Du,
    [STAGE7_WALL_PLAIN] = 0xD279u,
    [STAGE7_WALL_GATE] = 0xD44Au,
    [STAGE7_WALL_AWAIT] = 0xD3D3u,
    [STAGE7_WALL_ANIMATED] = 0xD1BCu
};

TileWord stage7_tile_anim_destination(unsigned row)
{
    return tile_word_of(word_of(overlay_bytes(TILE_ANIM_DESTINATIONS) + 2u * (row & 7u)));
}

TileWord stage7_tile_anim_source(unsigned run, unsigned row)
{
    const uint8_t *list = overlay_bytes(word_of(overlay_bytes(TILE_ANIM_RUNS) + 2u * (run & 7u)));

    return tile_word_of(word_of(list + 2u * (row & 7u)));
}

uint8_t stage7_tile_swap_frame(unsigned arg)
{
    return overlay_bytes(TILE_SWAP_FRAMES)[arg & 0xFFu];
}

const uint8_t *stage7_wall_list(Stage7WallList list)
{
    return overlay_bytes(wall_lists[list]);
}

Stage7PieceStart stage7_crawler_piece(unsigned piece)
{
    const uint8_t *row = overlay_bytes(CRAWLER_PIECES) + (uint8_t)(piece << 3);
    Stage7PieceStart start;

    start.first_rise = (int8_t)row[0];
    start.frame = row[1];
    start.vx = (int16_t)word_of(row + 2);
    start.vy = (int16_t)word_of(row + 4);
    return start;
}

#define GUARD_PIECE_COUNTS 0xB831u
#define ORBIT_START_ANGLES 0xB85Eu
#define SPAWN_WAITS 0xB927u             /* a word for each start argument, low byte first */

uint8_t stage7_guard_piece_count(unsigned index)
{
    return overlay_bytes(GUARD_PIECE_COUNTS)[index % STAGE7_PIECE_COUNTS];
}

uint8_t stage7_orbit_start_angle(unsigned arg)
{
    return overlay_bytes(ORBIT_START_ANGLES)[arg & 0xFFu];
}

uint16_t stage7_spawn_wait(unsigned arg)
{
    const uint8_t *word = overlay_bytes(SPAWN_WAITS) + ((2u * arg) & 0xFFu);

    return (uint16_t)(word[0] | word[1] << 8);
}

const uint8_t *stage7_list(Stage7List list)
{
    return overlay_bytes(list_places[list]);
}

bool stage7_guard_start(unsigned index, Stage7Start *out)
{
    const uint8_t *record = overlay_bytes(GUARD_STARTS) + 4u * index;

    if (record[0] == LIST_END_MARK)
        return false;
    out->slot = record[0];
    out->kind = record[1];
    out->start_arg = record[2];
    return true;
}

int8_t stage7_guard_offset_x(unsigned guard)
{
    return (int8_t)overlay_bytes(GUARD_OFFSETS)[2u * guard];
}

int8_t stage7_guard_offset_y(unsigned guard)
{
    return (int8_t)overlay_bytes(GUARD_OFFSETS)[2u * guard + 1u];
}

uint8_t stage7_piece_count(unsigned index)
{
    return overlay_bytes(PIECE_COUNTS)[index % STAGE7_PIECE_COUNTS];
}

int8_t stage7_piece_speed_x(unsigned index)
{
    return (int8_t)overlay_bytes(PIECE_SPEEDS)[2u * (index % STAGE7_PIECE_COUNTS)];
}

int8_t stage7_piece_speed_y(unsigned index)
{
    return (int8_t)overlay_bytes(PIECE_SPEEDS)[2u * (index % STAGE7_PIECE_COUNTS) + 1u];
}

int16_t stage7_shove_speed(unsigned side)
{
    const uint8_t *word = overlay_bytes(SHOVE_SPEEDS) + 2u * (side & 1u);

    return (int16_t)(word[0] | word[1] << 8);
}

uint8_t stage7_swing_frame_step(unsigned phase)
{
    return overlay_bytes(SWING_FRAME_STEPS)[phase & 0xFFu];
}

uint8_t stage7_swing_angle_step(unsigned phase)
{
    return overlay_bytes(SWING_PHASES)[(2u * phase) & 0xFFu];
}

uint8_t stage7_swing_scale(unsigned phase)
{
    return overlay_bytes(SWING_PHASES)[(2u * phase + 1u) & 0xFFu];
}

uint8_t stage7_sink_full_height(unsigned arg)
{
    return overlay_bytes(SINK_HEIGHTS)[arg & 0xFFu];
}

uint8_t stage7_sink_width(unsigned arg)
{
    return overlay_bytes(SINK_WIDTHS)[arg & 0xFFu];
}

uint8_t stage7_sink_first_drop(unsigned frame)
{
    return overlay_bytes(SINK_DROPS)[frame & 0x07u];
}
