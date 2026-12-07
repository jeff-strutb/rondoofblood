/*
 * stage7_hopper.c: zStage 7's hopper (kind $3B, the record's stage07_calls_c.c and enemies_stage07_temp.c, sector 0BFB): it waits
 * for the player to come within its start argument's distance, wobbles, leaps at him, lands, and when beaten bursts into debris
 * above and below.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage7_tables.h"
#include "object/stage7.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wobbles;                    /* the steps of its wobble left */
} Hopper;
OBJECT_OWN_FITS(Hopper);

static Hopper *hopper(Object *o) { return OBJECT_OWN(Hopper, o); }
#define AWAKE_HITBOX 2
#define WOBBLE_STEPS 0x20
#define LEAP_FIRST_WHOLE (-6)           /* the whole pixels of its leap's first Y speed (the high byte $FA; the fraction kept) */
#define LAND_HEIGHT 8
#define SOUND_LANDED 0x4A
#define LANDED_FRAME 0x27
#define DEBRIS_UP (-16)                 /* the whole pixels of the Y speed (its fraction kept) that put the bursts 16 above ... */
#define DEBRIS_DOWN 32                  /* ... and 16 below */
#define STATE_BEATEN 4

enum { STATE_LOAD, STATE_WAIT, STATE_WOBBLE, STATE_AIR };

/*
 * @routine 0BFB:3E9 EnterNextStateWhenPlayerNear
 * WHAT IT DOES: When the player is nearer along X than its start argument, it can be hit, starts its $20 steps of wobble and goes
 * on a state.
 */
static void wake_when_player_near(unsigned slot, Object *o)
{
    if (object_distance_x(slot).distance >= o->start_arg)
        return;
    o->hitbox_on = AWAKE_HITBOX;
    hopper(o)->wobbles = WOBBLE_STEPS;
    o->state++;
}

/*
 * @routine 0BFB:3FF WobbleThenLeap0BFB
 * WHAT IT DOES: Moves by its wobble's X speed while counting it down; at 0 leaps at the player: its X speed by his distance in steps
 * of 32 pixels, up, turned to face him, and goes on a state.
 */
static void wobble_then_leap(unsigned slot, Object *o)
{
    /* The original stores only the X speed's high byte from its table of eight; the fraction stays. */
    object_set_vx_whole(o, (int8_t)(stage7_hopper_wobble(hopper(o)->wobbles) >> 8));
    object_apply_velocity_x(slot);
    if (--hopper(o)->wobbles != 0)
        return;
    o->vx = stage7_hopper_leap_speed(object_distance_x(slot).distance);
    object_set_vy_whole(o, LEAP_FIRST_WHOLE);   /* only the Y speed's high byte is stored; its fraction stays */
    o->state++;
    o->facing_left = object_left_of_player(slot);
    if (o->facing_left)
        object_negate_velocity_x(slot);
}

/*
 * @routine 0BFB:457 AnimateUntilLanded0BFB
 * WHAT IT DOES: Plays its list and falls; on landing it sounds, shows frame $27 and waits again.
 */
static void animate_until_landed(unsigned slot, Object *o)
{
    (void)object_play_list(slot, stage7_hopper_list());
    if ((object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) == 0)
        return;
    sound_play(SOUND_LANDED);
    o->anim_step = 0;
    o->anim_timer = 0;
    o->frame = LANDED_FRAME;
    o->state = STATE_WAIT;
}

/*
 * @routine 0BFB:48A DebrisAboveAndBelow0BFB
 * WHAT IT DOES: Starts a debris burst 16 pixels above it and another 16 below, and goes.
 */
static void debris_above_and_below(unsigned slot, Object *o)
{
    object_set_vy_whole(o, DEBRIS_UP);
    object_apply_velocity_y(slot);
    start_debris_burst(slot, 1);
    object_set_vy_whole(o, DEBRIS_DOWN);
    object_apply_velocity_y(slot);
    start_debris_burst(slot, 1);
    object_set_vy_whole(o, DEBRIS_UP);
    object_apply_velocity_y(slot);
    object_clear(slot);
}

/*
 * @routine 0BFB:3BD FlaggedThenByState0BFB
 * @routine 0BFB:3DC EnterState4IfFlagged
 * WHAT IT DOES: Kind $3B. Once beaten (hit status bit 7) it bursts; by state: 0 its record, 1 waits for the player, 2 wobbles, 3 is
 * in the air, 4 bursts.
 */
void stage7_kind_3b(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->hit_status & 0x80u)
        o->state = STATE_BEATEN;
    switch (o->state) {
    case STATE_LOAD: (void)object_load_record(slot); break;
    case STATE_WAIT: wake_when_player_near(slot, o); break;
    case STATE_WOBBLE: wobble_then_leap(slot, o); break;
    case STATE_AIR: animate_until_landed(slot, o); break;
    case STATE_BEATEN: debris_above_and_below(slot, o); break;
    default: stage7_past_the_table("stage7_kind_3b", o->state, 5); break;   /* the table at $B3D2 has 5 entries (states 0 to 4) */
    }
}
