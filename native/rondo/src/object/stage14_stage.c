/*
 * stage14_stage.c: zStage 14's lifts, rings, doors and stage triggers at the end of the overlay (the objects' overlay at sector 1619,
 * kinds $24, $27, $28, $29, $2A, $41, $43, $44, $46, $52 and $54), written from the reference C (src/rondo: calls_b34.c,
 * stage0e_objects_c.c, calls_b10.c, calls_b35.c, calls_b36.c, calls_b37.c, calls_b9.c, calls_b20.c, calls_b22.c, jump_tables_b.c).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage14_tables.h"
#include "math/math.h"
#include "object/stage14.h"
#include "object/stage2.h"
#include "player/player.h"
#include "system/channels.h"

#define LIFT_SPRITE_SET 6
#define LIFT_FRAME 0x0D
#define LIFT_BLOCK_WIDTH 0x40
#define LIFT_REACH 0x3B
#define LIFT_FAR_HALF 0x28
#define LIFT_PUSH_BIT 0x10u
#define LIFT_SINK_BIT 0x20u

/* Kind $24's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t height;                     /* place 0 (work_d): the height of its block the last frame it carried the player */
    uint8_t carrying;                   /* place 1 (work_e): 1 while it carries him */
} Stage14WalkwayOwn;
OBJECT_OWN_FITS(Stage14WalkwayOwn);

/*
 * @routine 161F:06A ConveyorLift161F
 * WHAT IT DOES: Kind $24, a moving walkway on a slope. State 0: its record, sprite set 6, frame $0D. After that: when it is not above the
 * player and he is under $3B away along X, as a block $40 wide and (the table at $D17D by that distance) high that he stands on: his push
 * has bit 4 and an X push the table's at $D0EF by its start argument (and which half of the walkway he is on: $28 or more across takes the
 * second pair); if it carried him the frame before, his push has bit 5 too and his Y push's high byte is the change in the block's height;
 * it keeps the height and carries. Otherwise it carries no one. Then its list (the table at $D0F7 by its start argument).
 * WAITS: no.
 */
void stage14_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14WalkwayOwn *own = OBJECT_OWN(Stage14WalkwayOwn, o);
    uint8_t distance, height;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = LIFT_SPRITE_SET;
        o->frame = LIFT_FRAME;
        return;
    }
    distance = object_distance_x(slot).distance;
    if ((object_side_of_player(slot) & 0x02u) != 0 || distance >= LIFT_REACH) {
        own->carrying = 0;
    } else {
        height = stage14_byte(S14_T_LIFT_HEIGHTS, distance);
        if (!object_contact_with_player(slot, LIFT_BLOCK_WIDTH, height)) {
            own->carrying = 0;
        } else {
            g.push_x = stage14_word(S14_T_LIFT_PUSHES, (unsigned)o->start_arg + (distance >= LIFT_FAR_HALF ? 2u : 0u));
            g.player_push |= LIFT_PUSH_BIT;
            if (own->carrying != 0) {
                g.player_push |= LIFT_SINK_BIT;
                g.push_y = (uint16_t)((g.push_y & 0x00FFu) | (uint16_t)(uint8_t)(own->height - height) << 8);
            }
            own->height = height;
            own->carrying = 1;
        }
    }
    (void)object_step_frames(slot, stage14_lift_list(o->start_arg));
}

/*
 * @routine 161F:1D4 LoadItemByArg161F
 * WHAT IT DOES: Kind $27. Its record; its hit box's byte takes $80 more (the carry out goes on into the turns below); its start argument
 * unpacked into a stage trigger's own state (kind $25's, stage 2's: count, number and angle): the number its low nibble with bit 4, the
 * angle and then the count two bits each by turns through the carry; it becomes kind $A5.
 * WAITS: no.
 */
