/*
 * stage2_b_kinds.c: stage 2's smaller kinds of slice B (the record's src/rondo/object/stage02_objects_d.c): the falling rubble
 * and the rising puff, the pictures and the door's objects, the scroll's close, and the raft's debris. The water is in
 * stage2_b_water.c and the raft in stage2_b_raft.c.
 */
#include "audio/audio.h"
#include "data/stage2_b_tables.h"
#include "object/stage2.h"
#include "object/stage2_b.h"
#include "object/stage2_c.h"
#include "system/channels.h"

#define SLOT_SPAWN_FIRST 0x30u          /* the free slots the pieces are started in: $30 to $3F */
#define SLOT_SPAWN_END 0x40u
#define KIND_BECOMES_DEBRIS 0x9Bu       /* the kind an object leaves as: the common items' falling bits */
#define KIND_PIECE 0x50u                /* the puff the rubble starts as it falls apart */
#define RUBBLE_FRAME_RISES 0x62u        /* from this frame the rubble rises away instead of falling */
#define RUBBLE_LANDED_ATTR 0x10u
#define RUBBLE_LANDED_DROP 0x10u        /* pixels it sinks in when it lands */
#define PUFF_SOUND 0x13u
#define PUFF_RISE (-0x0300)             /* the puff rises by -3 (an 8.8 speed) */
#define RUBBLE_RISE (-0x0100)           /* and the rubble from its frame $62 on, by -1 */
#define DOOR_FADE 0x0Cu                 /* the fader's kind when the door is hit (the CD fades out, short) */
#define SCRIPT_SLOT_END 5u              /* the script slot the stage's end plays its script in */
#define SCRIPT_ENDED 0x80u
#define SCRIPT_SLOT_DOOR 8u             /* the slot the stage's door script starts in */
#define SCRIPT_KIND_ONE 1u
#define STAGE_FIELD_8C_LEAVE 0x80u      /* the stage's way out, set with sub step 3 */
#define SUB_STEP_LEAVE 3u
#define SCROLL_BIT_WEST 0x08u           /* the flag bit that makes the scroll's start the limit: the camera may not go back */
#define SPRITE_SET_PICTURES 6u
#define SPRITE_FLIP_PLAYER 0xC0u        /* both flips, for the player's sprite while the scene runs */

/* Kinds $3E and $41's own state: nonzero once they have done what they wait for. */
typedef OBJECT_OWN_VIEW { uint8_t done; } WaitsOnce;
OBJECT_OWN_FITS(WaitsOnce);
#define DONE_FLAG(o) (OBJECT_OWN(WaitsOnce, o)->done)

/*
 * @routine 051D:302 FallingRubble051B
 * WHAT IT DOES: State 0 loads the record and turns the speed by the player's side. State 1 waits out its count (then becomes
 * kind $9B), steps its list on odd counts, falls and lands (state on, attribute $10, Y down by it) or rises away at frame
 * $62 up. Later states count out, starting a kind $50 object every eighth count.
 * WAITS: no.
 */
void stage2_kind_4f(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        if (object_side_of_player(slot) & 0x01u)
            object_negate_velocity_x(slot);
        return;
    }
    if (o->state == 1) {
        if (--RUBBLE_COUNT(o) == 0) {
            o->kind = KIND_BECOMES_DEBRIS;
            o->state = 0;
            return;
        }
        if ((RUBBLE_COUNT(o) & 0x01u) == 0)
            return;
        if (object_play_list(slot, rubble_list(o->start_arg)) == FRAME_LIST_ENDED) {
            object_clear(slot);
            return;
        }
        if (o->frame >= RUBBLE_FRAME_RISES) {
            o->vy = RUBBLE_RISE;
            object_apply_velocity_y(slot);
            return;
        }
        object_apply_gravity_unlimited(slot);
        if (!(object_stop_on_landing(slot, 4, true, false) & PROBE_FLOOR))
            return;
        o->state++;
        o->sprite_attr = RUBBLE_LANDED_ATTR;
        object_set_px_y_in_screen(o, (uint8_t)(object_px_y_in_screen(o) + RUBBLE_LANDED_DROP));    /* the low byte alone: no carry to the screen */
        return;
    }
    if (--RUBBLE_COUNT(o) == 0) {
        object_clear(slot);
        return;
    }
    if ((RUBBLE_COUNT(o) & 0x07u) != 0)
        return;
    to = object_find_free(SLOT_SPAWN_FIRST, SLOT_SPAWN_END);
    if (to < 0)
        return;
    object_start_at_place(KIND_PIECE, slot, (unsigned)to);
    g.objects[to].facing_left = o->facing_left;
}

/*
 * @routine 051D:3C2 RisingPuff051B
 * WHAT IT DOES: State 0 loads the record with sound $13 and a rise of -3; after that moves up and steps its list, clearing the
 * object at its end.
 * WAITS: no.
 */
void stage2_kind_50(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_load_if_new(slot)) {
        sound_play(PUFF_SOUND);
        o->anim_step = 0;
        o->anim_timer = 0;
        o->vy = PUFF_RISE;
        return;
    }
    object_apply_velocity_y(slot);
    if (object_play_list(slot, puff_list()) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/*
 * @routine 051D:40D LoadPictureByStartArg051B
 * WHAT IT DOES: State 0 loads the record, takes the frame from start_arg and sprite set 6.
 * WAITS: no.
 */
void stage2_kind_20(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (!object_load_if_new(slot))
        return;
    o->frame = o->start_arg;
    o->sprite_set = SPRITE_SET_PICTURES;
}

/*
 * @routine 051D:421 FadeOutWhenDoorHit051B
 * WHAT IT DOES: State 0 loads the record. With the door ready and not held, a hit count of 1 or 2 sets the stage's way out to $80
 * plus start_arg, with sub step 3, and fades the CD out.
 * WAITS: no.
 */
void stage2_kind_44(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_load_if_new(slot))
        return;
    if (((g.stage_door_held ^ 0x01u) & g.door_ready) == 0)
        return;
    if (o->hit_taken == 0 || o->hit_taken >= 0x03u)
        return;
    g.exit_route = (uint8_t)(0x80u | o->start_arg);
    g.sub_step = SUB_STEP_LEAVE;
    music_fade(DOOR_FADE);
}

