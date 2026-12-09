/*
 * stage7_walls.c: zStage 7's walls, doors, gates and tiles (the record's stage07_calls_c.c, stage07_more_c.c, leaf_c.c,
 * stage0607_ram_c.c and enemies_stage07_temp.c, sector 0BFF): a still picture by its start argument (kind $20), tiles that turn
 * with the scroll (kind $23), the secret wall (kind $2F), the gate (kind $30), the door that drops when its partner is ready
 * (kind $31), the block that sinks when stood on (kind $32), plain pictures (kinds $43, $49, $4F), the grabber that sinks the player
 * into a pit (kind $44), the wall that waits for a hit (kind $45), the record kept on its event (kind $48), the player's turn by the
 * scroll (kind $4C), the tiles swapped when hit (kind $4E), the fade that ends the stage (kind $50), the partner flagged by the
 * character's progress (kind $51) and the breakable wall (kind $52).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage7_tables.h"
#include "object/contact.h"
#include "object/stage2.h"
#include "object/stage7.h"
#include "object/terrain_grid.h"
#include "player/player.h"
#include "system/channels.h"
#include "system/fault.h"
#include "system/progress.h"
#include "system/save.h"
#include "system/tile_script.h"
#include "video/video.h"

#define PICTURE_SPRITES 6               /* the sprite set the stage's pictures use */
#define PARTNER(o) ((o)->start_arg)     /* the slot of the object it waits on */

/* ---- kind $20: a still picture ---- */

/*
 * @routine 0BFF:084 LoadRecordFrameByArg0BFF
 * WHAT IT DOES: Kind $20. In state 0 loads the record and shows the frame its start argument names, in sprite set 6.
 */
void stage7_kind_20(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->frame = o->start_arg;
    o->sprite_set = PICTURE_SPRITES;
}

/* ---- kind $23: tiles that turn with the scroll ---- */

#define TILE_ANIM_ROWS 8
#define TILE_ANIM_WORDS 8
#define TILE_ANIM_PHASE_OFFSET 8
#define TILE_ANIM_PHASES 0x1F
#define TILE_ANIM_HALF_PIXEL 0x80u      /* half a pixel of the 8.8 place: adding it rounds the pixel */

/*
 * @routine 0BFF:4F8 CopyEightVramRows0BFF
 * WHAT IT DOES: Copies eight runs of 8 tile words: the sources from the run the phase's low three bits pick, the destinations from
 * a table turned within each group of four by the phase's upper bits.
 */
static void copy_eight_rows(uint8_t phase)
{
    unsigned run = phase & 7u, turn = phase >> 3;

    for (unsigned row = 0; row < TILE_ANIM_ROWS; row++) {
        unsigned destination = ((row + turn) & 3u) | (row & ~3u);

        tile_words_copy(stage7_tile_anim_source(run, row), stage7_tile_anim_destination(destination), TILE_ANIM_WORDS);
    }
}

/*
 * @routine 0BFF:4D3 AnimateTilesByScroll0BFF
 * WHAT IT DOES: Kind $23. In state 0 loads its record; each frame takes scroll layer 1's X less this frame's step, and copies the
 * tile rows that place picks (its pixel, rounded by the fraction's top bit, plus 8, held to 0 to $1F), so the tiles turn with the
 * scroll.
 */
void stage7_kind_23(unsigned slot)
{
    unsigned place, rounded_pixel;

    if (g.objects[slot].state == 0)
        (void)object_load_record(slot);
    place = (uint16_t)(g.scroll_x[1] - g.step_x[1]);
    rounded_pixel = (place + TILE_ANIM_HALF_PIXEL) >> 8;
    copy_eight_rows((uint8_t)((rounded_pixel + TILE_ANIM_PHASE_OFFSET) & TILE_ANIM_PHASES));
}

/* ---- kind $2F: the secret wall ---- */

#define SECRET_WALL_PIECE_BIT 0x02u    /* g.pieces_broken: the stage's tile piece 1 (the wall column in front of the secret) has broken */
#define SECRET_SUB_STEP 3
#define SECRET_LIST_CHANNEL 6
#define SECRET_LIST 0x85
#define SECRET_EXIT_STEP 2