void stage14_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage2Trigger *t = OBJECT_OWN(Stage2Trigger, o);
    unsigned bits;
    unsigned carry;
    uint8_t arg;

    (void)object_load_record(slot);
    carry = o->hitbox_on >= 0x80u ? 1u : 0u;
    o->hitbox_on = (uint8_t)(o->hitbox_on + 0x80u);
    arg = o->start_arg;
    t->number = (uint8_t)((arg & 0x0Fu) | 0x10u);
    bits = arg;
    for (unsigned turn = 0; turn < 3; turn++) {
        unsigned out = (bits >> 7) & 1u;

        bits = ((bits << 1) | carry) & 0xFFu;
        carry = out;
    }
    t->angle = (uint8_t)(bits & 0x03u);
    for (unsigned turn = 0; turn < 2; turn++) {
        unsigned out = (bits >> 7) & 1u;

        bits = ((bits << 1) | carry) & 0xFFu;
        carry = out;
    }
    t->count = (uint8_t)(bits & 0x03u);
    o->kind = 0xA5;
}

/*
 * @routine 161F:1BD RecordWhenRouted161F
 * WHAT IT DOES: Kind $28. State 0: its record. After that, once a way out is asked for (the route byte not 0): the stage's next section entry
 * is its start argument, its event is recorded and it goes.
 * WAITS: no.
 */
void stage14_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (g.exit_route == 0)
        return;
    g.section_entry = o->start_arg;
    (void)record_object_event(slot);
    object_clear(slot);
}

#define SCRIPT_CHANNEL 4u
#define SCRIPT_KIND 3
#define SCRIPT_BASE 0x03

/*
 * @routine 161F:203 ScriptByScroll161F
 * WHAT IT DOES: Kind $29. State 0: its record. After that, every frame: list channel 4 (kind 3) starts the list $03 plus the scroll's X low
 * byte over 8, low four bits.
 * WAITS: no.
 */
void stage14_kind_29(unsigned slot)
{
    if (g.objects[slot].state == 0) {
        (void)object_load_record(slot);
        return;
    }
    list_channel_start(SCRIPT_CHANNEL, SCRIPT_KIND, (uint8_t)(((scroll_low(g.scroll_x[0]) >> 3) & 0x0Fu) + SCRIPT_BASE));
}

/* Kind $2A's own state (kinds $2A and $AA): a ring of twelve links that swings; every link but the first follows the one before. */
typedef OBJECT_OWN_VIEW {
    uint8_t role;                       /* place 0 (work_d): 0 the head, 1 a link, 2 the last link (a block), 3 the one before it */
    uint8_t count;                      /* place 1 (work_e): the head's swing, counts every frame */
    uint8_t follows;                    /* place 2 (work_f): the slot of the link before it */
    uint8_t x_fraction;                 /* place 3 (work_g): its X's fraction before it moved */
    uint8_t x_low;                      /* place 4 (work_h): and its X's low byte */
    uint8_t kept_angle;                 /* place 5 (work_i): the angle it had before: its turn's */
    uint8_t unused_6;
    uint8_t angle;                      /* place 7 (work_k): the angle it moves along */
    uint8_t kept_vx_low;                /* place 8 (work_l): the speed it had before */
    uint8_t kept_vx_high;               /* place 9 (work_m) */
    uint8_t kept_vy_low;                /* place 10 (work_n) */
    uint8_t kept_vy_high;               /* place 11 (work_o) */
} Stage14RingOwn;
OBJECT_OWN_FITS(Stage14RingOwn);

#define RING_KIND 0xAA
#define RING_PIECES 11
#define RING_SHOW_FRAME 0x39
#define RING_FRAME 0x3A
#define RING_KEPT_VY_HIGH 0x0B
#define RING_KEPT_VX_HIGH 0xF5
#define RING_SWING_START 0x40
#define RING_FIRST_HEAD 0x18u
#define RING_OTHER_HEAD 0x24u
#define RING_LINK_ANGLE 0x5C
#define RING_SWING_SCALE 0x1E00u
#define RING_SPEED 0x0F00u
#define RING_ANGLE_CENTRE 0x40
#define RING_FRAME_ANGLE_BASE 0xE4
#define RING_BLOCK_WIDTH 0x17
#define RING_BLOCK_HEIGHT 0x16
#define RING_NEAR 6
#define RING_PUSH_BITS 0x11u

