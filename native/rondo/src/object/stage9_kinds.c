/*
 * stage9_kinds.c: stage 9's smaller own kinds (the objects' overlay at sector 0EB9), written from the reference C (src/rondo:
 * calls_b30.c, calls_b43.c, calls_b19.c, leaf_b4.c).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage9_tables.h"
#include "math/math.h"
#include "object/item_views.h"
#include "object/stage2s.h"
#include "object/stage9.h"
#include "object/terrain_grid.h"
#include "player/player.h"
#include "player/player_terrain.h"
#include "system/channels.h"
#include "system/pad.h"
#include "system/progress.h"

/* A state or substate the routine has no case for stops the run with a message (it is not handled silently). */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u is past the last handled one (%u)\n", routine, what, value, limit);
    exit(1);
}

#define BELL_SOUND 0x3A
#define BELL_FALL_SOUND 0xCC
#define BELL_LOAD_KIND 0xA1
#define DAMAGING_HIT 5
#define SPAWN_LEFT 0x40                 /* kind $A3 starts 64 to its left */

static Stage9Count *count_of(unsigned slot)
{
    return OBJECT_OWN(Stage9Count, &g.objects[slot]);
}

/*
 * @routine 0EBB:014 BellStruck0EBB
 * WHAT IT DOES: Kind $21, a bell. Its record (Y speed's low byte $20); a damaging hit rings it (sound $3A, recorded) for $C0 frames,
 * and when the load its start argument names (kind $A1) is in its state 2 on, the stage's VRAM buffer byte 2 is $14 and sound $CC;
 * then it moves along Y those frames, and stops in state 3.
 * WAITS: no.
 */
void stage9_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *load;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->vy = 0x20;           /* only the level stream starts kind $21 (no object_start_at_place or kind change in stage 9 names it) and
                                   object/stream.c:81 empties the slot first: the Y speed was 0, so the reference's store to its low byte is $0020 */
        break;
    case 1:
        if (o->hit_taken < DAMAGING_HIT)
            break;
        sound_play(BELL_SOUND);
        (void)record_object_event(slot);
        count_of(slot)->count = 0xC0;
        load = &g.objects[o->start_arg];
        if (load->kind == BELL_LOAD_KIND && load->state >= 2) {
            g.screen_map[0][2] = 0x14;
            terrain_screen_set(0, 2, 0x14);
            sound_play(BELL_FALL_SOUND);
        }
        o->state++;
        break;
    case 2:
        if (--count_of(slot)->count == 0) {
            o->state++;
            break;
        }
        object_apply_velocity_y(slot);
        break;
    default:                            /* @routine 0EBB:014 (calls_b30.c): any state but 0, 1 and 2 returns at once (3 is the stopped bell) */
        break;
    }
}

/*
 * @routine 0EBC:024 SpawnByScreenSide0EBC
 * WHAT IT DOES: Kind $24. Its record; then the raster effect $17 while it is not left of the screen (@routine 0EBC:060
 * RasterByScreenSide0EBC, else 0), and every $80 frames kind $A3 in a free slot from $30, on the floor (Y $B8) 64 to its left.
 * WAITS: no.
 */
void stage9_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Count *c = count_of(slot);
    Object *n;
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    g.raster_effect = object_px_x_signed(o) < 0 ? 0 : 0x17;
    if (c->count != 0) {
        c->count--;
        return;
    }
    to = object_find_free(0x30, 0x40);
    if (to < 0)
        return;
    object_clear((unsigned)to);
    object_start_at_place(0xA3, slot, (unsigned)to);
    n = &g.objects[to];
    object_set_px_y_in_screen(n, 0xB8);     /* B: its Y screen and fraction were copied with the place from the bell */
    object_set_px_x(n, (uint16_t)(object_px_x(n) - SPAWN_LEFT));    /* the whole pixel, the copied fraction kept */
    c->count = 0x80;
}

/*
 * @routine 0EBC:2BE SprinkleKind9A0EBC
 * WHAT IT DOES: Kind $27. Sound $59 and its record; then every frame a thrown item (kind $9A, its row its count's low three bits,
 * attribute $10) in a free slot from $20, up to 15 to the right at random.
 * WAITS: no.
 */
void stage9_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Count *c = count_of(slot);
    Object *t;
    uint16_t x;
    int to;

    if (o->state == 0) {
        sound_play(0x59);
        (void)object_load_record(slot);
        return;
    }
    to = object_find_free(0x20, 0x40);
    if (to < 0)
        return;
    object_start_at_place(0x9A, slot, (unsigned)to);
    t = &g.objects[to];
    THROWN_ROW(t) = (uint8_t)(c->count & 0x07u);
    t->sprite_attr = 0x10;
    c->count++;
    x = (uint16_t)((object_px_x(t)) + (next_random(&g.random) & 0x0Fu));
    object_set_px_x(t, x);                  /* the whole pixel, the fraction copied with the place kept */
}

typedef OBJECT_OWN_VIEW {
    uint8_t thrown[2];                  /* the thrown item's own (ItemOwn) */
    uint8_t life;                       /* its frames left */
} Stage9Tumble;
OBJECT_OWN_FITS(Stage9Tumble);

/*
 * @routine 0EBB:74C TumbleThenGone0EBB
 * WHAT IT DOES: Kind $29. Started as a thrown item (@routine 051A:12E StartThrownItem, this copy's $A92E) but not hit-tested, 3
 * pixels a frame faster down and half as fast across; then a thrown item's flight for $18 frames, and it goes.
 * WAITS: no.
 */
void stage9_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Tumble *t = OBJECT_OWN(Stage9Tumble, o);

    if (o->state == 0) {
        item_start_thrown(slot);
        o->hitbox_on = 0;
        o->vy += 0x0300;
        o->vx >>= 1;
        t->life = 0x18;
        return;
    }
    if (--t->life == 0) {
        object_clear(slot);
        return;
    }
    item_start_thrown(slot);
}

/*
 * @routine 0EBD:0ED FollowHolder0EBD
 * WHAT IT DOES: Kind $36. With the slot before it empty it goes; its record; a damaging hit sounds $12; it sits at the slot
 * before's place moved 22 right and 4 down (at that object's frame $13: 36 right and 20 down).
 * WAITS: no.
 */
void stage9_kind_36(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *holder = &g.objects[slot - 1u];
    int dx = 0x16, dy = 0x04;
    uint16_t x, y;

    if (holder->kind == 0) {
        object_clear(slot);
        return;
    }
    if (o->state == 0)
        (void)object_load_record(slot);
    if (o->hit_taken >= DAMAGING_HIT)
        sound_play(0x12);
    if (holder->frame == 0x13) {
        dx = 0x24;
        dy = 0x14;
    }
    x = (uint16_t)(object_px_x(holder) + dx);
    y = (uint16_t)(object_px_y(holder) + dy);
    object_set_px_x(o, x);              /* the whole pixel of both, the fractions kept */
    object_set_px_y(o, y);
}

