/*
 * stage4_s4_chain.c: kind $39's chain (the record's stage_unreached_c.c, 07DF:549 to 07DF:711, runs D549 to D845): a row of kind $39
 * objects the stage sets up from the first one, which swing about each other on angles and shake the anchors.
 *
 * The kind's own bytes are named by use below.
 */
#include "data/stage4_s4_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage4_s4.h"
#include "object/terrain_grid.h"
#include "video/video.h"

#define KIND_CHAIN 0x39u

/* A chain link's own state (kind $39). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t radius;                     /* the whole pixels it swings out from its pivot */
    uint8_t angle;                      /* the angle it swings at */
    uint8_t pivot;                      /* the slot it swings about */
    uint8_t count;                      /* frames of the delay before it swings, or of the shake, counted down */
    uint8_t way;                        /* its way: 0 anchor, 1 still, 2 second link, 3 end, 4 the tail */
    uint8_t last;                       /* the anchor's: the slot of the last link */
    uint8_t frame;                      /* the end's: its frame count, raised at every sixteenth angle */
    uint8_t base_y;                     /* from the swing on: the Y within the screen kept (state 4 puts its place within the screen back, less the shake) */
} Stage4ChainLink;
OBJECT_OWN_FITS(Stage4ChainLink);
#define CHAIN_RADIUS(o) (OBJECT_OWN(Stage4ChainLink, o)->radius)
#define CHAIN_ANGLE(o) (OBJECT_OWN(Stage4ChainLink, o)->angle)
#define CHAIN_PIVOT(o) (OBJECT_OWN(Stage4ChainLink, o)->pivot)
#define CHAIN_COUNT(o) (OBJECT_OWN(Stage4ChainLink, o)->count)
#define CHAIN_WAY(o) (OBJECT_OWN(Stage4ChainLink, o)->way)
#define CHAIN_LAST(o) (OBJECT_OWN(Stage4ChainLink, o)->last)
#define CHAIN_FRAME(o) (OBJECT_OWN(Stage4ChainLink, o)->frame)

/* From the swing on, a link keeps its Y within the screen (state 4 puts its place within the screen back from it, less the shake). The original kept the
   Y's low byte in the Y speed's high byte, which nothing else reads: the speed is set whole from an angle (set_velocity_from_angle)
   or to 0 before it is next used, and the object loop and this kind's other states read no Y speed of it. Here it is the link's own
   field. */
static inline uint8_t object_chain_base_y(const Object *o) { return OBJECT_OWN(const Stage4ChainLink, o)->base_y; }
static inline void object_set_chain_base_y(Object *o, uint8_t y) { OBJECT_OWN(Stage4ChainLink, o)->base_y = y; }

/* A speed of `pixels` whole pixels a frame (8.8). */
static inline uint16_t whole_pixels_speed(uint8_t pixels) { return (uint16_t)(pixels * 0x100u); }

#define SLOT_BOX 0x2Cu                  /* the chain's slots: $2C, then $2D to $3E, then the nine above the first */
#define SLOT_FIRST_OF_EIGHTEEN 0x2Du
#define SLOT_TAIL_START 0x36u
#define SLOT_ROPE 0x50u
#define SLOT_ANCHOR_A 0x4Cu
#define SLOT_ANCHOR_B 0x51u
#define LINKS_UP 9u
#define LINKS_MORE 18u
#define LINK_STEP 0x10u
#define SCROLL_BAND_Y 3u                /* the scroll entry the sag and shake use */
#define SCROLL_DOOR_X 0x06B0u
#define SLOT_FIRST_SCAN 0x10u
#define SLOT_END_SCAN 0x58u
#define KIND_THROWER 0x25u
#define STRIP_WORDS 16u
#define STRIP_COLUMN 44                 /* the two strips' first map places in the 64 wide map: (44, 24) and (44, 25) */
#define STRIP_ROW_A 24
#define STRIP_ROW_B 25
#define STRIP_HIGH 0x73u

/*
 * @routine 07DF:549 LeaveWhenClearedAtEnd07DF
 * WHAT IT DOES: With the door ready, the camera past $06B0 and no object of kind $25 in slots $10-$57: sub-step 3, attack flags 2, and
 * on.
 * WAITS: no.
 */
