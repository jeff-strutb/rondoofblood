/*
 * stage2_b.c: stage 2's kinds of the second slice (the record's stage02_objects_d.c, enemies_l6_stage04.c and enemies_l6_misc.c, the
 * objects' overlay at sector 051D to 051F): the falling rubble, the puff, the pictures, the door and the scene's scripts, the water.
 * The raft is in stage2_b_raft.c.
 */
#include "audio/audio.h"
#include "data/object_tables.h"
#include "data/stage2_b_tables.h"
#include "object/object.h"
#include "object/stage2.h"
#include "object/stage2_b.h"
#include "system/channels.h"

#define SLOT_FIRST_FREE 0x30u
#define SLOT_END_FREE 0x40u
#define DOOR_FADE 0x0Cu                 /* the music fade a door asks for */
#define SCRIPT_SLOT_FINAL 5u            /* the script slot the closing scene runs in */

static void reset_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 051D:302 FallingRubble051B
 * WHAT IT DOES: State 0 loads the record and turns the speed by the player's side. State 1 waits out its count (work_d; then it
 * becomes kind $9B), steps its list on odd counts, falls and lands (state on, attribute $10, Y down $10) or, at frame $62 or more,
 * rises away at -1. Later states count out, starting a kind $50 object every eighth count.
 * WAITS: no.
 */
void stage2_kind_4f(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    if (o->state == 0) {
        object_load_record(slot);
        if (object_side_of_player(slot) & 0x01u)
            object_negate_velocity_x(slot);
        return;
    }
    if (o->state == 1) {
        if (--o->work_d == 0) {
            o->kind = 0x9B;
            o->state = 0;
            return;
        }
        if ((o->work_d & 0x01u) == 0)
            return;
        if (object_step_frames(slot, stage2_b_list_by_word(S2B_RUBBLE_LISTS, o->start_arg)) == FRAME_LIST_ENDED) {
            object_clear(slot);
            return;
        }
        if (o->frame >= 0x62) {
            o->vy_hi = 0xFF;
            o->vy_lo = 0;
            object_apply_velocity_y(slot);
            return;
        }
        object_apply_gravity_unlimited(slot);
        if ((object_stop_on_landing(slot, 4, true, false) & PROBE_FLOOR) == 0)
            return;
        o->state++;
        o->sprite_attr = 0x10;
        o->y_lo = (uint8_t)(0x10 + o->y_lo);
        return;
    }
    if (--o->work_d == 0) {
        object_clear(slot);
        return;
    }
    if ((o->work_d & 0x07u) != 0)
        return;
    to = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
    if (to < 0)
        return;
    object_start_at_place(0x50, slot, (unsigned)to);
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

    if (o->state == 0) {
        object_load_record(slot);
        sound_play(0x13);
        reset_animation(o);
        o->vy_hi = 0xFD;
        o->vy_lo = 0;
        return;
    }
    object_apply_velocity_y(slot);
    if (object_step_frames(slot, stage2_b_bytes(S2B_LIST_PUFF)) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/* @routine 051D:40D LoadPictureByStartArg051B: in state 0 loads the record, takes its frame from the start argument and sprite set 6. */
void stage2_kind_20(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    object_load_record(slot);
    o->frame = o->start_arg;
    o->sprite_set = 6;
}

/*
 * @routine 051D:421 FadeOutWhenDoorHit051B
 * WHAT IT DOES: State 0 loads the record. With the door ready and not held, a hit of 1 or 2 sets the route byte to $80 plus its
 * start argument and sub-step 3, and fades the music out.
 * WAITS: no.
 */
void stage2_kind_44(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        object_load_record(slot);
        return;
    }
    if (((g.stage_door_held ^ 0x01u) & g.door_ready) == 0)
        return;
    if (o->hit_taken == 0 || o->hit_taken >= 0x03)
        return;
    g.stage_field_8c = (uint8_t)(0x80 | o->start_arg);
    g.sub_step = 0x03;
    music_fade(DOOR_FADE);
}

/*
 * @routine 051D:44D EndAfterScripts051B
 * WHAT IT DOES: State 0 loads the record. State 1 waits for script slot 5's script to be $80, then starts the fade. From then on
 * keeps the wave counter at 0 and the player's work_e 4, pose 2 and work_f 0, and once script slot 5 is empty sets the route byte to
 * $80 and sub-step 3.
 * WAITS: no.
 */
void stage2_kind_40(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        object_load_record(slot);
        return;
    }
    if (o->state == 1) {
        if (g.script_slots[SCRIPT_SLOT_FINAL].script != 0x80)
            return;
        g.fade_active = 1;
        o->state++;
    }
    g.wave_counter = 0;
    g.objects[0].work_e = 0x04;
    g.start_pose = 0x02;
    g.objects[0].work_f = 0;
    if (g.script_slots[SCRIPT_SLOT_FINAL].script != 0)
        return;
    g.stage_field_8c = 0x80;
    g.sub_step = 0x03;
}