/*
 * @routine 0EBC:2F9 BobByScrollBit0EBC
 * WHAT IT DOES: Kind $28. As kind $20 (its record, its frame its start argument, sprite set 6); then a pixel up whenever the
 * scroll's Y and the first band's Y differ in bit 6.
 * WAITS: no.
 */
void stage9_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {                /* @routine 0EBB:22B LoadFrameByArgSet6_0EBB */
        (void)object_load_record(slot);
        o->frame = o->start_arg;
        o->sprite_set = 6;
    }
    if (((scroll_px_in_screen(g.scroll_y[0]) ^ scroll_px_in_screen(g.band_y[0])) & 0x40u) != 0)
        /* B: its Y screen and fraction are the stream's / the scroll's run-time state; it moves 1 within the screen. */
        object_add_px_y_in_screen(o, -1);
}

#define SUB_MODE_NO_NOTES 0x04
#define NOTE_FIRST_FROM 0x68u           /* the first bell is noted with its X low in [$68, $70) */
#define NOTE_FIRST_END 0x70u

/*
 * @routine 0EBC:5A9 NoteBellPositions0EBC
 * WHAT IT DOES: Kind $2E. As kind $20 (@routine 0EBB:22B); then, but in sub-mode 4 or while the player stands at Y 1 or below the
 * first screen: on the first screen, with its X low in [$68, $70), it makes the bell (slot $11) bounce; and within 8 either
 * side of the hanging bell at slot $13 (that one on the first screen across), it makes that one bounce.
 * WAITS: no.
 */
void stage9_kind_2e(unsigned slot)
{
    const Object *o = &g.objects[slot];
    const Object *player = &g.objects[PLAYER_SLOT];
    const Object *b = &g.objects[STAGE9_BARREL_SLOT];
    Stage9Bell *bell = stage9_bell();
    Stage9HangingBell *hanging = OBJECT_OWN(Stage9HangingBell, &g.objects[STAGE9_BARREL_SLOT]);
    bool on_first_screen;

    stage2s_kind_20(slot);
    if (g.game_sub_mode == SUB_MODE_NO_NOTES)
        return;
    if (object_px_y_in_screen(player) == 1)
        return;
    if (object_y_screen(player) != 0)
        return;
    on_first_screen = (object_x_screen(o) | object_y_screen(o)) == 0;
    if (bell->bounce == 0 && on_first_screen
        && object_px_x_in_screen(o) >= NOTE_FIRST_FROM && object_px_x_in_screen(o) < NOTE_FIRST_END)
        bell->bounce++;
    if (hanging->bounce != 0)
        return;
    if (!on_first_screen)
        return;
    if (object_x_screen(b) != 0)
        return;
    if ((uint8_t)(object_px_x_in_screen(o) - object_px_x_in_screen(b) + 0x08u) >= 0x10u)
        return;
    hanging->bounce++;
}

#define TOSS_BECOMES 0x9B               /* the debris kind */

/*
 * @routine 0EBE:611 TossThenBecome9B0EBE
 * WHAT IT DOES: Kind $3A. Its record, its X speed turned toward the player's side when it is left of him; then, for its frames, its
 * frame list, gravity without a limit and its speeds; then it becomes kind $9B from state 0.
 * WAITS: no.
 */
void stage9_kind_3a(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Toss *t = OBJECT_OWN(Stage9Toss, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        if (object_left_of_player(slot) != 0)
            object_negate_velocity_x(slot);
        return;
    }
    if (--t->frames == 0) {
        o->kind = TOSS_BECOMES;
        o->state = 0;
        return;
    }
    (void)object_play_list(slot, stage9_toss_list(t->list));
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 0EBD:268 CountThenRecordClear0EBD
 * WHAT IT DOES: Kind $45. As kind $20 (@routine 0EBB:22B); then, with its count set, it counts down and at 0 records its event and
 * clears.
 * WAITS: no.
 */
void stage9_kind_45(unsigned slot)
{
    Stage9Count *c = count_of(slot);

    stage2s_kind_20(slot);
    if (c->count == 0)
        return;
    if (--c->count != 0)
        return;
    (void)record_object_event(slot);
    object_clear(slot);
}

#define DOOR_FRAME 0x03
#define DOOR_NEAR 0x60u
#define DOOR_EVENTS_BYTE 0x1Cu          /* the save's event byte whose bits 0 and 1 it clears */
#define EVENT_STAGE_DONE 0x02           /* g.mode_events: the stage's mode is done */
#define DOOR_ENTRY_AFTER 0x09

/*
 * @routine 0EBA:7D5 ExitByDoor0EBA
 * WHAT IT DOES: Kind $4E. Its record (sprite set 6, frame 3); with the player within $60 across, the CD fades; then its count
 * goes down by 2 a frame and at 0 the save's event bits 0 and 1 of byte $1C are cleared and the mode is asked to end the stage,
 * the next screen at entry 9.
 * WAITS: no.
 */
void stage9_kind_4e(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Count *c = count_of(slot);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->sprite_set = 6;
        o->frame = DOOR_FRAME;
        break;
    case 1:
        if (object_distance_x(slot).distance >= DOOR_NEAR)
            break;
        music_fade(MUSIC_FADE_CD_SHORT);
        o->state++;
        break;
    default:
        c->count = (uint8_t)(c->count - 2u);
        if (c->count != 0)
            break;
        g.event_flags[DOOR_EVENTS_BYTE] &= 0xFCu;
        g.mode_events |= EVENT_STAGE_DONE;
        g.entry_after_screen = DOOR_ENTRY_AFTER;
        break;
    }
}

#define HANGER_BOX_DY 0x14
#define HANGER_FRAME_ARGUED 0x15        /* its frame when its start argument is set */
#define HANGER_BELOW 0x10u              /* it hangs 16 pixels under the slot before */
#define HANGER_SHED_BELOW 0x14          /* what it sheds starts 20 pixels lower (@routine 0EBD:714 LowerSlotInY20_0EBD: the Y low only) */
#define DEBRIS_KIND_9B 0x9B
#define HANGER_INVULN 0x10
#define HANGER_FOOT 0x1Cu               /* the point under it the floor is looked for at */
#define HANGER_REST_SLOT 0x48u
#define HANGER_REST_KIND 0xC7

