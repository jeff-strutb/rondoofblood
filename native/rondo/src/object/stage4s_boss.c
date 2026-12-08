/*
 * stage4s_boss.c: stage 4's secret route's boss, kind $20 in slot $10 (the record's RunAndRecordPath088A, sectors 088A to 088C),
 * written from the overlay's bytes on the disc ($AD6A to $B790, $BC72 to $BD0A). It keeps its last 64 places in g.trail_x_history and
 * g.trail_y_history for its echoes (kind $26, slots $12 to $15), walks, leaps, flies, swoops, dashes and bounces off the screen's
 * edges; struck hard it is thrown back; dead it falls, sends bobbers and pieces, its graphics are eaten away and it becomes the
 * stage's pickup (kind $2D in slot $16).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/audio.h"
#include "data/stage4s_tables.h"
#include "math/math.h"
#include "object/stage4s.h"
#include "system/channels.h"
#include "video/video.h"

#define HELPER_FIRST 0x11u
#define HELPER_END 0x16u
#define PICKUP_SLOT 0x16u
#define KIND_PICKUP 0x2D
#define KIND_SHOT 0x23
#define KIND_BOBBER 0x2B
#define KIND_THROWN 0x2C
#define KIND_LEFT_BEHIND 0x9C
#define NO_FREE_SLOT 0x40u              /* the slot the finder leaves when none is free, which the original then used */
#define TRAIL 64u
#define STATE_STRUCK 0x11
#define STATE_DEAD 0x10
#define STATE_FALLEN 0x12
#define LAND_HEIGHT 4
#define STRUCK_SOUND 0x54
#define LAND_SOUND 0x02
#define LIST_CHANNEL_FRAME 5            /* the list channel and kind its frame's list is started on */
#define LIST_KIND_FRAME LIST_KIND_ONCE
#define LIST_FRAME_ONE 0x85             /* the list the boss's frame 1 starts; frame n starts this plus n less 1 */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames to its next move */
    uint8_t count;                      /* the step it is in's count */
    uint8_t land_wait;
    uint8_t dash_frames;                /* its fast flight's frames left */
    uint8_t direction;                  /* its walk's direction */
    uint8_t moves;                      /* moves made: picks the next wait */
    uint8_t frames;                     /* counts every frame */
    uint8_t erase_step;                 /* its graphics' erasure step */
    uint8_t quiet;                      /* 1 once it is eaten away: its frames start no lists */
} Stage4sBoss;
OBJECT_OWN_FITS(Stage4sBoss);

