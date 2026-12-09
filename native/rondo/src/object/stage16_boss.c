/*
 * stage16_boss.c: stage 16's boss, kind $24 in slot $10 (the record's ChannelByFrame18DB, run as its woken kind $A4 too), written from
 * the reference C (src/rondo/object, each routine under its @routine tag). It waits for the scroll to stop at the level's X $100, shows itself (kind $26 at Y $5E,
 * the music again), stirs (kinds $26, $27, $28 and $29 sent in turn), leaps and rises, swings and arms itself (the three shields, kind
 * $25 in slots $11 to $13, and its hitbox), sinks to the floor and faces the player; then it paces (the table of its turns) and hops,
 * and at the edges of the room walks, throws glows (kind $27), darts (kind $2C) and a hopper (kind $2D). Struck dead in states 5 to
 * 7 it is state 8: it cries out (scripts and the shade, kind $2B in slot $40) and ends in the burst (kind $30).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage16_boss_tables.h"
#include "math/math.h"
#include "object/stage16_boss.h"
#include "system/channels.h"
#include "system/fault.h"
#include "system/progress.h"

#define KIND_SHIELD 0x25
#define KIND_FLICKER 0x26
#define KIND_GLOW 0x27
#define KIND_WAVER 0x28
#define KIND_EMITTER 0x29
#define KIND_DART 0x2C
#define KIND_HOPPER 0x2D
#define KIND_SPURT 0x2E
#define KIND_ORBITER 0x2F
#define KIND_BURST 0x30
#define KIND_BUBBLE 0x32

#define FLICKER_SLOT 0x18u              /* the flicker (kind $26) and the first glow (kind $27) */
#define GLOW_SLOT 0x33u                 /* the glow it spits (kind $27, start argument 0) and throws second (start argument 2) */
#define SHIELD_SLOT 0x11u               /* the shields $11 to $13, the orbiters $11 to $14 */
#define SHIELD_END 0x14u
#define ORBITER_END 0x15u
#define WAVER_SLOT 0x30u                /* the wavers $30 to $32, the emitters $30 and $31, the hopper and the burst $30 */
#define WAVER_END 0x33u
#define DART_SLOT 0x20u
#define SHADE_SLOT 0x40u                /* the shade over the screen (kind $2B) */
#define FREE_FIRST 0x40u                /* the slots the bubbles and the seekers find a free one in: $40 to $4F */
#define FREE_END 0x50u

#define DEAD_FLAG 0x80u
#define HIT_ON 2
#define BOSS_GAUGE 0x04u                /* g.stage_flags: the boss gauge runs */
#define KEEP_CD 0x10u                   /* g.stage_flags: keeps the CD playing */
#define FADE_BITS 0x18u
#define HIT_POINTS 500                  /* the points of its death (the original's packed decimal $0500) */
#define CHANNEL_LOOK 5u                 /* the list channels and the kind its lists start as */
#define CHANNEL_CUE 4u
#define LIST_KIND LIST_KIND_ONCE
#define SCRIPT_KIND 1u

#define FRAME_CUE_FIRST 0x52            /* the frame its cues start at */
#define STOPPED_AT_SCREEN 1             /* the scroll's stop: level X $100 */
#define STOPPED_AT_X 0x0100u
#define STEP_GLOW 7                     /* the list steps it throws at */
#define STEP_WAVERS 8
#define HIT_BOX_FIRST_STEP 6            /* its hitbox is on from this list step to the one before the last */
#define HIT_BOX_LAST_STEP 12
#define SPRITE_ATTR_HIDDEN 0x10
#define FLOOR_Y 0x78
#define ARRIVE_Y 0x4C
#define EDGE_LEFT 0x30                  /* the edges of its room it turns from (facing 0 and facing 1) */
#define EDGE_RIGHT 0xD0
#define WALK_FROM 0x40                  /* the walk's range: X $40 to $BF on the first screen */
#define WALK_TO 0xC0
#define ROUNDS 3

/* The entries each table has on the disc (the overlay at sector 18D9, base $A000), where the code or the next table begins. */
#define BOSS_STATES 9u                  /* $B1C0: nine pointers, then code */
#define ENTER_SUBSTATES 4u              /* $B1FB */
#define STIR_SUBSTATES 7u               /* $B2B6 */
#define LEAP_SUBSTATES 7u               /* $B475 */
#define ARM_SUBSTATES 3u                /* $B5C1 */
#define WALK_SUBSTATES 8u               /* $B829 */
#define DYING_SUBSTATES 6u              /* $B9B3: six pointers, the sixth ($BA7C) a bare return */
#define CUE_CHANNELS 14u                /* $B175: fourteen bytes, then code */
#define HIT_TIMES 16u                   /* $A27D, which pairs with $A26D sixteen bytes before (hit_handling.c:258-262): one for each hit taken */
#define FACINGS 2u                      /* $B4AB, $B6F6 and $B6FA: a word for each facing */
#define CYCLE_MASK 0x0Fu                /* the original takes the cycle count's low four bits (calls_b4.c:475, calls_b11.c:345) */
#define CHOICE_MASK 0x07u               /* and the choice count's low three (calls_b20.c:622) */

