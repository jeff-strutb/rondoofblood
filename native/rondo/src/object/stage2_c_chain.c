/*
 * stage2_c_chain.c: stage 2's segmented creature and its shots (slice C: the record's stage02_objects_f.c, runs CF54 to
 * D453): the chain of eight segments in slots $10 to $17 (kind $35), the head's attacks and the segments' deaths, the
 * bouncing shot (kind $3A) and the wobbling shot (kind $3B).
 *
 * Slot $10 is the chain's first segment (it creates the rest) and slot $17 the last, the head, which attacks; each
 * segment places the next after it on its angle (ANGLE), swinging between $A0 and $F0 by a speed (chain_swing_speed).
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

/* A segment's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle_step_sum;             /* what the swing speed's fraction has added up to (its own sum, apart from the angle's) */
    uint8_t angle;                      /* the segment's angle on the creature */
    int16_t swing_speed;                /* 8.8 signed, in angle steps a frame; negative when swinging back */
    uint8_t head_list;                  /* the head's list number (0 to 2); the flying head's swing size */
    uint8_t remains_count;              /* pieces thrown so far */
} Stage2Segment;
OBJECT_OWN_FITS(Stage2Segment);
#define ANGLE(o) (OBJECT_OWN(Stage2Segment, o)->angle)
#define ANGLE_STEP_SUM(o) (OBJECT_OWN(Stage2Segment, o)->angle_step_sum)
#define HEAD_LIST(o) (OBJECT_OWN(Stage2Segment, o)->head_list)
#define REMAINS_COUNT(o) (OBJECT_OWN(Stage2Segment, o)->remains_count)
static inline int16_t chain_swing_speed(const Object *o) { return OBJECT_OWN(const Stage2Segment, o)->swing_speed; }
static inline void chain_set_swing_speed(Object *o, int16_t speed) { OBJECT_OWN(Stage2Segment, o)->swing_speed = speed; }
/* The wobbling shot's (kind $3B) own state. */
typedef OBJECT_OWN_VIEW {
    int16_t drift;                      /* its drift down, 8.8 signed, added to Y each frame */
    uint8_t flip;                       /* flips between $00 and $80 each frame */
    uint8_t wobble_angle;               /* the angle of its sine wobble */
} WobblingShot;
OBJECT_OWN_FITS(WobblingShot);
static inline int16_t shot_drift(const Object *o) { return OBJECT_OWN(const WobblingShot, o)->drift; }
static inline void shot_set_drift(Object *o, uint16_t drift) { OBJECT_OWN(WobblingShot, o)->drift = (int16_t)drift; }
#define SHOT_WOBBLE_ANGLE(o) (OBJECT_OWN(WobblingShot, o)->wobble_angle)
#define SHOT_FLIP(o) (OBJECT_OWN(WobblingShot, o)->flip)

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* The object's place as the map's point: the terrain bits (bits 0 and 1 of the tile's answer) there. */
static uint8_t terrain_bits(const Object *o)
{
    TerrainPoint point = stage_tile_read(object_px_x(o), object_px_y(o));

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
    uint8_t row = (uint8_t)(HEAD_LIST(&g.objects[slot]) << 1);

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

        chain_set_swing_speed(o, chain_swing_speed(o) >= 0 ? 0x01C0 : (int16_t)0xFE40);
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
    unsigned to;
    uint16_t above;

    if (found < 0)
        return;
    to = (unsigned)found;
    stage2_copy_facing(slot, to);
    if (stage2_place_ahead(slot, to, 0x0028) != 0)
        return;
    above = (uint16_t)(object_px_y(o) - 6u);
    object_set_px_y(&g.objects[to], above);
    if ((above >> 8) != 0)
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
    object_set_px_y(&g.objects[to], object_px_y(o));
    if (object_y_screen(o) != 0)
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
    unsigned to;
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
    /* the place of the table's point (two words) from the object's */
    object_set_px_x(piece, (uint16_t)(object_px_x(o) + (stage2_remains_place(row, 0) | stage2_remains_place(row, 1) << 8)));
    object_set_px_y(piece, (uint16_t)(object_px_y(o) + (stage2_remains_place(row, 2) | stage2_remains_place(row, 3) << 8)));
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
    uint16_t px_x, px_y;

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
    if (object_px_x(o) < 0x100)
        sound_play(stage2_segment_sound(index));
    px_x = object_px_x(o);
    px_y = object_px_y(o);
    object_clear(slot);
    object_set_px_x(o, px_x);
    object_set_px_y(o, px_y);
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
    uint8_t place;
    int16_t swing;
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
    next->vx = (int16_t)velocity.x;
    next->vy = (int16_t)velocity.y;
    /* the next segment is where this one is, the camera's movement (signed bytes of whole pixels) added; the fraction as this one's */
    next->x = (uint32_t)(uint16_t)(object_px_x(o) + (int16_t)(int8_t)g.speed_x[0]) << 8 | (o->x & 0xFFu);
    next->y = (uint32_t)(uint16_t)(object_px_y(o) + (int16_t)(int8_t)g.speed_y[0]) << 8 | (o->y & 0xFFu);
    swing = chain_swing_speed(o);
    falling = swing < 0;
    /* the speed's two halves are added to the angle's two bytes separately: the fraction's carry does not reach the angle */
    ANGLE_STEP_SUM(o) = (uint8_t)((uint8_t)swing + ANGLE_STEP_SUM(o));
    place = (uint8_t)((uint8_t)((uint16_t)swing >> 8) + ANGLE(o));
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
    chain_set_swing_speed(o, (int16_t)(0u - (uint16_t)swing));      /* the swing turns back */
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
            object_set_px_x(&g.objects[other], object_px_x(o));
            object_set_px_y(&g.objects[other], object_px_y(o));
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
    chain_set_swing_speed(o, 0x0100);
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
    g.objects[slot].vy = (int16_t)(g.objects[slot].vy + 0x18);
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
        o->vx = 0x0400;
        stage2_negate_speed_if_facing_left(slot);
        o->vy = 0;
        return;
    }
    if (o->state != 1) {
        falling_shot(slot);
        return;
    }
    if (terrain_bits(o) != 0) {                 /* @routine 051F:367 TerrainAtPlace051B */
        o->vx = -0x0100;
        stage2_negate_speed_if_facing_left(slot);
        o->vy = -0x0100;
        o->state++;
        return;
    }
    object_apply_velocity_x(slot);
    object_apply_velocity_y(slot);
    o->vy = (int16_t)(o->vy + 0x09);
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
    uint8_t row;
    uint32_t product;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_flip = 0x80;
        o->vx = 0x0100;
        stage2_negate_speed_if_facing_left(slot);
        row = (uint8_t)((slot & 0x03u) << 1);
        shot_set_drift(o, (uint16_t)(stage2_wobbling_drift(row, 0) | stage2_wobbling_drift(row, 1) << 8));    /* fraction, then whole part */
        SHOT_WOBBLE_ANGLE(o) = next_random(g.random);
        return;
    }
    (void)object_step_frames(slot, stage2_wobbling_list());
    object_apply_velocity_x(slot);
    o->y = (o->y + (uint32_t)(int32_t)shot_drift(o)) & OBJ_POS_MASK;    /* the drift down, sign extended to the position's 24 bits */
    object_apply_velocity_y(slot);
    product = scale_by_sine(SHOT_WOBBLE_ANGLE(o), 0x0030);
    o->vy = (int16_t)(product >> 8);
    object_apply_velocity_y(slot);
    SHOT_FLIP(o) = (uint8_t)(SHOT_FLIP(o) + 0x80u);
    SHOT_WOBBLE_ANGLE(o) = (uint8_t)(SHOT_WOBBLE_ANGLE(o) + 0x02u);
    if (terrain_bits(o) == 0) {
        stage2_clear_off_first_screen(slot);
        return;
    }
    object_clear(slot);
}
