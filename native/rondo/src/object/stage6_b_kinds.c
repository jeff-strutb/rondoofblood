/*
 * stage6_b_kinds.c: the kinds of stage 6's overlay that lie in sector 0A9B and run through a table of states (the record's
 * stage06_more_c.c, 0A9B:379 to 0A9B:796): kinds $3D, $3E, $45 and $4D (state tables whose handlers are mostly part A's), $46 (the
 * object that builds the lists of the stage's third section and waits for the scroll) and $49 (the one that bursts into three
 * pieces when hit). The kinds' own bytes are named below.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/system_tables.h"
#include "object/object.h"
#include "object/stage6_b.h"
#include "object/terrain_grid.h"
#include "system/channels.h"
#include "system/progress.h"

/* Kind $4D's own state as its light hits count it (stage6.h's Stage6Light is its view while it rises). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the count it starts over from */
    uint8_t count;                      /* light hits counted down to its next state */
} LightCounter;
OBJECT_OWN_FITS(LightCounter);
#define LIGHT_WAIT(o) (OBJECT_OWN(LightCounter, o)->wait)
#define LIGHT_COUNT(o) (OBJECT_OWN(LightCounter, o)->count)
/* Kind $CA, the pieces kind $49 bursts into: its number, 0 to 2. */
typedef OBJECT_OWN_VIEW { uint8_t number; } BurstPiece;
OBJECT_OWN_FITS(BurstPiece);
#define BURST_PIECE_NUMBER(o) (OBJECT_OWN(BurstPiece, o)->number)

#define KIND_SCROLL_MARK 0xC2u          /* what kind $46 becomes when its start argument is set */
#define KIND_PIECE_CB 0xCBu             /* the two objects kind $49 keeps at its side */
#define KIND_PIECE_CA 0xCAu             /* the pieces it bursts into */
#define KIND_SPARK 0x9Cu                /* and the spark with them */
#define SLOT_FIRST_FREE 0x30u           /* the free slots the pieces take: $30 to $3F */
#define SLOT_END_FREE 0x40u
#define SLOT_FIRST_SIDE 0x38u           /* and those the two side objects take: $38 to $3F */
#define SOUND_BREAK 0x19u
#define DAMAGING_HIT 5u                 /* a hit taken of this or more is damaging; a lighter one is 1 to 4 */
#define SECTION_BUILT 3u                /* the section whose lists kind $46 builds, and the one it leaves the stage on */
#define SECTION_PLAYED 2u
#define RESTART_ENTRY_SET 7u
#define SCROLL_SCREEN_WANTED 6u         /* kind $46 ends when the scroll's Y has reached this screen */
#define MARK_X 0x0080u                  /* where the scroll mark stands */
#define MARK_Y 0x00FEu
#define MARK_ARG 0x0Du
#define MARK_CHANNEL 4u
#define MARK_LIST 0x87u
#define LIST_CHANNEL_KIND LIST_KIND_ONCE
#define PLAYER_SLOT 0u
#define PLAYER_STATE_LIGHT_HIT_ARG_0 2u /* the state of the player that counts the light hits of the objects whose start argument is 0 */
#define HITBOX_HALF_HEIGHT_49 0x0Cu
#define SPRITE_SET_49 6u
#define RASTER_STAGE_49 4u
#define INVULNERABLE_49 0x10u

/* The overlay's table of checks and of handlers by start argument has one entry, for argument 0: any other argument would make the
   original read the bytes after the table, and stops the game here. The stage's object stream holds one kind $4D (section 1, at
   position $0648) and its start argument is 0, so the stop is never reached by the game's data. */
static void no_entry_for_argument(unsigned slot)
{
    fprintf(stderr, "rondo: stage 6's kind $4D has no entry for start argument %u\n", (unsigned)g.objects[slot].start_arg);
    exit(1);
}

/*
 * @routine 0A9B:379 RunByState0A9B_379
 * WHAT IT DOES: Kind $3D: runs the handler of its state: 0 loads the record and records its event, 1 and 2 are part A's.
 * WAITS: no.
 */
void stage6_kind_3d(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: stage6_load_record_and_event(slot); break;
    case 1: stage6_sound_when_slot_29_low(slot); break;
    case 2: stage6_set_level_y_steps(slot); break;
    default: stage6_past_the_table("stage6_kind_3d", (unsigned)g.objects[slot].state, 3); break;
    }
}