enum {
    STATE_START, STATE_ENTER, STATE_STIR, STATE_LEAP, STATE_ARM, STATE_PACE, STATE_HOP, STATE_WALK, STATE_DYING
};

static Stage16Boss *own(unsigned slot)
{
    return OBJECT_OWN(Stage16Boss, &g.objects[slot]);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static FrameStep step(unsigned slot, Stage16BossList list)
{
    return object_play_list(slot, stage16_boss_list(list));
}

static void to_state(Object *o, uint8_t state)
{
    o->state = state;
    o->substate = 0;
}

/* A new object of `kind` in slot `to` (emptied), where `slot` is. */
static void start_at(uint8_t kind, unsigned slot, unsigned to)
{
    object_clear(to);
    object_start_at_place(kind, slot, to);
}

/* The same, facing as `slot` does. */
static void start_facing(uint8_t kind, unsigned slot, unsigned to)
{
    start_at(kind, slot, to);
    g.objects[to].facing_left = g.objects[slot].facing_left;
}

/* ---- what its states from 5 on run first ---- */

/*
 * @routine 18DB:6FE SpawnAtRandom18DB
 * WHAT IT DOES: One time in 32 a kind $32 object where it is, in the first empty slot from $40 to $4F.
 * WAITS: no.
 */
static void spawn_at_random(unsigned slot)
{
    int to;

    if ((next_random(&g.random) & 0x1Fu) != 0)
        return;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to >= 0)
        object_start_at_place(KIND_BUBBLE, slot, (unsigned)to);
}

/*
 * @routine 18DB:71B HealthByFirstHit18DB
 * WHAT IT DOES: The first of slots $11 to $13 with a hit taken: if it is 5 or more, its hurt timer is half the table's byte for that
 * hit.
 * WAITS: no.
 */
static void health_by_first_hit(unsigned slot)
{
    for (unsigned n = SHIELD_SLOT; n < SHIELD_END; n++) {
        uint8_t hit = g.objects[n].hit_taken;

        if (hit == 0)
            continue;
        if (hit >= 5)
            g.objects[slot].hurt_timer = (uint8_t)(stage16_boss_hit_time(fault_index("stage16_boss.c health_by_first_hit", "hit time by the hit taken", hit, HIT_TIMES)) >> 1);
        return;
    }
}

/*
 * @routine 18DB:7EE SpawnInRow64_18DB
 * WHAT IT DOES: On an even count of its frames, a kind $2E object in the first empty slot from $40 to $4F, facing as it does.
 * WAITS: no.
 */
static void spawn_in_row(unsigned slot)
{
    int to;

    if ((own(slot)->frames & 0x01u) != 0)
        return;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    object_start_at_place(KIND_SPURT, slot, (unsigned)to);
    g.objects[to].facing_left = g.objects[slot].facing_left;
}

/* ---- state 0 ---- */

/*
 * @routine 18DB:1D2 LoadSpawnScript18DB
 * WHAT IT DOES: State 0. Its record, a kind $25 object (a shield, start argument 0) in slot $11, and script $82 in script slot 8.
 * WAITS: no.
 */
static void load_spawn_script(unsigned slot)
{
    (void)object_load_record(slot);
    start_at(KIND_SHIELD, slot, SHIELD_SLOT);
    script_slot_start(8, SCRIPT_KIND, 0x82);
}

/* ---- state 1: it shows itself ---- */

/*
 * @routine 18DB:203 StartAtLevelX100_18DB
 * WHAT IT DOES: When the scroll stands exactly at level X $100: the scroll's limit along X stops there, a wait of $60, on.
 * WAITS: no.
 */
static void enter_scroll_stop(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (scroll_level_x(0) != STOPPED_AT_X)
        return;
    /* the limit's high byte alone (leaf_b3.c:581) */
    g.scroll_x_max = scroll_limit_with_screen(g.scroll_x_max, STOPPED_AT_SCREEN);
    own(slot)->wait = 0x60;
    o->substate++;
}

/*
 * @routine 18DB:21D CountDown18DB_21D
 * WHAT IT DOES: Its wait counts down; at zero raster stage 4 and on.
 * WAITS: no.
 */
static void enter_raster(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    b->wait--;
    if (b->wait != 0)
        return;
    g.raster_stage = 4;
    o->substate++;
}

/*
 * @routine 18DB:22A ListThenSpawn26_18DB
 * WHAT IT DOES: Its list plays; at its end a kind $26 object in slot $18 (at Y low $5E), sound $91, on.
 * WAITS: no.
 */
static void enter_look(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (step(slot, S16B_LIST_LOOK) != FRAME_LIST_ENDED)
        return;
    start_at(KIND_FLICKER, slot, FLICKER_SLOT);
    sound_play(0x91);
    object_set_px_y_in_screen(&g.objects[FLICKER_SLOT], 0x5E);        /* the Y low byte alone (calls_b7.c:720-730) */
    o->substate++;
}

