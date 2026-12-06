/*
 * stage9s_flyer.c: stage 9's secret route's kind $27 (the record's HurtSoundsThenRunTable, sector 0F6B), written from the overlay's
 * bytes on the disc ($B38E to $B70A). At the scroll's third screen it rises to Y $40, sends five hanging things (kind $29 in slots
 * $11 to $15), then flies in loops and figure eights across the screen, dropping throwers (kind $2B) at intervals. Struck it sounds
 * $D2 (and with slot $10 nearly spent it dies at once); dead it circles down to Y $98 shedding debris, then sends seven shards
 * (kind $31 in slots $11 to $17).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage9s_tables.h"
#include "math/math.h"
#include "object/stage9s.h"
#include "system/channels.h"

#define KIND_HANGING 0xA9
#define KIND_THROWER 0xAB
#define KIND_DEBRIS 0x9C
#define KIND_SHARD 0xB1
#define DAMAGING_HIT 5
#define DEAD_FLAG 0x80u
#define HIT_ON 0x02u
#define STATE_DEAD 6
#define LIST_IDLE 0
#define LIST_RISE 2

typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* place 0: its frame list (@routine 0F6B:711) */
    uint8_t count;                      /* place 1: its wait */
    uint8_t drop_wait;                  /* place 2: frames to its next thrower; dead, its circle's angle (with place 3 below it) */
    uint8_t drop_reload;                /* place 3: the wait between throwers; dead, its circle's angle's fraction */
    uint8_t health_kept;                /* place 4: its health as it was */
    uint16_t circle;                    /* places 5 and 6: its death circle's angle, 8.8 (the original reused places 2 and 3, the throwers' waits, for it) */
    uint8_t unused_7;
    uint16_t swing;                     /* places 8 (fraction) and 9 (angle): its loop's angle, 8.8 */
    uint16_t bob;                       /* places 10 (angle) and 11 (fraction): its figure eight's up-down angle, 8.8 */
    uint8_t resume;                     /* place 12: the step it goes back to after dropping */
} Stage9sFlyer;
OBJECT_OWN_FITS(Stage9sFlyer);

static Stage9sFlyer *own(unsigned slot)
{
    return OBJECT_OWN(Stage9sFlyer, &g.objects[slot]);
}

static FrameStep step_own_list(unsigned slot)
{
    return object_play_list(slot, stage9s_list(own(slot)->list));
}

static int16_t scaled(uint32_t product)
{
    return (int16_t)(uint16_t)(product >> 8);
}

/* @routine 0F6B:395: struck alive, sound $D2; with slot $10's health under 8, that health 5 and it dead. */
static void hurt(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & DEAD_FLAG) != 0 || o->hit_taken < DAMAGING_HIT)
        return;
    sound_play(0xD2);
    if (g.objects[0x10].health >= 8)
        return;
    g.objects[0x10].health = 5;
    own(slot)->health_kept = 5;
    o->hit_status |= DEAD_FLAG;
}

/* @routine 0F6B:3C0: outside its death, dead: sound $D3, the death (state 6), not hit-tested, its kept health back; alive, its health
   kept. */
static void check_dead(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == STATE_DEAD)
        return;
    if ((o->hit_status & DEAD_FLAG) == 0) {
        own(slot)->health_kept = o->health;
        return;
    }
    sound_play(0xD3);
    /* the circle goes on from the angle the original read out of its two thrower waits: place 2 the angle, place 3 its fraction */
    own(slot)->circle = (uint16_t)(own(slot)->drop_wait << 8 | own(slot)->drop_reload);
    o->state = STATE_DEAD;
    o->substate = 0;
    o->hitbox_on = 0;
    o->health = own(slot)->health_kept;
}

/* ---- states 0 to 4: it comes on ---- */

/* @routine 0F6B:415: at the stage's sub-mode 1 and the scroll's third screen: the scroll's limit's low byte $80, raster stage 3,
   slots $40 to $43 emptied, rising. */
static void wait_for_screen(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.game_sub_mode != 1 || g.x_hi_screen[0] != 2)
        return;
    /* The limit as a whole: the only entry whose screen is 2 (the one this waits for) has x_max_high 2, and the limit's low byte is 0
       from the entry load (nothing writes it before this), so the limit becomes screen 2, pixel $80. */
    g.scroll_x_max = 0x0280;
    g.raster_stage = 3;
    for (unsigned n = 0x40; n < 0x44; n++)
        object_clear(n);
    o->vy = (int16_t)0xFF80;
    o->state++;
}

