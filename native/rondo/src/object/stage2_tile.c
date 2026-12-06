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

/* @routine 072A:055 BitMaskFromIndex072A: the byte with only bit `index` set; 0 for an index of 8 or more.
   @routine 051A:055 BitMaskFromIndex */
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
    /* The speeds' whole parts 0 and their fractions are 0 too: the piece is only ever started by the stream (place_object, which
       empties the slot), nothing in this kind adds to a speed, and break_piece writes both speeds whole. */
    o->vx = 0;
    o->vy = 0;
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
 * @routine 025A:0A8 HitTilePiece025A
 * @routine 07DA:0A8 HitTilePiece07DA
 * @routine 05CA:0A8 HitTilePiece05CA
 * @routine 05CA:0BC BounceThenOpen05CA
 * @routine 072A:0BC BounceThenOpen072A
 * @routine 088A:0A8 HitTilePiece088A
 * @routine 088A:0BC BounceThenOpen088A
 * @routine 09EA:0A8 HitTilePiece09EA
 * @routine 09EA:0BC BounceThenOpen09EA
 * @routine 0B4A:0A8 HitTilePiece0B4A
 * @routine 0B4A:0BC BounceThenOpen0B4A
 * @routine 0CAA:0A8 HitTilePiece0CAA
 * @routine 0CAA:0BC BounceThenOpen0CAA
 * @routine 0E0A:0A8 HitTilePiece0E0A
 * @routine 0E0A:0BC BounceThenOpen0E0A
 * @routine 0EBA:0A8 HitTilePiece0EBA
 * @routine 0EBA:0BC BounceThenOpen0EBA
 * @routine 0F6A:0A8 HitTilePiece0F6A
 * @routine 0F6A:0BC BounceThenOpen0F6A
 * @routine 13FA:0A8 HitTilePiece13FA
 * @routine 13FA:0BC BounceThenOpen13FA
 * @routine 16CA:0A8 HitTilePiece16CA
 * @routine 16CA:0BC BounceThenOpen16CA
 * @routine 18DA:0A8 HitTilePiece18DA
 * @routine 18DA:0BC BounceThenOpen18DA
 * @routine 101A:0A8 HitTilePiece101A
 * @routine 101A:0BC BounceThenOpen101A
 * @routine 117A:0A8 HitTilePiece117A
 * @routine 12DA:0A8 HitTilePiece12DA
 * @routine 12DA:0BC BounceThenOpen12DA
 * @routine 161A:0A8 HitTilePiece161A
 * @routine 117A:0BC BounceThenOpen117A
 * @routine 161A:0BC BounceThenOpen161A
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
    /* The record's two bytes are the speeds' whole parts; the fractions are 0 (the stream emptied the slot, only these two writes
       and object_apply_velocity, which does not change a speed, touch the speeds), so the speeds are written whole. */
    o->vx = (int16_t)(uint16_t)(tile_piece_record(step, FIELD_RECORD_SPEEDS) << 8);
    o->vy = (int16_t)(uint16_t)(tile_piece_record(step, FIELD_RECORD_SPEEDS + 1u) << 8);
    object_apply_velocity(slot);
}

/*
 * @routine 051A:082 DrawTilePiece051A (from $A890: the table entry)
 * @routine 025A:082 DrawTilePiece025A
 * @routine 05CA:082 DrawTilePiece05CA
 * @routine 072A:01D TilePieceObject072A
 * @routine 07DA:082 DrawTilePiece07DA
 * @routine 088A:082 DrawTilePiece088A
 * @routine 09EA:082 DrawTilePiece09EA
 * @routine 0B4A:082 DrawTilePiece0B4A
 * @routine 0CAA:082 DrawTilePiece0CAA
 * @routine 0E0A:082 DrawTilePiece0E0A
 * @routine 0EBA:082 DrawTilePiece0EBA
 * @routine 0F6A:082 DrawTilePiece0F6A
 * @routine 101A:082 DrawTilePiece101A
 * @routine 10CA:082 DrawTilePiece10CA
 * @routine 117A:082 DrawTilePiece117A
 * @routine 12DA:082 DrawTilePiece12DA
 * @routine 13FA:082 DrawTilePiece13FA
 * @routine 161A:082 DrawTilePiece161A
 * @routine 16CA:082 DrawTilePiece16CA
 * @routine 18DA:082 DrawTilePiece18DA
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