/*
 * @routine 18DB:260 StopMusicOnStep18DB
 * WHAT IT DOES: Until slot $18's list is at step 7 (and not at its start) its sprite attribute is $10. At step 7: no frame, list
 * $81 on channel 5, the music faded and the CD track again (the fade bits clear), the boss gauge running, state 2.
 * WAITS: no.
 */
static void enter_music(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t at = g.objects[FLICKER_SLOT].anim_step;

    if (at == 0)
        return;
    if (at != STEP_GLOW) {
        o->sprite_attr = SPRITE_ATTR_HIDDEN;
        return;
    }
    o->frame = 0;
    list_channel_start(CHANNEL_LOOK, LIST_KIND, 0x81);
    g.stage_flags |= KEEP_CD;
    sound_fade_music();
    g.stage_flags &= (uint8_t)~FADE_BITS;
    music_track_again();
    g.stage_flags |= BOSS_GAUGE;
    to_state(o, STATE_STIR);
}

/*
 * @routine 18DB:1E9 JumpByPhaseTable18DB1E9
 * WHAT IT DOES: State 1: the handler of its substate (the table at $B1FB, four).
 * WAITS: no.
 */
static void enter(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: enter_scroll_stop(slot); break;
    case 1: enter_raster(slot); break;
    case 2: enter_look(slot); break;
    case 3: enter_music(slot); break;
    default: fault("stage16_boss.c enter", "state 1 substate", g.objects[slot].substate, ENTER_SUBSTATES); break;
    }
}

/* ---- state 2: it stirs ---- */

/*
 * @routine 18DB:2C4 CountStateWhenHit18DB
 * WHAT IT DOES: Once hit (its hit status's bit 7), its state counts on with substate 0: true when it did.
 * WAITS: no.
 */
static bool count_state_when_hit(Object *o)
{
    if ((o->hit_status & DEAD_FLAG) == 0)
        return false;
    o->state++;
    o->substate = 0;
    return true;
}

/*
 * @routine 18DB:2D5 (the record names no routine here)
 * WHAT IT DOES: A wait of $40, on.
 * WAITS: no.
 */
static void stir_wait(unsigned slot)
{
    own(slot)->wait = 0x40;
    g.objects[slot].substate++;
}

/*
 * @routine 18DB:2DE CountThenDrop26_18DB
 * WHAT IT DOES: Its wait counts down; at zero its X low is one of eight places (a random pick) and its Y low $76, a kind $26 object
 * in slot $18 where it is, its cycle count up, on.
 * WAITS: no.
 */
static void stir_drop(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    b->wait--;
    if (b->wait != 0)
        return;
    /* the X and Y low bytes alone, the place one of eight by a random (calls_b8.c:282-285; the reader takes its low three bits) */
    object_set_px_x_in_screen(o, stage16_boss_drop_x(next_random(&g.random)));
    object_set_px_y_in_screen(o, 0x76);
    start_at(KIND_FLICKER, slot, FLICKER_SLOT);
    b->cycle++;
    o->substate++;
}

/*
 * @routine 18DB:30D StartWhenSlot18Step7_18DB
 * WHAT IT DOES: When slot $18's list is at step 7: frame 1, sprite attribute $10, a wait of $10, on.
 * WAITS: no.
 */
static void stir_appear(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[FLICKER_SLOT].anim_step != STEP_GLOW)
        return;
    o->frame = 1;
    o->sprite_attr = SPRITE_ATTR_HIDDEN;
    own(slot)->wait = 0x10;
    o->substate++;
}

/*
 * @routine 18DB:327 CountThenSound91_18DB
 * WHAT IT DOES: Its wait counts down; at zero sound $91 and the substate its cycle count's low four bits pick (4, or 6 on every
 * fourth turn).
 * WAITS: no.
 */
static void stir_cue(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    b->wait--;
    if (b->wait != 0)
        return;
    sound_play(0x91);
    o->substate = stage16_boss_after_cue(b->cycle & CYCLE_MASK);
}

/*
 * @routine 18DB:394 HitBoxByAnimationStep18DB
 * WHAT IT DOES: Its hitbox is on (2) with sprite attribute 0 only in list steps 6 to 11; else off with attribute $10.
 * WAITS: no.
 */
static void hitbox_by_step(Object *o)
{
    if (o->anim_step >= HIT_BOX_FIRST_STEP && o->anim_step < HIT_BOX_LAST_STEP) {
        o->hitbox_on = HIT_ON;
        o->sprite_attr = 0;
        return;
    }
    o->hitbox_on = 0;
    o->sprite_attr = SPRITE_ATTR_HIDDEN;
}

/*
 * @routine 18DB:3B1 SpitByStep18DB
 * WHAT IT DOES: At list step 7 a kind $27 object in slot $33; at step 8 sound $26 and a kind $28 object in each of slots $30 to $32;
 * each facing as it does.
 * WAITS: no.
 */
static void spit_by_step(unsigned slot)
{
    uint8_t at = g.objects[slot].anim_step;

    if (at == STEP_GLOW) {
        start_facing(KIND_GLOW, slot, GLOW_SLOT);
    } else if (at == STEP_WAVERS) {
        sound_play(0x26);
        for (unsigned to = WAVER_SLOT; to < WAVER_END; to++)
            start_facing(KIND_WAVER, slot, to);
    }
}

