/*
 * stage2_tile.c: stage 2's tile piece (kind $17, the record's src/rondo/object/enemies_stage06_temp.c, 051A:01D and 051A:060 to
 * 051A:082, and the code at $A8A8 the record leaves as bytes). A piece of the scenery drawn from a tile script: while the camera has
 * it on screen it redraws its script each frame; a damaging hit breaks it a step at a time, drawing the next script, sounding
 * $19 and throwing six pieces (kind $9A) out, and at its last break it becomes the kind its record names.
 */
#include "audio/audio.h"
#include "data/gate_tables.h"
#include "object/item_views.h"
#include "object/stage2.h"
#include "system/tile_script.h"

#define SLOT_PIECES_FIRST 0x30u         /* the free slots the six pieces take: $30 to $3F */
#define SLOT_PIECES_END 0x40u
#define PIECES_THROWN 6u
#define KIND_PIECE 0x9Au                /* a piece thrown out, the common thrown item */
#define BREAK_SOUND 0x19u
#define BREAK_INVULNERABLE 0x18u        /* frames after a break it cannot be hit again */
#define Y_SCREEN_ABOVE 0xFFu            /* the screens above and below the first the piece is drawn from at the edge */
#define Y_SCREEN_BELOW 0x01u
#define Y_ABOVE_FROM 0xC0u              /* drawn from this Y on the screen above */
#define Y_BELOW_UNTIL 0x40u             /* and up to this Y on the screen below */
#define FIELD_RECORD_BREAKS 0u          /* the fields of tile_piece_record */
#define FIELD_RECORD_HALF_W 1u
#define FIELD_RECORD_HALF_H 2u
#define FIELD_RECORD_ITEM 3u
#define FIELD_RECORD_ROW 4u
#define FIELD_RECORD_KIND 5u
#define FIELD_RECORD_SPEEDS 6u

/* The tile piece's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t breaks;                     /* the breaks it has had */
    uint8_t record;                     /* its record's place in tile_piece_record: the start argument times 16 */
} Stage2TilePiece;
OBJECT_OWN_FITS(Stage2TilePiece);
#define PIECE_RECORD(o) (OBJECT_OWN(Stage2TilePiece, o)->record)
#define PIECE_BREAKS(o) (OBJECT_OWN(Stage2TilePiece, o)->breaks)
/* The pieces (kind $9A, the thrown item) it throws out: item_views.h's ItemOwn, the value it is given (1) its number and its own
   number, 0 to 5, its row. */
#define THROWN_VALUE(o) (OBJECT_OWN(ItemOwn, o)->first)
#define THROWN_PIECE_NUMBER(o) (OBJECT_OWN(ItemOwn, o)->second)

/* @routine 072A:055 BitMaskFromIndex072A: the byte with only bit `index` set; 0 for an index of 8 or more. */
static uint8_t bit_mask(uint8_t index)
{
    return index < 8 ? (uint8_t)(1u << index) : 0;
}

/* The tile script the piece draws now: its record's script plus the breaks it has had (PIECE_BREAKS). */
static void draw_piece(const Object *o)
{
    draw_tile_script((uint8_t)(tile_piece_record(PIECE_RECORD(o), FIELD_RECORD_ITEM) + PIECE_BREAKS(o)), 0);
}

/*
 * @routine 072A:0A8 (the code the record leaves from $A8EE on)
 * WHAT IT DOES: The last break: marks the piece's bit in the stage's flags so that it does not come back, becomes the kind its record
 * names (state 0) and stops.
 * WAITS: no.
 */
static void finish_breaking(Object *o)
{
    g.pieces_broken |= bit_mask(o->start_arg);
    o->kind = tile_piece_record(PIECE_RECORD(o), FIELD_RECORD_KIND);
    o->state = 0;
    object_set_vx_high(o, 0);           /* the speeds' fractions stay */
    object_set_vy_high(o, 0);
}