/* @routine 0EBD:69F PlaceUnderPrevious0EBD: 16 pixels under the slot before, at its X (the fractions kept). */
static void hanger_place_under_previous(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *before = &g.objects[slot - 1u];

    object_set_px_x(o, object_px_x(before));
    object_set_px_y(o, (uint16_t)(object_px_y(before) + HANGER_BELOW));
}

/*
 * @routine 0EBD:71E HangerFalls0EBD
 * WHAT IT DOES: At Y screen 1 it is cleared. Else it falls (gravity with its limit) until the map 28 pixels under it is solid; there
 * it is lifted by the row into the tile, and, with slot $48 empty, a kind $C7 is put there at its place.
 */
static void hanger_falls(unsigned slot)
{
    Object *o = &g.objects[slot];
    TerrainPoint point;

    if (object_y_screen(o) == 0x01) {
        object_clear(slot);
        return;
    }
    point = stage_tile_read(object_px_x(o), (uint16_t)(object_px_y(o) + HANGER_FOOT));
    if ((point.answer & 0x01u) == 0) {
        object_apply_gravity(slot);
        object_apply_velocity_y(slot);
        return;
    }
    /* B: the hanger fell under gravity, so its Y fraction and screen are run-time state; it is lifted out of the ground within the screen. */
    object_add_px_y_in_screen(o, -point.down);
    if (g.objects[HANGER_REST_SLOT].kind != 0)
        return;
    object_clear(HANGER_REST_SLOT);
    object_start_at_place(HANGER_REST_KIND, slot, HANGER_REST_SLOT);
}

/*
 * @routine 0EBD:66D LoadHanger0EBD
 * @routine 0EBD:6C5 HangerLater0EBD
 * WHAT IT DOES: Kind $30. Its record (the box's centre 20 down, sprite set 6, staying put in the scroll), its frame list (frame $15
 * with a start argument) and its place under the slot before. In state 1 it is cleared with the slot before empty, else hangs under
 * it; without a start argument it plays its list and, at a damaging hit, is not hit-tested for 16 frames and sheds a kind of its
 * table by a random pick (in a free slot from $20) and debris (kind $9B, a free slot from $50), each 20 pixels lower. From state 2 it
 * falls.
 * WAITS: no.
 */
void stage9_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->hitbox_dy = HANGER_BOX_DY;
        o->sprite_set = 6;
        o->loop_flags |= 0x01u;
        (void)object_play_list(slot, stage9_hanger_list());
        if (o->start_arg != 0)
            o->frame = HANGER_FRAME_ARGUED;
        hanger_place_under_previous(slot);
        return;
    case 1:
        break;
    default:
        hanger_falls(slot);
        return;
    }
    if (g.objects[slot - 1u].kind == 0) {
        object_clear(slot);
        return;
    }
    hanger_place_under_previous(slot);
    if (o->start_arg != 0)
        return;
    (void)object_play_list(slot, stage9_hanger_list());
    if (o->hit_taken < DAMAGING_HIT)
        return;
    o->invuln_timer = HANGER_INVULN;
    to = object_find_free(0x20, 0x40);
    if (to < 0)
        return;
    object_start_at_place(stage9_hanger_shed_kind(next_random(&g.random) >> 4), slot, (unsigned)to);
    /* B: the shed piece's place was copied from the hanger, so its screens and fractions are the hanger's. */
    object_add_px_y_in_screen(&g.objects[to], HANGER_SHED_BELOW);
    to = object_find_free(0x50, 0x54);
    if (to < 0)
        return;
    object_start_at_place(DEBRIS_KIND_9B, slot, (unsigned)to);
    /* B: as above. */
    object_add_px_y_in_screen(&g.objects[to], HANGER_SHED_BELOW);
}

#define WALKER_SOUND 0x25
#define WALKER_HOP_VY (-0x0B00)         /* its Y speed as it appears: one step of it */

/*
 * @routine 0EC0:226 LoadHopThenWalk0EC0
 * WHAT IT DOES: Kind $41. Sound $25 and its record; it appears hopping (its Y speed -11, one step of it) with its
 * facing's X speed; then it walks along X playing its list.
 * WAITS: no.
 */
void stage9_kind_41(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        sound_play(WALKER_SOUND);
        (void)object_load_record(slot);
        o->vy = WALKER_HOP_VY;      /* state 0: the slot was emptied when started, Y speed 0 */
        object_apply_velocity_y(slot);
        o->vx = stage9_walker_vx(o->facing_left);
        return;
    }
    (void)object_play_list(slot, stage9_walker_list());
    object_apply_velocity_x(slot);
}

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames before the next piece */
    uint8_t count;                      /* the pieces started, which pick the next kind */
} Stage9Pieces;
OBJECT_OWN_FITS(Stage9Pieces);
#define PIECES_FIRST 4u
#define PIECE_WAIT 0x80
#define PIECE_FIRST_SLOT 0x20u          /* a piece goes in the first empty slot from $20 to $27 */
#define PIECE_END_SLOT 0x28u
#define LEVEL_END_KIND 0x38
#define LEVEL_END_FIRST_SLOT 0x10u      /* or, with a start argument, a kind $38 in the first empty slot from $10 to $12 */
#define LEVEL_END_END_SLOT 0x13u
#define LEVEL_END_WAIT 0xF8
#define LEVEL_END_NEAR_LOW 0xC0         /* a screen short of the scroll's end, from this X low on, is the end */

/* The first empty slot of [first, end), cleared; -1 with none (@routine 0EBF:57F ClearOneEmptyOf20to27_0EBF, and the search of
   @routine 0EBF:54A PieceAtLevelEnd0EBF). */
static int clear_first_empty_of(unsigned first, unsigned end)
{
    for (unsigned at = first; at < end; at++) {
        if (g.objects[at].kind == 0) {
            object_clear(at);
            return (int)at;
        }
    }
    return -1;
}

/*
 * @routine 0EBF:54A PieceAtLevelEnd0EBF
 * WHAT IT DOES: Short of the scroll's end (not on its last screen, nor from X low $C0 on the screen before it): a kind $38 in the
 * first empty slot from $10 to $12, and its wait $F8.
 */
static void piece_at_level_end(unsigned slot)
{
    uint8_t screen = scroll_level_x(0) >> 8, last = scroll_limit_screen(g.scroll_x_max);
    int to;

    if (screen == last)
        return;
    if ((uint8_t)(last - screen) == 0x01 && scroll_px_in_screen(g.scroll_x[0]) >= LEVEL_END_NEAR_LOW)
        return;
    to = clear_first_empty_of(LEVEL_END_FIRST_SLOT, LEVEL_END_END_SLOT);
    if (to < 0)
        return;
    object_start_at_place(LEVEL_END_KIND, slot, (unsigned)to);
    OBJECT_OWN(Stage9Pieces, &g.objects[slot])->wait = LEVEL_END_WAIT;
}

