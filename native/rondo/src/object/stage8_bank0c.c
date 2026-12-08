/*
 * stage8_bank0c.c: stage 8's objects whose code lies in the stage's bank $0C (the record's sector 0D6C; the objects' overlay's stub
 * at $AC4D maps it at $C000 and calls ActByKind59To5C0D6C for kinds $59 to $5C). A wall that breaks open: kind $5B, struck five
 * times, drops a piece (kind $9B) and then eats away the wall's tiles a row at a time, throwing pieces (kind $5C) and at last debris
 * (kind $9E); kind $59 then shakes the scene, redraws the wall's blocks a list at a time and throws more debris, holding the player
 * and the scroll meanwhile. Kind $5A does nothing.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage8_tables.h"
#include "math/math.h"
#include "object/stage8.h"
#include "object/terrain_grid.h"
#include "player/player.h"
#include "system/progress.h"
#include "video/video.h"

#define KIND_DEBRIS 0x9E
#define KIND_PIECE 0x5C
#define KIND_FALLEN 0x9B
#define SCENE_SLOT 0x19u                /* where kind $59 lies: kind $5B starts it through its place 4 */
#define FALLEN_SLOT 0x1Eu               /* where kind $5B puts its fallen piece */
#define FREE_FIRST_SLOT 0x20u           /* FindFreeSlotFrom20: slots $20 to $3F */
#define FREE_END_SLOT 0x40u
#define DEBRIS_ATTR 0x10
#define DEBRIS_Y 0x00B0
#define LEVEL_STEP_SOUND 0x4E
#define SCENE_MAP_ROW 1u                /* the stage's screen map entry the scene sets (the original's buffer byte $13) */
#define SCENE_MAP_COLUMN 3u

/* ---- kind $59, the scene ---- */

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* the block list it draws next */
    uint8_t frames;                     /* frames to the next list */
    uint8_t count;                      /* the scene's count */
    uint8_t debris;                     /* the start argument its next debris takes */
    uint8_t started;                    /* set by kind $5B: the scene begins */
} Stage8Scene;
OBJECT_OWN_FITS(Stage8Scene);

static Stage8Scene *scene(Object *o) { return OBJECT_OWN(Stage8Scene, o); }

#define SCENE_FIRST_LIST 6
#define SCENE_Y 0xC0
#define SCENE_HOLD_X_MAX 0x0280         /* the scroll's limit along X while the scene plays */
#define SCENE_FREE_X_MAX 0x0700         /* and after */
#define SCENE_VRAM_FIRST 0x31
#define SCENE_VRAM_PLAYING 0x23
#define SCENE_START_COUNT 0xFF
#define SCENE_LIST_FRAMES 0x0C
#define SCENE_DEBRIS_FROM 0xA0          /* below this count it throws debris every frame */
#define SCENE_DRAW_FROM 0x60            /* and below this it draws its lists */
#define SCENE_LISTS 6
#define SCENE_SECOND_COUNT 0x80
#define PLAYER_HELD_FRAMES 0x80
#define PLAYER_HELD_PAD 0x10

/* @routine 0D6C:3C6 DrawBlockListToVram0D6C
   @routine 0D6C:401 CopyBlockToVram0D6C: the block list's map entries written. */
static void draw_block_list(unsigned list)
{
    static Stage8MapCell cells[STAGE8_BLOCK_LIST_CELLS_MAX];
    unsigned n = stage8_block_list_cells(list, cells, STAGE8_BLOCK_LIST_CELLS_MAX);

    for (unsigned i = 0; i < n; i++)
    {
        terrain_anchor_screen_of(SCENE_MAP_ROW, SCENE_MAP_COLUMN);          /* the scene's screen: the one it sets its map byte of */
        map_put(cells[i].place.column, cells[i].place.row, cells[i].entry);
        terrain_cell(cells[i].place, cells[i].kind);
    }
    terrain_anchor_clear();
}

/* @routine 0D6C:2E9 LevelWordByStep0D6C: the level word (the water line wanted) by the count's low three bits; on step 0 a sound. */
static void level_word_by_step(Object *o)
{
    uint8_t step = (uint8_t)(scene(o)->count & 7u);

    g.level_y_word = stage8_scene_level_word(step);
    if (step == 0 && stage8_scene_step_sounds())
        sound_play(LEVEL_STEP_SOUND);
}