/*
 * @routine 18DB:34E ListSpitThenStart18DB
 * WHAT IT DOES: Its list plays; each new frame sets its hitbox and spits. At its end a kind $26 object (start argument 1) in slot
 * $18, on.
 * WAITS: no.
 */
static void stir_spit(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep s = step(slot, S16B_LIST_SPIT);

    if (s == FRAME_LIST_ENDED) {
        start_at(KIND_FLICKER, slot, FLICKER_SLOT);
        g.objects[FLICKER_SLOT].start_arg = 1;
        o->substate++;
        return;
    }
    if (s == FRAME_HELD)
        return;
    hitbox_by_step(o);
    spit_by_step(slot);
}

/*
 * @routine 18DB:3E8 RestartWithSlot18Step7_18DB
 * WHAT IT DOES: When slot $18's list is at step 7: no frame, substate 0.
 * WAITS: no.
 */
static void stir_restart(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[FLICKER_SLOT].anim_step != STEP_GLOW)
        return;
    o->frame = 0;
    o->substate = 0;
}

/*
 * @routine 18DB:43D StartByAnimationStep18DB
 * WHAT IT DOES: At list step 7 or 8 a kind $29 object (facing as it does) in slot $30 or $31, and sound $4D.
 * WAITS: no.
 */
static void start_by_step(unsigned slot)
{
    uint8_t at = g.objects[slot].anim_step;

    if (at != STEP_GLOW && at != STEP_WAVERS)
        return;
    start_facing(KIND_EMITTER, slot, WAVER_SLOT + (unsigned)(at - STEP_GLOW));
    sound_play(0x4D);
}

/*
 * @routine 18DB:3F9 ListWithChecksThenSpawn18DB
 * WHAT IT DOES: Its list plays; each new frame sets its hitbox and starts the emitters. At its end a kind $26 object (start argument
 * 1) in slot $18, and the substate back one.
 * WAITS: no.
 */
static void stir_emit(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep s = step(slot, S16B_LIST_SPIT_AGAIN);

    if (s == FRAME_LIST_ENDED) {
        start_at(KIND_FLICKER, slot, FLICKER_SLOT);
        g.objects[FLICKER_SLOT].start_arg = 1;
        o->substate--;
        return;
    }
    if (s == FRAME_HELD)
        return;
    hitbox_by_step(o);
    start_by_step(slot);
}

/*
 * @routine 18DB:296 FaceThenSubstate18DB
 * WHAT IT DOES: State 2. It faces the player; once hit, state 3. Else the handler of its substate (the table at $B2B6, seven).
 * WAITS: no.
 */
static void stir(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->facing_left = object_left_of_player(slot);
    if (count_state_when_hit(o))
        return;
    switch (o->substate) {
    case 0: stir_wait(slot); break;
    case 1: stir_drop(slot); break;
    case 2: stir_appear(slot); break;
    case 3: stir_cue(slot); break;
    case 4: stir_spit(slot); break;
    case 5: stir_restart(slot); break;
    case 6: stir_emit(slot); break;
    default: fault("stage16_boss.c stir", "state 2 substate", o->substate, STIR_SUBSTATES); break;
    }
}

/* ---- state 3: it leaps and rises ---- */

/*
 * @routine 18DB:483 LaunchByFacing18DB
 * WHAT IT DOES: Its hitbox off, its list restarted, frame $11, a wait of $20 and the X speed its facing gives, on.
 * WAITS: no.
 */
static void leap_launch(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->hitbox_on = 0;
    restart_list(o);
    o->frame = 0x11;
    own(slot)->wait = 0x20;
    o->vx = stage16_boss_launch_vx(fault_index("stage16_boss.c leap_launch", "launch speed by its facing", o->facing_left, FACINGS));
    o->substate++;
}

/*
 * @routine 18DB:4AF MoveThenStartFour18DB
 * WHAT IT DOES: It moves along X while its wait counts down; at zero a kind $2F object in each of slots $11 to $14, on.
 * WAITS: no.
 */
static void leap_orbiters(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    object_apply_velocity_x(slot);
    b->wait--;
    if (b->wait != 0)
        return;
    for (unsigned to = SHIELD_SLOT; to < ORBITER_END; to++)
        start_at(KIND_ORBITER, slot, to);
    o->substate++;
}

/*
 * @routine 18DB:4CA ListThenWait18DB
 * WHAT IT DOES: Its list plays; at its end a wait of $30, on.
 * WAITS: no.
 */
static void leap_list(unsigned slot)
{
    if (step(slot, S16B_LIST_LEAP) != FRAME_LIST_ENDED)
        return;
    own(slot)->wait = 0x30;
    g.objects[slot].substate++;
}

/*
 * @routine 18DB:4F1 AccelerateUp18DB
 * WHAT IT DOES: It moves along Y and its Y speed goes up by $0C a frame; once its Y low is under $4C, on.
 * WAITS: no.
 */
