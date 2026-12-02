/*
 * stage2_c_chain.c: stage 2's segmented creature and its shots (slice C: the record's stage02_objects_f.c, runs CF54 to
 * D453): the chain of eight segments in slots $10 to $17 (kind $35), the head's attacks and the segments' deaths, the
 * bouncing shot (kind $3A) and the wobbling shot (kind $3B).
 *
 * Slot $10 is the chain's first segment (it creates the rest) and slot $17 the last, the head, which attacks; each
 * segment places the next after it on its angle (work_e), swinging between $A0 and $F0 by a speed word (work_f, work_g).
 */
#include "audio/audio.h"
#include "data/stage2_c_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage2_c.h"
#include "player/player_terrain.h"

#define CHAIN_HEAD 0x10u                /* the chain's first and last segments' slots (the record's names) */
#define CHAIN_TAIL 0x17u
#define CHAIN_END 0x18u
#define FIND_FIRST 0x30u                /* FindFreeSlotFrom30: slots $30 to $3F */
#define FIND_END 0x40u
#define POOL_FIRST 0x19u                /* ThrowFromSlotPool's slots $19 to $28 */
#define POOL_END 0x29u
#define FLICKER 0x10u                   /* sprite attribute bit 4 */

#define ANGLE(o) ((o)->work_e)          /* piece_place: the segment's angle on the creature */
#define ANGLE_STEP_SUM(o) ((o)->work_d) /* piece_next: what the swing speed's high byte has added up to */
#define SWING_LO(o) ((o)->work_f)       /* swoop_speed_lo, swoop_speed_hi: the swing's speed word (bit 7 of the low byte: falling) */
#define SWING_HI(o) ((o)->work_g)
#define HEAD_LIST(o) ((o)->work_h)      /* fall_lo: the head's list number (0 to 2); the flying head's swing size */
#define REMAINS_COUNT(o) ((o)->work_i)  /* rain_count: pieces thrown so far */

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* A speed word plus a byte: the low byte added, the carry into the high byte. */
static void add_to_vy(Object *o, uint8_t add)
{
    unsigned sum = o->vy_lo + add;

    o->vy_lo = (uint8_t)sum;
    o->vy_hi = (uint8_t)(o->vy_hi + (sum > 0xFFu));
}

/* The object's place as the map's point: the terrain bits (bits 0 and 1 of the tile's answer) there. */
static uint8_t terrain_bits(const Object *o)
{
    TerrainPoint point = stage_tile_read((uint16_t)(o->x_hi << 8 | o->x_lo), (uint16_t)(o->y_hi << 8 | o->y_lo));

    return (uint8_t)(point.answer & 0x03u);
}

/*
 * @routine 051F:195 SetHeadHitBox051B
 * WHAT IT DOES: The head's hit box: half size $14 by $0C, offset $14, 0.
 * WAITS: no.
 */
static void set_head_hitbox(Object *o)
{
    o->hitbox_half_w = 0x14;
    o->hitbox_half_h = 0x0C;
    o->hitbox_dx = 0x14;
    o->hitbox_dy = 0x00;
}

/*
 * @routine 051F:1AA SetHeadHitBoxOpen051B
 * WHAT IT DOES: The head's open-mouth hit box: half size $14 by $14, offset $14, 0.
 * WAITS: no.
 */
static void set_head_hitbox_open(Object *o)
{
    o->hitbox_half_w = 0x14;
    o->hitbox_half_h = 0x14;
    o->hitbox_dx = 0x14;
    o->hitbox_dy = 0x00;
}

/*
 * @routine 051F:0F2 StepHeadList051B
 * WHAT IT DOES: Steps the list the head's list number picks from the head's lists (a word each by the number doubled in a
 * byte).
 * WAITS: no.
 */
static FrameStep step_head_list(unsigned slot)
{
    uint8_t row = (uint8_t)(g.objects[slot].work_h << 1);

    return object_step_frames(slot, stage2_head_list(row));
}

/*
 * @routine 051F:105 SpeedSwings051B
 * WHAT IT DOES: Gives slots $10 to $17 a new swing speed: $01C0 for those swinging forward, $FE40 for those swinging back.
 * WAITS: no.
 */
static void speed_swings(void)
{
    for (unsigned segment = CHAIN_HEAD; segment < CHAIN_END; segment++) {
        Object *o = &g.objects[segment];

        if ((SWING_LO(o) & 0x80u) == 0) {
            SWING_HI(o) = 0xC0;
            SWING_LO(o) = 0x01;
        } else {
            SWING_HI(o) = 0x40;
            SWING_LO(o) = 0xFE;
        }
    }
}