static Stage14RingOwn *ring_own(unsigned slot)
{
    return OBJECT_OWN(Stage14RingOwn, &g.objects[slot % OBJECT_SLOTS]);
}

/* @routine 161F:4C7 FrameByAngle161F: its frame $3A plus its angle (less $1C) over 8. */
static void ring_frame_by_angle(unsigned slot)
{
    g.objects[slot].frame = (uint8_t)((uint8_t)((uint8_t)(ring_own(slot)->angle + RING_FRAME_ANGLE_BASE) >> 3) + RING_FRAME);
}

/*
 * @routine 161F:409 StartRingByArg161F
 * @routine 161F:403 Frame39_161F
 * WHAT IT DOES: Kind $2A (and $AA), state 0. Its record. A link of role 2 shows frame $39; of role 3 nothing more. Any other: frame $3A,
 * its kept speed's high bytes $F5 and $0B; a link (role 1) is done. The head (role 0): its swing $40; its start argument names the slot of
 * the other head: if that is a ring link already the swing is its swing turned half a turn, else the other head is started in slot $24
 * (or $18 from slot $24), emptied first, its start argument this slot and its X screen one more (or less); then eleven links are started in
 * the slots after it (emptied first), each role 1, its angle kept $5C, following the slot before it; the tenth is role 3 and the eleventh
 * role 2.
 * WAITS: no.
 */
static void ring_start(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14RingOwn *own = ring_own(slot);
    const Object *other;

    (void)object_load_record(slot);
    if (own->role == 2) {
        o->frame = RING_SHOW_FRAME;
        return;
    }
    if (own->role == 3)
        return;
    o->frame = RING_FRAME;
    own->kept_vy_high = RING_KEPT_VY_HIGH;
    own->kept_vx_high = RING_KEPT_VX_HIGH;
    if (own->role != 0)
        return;
    own->count = RING_SWING_START;
    other = &g.objects[o->start_arg % OBJECT_SLOTS];
    if (other->kind == RING_KIND) {
        own->count = (uint8_t)(ring_own(o->start_arg)->count ^ 0x80u);
    } else {
        unsigned to = slot == RING_FIRST_HEAD ? RING_OTHER_HEAD : RING_FIRST_HEAD;
        Object *t = &g.objects[to];

        object_clear(to);
        object_start_at_place(RING_KIND, slot, to);
        t->start_arg = (uint8_t)slot;
        object_set_x_screen(t, (uint8_t)(object_x_screen(t) + (slot == RING_FIRST_HEAD ? 1 : -1)));
    }
    for (unsigned link = slot + 1u; link <= slot + RING_PIECES; link++) {
        object_clear(link);
        object_start_at_place(RING_KIND, slot, link);
        ring_own(link)->role = 1;
        ring_own(link)->kept_angle = RING_LINK_ANGLE;
        ring_own(link)->follows = (uint8_t)(link - 1u);
    }
    ring_own(slot + RING_PIECES - 1u)->role = 3;
    ring_own(slot + RING_PIECES)->role = 2;
}

/*
 * @routine 161F:49A SwingAngleBySine161F
 * WHAT IT DOES: The head. Its swing counts on; its angle is $40 plus $1E times the sine of the swing (rounded); it moves along that angle at
 * $0F00; its frame by the angle.
 * WAITS: no.
 */
static void ring_swing(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14RingOwn *own = ring_own(slot);
    uint32_t product;

    own->count++;
    product = scale_by_sine(own->count, RING_SWING_SCALE);
    own->angle = (uint8_t)(RING_ANGLE_CENTRE + (product >> 16) + ((product >> 15) & 1u));
    object_set_velocity_from_angle(o, own->angle, RING_SPEED);
    ring_frame_by_angle(slot);
}

