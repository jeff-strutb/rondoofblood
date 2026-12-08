/*
 * stage10s_kinds.c: stage 10's secret route's own smaller kinds (the overlay at sector 10C9), written from the overlay's bytes on the
 * disc: the stage's way out, a spawner of risers and the risers, bats, spores, chips, seekers, the boss's arm and its pieces.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage10s_tables.h"
#include "math/math.h"
#include "object/stage10s.h"
#include "player/player.h"
#include "system/channels.h"
#include "system/progress.h"

/* A state past the last entry of the routine's jump table (the original runs the bytes after the table): the run stops. */
static void stop_unhandled(const char *routine, unsigned state, unsigned last)
{
    fprintf(stderr, "rondo: %s: state %u has no handler (the table has entries up to %u)\n", routine, state, last);
    exit(1);
}

#define SHAFT_STREAM 20u
#define BOSS_SLOT 0x10u                 /* the boss, whose frame and state these follow */
#define KIND_RISER 0xA4
#define RISER_RISE_VX (-0x0140)         /* the riser drifts back at this X speed, then sways */
#define RISER_RISE_VY (-0x01C0)
#define CHIP_STEP_VY (-0x0C)            /* the armed chip's first step up, a whole speed */
#define HOPPER_VY (-0x0600)
#define DROP_VY (-0x0A00)
#define SEEKER_SPEED_TOP 0x03C0u
#define SEEKER_SPEED_FLOOR 0x0050u

static uint8_t angle_to_player(unsigned slot)
{
    const Object *o = &g.objects[slot];
    const Object *p = &g.objects[PLAYER_SLOT];

    return angle_between(object_px_x(o), object_px_y(o), object_px_x(p), object_px_y(p));
}

/* @routine 10CD:319 JumpByStateTable10CD319: kind $21, the stage's way out. Its record; with the scroll at its third screen down
   and under Y $30, and the player standing, his pad taken ($40 frames of $10); then while the scroll is not at its top he is pushed
   up; at the top the stage's next section is set up (camera mode $0C, raster effect $1C, the scroll from screen 1 to 6, the object
   stream at $B229 across), the CD kept and the music faded, it is recorded and goes.
   @routine 10CD:331 LoadRecordTail10CD_331 */
void stage10s_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *p = &g.objects[PLAYER_SLOT];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:                             /* @routine 10CD:334 */
        /* the level's Y screen is 2 and the scroll Y's pixel under $30: the level position from $0200 up to $0230 */
        if (scroll_level_y(0) < 0x0200u || scroll_level_y(0) >= 0x0230u || (p->state | p->substate) != 0)
            break;
        player_force_pad(0x40, 0x10);
        o->state++;
        break;
    case 2:                             /* @routine 10CD:358 */
        if (scroll_px_in_screen(g.scroll_y[0]) != 0) {
            g.push_y = step_with_whole(g.push_y, -1);   /* the reference writes zPushYHi $FF only (OpenVerticalShaft10CD, calls_b31.c:355): the low byte is kept */
            g.player_push = 0x09;
            break;
        }
        g.scroll_y[0] = scroll_with_fraction(g.scroll_y[0], 0);
        player_own()->pad_force_frames = 1;
        g.camera_mode = 0x0C;
        g.raster_effect = 0x1C;
        g.scroll_x_min_screen = 1;
        g.scroll_x_max = scroll_limit_with_screen(g.scroll_x_max, 0x06);        /* the limit's high byte alone (calls_b31.c:364) */
        g.level_axis = 0;
        g.level_stream = SHAFT_STREAM;     /* the original sets $B229: the record after section 0's end mark, 20 records on from $B161 (generated: tools/tablegen/gen_object.c streams_after_end) */
        g.stage_flags |= 0x10u;
        sound_fade_music();
        (void)record_object_event(slot);
        object_clear(slot);
        break;
    default:
        stop_unhandled("stage10s_kind_21 (JumpByStateTable10CD319, table $C32B)", o->state, 2);
    }
}

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0: frames before it may send again */
    uint8_t unused_1;
    uint8_t sent;                       /* place 2: sends made: each riser's pick */
} Stage10sSpawner;
OBJECT_OWN_FITS(Stage10sSpawner);

