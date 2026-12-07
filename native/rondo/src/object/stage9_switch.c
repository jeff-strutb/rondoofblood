/*
 * stage9_switch.c: stage 9's switch platform (kind $48): stepped on, it starts kind $4A in slot $10 and holds the player; it floats
 * to its line, steps off and carries him; switched again it releases a pickup from slot $11 by its count of switches. Written from the
 * reference C (src/rondo: jump_tables_b.c, calls_b.c, calls_b23.c, calls_b16.c, calls_b31.c, calls_b34.c, calls_b22.c,
 * stage_loose_t_c.c), and from the overlay's bytes at $DD30 (object_move_against_scroll_band, stage 5's same code).
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage9_tables.h"
#include "object/stage9.h"
#include "player/player.h"

typedef OBJECT_OWN_VIEW {
    uint8_t ridden;                     /* place 0 (work_d): 1 while the player stands on it */
    uint8_t wait;                       /* place 1 (work_e): frames before it carries him */
    uint8_t steps;                      /* place 2 (work_f): its steps off (up to 4) */
    uint8_t switches;                   /* place 3 (work_g): the times it was switched (up to 3), kind $4A's start argument */
} Stage9Switch;
OBJECT_OWN_FITS(Stage9Switch);

#define SWITCH_WIDTH 0x30u              /* its block for the player */
#define SWITCH_HEIGHT 0x16u
#define SWITCH_LINE 0xBCu               /* the line it floats to */
#define SWITCH_EASE 0x0040
#define SWITCH_SINK 0x0140
#define SWITCH_WAIT 0x80
#define SWITCH_HOLD 0xC0                /* the player's pad held empty this long */
#define SWITCH_POSE 0x02
#define SWITCH_SWITCHES_MOST 0x03u
#define SWITCH_CALLER_SLOT 0x10u
#define SWITCH_CALLER_KIND 0x4A
#define SWITCH_RELEASE_SLOT 0x11u
#define RELEASE_BY_ITEM 0xFF
#define ITEM_7 0x07
#define RELEASE_DY 0xE8u                /* the pickup starts 24 up and 16 left, leaping */
#define RELEASE_DX 0xF0u
#define RELEASE_VY (-0x0600)             /* the pickup leaps up at 6 pixels a frame */
#define RELEASE_VX 0x0180
#define RELEASE_INVULN 0x50
#define STEP_FRAME 0x03
#define STEPS_OFF 0x04u
#define STEP_VX 0x0170
#define STEP_SLOW 0x0004
#define CARRY_WAIT 0x08
#define PUSH_RIDING 0x10u
#define PUSH_RIDING_KEEP 0xF9u
#define LOOP_STAYS_PUT 0x01u

enum SwitchState { SW_LOAD, SW_WAIT_STEP, SW_FLOAT, SW_STEP_OFF, SW_WAIT_AGAIN, SW_RELEASE, SW_CARRY };

static Stage9Switch *switch_of(unsigned slot)
{
    return OBJECT_OWN(Stage9Switch, &g.objects[slot]);
}

static bool player_on(unsigned slot)
{
    return object_contact_with_player(slot, SWITCH_WIDTH, SWITCH_HEIGHT);
}

/*
 * @routine 0EC0:493 FloatToLine0EC0
 * WHAT IT DOES: A step along Y; below the line its Y speed eases by $40, else it stands on the line.
 */
static void float_to_line(unsigned slot, uint8_t line)
{
    Object *o = &g.objects[slot];

    object_apply_velocity_y(slot);
    if (object_px_y_in_screen(o) > line) {
        o->vy = (int16_t)(o->vy - SWITCH_EASE);
        return;
    }
    /* B: the switch's Y screen and fraction are run-time state (it eased under its Y speed); it stands on the line within the screen. */
    object_set_px_y_in_screen(o, line);
    o->vy = 0;
}

/*
 * @routine 0EC0:44A PlatformCarry0EC0
 * WHAT IT DOES: With the player on it, his push takes its X speed (push bit 4, not bits 1 and 2), and the first step on it at its line
 * starts it sinking; off it, just left, a wait of 8.
 */
static void platform_carry(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Switch *s = switch_of(slot);

    if (!player_on(slot)) {
        if (s->ridden != 0)
            s->wait = CARRY_WAIT;
        s->ridden = 0;
        return;
    }
    g.player_push = (uint8_t)((g.player_push | PUSH_RIDING) & PUSH_RIDING_KEEP);
    g.push_x = o->vx;
    if (s->ridden == 0 && object_px_y_in_screen(o) == SWITCH_LINE)
        o->vy = SWITCH_SINK;
    s->ridden = 0x01;
}

static bool player_footing(void)
{
    return ((g.column_hit[0] | g.column_hit[1] | g.column_hit[2]) & 0x01u) != 0;
}

/*
 * @routine 0EC0:4BF StepOffThenWake0EC0
 * WHAT IT DOES: Four steps at frame 3 of its stepping list, each at 1.4375; between them it slows by 4/256 to a stop, and stopped
 * after its fourth step, with the player on firm footing, it moves in the scroll again and goes on.
 */