/*
 * @routine 161F:4D7 FollowChainLink161F
 * WHAT IT DOES: Kind $2A (and $AA), states 1 to 6. The head swings. Any other link keeps its X; takes the speed and angle of the link it follows
 * and keeps those for the next frame, using the ones it kept the frame before; takes that link's place and moves by its speed. A link shows
 * its frame by its angle; the last link (role 2) takes its X move as its X speed and is a block $17 wide and ($16 plus the table at $D5B0
 * by the player's X distance less 6, to $F) high that he stands on, which pushes him by that move (his push has bits 0 and 4).
 * WAITS: no.
 */
static void ring_follow(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14RingOwn *own = ring_own(slot);
    const Object *before;
    uint8_t old_vx_low, old_vx_high, old_vy_low, old_vy_high, old_angle;
    unsigned reach;

    if (own->role == 0) {
        ring_swing(slot);
        return;
    }
    own->x_low = object_x_low(o);
    own->x_fraction = (uint8_t)o->x;
    before = &g.objects[own->follows % OBJECT_SLOTS];
    o->vx = before->vx;
    o->vy = before->vy;
    own->angle = ring_own(own->follows)->angle;
    old_vx_low = own->kept_vx_low;
    old_vx_high = own->kept_vx_high;
    old_vy_low = own->kept_vy_low;
    old_vy_high = own->kept_vy_high;
    old_angle = own->kept_angle;
    own->kept_vx_low = (uint8_t)o->vx;
    own->kept_vx_high = (uint8_t)((uint16_t)o->vx >> 8);
    own->kept_vy_low = (uint8_t)o->vy;
    own->kept_vy_high = (uint8_t)((uint16_t)o->vy >> 8);
    own->kept_angle = own->angle;
    o->vx = (int16_t)((uint16_t)old_vx_high << 8 | old_vx_low);
    o->vy = (int16_t)((uint16_t)old_vy_high << 8 | old_vy_low);
    own->angle = old_angle;
    object_copy_place(own->follows % OBJECT_SLOTS, slot);
    object_apply_velocity(slot);
    if (own->role > 2)
        return;
    if (own->role != 2) {
        ring_frame_by_angle(slot);
        return;
    }
    o->vx = (int16_t)((uint16_t)o->x - (uint16_t)((uint16_t)own->x_low << 8 | own->x_fraction));
    reach = object_distance_x(slot).distance;
    reach = reach < RING_NEAR ? 0u : reach - RING_NEAR;
    if (reach >= 0x10u)
        reach = 0x0Fu;
    if (!object_contact_with_player(slot, RING_BLOCK_WIDTH, (uint8_t)(stage14_byte(S14_T_CHAIN_HEIGHTS, reach) + RING_BLOCK_HEIGHT)))
        return;
    g.player_push |= RING_PUSH_BITS;
    g.push_x = (uint16_t)o->vx;
}

/*
 * @routine 161F:3E3 JumpByStateTable161F3E3 (the table at $D3F5: state 0 starts, states 1 to 6 follow)
 * WHAT IT DOES: Kind $2A (and $AA), a ring of twelve links that swings.
 * WAITS: no.
 */
void stage14_kind_2a(unsigned slot)
{
    unsigned state = g.objects[slot].state;

    if (state == 0)
        ring_start(slot);
    else if (state <= 6)
        ring_follow(slot);
}

#define CRUSH_WIDTH 0x11
#define CRUSH_HEIGHT 0x26
#define CRUSH_PUSH_BIT 0x20u
#define CRUSH_SIDE_BITS 0xF9u
#define CRUSH_PUSH_Y 0x0100u

/* Kind $41's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t height;                     /* place 0 (work_d): the height of its block */
    uint8_t pressed;                    /* place 1 (work_e): 1 while he stands on it */
} Stage14CrushOwn;
OBJECT_OWN_FITS(Stage14CrushOwn);

