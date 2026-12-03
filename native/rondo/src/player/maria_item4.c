/*
 * maria_item4.c: item 4's state ($10) and her pad sequence's move (state $11).
 *
 * Item 4 is a state of its own (maria_throw_item starts it). Its steps: 0 the start, which copies its tiles four
 * words a frame (the tiles $6F0 to $6FF to $6C0 to $6CF, counted in ITEM4_TILES_DONE up to $20) while her animation runs; 1 a walk, with the pad's
 * overrides; 2 the air. Button II pressed with the item direction held ends it (maria_item4_end).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/maria_tables.h"
#include "player/maria_air.h"
#include "player/maria_e2.h"
#include "player/maria_input.h"
#include "player/maria_internal.h"
#include "player/maria_twins.h"
#include "video/video.h"

enum {
    SLOT_ITEM = 5,
    STEP_WALK = 1, STEP_AIR = 2,
    ANIM_ITEM4_LAND = 0x28,
    FRAME_ITEM4_STILL = 0x42, FRAME_SEQUENCE_END = 0x46, SEQUENCE_LAND_TIMER = 0x0C,
    ITEM4_END_HIT_TIMER = 0x30,
    ITEM4_LOW_Y = 0xB0,                 /* from this row down the screen the pad's overrides 2 and 3 hold on a mark */
    ITEM4_VY = -0x180 /* $FE80 */,
    ITEM4_PULL = 0x48, FALL_TOP_SPEED = 7,
    HARD_LANDING_SPEED = 6, SOUND_ITEM4_HARD = 0x30, SOUND_ITEM4_LAND = 0x4A,
    MARK_FLOOR = 0x24,                  /* bits 2 and 5 of a column's answer: a mark under her */
    MARK_ABOVE_ONLY = 0x20,
    TILE_BLOCKS = 0x24, BELOW_LOW = 0x12, LOW_COLUMNS = 3,
    TILES_FROM_FIRST = 0x6F0, TILES_TO_FIRST = 0x6C0,   /* the tiles copied from and to: the first of sixteen */
    TILES_NEXT = 0x10, TILES_WORDS = 4, TILES_FIRST_PAGE_ROWS = 0x10,
    TILES_SECOND_PAGE = 0x40, TILES_DONE = 0x20,
    PAD_II = 0x02
};

/* The floor her columns stand on, if any (the columns read, a floor found, no solid tile $0E below it); *column its column. */
static bool floor_to_stand_on(uint8_t *column)
{
    maria_read_columns();
    if (!maria_floor_check(column))
        return false;
    return !maria_solid_under_column(*column);
}

/* Bits 2 and 5 (a mark) in any of her three columns' answers. */
static bool columns_marked(void)
{
    return ((g.column_hit[0] | g.column_hit[1] | g.column_hit[2]) & MARK_FLOOR) != 0;
}

/* The pad override of the side she faces away from, off (the overrides 2 and 3 are the item's, one for each side). */
static void other_side_off(void)
{
    g.pad_overrides[2 + (maria()->facing_left ^ 1)] = 0;
}

/*
 * @routine 01DF:7FA MariaItem4Still
 * WHAT IT DOES: Item 4 standing still: frame $42; then the pad override of the side she faces away from cleared.
 * WAITS: no.
 */
void maria_item4_still(void)
{
    maria()->frame = FRAME_ITEM4_STILL;
    other_side_off();
}

/*
 * @routine 01DF:6EC MariaItem4Landed
 * WHAT IT DOES: Item 4 on the ground: animation $28, standing still, step 1.
 * WAITS: no.
 */
void maria_item4_landed(void)
{
    maria_animation_set(ANIM_ITEM4_LAND);
    maria_item4_still();
    SUBSTATE(maria()) = STEP_WALK;
}

/*
 * @routine 01DF:75F MariaItem4ToAir
 * WHAT IT DOES: Item 4 in the air: the pad's third and fourth overrides cleared, step 2.
 * WAITS: no.
 */
void maria_item4_to_air(void)
{
    g.pad_overrides[2] = 0;
    g.pad_overrides[3] = 0;
    SUBSTATE(maria()) = STEP_AIR;
}

/*
 * @routine 01DF:752 MariaItem4Jump
 * WHAT IT DOES: Item 4's jump: lifted three rows, Y speed $FE80, then in the air.
 * WAITS: no.
 */
void maria_item4_jump(void)
{
    Object *o = maria();

    maria_lift_three();
    o->vy = ITEM4_VY;
    maria_item4_to_air();
}

/*
 * @routine 01DF:728 MariaCopyVramWord
 * WHAT IT DOES: Copies one word of a tile: word `from_word` of tile `from_tile` written to word `to_word` of tile `to_tile`.
 * WAITS: no.
 */
void maria_copy_tile_word(unsigned from_tile, unsigned from_word, unsigned to_tile, unsigned to_word)
{
    uint16_t word = tile_word(from_tile, from_word);

    tile_words_put(to_tile, to_word, &word, 1);
}