static void step_off_then_wake(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Switch *s = switch_of(slot);

    if (s->steps < STEPS_OFF && object_play_list(slot, stage9_switch_step_list()) == FRAME_CHANGED && o->frame == STEP_FRAME) {
        s->steps++;
        o->vx = STEP_VX;
    } else {
        o->vx = (int16_t)(o->vx - STEP_SLOW);
        if (o->vx < 0) {
            o->vx = 0;
            if (s->steps == STEPS_OFF && player_footing()) {
                o->loop_flags &= (uint8_t)~LOOP_STAYS_PUT;
                o->state++;
            }
        }
    }
    object_apply_velocity_x(slot);
}

/*
 * @routine 0EC0:3CC SwitchPlatform0EC0
 * WHAT IT DOES: With the player on it: kind $4A in slot $10 (its start argument the switches so far, counted up to 3); it sinks at
 * 1.25, ridden, a wait of $80; the player's pad held empty for $C0 frames in his start pose; it stays put in the scroll; on.
 */
static void switch_platform(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Switch *s = switch_of(slot);

    if (!player_on(slot))
        return;
    object_clear(SWITCH_CALLER_SLOT);
    object_start_at_place(SWITCH_CALLER_KIND, slot, SWITCH_CALLER_SLOT);
    g.objects[SWITCH_CALLER_SLOT].start_arg = s->switches;
    if (s->switches < SWITCH_SWITCHES_MOST)
        s->switches++;
    o->vy = SWITCH_SINK;
    s->ridden = 0x01;
    s->wait = SWITCH_WAIT;
    player_force_pad(SWITCH_HOLD, 0);
    g.start_pose = SWITCH_POSE;
    o->loop_flags |= LOOP_STAYS_PUT;
    o->state++;
}

/*
 * @routine 0EC0:41D PointCallThenCount0EC0
 * WHAT IT DOES: The player stands on it; it floats to its line; at its wait's end, on.
 */
static void float_then_count(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)player_on(slot);
    float_to_line(slot, SWITCH_LINE);
    if (--switch_of(slot)->wait != 0)
        return;
    o->state++;
}

/*
 * @routine 0EC0:59F ReleaseOnStateChange0EC0
 * WHAT IT DOES: As state 2; when that moves it on, the kind its switches pick (by the item in hand where the table says $FF) starts in
 * slot $11, 24 up and 16 left, leaping (Y speed -6, X speed 1.5), not hit-tested for $50 frames.
 */
static void release_on_state_change(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *r = &g.objects[SWITCH_RELEASE_SLOT];
    uint8_t before = o->state, kind;

    float_then_count(slot);
    if (o->state == before)
        return;
    kind = stage9_switch_release_kind(switch_of(slot)->switches);
    if (kind == RELEASE_BY_ITEM)
        kind = stage9_switch_release_by_item(g.item_in_hand == ITEM_7);
    object_clear(SWITCH_RELEASE_SLOT);
    object_start_at_place(kind, slot, SWITCH_RELEASE_SLOT);
    /* B: the released kind's place was copied from the switch (object_start_at_place), so its screens and fractions are the switch's. */
    object_set_px_y_in_screen(r, (uint8_t)(object_px_y_in_screen(r) + RELEASE_DY));
    object_set_px_x_in_screen(r, (uint8_t)(object_px_x_in_screen(r) + RELEASE_DX));
    r->vy = RELEASE_VY;
    r->vx = RELEASE_VX;
    r->invuln_timer = RELEASE_INVULN;
}

/*
 * @routine 0EC0:3A3 JumpByStateTable0EC03A3 (the table at $DBB5: states 0 to 6)
 * @routine 0EC0:3C3 LoadThenSet0EC0_3C3
 * @routine 0EC0:436 StepThenCarry0EC0
 * @routine 0EC0:5F6 PlatformUnlessCaught0EC0
 * WHAT IT DOES: Kind $48. 0: its record, facing left. 1 and 4: it waits to be stepped on. 2: it floats to its line. 3: it moves against
 * its scroll band and floats, steps off, and after its wait carries the player. 5: it floats, then releases. 6: it floats, carries
 * the player after its wait, moves in the scroll; with the player on firm footing it waits to be stepped on again (state 4).
 * WAITS: no.
 */
void stage9_kind_48(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Switch *s = switch_of(slot);

    switch (o->state) {
    case SW_LOAD:
        (void)object_load_record(slot);
        o->facing_left = 0x01;
        break;
    case SW_WAIT_STEP:
    case SW_WAIT_AGAIN:
        switch_platform(slot);
        break;
    case SW_FLOAT:
        float_then_count(slot);
        break;
    case SW_STEP_OFF:
        object_move_against_scroll_band(slot);
        float_to_line(slot, SWITCH_LINE);
        step_off_then_wake(slot);
        if (s->wait != 0) {
            s->wait--;
            break;
        }
        platform_carry(slot);
        break;
    case SW_RELEASE:
        release_on_state_change(slot);
        break;
    case SW_CARRY:
        float_to_line(slot, SWITCH_LINE);
        if (s->wait != 0)
            s->wait--;
        else
            platform_carry(slot);
        o->loop_flags &= (uint8_t)~LOOP_STAYS_PUT;
        if (player_footing())
            o->state = SW_WAIT_AGAIN;
        break;
    default:                            /* the table at $DBB5 has 7 entries */
        stage9_past_the_table("stage9_kind_48", o->state, 7);
        break;
    }
}