/*
 * @routine 0EBF:521 PieceWhenDue0EBF
 * WHAT IT DOES: With a start argument, @routine 0EBF:54A. Else its count goes up and the kind its count picks starts in the first
 * empty slot from $20 to $27, and its wait is $80.
 */
static void piece_when_due(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Pieces *p = OBJECT_OWN(Stage9Pieces, o);
    int to;

    if (o->start_arg != 0) {
        piece_at_level_end(slot);
        return;
    }
    p->count++;
    to = clear_first_empty_of(PIECE_FIRST_SLOT, PIECE_END_SLOT);
    if (to < 0)
        return;
    object_start_at_place(stage9_piece_kind(p->count), slot, (unsigned)to);
    p->wait = PIECE_WAIT;
}

/*
 * @routine 0EBF:504 FourPiecesThenCount0EBF
 * WHAT IT DOES: Kind $42. Its record and four pieces at once; then a piece each time its wait is 0, else its wait counts down.
 * WAITS: no.
 */
void stage9_kind_42(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Pieces *p = OBJECT_OWN(Stage9Pieces, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        for (unsigned i = 0; i < PIECES_FIRST; i++)
            piece_when_due(slot);
        return;
    }
    if (p->wait == 0) {
        piece_when_due(slot);
        return;
    }
    p->wait--;
}

#define DOOR_HIT_LEAST 1u               /* a weak hit: 1 or 2 */
#define DOOR_HIT_END 3u
#define DOOR_SECTION 0x02
#define DOOR_SUB_STEP 0x03

/*
 * @routine 0EBD:27C DoorRouteByHit0EBD
 * WHAT IT DOES: Kind $46. Its record; then, while the stage does not hold its doors and the player may take a flagged door, a weak
 * hit (1 or 2) takes the route its start argument names: exit_route bit 7 with it, section 2, the sub-mode's step 3.
 * WAITS: no.
 */
void stage9_kind_46(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (((g.stage_door_held ^ 0x01u) & g.door_ready) == 0)
        return;
    if (o->hit_taken < DOOR_HIT_LEAST || o->hit_taken >= DOOR_HIT_END)
        return;
    g.exit_route = exit_route_arrived_with(o->start_arg);       /* the arrived flag with the start argument */
    g.section_index = DOOR_SECTION;
    g.sub_step = DOOR_SUB_STEP;
}

#define SIDE_FIRST_SCREEN 0x02          /* it comes only from scroll screen 2 on, short of the scroll's last */
#define SIDE_LEFT_X (-0x40)             /* 64 left of the screen, moving right */
#define SIDE_RIGHT_X 0x0140u            /* 64 right of it, moving left */
#define SIDE_VX_RIGHT 0x0140
#define SIDE_VX_LEFT (-0x0140)
#define SIDE_BOB 0x0100u                /* its Y speed: one pixel a frame times the cosine of its phase */
#define SIDE_PHASE_STEP 2u

static bool side_scroll_out(void)
{
    unsigned screen = scroll_level_x(0) >> 8;

    return screen == scroll_limit_screen(g.scroll_x_max) || screen < SIDE_FIRST_SCREEN;
}

/*
 * @routine 0EBD:351 LoadFromSide0EBD
 * @routine 0EBD:3C9 LoadFromSide0EBDLater
 * WHAT IT DOES: Kind $49. Its record; on the scroll's last screen or before screen 2 it goes. It comes in from behind the player (64
 * pixels off the screen on the side he faces away from, moving across), at his height, with its wait and its first Y speed's high
 * byte from its tables, one step of that. While it waits it goes as the scroll reaches its last screen or comes back before screen
 * 2; then it plays its list and bobs (its Y speed a pixel times the cosine of its phase), moving, its phase 2 more a frame.
 * WAITS: no.
 */
void stage9_kind_49(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[PLAYER_SLOT];
    Stage9Side *s = OBJECT_OWN(Stage9Side, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        if (side_scroll_out()) {
            object_clear(slot);
            return;
        }
        if (player->facing_left != 0) {
            o->facing_left = 1;
            object_set_px_x(o, SIDE_LEFT_X);
            o->vx = SIDE_VX_RIGHT;
        } else {
            object_set_px_x(o, SIDE_RIGHT_X);
            o->vx = SIDE_VX_LEFT;
        }
        s->wait = stage9_side_wait(s->wait_pick);
        s->comings++;
        object_set_px_y(o, object_px_y(player));
        o->vy = stage9_side_rise_speed(s->rise_pick);     /* state 0: the slot was emptied, Y speed 0 */
        object_apply_velocity_y(slot);
        return;
    }
    if (s->wait != 0) {
        s->wait--;
        if (side_scroll_out())
            object_clear(slot);
        return;
    }
    (void)object_play_list(slot, stage9_side_list());
    o->vy = scale_by_cosine(s->phase, SIDE_BOB);
    object_apply_velocity(slot);
    s->phase = (uint8_t)(s->phase + SIDE_PHASE_STEP);
}

#define RING_SOUND 0x3B
#define RING_REACH 0x0Cu                /* the player within 12 either side of it, across */
#define RING_ABOVE 0x28                 /* it is put 40 above him (within the screen) */
#define RING_HOLD_FRAMES 0xC0
#define RING_HOLD_PAD PAD_UP            /* his pad held at up */

/*
 * @routine 0EBD:78F PlayerRidesBell0EBD
 * WHAT IT DOES: Kind $47. Its record (sprite set 6). With the player standing (state 0) within 12 across of it and up newly
 * pressed (pad bit $10), it is put at his X low, 40 above his Y low; then he is held at up while its ringing list plays (sound $3B on each new
 * frame), and at the list's end it is let go, its frame 0, his hold ended.
 * WAITS: no.
 */