/*
 * @routine 0BFF:451 SecretWallByState0BFF
 * @routine 0BFF:471 LoadRecordScreenY0BFF
 * @routine 0BFF:482 SecretWallOnHit0BFF
 * @routine 0BFF:4B7 StateOnWhenField85Is2_0BFF
 * @routine 0BFF:4C1 StateOnAndMarkField8C0BFF
 * @routine 0BFF:4CA ReturnFromStep0BFF
 * @routine 0BFF:4CB StateOnUnlessField8CSet0BFF
 * WHAT IT DOES: Kind $2F. State 0 loads the record and places it by the screen's Y; 1, when the player may take a door and hits it
 * lightly once the tile piece 1 in front of it has broken (the tile $17 its last script draws there; the picture has $17 there before it as well), counts the route on, opens the secret with list $85 on channel 6 (sub-step 3); 2 waits for
 * the exit's second step; 3 marks the secret route; 4 goes on unless that route is marked; 5 goes on; 6 nothing.
 */
void stage7_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        object_set_px_y_in_screen(o, (uint8_t)(object_px_y_in_screen(o) - scroll_px_in_screen(g.scroll_y[0])));
        break;
    case 1:
        if (g.door_ready == 0 || o->hit_taken == 0 || o->hit_taken >= 3)
            break;
        if ((g.pieces_broken & SECRET_WALL_PIECE_BIT) == 0)
            break;
        exit_route_number_up(&g.exit_route);
        g.sub_step = SECRET_SUB_STEP;
        list_channel_start(SECRET_LIST_CHANNEL, LIST_KIND_ONCE, SECRET_LIST);
        o->state++;
        break;
    case 2:
        if (g.exit_step == SECRET_EXIT_STEP)
            o->state++;
        break;
    case 3:
        o->state++;
        exit_route_arrive(&g.exit_route);            /* the secret route taken: the arrived flag */
        break;
    case 4:
        if (!exit_route_arrived_test(g.exit_route))
            o->state++;
        break;
    case 5:
        o->state++;
        break;
    case 6:                             /* the table names a bare return for state 6 (the entry at $D481 is an RTS) */
        break;
    default:
        fault("stage7_kind_2f", "state", o->state, 7);   /* the table at $D463 has 7 entries (states 0 to 6) */
        break;
    }
}

/* ---- kind $30: the gate ---- */

#define GATE_WALL_COLUMN 24             /* the ring place of the first cell of the wall's tile script (item 9, the whole wall kind $52 draws) */
#define GATE_WALL_ROW 16
#define GATE_WALL_KIND 3                /* the terrain kind that script gives the cell (tile $19); the broken wall's script (item $0A) gives it kind 0 */
#define GATE_OPEN 3
#define GATE_TILE_ITEM 0x0C

/*
 * @routine 0BFF:42A CheckTileAndPartner0BFF
 * WHAT IT DOES: Whether the gate may open: its wall's tile is gone and its partner's slot is empty.
 */
static bool gate_may_open(const Object *o)
{
    MapPlace wall = { GATE_WALL_COLUMN, GATE_WALL_ROW };
    uint8_t kind;

    terrain_anchor_world(terrain_world_x(object_px_x_signed(o)), terrain_world_y(object_px_y_signed(o)));
    kind = terrain_kind_near(wall);
    terrain_anchor_clear();
    if (kind == GATE_WALL_KIND)
        return false;
    if (PARTNER(o) >= OBJECT_SLOTS) {
        fault("gate_may_open", "slot", PARTNER(o), OBJECT_SLOTS);
        return false;                   /* no partner: the gate stays shut */
    }
    return g.objects[PARTNER(o)].kind == 0;
}

/* The gate opened: the terrain attribute it rewrites cleared and its tiles drawn. */
static void open_gate(const Object *o)
{
    {
        static const uint8_t cleared[1] = { 0 };

        terrain_rewrite_at(TERRAIN_REWRITE_STAGE7, 0, cleared, sizeof cleared);     /* the attribute buffer's byte $4C (reference stage0607_ram_c.c:95) */
    }
    draw_tile_script(o, GATE_TILE_ITEM, 0);
}

/*
 * @routine 0BFF:3DA TileGateBySaveByte0BFF
 * WHAT IT DOES: Kind $30. State 0 loads the record (sprite set 6, frame 1) and, when it may already open, shows frame 3 open; 1
 * waits until it may open, then opens; 2 plays its opening list; from 3 on, opens again whenever it may.
 */
