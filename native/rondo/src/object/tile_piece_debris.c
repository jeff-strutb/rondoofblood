/*
 * tile_piece_debris.c: the tile piece that bursts into debris (kind $17 of stage 6's, stage 7's and stage 8's overlays: 0A9A, 0BFA and
 * 0D5A; the record's enemies_stage06_temp.c, tile_piece_hit_c.c and stage0608_entries_c.c). A piece of the scenery drawn from a tile script: while the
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
    uint8_t piece;                      /* its record's number in the table (the start argument) */
} TilePiece;
OBJECT_OWN_FITS(TilePiece);
#define BREAKS_TAKEN(o) (OBJECT_OWN(TilePiece, o)->breaks)
#define PIECE_NUMBER(o) (OBJECT_OWN(TilePiece, o)->piece)

#define BREAK_SOUND 0x19u
#define BREAK_INVULNERABLE 0x18u        /* frames after a break it cannot be hit again */
#define PAGE 0x100u                     /* a pixel position of this or more is off the first screen */
#define Y_ABOVE_FROM 0xFFC0u            /* a pixel Y from here (the 64 above the first screen) is drawn */
#define Y_BELOW_UNTIL 0x0140u           /* and one under this (the 64 below it) */


/* The byte with only bit `index` set; 0 for an index of 8 or more. */
static uint8_t bit_mask(uint8_t index)
{
    return index < 8 ? (uint8_t)(1u << index) : 0;
}

/* The tile script the piece draws now: its record's script plus the breaks it has had. */
static void draw_piece(const Object *o)
{
    draw_tile_script(o, (uint8_t)(tile_piece_record(PIECE_NUMBER(o)).script + BREAKS_TAKEN(o)), 0);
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
    TilePieceSpeed speed;

    sound_play(BREAK_SOUND);
    start_debris_burst(slot, 1);
    BREAKS_TAKEN(o)++;
    if (BREAKS_TAKEN(o) < tile_piece_record(PIECE_NUMBER(o)).breaks) {
        speed = tile_piece_speed(PIECE_NUMBER(o), (uint8_t)(BREAKS_TAKEN(o) - 1u));
        /* the reference writes the speeds' high bytes alone (vx_hi, vy_hi) */
        object_set_vx_whole(o, speed.vx);
        object_set_vy_whole(o, speed.vy);
        object_apply_velocity(slot);
        return;
    }
    g.pieces_broken |= bit_mask(o->start_arg);
    o->kind = tile_piece_record(PIECE_NUMBER(o)).kind;
    o->state = 0;
    object_set_vx_whole(o, 0);
    object_set_vy_whole(o, 0);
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
    draw_tile_script(o, (uint8_t)(tile_piece_record(PIECE_NUMBER(o)).script + BREAKS_TAKEN(o) + 1u), 0);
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
    row = tile_piece_record(PIECE_NUMBER(o)).row;
    if (tile_piece_entry(row, o->hit_taken) != 0)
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
    uint16_t y = object_px_y(o);

    if (object_px_x(o) < PAGE) {
        if (y < PAGE) {
            draw_and_check_hit(slot, false);
            return;
        }
        if (y < Y_ABOVE_FROM && y >= Y_BELOW_UNTIL)
            return;
    }
    draw_and_check_hit(slot, true);
}

/*
 * @routine 0A9A:01D TilePieceObject0A9A
 * @routine 0BFA:01D TilePieceObject0BFA
 * @routine 0D5A:01D TilePieceObject0D5A
 * WHAT IT DOES: In state 0 the object is cleared when the bit its start argument names is set in the stage's flags; otherwise it loads its
 * record, takes its record number as the start argument, copies two bytes of its record into its hit box and draws the tile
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
    PIECE_NUMBER(o) = o->start_arg;
    o->hitbox_half_w = tile_piece_record(PIECE_NUMBER(o)).half_w;
    o->hitbox_half_h = tile_piece_record(PIECE_NUMBER(o)).half_h;
    draw_piece(o);
}