void stage9_kind_47(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[PLAYER_SLOT];
    FrameStep step;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = 6;
        return;
    }
    if (o->substate == 0) {
        if (player->state != 0)
            return;
        if ((uint8_t)(object_px_x_in_screen(player) - object_px_x_in_screen(o) + RING_REACH) >= 2u * RING_REACH)
            return;
        if ((pad_pressed(0) & PAD_UP) == 0)
            return;
        o->substate++;
        /* B: the ring's screens and fractions are the stream's; it takes the player's place within the screen (his screen is the same: the reach test above). */
        object_set_px_x_in_screen(o, object_px_x_in_screen(player));
        object_set_px_y_in_screen(o, object_px_y_in_screen(player));
        object_add_px_y_in_screen(o, -RING_ABOVE);
        return;
    }
    player_force_pad(RING_HOLD_FRAMES, RING_HOLD_PAD);
    step = object_play_list(slot, stage9_ring_list());
    if (step == FRAME_LIST_ENDED) {
        o->substate = 0;
        o->frame = 0;
        player_own()->pad_force_frames = 0;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    sound_play(RING_SOUND);
}

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its frames before it sets off */
    uint8_t frames;                     /* counted on each frame */
    uint16_t arc;                       /* its flight's angle, 8.8 */
} Stage9Flyer;
OBJECT_OWN_FITS(Stage9Flyer);
#define FLYER_START_X 0x0118u           /* above and right of the screen */
#define FLYER_START_Y (-0x18)
#define FLYER_START_ARC 0x5000u         /* its angle $50 */
#define FLYER_PARTNER 0xB0              /* the hanger under it (kind $30's handler) */
#define FLYER_NEAR 0x30u
#define FLYER_ARGUED_STOP_X 0xC8u       /* with a start argument it stops inside the right edge */
#define FLYER_WAIT 0xE0
#define FLYER_WAIT_ARGUED 0x80
#define FLYER_SPEED 0x0180
#define FLYER_TURN 0x60u                /* its angle turns $60/256 a frame */
#define FLYER_GONE_ARC 0xF000u          /* at angle $F0 it goes */
#define FLYER_HIT_FRAME 0x05
#define FLYER_EMBER 0x9D
#define HIT_DEAD 0x80u

enum FlyerState { FLYER_LOAD, FLYER_FLY, FLYER_WAIT_STATE, FLYER_SPIN, FLYER_FALL };

/*
 * @routine 0EBD:577 FallAndDropEmbers0EBD
 * WHAT IT DOES: It falls (gravity with its limit), gone at Y screen 1; on every fourth of its frames an ember (kind $9D) in a free
 * slot from $30.
 */
void stage9_fall_and_drop_embers(unsigned slot, uint8_t frames)
{
    Object *o = &g.objects[slot];
    int to;

    object_apply_gravity(slot);
    object_apply_velocity_y(slot);
    if (object_y_screen(o) == 0x01) {
        object_clear(slot);
        return;
    }
    if ((frames & 0x03u) != 0)
        return;
    to = object_find_free(0x30, 0x40);
    if (to >= 0)
        object_start_at_place(FLYER_EMBER, slot, (unsigned)to);
}

/*
 * @routine 0EBD:635 ArcAndSpin0EBD
 * WHAT IT DOES: Its spinning list; it moves at 1.5 along its angle, which turns $60/256 a frame; at angle $F0 it goes.
 */
static void flyer_arc(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Flyer *f = OBJECT_OWN(Stage9Flyer, o);

    (void)object_play_list(slot, stage9_flyer_spin_list());
    object_set_velocity_from_angle(o, f->arc >> 8, FLYER_SPEED);
    f->arc = (uint16_t)(f->arc + FLYER_TURN);
    if (f->arc >= FLYER_GONE_ARC) {
        object_clear(slot);
        return;
    }
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
}

/*
 * @routine 0EBD:599 CheckedJump0EBD599 (the table at $C5B1: states 0 to 4)
 * @routine 0EBD:45F HitToState4Frame0EBD
 * @routine 0EBD:5BB LoadAboveRightWithPartner0EBD
 * @routine 0EBD:5E9 FlyThenDive0EBD
 * @routine 0EBD:619 ListCountThenNext0EBD
 * @routine 0EBD:577 FallAndDropEmbers0EBD
 * WHAT IT DOES: Kind $2F. It counts its frames; hit before state 4 it falls (frame 5, no Y speed, not hit-tested). State 0: its
 * record above and right of the screen, its angle $50, and the hanger (kind $B0, its start argument) in the slot after it. 1: it
 * arcs in until within $30 of the player across (with a start argument, until inside X low $C8 on the first screen); its wait $E0
 * ($80 with one). 2: its waiting list until its wait is out, then on (and the hanger with a start argument). 3: it arcs out. 4: it
 * falls, gone a screen down, dropping an ember (kind $9D, a free slot from $30) every fourth frame.
 * WAITS: no.
 */
void stage9_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Flyer *f = OBJECT_OWN(Stage9Flyer, o);

    f->frames++;
    if (o->state < FLYER_FALL && (o->hit_status & HIT_DEAD) != 0) {
        o->frame = FLYER_HIT_FRAME;
        o->vy = 0;
        o->state = FLYER_FALL;
        o->substate = 0;
        o->hitbox_on = 0;
    }
    switch (o->state) {
    case FLYER_LOAD:
        (void)object_load_record(slot);
        object_set_px_x(o, FLYER_START_X);
        object_set_px_y(o, FLYER_START_Y);
        f->arc = FLYER_START_ARC;       /* started on an emptied slot (the stream, object/stream.c:81; the bell, stage9_bell.c:125): the angle's fraction is 0 */
        object_clear(slot + 1u);
        g.objects[slot + 1u].kind = FLYER_PARTNER;
        g.objects[slot + 1u].start_arg = o->start_arg;
        break;
    case FLYER_FLY:
        flyer_arc(slot);
        if (o->start_arg != 0) {
            if (object_x_screen(o) != 0)
                break;
            if (object_px_x_in_screen(o) >= FLYER_ARGUED_STOP_X)
                break;
        } else if (object_distance_x(slot).distance >= FLYER_NEAR) {
            break;
        }
        o->state++;
        f->wait = o->start_arg != 0 ? FLYER_WAIT_ARGUED : FLYER_WAIT;
        break;
    case FLYER_WAIT_STATE:
        (void)object_play_list(slot, stage9_flyer_wait_list());
        if (--f->wait != 0)
            break;
        o->state++;
        if (o->start_arg != 0)
            g.objects[slot + 1u].state++;
        break;
    case FLYER_SPIN:
        flyer_arc(slot);
        break;
    case FLYER_FALL:
        stage9_fall_and_drop_embers(slot, f->frames);
        break;
    default:                            /* the table at $C5B1 (checked_jump_b.c:143) has entries for states 0 to 4 only */
        stop_unhandled("stage9_kind_2f", "state", o->state, FLYER_FALL);
        break;
    }
}

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* its drift's frames */
    uint8_t caught;                     /* in section 3, set once it has caught the player's kind 7 */
} Stage9RouteDoor;
OBJECT_OWN_FITS(Stage9RouteDoor);
#define ROUTE_DOOR_CATCH_SECTION 0x03   /* in this section it first waits for the player's kind 7 in slot 5 */
#define ROUTE_DOOR_CATCH_SLOT 0x05u
#define ROUTE_DOOR_CATCH_KIND 0x07
#define ROUTE_DOOR_WAIT 0x40
#define ROUTE_DOOR_LIST_CHANNEL 0x06
#define ROUTE_DOOR_STEP 0x02            /* the stage's way out at step 2 moves it */
#define ROUTE_SOUND 0xC8