/*
 * @routine 161F:21E CrushingPlatform161F
 * WHAT IT DOES: Kind $41. State 0: its record, its block's height $26. After that: as a block $11 wide and that high, when the player stands on
 * it: it is pressed, his push has bit 5, and every other frame (by the wave counter) his Y push's high byte is 1 and its height goes down
 * one. When he does not: while it is above him his push loses its side bits; its height is $26 again and it is not pressed.
 * WAITS: no.
 */
void stage14_kind_41(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14CrushOwn *own = OBJECT_OWN(Stage14CrushOwn, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        own->height = CRUSH_HEIGHT;
        return;
    }
    if (object_contact_with_player(slot, CRUSH_WIDTH, own->height)) {
        own->pressed = 1;
        g.player_push |= CRUSH_PUSH_BIT;
        if ((g.wave_counter & 0x01u) != 0)
            return;
        g.push_y = (uint16_t)((g.push_y & 0x00FFu) | CRUSH_PUSH_Y);
        own->height--;
        return;
    }
    if ((object_side_of_player(slot) & 0x02u) != 0)
        g.player_push &= CRUSH_SIDE_BITS;
    own->height = CRUSH_HEIGHT;
    own->pressed = 0;
}

#define DOOR_HIT_MAX 0x03
#define DOOR_KIND_7 0x07
#define DOOR_KIND_7_SLOT 5u
#define DOOR_SOUND 0x85
#define DOOR_SUB_STEP 0x03
#define DOOR_WAIT 0x04
#define DOOR_EXIT_STEP 0x02
#define DOOR_ROUTE_ARRIVED 0x80
#define DOOR_WAIT_LAPS 0x04
#define DOOR_CHARACTER_BIT 0x08
#define DOOR_ARG_MASK 0x0F
#define DOOR_ARG_CHARACTER 0xC0

/* Kind $43's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames of its waits */
    uint8_t laps;                       /* place 1 (work_e): its waits counted */
    uint8_t struck;                     /* place 2 (work_f): 1 once kind 7 (the thrown item) caught it */
} Stage14DoorOwn;
OBJECT_OWN_FITS(Stage14DoorOwn);

/*
 * @routine 161F:5DE BreakableDoor161F
 * WHAT IT DOES: Kind $43, state 1. Until it has been struck (its place 2), it waits for a hit while the player's kind 7 is in slot 5; that
 * marks it caught and struck. Then, with the stage's doors not held and the player ready for a door: a hit of 1 or 2 asks for the way out its
 * start argument's low nibble plus 1 names, sub-step 3, sound $85, the next state, its count 0 and its wait 4.
 * WAITS: no.
 */
static void door_break(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14DoorOwn *own = OBJECT_OWN(Stage14DoorOwn, o);

    if (own->struck == 0) {
        if (o->hit_taken == 0)
            return;
        if (g.objects[DOOR_KIND_7_SLOT].kind != DOOR_KIND_7)
            return;
        g.kind7_caught = 1;
        own->struck++;
    }
    if (((g.stage_door_held ^ 1u) & g.door_ready) == 0)
        return;
    if (o->hit_taken == 0 || o->hit_taken >= DOOR_HIT_MAX)
        return;
    g.exit_route = (uint8_t)((o->start_arg & DOOR_ARG_MASK) + 1u);
    g.sub_step = DOOR_SUB_STEP;
    sound_play(DOOR_SOUND);
    o->state++;
    own->laps = 0;
    own->wait = DOOR_WAIT;
}