/*
 * @routine 0D6C:377 SpawnKind9EScattered0D6C
 * WHAT IT DOES: Debris (kind $9E) at its place in a free slot from $20, with the scene's debris number as its start argument,
 * attribute $10, at Y $B0, moved by a random Y step of -$10 to $0F, an X step by its number's low four bits and a random X step of
 * -3 to 4; the number steps on.
 */
static void throw_debris(unsigned slot, Object *o)
{
    int to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
    Object *d;

    if (to < 0)
        return;
    object_start_at_place(KIND_DEBRIS, slot, (unsigned)to);
    d = &g.objects[to];
    d->start_arg = scene(o)->debris;
    d->sprite_attr = DEBRIS_ATTR;
    object_set_px_y(d, DEBRIS_Y);
    /* object_find_free emptied the slot and object_start_at_place copied only the place; the original writes the whole pixels of the
       speeds (vy_hi, vx_hi) alone. */
    object_set_vy_whole(d, (int8_t)((next_random(&g.random) & 0x1Fu) - 0x10u));
    object_apply_velocity_y((unsigned)to);
    d->vx = stage8_scene_debris_step(d->start_arg);
    object_apply_velocity_x((unsigned)to);
    object_set_vx_whole(d, (int8_t)((next_random(&g.random) & 0x07u) - 0x03u));
    object_apply_velocity_x((unsigned)to);
    scene(o)->debris++;
}

/*
 * @routine 0D6C:200 ActByKind59To5C0D6C (kind $59)
 * @routine 0D6C:237 DrawList6AndSetScroll0D6C
 * @routine 0D6C:256 StartWhenWorkH0D6C
 * @routine 0D6C:269 CountDownAndDrawLists0D6C
 * @routine 0D6C:2BD CountUpThenRestoreScroll0D6C
 * @routine 0D6C:372 SpawnKind9EEvery8_0D6C
 * WHAT IT DOES: Kind $59. 0: draws block list 6, Y $C0, the VRAM buffer byte $31, the scroll held below X $280. 1: waits for kind
 * $5B to start it (count $FF, $0C frames). 2: holds the player (pad $10 forced, his hit box off), sets the level word by its count;
 * counting down, below $A0 throws debris each frame, below $60 draws a block list every $0C frames, and after the sixth list goes on
 * with count $80. 3: throws debris every eighth frame and sets the level word; when its count comes round to 0 the level word is
 * cleared, its event recorded, the scroll freed to X $700, the player's hit box on again, and it goes.
 */
static void kind_59(unsigned slot, Object *o)
{
    Stage8Scene *s = scene(o);

    switch (o->state) {
    case 0:
        draw_block_list(SCENE_FIRST_LIST);
        object_set_px_y_in_screen(o, SCENE_Y);
        g.screen_map[SCENE_MAP_ROW][SCENE_MAP_COLUMN] = SCENE_VRAM_FIRST;
        terrain_screen_set(SCENE_MAP_ROW, SCENE_MAP_COLUMN, SCENE_VRAM_FIRST);
        g.scroll_x_max = SCENE_HOLD_X_MAX;
        o->state++;
        break;
    case 1:
        if (s->started == 0)
            break;
        s->count = SCENE_START_COUNT;
        s->frames = SCENE_LIST_FRAMES;
        o->state++;
        break;
    case 2:
        g.screen_map[SCENE_MAP_ROW][SCENE_MAP_COLUMN] = SCENE_VRAM_PLAYING;
        terrain_screen_set(SCENE_MAP_ROW, SCENE_MAP_COLUMN, SCENE_VRAM_PLAYING);
        player_force_pad(PLAYER_HELD_FRAMES, PLAYER_HELD_PAD);
        g.objects[0].hitbox_on = 0;
        level_word_by_step(o);
        if (s->count >= SCENE_DEBRIS_FROM) {
            s->count--;
            break;
        }
        throw_debris(slot, o);
        if (s->count >= SCENE_DRAW_FROM) {
            s->count--;
            break;
        }
        s->count--;
        if (--s->frames != 0)
            break;
        draw_block_list(s->list);
        if (++s->list == SCENE_LISTS) {
            s->count = SCENE_SECOND_COUNT;
            o->state++;
            break;
        }
        s->frames = SCENE_LIST_FRAMES;
        break;
    case 3:
        if ((g.wave_counter & 0x07u) == 0)
            throw_debris(slot, o);
        level_word_by_step(o);
        if (++s->count != 0)
            break;
        g.level_y_word = 0;
        (void)record_object_event(slot);
        g.screen_map[SCENE_MAP_ROW][SCENE_MAP_COLUMN] = SCENE_VRAM_PLAYING;
        terrain_screen_set(SCENE_MAP_ROW, SCENE_MAP_COLUMN, SCENE_VRAM_PLAYING);
        g.scroll_x_max = SCENE_FREE_X_MAX;
        g.objects[0].hitbox_on = 1;
        object_clear(slot);
        break;
    default:
        stage8_stop("kind $59 (ActByKind59To5C0D6C)", "state", o->state, 4);
    }
}

