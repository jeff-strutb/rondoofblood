/*
 * stage9_hover.c: stage 9's hoverer (kind $40), which bobs in from a side of the screen and swoops at the player, and the falling
 * end it shares with kind $3F. Written from the reference C (src/rondo: check_jump_b.c, calls_b19.c, calls_b25.c, calls_b5.c,
 * calls_b4.c, calls_b.c).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage9_tables.h"
#include "math/math.h"
#include "object/stage9.h"
#include "player/player.h"
#include <stdio.h>
#include <stdlib.h>

/* A state, substate or kind the routine has no case for stops the run with a message (it is not handled silently). */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u is past the last handled one (%u)\n", routine, what, value, limit);
    exit(1);
}


#define FALL_CLEAR_ATTR 0x8B

/*
 * @routine 0EC0:1DC FallListThenClear0EC0
 * WHAT IT DOES: Attribute $8B, a step along Y, its falling list; at the list's end it goes.
 */
void stage9_fall_list_then_clear(unsigned slot)
{
    g.objects[slot].sprite_attr = FALL_CLEAR_ATTR;
    object_apply_velocity_y(slot);
    if (object_play_list(slot, stage9_fall_clear_list()) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/*
 * @routine 0EBF:7B5 Sound23ThenDebris0EBF
 * WHAT IT DOES: Sound $23 and a burst of debris (its timer 0) at the object.
 */
void stage9_sound_then_debris(unsigned slot)
{
    sound_play(0x23);
    start_debris_burst(slot, 0);
}

typedef OBJECT_OWN_VIEW {
    uint8_t phase;                      /* place 0 (work_d): its bob's angle, one on a frame */
} Stage9Hoverer;
OBJECT_OWN_FITS(Stage9Hoverer);

#define HIT_DEAD 0x80u
#define HOVER_FALL_STATE 3
#define HOVER_HIT_SPRITES 0x03
#define HOVER_HIT_VY ((int16_t)0xFEFE)
#define HOVER_BOB 0x0040u               /* its bob: a quarter pixel times the cosine of its phase */
#define HOVER_NEAR 0x60u
#define HOVER_SWOOP_CHANCE 0x02u        /* it swoops when a random byte is under 2 */
#define HOVER_DEBRIS_ROW 0xD0u          /* falling through Y low $D0 to $DF it throws up debris */

/*
 * @routine 0EC0:264 CheckThenJump0EC0264 (the table at $DA79: states 0 to 3)
 * @routine 0EC0:281 RiseWhenHitBit7_0EC0
 * @routine 0EC0:2B0 LoadAtRandomSide0EC0
 * @routine 0EC0:2F7 HoverThenSwoop0EC0
 * @routine 0EC0:386 ListThenBurstOnRow0EC0
 * WHAT IT DOES: Kind $40. Hit to death before state 3 it falls away (not hit-tested, sprite set 3, frame 0, Y speed -1.0078, state
 * 3). State 0: its record, a random phase; it comes in at the side the phase's bit 0 picks with that side's speed, at one of four
 * heights, facing the player. 1: its list; it bobs (a quarter pixel times the cosine of its phase) and moves across; within $60 of
 * the player, one time in 128, it swoops at one of eight speeds (turned by its facing), and on. 2: its list; falling through the
 * $Dx rows, sound $23 and debris; gravity without a limit and its speeds. 3: its falling list, then gone.
 * WAITS: no.
 */
void stage9_kind_40(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Hoverer *h = OBJECT_OWN(Stage9Hoverer, o);
    unsigned side;
    uint8_t pick;

    if ((o->hit_status & HIT_DEAD) != 0 && o->state < HOVER_FALL_STATE) {
        o->hitbox_on = 0;
        o->anim_step = 0;
        o->anim_timer = 0;
        o->sprite_set = HOVER_HIT_SPRITES;
        o->frame = 0;
        o->vy = HOVER_HIT_VY;
        o->state = HOVER_FALL_STATE;
    }
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        h->phase = next_random(&g.random);
        side = h->phase & 0x01u;
        o->vx = stage9_hoverer_vx(side);
        object_set_px_x(o, stage9_hoverer_x(side));
        /* B: the stream gave its Y screen (kept); only the place within it is set; its fraction is the stream's 0. */
        object_set_px_y_in_screen(o, stage9_hoverer_y(next_random(&g.random)));
        o->facing_left = object_left_of_player(slot);
        break;
    case 1:
        (void)object_play_list(slot, stage9_hoverer_list());
        o->vy = scale_by_cosine(h->phase, HOVER_BOB);
        object_apply_velocity_y(slot);
        h->phase++;
        object_apply_velocity_x(slot);
        if (object_distance_x(slot).distance >= HOVER_NEAR)
            break;
        if (next_random(&g.random) >= HOVER_SWOOP_CHANCE)
            break;
        pick = next_random(&g.random) & 7u;
        o->vx = stage9_hoverer_swoop_vx(pick);
        o->vy = stage9_hoverer_swoop_vy(pick);
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        o->state++;
        break;
    case 2:
        (void)object_play_list(slot, stage9_hoverer_list());
        if ((object_px_y_in_screen(o) & 0xF0u) == HOVER_DEBRIS_ROW)
            stage9_sound_then_debris(slot);
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        break;
    case HOVER_FALL_STATE:
        stage9_fall_list_then_clear(slot);
        break;
    default:
        stop_unhandled("stage9_kind_40", "state", o->state, HOVER_FALL_STATE);
        break;
    }
}