void stage4_chain_leave_when_cleared(unsigned slot)
{
    if (g.door_ready == 0)
        return;
    if (scroll_px(g.scroll_x[0]) < SCROLL_DOOR_X)
        return;
    for (unsigned other = SLOT_FIRST_SCAN; other < SLOT_END_SCAN; other++)
        if (g.objects[other].kind == KIND_THROWER)
            return;
    g.sub_step = 0x03;
    g.hit_attack_flags = 0x02;
    g.objects[slot].state++;
}

/* @routine 07DF:6CC LoadRecordInSlotY07DF plus ClearObjectInY, StartObjectAtPlace: a fresh kind $39 object in `other`, where `slot` is,
   its record loaded. */
static Object *new_link(unsigned slot, unsigned other)
{
    object_clear(other);
    object_start_at_place(KIND_CHAIN, slot, other);
    (void)object_load_record(other);
    return &g.objects[other];
}

/*
 * @routine 07DF:579 SetUpSlotChain07DF
 * WHAT IT DOES: State 2 of kind $39's first object. Clears the attack flags, steps the state on and starts kind $39 objects: nine in the
 * slots above its own, each $10 pixels higher than the one before and a pixel right, each naming the slot before it as its pivot
 * (the ninth takes frame 2); one in slot $2C naming the ninth; then eighteen in slots $2D to $3E, naming the slots a table gives.
 * Then sets the radius $0A in slots $36 and $2D and clears the object's frame.
 * WAITS: no.
 */
void stage4_chain_set_up(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned other = slot + 1u;
    uint16_t y = object_px_y(o);

    g.hit_attack_flags = 0;
    o->state++;
    CHAIN_RADIUS(o) = 0;
    CHAIN_WAY(o) = 0;
    CHAIN_ANGLE(o) = 0xC0;
    CHAIN_COUNT(o) = 0xA0;
    CHAIN_PIVOT(o) = (uint8_t)slot;
    for (unsigned n = 0; n < LINKS_UP; n++, other++) {
        Object *link = new_link(slot, other);

        CHAIN_PIVOT(link) = (uint8_t)(other - 1u);
        CHAIN_RADIUS(link) = 0x10;
        CHAIN_ANGLE(link) = 0xC0;
        CHAIN_COUNT(link) = 0xA0;
        link->state = o->state;
        y = (uint16_t)(y - LINK_STEP);
        object_set_px_y(link, y);
        object_add_px_x_in_screen(link, 1);     /* a pixel right: the screen stays */
        link->frame = 0x01;
    }
    other--;
    g.objects[other].frame = 0x02;
    CHAIN_LAST(o) = (uint8_t)other;
    {
        Object *box = &g.objects[SLOT_BOX];

        object_clear(SLOT_BOX);
        CHAIN_PIVOT(box) = CHAIN_LAST(o);
        object_start_at_place(KIND_CHAIN, slot, SLOT_BOX);
        (void)object_load_record(SLOT_BOX);
        CHAIN_RADIUS(box) = 0x0A;
        CHAIN_COUNT(box) = 0xA0;
        box->state = o->state;
        box->frame = 0x14;
        CHAIN_WAY(box) = 0x02;
    }
    for (other = SLOT_FIRST_OF_EIGHTEEN; other < SLOT_FIRST_OF_EIGHTEEN + LINKS_MORE; other++) {
        Object *link = &g.objects[other];

        object_clear(other);
        object_start_at_place(KIND_CHAIN, slot, other);
        (void)object_load_record(other);
        CHAIN_PIVOT(link) = stage4_chain_slot_value((uint8_t)other);
        CHAIN_RADIUS(link) = 0x14;
        CHAIN_ANGLE(link) = 0x00;
        CHAIN_COUNT(link) = 0xA0;
        link->state = o->state;
        CHAIN_FRAME(link) = other < SLOT_TAIL_START ? 0x09 : 0x05;
        CHAIN_WAY(link) = 0x03;
    }
    CHAIN_RADIUS(&g.objects[SLOT_TAIL_START]) = 0x0A;
    CHAIN_RADIUS(&g.objects[SLOT_FIRST_OF_EIGHTEEN]) = 0x0A;
    o->frame = 0;
}