/* ---- kind $5B, the wall's weak point ---- */

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t row;                        /* the row of the wall it eats away next */
    uint8_t count;                      /* frames to the next row; then frames it throws debris */
} Stage8WeakPoint;
OBJECT_OWN_FITS(Stage8WeakPoint);

#define WEAK_SPRITE_SET 6
#define WEAK_FRAME 0x62
#define WEAK_HALF 4
#define WEAK_DX (-0x0C)
#define WEAK_DY 0x08
#define WEAK_FLOOR 0xB0
#define WEAK_BREAKING_HIT 5
#define FALLEN_STEP_X ((int16_t)0xF400)
#define FALLEN_STEP_Y 0x0800
#define ROW_FRAMES 4
#define ROWS 0x12
#define DEBRIS_COUNT 0x81
#define DEBRIS_SOUND 0xC1
#define PIECES_A_ROW 3
#define MASKS_A_ROW 3

/* @routine 0D6C:62A StartKind5CByWorkL0D6C: a piece (kind $5C) at its place from a free slot from $20, moved once by the row's step. */
static bool throw_piece(unsigned slot, uint8_t row)
{
    int to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
    Stage8Step step = stage8_scene_piece_step(row);
    Object *p;

    if (to < 0)
        return false;
    object_start_at_place(KIND_PIECE, slot, (unsigned)to);
    p = &g.objects[to];
    p->vx = step.x;                     /* the slot was emptied by object_find_free: both speeds were 0 */
    object_apply_velocity_x((unsigned)to);
    p->vy = step.y;
    object_apply_velocity_y((unsigned)to);
    return true;
}

/* @routine 0D6C:6E6 MaskTilesByRecord0D6C
   @routine 0D6C:718 MaskVramWords0D6C: the row's tile words ANDed with its masks. */
static void mask_row(uint8_t row)
{
    for (unsigned which = 0; which < MASKS_A_ROW; which++) {
        Stage8TileMask m = stage8_tile_mask(row, which);

        if (!m.used)
            continue;
        for (unsigned i = 0; i < 4; i++) {
            uint16_t word = (uint16_t)(tile_word(m.words[i].tile, m.words[i].word) & m.mask);

            tile_words_put(m.words[i].tile, m.words[i].word, &word, 1);
        }
    }
}

/*
 * @routine 0D6C:52A ActByStateKind5B0D6C
 * @routine 0D6C:546 SetUpSmallPiece0D6C
 * @routine 0D6C:568 FallToB0ThenArm0D6C
 * @routine 0D6C:583 Kind9BAtFifthHit0D6C
 * @routine 0D6C:5B2 StartKind5CRowsThenMask0D6C
 * @routine 0D6C:5EE SpawnKind9EEvery8Counts0D6C
 * @routine 0D6C:60F StartKind9EInY0D6C
 * WHAT IT DOES: Kind $5B. 0: sprite set 6, frame $62, a 4 by 4 hit box $0C left and 8 down. 1: falls to Y $B0 (its low byte) and
 * can be hit. 2: at a hit of exactly 5 its fallen piece (kind $9B) goes into slot $1E at its place, $0C left and 8 down. 3: once that
 * piece has gone, every fourth frame throws three pieces (kind $5C) and eats away a row of the wall's tiles, $12 rows. 4: for $80
 * frames, every eighth throws debris (kind $9E, at its place from a free slot from $20, moved by its own speeds, two random numbers
 * drawn) with sound $C1 and starts the scene (kind $59); then it goes.
 */
