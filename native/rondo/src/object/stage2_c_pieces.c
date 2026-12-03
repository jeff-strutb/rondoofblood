/*
 * stage2_c_pieces.c: stage 2's pieces, pictures and bubbles of slice C (the record's stage02_objects_e.c, runs C82A to
 * CB43 and the piece breaking at CB4F): kinds $4D, $2C, $2E, $2F and $42.
 */
#include "audio/audio.h"
#include "data/stage2_c_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2_c.h"

/* The own state of a piece and of a bubble. */
typedef OBJECT_OWN_VIEW {
    uint8_t next;                       /* a piece: the tile script step; a bubble: its life */
    uint8_t place;                      /* a piece: its place (record number times 16) */
    uint16_t drift;                     /* a bubble: its drift to the left, 8.8, taken off X each frame */
    uint8_t unused;
    uint8_t swing_angle;                /* a bubble: the swing's angle */
    uint16_t swing;                     /* a bubble: its swing's size, 8.8 */
} Stage2Piece;
OBJECT_OWN_FITS(Stage2Piece);
#define PIECE_NEXT(o) (OBJECT_OWN(Stage2Piece, o)->next)
#define PIECE_PLACE(o) (OBJECT_OWN(Stage2Piece, o)->place)
#define RAIN_COUNT(o) (OBJECT_OWN(Stage2Piece, o)->swing_angle)
static inline uint16_t bubble_drift(const Object *o) { return OBJECT_OWN(const Stage2Piece, o)->drift; }
static inline void bubble_set_drift(Object *o, uint16_t drift) { OBJECT_OWN(Stage2Piece, o)->drift = drift; }
static inline uint16_t bubble_swing(const Object *o) { return OBJECT_OWN(const Stage2Piece, o)->swing; }
static inline void bubble_set_swing(Object *o, uint16_t size) { OBJECT_OWN(Stage2Piece, o)->swing = size; }

/* The bytes of a piece record (stage2_piece_record_byte's offsets). */
enum { PIECE_HITS = -1, PIECE_W = 0, PIECE_H = 1, PIECE_SCRIPT = 2, PIECE_ROW = 3, PIECE_KIND = 4, PIECE_SPEEDS = 5 };

#define SPRITE_SET_PIECES 6u
#define PICTURE_FRAME 0x0Cu
#define FLICKER 0x10u                           /* sprite attribute bit 4 */
#define BREAK_SOUND 0x7Fu
#define INVULNERABLE_FRAMES 0x18u
#define SPEED_PER_SLOT_FIRST 0x10u

/*
 * @routine 051E:02A LoadPieceBySlot051B
 * WHAT IT DOES: State 0 loads the record as sprite set 6, with the frame and speeds the tables give for this slot (from $10);
 * later it falls and is cleared below (the slice B routine).
 * WAITS: no.
 */
void stage2_kind_4d(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t index;

    if (o->state != 0) {
        stage2_fall_and_clear_below(slot);
        return;
    }
    (void)object_load_record(slot);
    o->sprite_set = SPRITE_SET_PIECES;
    index = (uint8_t)(slot - SPEED_PER_SLOT_FIRST);
    o->frame = stage2_piece_slot_frame(index);
    o->vx = (int16_t)stage2_piece_slot_speed_x(index);
    o->vy = (int16_t)stage2_piece_slot_speed_y(index);
}

/*
 * @routine 051E:07C LoadPictureFrame0C_051B
 * WHAT IT DOES: State 0 loads the record as sprite set 6 frame $0C; later does nothing.
 * WAITS: no.
 */
void stage2_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->sprite_set = SPRITE_SET_PIECES;
    o->frame = PICTURE_FRAME;
}

/*
 * @routine 051E:101 EmitBubbles051B
 * WHAT IT DOES: State 0 loads the record and picks the first wait (a random timer); later counts the wait and emits a bubble
 * from a point of the stage's tables.
 * WAITS: no.
 */
void stage2_kind_2e(unsigned slot)
{
    if (g.objects[slot].state != 0) {
        stage2_spawn_point_from_tables(slot);
        return;
    }
    (void)object_load_record(slot);
    stage2_random_timer10(slot);
}

/* The scroll's X speed over four, sign kept, taken off the bubble's X (the camera moves it against itself). */
static void bubble_move_against_scroll(Object *o)
{
    /* the speed (a signed byte, whole pixels) over four, as a 16.8 value, less from X */
    int32_t quarter = (int32_t)(int8_t)g.speed_x[0] * 64;

    o->x = (o->x - (uint32_t)quarter) & OBJ_POS_MASK;
}

/*
 * @routine 051E:17E BubbleRiseAndSway051B
 * WHAT IT DOES: A bubble. State 0 loads it as sprite set 6 with a rise, drift and swing from tables and a life of $80-$FF.
 * Then steps its list, rises, drifts left by its drift word and swings on the cosine; on the life's end it flickers
 * (attribute bit 4) for $10 frames and goes. Off the first screen it goes; it also moves against the camera's
 * horizontal speed over 4.
 * WAITS: no.
 */
