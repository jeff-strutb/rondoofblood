/*
 * tile_piece_debris.c: the tile piece that bursts into debris (kind $17 of stage 6's and stage 7's overlays; the record's
 * enemies_stage06_temp.c, tile_piece_hit_c.c and stage0608_entries_c.c). A piece of the scenery drawn from a tile script: while the
 * camera has it on screen it redraws its script each frame; a damaging hit breaks it a step at a time, drawing the next script,
 * sounding $19 and bursting debris, and at its last break it becomes the kind its record names. The overlay in play gives the tables
 * (data/gate_tables.h tile_piece_record, tile_piece_entry). Stage 2's piece (stage2_tile.c) throws pieces instead of bursting.
 */
#include "audio/audio.h"
#include "data/gate_tables.h"
#include "object/object.h"
#include "object/tile_piece.h"
#include "system/tile_script.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t breaks;                     /* the breaks it has taken */
    uint8_t record_offset;              /* its record's offset in the table (the start argument times 16) */
} TilePiece;
OBJECT_OWN_FITS(TilePiece);
#define BREAKS_TAKEN(o) (OBJECT_OWN(TilePiece, o)->breaks)
#define RECORD_OFFSET(o) (OBJECT_OWN(TilePiece, o)->record_offset)

#define BREAK_SOUND 0x19u
#define BREAK_INVULNERABLE 0x18u        /* frames after a break it cannot be hit again */
#define PAGE 0x100u                     /* a pixel position of this or more is off the first screen */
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

void start_debris_burst(unsigned slot, unsigned timer);     /* @routine 025A:10B StartDebrisBurst (the core's) */

/* The byte with only bit `index` set; 0 for an index of 8 or more. */
static uint8_t bit_mask(uint8_t index)
{
    return index < 8 ? (uint8_t)(1u << index) : 0;
}

/* The tile script the piece draws now: its record's script plus the breaks it has had. */
static void draw_piece(const Object *o)
{
    draw_tile_script((uint8_t)(tile_piece_record(RECORD_OFFSET(o), FIELD_RECORD_ITEM) + BREAKS_TAKEN(o)), 0);
}

/*
 * @routine 0A9A:0BC DebrisFlightStep0A9A
 * @routine 0BFA:0BC DebrisFlightStep0BFA
 * WHAT IT DOES: One step of a piece breaking: sound $19 and a burst of debris, then the count of breaks goes up. Under the record's
 * breaks the piece takes that break's speeds and moves; at them it marks the bit its start argument names in the stage's flags so that it
 * does not come back, becomes the kind its record names (state 0) and stops.
 */
static void debris_flight_step(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t step;

    sound_play(BREAK_SOUND);
    start_debris_burst(slot, 1);
    BREAKS_TAKEN(o)++;
    if (BREAKS_TAKEN(o) < tile_piece_record(RECORD_OFFSET(o), FIELD_RECORD_BREAKS)) {
        step = (uint8_t)((uint8_t)(BREAKS_TAKEN(o) - 1u) * 2u + RECORD_OFFSET(o));
        /* the speeds' fractions are always 0: kinds $17/$97 of stages 6 to 8 start only from the stream (slot emptied), and only
           these writes set their speeds */
        o->vx = (int16_t)((int8_t)tile_piece_record(step, FIELD_RECORD_SPEEDS) * 256);
        o->vy = (int16_t)((int8_t)tile_piece_record(step, FIELD_RECORD_SPEEDS + 1u) * 256);
        object_apply_velocity(slot);
        return;
    }
    g.pieces_broken |= bit_mask(o->start_arg);
    o->kind = tile_piece_record(RECORD_OFFSET(o), FIELD_RECORD_KIND);
    o->state = 0;
    o->vx = 0;                                          /* fractions 0, as above */
    o->vy = 0;
}

/*
 * @routine 0A9A:0A8 HitTilePiece0A9A
 * @routine 0BFA:0A8 HitTilePiece0BFA
 * @routine 0D5A:0A8 HitTilePiece0D5A
 * WHAT IT DOES: A break: the piece cannot be hit for $18 frames, draws the next of its scripts (its record's script plus the breaks taken
 * plus one), then takes a step of its breaking.
 */
static void hit_tile_piece(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->invuln_timer = BREAK_INVULNERABLE;
    draw_tile_script((uint8_t)(tile_piece_record(RECORD_OFFSET(o), FIELD_RECORD_ITEM) + BREAKS_TAKEN(o) + 1u), 0);
    debris_flight_step(slot);
}

/*
 * @routine 0A9A:082 DrawTilePiece0A9A
 * @routine 0BFA:082 DrawTilePiece0BFA
 * @routine 0D5A:082 DrawTilePiece0D5A
 * WHAT IT DOES: Draws the object's tile script (its record's script plus the breaks taken), then looks in the entries table at the row its
 * record gives plus the hit taken: a non-zero entry breaks the piece.
 */
static void draw_and_check_hit(unsigned slot, bool draw)
{
    const Object *o = &g.objects[slot];
    uint8_t row;

    if (draw)
        draw_piece(o);
    row = tile_piece_record(RECORD_OFFSET(o), FIELD_RECORD_ROW);
    if (tile_piece_entry((uint8_t)((uint8_t)(row << 4) + o->hit_taken)) != 0)
        hit_tile_piece(slot);
}

/*
 * The in-range test of the piece (code the record leaves untagged between :01D and :082).
 * WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a pixel X of $100 or more it is; with X and Y under
 * $100 it goes straight on to the table entry; a Y of $FFC0 to $FFFF draws it, as does $0100 to $013F, and any other Y not at all.
 */
static void in_range(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (object_px_x(o) < PAGE) {
        if (object_px_y(o) < PAGE) {
            draw_and_check_hit(slot, false);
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
    draw_and_check_hit(slot, true);
}

/*
 * @routine 0A9A:01D TilePieceObject0A9A
 * @routine 0BFA:01D TilePieceObject0BFA
 * WHAT IT DOES: In state 0 the object is cleared when the bit its start argument names is set in the stage's flags; otherwise it loads its
 * record, takes its record offset as the start argument times 16, copies two bytes of its record into its hit box and draws the tile
 * script the record names (plus the breaks taken). In later states it checks its place.
 */
void tile_piece_with_debris(unsigned slot)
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
    RECORD_OFFSET(o) = (uint8_t)(o->start_arg << 4);
    o->hitbox_half_w = tile_piece_record(RECORD_OFFSET(o), FIELD_RECORD_HALF_W);
    o->hitbox_half_h = tile_piece_record(RECORD_OFFSET(o), FIELD_RECORD_HALF_H);
    draw_piece(o);
}