static Stage4sBoss *own(unsigned slot)
{
    return OBJECT_OWN(Stage4sBoss, &g.objects[slot]);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 088A:765 StepListByIndex088A
 * WHAT IT DOES: Steps the boss's frame list by its index.
 */
static FrameStep step_list(unsigned slot, unsigned index)
{
    return object_play_list(slot, stage4s_boss_list(index));
}

static bool landed(unsigned slot)
{
    return (object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) != 0;
}

/* ---- its echoes ---- */

/* @routine 088B:76A, 088B:777, 088B:784: every echo's mode set. */
static void echoes_mode(uint8_t mode)
{
    for (unsigned t = STAGE4S_ECHO_FIRST; t < STAGE4S_ECHO_END; t++)
        OBJECT_OWN(Stage4sEcho, &g.objects[t])->mode = mode;
}

/* @routine 088B:791: dead, the echoes standing back become kind $9C (from state 0); the others are cleared. */
static void echoes_left_behind(void)
{
    for (unsigned t = STAGE4S_ECHO_FIRST; t < STAGE4S_ECHO_END; t++) {
        Object *e = &g.objects[t];

        if (OBJECT_OWN(Stage4sEcho, e)->mode == STAGE4S_ECHO_SHADOW) {
            e->kind = KIND_LEFT_BEHIND;
            e->state = 0;
        } else {
            object_clear(t);
        }
    }
}

/* ---- its moves ---- */

/* @routine 088A:750 (AF50): its walk list; on each new frame it steps along X by its direction's speed. */
static void walk(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (step_list(slot, 0) != FRAME_CHANGED)
        return;
    /* Whole: the walk (states 4 to 7) is only entered by state 3, and state 3 only by a landing (object_stop_on_landing zeroes both
       speeds), the swoop's landing (both zeroed) or the dash's end (X speed 0, Y never moved), and nothing in states 3 to 7 gives the
       speeds a fraction (this write is whole and object_apply_velocity_x leaves them): its X speed's fraction is 0. */
    o->vx = stage4s_boss_walk_vx(own(slot)->direction);
    object_apply_velocity_x(slot);
}

/* @routine 088A:788 (AF88): near the screen's sides it bounces (state 9); else after its wait the next move, picked by its health and
   a random number.
   @routine 088B:22D State9AndTurnBack088B */
static void next_move(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage4sBoss *b = own(slot);
    uint8_t row;

    if (object_x_screen(o) != 0 || object_px_x_in_screen(o) < 0x0E || object_px_x_in_screen(o) >= 0xF2) {
        o->state = 9;
        o->substate = 0;
        return;
    }
    if (--b->wait != 0)
        return;
    restart_list(o);
    o->substate = 0;
    b->moves++;
    b->wait = stage4s_boss_move_wait(b->moves);
    row = (uint8_t)((o->health >> 1) & 0xF0u);
    o->state = stage4s_boss_move_state(stage4s_boss_move_pick((uint8_t)(row + (next_random(&g.random) & 0x0Fu))));
}

/* @routine 088A:8E8 (B0E8): a random flight.
   @routine 088B:0E8 SpeedFromRandomRow */
static void random_flight(Object *o)
{
    Stage4sSpeed s = stage4s_boss_flight(next_random(&g.random) & 0x07u);

    o->vx = s.vx;
    o->vy = s.vy;
}

/* @routine 088A:941 (B141): off the first screen, or within 16 pixels of its top or its sides, it is stunned (sounds $54 and 2) and
   bounces (state $0A).
   @routine 088B:141 LeaveWhenOff088B */
static void bounds_check(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((object_x_screen(o) | object_y_screen(o)) == 0 && object_px_y_in_screen(o) >= 0x10 && object_px_x_in_screen(o) >= 0x10
        && object_px_x_in_screen(o) < 0xF0)
        return;
    sound_play(STRUCK_SOUND);
    sound_play(LAND_SOUND);
    echoes_mode(STAGE4S_ECHO_HIDDEN);
    restart_list(o);
    own(slot)->count = 0x10;
    o->state = 0x0A;
}

/* @routine 088A:92E (B12E): landed, it stands (state 3, sound 2); else the bounds check. */
static void land_or_check(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (landed(slot)) {
        echoes_mode(STAGE4S_ECHO_HIDDEN);
        o->state = 3;
        sound_play(LAND_SOUND);
        return;
    }
    bounds_check(slot);
}

/* @routine 088A:A38 (B238) and 088A:A40 (B240): back in from an edge: (from the bottom also a Y speed of -8) a count of 2 and an X
   speed towards the middle, moved once.
   @routine 088B:238 RiseAcross088B */
static void back_in(unsigned slot, bool from_bottom)
{
    Object *o = &g.objects[slot];

    if (from_bottom)
        o->vy = (int16_t)0xF800;
    own(slot)->count = 2;
    o->vx = stage4s_boss_return_vx(object_px_x_in_screen(o) >= 0x80 ? 1u : 0u);
    object_apply_velocity(slot);
}

/* State $0A, @routine 088A:979 (B179): kept inside the edges (frame $20 at the top, $1F at a side, facing in); after its count it
   turns back in, by a random pick or towards the middle.
   @routine 088B:21D TurnAroundInState9
   @routine 088B:225 FallBackInState9
   @routine 088B:240 SpeedBySideOfScreen
   @routine 088B:25B NearPlayerThenPlaceOrState11
   @routine 088B:179 CircleOrChoose088B */
static void bounce(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage4sBoss *b = own(slot);
    uint8_t pick;

    if (object_y_screen(o) != 0 || object_px_y_in_screen(o) < 0x10) {
        object_set_px_y(o, 0x0010);     /* the whole pixel: screen 0, low byte $10; the fraction stays */
        o->frame = 0x20;
        return;
    }
    if (object_x_screen(o) == 0xFF || (object_x_screen(o) != 1 && object_px_x_in_screen(o) < 0x10)) {
        o->frame = 0x1F;
        o->facing_left = 1;
        object_set_px_x(o, 0x0010);     /* the whole pixel: screen 0, low byte $10 */
        return;
    }
    if (object_x_screen(o) == 1 || object_px_x_in_screen(o) >= 0xF0) {
        o->frame = 0x1F;
        o->facing_left = 0;
        object_set_px_x(o, 0x00EE);     /* the whole pixel: screen 0, low byte $EE */
        return;
    }
    if (--b->count != 0)
        return;
    b->count = 0x10;
    restart_list(o);
    o->substate = 0;
    if (object_px_y_in_screen(o) >= 0x88) {
        back_in(slot, true);
        return;
    }
    pick = stage4s_boss_bounce_pick(next_random(&g.random) & 0x0Fu);
    switch (pick) {
    case 0:
        o->state = 9;
        object_negate_velocity_x(slot);
        break;
    case 1:
        o->state = 9;
        object_negate_velocity_y(slot);
        break;
    case 2:
        o->state = 9;
        object_negate_velocity_x(slot);
        object_negate_velocity_y(slot);
        break;
    case 3:
        if (object_distance_x(slot).distance >= 0x60 || object_distance_y(slot).distance >= 0xA0)
            o->state = 0x0B;
        else
            back_in(slot, false);
        break;
    case 4:
        back_in(slot, false);
        break;
    /* The original's table has 5 entries (0 to 4), each named by a case above; a bounce choice past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: bounce: bounce choice %u is past its table of 5 entries\n", (unsigned)pick);
        exit(1);
    }
}

/* State $0C's flight, @routine 088B:340: moved, it turns back off the edges of the first screen. */
static void fly_in_box(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_apply_velocity(slot);
    if (object_px_x_in_screen(o) < 0x10) {
        object_set_px_x_in_screen(o, 0x10);
        object_negate_velocity_x(slot);
    } else if (object_px_x_in_screen(o) >= 0xF0) {
        object_set_px_x_in_screen(o, 0xEF);
        object_negate_velocity_x(slot);
    } else if (object_px_y_in_screen(o) < 0x10) {
        object_set_px_y_in_screen(o, 0x10);
        object_negate_velocity_y(slot);
    } else if (object_px_y_in_screen(o) >= 0xC0) {
        object_set_px_y_in_screen(o, 0xBE);
        object_negate_velocity_y(slot);
    }
}

/* @routine 088B:458 (B458): its swoop's angle kept to the lower half's sides. */
static uint8_t clamp_swoop_angle(uint8_t a)
{
    if (a >= 0xC0)
        return a >= 0xE0 ? a : 0xE0;
    if (a < 0x40)
        return 0;
    if (a < 0x80)
        return 0x80;
    if (a < 0xA0)
        return a;
    return 0xA0;
}

static uint8_t angle_to(unsigned slot, uint16_t to_x, uint16_t to_y)
{
    const Object *o = &g.objects[slot];

    return angle_from_delta((int16_t)(uint16_t)(to_x - object_px_x(o)), (int16_t)(uint16_t)(to_y - object_px_y(o)));
}

static uint8_t angle_to_player(unsigned slot)
{
    const Object *player = &g.objects[0];

    return angle_to(slot, object_px_x(player), object_px_y(player));
}

/* @routine 088B:543, 088B:55B: three bobbers (from slot $30) and sixteen thrown pieces (from slot $20), numbered, at its place. The
   original did not test the finder's answer: with none free it started them in slot $40.
   @routine 088B:084 StartFallWithFrame21
   @routine 088B:098 FallThenSoundAtPeak
   @routine 088B:0AC StepListIndex0AThenSpawn */
static void send_numbered(unsigned slot, uint8_t kind, unsigned first, unsigned count)
{
    for (unsigned n = 0; n < count; n++) {
        int found = object_find_free(first, 0x40u);
        unsigned to = found < 0 ? NO_FREE_SLOT : (unsigned)found;

        object_start_at_place(kind, slot, to);
        OBJECT_OWN(Stage4sEcho, &g.objects[to])->mode = (uint8_t)n;   /* their place 0: their number */
    }
}

/* @routine 088C:472 (BC72): a step of eating its graphics away: random masks (0 for the last row), and for each of eight rows two
   entries of the table the step picks, four words each sixteen apart, ANDed with the row's mask.
   @routine 088C:4B0 FourMaskedRows088C (the four words, sixteen apart, from one table entry's address; none when the entry has no address)
   @routine 088C:4DB AndVramWithMask088C */
static void erase(uint8_t step)
{
    uint8_t *mask = g.stage_mask_buffer;  /* the eight masks of this step, in the stage's mask scratch */
    uint8_t base = (uint8_t)(step + 9u);
    unsigned table = (base >> 7) & 1u;

    for (unsigned x = 7; x >= 1; x--)
    {
        uint8_t stepped = next_random(&g.random);      /* the step first, then the generator's third byte as it is after it */

        mask[x] = (uint8_t)(stepped | random_third_byte(g.random));
    }
    mask[0] = 0;
    for (int x = 7; x >= 0; x--) {
        uint8_t place = (uint8_t)(base + (unsigned)x);
        unsigned entry = (place >> 3) & 0x0Eu;      /* the entry's number (the original's offset is twice it) */

        for (unsigned e = 0; e < 2; e++, entry++) {
            for (unsigned k = 0; k < 4; k++) {
                bool present;
                TileWord at = stage4s_boss_erase_word(table, entry, (place & 0x0Fu) + 0x10u * k, &present);
                uint16_t word;

                if (!present)
                    break;
                word = (uint16_t)(tile_word(at.tile, at.word) & (uint16_t)(mask[x] * 0x0101u));
                tile_words_put(at.tile, at.word, &word, 1);
            }
        }
    }
}

/* ---- its states ---- */

/*
 * @routine 088A:71E PlaySoundTwo
 * @routine 088B:285 SoundThenAimRandomLength
 * @routine 088B:573 CountDown088B_573
 * @routine 088B:4F6 AimAtPlayer088B
 * @routine 088B:4DD FallThenLandCall088B
 * @routine 088B:2AF FallWithRow6_088B
 * @routine 088B:477 FlyRow16_088B
 * @routine 088B:50F LandWithBurst088B
 * @routine 088B:60F DotsUntil37_088B
 * @routine 088B:640 DotsUntilB7ThenHand088B
 * @routine 088B:129 LandWithRow4_088B
 * @routine 088B:5D5 LandAtB5_088B
 * @routine 088B:5FC StartWhenSlot18Ready088B
 * @routine 088B:630 WhenSlot20Ready088B
 * @routine 088B:3B9 AccelUntilStill088B
 * @routine 088B:4A3 AimAtPoint088B
 */
static void run_state(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage4sBoss *b = own(slot);
    const Object *player = &g.objects[0];
    FrameStep step;
    int to;

    switch (o->state) {
    case 0:                             /* @routine 088A:699: its record, the trail filled, its helpers in slots $11 to $15 */
        (void)object_load_record(slot);
        b->quiet = 0;
        o->vy = 0;
        b->wait = 0x30;
        g.stage_flags |= 0x04u;
        memset(g.trail_x_history, object_px_x_in_screen(o), sizeof g.trail_x_history);
        memset(g.trail_y_history, object_px_y_in_screen(o), sizeof g.trail_y_history);
        for (unsigned t = HELPER_FIRST; t < HELPER_END; t++) {
            object_clear(t);
            object_start_at_place(stage4s_boss_helper_kind(t - HELPER_FIRST), slot, t);
        }
        break;
    case 1:                             /* @routine 088A:6DF: falls to the first screen, then as state 2 */
        o->frame = 0x0A;
        if (o->substate == 0) {
            object_apply_gravity(slot);
            object_apply_velocity(slot);
            if (object_y_screen(o) == 0)
                o->substate++;
            break;
        }
        /* fall through */
    case 2:                             /* @routine 088A:703: lands */
        o->frame = 0x0A;
        b->land_wait = 0x10;
        if (landed(slot)) {
            echoes_mode(STAGE4S_ECHO_HIDDEN);
            o->state++;                 /* INC8(state) (calls_b15.c:468 FrameLandCall088A): from state 1 the landing makes state 2, and state 2 lands again */
            sound_play(LAND_SOUND);
        }
        break;
    case 3:                             /* @routine 088A:724: crouches $10 frames */
        o->frame = 0x0C;
        if (--b->land_wait != 0)
            break;
        b->land_wait = 0x10;
        o->state++;
        break;
    case 4:                             /* @routine 088A:737: walks; near the player, state 5 */
        walk(slot);
        b->direction = o->facing_left;
        if (object_distance_x(slot).distance >= 0x6C)
            next_move(slot);
        else
            o->state = 5;
        break;
    case 5:                             /* @routine 088B:016: walks away; far off, state 4 */
        walk(slot);
        b->direction = (uint8_t)(o->facing_left ^ 1u);
        if (object_distance_x(slot).distance >= 0xB0)
            o->state = 4;
        else
            next_move(slot);
        break;
    case 6:                             /* @routine 088B:031 */
        if (step_list(slot, 1) != FRAME_LIST_ENDED)
            break;
        restart_list(o);
        o->state = 5;
        break;
    case 7:                             /* @routine 088B:044 */
        if (o->substate == 0) {
            o->substate++;
            if (object_distance_x(slot).distance >= 0x50)
                o->state = 6;
            break;
        }
        if (step_list(slot, 4) != FRAME_LIST_ENDED)
            break;
        restart_list(o);
        o->state = 5;
        break;
    case 8:                             /* @routine 088B:06C: a hop, sound $9A at its top, then a shot (kind $23) at frame $24 */
        switch (o->substate) {
        case 0:
            o->vx = 0;
            o->vy = (int16_t)0xFD00;    /* whole: the hop (state 8) is picked by next_move from the walk (states 4, 5), where both speeds are 0 as above */
            o->frame = 0x21;
            o->substate++;
            break;
        case 1:
            object_apply_gravity(slot);
            object_apply_velocity(slot);
            if (o->vy < 0)
                break;
            sound_play(0x9A);
            o->substate++;
            break;
        case 2:
            step = step_list(slot, 5);
            if (step != FRAME_LIST_ENDED) {
                if (step != FRAME_CHANGED || o->frame != 0x24)
                    break;
                to = object_find_free(0x30u, 0x40u);
                if (to >= 0) {
                    object_start_at_place(KIND_SHOT, slot, (unsigned)to);
                    break;
                }
            }
            restart_list(o);
            o->state = 2;
            break;
        /* The original's table has 3 entries (0 to 2), each named by a case above; a substate past them indexes code bytes there, so the
         * original has no handler for it. */
        default:
            fprintf(stderr, "rondo: stage4s_kind_20 (state 8): substate %u is past its table of 3 entries\n", (unsigned)(o->substate));
            exit(1);
        }
        break;
    case 9:                             /* @routine 088B:0D3: a random flight with its echoes following */
        if (o->substate == 0) {
            echoes_mode(STAGE4S_ECHO_COPY);
            random_flight(o);
            restart_list(o);
            o->substate++;
            break;
        }
        (void)step_list(slot, 2);
        land_or_check(slot);
        break;
    case 0x0A:
        bounce(slot);
        break;
    case 0x0B:                          /* @routine 088B:26F: sound $2B and a swoop at the player; landing, it stands */
        if (o->substate == 0) {
            uint8_t angle;

            sound_play(0x2B);
            angle = angle_to_player(slot);
            object_set_velocity_from_angle(o, angle, stage4s_boss_swoop_speed(next_random(&g.random) & 0x03u));
            o->substate++;
            break;
        }
        (void)step_list(slot, 3);
        object_apply_velocity(slot);
        if (object_probe_terrain(0x09, slot, LAND_HEIGHT, PROBE_LOOK_PLAIN) & 0x01u) {
            sound_play(STRUCK_SOUND);
            sound_play(LAND_SOUND);
            o->vx = 0;
            o->vy = 0;
            o->state = 3;
            break;
        }
        bounds_check(slot);
        break;
    case 0x0C:                          /* @routine 088B:2E1: a long flight in the box with its echoes standing back */
        if (o->substate == 0) {
            sound_play(0x2B);
            echoes_mode(STAGE4S_ECHO_SHADOW);
            random_flight(o);
            b->dash_frames = (uint8_t)((next_random(&g.random) & 0x7Fu) + 0x40u);
            restart_list(o);
            o->substate++;
            break;
        }
        (void)step_list(slot, 3);
        if ((b->frames & 0x01u) == 0 && object_y_screen(o) == 0 && object_px_y_in_screen(o) < 0x90) {
            if (b->dash_frames == 0) {
                echoes_mode(STAGE4S_ECHO_COPY);
                sound_play(STRUCK_SOUND);
                o->vx = 0;
                o->vy = 0;
                o->state = 2;
                break;
            }
            b->dash_frames--;
        }
        fly_in_box(slot);
        break;
    case 0x0D:                          /* @routine 088B:37A: a leap with its echoes following */
        if (o->substate != 0) {
            land_or_check(slot);
            break;
        }
        echoes_mode(STAGE4S_ECHO_COPY);
        random_flight(o);
        object_set_vy_whole(o, -10);    /* the fraction stays: random_flight just set the Y speed with the table's fraction */
        o->frame = 8;
        o->substate++;
        break;
    case 0x0E:                          /* @routine 088B:396: a dash at the player, slowing to a stop */
        if (o->substate == 0) {
            o->facing_left = object_left_of_player(slot);
            o->vx = stage4s_boss_dash_vx(o->facing_left);
            o->substate++;
            break;
        }
        (void)step_list(slot, 6);
        if (o->frame == 0x0C)
            break;
        object_apply_velocity_x(slot);
        o->vx = (int16_t)(uint16_t)((uint16_t)o->vx + (uint16_t)stage4s_boss_dash_slow(o->facing_left));
        if (o->vx == 0) {
            o->state = 3;
            break;
        }
        bounds_check(slot);
        break;
    case 0x0F:                          /* @routine 088B:3F2: after its list, a dive at a point above the player, sound $2D */
        if (o->substate != 0) {
            (void)step_list(slot, 8);
            object_apply_velocity(slot);
            bounds_check(slot);
            break;
        }
        if (step_list(slot, 7) != FRAME_LIST_ENDED)
            break;
        {
            uint8_t angle = angle_to(slot, object_px_x(player), (uint16_t)(object_px_y(player) - 0x24u));

            object_set_velocity_from_angle(o, clamp_swoop_angle(angle), 0x0700);
        }
        o->facing_left = object_left_of_player(slot);
        sound_play(0x2D);
        o->substate++;
        break;
    case STATE_DEAD:                    /* @routine 088B:482 */
        g.keeps_last_point = 1;
        switch (o->substate) {
        case 0:                         /* flies at X $80, Y $20 */
            echoes_mode(STAGE4S_ECHO_COPY);
            object_set_velocity_from_angle(o, angle_to(slot, 0x0080, 0x0020), 0x0800);
            o->frame = 8;
            o->substate++;
            break;
        case 1:
            object_apply_velocity(slot);
            object_apply_gravity(slot);
            if (object_px_y_in_screen(o) < 0x18 || o->vy >= 0) {
                echoes_mode(STAGE4S_ECHO_HIDDEN);
                o->substate++;
            }
            break;
        case 2:                         /* dives at the player, its touch worth $24 */
            object_set_velocity_from_angle(o, angle_to_player(slot), 0x0480);
            o->touch_value = 0x24;
            o->substate++;
            break;
        case 3:                         /* landed: sound $30, bobbers and pieces, its touch worth $12 */
            o->frame = 0x0A;
            b->land_wait = 0x10;
            if (landed(slot)) {
                send_numbered(slot, KIND_BOBBER, 0x30u, 3);
                send_numbered(slot, KIND_THROWN, 0x20u, 16);
                echoes_mode(STAGE4S_ECHO_HIDDEN);
                sound_play(0x30);
                b->land_wait = 0x28;
                o->frame = 0x0B;
                o->touch_value = 0x12;
                o->substate++;
            }
            bounds_check(slot);
            break;
        case 4:
            if (--b->land_wait != 0)
                break;
            o->hitbox_on = 0;
            o->state = STATE_FALLEN;
            o->substate = 0;
            break;
        /* The original's table has 5 entries (0 to 4), each named by a case above; a substate past them indexes code bytes there, so the
         * original has no handler for it. */
        default:
            fprintf(stderr, "rondo: stage4s_kind_20 (state $10): substate %u is past its table of 5 entries\n", (unsigned)(o->substate));
            exit(1);
        }
        break;
    case STATE_STRUCK:                  /* @routine 088B:584: sound $9B, thrown back from the player */
        if (o->substate != 0) {
            land_or_check(slot);
            break;
        }
        sound_play(0x9B);
        o->vx = stage4s_boss_struck_vx(object_left_of_player(slot));
        o->vy = (int16_t)0xFE00;
        o->frame = 7;
        o->substate++;
        break;
    case STATE_FALLEN:                  /* @routine 088B:5B9: down at Y $B5, eaten away, then the pickup */
        switch (o->substate) {
        case 0:
            if (object_px_y_in_screen(o) < 0xB5) {
                o->frame = 0x0A;
                if (!landed(slot))
                    break;
            }
            sound_play(0x9C);
            restart_list(o);
            object_set_px_y_in_screen(o, 0xB5);
            o->substate++;
            break;
        case 1:
            if (step_list(slot, 9) != FRAME_LIST_ENDED)
                break;
            b->quiet = 1;
            b->erase_step = 0;
            o->substate++;
            break;
        case 2:
            if ((b->frames & 0x01u) != 0)
                break;
            erase(b->erase_step);
            if (++b->erase_step != 0x37)
                break;
            restart_list(o);
            o->substate++;
            break;
        case 3:
            if (step_list(slot, 10) != FRAME_LIST_ENDED)
                break;
            b->erase_step = 0x80;
            o->substate++;
            break;
        case 4:
            if ((b->frames & 0x01u) != 0)
                break;
            erase(b->erase_step);
            if (++b->erase_step != 0xB7)
                break;
            object_clear(PICKUP_SLOT);
            object_start_at_place(KIND_PICKUP, slot, PICKUP_SLOT);
            object_clear(slot);
            break;
        /* The original's table has 5 entries (0 to 4), each named by a case above; a substate past them indexes code bytes there, so the
         * original has no handler for it. */
        default:
            fprintf(stderr, "rondo: stage4s_kind_20 (state $12): substate %u is past its table of 5 entries\n", (unsigned)(o->substate));
            exit(1);
        }
        break;
    /* The original's table (088A:661, at $AE73) has 19 entries (0 to $12), each named by a case above; a state past them indexes code
     * bytes there, so the original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4s_kind_20: state %u is past its table of 19 entries\n", (unsigned)o->state);
        exit(1);
    }
}

/*
 * @routine 088A:56A RunAndRecordPath088A
 * WHAT IT DOES: Kind $20. Counts its frames; in some states faces the player; a hit of 5 or more in some states throws it back
 * (state $11, sound $54); dead (not yet in state $10 or $12) it goes to state $10 (sound $54, its echoes left behind, stopped); its
 * hitbox by its frame; its state; then its place goes to the front of its trail and, until it is eaten away, its frame starts list
 * channel 5's list $84 plus the frame.
 */
void stage4s_kind_20(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage4sBoss *b = own(slot);
    Stage4sHitbox box;

    b->frames++;
    if (stage4s_boss_faces_player(o->state))                                    /* @routine 088A:5AF */
        o->facing_left = object_left_of_player(slot);
    if (stage4s_boss_stunnable(o->state) && o->hit_taken >= 5) {               /* @routine 088A:5D8 */
        echoes_mode(STAGE4S_ECHO_HIDDEN);
        sound_play(STRUCK_SOUND);
        o->state = STATE_STRUCK;
        o->substate = 0;
    }
    if ((o->hit_status & 0x80u) != 0 && o->state != STATE_DEAD && o->state != STATE_FALLEN) {   /* @routine 088A:610 */
        sound_play(STRUCK_SOUND);
        echoes_left_behind();
        o->vx = 0;
        o->vy = 0;
        o->state = STATE_DEAD;
        o->substate = 0;
    }
    box = stage4s_boss_hitbox((uint8_t)(o->frame - 1u));                        /* @routine 088A:63F */
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    run_state(slot);
    memmove(&g.trail_x_history[1], &g.trail_x_history[0], TRAIL - 1u);
    memmove(&g.trail_y_history[1], &g.trail_y_history[0], TRAIL - 1u);
    g.trail_x_history[0] = object_px_x_in_screen(o);
    g.trail_y_history[0] = object_px_y_in_screen(o);
    if (b->quiet == 0)
        list_channel_start(LIST_CHANNEL_FRAME, LIST_KIND_FRAME, (uint8_t)(o->frame - 1u + LIST_FRAME_ONE));
}