static void leap_rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_apply_velocity_y(slot);
    o->vy = (int16_t)(o->vy - 0x0C);
    if (object_px_y_in_screen(o) >= ARRIVE_Y)       /* the original tests the Y low byte alone (calls_b6.c:287) */
        return;
    o->substate++;
}

/*
 * @routine 18DB:510 DiveThenSound18DB
 * WHAT IT DOES: It moves along Y and its Y speed goes down by $18 a frame; once that is not negative sound $93, the shade (slot $40)
 * to state 2, a wait of $80, its bob at angle 0, on.
 * WAITS: no.
 */
static void leap_top(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    object_apply_velocity_y(slot);
    o->vy = (int16_t)(o->vy + 0x18);
    if (o->vy < 0)
        return;
    sound_play(0x93);
    g.objects[SHADE_SLOT].state = 2;
    b->wait = 0x80;
    b->swing = 0;
    o->substate++;
}

/* The bob of @routine 18DB:53C and @routine 18DB:575: Y speed $00E0 by the cosine of its angle (the product's high two bytes,
   calls_b19.c:239-253), a move along Y, the angle on by 4; true when its wait has counted out. */
static bool leap_swing(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    o->vy = scale_by_cosine(b->swing, 0x00E0);
    object_apply_velocity_y(slot);
    b->swing = (uint8_t)(b->swing + 4u);
    b->wait--;
    return b->wait == 0;
}

/*
 * @routine 18DB:53C SwingThenScript18DB
 * WHAT IT DOES: It bobs; when its wait counts out script $83 in script slot 4, a wait of $80, on.
 * WAITS: no.
 */
static void leap_script(unsigned slot)
{
    if (!leap_swing(slot))
        return;
    script_slot_start(4, SCRIPT_KIND, 0x83);
    own(slot)->wait = 0x80;
    g.objects[slot].substate++;
}

/*
 * @routine 18DB:575 SwingThenChannel18DB
 * WHAT IT DOES: It bobs; when its wait counts out list $82 on channel 5, no frame, state 4.
 * WAITS: no.
 */
static void leap_channel(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (!leap_swing(slot))
        return;
    list_channel_start(CHANNEL_LOOK, LIST_KIND, 0x82);
    o->frame = 0;
    to_state(o, STATE_ARM);
}

/*
 * @routine 18DB:463 JumpByPhaseTable18DB463
 * WHAT IT DOES: State 3: the handler of its substate (the table at $B475, seven).
 * WAITS: no.
 */
static void leap(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: leap_launch(slot); break;
    case 1: leap_orbiters(slot); break;
    case 2: leap_list(slot); break;
    case 3: leap_rise(slot); break;
    case 4: leap_top(slot); break;
    case 5: leap_script(slot); break;
    case 6: leap_channel(slot); break;
    default: fault("stage16_boss.c leap", "state 3 substate", g.objects[slot].substate, LEAP_SUBSTATES); break;
    }
}

/* ---- state 4: it arms itself and sinks ---- */

/*
 * @routine 18DB:5C7 RaiseArmed18DB
 * WHAT IT DOES: Frame $59, health $5C, pace 0, damage row 3, no hit status, hitbox on (2) at dx $E8, dy $F0, half width and height
 * $10; a kind $25 shield in each of slots $11 to $13 with start arguments 1 to 3; script $86 in script slot 5 and $84 in slot 4; no Y
 * speed; a wait of $40; on.
 * WAITS: no.
 */
static void arm_raise(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->frame = 0x59;
    o->health = 0x5C;
    o->pace = 0;
    o->damage_row = 3;
    o->hit_status = 0;
    o->hitbox_on = HIT_ON;
    o->hitbox_dx = -0x18;
    o->hitbox_dy = -0x10;
    o->hitbox_half_w = 0x10;
    o->hitbox_half_h = 0x10;
    for (unsigned to = SHIELD_SLOT; to < SHIELD_END; to++) {
        start_at(KIND_SHIELD, slot, to);
        g.objects[to].start_arg = (uint8_t)(to - SHIELD_SLOT + 1u);
    }
    script_slot_start(5, SCRIPT_KIND, 0x86);
    script_slot_start(4, SCRIPT_KIND, 0x84);
    o->vy = 0;
    own(slot)->wait = 0x40;
    o->substate++;
}

/*
 * @routine 18DB:63F CountDown18DB_63F
 * WHAT IT DOES: Its wait counts down; at zero on.
 * WAITS: no.
 */
static void arm_wait(unsigned slot)
{
    Stage16Boss *b = own(slot);

    b->wait--;
    if (b->wait == 0)
        g.objects[slot].substate++;
}

/*
 * @routine 18DB:648 SinkThenTurn18DB
 * WHAT IT DOES: Its list plays and it sinks (its Y speed up by $0C a frame, held at Y low $78 on the first screen). At the list's
 * end the boss gauge runs, it faces the player, a wait of $20, state 5.
 * WAITS: no.
 */
