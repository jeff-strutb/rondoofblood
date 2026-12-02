/*
 * maria_slide.c: Maria's slide: state $0D, sliding with the direction held; $0F, the slide let go, and from it the crawl on a mark
 * under her feet (g.feet_on_mark); $0E, a slide gone off a floor. The slide slows each frame (the friction table) and ends in the
 * crouch (state 2, frame $1B) when her animation has run. She has no twin of this in Richter's code.
 */
#include <stdbool.h>
#include <stdint.h>

#include "player/maria_air.h"
#include "player/maria_input.h"
#include "player/maria_internal.h"
#include "player/maria_state.h"

enum {
    FRAME_CROUCHED = 0x1B,              /* the frame the slide ends on */
    ANIMATION_CRAWL = 0x18,
    STEP_CRAWL = 1,
    SLIDE_STEPS_HELD = 5,               /* from this step of the slide's animation on, she may slow it and slide again */
    SLIDE_GRAVITY = 0x38,               /* the Y speed a frame in the air takes, held at $07xx */
    FALL_SPEED_TOP = 7,
    SLIDE_LAND_SLOW = 4,                /* she slides on from a landing only while the Y speed's high byte is below this */
    SLIDE_LAND_HELD_UP = 0x40           /* with button I and this direction held (the record's "down": bit 6) */
};

/* Whether she has no footing, after the columns under her are read. */
static bool no_footing(void)
{
    maria_read_columns();
    return maria_has_no_footing();
}

/*
 * @routine 01DF:150 MariaSlideEnd
 * WHAT IT DOES: Ends her slide in the crouch: no speed, frame $1B, state 2, step 0.
 * WAITS: no.
 */
static void slide_end(void)
{
    Object *o = maria();

    maria_stop_moving();
    o->frame = FRAME_CROUCHED;
    o->state = MARIA_STATE_CROUCH;
    SUBSTATE(o) = 0;
}

/*
 * @routine 01DF:163 MariaToSlideAir
 * WHAT IT DOES: Her slide goes off the floor: the X speed the way she faces (her table), state $0E, step 0.
 * WAITS: no.
 */
static void to_slide_air(void)
{
    Object *o = maria();
    uint16_t speed = maria_table16(MT_SLIDE_AIR_SPEEDS, o->facing_left);

    o->vx_lo = (uint8_t)speed;
    o->vx_hi = (uint8_t)(speed >> 8);
    o->state = MARIA_STATE_SLIDE_AIR;
    SUBSTATE(o) = 0;
}

/*
 * @routine 01DF:17F MariaSlideSlow
 * WHAT IT DOES: Slows her slide: while she has X speed, the friction the way she faces is added; when the speed's sign turns
 * over, she stops along X.
 * WAITS: no.
 */
static void slide_slow(void)
{
    Object *o = maria();
    uint16_t speed = (uint16_t)((o->vx_hi << 8) | o->vx_lo);
    uint8_t before = o->vx_hi;

    if (speed == 0)
        return;
    speed = (uint16_t)(speed + maria_table16(MT_SLIDE_FRICTION, o->facing_left));
    o->vx_lo = (uint8_t)speed;
    o->vx_hi = (uint8_t)(speed >> 8);
    if ((o->vx_hi ^ before) & 0x80)
        maria_stop_x();
}

/*
 * @routine 01DF:103 MariaStateSlideHeld
 * WHAT IT DOES: State $0D, sliding with the direction held: with footing at her Y she slides on; with none there, footing one row
 * lower takes her off the floor (she goes to the slide in the air), and so does none one row higher either; footing one row
 * higher keeps her sliding there. Then a landing, a ledge to take hold of; from the slide's fifth animation step on, while the
 * crouch direction is held the slide slows and may slide again, and when it is let go the slide ends; else, when her animation has
 * run, the slide ends in the crouch.
 * WAITS: no. (The animation's wait returns past this routine while it runs.)
 */