/*
 * @routine 0A9B:391 LoadRecordAndEvent0A9B
 * @routine 0A9F:331 LoadRecordAndEvent0A9F
 * WHAT IT DOES: Loads the object's record and records its event.
 * WAITS: no.
 */
void stage6_load_record_and_event(unsigned slot)
{
    (void)object_load_record(slot);
    (void)record_object_event(slot);
}

/*
 * @routine 0A9B:3D0 RunByState0A9B_3D0
 * WHAT IT DOES: Kind $3E: runs the handler of its state: 0 and 1 are part A's, 2 falls and moves.
 * WAITS: no.
 */
void stage6_kind_3e(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: stage6_load_frame_by_arg(slot); break;
    case 1: stage6_record_then_speed_by_arg(slot); break;
    case 2: stage6_fall_and_move(slot); break;
    default: stage6_past_the_table("stage6_kind_3e", (unsigned)g.objects[slot].state, 3); break;
    }
}

/*
 * @routine 0A9B:413 FallAndMove0A9B
 * WHAT IT DOES: Lets the object fall with gravity (no stop at a speed) and moves it by its speeds.
 * WAITS: no.
 */
void stage6_fall_and_move(unsigned slot)
{
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 0A9B:419 RunByState0A9B_419
 * WHAT IT DOES: Kind $45: runs the handler of its state: 0 loads the record, 1 to 3 are part A's.
 * WAITS: no.
 */
void stage6_kind_45(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: (void)object_load_record(slot); break;
    case 1: stage6_contact_while_player_moves_y(slot); break;
    case 2: stage6_contact_then_count_down(slot); break;
    case 3: stage6_play_list_by_pushed_side(slot); break;
    default: stage6_past_the_table("stage6_kind_45", (unsigned)g.objects[slot].state, 4); break;
    }
}

/*
 * @routine 0A9B:4CF BuildListsUntilScrollY6_0A9B
 * WHAT IT DOES: State 0 loads the record, builds the stage lists of section 3, leaves the stage on section 2 with entry 7; with its start
 * argument set it also puts the stage back on section 3, becomes kind $C2 in state 0 at X $0080, Y $00FE with start argument $0D and starts
 * list $87 on list channel 4. Later states wait for the scroll's Y screen to be 6, then clear the camera mode, put the stage on section 2
 * and remove the object.
 * WAITS: no.
 */
void stage6_kind_46(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        if (g.y_hi_screen[0] != SCROLL_SCREEN_WANTED)
            return;
        g.camera_mode = 0;
        g.section_index = SECTION_PLAYED;
        object_clear(slot);
        return;
    }
    (void)object_load_record(slot);
    terrain_record_load(SECTION_BUILT);
    g.section_index = SECTION_PLAYED;
    g.restart_entry = RESTART_ENTRY_SET;
    if (o->start_arg == 0)
        return;
    g.section_index = SECTION_BUILT;
    o->kind = KIND_SCROLL_MARK;
    o->state = 0;
    object_set_px_x(o, MARK_X);
    object_set_px_y(o, MARK_Y);
    o->start_arg = MARK_ARG;
    list_channel_start(MARK_CHANNEL, LIST_CHANNEL_KIND, MARK_LIST);
}

/*
 * @routine 0A9B:560 RunByState0A9B_560
 * WHAT IT DOES: Kind $4D: runs the handler of its state: 0 is part A's, 1 counts light hits, 2 runs the handler its start argument picks.
 * WAITS: no.
 */
void stage6_kind_4d(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: stage6_load_box_and_wait_by_arg(slot); break;
    case 1: stage6_count_light_hits_then_state(slot); break;
    case 2: stage6_run_by_start_arg(slot); break;
    default: stage6_past_the_table("stage6_kind_4d", (unsigned)g.objects[slot].state, 3); break;
    }
}

/*
 * @routine 0A9B:633 LightHitCheckByArg0A9B
 * WHAT IT DOES: Clears the object's invulnerability; hit lightly (hit taken 1 to 4) it runs the check its start argument picks and
 * answers it, otherwise it says no. The overlay's table of checks holds one, for start argument 0: whether the player is in state 2.
 * WAITS: no.
 */
bool stage6_light_hit_check_by_arg(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->invuln_timer = 0;
    if (o->hit_taken == 0 || o->hit_taken >= DAMAGING_HIT)
        return false;
    if (o->start_arg != 0)
        no_entry_for_argument(slot);
    return g.objects[PLAYER_SLOT].state == PLAYER_STATE_LIGHT_HIT_ARG_0;
}