void stage7_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->sprite_set = PICTURE_SPRITES;
        o->frame = 1;
        if (gate_may_open(o)) {
            o->frame = GATE_OPEN;
            o->state = GATE_OPEN;
            open_gate(o);
        }
        break;
    case 1:
        if (gate_may_open(o)) {
            o->state++;
            open_gate(o);
        }
        break;
    case 2:
        if (object_play_list(slot, stage7_wall_list(STAGE7_WALL_GATE)) == FRAME_LIST_ENDED)
            o->state++;
        break;
    default:                            /* the reference's last branch, for every state from 3 on (stage0607_ram_c.c:141) */
        if (gate_may_open(o))
            open_gate(o);
        break;
    }
}

/* ---- kind $31: the door that drops when its partner is ready ---- */

#define DOOR_OPEN_FRAME 0x1E
#define DOOR_READY_FLAG 0x80            /* g.pieces_broken: the door's partner was ready */
#define DOOR_REST_Y 0x7E
#define DOOR_FALL 0x28
#define DOOR_TILE_ITEM 0x0D
#define PARTNER_READY_STATE 2
#define DOOR_SCROLL_BEYOND_X 0x0100u    /* the door redraws its tiles only while the scroll is on screen 0 (below this X): the reference redraws when the picture's tile at its place is not the door's (RedrawIfTileChanged0BFF), a camera restore, which redraws the same cells with the same kinds; native keeps the cells, so the redraw is unconditional here and idempotent */

/*
 * @routine 0BFF:369 SetRow7EAndDraw0BFF
 * @routine 0BFF:371 DrawTiles0D0BFF
 * WHAT IT DOES: At rest at Y low $7E, on a state, its tiles drawn.
 */
static void door_rest(Object *o)
{
    object_set_px_y_in_screen(o, DOOR_REST_Y);
    o->state++;
    draw_tile_script(o, DOOR_TILE_ITEM, 0);
}

/*
 * @routine 0BFF:31B OpenWhenPartnerReady0BFF
 * @routine 0BFF:342 JustReturn0BFF_342
 * @routine 0BFF:343 DropToRow7E0BFF
 * @routine 0BFF:377 RedrawIfTileChanged0BFF
 * WHAT IT DOES: Kind $31. State 0 loads the record and, when the door was already readied, rests open; 1 waits for its partner to
 * reach state 2, then marks the door readied; 2 drops, playing its list and falling faster, to rest at Y low $7E; from 3, with the
 * scroll on screen 0, redraws its tiles whenever they are gone.
 */
void stage7_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        if ((g.pieces_broken & DOOR_READY_FLAG) == 0)
            break;
        o->frame = DOOR_OPEN_FRAME;
        o->state++;
        door_rest(o);
        break;
    case 1:
        if (PARTNER(o) >= OBJECT_SLOTS) {
            fault("stage7_kind_31", "slot", PARTNER(o), OBJECT_SLOTS);
            break;
        }
        if (g.objects[PARTNER(o)].state != PARTNER_READY_STATE)
            break;
        g.pieces_broken |= DOOR_READY_FLAG;
        o->state++;
        break;
    case 2:
        (void)object_play_list(slot, stage7_wall_list(STAGE7_WALL_DOOR_DROP));
        o->vy = (int16_t)(o->vy + DOOR_FALL);
        object_apply_velocity(slot);
        if (object_px_y_in_screen(o) >= DOOR_REST_Y)
            door_rest(o);
        break;
    default:                            /* the reference's last branch, for every state from 3 on (OpenWhenPartnerReady0BFF, stage07_calls_c.c:3846-3849) */
        if (scroll_level_x(0) < DOOR_SCROLL_BEYOND_X)
            draw_tile_script(o, DOOR_TILE_ITEM, 0);
        break;
    }
}

/* ---- kind $32: the block that sinks when stood on ---- */

#define SINK_FRAME 0x11
#include "object/stage7_walls_own.h"   /* its own state's views: SinkingBlock, SwappedTiles, StageFade */

#define SINK_DELAY 0x20
#define SINK_FALL 0x14
#define SINK_SLOW_FROM 0xBA
#define SINK_SLOW_SPEED 0x0040
#define SINK_LOW 0xC2
#define STAND_WIDTH 0x11
#define STAND_HEIGHT 0x1E