/*
 * @routine 07DF:6D6 StartAheadOfSlot07DF
 * WHAT IT DOES: Starts a kind $39 object in the slot before the object's, $18 left and $30 above it and a screen back, its record loaded,
 * its count 0, the object's state, frame $15 and way 4.
 * WAITS: no.
 */
static void start_ahead_of_slot(unsigned slot)
{
    const Object *o = &g.objects[slot];
    Object *ahead = new_link(slot, slot - 1u);

    object_add_px_x_in_screen(ahead, -0x18);            /* the place within the screen $18 less, no borrow into the screen */
    object_set_x_screen(ahead, (uint8_t)(object_x_screen(ahead) - 1u));      /* and the screen one less */
    object_add_px_y_in_screen(ahead, -0x30);            /* $30 less, no borrow either */
    CHAIN_COUNT(ahead) = 0x00;
    ahead->state = o->state;
    ahead->frame = 0x15;
    CHAIN_WAY(ahead) = 0x04;
}

/* The chain's last screen draw: two strips of sixteen map entries. */
static void draw_strips(void)
{
    npce_map_entry entries[2 * STRIP_WORDS];

    for (unsigned i = 0; i < 2 * STRIP_WORDS; i++)
        entries[i] = map_entry_of(STRIP_HIGH, stage4_chain_tile((uint8_t)i));
    map_put_row(STRIP_COLUMN, STRIP_ROW_A, entries, STRIP_WORDS);
    map_put_row(STRIP_COLUMN, STRIP_ROW_B, entries + STRIP_WORDS, STRIP_WORDS);
    {
        MapPlace a = { STRIP_COLUMN, STRIP_ROW_A }, b = { STRIP_COLUMN, STRIP_ROW_B };
        uint8_t kinds[2 * STRIP_WORDS];

        for (unsigned i = 0; i < 2 * STRIP_WORDS; i++)
            kinds[i] = stage4_chain_kind((uint8_t)i);
        terrain_cells(a, kinds, STRIP_WORDS);
        terrain_cells(b, kinds + STRIP_WORDS, STRIP_WORDS);
    }
}

/* Slot $50's start when the end of the chain swings out: a kind $39 object at the box's place. */
static void start_rope(unsigned slot)
{
    Object *rope = new_link(SLOT_BOX, SLOT_ROPE);

    rope->state = g.objects[slot].state;
    rope->frame = 0x17;
    CHAIN_WAY(rope) = 0x03;
    object_set_chain_base_y(rope, object_px_y_in_screen(rope));
}

/*
 * @routine 07DF:711 SwingSlotChain07DF
 * WHAT IT DOES: State 3, by CHAIN_WAY. 1 does nothing. With CHAIN_COUNT not 0, counts it down and at 0, in the slot CHAIN_PIVOT names, runs
 * StartAheadOfSlot07DF. Otherwise 4 adds 4 to the angle and moves $40/256 along it, then moves again with an X speed of $0090
 * only. Any other swings about the slot CHAIN_PIVOT names: with way 2 it first sets the angle $E0; it puts itself at that slot's place
 * and moves by CHAIN_RADIUS whole pixels at the angle, keeps its Y low byte (object_chain_base_y) and counts the angle down; on reaching
 * $7F it steps the state on, and with way 0 clears the frame and, in the slot CHAIN_PIVOT names, clears the frames of slots $2C to
 * $30 and $36 to $39, sets the count $18, keeps the Y low bytes of slots $4C and $51 and writes two strips of 16 tile map words. With
 * way 3 it moves at half the angle; at the angle $C0 or $40 it steps the state on and, in slot $36, starts the object in slot $50,
 * and at another angle that is a multiple of 16, not 0, raises CHAIN_FRAME; its frame is CHAIN_FRAME on the first screen, else 0.
 * WAITS: no.
 */