/*
 * @routine 0A9B:5AA CountLightHitsThenState0A9B
 * WHAT IT DOES: While the light-hit check passes, counts the count down and at 0 steps the state on; when it fails, sets the count back
 * to its start.
 * WAITS: no.
 */
void stage6_count_light_hits_then_state(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (!stage6_light_hit_check_by_arg(slot)) {
        LIGHT_COUNT(o) = LIGHT_WAIT(o);
        return;
    }
    if (LIGHT_COUNT(o) != 0) {
        LIGHT_COUNT(o)--;
        return;
    }
    o->state++;
}

/*
 * @routine 0A9B:5C3 RunByStartArg0A9B
 * WHAT IT DOES: Runs the handler that the start argument picks: the overlay's table has one, for argument 0, the substate's.
 * WAITS: no.
 */
void stage6_run_by_start_arg(unsigned slot)
{
    if (g.objects[slot].start_arg != 0)
        no_entry_for_argument(slot);
    stage6_run_by_substate(slot);
}

/*
 * @routine 0A9B:5D5 RunBySubstate0A9B
 * WHAT IT DOES: Runs the handler of the object's substate (both are part A's): 0 shows a frame and waits, 1 rises and becomes a kind.
 * WAITS: no.
 */
void stage6_run_by_substate(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: stage6_frame_and_wait_by_arg(slot); break;
    case 1: stage6_rise_then_become_kind(slot); break;
    default: stage6_past_the_table("stage6_run_by_substate", (unsigned)g.objects[slot].substate, 2); break;
    }
}

/*
 * @routine 0A9B:71C StartWithTwoKindCB0A9B
 * WHAT IT DOES: Kind $49. State 0 loads the record, sets the raster stage to 4, starts two kind $CB objects in slots from $38 that keep
 * its slot, gives itself a hit box half height of $0C and sprite set 6, and plays its frame list; later states go on to
 * PlayUntilHitThenBurst0A9B.
 * WAITS: no.
 */
void stage6_kind_49(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        stage6_play_until_hit_then_burst(slot);
        return;
    }
    (void)object_load_record(slot);
    g.raster_stage = RASTER_STAGE_49;
    stage6_start_kind_cb_from_38(slot);
    stage6_start_kind_cb_from_38(slot);
    o->hitbox_half_h = HITBOX_HALF_HEIGHT_49;
    o->sprite_set = SPRITE_SET_49;
    stage6_play_fixed_list(slot);
}

/*
 * @routine 0A9B:744 PlayUntilHitThenBurst0A9B
 * WHAT IT DOES: Plays the frame list; on a damaging hit (hit taken 5 or more) records its event, becomes the kind in its start argument
 * in state 0 with $10 frames of invulnerability, plays sound $19, and starts three kind $CA (byte D 0, 1 and 2) and a kind $9C in free
 * slots from $30, as long as slots are found.
 * WAITS: no.
 */
void stage6_play_until_hit_then_burst(unsigned slot)
{
    Object *o = &g.objects[slot];
    int piece;

    stage6_play_fixed_list(slot);
    if (o->hit_taken < DAMAGING_HIT)
        return;
    (void)record_object_event(slot);
    o->kind = o->start_arg;
    o->invuln_timer = INVULNERABLE_49;
    o->state = 0;
    sound_play(SOUND_BREAK);
    for (unsigned number = 0; number < 3; number++) {
        piece = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
        if (piece < 0)
            return;
        object_start_at_place(KIND_PIECE_CA, slot, (unsigned)piece);
        BURST_PIECE_NUMBER(&g.objects[piece]) = (uint8_t)number;
    }
    piece = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
    if (piece < 0)
        return;
    object_start_at_place(KIND_SPARK, slot, (unsigned)piece);
}

/*
 * @routine 0A9B:796 StartKindCBFrom38_0A9B
 * WHAT IT DOES: Starts a kind $CB at the object's place in the first empty slot from $38, with the object's slot as its start argument.
 * WAITS: no.
 */
void stage6_start_kind_cb_from_38(unsigned slot)
{
    int piece = object_find_free(SLOT_FIRST_SIDE, SLOT_END_FREE);

    if (piece < 0)
        return;
    object_start_at_place(KIND_PIECE_CB, slot, (unsigned)piece);
    g.objects[piece].start_arg = (uint8_t)slot;
}