/*
 * @routine 051D:44D EndAfterScripts051B
 * WHAT IT DOES: State 0 loads the record. State 1 waits for script slot 5's script to be $80, then starts the fade. From then on
 * keeps the wave counter at 0 and the player's piece count 4, pose 2 and swoop count 0, and once script slot 5 is empty sets the
 * stage's way out $80 and sub step 3.
 * WAITS: no.
 */
void stage2_kind_40(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_load_if_new(slot))
        return;
    if (o->state == 1) {
        if (g.script_slots[SCRIPT_SLOT_END].script != SCRIPT_ENDED)
            return;
        g.fade_active = 1;
        o->state++;
    }
    g.wave_counter = 0;
    PLAYER_PAD_FORCE_FRAMES(&g.objects[0]) = 4;
    g.start_pose = 2;
    PLAYER_PAD_FORCED(&g.objects[0]) = 0;
    if (g.script_slots[SCRIPT_SLOT_END].script != 0)
        return;
    g.exit_route = STAGE_FIELD_8C_LEAVE;
    g.sub_step = SUB_STEP_LEAVE;
}

/*
 * @routine 051D:484 StepListByStartArg051B
 * WHAT IT DOES: State 0 loads the record with sprite set 6; then steps the list the table at $C4A1 names for start_arg.
 * WAITS: no.
 */
void stage2_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_load_if_new(slot))
        o->sprite_set = SPRITE_SET_PICTURES;
    (void)object_play_list(slot, picture_list(o->start_arg));
}

/*
 * @routine 051D:5C8 LoadAndRecordFlipped051B
 * WHAT IT DOES: Loads the record, sets the player's sprite flip byte to $C0 and records the event.
 * WAITS: no.
 */
void stage2_kind_29(unsigned slot)
{
    (void)object_load_record(slot);
    g.objects[0].sprite_flip = SPRITE_FLIP_PLAYER;
    (void)record_object_event(slot);
}

/*
 * @routine 051D:5D3 CloseScrollOnce051B
 * WHAT IT DOES: Once the stage's flag byte has a bit of start_arg: limits the camera (X minimum 1 for bit 3, else maximum 3), sets
 * bit 7 of the stage's byte $208E and records the event.
 * WAITS: no.
 */
void stage2_kind_3e(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t flags;

    (void)object_load_if_new(slot);
    if (DONE_FLAG(o) != 0)
        return;
    flags = (uint8_t)(g.pieces_broken & o->start_arg);
    if (flags == 0)
        return;
    if (flags == SCROLL_BIT_WEST)
        g.scroll_x_min_screen = 0x01;
    else
        g.scroll_x_max = 0x0300;       /* whole: the limit's low byte is 0, every entry load writes it whole (x_max_high << 8) and nothing in stage 2 writes it */
    DONE_FLAG(o)++;
    g.stage_flags |= 0x80u;
    (void)record_object_event(slot);
}

/*
 * @routine 051D:600 MarkOtherWhenFlag051B
 * WHAT IT DOES: Once the stage's flag byte has bit 3 set, puts 8 into the low digit of the start_arg of the object start_arg
 * names.
 * WAITS: no.
 */
void stage2_kind_41(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_if_new(slot);
    if (DONE_FLAG(o) != 0)
        return;
    if ((g.pieces_broken & SCROLL_BIT_WEST) == 0)
        return;
    if (o->start_arg < OBJECT_END)
        g.objects[o->start_arg].start_arg = (uint8_t)((g.objects[o->start_arg].start_arg & 0xF0u) | 0x08u);
    DONE_FLAG(o)++;
}

/*
 * @routine 051D:624 StartScriptWhenOtherAdvances051B
 * WHAT IT DOES: Once the object start_arg names is past state 1: starts in slot 8 the script the table at $9C1A holds for twice
 * the stage's part plus 1, plus the character, and records the event.
 * WAITS: no.
 */
void stage2_kind_2a(unsigned slot)
{
    const Object *o = &g.objects[slot];
    uint8_t part, row;

    if (object_load_if_new(slot))
        return;
    if (o->start_arg >= OBJECT_END || g.objects[o->start_arg].state < 0x02u)
        return;
    part = (uint8_t)(g.section_index + 1u);
    row = (uint8_t)((uint8_t)(part << 1) + (part >> 7) + g.character);
    script_slot_start(SCRIPT_SLOT_DOOR, SCRIPT_KIND_ONE, door_script(row));
    (void)record_object_event(slot);
}

/*
 * @routine 051D:7F6 DebrisFall051B
 * WHAT IT DOES: State 0 loads the record as sprite set 6 frame $37; else falls (FallAndClearBelow).
 * WAITS: no.
 */
void stage2_kind_4c(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        stage2_fall_and_clear_below(slot);
        return;
    }
    (void)object_load_record(slot);
    o->sprite_set = SPRITE_SET_PICTURES;
    o->frame = 0x37;
}