/*
 * @routine 161F:5C0 JumpByStateTable161F5C0 (the table at $D5D2: states 0 to 5)
 * @routine 161F:627 (state 2: the stage's exit step 2 on, the state goes on)
 * @routine 161F:631 (state 3: four waits of four frames; then the route byte's bit 7 and the state on)
 * @routine 161F:650 SetField8CFromArg161F
 * WHAT IT DOES: Kind $43, a door that breaks. State 0: its record. 1: it waits to be struck (door_break). 2: when the stage's exit step is 2 the
 * state goes on. 3: its wait counts down; at 0 its count goes on, and at 4 the state goes on and the route byte's bit 7 is set (the scroll
 * has arrived); else its wait is 4 again. 4: unless the route byte is negative: the state goes on, its wait 4; with the character number's
 * bit 3 set its start argument's high nibble becomes $C; the route byte is the start argument plus 1. 5: nothing.
 * WAITS: no.
 */
void stage14_kind_43(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14DoorOwn *own = OBJECT_OWN(Stage14DoorOwn, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        door_break(slot);
        break;
    case 2:
        if (g.exit_step == DOOR_EXIT_STEP)
            o->state++;
        break;
    case 3:
        if (--own->wait != 0)
            break;
        own->laps++;
        if (own->laps != DOOR_WAIT_LAPS) {
            own->wait = DOOR_WAIT;
            break;
        }
        o->state++;
        g.exit_route |= DOOR_ROUTE_ARRIVED;
        break;
    case 4:
        if ((g.exit_route & DOOR_ROUTE_ARRIVED) != 0)
            break;
        o->state++;
        own->wait = DOOR_WAIT;
        if ((g.progress_character & DOOR_CHARACTER_BIT) != 0)
            o->start_arg = (uint8_t)((o->start_arg & DOOR_ARG_MASK) | DOOR_ARG_CHARACTER);
        g.exit_route = (uint8_t)(o->start_arg + 1u);
        break;
    default:
        break;
    }
}

#define RISE_FRAME 0x44
#define RISE_SPRITE_SET 6

/*
 * @routine 161F:269 RiseWithRoute161F
 * WHAT IT DOES: Kind $44. State 0: its record, sprite set 6, frame $44. State 1: once a way out is asked for (the route byte not 0) the state
 * goes on. After that: its Y low byte goes down 2 a frame; it goes once that has bit 7 set.
 * WAITS: no.
 */
void stage14_kind_44(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = RISE_SPRITE_SET;
        o->frame = RISE_FRAME;
        return;
    }
    if (o->state == 1) {
        if (g.exit_route == 0)
            return;
        o->state++;
        return;
    }
    object_add_y_low(o, -1);
    object_add_y_low(o, -1);
    if ((object_y_low(o) & 0x80u) == 0)
        return;
    object_clear(slot);
}

/*
 * @routine 161F:292 StartOnly161F
 * WHAT IT DOES: Kind $46. State 0: its record. After that nothing.
 * WAITS: no.
 */
void stage14_kind_46(unsigned slot)
{
    if (g.objects[slot].state == 0)
        (void)object_load_record(slot);
}

#define EXIT_FRAME 0x37
#define EXIT_SPRITE_SET 6
#define EXIT_NEAR 0x78
#define EXIT_FADE 0x0C
#define EXIT_EVENT_BYTE 0x1Cu           /* the save's event byte $26EF: bits 0 to 2 cleared */
#define EXIT_EVENT_MASK 0xF8u
#define EXIT_MODE_DONE 0x02
#define EXIT_ENTRY_AFTER 0x08

/* Kind $54's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* place 0 (work_d): frames to the end, 2 a frame */
} Stage14ExitOwn;
OBJECT_OWN_FITS(Stage14ExitOwn);

/*
 * @routine 161F:675 ExitByDoor161F
 * WHAT IT DOES: Kind $54. State 0: its record, sprite set 6, frame $37. State 1: with the player under $78 away across, the CD fades (command
 * $0C) and the state goes on. After that: its count goes down by 2 a frame, and at 0 the save's event byte $1C loses bits 0 to 2, the mode is
 * asked to end the stage and the next screen is entry 8.
 * WAITS: no.
 */