/* @routine 10CD:39D RearmWhileLow10CD: kind $23. Its record; with the player at Y $F0 or lower (or on a lower screen) and its wait
   out, a riser (kind $24) in a free slot from $30, given its sends made and its facing its start argument; then a wait of 6 to 21.
   Otherwise its wait runs down. */
void stage10s_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sSpawner *s = OBJECT_OWN(Stage10sSpawner, o);
    const Object *p = &g.objects[PLAYER_SLOT];
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    /* the player's Y screen byte without bit 7 and (not 0 or his pixel $F0 or more): his Y from $00F0 up to $7FFF */
    if (object_px_y_signed(p) >= 0x00F0 && s->wait == 0) {
        to = object_find_free(0x30, 0x40);  /* @routine 10CD:3D9 */
        if (to >= 0) {
            object_clear((unsigned)to);
            object_start_at_place(KIND_RISER, slot, (unsigned)to);
            OBJECT_OWN(Stage10sRiser, &g.objects[to])->pick = s->sent;
            g.objects[to].facing_left = o->start_arg;
            s->wait = (uint8_t)((next_random(&g.random) & 0x0Fu) + 6u);
            s->sent++;
            return;
        }
    }
    if (s->wait != 0)
        s->wait--;
}

/* @routine 10CD:439: its list stepped. */
static void riser_step_list(unsigned slot)
{
    (void)object_play_list(slot, stage10s_riser_list(OBJECT_OWN(Stage10sRiser, &g.objects[slot])->list));
}

/* @routine 10CD:3F5 LoadAboveByWork10CD: kind $24. Its record at Y $DC by the player's X (offset by its pick), its list and sway's
   turn by its pick, sprite set 6; it rises ($01C0 a frame) drifting back and swaying ($20 by the sine of its sway's angle); off the
   screen's top part or its middle band it goes.
   @routine 10CD:451 FlutterUpUntilOff10CD */
void stage10s_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sRiser *r = OBJECT_OWN(Stage10sRiser, o);
    unsigned pick;
    uint16_t x;

    if (o->state == 0) {
        (void)object_load_record(slot);
        pick = r->pick & 7u;
        r->list = stage10s_riser_list_number(pick);
        object_set_px_y(o, 0xDC);       /* Y screen 0, pixel $DC; the fraction is the stream's 0 */
        object_set_px_x_in_screen(o, object_px_x_in_screen(&g.objects[PLAYER_SLOT]));      /* B: its X screen is the stream's */
        x = (uint16_t)((object_px_x(o)) + (uint16_t)stage10s_riser_dx(pick));
        object_set_px_x(o, x);
        r->turn = stage10s_riser_turn(pick);
        riser_step_list(slot);
        o->sprite_set = 6;
        return;
    }
    if (object_above_screen(o) || object_px_y_in_screen(o) < 0x68
        || (object_x_screen(o) != 0 && object_px_x_in_screen(o) < 0xD0 && object_px_x_in_screen(o) >= 0x30)) {
        object_clear(slot);
        return;
    }
    riser_step_list(slot);
    o->vx = RISER_RISE_VX;
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
    o->vx = scale_by_sine((uint8_t)step_whole((int16_t)r->sway), 0x0020);
    o->vy = RISER_RISE_VY;
    object_apply_velocity(slot);
    r->sway = (uint16_t)(r->sway + r->turn);
}

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 */
    uint16_t speed;                     /* places 1 (high) and 2 (low): 8.8 */
    uint8_t count;                      /* place 3 */
} Stage10sBat;
OBJECT_OWN_FITS(Stage10sBat);

/* A random angle on the player's side. */
static uint8_t bat_angle_by_side(unsigned slot)
{
    unsigned side = object_left_of_player(slot);

    return (uint8_t)((next_random(&g.random) & 0x7Fu) + stage10s_bat_angle_base(side));
}