void stage2_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint32_t product;

    if (o->state == 0) {
        uint8_t row;

        (void)object_load_record(slot);
        o->sprite_set = SPRITE_SET_PIECES;
        row = (uint8_t)(PIECE_PLACE(o) << 2);
        row = (uint8_t)(row + stage2_bubble_first_row(o->start_arg));
        o->vy = (int16_t)(stage2_bubble_motion(row, 0) | stage2_bubble_motion(row, 1) << 8);
        bubble_set_drift(o, (uint16_t)(stage2_bubble_motion(row, 2) | stage2_bubble_motion(row, 3) << 8));
        row = (uint8_t)(PIECE_PLACE(o) << 1);
        bubble_set_swing(o, (uint16_t)(stage2_bubble_swing(row, 0) | stage2_bubble_swing(row, 1) << 8));
        PIECE_NEXT(o) = (uint8_t)((next_random(g.random) & 0x7Fu) + 0x80u);
        return;
    }
    if (--PIECE_NEXT(o) == 0) {
        if (o->sprite_attr & FLICKER) {
            object_clear(slot);
            return;
        }
        PIECE_NEXT(o) = 0x10;
        o->sprite_attr |= FLICKER;
    }
    (void)object_step_frames(slot, stage2_bubble_list());
    object_apply_velocity_y(slot);
    /* the drift word added to X (fraction and pixel), the screen byte one less */
    o->x = (o->x + 0xFF0000u + bubble_drift(o)) & OBJ_POS_MASK;
    object_apply_velocity_x(slot);
    product = scale_by_cosine(RAIN_COUNT(o), bubble_swing(o));
    o->vx = (int16_t)(product >> 8);
    object_apply_velocity_x(slot);
    RAIN_COUNT(o) = (uint8_t)(RAIN_COUNT(o) + 2u);
    if (o->start_arg == 0) {
        if (((object_y_screen(o) & 0x80u) | object_x_screen(o)) & 0x80u) {
            object_clear(slot);
            return;
        }
    } else if (((object_y_screen(o) & 0x01u) | object_x_screen(o)) & 0x80u) {
        object_clear(slot);
        return;
    }
    bubble_move_against_scroll(o);
}

/* @routine 051E:344 BitOfY051B: 1 shifted left `count` times, in a byte (0 from 8 shifts on). */
static uint8_t bit_of(uint8_t count)
{
    uint8_t mask = 0x01;

    for (; count != 0; count--)
        mask = (uint8_t)(mask << 1);
    return mask;
}

/*
 * @routine 051E:34F BreakPieceByHits051B
 * WHAT IT DOES: Redraws the piece's current tile script (while it lies off the first screen's origin); a hit that the piece's
 * table takes draws the next one, with sound $7F and debris, and moves by the piece's speeds. After the record's number of
 * hits it sets its pieces_broken bit and becomes the record's kind, at rest.
 * WAITS: no.
 */
static void break_piece_by_hits(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t place = PIECE_PLACE(o), row, script, hits, speeds;

    if (object_px_x(o) >= 0x100 || object_px_y(o) >= 0x100)
        draw_tile_script((uint8_t)(stage2_piece_record_byte(PIECE_SCRIPT, place) + PIECE_NEXT(o)), 0);
    row = (uint8_t)(stage2_piece_record_byte(PIECE_ROW, PIECE_PLACE(o)) << 4);
    row = (uint8_t)(row + o->hit_taken);
    if (!stage2_piece_takes_hit(row))
        return;
    o->invuln_timer = INVULNERABLE_FRAMES;
    place = PIECE_PLACE(o);
    script = (uint8_t)(stage2_piece_record_byte(PIECE_SCRIPT, place) + PIECE_NEXT(o) + 1u);
    draw_tile_script(script, 0);
    sound_play(BREAK_SOUND);
    start_debris_burst(slot, 1);
    place = PIECE_PLACE(o);
    PIECE_NEXT(o)++;
    hits = PIECE_NEXT(o);
    if (hits < stage2_piece_record_byte(PIECE_HITS, place)) {
        speeds = (uint8_t)(((uint8_t)(hits - 1u) << 1) + PIECE_PLACE(o));
        object_set_vx_high(o, stage2_piece_record_byte(PIECE_SPEEDS, speeds));      /* the speeds' fractions stay */
        object_set_vy_high(o, stage2_piece_record_byte(PIECE_SPEEDS + 1, speeds));
        object_apply_velocity(slot);
        return;
    }
    g.pieces_broken |= bit_of(o->start_arg);
    o->kind = stage2_piece_record_byte(PIECE_KIND, place);
    o->state = 0;
    object_set_vx_high(o, 0);
    object_set_vy_high(o, 0);
}

/*
 * @routine 051E:30C PieceObjectInit051B
 * WHAT IT DOES: State 0: unless pieces_broken has the bit its start argument picks (then the object is cleared), loads the
 * record and draws the tile script its 16-byte piece record names, with the record's hit box. Later: breaks by hits.
 * WAITS: no.
 */
void stage2_kind_42(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t place;

    if (o->state != 0) {
        break_piece_by_hits(slot);
        return;
    }
    if ((bit_of(o->start_arg) & g.pieces_broken) != 0) {
        object_clear(slot);
        return;
    }
    (void)object_load_record(slot);
    place = (uint8_t)(o->start_arg << 4);
    PIECE_PLACE(o) = place;
    o->hitbox_half_w = stage2_piece_record_byte(PIECE_W, place);
    o->hitbox_half_h = stage2_piece_record_byte(PIECE_H, place);
    draw_tile_script((uint8_t)(stage2_piece_record_byte(PIECE_SCRIPT, place) + PIECE_NEXT(o)), 0);
}