void maria_state_slide_held(void)
{
    Object *o = maria();
    Ledge ledge;

    if (no_footing()) {
        o->y_lo++;
        if (!no_footing()) {
            to_slide_air();
            return;
        }
        o->y_lo--;
        o->y_lo--;
        if (no_footing()) {
            to_slide_air();
            return;
        }
    }
    maria_land_on_floor();
    ledge = maria_ledge_check();
    if (ledge.kind != LEDGE_NONE) {
        maria_climb_start(&ledge);
        return;
    }
    if (ANIMATION_AT(o) >= SLIDE_STEPS_HELD) {
        if (!maria_up_held()) {
            slide_end();
            return;
        }
        /* The original tests the animation's step a second time here; nothing between has changed it. */
        slide_slow();
        if (maria_slide_check()) {
            maria_slide_start();
            return;
        }
    }
    if (!maria_animation_wait())
        return;
    slide_end();
}

/*
 * @routine 01DF:1B5 MariaStateSlide
 * WHAT IT DOES: State $0F. Step 0, the slide let go: the mark under her feet noted, then as the held slide; if that crouched her
 * with a mark under her feet, she crawls (animation $18, state $0F, step 1). Step 1, the crawl: footing at her Y or a row lower,
 * else off the floor; the mark noted, her animation; off the mark the crawl ends in the crouch, on it she stops, and with right or
 * left held crawls that way ($0080 or $FF80).
 * WAITS: no.
 */
void maria_state_slide(void)
{
    Object *o = maria();
    uint16_t speed;

    if (SUBSTATE(o) == 0) {
        maria_feet_marked();
        maria_state_slide_held();
        if (o->state != MARIA_STATE_CROUCH)
            return;
        if (g.feet_on_mark == 0)
            return;
        maria_animation_set(ANIMATION_CRAWL);
        o->state = MARIA_STATE_SLIDE;
        SUBSTATE(o) = STEP_CRAWL;
        return;
    }
    if (no_footing()) {
        o->y_lo++;
        if (no_footing()) {
            to_slide_air();
            return;
        }
    }
    maria_feet_marked();
    maria_animation_tick();
    if (g.feet_on_mark == 0) {
        slide_end();
        return;
    }
    maria_stop_x();
    if (!(g.pad_held & PAD_HORIZONTAL))
        return;
    speed = maria_table16(MT_CRAWL_SPEEDS, (g.pad_held & PAD_RIGHT_BIT) ? 0 : 1);
    o->vx_lo = (uint8_t)speed;
    o->vx_hi = (uint8_t)(speed >> 8);
}

/*
 * @routine 01DF:222 MariaStateSlideAir
 * WHAT IT DOES: State $0E, a slide gone off the floor: a floor her column stands on (not solid $0E below her) lands her, and slow
 * enough, with button I and the crouch direction held, she slides on from it (her Y up by the column's row); the marked-floor
 * landings; the burst of a bit-3 tile; gravity $0038, held at $07xx; the jump pressed is her second jump; her animation.
 * WAITS: no.
 */
void maria_state_slide_air(void)
{
    Object *o = maria();
    uint8_t column, row;
    unsigned speed;

    maria_read_columns();
    if (maria_floor_check(&column) && !maria_solid_under_column(column)) {
        if (o->vy_hi < SLIDE_LAND_SLOW && (g.pad_held & PAD_JUMP_BIT) && (g.pad_held & SLIDE_LAND_HELD_UP)) {
            o->y_lo = (uint8_t)(o->y_lo - g.column_row[column]);
            maria_slide_start();
            return;
        }
        maria_jump_land(column);
        return;
    }
    if (maria_on_marked_floor()) {
        maria_land_on_marked();
        return;
    }
    if (maria_feet_on_marked_floor(&row)) {
        maria_land_on_marked_feet(row);
        return;
    }
    maria_check_bit3_under();
    speed = (((unsigned)o->vy_hi << 8) | o->vy_lo) + SLIDE_GRAVITY;
    o->vy_lo = (uint8_t)speed;
    o->vy_hi = (uint8_t)(speed >> 8);
    if (!(o->vy_hi & 0x80) && o->vy_hi >= FALL_SPEED_TOP)
        o->vy_lo = 0;
    if (maria_jump_pressed()) {
        maria_second_jump();
        return;
    }
    maria_animation_tick();
}