/*
 * @routine 0BFF:309 StandOnUnlessSide2_0BFF
 * @routine 0BFF:307 ClearCarry0BFF
 * WHAT IT DOES: Whether the player stands on it: the contact test, unless he is below it.
 */
static bool stood_on(unsigned slot)
{
    if (object_above_player(slot))
        return false;
    return object_contact_with_player(slot, STAND_WIDTH, STAND_HEIGHT);
}

/*
 * @routine 0BFF:28A StoodOnThenSink0BFF
 * WHAT IT DOES: Kind $32. State 0 loads the record (sprite set 6, frame $11); 1, once stood on, waits $20 frames and records its
 * event; 2 waits; 3 sinks faster each frame until its Y low reaches $BA, then slowly; 4 sinks on and from Y low $C2 goes when off its
 * first screen down, else blinks. From state 1 on it carries the player.
 */
void stage7_kind_32(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->sprite_set = PICTURE_SPRITES;
        o->frame = SINK_FRAME;
        break;
    case 1:
        if (stood_on(slot)) {
            OBJECT_OWN(SinkingBlock, o)->wait = SINK_DELAY;
            (void)record_object_event(slot);
            o->state++;
        }
        break;
    case 2:
        (void)stood_on(slot);
        if (--OBJECT_OWN(SinkingBlock, o)->wait == 0)
            o->state++;
        break;
    case 3:
        (void)stood_on(slot);
        o->vy = (int16_t)(o->vy + SINK_FALL);
        object_apply_velocity(slot);
        if (object_px_y_in_screen(o) >= SINK_SLOW_FROM) {
            o->state++;
            o->vy = SINK_SLOW_SPEED;
        }
        break;
    default:                            /* the reference's last branch, for every state from 4 on (StoodOnThenSink0BFF, stage07_more_c.c:1694) */
        (void)stood_on(slot);
        object_apply_velocity(slot);
        if (object_px_y_in_screen(o) < SINK_LOW)
            break;
        if (object_y_screen(o) != 0) {
            object_clear(slot);
            break;
        }
        o->frame ^= SINK_FRAME;
        break;
    }
}

/* ---- kinds $43, $49 and $4F: plain pictures ---- */

/*
 * @routine 0BFF:266 LoadOrPlayList0BFF
 * WHAT IT DOES: Kind $43. In state 0 loads the record; later plays its list.
 */
void stage7_kind_43(unsigned slot)
{
    if (g.objects[slot].state == 0)
        (void)object_load_record(slot);
    else
        (void)object_play_list(slot, stage7_wall_list(STAGE7_WALL_PLAIN));
}

/*
 * @routine 0BFF:1A3 StartThenAnimate
 * WHAT IT DOES: Kind $49. In state 0 loads the record in sprite set 6; every frame plays its list.
 */
void stage7_kind_49(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = PICTURE_SPRITES;
    }
    (void)object_play_list(slot, stage7_wall_list(STAGE7_WALL_ANIMATED));
}

/*
 * @routine 0BFF:10C LoadRecordInState0_0BFF
 * WHAT IT DOES: Kind $4F. In state 0 loads the record.
 */
void stage7_kind_4f(unsigned slot)
{
    if (g.objects[slot].state == 0)
        (void)object_load_record(slot);
}

/* ---- kind $44: the grabber that sinks the player into a pit ---- */

#define PIT(o) ((o)->start_arg)         /* the slot of the pit it sinks him into */
#define SOUND_GRAB 0xAE
#define GRAB_SINK_SPEED 0x0180          /* its sink's Y speed, 8.8 */
#define KIND_PIT 0xA0
#define HELD_PAD_FRAMES 0x10

/*
 * @routine 0BFF:22F SinkWithPlayer0BFF
 * WHAT IT DOES: Sinks with the pit, the player held still; the pit wears his sprite and facing, his own frame cleared, and he is
 * kept at its place.
 */
static void sink_with_player(unsigned slot, Object *o)
{
    unsigned pit = PIT(o);
    Object *player = &g.objects[PLAYER_SLOT];

    if (pit >= OBJECT_SLOTS) {
        fault("sink_with_player", "slot", pit, OBJECT_SLOTS);
        return;
    }
    object_apply_velocity_y(slot);
    object_apply_velocity_y(pit);
    player_force_pad(HELD_PAD_FRAMES, 0);
    if (player->frame != 0) {
        g.objects[pit].frame = player->frame;
        g.objects[pit].sprite_set = player->sprite_set;
    }
    g.objects[pit].facing_left = player->facing_left;
    player->frame = 0;
    object_copy_place(slot, PLAYER_SLOT);
}