void stage14_kind_54(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14ExitOwn *own = OBJECT_OWN(Stage14ExitOwn, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = EXIT_SPRITE_SET;
        o->frame = EXIT_FRAME;
        return;
    }
    if (o->state == 1) {
        if (object_distance_x(slot).distance >= EXIT_NEAR)
            return;
        music_fade(EXIT_FADE);
        o->state++;
        return;
    }
    own->count = (uint8_t)(own->count - 2u);
    if (own->count != 0)
        return;
    g.event_flags[EXIT_EVENT_BYTE] &= EXIT_EVENT_MASK;
    g.mode_events |= EXIT_MODE_DONE;
    g.entry_after_screen = EXIT_ENTRY_AFTER;
}

#define MIRROR_END 0x4Fu                /* one past the last slot the copies fill: slot $4E */
#define MIRROR_FIRST_COPY_FROM 0u
#define MIRROR_COPY_FROM_END 0x10u      /* slots 0 to $F */
#define MIRROR_HOLD 9
#define MIRROR_SPRITE_SET 8
#define MIRROR_SCROLL_SCREEN_A 0x04
#define MIRROR_SCROLL_SCREEN_B 0x00
#define MIRROR_WINDOW_SCREEN 0x01
#define MIRROR_WINDOW_FROM 0xA8
#define MIRROR_WINDOW_END 0xE8
#define MIRROR_MIN_Y 0x50
#define MIRROR_ATTR 0x10
#define MIRROR_FLIP 0x80
#define MIRROR_SHIFT_X 0x0008u
#define MIRROR_SHIFT_Y 0xFFFCu
#define MIRROR_KIND_A 0x01
#define MIRROR_KIND_B 0x07
#define MIRROR_KIND_C 0x0C
#define MIRROR_KIND_D 0x12

/* @routine 161F:3BB BlankFrameClearCarry161F: frame 0; false. */
static bool mirror_blank(unsigned slot)
{
    g.objects[slot].frame = 0;
    return false;
}

/* @routine 161F:3C0 IsCopiedSlot161F: slot 0 (the player), kinds 1 and 7, and, for a character other than the first, kinds $0C and $12. */
static bool mirror_copied(unsigned from)
{
    uint8_t kind;

    if (from == PLAYER_SLOT)
        return true;
    kind = g.objects[from].kind;
    if (kind == MIRROR_KIND_A || kind == MIRROR_KIND_B)
        return true;
    if (g.character == 0)
        return false;
    return kind == MIRROR_KIND_C || kind == MIRROR_KIND_D;
}

/*
 * @routine 161F:361 CopyPlaceFlipped161F
 * WHAT IT DOES: The copy takes the other's Y pixel; unless that is on the first screen from $50 down it is blanked; then the other's X pixel,
 * blanked unless that is on the first screen; then the other's attribute with bit 4, sprite flip $80 and the other's facing, moved 8 right
 * and 4 up. True when it is shown.
 * WAITS: no.
 */
static bool mirror_place(unsigned to, unsigned from)
{
    Object *t = &g.objects[to];
    const Object *f = &g.objects[from];

    object_set_px_y(t, object_px_y(f));
    if (object_y_screen(f) != 0 || object_y_low(t) < MIRROR_MIN_Y)
        return mirror_blank(to);
    object_set_px_x(t, object_px_x(f));
    if (object_x_screen(f) != 0)
        return mirror_blank(to);
    t->sprite_attr = (uint8_t)(f->sprite_attr | MIRROR_ATTR);
    t->sprite_flip = MIRROR_FLIP;
    t->facing_left = f->facing_left;
    object_set_px_x(t, (uint16_t)(object_px_x(t) + MIRROR_SHIFT_X));
    object_set_px_y(t, (uint16_t)(object_px_y(t) + MIRROR_SHIFT_Y));
    return true;
}