static void arm_sink(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (step(slot, S16B_LIST_SINK) == FRAME_LIST_ENDED) {
        g.stage_flags |= BOSS_GAUGE;
        o->facing_left = object_left_of_player(slot);
        own(slot)->wait = 0x20;
        to_state(o, STATE_PACE);
        return;
    }
    object_apply_velocity_y(slot);
    o->vy = (int16_t)(o->vy + 0x0C);
    if (object_px_y(o) >= FLOOR_Y && object_px_y(o) < 0x0100u)      /* Y high byte 0 and Y low byte at least $78 (calls_b30.c:179-185) */
        object_set_px_y_in_screen(o, FLOOR_Y);                      /* the Y low byte alone */
}

/*
 * @routine 18DB:5AF JumpByPhaseTable18DB5AF
 * WHAT IT DOES: State 4: the handler of its substate (the table at $B5C1, three).
 * WAITS: no.
 */
static void arm(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: arm_raise(slot); break;
    case 1: arm_wait(slot); break;
    case 2: arm_sink(slot); break;
    default: fault("stage16_boss.c arm", "state 4 substate", g.objects[slot].substate, ARM_SUBSTATES); break;
    }
}

/* ---- state 5: it paces ---- */

/*
 * @routine 18DB:6AA ChecksListThenNextState18DB
 * WHAT IT DOES: State 5. SpawnAtRandom18DB and HealthByFirstHit18DB, its list plays; when its wait counts out its list restarts and
 * its state is the one its cycle count's low four bits give (6 or 7), the count on, substate 0.
 * WAITS: no.
 */
static void pace(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    spawn_at_random(slot);
    health_by_first_hit(slot);
    (void)step(slot, S16B_LIST_PACE);
    b->wait--;
    if (b->wait != 0)
        return;
    restart_list(o);
    o->state = stage16_boss_cycle_state(b->cycle & CYCLE_MASK);
    b->cycle++;
    o->substate = 0;
}

/* ---- state 6: it hops ---- */

/*
 * @routine 18DB:735 HopThenFall18DB
 * WHAT IT DOES: State 6. SpawnAtRandom18DB and HealthByFirstHit18DB. Substate 0: it faces the player; its list plays; at its end the
 * X speed its facing gives and a Y speed of $FB00, on. After that its second list plays: it sends seekers (SpawnInRow64_18DB), its Y
 * speed goes down by $1D a frame and it moves; at Y low $78 on the first screen it stops dead. At that list's end it stops, its
 * list restarts, a wait of $18, and it goes back to state 5.
 * WAITS: no.
 */
static void hop(unsigned slot)
{
    Object *o = &g.objects[slot];

    spawn_at_random(slot);
    health_by_first_hit(slot);
    if (o->substate == 0) {
        o->facing_left = object_left_of_player(slot);
        if (step(slot, S16B_LIST_HOP_RISE) != FRAME_LIST_ENDED)
            return;
        o->vx = stage16_boss_hop_vx(fault_index("stage16_boss.c hop", "hop speed by its facing", o->facing_left, FACINGS));
        o->vy = -0x0500;
        o->substate++;
        return;
    }
    if (step(slot, S16B_LIST_HOP_FALL) == FRAME_LIST_ENDED) {
        o->vy = 0;
        restart_list(o);
        own(slot)->wait = 0x18;
        o->state--;
        o->substate = 0;
        return;
    }
    spawn_in_row(slot);
    o->vy = (int16_t)(o->vy + 0x1D);
    object_apply_velocity(slot);
    if (object_px_y(o) >= FLOOR_Y && object_px_y(o) < 0x0100u) {    /* Y high byte 0 and Y low byte at least $78 (calls_b35.c:608-614) */
        object_set_px_y_in_screen(o, FLOOR_Y);                      /* the Y low byte alone */
        o->vx = 0;
        o->vy = 0;
    }
}

/* ---- state 7: it walks and throws ---- */

/*
 * @routine 18DC:039 ChooseByEdge18DC
 * WHAT IT DOES: It faces the player. On the first screen, short of the edge its facing names (X low under $30 facing 0, under $D0
 * facing 1): its round count 0 and the substate its choice count's low three bits give (1 or 4), the count on. Else state 6, substate
 * 0, its cycle count back one.
 * WAITS: no.
 */
static void walk_choose(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);
    uint8_t edge;

    o->facing_left = object_left_of_player(slot);
    edge = o->facing_left == 0 ? EDGE_LEFT : EDGE_RIGHT;
    if (object_px_x(o) < edge) {        /* X high byte 0 and X low byte under the edge (calls_b20.c:614-626) */
        b->rounds = 0;
        o->substate = stage16_boss_choice(b->choices & CHOICE_MASK);
        b->choices++;
        return;
    }
    to_state(o, STATE_HOP);
    b->cycle--;
}

/*
 * @routine 18DC:082 ListThenSpawn27_18DC
 * WHAT IT DOES: Its list plays; at its end a kind $27 object (start argument 1, facing as it does) in slot $18, throwing set, on.
 * WAITS: no.
 */
