/*
 * stage5_a_tile.c: zStage 5's tile piece (kind $17; the record's enemies_stage06_temp.c 093A:01D, 072A:060 to 072A:082 and the code at
 * $A8A8 and $A8BC, BreakPieceByCount093A, of stage05_objects_a.c). A piece of the scenery drawn from a tile script: while the camera
 * has it on screen it redraws its script each frame; a damaging hit breaks it a step at a time, drawing the next script, sounding $19
 * and bursting debris, and at its last break it becomes the kind its record names. The same code as stage 2's (stage2_tile.c), with
 * this overlay's tables.
 *
 * The kind's own bytes are named below: BREAKS_TAKEN and PIECE_NUMBER.
 */
#include "audio/audio.h"
#include "data/stage5_a_tables.h"
#include "object/object.h"
#include "object/stage5_a.h"
#include "object/stage5.h"
#include "system/tile_script.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t breaks;                     /* the breaks it has taken */
    uint8_t piece;                      /* its record's number in the table (the start argument) */
} BreakableTile;
OBJECT_OWN_FITS(BreakableTile);
#define BREAKS_TAKEN(o) (OBJECT_OWN(BreakableTile, o)->breaks)
#define PIECE_NUMBER(o) (OBJECT_OWN(BreakableTile, o)->piece)

#define BREAK_SOUND 0x19u
#define BREAK_INVULNERABLE 0x18u        /* frames after a break it cannot be hit again */
#define PAGE 0x100u                     /* a pixel position of this or more is off the first screen */
#define Y_SCREEN_ABOVE 0xFFu            /* the screens above and below the first the piece is drawn from at the edge */
#define Y_SCREEN_BELOW 0x01u
#define Y_ABOVE_FROM 0xC0u              /* drawn from this Y on the screen above */
#define Y_BELOW_UNTIL 0x40u             /* and up to this Y on the screen below */

/* @routine 072A:055 BitMaskFromIndex072A: the byte with only bit `index` set; 0 for an index of 8 or more. */
static uint8_t bit_mask(uint8_t index)
{
    return index < 8 ? (uint8_t)(1u << index) : 0;
}

/* The tile script the piece draws now: its record's script plus the breaks it has had. */
static void draw_piece(const Object *o)
{
    draw_tile_script(o, (uint8_t)(stage5_tile_record(PIECE_NUMBER(o)).script + BREAKS_TAKEN(o)), 0);
}

/*
 * @routine 093A:0BC BreakPieceByCount093A (its last part)
 * WHAT IT DOES: The last break: marks the piece's bit in the stage's flags so that it does not come back, becomes the kind its record
 * names (state 0) and stops.
 * WAITS: no.
 */
static void finish_breaking(Object *o)
{
    g.pieces_broken |= bit_mask(o->start_arg);
    o->kind = stage5_tile_record(PIECE_NUMBER(o)).kind;
    o->state = 0;
    o->vx = 0;                      /* the stream emptied the slot and this kind only ever wrote speeds' whole parts: the fractions are 0 */
    o->vy = 0;
}

/*
 * @routine 093A:0A8 (the code at $A8A8, left as bytes by the record), 093A:0BC BreakPieceByCount093A
 * WHAT IT DOES: A break: the piece cannot be hit for $18 frames, draws the next of its scripts, sounds $19, bursts debris, counts the
 * break and, when its record's breaks are used up, finishes; else takes the speed that break gives and moves.
 * WAITS: no.
 */
static void break_piece(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage5Velocity speed;

    o->invuln_timer = BREAK_INVULNERABLE;
    draw_tile_script(o, (uint8_t)(stage5_tile_record(PIECE_NUMBER(o)).script + BREAKS_TAKEN(o) + 1u), 0);
    sound_play(BREAK_SOUND);
    start_debris_burst(slot, 1);
    BREAKS_TAKEN(o)++;
    if (BREAKS_TAKEN(o) >= stage5_tile_record(PIECE_NUMBER(o)).breaks) {
        finish_breaking(o);
        return;
    }
    speed = stage5_tile_speed(PIECE_NUMBER(o), (uint8_t)(BREAKS_TAKEN(o) - 1u));
    o->vx = speed.vx;                       /* whole speeds: the fractions are 0 (as above) */
    o->vy = speed.vy;
    object_apply_velocity(slot);
}

/*
 * @routine 072A:082 DrawTilePiece072A
 * @routine 093A:082 DrawTilePiece093A
 * WHAT IT DOES: Looks in the entries table at the row its record gives plus the hit taken: a non-zero entry breaks the piece.
 * WAITS: no.
 */
static void check_hit(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t row = stage5_tile_record(PIECE_NUMBER(o)).row;

    if (stage5_tile_entry(row, o->hit_taken) != 0)
        break_piece(slot);
}

/*
 * @routine 072A:060 TilePieceInRange072A
 * WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a pixel X of $100 or more it is; with X and Y
 * under $100 it goes straight on to the table entry; a Y of $FFC0 to $FFFF draws it, as does $0100 to $013F, and any other Y not at all.
 * WAITS: no.
 */
static void in_range(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (object_px_x(o) < PAGE) {
        if (object_px_y(o) < PAGE) {
            check_hit(slot);
            return;
        }
        if (object_y_screen(o) == Y_SCREEN_ABOVE) {
            if (object_px_y_in_screen(o) < Y_ABOVE_FROM)
                return;
        } else {
            if (object_y_screen(o) != Y_SCREEN_BELOW || object_px_y_in_screen(o) >= Y_BELOW_UNTIL)
                return;
        }
    }
    draw_piece(o);
    check_hit(slot);
}

/*
 * @routine 093A:01D TilePieceObject093A
 * WHAT IT DOES: A piece of the scenery drawn from a tile script. In state 0 the object is cleared when the bit its start argument
 * names is set in the stage's flags; otherwise it loads its record, takes its record offset as the start argument times 16, copies two bytes of
 * its record into its hit box and draws the tile script the record names (plus the breaks taken). In later states it checks its place.
 * WAITS: no.
 */
void stage5_kind_17(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        in_range(slot);
        return;
    }
    if (g.pieces_broken & bit_mask(o->start_arg)) {
        object_clear(slot);
        return;
    }
    (void)object_load_record(slot);
    PIECE_NUMBER(o) = o->start_arg;
    o->hitbox_half_w = stage5_tile_record(PIECE_NUMBER(o)).half_w;
    o->hitbox_half_h = stage5_tile_record(PIECE_NUMBER(o)).half_h;
    draw_piece(o);
}