/* @routine 10CD:019 JumpByStateTable10CD019: kind $26. Its record with a random angle (above when armed, else on the player's side),
   a flight's length and a speed; it flies, and on the screen's first screen wakes (sound $1D, its list), turns at random or at the
   player and flies on accelerating ($0C a frame) until the boss's state 6 or its death, then its end list; off it, it goes. */
void stage10s_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sBat *b = OBJECT_OWN(Stage10sBat, o);

    switch (o->state) {
    case 0:                             /* @routine 10CD:035 */
        (void)object_load_record(slot);
        if (o->start_arg != 0) {
            b->angle = (uint8_t)((next_random(&g.random) & 0x3Fu) + 0xA0u);
            b->count = stage10s_bat_count_armed(next_random(&g.random) & 0x03u);
        } else {
            b->angle = bat_angle_by_side(slot);
            b->count = stage10s_bat_count(next_random(&g.random) & 0x03u);
        }
        b->speed = stage10s_bat_speed(next_random(&g.random) & 0x03u);
        break;
    case 1:                             /* @routine 10CD:09A */
        object_set_velocity_from_angle(o, b->angle, b->speed);
        object_apply_velocity(slot);
        if (--b->count != 0)
            break;
        if ((object_x_screen(o) | object_y_screen(o)) != 0) {
            object_clear(slot);
            break;
        }
        sound_play(0x1D);
        o->state++;
        break;
    case 2:                             /* @routine 10CD:0C6 */
        if (object_play_list(slot, stage10s_list(S10_LIST_BAT_WAKE)) != FRAME_LIST_ENDED)
            break;
        if ((next_random(&g.random) & 0x01u) != 0)
            b->angle = bat_angle_by_side(slot);
        else
            b->angle = angle_to_player(slot);
        b->speed = 0;
        o->hitbox_on = 2;
        o->state++;
        break;
    case 3:                             /* @routine 10CD:126 StepListC170ThenMoveAlongAngle */
        (void)object_play_list(slot, stage10s_list(S10_LIST_BAT_FLY));
        object_set_velocity_from_angle(o, b->angle, b->speed);
        object_apply_velocity(slot);
        b->speed = (uint16_t)(b->speed + 0x000Cu);
        if (g.objects[BOSS_SLOT].state < 6 && (o->hit_status & 0x80u) == 0)
            break;
        /* Reference object/enemies_l6_stage10.c:399 (10CD:126) stores the byte 0 to address 0x0002 + slot (slots 0x18..0x1F reach the
           video chip ports 2,3,0,1,2,3,0,1 in turn). Measured in the original (stage 0x8A, slots 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D,
           0x1E; 0x1F is port 1 like 0x1B and was not reached): no lasting observable effect, so nothing is written here.
           Ports 1 (slot 0x1B): no chip change. Ports 2 (0x18, 0x1C): latch the low data byte only, no VRAM change. Port 3 (0x19,
           0x1D): commits one VRAM word at MAWR and steps MAWR; seen changing only word 0x5340 (0xFFF8 to 0x0000), which no sprite
           cell and no background entry used, and the game rewrote it itself 25 frames later. Port 0 (0x1A, 0x1E): selects register 0
           instead of 2; the game selects a register before every chip access, so it is never read. The next VRAM write in every
           case came after the game set the select and MAWR (low and high) itself. See work/fix5_s10/NOTES.md. */
        o->anim_step = 0;
        o->anim_timer = 0;
        o->state++;
        break;
    case 4:                             /* @routine 10CD:181 */
        if (object_play_list(slot, stage10s_list(S10_LIST_BAT_END)) == FRAME_LIST_ENDED)
            object_clear(slot);
        break;
    default:
        stop_unhandled("stage10s_kind_26 (JumpByStateTable10CD019, table $C02B)", o->state, 4);
    }
}

/* @routine 10CD:1A1 LoadAimScattered10CD: kind $27. Its record and a random speed at the player, scattered up to $20 either way;
   its list moving (hit-tested from frame $70); at its end it goes.
   @routine 10CD:1D8 ListMoveUntil10CD */