/*
 * @routine 0BFF:1D4 GrabAndSinkPlayer0BFF
 * @routine 0BFF:220 StartKindA0AtPlayer0BFF
 * @routine 0BFF:22E JustReturn0BFF_22E
 * WHAT IT DOES: Kind $44. In state 0 loads the record and faces by its start argument's bit 0; then plays its list: in state 1 a
 * light hit grabs (a sound); in state 2 the pit's slot is emptied, the player cannot be hit, both sink at 1.5 pixels a frame, and the
 * pit (kind $A0) starts at the player's place; later they sink with him.
 */
void stage7_kind_44(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned pit = PIT(o);
    uint8_t state = o->state;

    if (pit >= OBJECT_SLOTS) {
        fault("stage7_kind_44", "slot", pit, OBJECT_SLOTS);
        return;
    }
    if (state == 0) {
        (void)object_load_record(slot);
        o->facing_left = o->start_arg & 1u;
        return;
    }
    (void)object_play_list(slot, stage7_wall_list(STAGE7_WALL_GRABBER));
    if (state == 1) {
        if (o->hit_taken == 0 || o->hit_taken >= 3)
            return;
        sound_play(SOUND_GRAB);
        o->state++;
    } else if (state == 2) {
        object_clear(pit);
        g.objects[PLAYER_SLOT].hitbox_on = 0;
        o->vy = GRAB_SINK_SPEED;
        g.objects[pit].vy = o->vy;
        object_start_at_place(KIND_PIT, PLAYER_SLOT, pit);
        o->state++;
    } else {
        sink_with_player(slot, o);
    }
}

/* ---- kind $45: the wall that waits for a hit ---- */

#define AWAIT_OPEN_FRAME 0x21

/*
 * @routine 0BFF:39A AwaitHitThenList0BFF
 * WHAT IT DOES: Kind $45. State 0 loads the record and, when the door was already readied, shows frame $21 and skips to state 2;
 * 1 waits for a damaging hit; 2 plays its list, then rests.
 */
void stage7_kind_45(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        if (g.pieces_broken & DOOR_READY_FLAG) {
            o->frame = AWAIT_OPEN_FRAME;
            o->state += 2;
        }
        break;
    case 1:
        if (o->hit_taken >= 5)
            o->state++;
        break;
    case 2:
        if (object_play_list(slot, stage7_wall_list(STAGE7_WALL_AWAIT)) == FRAME_LIST_ENDED)
            o->state++;
        break;
    default:                            /* the reference is a chain of tests for states 0, 1 and 2 with no else: any later state does nothing (stage07_calls_c.c:4007-4029) */
        break;
    }
}

/* ---- kind $48: an event kept ---- */

/*
 * @routine 0BFF:1C3 FillEightWithArgThenClear0BFF
 * WHAT IT DOES: Kind $48. Stores its start argument in the eight bytes from $7E70 of the attribute buffer, records its event and goes.
 * Those eight bytes are the attributes (terrain values) of tiles $270 to $277: every cell of the section that holds one of those
 * tiles takes the kind the argument names (the stage's rewriter, slots 1 to 8). The stage's data gives the argument 0 (section 1)
 * and 3 (section 5).
 */
#define FILL_SLOT_FIRST 1u              /* the rewriter's slots of the eight bytes (slot 0 is the gate's) */
#define FILL_BYTES 8u

void stage7_kind_48(unsigned slot)
{
    uint8_t values[FILL_BYTES];

    for (unsigned i = 0; i < FILL_BYTES; i++)
        values[i] = g.objects[slot].start_arg;
    terrain_rewrite_at(TERRAIN_REWRITE_STAGE7, FILL_SLOT_FIRST, values, FILL_BYTES);
    (void)record_object_event(slot);
    object_clear(slot);
}

/* ---- kind $4C: the player turned by the scroll ---- */

#define FLIP_TURNED 0x80
#define FLIP_FROM_X 0x0300u             /* the scroll has come to screen 3 */
#define FLIP_FROM_LOW 0xC8