/*
 * @routine 051F:12A ThrowFromMouth051B
 * WHAT IT DOES: Starts a kind $3A object $28 ahead and 6 above, in a free slot from $30 on screen.
 * WAITS: no.
 */
static void throw_from_mouth(unsigned slot)
{
    const Object *o = &g.objects[slot];
    int found = object_find_free(FIND_FIRST, FIND_END);
    unsigned to, low;
    uint8_t high;

    if (found < 0)
        return;
    to = (unsigned)found;
    stage2_copy_facing(slot, to);
    if (stage2_place_ahead(slot, to, 0x0028) != 0)
        return;
    low = o->y_lo + 0xFAu;
    g.objects[to].y_lo = (uint8_t)low;
    high = (uint8_t)(o->y_hi + 0xFFu + (low > 0xFFu));
    g.objects[to].y_hi = high;
    if (high != 0)
        return;
    g.objects[to].kind = 0x3A;
}

/*
 * @routine 051F:158 ThrowFromSlotPool051B
 * WHAT IT DOES: Takes the first empty slot of $19 to $28, clears it and starts a kind $3B object $0C ahead, on screen.
 * WAITS: no.
 */
static void throw_from_slot_pool(unsigned slot)
{
    const Object *o = &g.objects[slot];
    unsigned to;

    for (to = POOL_FIRST; to < POOL_END; to++)
        if (g.objects[to].kind == 0)
            break;
    if (to == POOL_END)
        return;
    object_clear(to);
    stage2_copy_facing(slot, to);
    if (stage2_place_ahead(slot, to, 0x000C) != 0)
        return;
    g.objects[to].y_lo = o->y_lo;
    g.objects[to].y_hi = o->y_hi;
    if (o->y_hi != 0)
        return;
    g.objects[to].kind = 0x3B;
}

/*
 * @routine 051F:0A8 HeadAttacks051B
 * WHAT IT DOES: The head. Substate 0: its box and list; when the list ends throws from the mouth; under 8 health moves on with
 * list 1. Substate 1: steps that list and turns the swings about. Substate 2: its wider box and list, throwing again from
 * the pool when the animation timer is 7.
 * WAITS: no.
 */
static void head_attacks(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->substate == 0) {
        set_head_hitbox(o);
        if (step_head_list(slot) == FRAME_LIST_ENDED)
            throw_from_mouth(slot);
        if (o->health >= 0x08)
            return;
        HEAD_LIST(o)++;
        restart_animation(o);
        o->substate++;
        return;
    }
    if (o->substate == 1) {
        if (step_head_list(slot) != FRAME_LIST_ENDED)
            return;
        HEAD_LIST(o)++;
        restart_animation(o);
        speed_swings();
        o->substate++;
        return;
    }
    set_head_hitbox_open(o);
    (void)step_head_list(slot);
    if (o->anim_timer == 0x07)
        throw_from_slot_pool(slot);
}

/*
 * @routine 051F:239 ThrowRemains051B
 * WHAT IT DOES: Every fourth frame starts a kind $9E piece at one of eight places around it, sound $15; after eight, clears
 * itself.
 * WAITS: no.
 */
static void throw_remains(unsigned slot)
{
    Object *o = &g.objects[slot];
    int found;
    unsigned to, low;
    uint8_t row;
    Object *piece;

    if (REMAINS_COUNT(o) == 0x08) {
        object_clear(slot);
        return;
    }
    if ((g.wave_counter & 0x03u) != 0)
        return;
    found = object_find_free(FIND_FIRST, FIND_END);
    if (found < 0)
        return;
    to = (unsigned)found;
    piece = &g.objects[to];
    piece->kind = 0x9E;
    piece->sprite_flip = 0x80;
    row = (uint8_t)(REMAINS_COUNT(o) << 2);
    piece->x_lo = stage2_remains_place(row, 0);
    piece->x_hi = stage2_remains_place(row, 1);
    piece->y_lo = stage2_remains_place(row, 2);
    piece->y_hi = stage2_remains_place(row, 3);
    low = o->x_lo + piece->x_lo;
    piece->x_lo = (uint8_t)low;
    piece->x_hi = (uint8_t)(o->x_hi + piece->x_hi + (low > 0xFFu));
    low = o->y_lo + piece->y_lo;
    piece->y_lo = (uint8_t)low;
    piece->y_hi = (uint8_t)(o->y_hi + piece->y_hi + (low > 0xFFu));
    sound_play(0x15);
    REMAINS_COUNT(o)++;
}