/*
 * @routine 01DF:6FA MariaItem4CopyTiles
 * WHAT IT DOES: Copies four words of item 4's tiles, one tile on each, from tiles $6F0 on to tiles $6C0 on at the row
 * ITEM4_TILES_DONE gives (from $10 on, the rows are $40 more and $10 less), and counts it on. True once it has counted to $20.
 * WAITS: no.
 */
bool maria_item4_copy_tiles(void)
{
    Object *o = maria();
    uint8_t row = ITEM4_TILES_DONE(o);
    unsigned word;

    if (row >= TILES_FIRST_PAGE_ROWS)
        row = (uint8_t)((row - TILES_FIRST_PAGE_ROWS) | TILES_SECOND_PAGE);
    for (word = 0; word < TILES_WORDS; word++) {
        maria_copy_tile_word(TILES_FROM_FIRST + row / TILE_WORDS, row % TILE_WORDS, TILES_TO_FIRST + row / TILE_WORDS,
                             row % TILE_WORDS);
        row = (uint8_t)(row + TILES_NEXT);
    }
    ITEM4_TILES_DONE(o)++;
    return ITEM4_TILES_DONE(o) == TILES_DONE;
}

/*
 * @routine 01DF:6BD MariaItem4Start
 * WHAT IT DOES: Item 4's step 0: the columns and a landing; while her animation runs nothing more; then its tiles copied, four
 * words a frame; when they are done, on a floor her columns stand on or with a mark under her she lands (maria_item4_landed);
 * else standing still, in the air.
 * WAITS: no. (maria_animation_wait ends the step while the animation runs.)
 */
void maria_item4_start(void)
{
    uint8_t column;

    maria_read_columns();
    (void)maria_land_on_floor();
    if (!maria_animation_wait())
        return;
    if (!maria_item4_copy_tiles())
        return;
    if (floor_to_stand_on(&column) || columns_marked()) {
        maria_item4_landed();
        return;
    }
    maria_item4_still();
    maria_item4_to_air();
}

/*
 * @routine 01E0:0DA MariaItem4Cancel
 * WHAT IT DOES: Whether item 4 is called off: button II pressed with the item direction (pad bit 4) held.
 * WAITS: no.
 */
bool maria_item4_cancel(void)
{
    return (g.pad_pressed & PAD_II) != 0 && (g.pad_held & PAD_DOWN_HELD) != 0;
}

/*
 * @routine 01E0:0C6 MariaItem4End
 * WHAT IT DOES: Ends item 4: slot 5 as kind 9, the hit timer $30; in the air (step 2) she falls, else she jumps.
 * WAITS: no.
 */
void maria_item4_end(void)
{
    Object *o = maria();

    maria_clear_slot5_as_kind9();
    HIT_TIMER(o) = ITEM4_END_HIT_TIMER;
    if (SUBSTATE(o) == STEP_AIR) {
        maria_to_fall();
        return;
    }
    maria_jump();
}

/* The first of her three low columns (read $12 below her) whose answer has bits $24: its number and those bits in *answer; -1
   and 0 when none does. (The record's MariaLowColumnsBlocked, which maria_e2_terrain.c keeps private; the same reads.) */
static int low_columns_blocked(uint8_t *answer)
{
    Object *o = maria();
    unsigned column;
    uint8_t read;

    for (column = 0; column < LOW_COLUMNS; column++) {
        read = maria_read_below((uint8_t)(object_x_low(o) + maria_column_offset(column)), BELOW_LOW).answer;
        if (read & TILE_BLOCKS) {
            *answer = (uint8_t)(read & TILE_BLOCKS);
            return (int)column;
        }
    }
    *answer = 0;
    return -1;
}

/*
 * @routine 01E0:00D MariaItem4Blocked
 * WHAT IT DOES: Whether item 4's walk finds the way ahead OPEN (true) at her low columns: with a mark under her (bits 2 or 5 of
 * her three columns) any of bits 2 and 5 of the first blocking column's answer blocks, else its bit 5 alone; and only the second
 * column's block counts (the record compares the column with 2 and with 0 and leaves the result open at both).
 * WAITS: no.
 */
bool maria_item4_blocked(void)
{
    uint8_t answer;
    int column = low_columns_blocked(&answer);
    uint8_t blocking = (uint8_t)(answer & (columns_marked() ? MARK_FLOOR : MARK_ABOVE_ONLY));

    return blocking == 0 || column == 2 || column == 0;
}

/* A step the way she faces, then the other side's pad override off. */
static void item4_step(void)
{
    Object *o = maria();
    uint16_t speed;

    maria_animation_tick();
    speed = maria_table16(MT_ITEM4_WALK_SPEEDS, o->facing_left);
    o->vx = (int16_t)speed;
    other_side_off();
}

/*
 * @routine 01DF:76B MariaItem4Walk
 * WHAT IT DOES: Item 4's walk (step 1): no X speed; called off, it ends; the columns and her footing (without it, on a mark the
 * pad's third and fourth overrides follow whether she is low on the screen ($B0); else a row lower to look again, and the air
 * when there is still none); the jump; a landing; then right or left held and the way open a pixel on, she walks ($0050 or $FFB0)
 * with her animation; else she stands still.
 * WAITS: no.
 */