/* @routine 0F6B:44A: it rises to Y $40, then list 2. */
static void rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_apply_velocity_y(slot);
    if (object_px_y_in_screen(o) >= 0x40)
        return;
    own(slot)->list = LIST_RISE;
    o->state++;
}

/* @routine 0F6B:45D: at its list's end five hanging things (kind $29 numbered 0 to 4) in slots $11 to $15, frame 2, a wait of $C0. */
static void send_hanging(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t n = 0;

    if (step_own_list(slot) != FRAME_LIST_ENDED)
        return;
    for (unsigned to = 0x11; to != 0x16; to++, n++) {
        object_clear(to);
        object_start_at_place(KIND_HANGING, slot, to);
        g.objects[to].start_arg = n;
    }
    o->frame = 2;
    own(slot)->count = 0xC0;
    o->state++;
}

/* @routine 0F6B:488: then list 0, the throwers' waits $E0, a wait of $40; the music again, the boss gauge, hittable, sound $D1, script
   1 alone in script slot 3. */
static void wake(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sFlyer *f = own(slot);

    if (--f->count != 0)
        return;
    f->list = LIST_IDLE;
    f->resume = 1;
    f->drop_reload = 0xE0;
    f->drop_wait = 0xE0;
    f->count = 0x40;
    o->state++;
    g.stage_flags &= (uint8_t)~0x18u;
    music_track_again();
    g.stage_flags |= 0x04u;
    o->hitbox_on |= HIT_ON;
    sound_play(0xD1);
    (void)script_slot_start_sole(3, 1);
}

/* ---- state 5: its flight ---- */

/* @routine 0F6B:52F (its loop's X and Y): X speed $0120 by the cosine, Y speed $0050 by the sine of its loop's angle. */
static void loop_step_x(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->vx = scaled(scale_by_cosine((uint8_t)(own(slot)->swing >> 8), 0x0120));
    object_apply_velocity_x(slot);
}

/* The loop's angle turns back $70 (8.8); as its angle reaches $80 the loop is done: it is put at Y $40, X $B0 on the level, and
   true. */
static bool loop_turn(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sFlyer *f = own(slot);
    uint8_t before = (uint8_t)(f->swing >> 8);

    f->swing = (uint16_t)(f->swing + 0xFF90u);
    if ((uint8_t)(f->swing >> 8) == before || (uint8_t)(f->swing >> 8) != 0x80)
        return false;
    object_set_px_y_in_screen(o, 0x40);                 /* B: its Y screen is the level's (stream-born); only the place within it is set */
    o->y = (uint32_t)object_px_y(o) << 8;               /* its fraction 0 */
    f->swing = 0x8000;                                  /* the angle is $80 here (tested above), its fraction 0 */
    object_set_px_x_in_screen(o, (uint8_t)(0xB0u - scroll_px_in_screen(g.scroll_x[0])));
    o->x = (uint32_t)object_px_x(o) << 8;               /* its fraction 0 */
    return true;
}

/* @routine 0F6B:50B: the wait, then back to the step it came from. */
static void wait_then_resume(unsigned slot)
{
    Stage9sFlyer *f = own(slot);

    if (f->count == 0 || --f->count == 0)
        g.objects[slot].substate = f->resume;
}

/*
 * @routine 0F6B:4C9 StepListThenRunPhaseTable
 */