/*
 * @routine 0BFF:181 FlipPlayerByScroll0BFF
 * WHAT IT DOES: Kind $4C. In state 0 loads the record; then the player's sprite is turned ($80), or not when its start argument is
 * set and the scroll has come to screen 3 or to $C8 on its screen.
 */
void stage7_kind_4c(unsigned slot)
{
    const Object *o = &g.objects[slot];
    uint8_t flip = FLIP_TURNED;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->start_arg != 0 && (scroll_level_x(0) >= FLIP_FROM_X || scroll_px_in_screen(g.scroll_x[0]) >= FLIP_FROM_LOW))
        flip = 0;
    g.objects[PLAYER_SLOT].sprite_flip = flip;
}

/* ---- kind $4E: tiles swapped when hit ---- */

#define SWAP_HIT_TILES 0x26             /* the tile items drawn while hit, and once the hits stop, by its start argument */
#define SWAP_REST_TILES 0x1A
#define SWAP_HITBOX_ALWAYS 0x80
#define PLAYER_BOX_DOWN 4

/*
 * @routine 0BFF:115 TileSwapOnHit0BFF
 * WHAT IT DOES: Kind $4E. In state 0 loads the record, puts the player's hit box 4 down and is always hit-tested; then a light hit
 * shows its frame and draws its hit tiles the next frame; once the hits stop it draws its resting tiles with frame 0.
 */
void stage7_kind_4e(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        g.objects[PLAYER_SLOT].hitbox_dy = PLAYER_BOX_DOWN;
        o->hitbox_on |= SWAP_HITBOX_ALWAYS;
        return;
    }
    if (OBJECT_OWN(SwappedTiles, o)->held == 2) {
        OBJECT_OWN(SwappedTiles, o)->held--;
        draw_tile_script(o, (uint8_t)(o->start_arg + SWAP_HIT_TILES), 0);
    }
    if (o->hit_taken != 0 && o->hit_taken < 3) {
        if (OBJECT_OWN(SwappedTiles, o)->held == 0) {
            OBJECT_OWN(SwappedTiles, o)->held = 2;
            o->frame = stage7_tile_swap_frame(o->start_arg);
        }
        return;
    }
    if (OBJECT_OWN(SwappedTiles, o)->held == 0)
        return;
    OBJECT_OWN(SwappedTiles, o)->held = 0;
    draw_tile_script(o, (uint8_t)(o->start_arg + SWAP_REST_TILES), 0);
    o->frame = 0;
}

/* ---- kind $50: the fade that ends the stage ---- */

#define FADE_FRAME 0x29
#define FADE_PLAYER_Y 0xAA
#define EVENT_STAGE_DONE 0x02           /* g.mode_events: the stage's mode is done */
#define ENTRY_AFTER_FADE 0x0E

/*
 * @routine 0BFF:621 WaitPlayerYThenFade0BFF
 * WHAT IT DOES: Kind $50. State 0 loads the record (sprite set 6, frame $29); 1, when the player's Y low is $AA, fades the CD; 2
 * counts down by 2 a frame and at 0 asks the mode to end the stage, the next screen at entry $0E.
 */
void stage7_kind_50(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        o->sprite_set = PICTURE_SPRITES;
        o->frame = FADE_FRAME;
        break;
    case 1:
        if (object_px_y_in_screen(&g.objects[PLAYER_SLOT]) != FADE_PLAYER_Y)
            break;
        music_fade(MUSIC_FADE_CD_SHORT);
        o->state++;
        break;
    default:                            /* the reference runs this for every state but 0 and 1 (WaitPlayerYThenFade0BFF, stage07_more_c.c:1862) */
        OBJECT_OWN(StageFade, o)->wait = (uint8_t)(OBJECT_OWN(StageFade, o)->wait - 2u);
        if (OBJECT_OWN(StageFade, o)->wait != 0)
            break;
        g.mode_events |= EVENT_STAGE_DONE;
        g.entry_after_screen = ENTRY_AFTER_FADE;
        break;
    }
}

/* ---- kind $51: the partner flagged by the character's progress ---- */

#define PROGRESS_FLAGS_PARTNER 0x02
#define PARTNER_FLAG 0x0F               /* the number its partner (the stage object that waits for a hit, kind $22) hands the stage */

/*
 * @routine 0BFF:609 LoadRecordFlagPartner0BFF
 * WHAT IT DOES: Kind $51. In state 0 loads the record and, with bit 1 of the character's progress, gives its partner the flag $0F.
 */