/*
 * @routine 051D:484 StepListByStartArg051B
 * WHAT IT DOES: State 0 loads the record with sprite set 6; then steps the list the start argument names.
 * WAITS: no.
 */
void stage2_kind_3f(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        object_load_record(slot);
        o->sprite_set = 6;
    }
    object_step_frames(slot, stage2_b_list_by_word(S2B_LISTS_BY_ARG, o->start_arg >> 1));
}

/*
 * @routine 051D:5C8 LoadAndRecordFlipped051B
 * WHAT IT DOES: Loads the record, sets the player's flip bits to $C0 and records the event.
 * WAITS: no.
 */
void stage2_kind_29(unsigned slot)
{
    object_load_record(slot);
    g.objects[0].sprite_flip = 0xC0;
    record_object_event(slot);
}

/*
 * @routine 051D:5D3 CloseScrollOnce051B
 * WHAT IT DOES: In state 0 loads the record. Once, when stage_field_8f has a bit of the start argument: limits the camera (X minimum
 * 1 for bit 3, else maximum 3), sets bit 7 of the stage flags and records the event.
 * WAITS: no.
 */
void stage2_kind_3e(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t flags;

    if (o->state == 0)
        object_load_record(slot);
    if (o->work_d != 0)
        return;
    flags = (uint8_t)(g.stage_field_8f & o->start_arg);
    if (flags == 0)
        return;
    if (flags == 0x08)
        g.scroll_x_min_hi = 0x01;
    else
        g.scroll_x_max = (uint16_t)((g.scroll_x_max & 0x00FFu) | 0x0300u);
    o->work_d++;
    g.stage_flags_8e |= 0x80;
    record_object_event(slot);
}

/*
 * @routine 051D:600 MarkOtherWhenFlag051B
 * WHAT IT DOES: In state 0 loads the record. Once stage_field_8f bit 3 is set, puts 8 into the low digit of the start argument of the
 * object its own start argument names.
 * WAITS: no.
 */
void stage2_kind_41(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *other;

    if (o->state == 0)
        object_load_record(slot);
    if (o->work_d != 0 || (g.stage_field_8f & 0x08u) == 0)
        return;
    other = &g.objects[o->start_arg];
    other->start_arg = (uint8_t)((other->start_arg & 0xF0u) | 0x08u);
    o->work_d++;
}

/*
 * @routine 051D:624 StartScriptWhenOtherAdvances051B
 * WHAT IT DOES: In state 0 loads the record. Once the object its start argument names is past state 1, starts in script slot 8 the
 * script the stage's table holds for the part and the character, and records the event.
 * WAITS: no.
 */
void stage2_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t part;
    unsigned row;

    if (o->state == 0) {
        object_load_record(slot);
        return;
    }
    if (g.objects[o->start_arg].state < 0x02)
        return;
    part = (uint8_t)(g.stage_field_82 + 1u);
    row = (uint8_t)((uint8_t)(part << 1) + (part >> 7));
    row = (uint8_t)(row + g.character);
    script_slot_start(8, 1, stage2_part_script(row));
    record_object_event(slot);
}

/*
 * @routine 051E:009 FallAndClearBelow051B (this slice's copy: the record's routine is the same code; slice C holds its own)
 * WHAT IT DOES: Falls by $28 a frame (the Y speed adds $28) and moves on both axes; clears the object when it reaches Y screen 1.
 * WAITS: no.
 */
static void fall_and_clear_below(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned sum = (unsigned)o->vy_lo + 0x28u;

    o->vy_lo = (uint8_t)sum;
    o->vy_hi = (uint8_t)(o->vy_hi + (sum > 0xFFu ? 1u : 0u));
    object_apply_velocity_y(slot);
    object_apply_velocity_x(slot);
    if (o->y_hi == 0x01)
        object_clear(slot);
}

/*
 * @routine 051D:7F6 DebrisFall051B
 * WHAT IT DOES: In state 0 loads the record as sprite set 6, frame $37; else falls (FallAndClearBelow).
 * WAITS: no.
 */
void stage2_kind_4c(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        fall_and_clear_below(slot);
        return;
    }
    object_load_record(slot);
    o->sprite_set = 6;
    o->frame = 0x37;
}