enum RouteDoorState { RDOOR_LOAD, RDOOR_WAIT_HIT, RDOOR_WAIT_STEP, RDOOR_DRIFT, RDOOR_WAIT_ROUTE, RDOOR_ON, RDOOR_DONE };

/*
 * @routine 0EBB:063 JumpByStateTable0EBB063 (the table at $B075: states 0 to 6)
 * @routine 0EBB:083 LoadFrameByStep0EBB
 * @routine 0EBB:098 DoorWithSecret0EBB
 * @routine 0EBB:103 SoundWhenRouteTwo0EBB
 * @routine 0EBB:117 CountedDrift0EBB
 * @routine 0EBB:12F StartByRoute0EBB
 * WHAT IT DOES: Kind $32, a route door. 0: its record, its frame by the stage's section, sprite set 6. 1: in section 3 it first waits
 * to catch the player's kind 7 in slot 5 (kind7_caught 1). Then, while the stage does not hold its doors and the player may take a
 * flagged door, a weak hit (1 or 2): the route its start argument's low digit names (plus 1), the sub-mode's step 3, its drift's wait
 * $40; its argument's high digit (but $F) starts list $80 plus it on channel 6, else arguments 2 to 5 fade the CD. 2: at the way
 * out's step 2, sound $C8. 3: a pixel down (up in section 3) for its wait, then exit_route bit 7. 4: once exit_route bit 7 is clear,
 * its wait $40, and on (past state 5 for routes 2 to 5). 5: on. 6: nothing.
 * WAITS: no.
 */
void stage9_kind_32(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9RouteDoor *d = OBJECT_OWN(Stage9RouteDoor, o);
    uint8_t arg, route;

    switch (o->state) {
    case RDOOR_LOAD:
        (void)object_load_record(slot);
        o->frame = stage9_door_frame(g.section_index);
        o->sprite_set = 6;
        break;
    case RDOOR_WAIT_HIT:
        if (g.section_index == ROUTE_DOOR_CATCH_SECTION && d->caught == 0) {
            if (g.objects[ROUTE_DOOR_CATCH_SLOT].kind != ROUTE_DOOR_CATCH_KIND)
                break;
            g.kind7_caught = 0x01;
            d->caught++;
            break;
        }
        if (((g.stage_door_held ^ 0x01u) & g.door_ready) == 0)
            break;
        if (o->hit_taken == 0 || o->hit_taken >= DOOR_HIT_END)
            break;
        g.exit_route = exit_route_door(o->start_arg);
        g.sub_step = DOOR_SUB_STEP;
        o->state++;
        d->wait = ROUTE_DOOR_WAIT;
        arg = (uint8_t)(o->start_arg & 0xF0u);
        if (arg != 0) {
            if (arg == 0xF0)
                break;
            list_channel_start(ROUTE_DOOR_LIST_CHANNEL, LIST_KIND_ONCE, (uint8_t)((arg >> 4) | 0x80u));
            break;
        }
        if (o->start_arg < 0x02 || o->start_arg >= 0x06)
            break;
        music_fade(MUSIC_FADE_CD_SHORT);
        break;
    case RDOOR_WAIT_STEP:
        if (g.exit_step != ROUTE_DOOR_STEP)
            break;
        sound_play(ROUTE_SOUND);
        o->state++;
        break;
    case RDOOR_DRIFT:                   /* @routine 0EBB:112 DriftUpThenCount0EBB in section 3 */
        /* B: the door's screens and fraction are the stream's (it only drifts by whole pixels); it moves within the screen. */
        object_add_px_y_in_screen(o, g.section_index == ROUTE_DOOR_CATCH_SECTION ? -1 : 1);
        if (--d->wait != 0)
            break;
        o->state++;
        exit_route_arrive(&g.exit_route);
        break;
    case RDOOR_WAIT_ROUTE:
        if (exit_route_arrived_test(g.exit_route))
            break;
        o->state++;
        d->wait = ROUTE_DOOR_WAIT;
        route = (uint8_t)(o->start_arg & 0x0Fu);
        if (route >= 0x02 && route < 0x06)
            o->state++;
        break;
    case RDOOR_ON:
        o->state++;
        break;
    case RDOOR_DONE:                    /* the table at $B075 (jump_tables_b.c:324) has an entry for state 6, which does nothing */
        break;
    default:                            /* the table has entries for states 0 to 6 only */
        stop_unhandled("stage9_kind_32", "state", o->state, RDOOR_DONE);
        break;
    }
}

typedef OBJECT_OWN_VIEW {
    uint8_t stood_on;                   /* 1 while the player stands on it */
    uint8_t rest_y;                     /* its Y low as it loaded */
} Stage9Weight;
OBJECT_OWN_FITS(Stage9Weight);
#define WEIGHT_FRAME 0x06
#define WEIGHT_EASE 0x0040              /* its Y speed eases by $40 a frame past its line */
#define WEIGHT_DIP 0x01C0               /* stepped on at its line it dips at 1.75 */
#define WEIGHT_WIDTH 0x18u
#define WEIGHT_HEIGHT 0x1Du

/*
 * @routine 0EBA:75C WeightPlatform0EBA
 * @routine 0EBA:7A9 FallToLineInA0EBA
 * WHAT IT DOES: Kind $34. Its record (sprite set 6, frame 6), its rest Y noted. Then it moves along Y: below the line its start
 * argument names its Y speed eases by $40, at or above it, it stops on the line. Stood on (its block $18 by $1D) at the line, the
 * first frame, it dips at 1.75.
 * WAITS: no.
 */
void stage9_kind_34(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Weight *w = OBJECT_OWN(Stage9Weight, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = 6;
        o->frame = WEIGHT_FRAME;
        w->rest_y = object_px_y_in_screen(o);
        return;
    }
    object_apply_velocity_y(slot);
    if (object_px_y_in_screen(o) > o->start_arg) {
        o->vy = (int16_t)(o->vy - WEIGHT_EASE);
    } else {
        /* B: the weight's Y screen is the stream's and its Y fraction comes from its eased speed; it is put on its line within the screen. */
        object_set_px_y_in_screen(o, o->start_arg);
        o->vy = 0;
    }
    if (!object_contact_with_player(slot, WEIGHT_WIDTH, WEIGHT_HEIGHT)) {
        w->stood_on = 0;
        return;
    }
    if (w->stood_on == 0 && object_px_y_in_screen(o) == o->start_arg)
        o->vy = WEIGHT_DIP;
    w->stood_on = 0x01;
}