static void flight(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sFlyer *f = own(slot);
    bool drop = false;

    (void)step_own_list(slot);
    if (f->drop_wait == 0)
        drop = true;
    else if (--f->drop_wait == 0)
        drop = true;
    if (drop) {                         /* @routine 0F6B:723: a thrower (kind $2B) in a free slot from $30 */
        int to = object_find_free(0x30, 0x40);

        if (to >= 0) {
            object_start_at_place(KIND_THROWER, slot, (unsigned)to);
            f->resume = o->substate;
            o->substate = 0;
            f->count = 0x40;
            f->drop_wait = f->drop_reload;
        }
    }
    switch (o->substate) {
    case 0:
        wait_then_resume(slot);
        break;
    case 1:                             /* @routine 0F6B:51C: a loop from angle $80, throwers every $E0 */
        f->swing = 0x8000;
        f->drop_reload = 0xE0;
        o->substate++;
        break;
    case 2:                             /* @routine 0F6B:52F */
        loop_step_x(slot);
        o->vy = scaled(scale_by_sine((uint8_t)(f->swing >> 8), 0x0050));
        object_apply_velocity_y(slot);
        if (loop_turn(slot))
            o->substate++;
        break;
    case 3:                             /* @routine 0F6B:59E: a figure eight from angle $80, throwers every $80 */
        f->swing = 0x8000;
        f->drop_reload = 0x80;
        o->substate++;
        break;
    case 4:                             /* @routine 0F6B:5B1: Y speed $0100 by the sine of its bob, which turns on $01C0 */
        o->vy = scaled(scale_by_sine((uint8_t)(f->bob >> 8), 0x0100));
        object_apply_velocity_y(slot);
        f->bob = (uint16_t)(f->bob + 0x01C0u);
        loop_step_x(slot);
        if (loop_turn(slot))
            o->substate = 2;
        break;
    default:
        break;
    }
}

/* ---- state 6: dead ---- */

/* @routine 0F6B:698: its list; every eighth count debris (kind $9C) at random speeds in the first empty slot of $12 to $1F. */
static void shed(unsigned slot)
{
    Object *d;

    (void)step_own_list(slot);
    if ((g.wave_counter & 0x07u) != 0)
        return;
    for (unsigned to = 0x12; to < 0x20; to++) {
        if (g.objects[to].kind != 0)
            continue;
        object_clear(to);
        object_start_at_place(KIND_DEBRIS, slot, to);
        d = &g.objects[to];
        d->vx = (int16_t)(uint16_t)((uint16_t)(uint8_t)((next_random(&g.random) & 0x1Fu) - 0x0Fu) << 8);       /* object_clear emptied the slot: fractions 0 */
        object_apply_velocity_x(to);
        d->vy = (int16_t)(uint16_t)((uint16_t)(uint8_t)((next_random(&g.random) & 0x1Fu) - 0x0Fu) << 8);
        object_apply_velocity_y(to);
        return;
    }
}

static void dead(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9sFlyer *f = own(slot);

    switch (o->substate) {
    case 0:                             /* @routine 0F6B:64B RiseOrCircle0F6B */
        if (object_px_y_in_screen(o) >= 0x98) {
            OBJECT_OWN(Stage9sBoss, &g.objects[STAGE9S_BOSS_SLOT])->may_leap = 1;
            f->count = 0;
            (void)step_own_list(slot);
            o->substate++;
            return;
        }
        o->vx = scaled(scale_by_cosine((uint8_t)(f->circle >> 8), 0x0100));
        o->vy = 0x0080;
        f->circle = (uint16_t)(f->circle + 0x0280u);
        object_apply_velocity_x(slot);
        object_apply_velocity_y(slot);
        shed(slot);
        break;
    case 1:                             /* @routine 0F6B:6D4: after $80 counts, at frame 2: sound $19, seven shards in slots $11 to $17 */
        shed(slot);
        f->count++;
        if ((f->count & 0x80u) == 0 || o->frame != 2)
            break;
        sound_play(0x19);
        for (unsigned to = 0x11, n = 0; to != 0x18; to++, n++) {
            object_clear(to);
            object_start_at_place(KIND_SHARD, slot, to);
            g.objects[to].start_arg = (uint8_t)n;
        }
        o->frame = 0;
        o->substate++;
        break;
    default:                            /* @routine 0F6B:70A: nothing */
        break;
    }
}

/*
 * @routine 0F6B:38E HurtSoundsThenRunTable
 * @routine 0F6B:3EC JumpByStateTable0F6B3EC
 * WHAT IT DOES: Its hurt and death checks, then its state (the table at $B3FE).
 * WAITS: no.
 */
void stage9s_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];

    hurt(slot);
    check_dead(slot);
    switch (o->state) {
    case 0:                             /* @routine 0F6B:40C: its record, frame $0D */
        (void)object_load_record(slot);
        o->frame = 0x0D;
        break;
    case 1: wait_for_screen(slot); break;
    case 2: rise(slot); break;
    case 3: send_hanging(slot); break;
    case 4: wake(slot); break;
    case 5: flight(slot); break;
    case STATE_DEAD: dead(slot); break;
    default: break;
    }
}