static void walk_throw_first(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (step(slot, S16B_LIST_THROW_FIRST) != FRAME_LIST_ENDED)
        return;
    start_facing(KIND_GLOW, slot, FLICKER_SLOT);
    g.objects[FLICKER_SLOT].start_arg = 1;
    own(slot)->throwing = true;
    o->substate++;
}

/*
 * @routine 18DC:0B6 SpawnWhenSlot24Gone18DC
 * WHAT IT DOES: Once slot $18 is empty: sound $26, a kind $2C object (facing as it does, its start argument its round count) in slot
 * $20, a wait of $38, on.
 * WAITS: no.
 */
static void walk_dart(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[FLICKER_SLOT].kind != 0)
        return;
    sound_play(0x26);
    start_facing(KIND_DART, slot, DART_SLOT);
    g.objects[DART_SLOT].start_arg = own(slot)->rounds;
    own(slot)->wait = 0x38;
    o->substate++;
}

/*
 * @routine 18DC:0DF CountRoundsThenState6_18DC
 * WHAT IT DOES: Its wait counts down; at zero its round count on: under three, back to substate 2; else throwing cleared, state 6.
 * WAITS: no.
 */
static void walk_rounds(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    b->wait--;
    if (b->wait != 0)
        return;
    b->rounds++;
    if (b->rounds < ROUNDS) {
        o->substate = 2;
        return;
    }
    b->throwing = false;
    to_state(o, STATE_HOP);
}

/*
 * @routine 18DC:100 WalkInsideScreen18DC
 * WHAT IT DOES: On the first screen between X $40 and $BF its list plays and it walks at the X speed its facing gives. Outside that
 * its list restarts and on.
 * WAITS: no.
 */
static void walk_along(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_px_x(o) >= WALK_FROM && object_px_x(o) < WALK_TO) {  /* X high byte 0 and X low byte $40 to $BF (calls_b19.c:517-520) */
        (void)step(slot, S16B_LIST_PACE);
        o->vx = stage16_boss_walk_vx(fault_index("stage16_boss.c walk_along", "walk speed by its facing", o->facing_left, FACINGS));
        object_apply_velocity_x(slot);
        return;
    }
    restart_list(o);
    o->substate++;
}

/*
 * @routine 18DC:139 ListThenLaunch27_18DC
 * WHAT IT DOES: Its list plays; at its end sound $4C, a kind $27 object (start argument 2, facing as it does) in slot $33, throwing
 * set, on.
 * WAITS: no.
 */
static void walk_throw_second(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (step(slot, S16B_LIST_THROW_SECOND) != FRAME_LIST_ENDED)
        return;
    sound_play(0x4C);
    start_facing(KIND_GLOW, slot, GLOW_SLOT);
    own(slot)->throwing = true;
    g.objects[GLOW_SLOT].start_arg = 2;
    o->substate++;
}

/*
 * @routine 18DC:172 StartKind2DAt48_18DC
 * WHAT IT DOES: Once slot $33 is empty: a kind $2D object (facing as it does) in slot $30, a wait of $38, on.
 * WAITS: no.
 */
static void walk_hopper(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[GLOW_SLOT].kind != 0)
        return;
    start_facing(KIND_HOPPER, slot, WAVER_SLOT);
    own(slot)->wait = 0x38;
    o->substate++;
}

/*
 * @routine 18DC:190 CountThenState6_18DC
 * WHAT IT DOES: Its wait counts down; at zero throwing cleared, state 6.
 * WAITS: no.
 */
static void walk_end(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    b->wait--;
    if (b->wait != 0)
        return;
    b->throwing = false;
    to_state(o, STATE_HOP);
}

/*
 * @routine 18DC:011 CheckedJump18DC011
 * WHAT IT DOES: State 7. SpawnAtRandom18DB and HealthByFirstHit18DB, then the handler of its substate (the table at $B829, eight).
 * WAITS: no.
 */
static void walk(unsigned slot)
{
    spawn_at_random(slot);
    health_by_first_hit(slot);
    switch (g.objects[slot].substate) {
    case 0: walk_choose(slot); break;
    case 1: walk_throw_first(slot); break;
    case 2: walk_dart(slot); break;
    case 3: walk_rounds(slot); break;
    case 4: walk_along(slot); break;
    case 5: walk_throw_second(slot); break;
    case 6: walk_hopper(slot); break;
    case 7: walk_end(slot); break;
    default: fault("stage16_boss.c walk", "state 7 substate", g.objects[slot].substate, WALK_SUBSTATES); break;
    }
}

/* ---- state 8: it dies ---- */

/*
 * @routine 18DC:1BF SoundAndClearThree18DC
 * WHAT IT DOES: Throwing cleared, sound $92, no hitbox, slots $11 to $13 emptied, its list restarted, on.
 * WAITS: no.
 */
static void dying_clear(unsigned slot)
{
    Object *o = &g.objects[slot];

    own(slot)->throwing = false;
    sound_play(0x92);
    o->hitbox_on = 0;
    for (unsigned to = SHIELD_SLOT; to < SHIELD_END; to++)
        object_clear(to);
    restart_list(o);
    o->substate++;
}