#define LEAP_STEP_UP (-0x1000)          /* one step of -16 on its Y speed: 16 up */
#define LEAP_VY (-0x0380)
#define LEAP_FALL 0x24

/*
 * @routine 0EBE:5A4 LoadLeapByDistance0EBE
 * @routine 0EBE:5EF ListFall24_0EBE
 * WHAT IT DOES: Kind $39. Its record; 16 up; it leaps (Y speed -3.5) with an X speed by its distance from the player in 32s, toward
 * him. Then its list, $24 a frame on its Y speed, and its speeds.
 * WAITS: no.
 */
void stage9_kind_39(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        (void)object_play_list(slot, stage9_leap_list());
        o->vy = (int16_t)(o->vy + LEAP_FALL);
        object_apply_velocity(slot);
        return;
    }
    (void)object_load_record(slot);
    o->vy = LEAP_STEP_UP;      /* state 0: the leaper was started at a place in an emptied slot, Y speed 0 */
    object_apply_velocity_y(slot);
    o->vx = stage9_leap_vx(object_distance_x(slot).distance >> 5);
    o->vy = LEAP_VY;
    if (object_left_of_player(slot) != 0)
        object_negate_velocity_x(slot);
}

typedef OBJECT_OWN_VIEW {
    uint8_t picks;                      /* counted on at each pick; its low four bits pick the next phase */
    uint8_t wait;                       /* its rest after landing */
    uint8_t hop;                        /* its hop, 0 far, 1 near */
} Stage9Hopper;
OBJECT_OWN_FITS(Stage9Hopper);
#define HOPPER_FIRST_FRAME 0x45
#define HOPPER_NEAR 0x60u
#define HOPPER_HOP_NEAR_FROM 0x40u      /* within $40 it hops high and near */
#define HOPPER_FAR_VX (-0x01C0)
#define HOPPER_FAR_VY (-0x00C0)
#define HOPPER_NEAR_VX (-0x00E0)
#define HOPPER_NEAR_VY (-0x0400)
#define HOPPER_NEAR_SOUND 0xC6
#define HOPPER_HEIGHT 0x08
#define HOPPER_AIR_EASE 0x0014
#define HOPPER_REST 0x08

enum HopperPhase { HOP_PICK, HOP_LEAP, HOP_AIR, HOP_REST, HOP_LIST_A, HOP_LIST_B };

/* @routine 0EBE:66D HitBoxByFrameTableCE8F: its hitbox from the row its frame names. (In state 0 the record, which sets all four, follows,
   so state 0 does not take it.) */
static void hopper_set_box(Object *o)
{
    Stage9Box box = stage9_hopper_box(o->frame - HOPPER_FIRST_FRAME);

    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 0EBE:652 CheckThenJump0EBE652 (the table at $CE67: states 0 to 2)
 * @routine 0EBE:66D HitBoxByFrameTableCE8F
 * @routine 0EBE:6AB StepListFacePlayerUntilNear
 * @routine 0EBE:6D8 JumpByPhaseTable0EBE6D8 (the table at $CEEA: substates 0 to 5)
 * @routine 0EBE:6F6 FacePlayerThenPickPhase
 * @routine 0EBE:71E LeapByPlayerDistance
 * @routine 0EBE:768 StepListByPhaseThenLand
 * @routine 0EBE:7B9 CountDownThenClearPhase
 * @routine 0EBE:7C2 ListThenStep0EBE_7C2
 * @routine 0EBE:7DC ListThenStep0EBE_7DC
 * WHAT IT DOES: Kind $3B. Its hitbox by its frame. State 0: its record. 1: its list facing the player; within $60 its animation
 * restarted, on. 2, by its phase: 0 faces him and picks the next phase by its picks; 1 hops (from $40 away low and far, else with
 * sound $C6 high and near; turned by its facing); 2 its airborne list as it falls (height 8), its Y speed easing $14 a frame, landed
 * frame $45 and a rest of 8; 3 rests, then picks again; 4 and 5 play a list, then pick again.
 * WAITS: no.
 */
void stage9_kind_3b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Hopper *h = OBJECT_OWN(Stage9Hopper, o);

    if (o->state != 0)
        hopper_set_box(o);
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        return;
    case 1:
        (void)object_play_list(slot, stage9_hopper_watch_list());
        o->facing_left = object_left_of_player(slot);
        if (object_distance_x(slot).distance >= HOPPER_NEAR)
            return;
        o->anim_step = 0;
        o->anim_timer = 0;
        o->state++;
        return;
    case 2:
        break;
    default:                            /* the table at $CE67 (check_jump_b.c:339) has entries for states 0 to 2 only */
        stop_unhandled("stage9_kind_3b", "state", o->state, 2);
        break;
    }
    switch (o->substate) {
    case HOP_PICK:
        o->facing_left = object_left_of_player(slot);
        o->substate = stage9_hopper_phase(h->picks);
        h->picks++;
        break;
    case HOP_LEAP:
        if (object_distance_x(slot).distance >= HOPPER_HOP_NEAR_FROM) {
            h->hop = 0;
            o->vx = HOPPER_FAR_VX;
            o->vy = HOPPER_FAR_VY;
        } else {
            sound_play(HOPPER_NEAR_SOUND);
            h->hop = 1;
            o->vx = HOPPER_NEAR_VX;
            o->vy = HOPPER_NEAR_VY;
        }
        o->substate++;
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        break;
    case HOP_AIR:
        (void)object_play_list(slot, stage9_hopper_air_list(h->hop));
        if ((object_stop_on_landing(slot, HOPPER_HEIGHT, true, false) & 0x01u) == 0) {
            o->vy = (int16_t)(o->vy - HOPPER_AIR_EASE);
            break;
        }
        o->anim_step = 0;
        o->anim_timer = 0;
        o->frame = HOPPER_FIRST_FRAME;
        h->wait = HOPPER_REST;
        o->substate++;
        break;
    case HOP_REST:
        if (--h->wait == 0)
            o->substate = 0;
        break;
    case HOP_LIST_A:
    case HOP_LIST_B:
        if (object_play_list(slot, stage9_hopper_rest_list(o->substate == HOP_LIST_B)) == FRAME_LIST_ENDED)
            o->substate = 0;
        break;
    default:                            /* the table at $CEEA (jump_tables_b.c:456) has entries for substates 0 to 5 only */
        stop_unhandled("stage9_kind_3b", "substate", o->substate, HOP_LIST_B);
        break;
    }
}

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames of a step */
    uint8_t steps;                      /* its steps after it is struck */
} Stage9StruckDoor;
OBJECT_OWN_FITS(Stage9StruckDoor);
#define STRUCK_STEP 0x04
#define STRUCK_STEPS 0x04u
#define OTHER_ROUTE_FLAG 0x04u          /* progress_character bit 2: the character takes the other route */
#define OTHER_ROUTE 0xA0u