void stage10s_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t aim;
    uint16_t speed;
    uint8_t scatter;

    if (o->state == 0) {
        (void)object_load_record(slot);
        aim = angle_to_player(slot);
        speed = stage10s_spore_speed(next_random(&g.random) & 0x03u);
        scatter = (uint8_t)((next_random(&g.random) & 0x3Fu) - 0x20u);
        object_set_velocity_from_angle(o, (uint8_t)(aim + scatter), speed);
        return;
    }
    if (object_play_list(slot, stage10s_list(S10_LIST_SPORE)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_velocity(slot);
    if (o->frame == 0x70)
        o->hitbox_on = 2;
}

/* @routine 10CC:7A4 LaunchByArg10CC: kind $28. Its record; armed, a first step by its facing and the boss's facing turned, else the
   boss's direction along X; a speed of $0440 at a random angle about that direction's base; then its list falling, and it goes at
   the list's end.
   @routine 10CC:7CB LaunchByMotion10CC
   @routine 10CC:7F2 ListThenFall10CC */
void stage10s_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *boss = &g.objects[BOSS_SLOT];
    unsigned direction;
    uint8_t angle;

    if (o->state == 0) {
        (void)object_load_record(slot);
        if (o->start_arg != 0) {
            /* The chip with a start argument is started (@routine 10CC:550) in the first slot of $13 to $1F whose kind is 0, with no clear,
               so its speeds' fractions are run-time state (B): only the whole parts are set, the fractions kept
               (the table's step is a whole speed, low byte 0). */
            object_set_vx_whole(o, step_whole(stage10s_chip_step_x(o->facing_left)));
            object_set_vy_whole(o, CHIP_STEP_VY);
            object_apply_velocity(slot);
            direction = (boss->facing_left ^ 1u) & 1u;
        } else {
            direction = boss->vx < 0 ? 1u : 0u;
        }
        angle = (uint8_t)((next_random(&g.random) & 0x3Fu) - 0x20u + stage10s_chip_angle_base(direction));
        object_set_velocity_from_angle(o, angle, 0x0440);
        o->state++;
        return;
    }
    if (object_play_list(slot, stage10s_list(S10_LIST_CHIP)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    object_apply_gravity(slot);
    object_apply_velocity(slot);
}

typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;
    uint8_t count;                      /* place 1 */
} Stage10sFlash;
OBJECT_OWN_FITS(Stage10sFlash);

/* @routine 10CC:74F LoadThenFallAndFlash: kind $2B. Its record in band 1, frame $59, drifting ($00C0, $0030); it falls ($08 a frame)
   for $34 frames, blinking in the last $10, and goes. */
void stage10s_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sFlash *f = OBJECT_OWN(Stage10sFlash, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->scroll_band = 1;
        o->frame = 0x59;
        o->vx = 0x00C0;
        o->vy = 0x0030;
        f->count = 0x34;
        return;
    }
    o->vy = (int16_t)(o->vy + 0x08);
    object_apply_velocity(slot);
    if (f->count < 0x10)
        o->sprite_attr = 0x10;
    if (--f->count == 0)
        object_clear(slot);
}

/* @routine 10CD:217 LoadOrChannelWhenFrame71_10CD: kind $2C. Its record in band 1 at frame $71; then while the boss is not at frame
   $71 it keeps list $9C on channel 4; at it, it goes. */
void stage10s_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->scroll_band = 1;
        o->frame = 0x71;
        return;
    }
    if (g.objects[BOSS_SLOT].frame == 0x71) {
        object_clear(slot);
        return;
    }
    list_channel_start(4, LIST_KIND_ONCE, 0x9C);
}

/* @routine 10CC:6AD ArmOfSlot10_10CC: kind $2D, the boss's arm. Its record, hit-tested as $82; armed (its start argument), a plain
   $30 by $18 box that neither hurts nor carries. Then at the boss's place and facing; unarmed, its box by the boss's frame from $A6
   (hurting 2, at frame $A7 3), past $AD a small box above. */