void stage7_kind_51(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    if ((g.progress_character & PROGRESS_FLAGS_PARTNER) == 0)
        return;
    if (PARTNER(o) >= OBJECT_SLOTS) {
        fault("stage7_kind_51", "slot", PARTNER(o), OBJECT_SLOTS);
        return;
    }
    OBJECT_OWN(Stage2Trigger, &g.objects[PARTNER(o)])->number = PARTNER_FLAG;
}

/* ---- kind $4D: fifty hearts ---- */

#define KIND_HEARTS_TAKEN 0x84
#define HEARTS_TAKEN 0x01               /* g.boss_beaten bit 0: the fifty hearts were taken */
#define HEARTS_Y_LOW 0x32
#define SOUND_HEARTS 0x0D
#define HEARTS_ADDED 50
#define HEARTS_MOST 99

void score_add_blend(void);             /* hud/number_blend.c: BlendStageScoreAddRows */

/* A number with `add` added, held at 99. */
static uint8_t decimal_add_capped(uint8_t number, unsigned add)
{
    unsigned value = number + add;

    return (uint8_t)(value > HEARTS_MOST ? HEARTS_MOST : value);
}

/*
 * @routine 0BFB:0C6 AddFiftyHeartsOnHit0BFB
 * WHAT IT DOES: Kind $4D. In state 0 becomes kind $84 when its hearts were taken before, else loads its record at Y low $32; later a
 * light hit sounds, adds 50 hearts (at most 99), blends the score rows and goes.
 */
void stage7_kind_4d(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        if (g.boss_beaten & HEARTS_TAKEN) {
            o->kind = KIND_HEARTS_TAKEN;
            return;
        }
        (void)object_load_record(slot);
        object_set_px_y_in_screen(o, HEARTS_Y_LOW);
        return;
    }
    if (o->hit_taken == 0 || o->hit_taken >= 5)
        return;
    sound_play(SOUND_HEARTS);
    g.hearts = decimal_add_capped(g.hearts, HEARTS_ADDED);
    score_add_blend();
    object_clear(slot);
}

/* ---- kind $52: the breakable wall ---- */

#define WALL_TILES 0x09
#define WALL_BROKEN_TILES 0x0A
#define SOUND_WALL_BROKEN 0x19
/* The wall's own speeds are written only here, so their fractions are 0 throughout: the bursts' speeds are whole. */
#define WALL_BURST_UP ((int16_t)0xF000)
#define WALL_BURST_DOWN ((int16_t)0x1000)
#define WALL_BURST_RIGHT ((int16_t)0x0400)
#define WALL_BURST_LEFT ((int16_t)0xF800)

/* One debris burst after a move by whole pixels. */
static void burst_after_move(unsigned slot, Object *o, int16_t right, int16_t down)
{
    o->vx = right;
    o->vy = down;
    object_apply_velocity(slot);
    start_debris_burst(slot, 1);
}

/*
 * @routine 0BFF:098 BreakWallByState0BFF
 * @routine 0BFF:0AE LoadRecordDrawTiles09_0BFF
 * @routine 0BFF:0B7 BreakWallOnHit0BFF
 * WHAT IT DOES: Kind $52. State 0 loads the record and draws the wall's tiles; then, off its first screen it keeps them drawn; on
 * it, a hit of exactly 5 draws the broken wall, sounds, bursts debris 16 above, then 16 below and 4 right, then 16 below and 8 left,
 * records its event and goes.
 */
void stage7_kind_52(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        draw_tile_script(o, WALL_TILES, 0);
        return;
    }
    if (o->state != 1)
        return;
    if (object_x_screen(o) != 0) {
        draw_tile_script(o, WALL_TILES, 0);
        return;
    }
    if (o->hit_taken != 5)
        return;
    draw_tile_script(o, WALL_BROKEN_TILES, 0);
    sound_play(SOUND_WALL_BROKEN);
    o->vy = WALL_BURST_UP;
    object_apply_velocity_y(slot);
    start_debris_burst(slot, 1);
    burst_after_move(slot, o, WALL_BURST_RIGHT, WALL_BURST_DOWN);
    burst_after_move(slot, o, WALL_BURST_LEFT, WALL_BURST_DOWN);
    (void)record_object_event(slot);
    object_clear(slot);
}