/*
 * @routine 0EBB:154 JumpByStateTable0EBB154 (the table at $B166: states 0 to 5)
 * @routine 0EBB:172 StruckDoor0EBB
 * @routine 0EBB:1C6 RouteAfterDoor0EBB
 * and the overlay's states at $B19D, $B1A7 and $B1EA
 * WHAT IT DOES: Kind $50, a struck door. 0: its record. 1: while the stage does not hold its doors and the player may take a flagged
 * door, a weak hit (1 or 2) takes the route its start argument's low digit names (plus 1), the sub-mode's step 3. 2 ($B19D): at the
 * way out's step 2, on. 3 ($B1A7): four steps of 4 frames, then exit_route bit 7. 4: once exit_route bit 7 is clear, its route again
 * (for a character with progress bit 2, the other route: its low digit with $A0). 5 ($B1EA): nothing.
 * WAITS: no.
 */
void stage9_kind_50(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9StruckDoor *d = OBJECT_OWN(Stage9StruckDoor, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        if (((g.stage_door_held ^ 0x01u) & g.door_ready) == 0)
            break;
        if (o->hit_taken == 0 || o->hit_taken >= DOOR_HIT_END)
            break;
        g.exit_route = exit_route_door(o->start_arg);
        g.sub_step = DOOR_SUB_STEP;
        o->state++;
        d->steps = 0;
        d->wait = STRUCK_STEP;
        break;
    case 2:
        if (g.exit_step == ROUTE_DOOR_STEP)
            o->state++;
        break;
    case 3:
        if (--d->wait != 0)
            break;
        if (++d->steps == STRUCK_STEPS) {
            o->state++;
            exit_route_arrive(&g.exit_route);
            break;
        }
        d->wait = STRUCK_STEP;
        break;
    case 4:
        if (exit_route_arrived_test(g.exit_route))
            break;
        o->state++;
        d->wait = STRUCK_STEP;
        if ((g.progress_character & OTHER_ROUTE_FLAG) != 0)
            o->start_arg = (uint8_t)((o->start_arg & 0x0Fu) | OTHER_ROUTE);
        g.exit_route = exit_route_section_door(o->start_arg);
        break;
    case 5:                             /* the table at $B166 (jump_tables_b.c:346) has an entry for state 5, which does nothing */
        break;
    default:                            /* the table has entries for states 0 to 5 only */
        stop_unhandled("stage9_kind_50", "state", o->state, 5);
        break;
    }
}

#define SIDE_HOP_VX ((int16_t)0xFE90)
#define SIDE_HOP_VY ((int16_t)0xFFE0)
#define SIDE_HOP_SINK 0x00C0
#define SIDE_HOP_WAIT 0x10
#define SIDE_HOP_Y_BASE 0xDCu

/* The side-hopper's launch: up a little and across at 1.4375, turned by its facing. */
static void side_hop_launch(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->vx = SIDE_HOP_VX;
    o->vy = SIDE_HOP_VY;
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 0EBF:006 HopBetweenSidesWithBox
 * WHAT IT DOES: Kind $4B. Its hitbox by its frame (@routine 0EBE:66D HitBoxByFrameTableCE8F). State 0: its record; a random side, its
 * facing that side, its X from it, its Y low $DC give or take 16 at random; it launches. 1: its list, its speeds; its X speed eases
 * by its facing until it turns sign, then it stops, sinking at 0.75 for 16 frames (state 2). 2: it sinks; then launches again from
 * state 1.
 * WAITS: no.
 */
void stage9_kind_4b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Count *c = count_of(slot);
    unsigned side;
    int16_t before;

    if (o->state != 0)
        hopper_set_box(o);
    if (o->state == 0) {
        (void)object_load_record(slot);
        side = next_random(&g.random) & 0x01u;
        o->facing_left = (uint8_t)side;
        object_set_px_x(o, stage9_side_hopper_x(side));
        /* B: the stream gave its Y screen (kept); only the place within it is set. */
        object_set_px_y_in_screen(o, SIDE_HOP_Y_BASE);
        object_add_px_y_in_screen(o, (next_random(&g.random) & 0x1F) - 0x10);
        side_hop_launch(slot);
        return;
    }
    if (o->state == 1) {
        (void)object_play_list(slot, stage9_side_hopper_list());
        object_apply_velocity_y(slot);
        object_apply_velocity_x(slot);
        before = o->vx;
        o->vx = (int16_t)(o->vx + stage9_side_hopper_drag(o->facing_left));
        if ((o->vx < 0) == (before < 0))
            return;
        o->vx = 0;
        o->vy = SIDE_HOP_SINK;
        c->count = SIDE_HOP_WAIT;
        o->state++;
        return;
    }
    if (--c->count != 0) {
        object_apply_velocity_y(slot);
        return;
    }
    o->state = 1;
    o->anim_timer = 0;
    o->anim_step = 0;
    side_hop_launch(slot);
}

#define LIFT_SOUND 0xC8
#define LIFT_FRAMES 0x20
#define LIFT_FRAME 0x05
#define LIFT_ATTR 0x88

/*
 * @routine 0EBB:1EB LiftWhenRoute0EBB
 * WHAT IT DOES: Kind $4F. Its record (the stage's VRAM buffer byte 2 $14, sprite set 6, frame 5, attribute $88); once a way out is
 * asked for, sound $C8; then 2 pixels down a frame, $21 frames, and it goes.
 * WAITS: no.
 */
typedef OBJECT_OWN_VIEW {
    int8_t count;                       /* its frames left, counted down to below 0 */
} Stage9Lift;
OBJECT_OWN_FITS(Stage9Lift);

void stage9_kind_4f(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Lift *c = OBJECT_OWN(Stage9Lift, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        g.screen_map[0][2] = 0x14;
        terrain_screen_set(0, 2, 0x14);
        c->count = LIFT_FRAMES;
        o->sprite_set = 6;
        o->frame = LIFT_FRAME;
        o->sprite_attr = LIFT_ATTR;
        break;
    case 1:
        if (!exit_route_asked(g.exit_route))
            break;
        sound_play(LIFT_SOUND);
        o->state++;
        break;
    default:
        /* B: the lift's screens and fraction are the stream's (it moves by whole pixels); it sinks 2 within the screen. */
        object_add_px_y_in_screen(o, 2);
        if (--c->count >= 0)
            break;
        object_clear(slot);
        break;
    }
}