/* The code at $A90B: throws six pieces (kind $9A, `value` in THROWN_VALUE, their number in THROWN_PIECE_NUMBER) out from the piece. */
static void throw_pieces(unsigned slot, uint8_t value)
{
    for (unsigned number = 0; number < PIECES_THROWN; number++) {
        int to = object_find_free(SLOT_PIECES_FIRST, SLOT_PIECES_END);

        if (to < 0)
            return;
        THROWN_VALUE(&g.objects[to]) = value;
        object_start_at_place(KIND_PIECE, slot, (unsigned)to);
        THROWN_PIECE_NUMBER(&g.objects[to]) = (uint8_t)number;
    }
}

/*
 * @routine 051A:0A8 (the code at $A8A8, left as bytes by the record)
 * WHAT IT DOES: A break: the piece cannot be hit for $18 frames, draws the next of its scripts, sounds $19, throws six pieces out,
 * counts the break and, when its record's breaks are used up, finishes; else takes the speed that break gives and moves.
 * WAITS: no.
 */
static void break_piece(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t step;

    o->invuln_timer = BREAK_INVULNERABLE;
    draw_tile_script((uint8_t)(tile_piece_record(PIECE_RECORD(o), FIELD_RECORD_ITEM) + PIECE_BREAKS(o) + 1u), 0);
    sound_play(BREAK_SOUND);
    throw_pieces(slot, 1);
    PIECE_BREAKS(o)++;
    if (PIECE_BREAKS(o) >= tile_piece_record(PIECE_RECORD(o), FIELD_RECORD_BREAKS)) {
        finish_breaking(o);
        return;
    }
    step = (uint8_t)((uint8_t)(PIECE_BREAKS(o) - 1u) * 2u + PIECE_RECORD(o));
    object_set_vx_high(o, tile_piece_record(step, FIELD_RECORD_SPEEDS));        /* the speeds' fractions stay */
    object_set_vy_high(o, tile_piece_record(step, FIELD_RECORD_SPEEDS + 1u));
    object_apply_velocity(slot);
}

/*
 * @routine 051A:082 DrawTilePiece051A (from $A890: the table entry)
 * WHAT IT DOES: Looks in the entries table at the row its record gives plus the hit taken: a non-zero entry breaks the piece.
 * WAITS: no.
 */
static void check_hit(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t row = tile_piece_record(PIECE_RECORD(o), FIELD_RECORD_ROW);

    if (tile_piece_entry((uint8_t)((uint8_t)(row << 4) + o->hit_taken)) != 0)
        break_piece(slot);
}

/*
 * @routine 051A:060 TilePieceInRange051A
 * WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
 * straight on to the table entry; high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and any other high Y not at all.
 * WAITS: no.
 */
static void in_range(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (object_px_x(o) < 0x100) {
        if (object_y_screen(o) == 0) {
            check_hit(slot);
            return;
        }
        if (object_y_screen(o) == Y_SCREEN_ABOVE) {
            if (object_y_low(o) < Y_ABOVE_FROM)
                return;
        } else {
            if (object_y_screen(o) != Y_SCREEN_BELOW || object_y_low(o) >= Y_BELOW_UNTIL)
                return;
        }
    }
    draw_piece(o);
    check_hit(slot);
}

/*
 * @routine 051A:01D TilePieceObject051A
 * WHAT IT DOES: A piece of the scenery drawn from a tile script. In state 0 the object is cleared when the bit its start argument
 * names is set in the stage's flags; otherwise it loads its record, takes PIECE_RECORD as the start argument times 16, copies two bytes of
 * its record into its hit box and draws the tile script the record names (plus PIECE_BREAKS). In later states it checks its place.
 * WAITS: no.
 */
void stage2_kind_17(unsigned slot)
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
    PIECE_RECORD(o) = (uint8_t)(o->start_arg << 4);
    o->hitbox_half_w = tile_piece_record(PIECE_RECORD(o), FIELD_RECORD_HALF_W);
    o->hitbox_half_h = tile_piece_record(PIECE_RECORD(o), FIELD_RECORD_HALF_H);
    draw_piece(o);
}
