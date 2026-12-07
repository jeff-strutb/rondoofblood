/*
 * stage11_things.c: stage 11's launched object (kind $27), the one that passes across the screen on a cosine (kind $2A), the shield
 * part of the kind $2F object (kind $30) and the aiming piece that follows the object before it (kind $3D). The objects' overlay at
 * sector 1179. Written from the reference C (src/rondo/object: enemies_stage0b_temp.c, calls_b9.c, calls_b33.c,
 * check_jump_b.c, calls_b25.c, include/enemy_objects.h).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage11_tables.h"
#include "math/math.h"
#include "object/stage11.h"
#include "player/player.h"

#define LAUNCH_SOUND 0x25
#define LAUNCH_VY_WHOLE (-0x0B)         /* its Y speed's whole part (the reference stores the high byte only) */

/*
 * @routine 117C:15D LaunchWithSoundThenDrift
 * WHAT IT DOES: Kind $27. State 0: sound $25, its record, its Y speed's high byte $F5 (-$0B), one move along Y, and its X speed from the two
 * words of the table at $B992 by its facing. After that it steps the frame list at $B996 and moves along X.
 * WAITS: no.
 */
void stage11_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        (void)object_play_list(slot, stage11_launch_list());
        object_apply_velocity_x(slot);
        return;
    }
    sound_play(LAUNCH_SOUND);
    (void)object_load_record(slot);
    object_set_vy_whole(o, LAUNCH_VY_WHOLE);                /* state 0 of a slot started emptied: Y speed 0 */
    object_apply_velocity_y(slot);
    o->vx = stage11_launch_speed(o->facing_left);
}

/* Kind $2A's own state: the angle of its swing. */
typedef OBJECT_OWN_VIEW {
    uint8_t swing;                      /* place 0 (work_d): the angle its Y speed's cosine takes, turned on by 2 a frame */
} Stage11Passer;
OBJECT_OWN_FITS(Stage11Passer);

#define PASS_LEFT_X 0xFFE0u             /* it starts at the left edge, a little off the screen... */
#define PASS_RIGHT_X 0x0120u            /* ...or the right */
#define PASS_SPEED 0x0140
#define PASS_HIGH_FROM 0x40u            /* with the player's X low byte from $40 on, between $40 and $BF while he faces left, it starts left */
#define PASS_HIGH_BOTH 0xC0u
#define PASS_ABOVE 4u
#define SWING_SPEED 0x00A0
#define SWING_STEP 2

/*
 * @routine 117D:3CB StartFromScreenEdgeByPlayer
 * WHAT IT DOES: Its record, then it is put at an edge of the screen heading across it: with the player's X low byte $C0 or more, or
 * between $40 and $BF while he faces left, at X $FFE0 facing left at $0140; otherwise at X $0120 at -$0140. Its Y is the player's less 4.
 * WAITS: no.
 */
static void start_from_screen_edge(unsigned slot, Object *o)
{
    const Object *player = &g.objects[PLAYER_SLOT];
    uint8_t player_x = object_px_x_in_screen(player);

    (void)object_load_record(slot);
    if (player_x >= PASS_HIGH_FROM && (player_x >= PASS_HIGH_BOTH || player->facing_left != 0)) {
        o->facing_left = 1;
        object_set_px_x(o, PASS_LEFT_X);
        o->vx = PASS_SPEED;
    } else {
        object_set_px_x(o, PASS_RIGHT_X);
        o->vx = (int16_t)-PASS_SPEED;
    }
    object_set_px_y(o, (uint16_t)(object_px_y(player) - PASS_ABOVE));
}

/*
 * @routine 117D:41F SwingOnCosineB
 * WHAT IT DOES: Its Y speed is $00A0 scaled by the cosine of its swing, it moves, and its swing turns on by 2.
 * WAITS: no.
 */
static void swing_on_cosine(unsigned slot, Object *o)
{
    Stage11Passer *p = OBJECT_OWN(Stage11Passer, o);

    o->vy = scale_by_cosine(p->swing, SWING_SPEED);
    object_apply_velocity(slot);
    p->swing = (uint8_t)(p->swing + SWING_STEP);
}

/*
 * @routine 117D:39D CheckThenJump117D39D
 * @routine 117D:3B6 AnimateAlongListC3C2
 * WHAT IT DOES: Kind $2A. Every frame it steps the frame list at $C3C2, then by state (the table at $C3B2): 0 starts at a screen edge
 * heading across; 1 swings on a cosine.
 * WAITS: no.
 */
void stage11_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage11_pass_list());
    switch (o->state) {
    case 0: start_from_screen_edge(slot, o); break;
    case 1: swing_on_cosine(slot, o); break;
    default:
        /* CheckThenJump117D39D's table at $C3B2 on the disc (sector $1179): two words ($C3CB $C41F), then the check's code at $C3B6 */
        fprintf(stderr, "rondo: stage11_kind_2a: state %u has no handler (the table has entries up to 1)\n", o->state);
        exit(1);
    }
}

#define SHIELD_SOUND 0x12
#define SHIELD_HIT 0x02
#define SHIELD_SAFE 0x05
#define SHIELD_FRAMES 0x2Du
#define SHIELD_LEADER_KIND 0x2F

/*
 * @routine 117E:60E ShieldPartByLeader117E
 * WHAT IT DOES: Kind $30, a part of the kind $2F object before it. State 0: its record. After that, hit by 2 or more, sound $12 and $05
 * frames safe; it takes the leader's place; with the leader's frame less 1 at $2D or more its hitbox is empty; else it takes the
 * hitbox the table at $CE70 gives by it, the leader's facing and hit-tested flag, and it goes when the object before it is not a kind $2F.
 * WAITS: no.
 */
void stage11_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *lead = &g.objects[slot - 1u];
    Stage11Box box;
    uint8_t frame;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (o->hit_taken >= SHIELD_HIT) {
        sound_play(SHIELD_SOUND);
        o->invuln_timer = SHIELD_SAFE;
    }
    object_copy_place(slot - 1u, slot);
    frame = (uint8_t)(lead->frame - 1u);
    if (frame >= SHIELD_FRAMES) {
        o->hitbox_half_w = 0;
        o->hitbox_half_h = 0;
        return;
    }
    box = stage11_shield_box(frame);
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    o->facing_left = lead->facing_left;
    o->hitbox_on = lead->hitbox_on;
    if (lead->kind == SHIELD_LEADER_KIND)
        return;
    object_clear(slot);
}

#define AIM_FIRST_FRAME 0x75

/*
 * @routine 117F:23E LoadOrAimFromPrevious117F
 * WHAT IT DOES: Kind $3D. State 0: its record. After that it keeps the sprite attribute and the place of the object before it and shows
 * the frame that aims at the player: $75 plus the angle to him (plus $10) in eighths of a turn.
 * WAITS: no.
 */
void stage11_kind_3d(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *lead = &g.objects[slot - 1u];
    const Object *player = &g.objects[PLAYER_SLOT];
    uint8_t angle;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    o->sprite_attr = lead->sprite_attr;
    object_copy_place(slot - 1u, slot);
    angle = angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));
    o->frame = (uint8_t)((uint8_t)((uint8_t)(angle + 0x10u) >> 5) + AIM_FIRST_FRAME);
}