void stage10s_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *boss = &g.objects[BOSS_SLOT];
    uint8_t n;
    Stage10sBox box;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->hitbox_on = 0x82;
        if (o->start_arg == 0)
            return;
        o->hitbox_on = 1;
        o->touch_hit = 0;
        o->touch_value = 0;
        o->hitbox_half_w = 0x30;
        o->hitbox_half_h = 0x18;
        return;
    }
    object_copy_place(BOSS_SLOT, slot);
    o->facing_left = boss->facing_left;
    if (o->start_arg != 0)
        return;
    n = (uint8_t)(boss->frame - 0xA6u);
    if (n >= 8) {
        o->hitbox_dx = 0;
        o->hitbox_dy = -0x34;
        o->hitbox_half_w = 0x10;
        o->hitbox_half_h = 0x0A;
        return;
    }
    box = stage10s_arm_box(n);
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    o->touch_hit = 2;
    if (boss->frame == 0xA7)
        o->touch_hit = 3;
}

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 */
    uint16_t speed;                     /* places 1 (high) and 2 (low): 8.8 */
} Stage10sSeeker;
OBJECT_OWN_FITS(Stage10sSeeker);

/* @routine 10CD:23E LoadArcBySlot10CD: kind $2E. Its record, a first step and angle by its slot (from $13), speed 3; then it flies
   on its list turning at the player 4 at a time: aimed within 8 it speeds up $10 a frame (held at $03C0), else slows $10 down to
   $0050.
   @routine 10CD:28D HomeArc10CD */
void stage10s_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage10sSeeker *s = OBJECT_OWN(Stage10sSeeker, o);
    unsigned n = (uint8_t)(slot - 0x13u);
    uint8_t target;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->vx = stage10s_seeker_step_x(n);          /* state 0 of a seeker started in an emptied slot: both speeds 0 */
        o->vy = stage10s_seeker_step_y(n);
        s->angle = stage10s_seeker_angle(n);
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        object_apply_velocity(slot);
        s->speed = 0x0300;
        return;
    }
    (void)object_play_list(slot, stage10s_list(S10_LIST_SEEKER));
    object_set_velocity_from_angle(o, s->angle, s->speed);
    object_apply_velocity(slot);
    target = angle_to_player(slot);
    s->angle = (uint8_t)(turn_angle_toward(s->angle, target, 4) & 0xFCu);
    /* The speed starts at $0300, gains $10 and is held at $03C0, or loses $10 down to $0040, so it lies between $0040 and $03C0: the
       reference's two byte tests (HomeArc10CD: high byte at least 3 and low byte at least $C0; high byte 0 and low byte under $50)
       agree with these two compares. */
    if ((uint8_t)(s->angle - target + 8u) < 0x10) {
        if (s->speed >= SEEKER_SPEED_TOP) {
            s->speed = 0x03C0;
            return;
        }
        s->speed = (uint16_t)(s->speed + 0x10u);
        return;
    }
    if (s->speed < SEEKER_SPEED_FLOOR)
        return;
    s->speed = (uint16_t)(s->speed - 0x10u);
}

/* @routine 10CC:631 LoadAimByFacing10CC: kind $2F. Its record at frame 1, a speed by its facing and 6 up; once the boss is in its
   third step on, frame $12, falling.
   @routine 10CC:659 FallWhenSlot16Ready10CC */
void stage10s_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->frame = 1;
        o->vx = stage10s_hopper_vx(o->facing_left);
        o->vy = HOPPER_VY;             /* state 0 of a half started in an emptied slot: Y speed 0 */
        return;
    }
    if (g.objects[BOSS_SLOT].substate < 3)
        return;
    o->frame = 0x12;
    object_apply_gravity(slot);
    object_apply_velocity(slot);
}

/* @routine 10CC:66C LoadOrFallList10CC: kind $30. Its record, 10 up; then its list, falling. */
void stage10s_kind_30(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->vy = DROP_VY;              /* state 0 of a half started in an emptied slot: Y speed 0 */
        return;
    }
    (void)object_play_list(slot, stage10s_list(S10_LIST_DROP));
    object_apply_gravity(slot);
    object_apply_velocity_y(slot);
}