void maria_item4_walk(void)
{
    Object *o = maria();
    bool open;

    maria_stop_x();
    if (maria_item4_cancel()) {
        maria_item4_end();
        return;
    }
    maria_read_columns();
    if (maria_has_no_footing()) {
        if (columns_marked()) {
            g.pad_overrides[2] = 0;
            g.pad_overrides[3] = 0;
            if (object_y_low(o) >= ITEM4_LOW_Y) {
                g.pad_overrides[2] = 1;
                g.pad_overrides[3] = 1;
            }
        } else {
            object_set_y_low(o, (uint8_t)(object_y_low(o) + 1));
            maria_read_columns();
            if (maria_has_no_footing()) {
                maria_item4_to_air();
                return;
            }
        }
    }
    if (maria_jump_pressed()) {
        maria_item4_jump();
        return;
    }
    (void)maria_land_on_floor();
    if (g.pad_held & PAD_RIGHT_BIT) {
        o->facing_left = 0;
        object_set_x_low(o, (uint8_t)(object_x_low(o) + 1));
        open = maria_item4_blocked();
        object_set_x_low(o, (uint8_t)(object_x_low(o) - 1));
    } else if (g.pad_held & PAD_LEFT_BIT) {
        o->facing_left = 1;
        object_set_x_low(o, (uint8_t)(object_x_low(o) - 1));
        open = maria_item4_blocked();
        object_set_x_low(o, (uint8_t)(object_x_low(o) + 1));
    } else {
        maria_item4_still();
        return;
    }
    if (open) {
        item4_step();
        return;
    }
    maria_stop_x();
    maria_item4_still();
}

/*
 * @routine 01E0:031 MariaItem4Air
 * WHAT IT DOES: Item 4 in the air (step 2): called off, it ends; falling, on a floor her columns stand on or a column with bit 2
 * or 5 she lands: her Y up by the column's row, slots 1 and 2 as kind 5, sound $30 for a hard landing (Y speed $06xx or more)
 * or $4A, no speed, and on the ground; else the bit-3 burst. Then gravity $0048 held at $07xx, and from $06xx down slot 5's hitbox
 * is live.
 * WAITS: no.
 */
void maria_item4_air(void)
{
    Object *o = maria();
    uint8_t column = 0;
    bool landed = false;

    if (maria_item4_cancel()) {
        maria_item4_end();
        return;
    }
    if (o->vy >= 0) {
        landed = floor_to_stand_on(&column);
        if (!landed) {
            for (column = 0; column < 3; column++) {
                if (g.column_hit[column] & MARK_FLOOR) {
                    landed = true;
                    break;
                }
            }
        }
        if (landed) {
            object_set_y_low(o, (uint8_t)(object_y_low(o) - g.column_row[column]));
            maria_replace_slots_one_two_kind5();
            sound_play(o->vy >= HARD_LANDING_SPEED * 0x100 ? SOUND_ITEM4_HARD : SOUND_ITEM4_LAND);
            maria_stop_moving();
            maria_item4_landed();
            return;
        }
        maria_check_bit3_under();
    }
    object_pull_down(o, ITEM4_PULL, FALL_TOP_SPEED);
    if (o->vy >= HARD_LANDING_SPEED * 0x100)
        g.objects[SLOT_ITEM].hitbox_on = 1;
}

/*
 * @routine 01DF:6AE MariaStateItem4
 * WHAT IT DOES: State $10, item 4: slot 5's hitbox off, then the step's handler (the three words of the original's table by step:
 * start, walk, air).
 * WAITS: no.
 */
void maria_state_item4(void)
{
    g.objects[SLOT_ITEM].hitbox_on = 0;
    switch (SUBSTATE(maria())) {
    case 0:
        maria_item4_start();
        break;
    case STEP_WALK:
        maria_item4_walk();
        break;
    default:
        maria_item4_air();
        break;
    }
}

/*
 * @routine 01E0:0EA MariaStateSequence
 * WHAT IT DOES: State $11, her pad sequence's move: her animation; at frame $46 with under $0C of its time left, she stands on a
 * floor her columns stand on, else falls (and the step goes on to 1), g.attack_kind cleared either way; before that, the columns
 * and a landing when she has footing.
 * WAITS: no.
 */
void maria_state_sequence(void)
{
    Object *o = maria();
    uint8_t column;

    maria_animation_tick();
    if (o->frame == FRAME_SEQUENCE_END && ANIMATION_TIMER(o) < SEQUENCE_LAND_TIMER) {
        g.attack_kind = 0;
        if (floor_to_stand_on(&column)) {
            maria_stand();
            return;
        }
        maria_to_fall();
        SUBSTATE(o)++;
        return;
    }
    maria_read_columns();
    if (!maria_has_no_footing())
        (void)maria_land_on_floor();
}