/*
 * @routine 051F:1BF SegmentDies051B
 * WHAT IT DOES: Substate 0: no hit box or loop flag bit 0, a wait by segment, attribute bit 4. Then, the wait over, slot $10
 * throws the pieces; another (on screen with its sound) is cleared but for its place and becomes the segment's debris kind.
 * WAITS: no.
 */
static void segment_dies(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t index = (uint8_t)(slot - CHAIN_HEAD);
    uint8_t x_lo, x_hi, y_lo, y_hi;

    if (o->substate == 0) {
        o->hitbox_on = 0;
        o->loop_flags = (uint8_t)(o->loop_flags & 0xFE);
        o->anim_timer = stage2_segment_wait(index);
        o->sprite_attr |= FLICKER;
        o->substate++;
        return;
    }
    if (o->anim_timer != 0 && --o->anim_timer != 0)
        return;
    if (slot == CHAIN_HEAD) {
        throw_remains(slot);
        return;
    }
    if (o->x_hi == 0)
        sound_play(stage2_segment_sound(index));
    x_lo = o->x_lo;
    x_hi = o->x_hi;
    y_lo = o->y_lo;
    y_hi = o->y_hi;
    object_clear(slot);
    o->y_hi = y_hi;
    o->y_lo = y_lo;
    o->x_hi = x_hi;
    o->x_lo = x_lo;
    o->kind = stage2_segment_kind(index);
    o->sprite_flip = 0x80;
}

/*
 * @routine 051E:7E6 SegmentChainFollow051B
 * WHAT IT DOES: State 1: the last segment runs the head's moves. Every segment moves, then places the next segment at the
 * cosine and sine of its angle from it, less the camera's movement, and swings its angle between $A0 and $F0 either way.
 * Later states go to the segment's death.
 * WAITS: no.
 */
static void segment_follow(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *next = &g.objects[slot + 1u];
    AngleVelocity velocity;
    uint8_t scroll_x_sign = 0, scroll_y_sign = 0, place;
    unsigned sum;
    bool falling;

    if (o->state != 1) {
        segment_dies(slot);
        return;
    }
    if (slot == CHAIN_TAIL)
        head_attacks(slot);
    stage2_negate_speed_if_facing_left(slot);
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
    velocity = velocity_from_angle(ANGLE(o), 0x0800);          /* the next segment's speed, from this one's angle */
    next->vx_hi = (uint8_t)(velocity.x >> 8);
    next->vx_lo = (uint8_t)velocity.x;
    next->vy_hi = (uint8_t)(velocity.y >> 8);
    next->vy_lo = (uint8_t)velocity.y;
    if (g.speed_x[0] & 0x80u)
        scroll_x_sign = 0xFF;
    if (g.speed_y[0] & 0x80u)
        scroll_y_sign = 0xFF;
    next->x_frac = o->x_frac;
    sum = o->x_lo + g.speed_x[0];
    next->x_lo = (uint8_t)sum;
    next->x_hi = (uint8_t)(o->x_hi + scroll_x_sign + (sum > 0xFFu));
    next->y_frac = o->y_frac;
    sum = o->y_lo + g.speed_y[0];
    next->y_lo = (uint8_t)sum;
    next->y_hi = (uint8_t)(o->y_hi + scroll_y_sign + (sum > 0xFFu));
    falling = (SWING_LO(o) & 0x80u) != 0;
    ANGLE_STEP_SUM(o) = (uint8_t)(SWING_HI(o) + ANGLE_STEP_SUM(o));
    place = (uint8_t)(SWING_LO(o) + ANGLE(o));
    ANGLE(o) = place;
    if (!falling) {
        if (place < 0xF0)
            return;
        place = 0xF0;
    } else {
        if (place >= 0xA0)
            return;
        place = 0xA0;
    }
    ANGLE(o) = place;
    ANGLE_STEP_SUM(o) = 0;
    SWING_LO(o) = (uint8_t)~SWING_LO(o);
    SWING_HI(o) = (uint8_t)(~SWING_HI(o) + 1u);
    if (SWING_HI(o) == 0)
        SWING_LO(o)++;
}

/*
 * @routine 051E:754 SetUpSegmentChain051B
 * WHAT IT DOES: The eight segments in slots $10 to $17. First checks for the hit that starts them; in state 0, slot $10
 * copies itself as kind $35 into slots $11 to $17, each loads its record, takes (slot $10) its hit box, flip, facing, angle
 * and frame; slot $17 gets $10 health. Later states run the chain's follow.
 * WAITS: no.
 */