void stage4_chain_swing(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t mode = CHAIN_WAY(o);
    uint8_t angle;

    if (mode == 0x01)
        return;
    if (CHAIN_COUNT(o) != 0) {
        if (--CHAIN_COUNT(o) != 0)
            return;
        if (slot == CHAIN_PIVOT(o))
            start_ahead_of_slot(slot);
        return;
    }
    if (mode == 0x04) {
        CHAIN_ANGLE(o) = (uint8_t)(CHAIN_ANGLE(o) + 0x04u);
        object_set_velocity_from_angle(o, CHAIN_ANGLE(o), 0x0040);
        object_apply_velocity(slot);
        o->vx = 0x0090;
        o->vy = 0;
        object_apply_velocity(slot);
        return;
    }
    if (mode == 0x02)
        CHAIN_ANGLE(o) = 0xE0;
    angle = CHAIN_ANGLE(o);
    if (mode == 0x03) {
        if (angle == 0xC0 || angle == 0x40) {
            o->state++;
            if (slot == SLOT_TAIL_START)
                start_rope(slot);
        } else if (angle != 0 && (angle & 0x0Fu) == 0) {
            CHAIN_FRAME(o)++;
        }
        o->frame = 0;
        if (object_px_x(o) < 0x100)
            o->frame = CHAIN_FRAME(o);
        angle = (uint8_t)((int8_t)CHAIN_ANGLE(o) >> 1);     /* half the angle, its sign kept */
    }
    object_set_velocity_from_angle(o, angle, whole_pixels_speed(CHAIN_RADIUS(o)));
    object_copy_place(CHAIN_PIVOT(o), slot);
    object_apply_velocity(slot);
    object_set_chain_base_y(o, object_px_y_in_screen(o));
    CHAIN_ANGLE(o)--;
    if (CHAIN_ANGLE(o) != 0x7F)
        return;
    o->state++;
    if (CHAIN_WAY(o) != 0)
        return;
    o->frame = 0;
    if (slot != CHAIN_PIVOT(o))
        return;
    for (unsigned tile = 0; tile < 4; tile++) {
        g.objects[SLOT_FIRST_OF_EIGHTEEN + tile].frame = 0;
        g.objects[SLOT_TAIL_START + tile].frame = 0;
    }
    g.objects[SLOT_BOX].frame = 0;
    CHAIN_COUNT(o) = 0x18;
    object_set_chain_base_y(&g.objects[SLOT_ANCHOR_A], object_px_y_in_screen(&g.objects[SLOT_ANCHOR_A]));
    object_set_chain_base_y(&g.objects[SLOT_ANCHOR_B], object_px_y_in_screen(&g.objects[SLOT_ANCHOR_B]));
    draw_strips();
}

/*
 * @routine 07DF:671 ShakeAnchorOrSag07DF
 * WHAT IT DOES: State 4. With way 3 puts the Y low byte at the kept Y low byte less the scroll's Y entry 3. Otherwise, only in the
 * slot CHAIN_PIVOT names and while CHAIN_COUNT is not 0, counts it down and sets scroll entry 3 to a random 0 to 7 (to 1 on the last
 * count), then sets the Y low bytes of slots $51, 0 and $4C by that amount (half of it for $4C).
 * WAITS: no.
 */
void stage4_chain_shake(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t shake;
    Object *anchor_a = &g.objects[SLOT_ANCHOR_A], *anchor_b = &g.objects[SLOT_ANCHOR_B];

    if (CHAIN_WAY(o) == 0x03) {
        object_set_px_y_in_screen(o, (uint8_t)(object_chain_base_y(o) - scroll_px_in_screen(g.scroll_y[SCROLL_BAND_Y])));
        return;
    }
    if (slot != CHAIN_PIVOT(o))
        return;
    shake = CHAIN_COUNT(o);
    if (shake == 0)
        return;
    if (--CHAIN_COUNT(o) != 0)
        shake = next_random(&g.random) & 0x07u;
    g.scroll_y[SCROLL_BAND_Y] = scroll_with_px_in_screen(g.scroll_y[SCROLL_BAND_Y], shake);     /* the original writes entry 3's Y low byte only */
    object_set_px_y_in_screen(anchor_b, (uint8_t)(object_chain_base_y(anchor_b) - shake));
    object_set_px_y_in_screen(&g.objects[0], (uint8_t)(0xAA - shake));
    object_set_px_y_in_screen(anchor_a, (uint8_t)(object_chain_base_y(anchor_a) - (shake >> 1)));
}