/*
 * @routine 18DC:1DE ListThenTwoScripts18DC
 * WHAT IT DOES: Its list plays; at its end script $85 in script slot 4 and $87 in slot 5, a wait of $40, on.
 * WAITS: no.
 */
static void dying_scripts(unsigned slot)
{
    if (step(slot, S16B_LIST_DYING) != FRAME_LIST_ENDED)
        return;
    script_slot_start(4, SCRIPT_KIND, 0x85);
    script_slot_start(5, SCRIPT_KIND, 0x87);
    own(slot)->wait = 0x40;
    g.objects[slot].substate++;
}

/*
 * @routine 18DC:20B CountThenHold18DC
 * WHAT IT DOES: Its wait counts down; at zero no frame, a wait of $20, on.
 * WAITS: no.
 */
static void dying_hold(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    b->wait--;
    if (b->wait != 0)
        return;
    o->frame = 0;
    b->wait = 0x20;
    o->substate++;
}

/*
 * @routine 18DC:21C CountThenOutburst18DC
 * WHAT IT DOES: Its wait counts down; at zero script $86 in script slot 5, $88 in slot 4, list $8F on channel 4, the shade (slot $40)
 * on a state, frame $11, Y low $76, on.
 * WAITS: no.
 */
static void dying_outburst(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    b->wait--;
    if (b->wait != 0)
        return;
    script_slot_start(5, SCRIPT_KIND, 0x86);
    script_slot_start(4, SCRIPT_KIND, 0x88);
    list_channel_start(CHANNEL_CUE, LIST_KIND, 0x8F);
    g.objects[SHADE_SLOT].state++;
    o->frame = 0x11;
    object_set_px_y_in_screen(o, 0x76);        /* the Y low byte alone (calls_b10.c:414) */
    o->substate++;
}

/*
 * @routine 18DC:249 ListSoundThenSpawn30_18DC
 * WHAT IT DOES: Its list plays; at its step 2 (a new frame) sound $90. At its end a kind $30 object in slot $30, on.
 * WAITS: no.
 */
static void dying_burst(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep s = step(slot, S16B_LIST_BURST);

    if (s == FRAME_LIST_ENDED) {
        start_at(KIND_BURST, slot, WAVER_SLOT);
        o->substate++;
        return;
    }
    if (s == FRAME_HELD)
        return;
    if (o->anim_step == 2)
        sound_play(0x90);
}

/*
 * @routine 18DC:1A1 JumpByPhaseTable18DC1A1
 * WHAT IT DOES: State 8: the handler of its substate (the table at $B9B3, six; the sixth, $BA7C, is a bare return).
 * WAITS: no.
 */
static void dying(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: dying_clear(slot); break;
    case 1: dying_scripts(slot); break;
    case 2: dying_hold(slot); break;
    case 3: dying_outburst(slot); break;
    case 4: dying_burst(slot); break;
    case 5: break;                      /* the table's sixth entry is a bare return (jump_tables_b.c:2040) */
    default: fault("stage16_boss.c dying", "state 8 substate", g.objects[slot].substate, DYING_SUBSTATES); break;
    }
}

/* ---- every frame ---- */

/*
 * @routine 18DB:183 HitInStates5To7_18DB
 * WHAT IT DOES: In states 5 to 7, once hit (its hit status's bit 7): state 8, substate 0, and 500 points (an extra life when the
 * score crosses its mark).
 * WAITS: no.
 */
static void hit_in_states_5_to_7(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state < STATE_PACE || o->state >= STATE_DYING)
        return;
    if ((o->hit_status & DEAD_FLAG) == 0)
        return;
    to_state(o, STATE_DYING);
    if (score_add_points(HIT_POINTS))
        give_extra_life();
}

/*
 * @routine 18DB:153 ChannelByFrame18DB
 * WHAT IT DOES: Kind $24 in slot $10. Its frame count goes up, HitInStates5To7_18DB, then the handler of its state (the table at
 * $B1C0, nine: JumpByStateTable18DB1AE). Unless throwing, from frame $52 on its frame cues list channel 4's list (the table at $B175).
 * WAITS: no.
 */
void stage16_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16Boss *b = own(slot);

    b->frames++;
    hit_in_states_5_to_7(slot);
    switch (o->state) {
    case STATE_START: load_spawn_script(slot); break;
    case STATE_ENTER: enter(slot); break;
    case STATE_STIR: stir(slot); break;
    case STATE_LEAP: leap(slot); break;
    case STATE_ARM: arm(slot); break;
    case STATE_PACE: pace(slot); break;
    case STATE_HOP: hop(slot); break;
    case STATE_WALK: walk(slot); break;
    case STATE_DYING: dying(slot); break;
    default: fault("stage16_boss.c stage16_kind_24", "state", o->state, BOSS_STATES); break;
    }
    if (b->throwing || o->frame < FRAME_CUE_FIRST)
        return;
    list_channel_start(CHANNEL_CUE, LIST_KIND,
                       stage16_boss_channel(fault_index("stage16_boss.c stage16_kind_24", "cue list by its frame", (uint8_t)(o->frame - FRAME_CUE_FIRST), CUE_CHANNELS)));
}