/*
 * @routine 161F:34B CopySlotSpriteFlipped161F
 * WHAT IT DOES: When the other slot is one that is copied: the copy's hit box off, the other's frame (a copy of frame 0 is blanked), its sprite
 * set and its place (mirror_place); else the copy is blanked. True when it is shown.
 * WAITS: no.
 */
static bool mirror_copy(unsigned to, unsigned from)
{
    Object *t = &g.objects[to];
    const Object *f = &g.objects[from];

    if (!mirror_copied(from))
        return mirror_blank(to);
    t->hitbox_on = 0;
    t->frame = f->frame;
    if (f->frame == 0)
        return mirror_blank(to);
    t->sprite_set = f->sprite_set;
    return mirror_place(to, from);
}

/*
 * @routine 161F:2E0 BlankFramesToEnd161F
 * WHAT IT DOES: Frame 0 in the slot and every slot after it to $4E.
 * WAITS: no.
 */
static void mirror_blank_to_end(unsigned from)
{
    for (unsigned s = from; s != MIRROR_END; s++)
        g.objects[s].frame = 0;
}

/*
 * @routine 161F:300 AnimateCopyOfPlayer161F
 * WHAT IT DOES: The slot after it takes the frame the table at $D33E gives by its animation step, sprite set 8; its timer counts down and at
 * 0 its step goes on and its timer is the table's hold (a hold of 0 starts again: timer 9, step 0); the slot after it is a flipped copy of
 * the player's place, facing the other way; the slots after that are blanked.
 * WAITS: no.
 */
static void mirror_animate(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *next = &g.objects[slot + 1u];
    unsigned entry = (uint8_t)(o->anim_step << 1);

    next->frame = stage14_byte(S14_T_COPY_STEPS, entry + 1u);
    next->sprite_set = MIRROR_SPRITE_SET;
    if (--o->anim_timer == 0) {
        uint8_t hold;

        o->anim_step++;
        hold = stage14_byte(S14_T_COPY_STEPS, (uint8_t)(o->anim_step << 1));
        o->anim_timer = hold;
        if (hold == 0) {
            o->anim_timer = MIRROR_HOLD;
            o->anim_step = 0;
        }
    }
    (void)mirror_place(slot + 1u, PLAYER_SLOT);
    next->facing_left ^= 1u;
    mirror_blank_to_end(slot + 2u);
}

/*
 * @routine 161F:29B CopySlotsFlipped161F
 * @routine 161F:2D5 ClearSlotsToEnd161F
 * @routine 161F:2EA ScrollInWindow161F
 * WHAT IT DOES: Kind $52, the mirror. State 0: its record, frame 0, its animation timer 9. After that: with the scroll on screen 0 or 4 it and
 * every slot after it to $4E are emptied; with the scroll on screen 1 with its X low byte from $A8 to $E7 the slot after it shows the
 * player's flipped copy, animated; else the slots after it, to $4E, take flipped copies of slots 0 to $F that are copied, the rest blanked.
 * WAITS: no.
 */
void stage14_kind_52(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t screen = g.x_hi_screen[0];
    unsigned to, from;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = 0;
        o->anim_timer = MIRROR_HOLD;
        return;
    }
    if (screen == MIRROR_SCROLL_SCREEN_A || screen == MIRROR_SCROLL_SCREEN_B) {
        for (unsigned s = slot; s != MIRROR_END; s++)
            object_clear(s);
        return;
    }
    if (screen == MIRROR_WINDOW_SCREEN && scroll_low(g.scroll_x[0]) >= MIRROR_WINDOW_FROM && scroll_low(g.scroll_x[0]) < MIRROR_WINDOW_END) {
        mirror_animate(slot);
        return;
    }
    to = slot + 1u;
    for (from = MIRROR_FIRST_COPY_FROM;;) {
        if (mirror_copy(to, from)) {
            to++;
            if (to == MIRROR_END)
                return;
        }
        from++;
        if (from == MIRROR_COPY_FROM_END) {
            mirror_blank_to_end(to);
            return;
        }
    }
}