static void kind_5b(unsigned slot, Object *o)
{
    Stage8WeakPoint *w = OBJECT_OWN(Stage8WeakPoint, o);
    Object *fallen = &g.objects[FALLEN_SLOT];
    int to;

    switch (o->state) {
    case 0:
        o->sprite_set = WEAK_SPRITE_SET;
        o->frame = WEAK_FRAME;
        o->hitbox_half_w = WEAK_HALF;
        o->hitbox_half_h = WEAK_HALF;
        o->hitbox_dx = WEAK_DX;
        o->hitbox_dy = WEAK_DY;
        o->state++;
        break;
    case 1:
        object_apply_gravity(slot);
        object_apply_velocity_y(slot);
        if (object_px_y_in_screen(o) < WEAK_FLOOR)
            break;
        object_set_px_y_in_screen(o, WEAK_FLOOR);
        o->hitbox_on = 1;
        o->state++;
        break;
    case 2:
        if (o->hit_taken != WEAK_BREAKING_HIT)
            break;
        object_clear(FALLEN_SLOT);
        object_start_at_place(KIND_FALLEN, slot, FALLEN_SLOT);
        fallen->vx = FALLEN_STEP_X;     /* the slot was emptied by object_clear: both speeds were 0 */
        object_apply_velocity_x(FALLEN_SLOT);
        fallen->vy = FALLEN_STEP_Y;
        object_apply_velocity_y(FALLEN_SLOT);
        w->count = ROW_FRAMES;
        w->row = 0;
        o->state++;
        break;
    case 3:
        if (fallen->kind == KIND_FALLEN)
            break;
        if (w->count != 0) {
            w->count--;
            break;
        }
        for (unsigned n = 0; n < PIECES_A_ROW; n++)
            if (!throw_piece(slot, w->row))
                return;
        mask_row(w->row);
        w->count = ROW_FRAMES;
        if (++w->row < ROWS)
            break;
        w->count = DEBRIS_COUNT;
        o->state++;
        break;
    case 4:
        if (--w->count == 0) {
            object_clear(slot);
            break;
        }
        if (w->count & 0x07u)
            break;
        to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
        if (to < 0)
            break;
        object_start_at_place(KIND_DEBRIS, slot, (unsigned)to);
        (void)next_random(&g.random);
        object_apply_velocity_x((unsigned)to);
        (void)next_random(&g.random);
        object_apply_velocity_y((unsigned)to);
        sound_play(DEBRIS_SOUND);
        scene(&g.objects[SCENE_SLOT])->started = 1;
        break;
    default:
        stage8_stop("kind $5B (ActByStateKind5B0D6C)", "state", o->state, 5);
    }
}

/* ---- kind $5C, a piece of the wall ---- */

/* Its own state: frames it has left. */
typedef OBJECT_OWN_VIEW { uint8_t frames; } Stage8WallPiece;
OBJECT_OWN_FITS(Stage8WallPiece);

#define PIECE_SPRITE_SET 3
#define PIECE_FRAME 0x6A
#define PIECE_ATTR 0x10
#define PIECE_FRAMES 6
#define PIECE_FALL 0x10

/*
 * @routine 0D6C:67D FlyAndFallKind5C0D6C
 * WHAT IT DOES: Kind $5C. 0: sprite set 3, frame $6A, attribute $10, the speeds its slot's low two bits give, six frames. Then it
 * flies and falls ($10 more Y speed a frame) and goes when its frames run out.
 */
static void kind_5c(unsigned slot, Object *o)
{
    Stage8WallPiece *p = OBJECT_OWN(Stage8WallPiece, o);
    Stage8Speed speed;

    if (o->state == 0) {
        o->sprite_set = PIECE_SPRITE_SET;
        o->frame = PIECE_FRAME;
        speed = stage8_scene_piece_speed(slot);
        o->vx = speed.vx;
        o->vy = speed.vy;
        o->sprite_attr = PIECE_ATTR;
        p->frames = PIECE_FRAMES;
        o->state++;
        return;
    }
    if (--p->frames == 0) {
        object_clear(slot);
        return;
    }
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
    o->vy = (int16_t)(o->vy + PIECE_FALL);
}

/*
 * @routine 0D6C:200 ActByKind59To5C0D6C
 * @routine 0D6C:519 ReturnForKind5A0D6C
 * WHAT IT DOES: Kinds $59 to $5C by kind; $5A does nothing.
 */
void stage8_kind_59_to_5c(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->kind) {
    case 0x59: kind_59(slot, o); break;
    case 0x5B: kind_5b(slot, o); break;
    case 0x5A: break;
    case 0x5C: kind_5c(slot, o); break;
    default: break;                     /* other kinds nothing: ActByKind59To5C0D6C stage08_more_c.c:2833-2834 */
    }
}