void stage2_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t index;

    stage2_start_eight_state2_when_hit(slot);
    if (o->state != 0) {
        segment_follow(slot);
        return;
    }
    if (slot == CHAIN_HEAD) {
        g.raster_stage = 0x03;
        for (unsigned other = slot + 1u; other <= CHAIN_TAIL; other++) {
            object_clear(other);
            g.objects[other].kind = 0x35;
            g.objects[other].x_lo = o->x_lo;
            g.objects[other].x_hi = o->x_hi;
            g.objects[other].y_lo = o->y_lo;
            g.objects[other].y_hi = o->y_hi;
        }
    }
    (void)object_load_record(slot);
    if (slot == CHAIN_HEAD) {
        o->hitbox_half_w = 0x10;
        o->hitbox_half_h = 0x16;
        o->hitbox_dy = 0x10;                    /* the original stored $EC and then $10 here: the second is what stays */
    }
    o->sprite_flip = 0x80;
    stage2_face_player_by_place(slot);
    index = (uint8_t)(slot - CHAIN_HEAD);
    ANGLE(o) = stage2_chain_piece(index);
    SWING_HI(o) = 0x00;
    SWING_LO(o) = 0x01;
    o->frame = stage2_chain_frame(index);
    if (slot == CHAIN_TAIL)
        o->health = 0x10;
}

/*
 * @routine 051F:34E FallingShot051B
 * WHAT IT DOES: Moves, falls by $18 and is cleared off the first screen.
 * WAITS: no.
 */
static void falling_shot(unsigned slot)
{
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
    add_to_vy(&g.objects[slot], 0x18);
    stage2_clear_off_first_screen(slot);
}

/*
 * @routine 051F:2DE BouncingShot051B
 * WHAT IT DOES: State 0 loads it flying at 4 the facing way. State 1, at terrain, turns it to rise away slowly; else it flies
 * falling by 9 and is cleared off the first screen. Later it falls by $18.
 * WAITS: no.
 */
void stage2_kind_3a(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_flip = 0x80;
        o->frame = 0x19;
        o->vx_lo = 0x00;
        o->vx_hi = 0x04;
        stage2_negate_speed_if_facing_left(slot);
        o->vy_lo = 0x00;
        o->vy_hi = 0x00;
        return;
    }
    if (o->state != 1) {
        falling_shot(slot);
        return;
    }
    if (terrain_bits(o) != 0) {                 /* @routine 051F:367 TerrainAtPlace051B */
        o->vx_lo = 0x00;
        o->vx_hi = 0xFF;
        stage2_negate_speed_if_facing_left(slot);
        o->vy_lo = 0x00;
        o->vy_hi = 0xFF;
        o->state++;
        return;
    }
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
    add_to_vy(o, 0x09);
    stage2_clear_off_first_screen(slot);
}

/*
 * @routine 051F:38E WobblingShot051B
 * WHAT IT DOES: A shot at 1 the facing way, drifting up or down by slot and wobbling on a sine; cleared at terrain or off
 * screen.
 * WAITS: no.
 */
void stage2_kind_3b(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned sum;
    uint8_t row, sign;
    uint32_t product;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_flip = 0x80;
        o->vx_lo = 0x00;
        o->vx_hi = 0x01;
        stage2_negate_speed_if_facing_left(slot);
        row = (uint8_t)((slot & 0x03u) << 1);
        ANGLE_STEP_SUM(o) = stage2_wobbling_drift(row, 0);      /* piece_next: the drift's fraction */
        ANGLE(o) = stage2_wobbling_drift(row, 1);               /* piece_place: its whole part */
        SWING_HI(o) = next_random(g.random);
        return;
    }
    (void)object_step_frames(slot, stage2_wobbling_list());
    object_apply_velocity_x(slot);
    sign = (ANGLE(o) & 0x80u) ? 0xFF : 0x00;
    sum = o->y_frac + ANGLE_STEP_SUM(o);
    o->y_frac = (uint8_t)sum;
    sum = o->y_lo + ANGLE(o) + (sum > 0xFFu);
    o->y_lo = (uint8_t)sum;
    o->y_hi = (uint8_t)(sign + o->y_hi + (sum > 0xFFu));
    object_apply_velocity_y(slot);
    product = scale_by_sine(SWING_HI(o), 0x0030);
    o->vy_hi = (uint8_t)(product >> 16);
    o->vy_lo = (uint8_t)(product >> 8);
    object_apply_velocity_y(slot);
    SWING_LO(o) = (uint8_t)(SWING_LO(o) + 0x80u);
    SWING_HI(o) = (uint8_t)(SWING_HI(o) + 0x02u);
    if (terrain_bits(o) == 0) {
        stage2_clear_off_first_screen(slot);
        return;
    }
    object_clear(slot);
}
