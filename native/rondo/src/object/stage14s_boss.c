/*
 * stage14s_boss.c: stage 14's secret route's boss, kind $21 (CountHitsThenState16CB). At the scroll's start it clears the room, rises with its scripts, floats down
 * swaying to the floor (the CD kept, the music faded), cries (scripts $83 to $86) and then flies between eight points, sending
 * kind $28 every $22 frames; at each patience's end it calls a helper (kind $23 or $27 in slot $16) and flies until it is gone,
 * spitting kind $22. Struck it smokes (kind $9C, sound $13), and in flight recoils to the floor. Dead it calls kind $2B (scripts $96
 * and $97), dissolves and becomes the stage's pickup (kind $29).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage14s_tables.h"
#include "math/math.h"
#include "object/stage14s.h"
#include "system/channels.h"
#include "video/video.h"

#define HELPER_SLOT 0x16u
#define KIND_SHOT 0x28
#define KIND_SMOKE 0x9C
#define KIND_SPIT 0x22
#define KIND_LAST 0x2B
#define KIND_PICKUP 0x29
#define DAMAGING_HIT 5
#define DEAD_FLAG 0x80u
#define HIT_ON 2
#define SCRIPT_KIND 1
#define FIRST_CLEARED_SLOT 0x11u        /* the room it clears at the scroll's start: slots $11 up to (not with) $4F */
#define END_CLEARED_SLOT 0x4Fu
#define POINTS 8u                       /* the points it flies to (the table's 8 entries of 4 bytes, then its list) */
#define CALL_KINDS 4u                   /* the kinds it calls by its calls made (the table's 4 entries, then code) */
#define PATTERNS_END 0x0Au              /* its dissolve walks patterns 0 up to (not with) 10 */
#define DISSOLVE_STEP 0x13u
#define DISSOLVE_WRAP 0x40u

enum { STATE_START, STATE_ENTER, STATE_FLY, STATE_CALL, STATE_RECOIL, STATE_DEAD };

static Stage14sBoss *own(unsigned slot)
{
    return OBJECT_OWN(Stage14sBoss, &g.objects[slot]);
}

static void point_stop(const char *where, unsigned point, unsigned limit)
{
    fprintf(stderr, "rondo: stage14s_boss.c %s: point %u is past the table's %u entries\n", where, point, limit);
    exit(1);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static FrameStep step(unsigned slot, Stage14sBossList list)
{
    return object_play_list(slot, stage14s_boss_list(list));
}

static void to_state(Object *o, uint8_t state)
{
    o->state = state;
    o->substate = 0;
}

/* ---- every frame ---- */

/* @routine 16CB:175: flying, every $22 frames a shot (kind $28) in a free slot from $30. */
static void shoot(unsigned slot)
{
    Stage14sBoss *b = own(slot);
    int to;

    if (g.objects[slot].state != STATE_FLY)
        return;
    if (b->shot_wait != 0) {
        b->shot_wait--;
        return;
    }
    b->shot_wait = 0x22;
    to = object_find_free(0x30, 0x40);
    if (to >= 0)
        object_start_at_place(KIND_SHOT, slot, (unsigned)to);
}

/* @routine 16CB:1C2: every eighth frame smoke (kind $9C, a random step 16 either way and up to 32 up, sound $13) in a free slot from
   $30. */
static void smoke(unsigned slot)
{
    Object *s;
    int to;

    if ((own(slot)->frames & 0x07u) != 0)
        return;
    to = object_find_free(0x30, 0x40);
    if (to < 0)
        return;
    object_start_at_place(KIND_SMOKE, slot, (unsigned)to);
    s = &g.objects[to];
    object_set_vx_whole(s, (int8_t)((int)(next_random(&g.random) & 0x1Fu) - 0x10));    /* calls_b12.c:372-375: the speeds' high bytes alone */
    object_set_vy_whole(s, (int8_t)((int)(next_random(&g.random) & 0x1Fu) - 0x20));
    object_apply_velocity((unsigned)to);
    sound_play(0x13);
}

/* @routine 16CB:195: after a strike it smokes $10 frames; a damaging hit (sound $8D) starts that, and in flight it recoils. */
static void struck(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sBoss *b = own(slot);

    if (b->smoke != 0) {
        smoke(slot);
        b->smoke--;
        return;
    }
    if (o->hit_taken < DAMAGING_HIT)
        return;
    b->smoke = 0x10;
    sound_play(0x8D);
    if (o->state == STATE_FLY)
        to_state(o, STATE_RECOIL);
}

/* @routine 16CB:1F4: dead before its death, not hit-tested, its death. */
static void check_dead(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & DEAD_FLAG) == 0 || o->state >= STATE_DEAD)
        return;
    to_state(o, STATE_DEAD);
    o->hitbox_on = 0;
}

/* @routine 16CB:46F: it flies on its list at its point, turning 2 at a time, speeding up ($10 a frame, to $01C0) when aimed within 4,
   else slowing to $0080. */
static void fly(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sBoss *b = own(slot);
    uint8_t target;

    if (b->point >= POINTS)
        point_stop("fly", b->point, POINTS);
    (void)step(slot, S14B_LIST_FLY);
    object_set_velocity_from_angle(o, b->angle, b->speed);
    object_apply_velocity(slot);
    target = angle_between(object_px_x(o), object_px_y(o), stage14s_boss_point_x(b->point), stage14s_boss_point_y(b->point));
    b->angle = (uint8_t)(turn_angle_toward(b->angle, target, 2) & 0xFEu);
    if ((uint8_t)(b->angle - target + 4u) < 8) {
        /* calls_b42.c:254: the cap is tested as the high byte at least 1 and the low byte at least $C0, each alone */
        if ((uint8_t)step_whole((int16_t)b->speed) >= 1 && step_fraction((int16_t)b->speed) >= 0xC0) {
            b->speed = 0x01C0;
            return;
        }
        b->speed = (uint16_t)(b->speed + 0x10u);
        return;
    }
    if (b->speed < 0x0080)
        return;
    b->speed = (uint16_t)(b->speed - 0x10u);
}

/* ---- state 1: it comes on ---- */

/* The float down's landing: at Y $B6 the CD kept and the music faded, sound $72, its cry's wait. */
static bool landed(unsigned slot)
{
    Object *o = &g.objects[slot];

    /* calls_b24.c:186,191 (and :227,232): the test and the write are on the Y's low byte alone */
    if (object_px_y_in_screen(o) < 0xB6)
        return false;
    g.stage_flags |= 0x10u;
    sound_fade_music();
    sound_play(0x72);
    o->substate = 7;
    object_set_px_y_in_screen(o, 0xB6);
    own(slot)->wait = 0x20;
    return true;
}

static void enter(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sBoss *b = own(slot);

    switch (o->substate) {
    case 0:                             /* @routine 16CB:24C: at the scroll's start the room cleared (slots $11 to $4E), a wait */
        if (scroll_level_x(0) != 0)
            break;
        for (unsigned n = FIRST_CLEARED_SLOT; n < END_CLEARED_SLOT; n++)
            object_clear(n);
        b->wait = 0x60;
        o->substate++;
        break;
    case 1:                             /* @routine 16CB:267: script $82 in slot 5, sound $25 */
        if (--b->wait != 0)
            break;
        script_slot_start(5, SCRIPT_KIND, 0x82);
        o->substate++;
        sound_play(0x25);
        break;
    case 2:                             /* @routine 16CB:27E: it rises on its list; then at X $7C, Y $26, frame 0 */
        if (step(slot, S14B_LIST_RISE) != FRAME_LIST_ENDED) {
            object_apply_velocity_y(slot);
            break;
        }
        object_set_px_x_in_screen(o, 0x7C);     /* the X's low byte alone (enemies_l6_stage16.c:280 writes x_lo only) */
        object_set_px_y(o, 0x0026);             /* the Y's screen byte ($00) and low byte ($26): the whole pixel */
        o->frame = 0;
        b->wait = 0x30;
        o->substate++;
        break;
    case 3:                             /* @routine 16CB:2D4: then sprite set 4, attribute $10, slowly down */
        if (--b->wait != 0)
            break;
        o->sprite_set = 4;
        o->sprite_attr = 0x10;
        b->wait = 0x40;
        o->vy = -0x0040;
        o->substate++;
        break;
    case 4:                             /* @routine 16CB:2F6: it floats; then its flip cleared, its sway from $40 */
        (void)step(slot, S14B_LIST_FLOAT);
        object_apply_velocity_y(slot);
        if (--b->wait != 0)
            break;
        o->sprite_flip = 0;
        b->angle = 0x40;
        o->substate++;
        break;
    case 5:                             /* @routine 16CB:315: it sways down one way ($0120 along its sway, turning back 2 a frame) */
        (void)step(slot, S14B_LIST_FLOAT);
        if (landed(slot))
            break;
        object_set_velocity_from_angle(o, b->angle, 0x0120);
        object_apply_velocity(slot);
        b->angle = (uint8_t)(b->angle - 2u);
        if (b->angle != 0xE0)
            break;
        b->angle = 0x40;
        o->substate++;
        break;
    case 6:                             /* @routine 16CB:373: and the other (turning on 2 a frame), then back */
        (void)step(slot, S14B_LIST_FLOAT);
        if (landed(slot))
            break;
        object_set_velocity_from_angle(o, b->angle, 0x0120);
        object_apply_velocity(slot);
        b->angle = (uint8_t)(b->angle + 2u);
        if (b->angle != 0xA0)
            break;
        b->angle = 0x40;
        o->substate--;
        break;
    case 7:                             /* @routine 16CB:3C8: landed, frame 1; then a leap up and frame 3 */
        o->frame = 1;
        if (--b->wait != 0)
            break;
        object_set_vx_whole(o, 0x12);
        object_set_vy_whole(o, -0x20);
        object_apply_velocity(slot);
        restart_list(o);
        o->frame = 3;
        o->substate++;
        break;
    case 8:                             /* @routine 16CB:3EE: its cry's list, then a wait of $48 */
        if (step(slot, S14B_LIST_CRY) != FRAME_LIST_ENDED)
            break;
        b->wait = 0x48;
        o->substate++;
        break;
    case 9:                             /* @routine 16CB:40B: it flies, its cries' scripts at their counts; then the fight */
        fly(slot);
        if (--b->wait == 0) {           /* @routine 16CB:437 */
            g.stage_flags &= (uint8_t)~0x18u;
            music_track_again();
            g.stage_flags |= 0x04u;
            b->angle = 0;
            o->hitbox_on = HIT_ON;
            to_state(o, STATE_FLY);
            break;
        }
        for (unsigned n = 0; n < 5; n++) {
            if (b->wait == stage14s_boss_cry_count(n)) {
                script_slot_start(5, SCRIPT_KIND, stage14s_boss_cry_script(n));
                break;
            }
        }
        break;
    default:
        /* the substate table at $B238 holds 10 words, substates 0 to 9; the next words are $96AD, $0D3E, which are not code */
        fprintf(stderr, "rondo: stage14s_boss.c enter: substate %u is past the 10 substates of the table\n", (unsigned)o->substate);
        exit(1);
    }
}

/* ---- states 2 and 3: the fight ---- */

/* @routine 16CB:453: it faces the player and flies; at its patience's end it calls (state 3). */
static void fight(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sBoss *b = own(slot);

    o->facing_left = object_left_of_player(slot);
    if (b->patience == 0) {
        b->patience = 0xE0;
        to_state(o, STATE_CALL);
        return;
    }
    b->patience--;
    fly(slot);
}

/* @routine 16CB:539: it calls the helper its calls made name (kind $23 or $27) into slot $16, then flies spitting (kind $22 every
   other frame in its wait's first part) until the helper is gone.
   @routine 16CB:56F HomeSpawningThenRest16CB */
static void call(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sBoss *b = own(slot);
    int to;

    switch (o->substate) {
    case 0: {                           /* @routine 16CB:54F */
        uint8_t kind;

        if (b->point >= CALL_KINDS)
            point_stop("call", b->point, CALL_KINDS);
        kind = stage14s_boss_call_kind(b->point);
        object_clear(HELPER_SLOT);
        object_start_at_place(kind, slot, HELPER_SLOT);
        b->point++;
        b->wait = 0x40;
        o->substate++;
        return;
    }
    case 1:
        break;
    default:
        /* the substate table at $B54B holds 2 words, substates 0 and 1; the next words are $18BC, $B936, which are not code */
        fprintf(stderr, "rondo: stage14s_boss.c call: substate %u is past the 2 substates of the table\n", (unsigned)o->substate);
        exit(1);
    }
    if (b->wait >= 0x20 && (b->frames & 0x01u) == 0) {  /* @routine 16CB:58F */
        to = object_find_free(0x30, 0x40);
        if (to >= 0)
            object_start_at_place(KIND_SPIT, slot, (unsigned)to);
    }
    fly(slot);
    if (b->wait != 0) {
        b->wait--;
        return;
    }
    if (g.objects[HELPER_SLOT].kind != 0)
        return;
    b->point--;
    to_state(o, STATE_FLY);
}

/* @routine 16CB:5A8: it recoils away from the player to the floor (Y $94), turns round, takes the other side's points, and its
   patience quarters. */
static void recoil(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sBoss *b = own(slot);

    if (o->substate == 0) {
        o->hitbox_on = 0;
        o->facing_left = object_left_of_player(slot);
        o->vx = stage14s_boss_recoil_vx(o->facing_left);
        o->vy = -0x0400;
        o->substate++;
        return;
    }
    object_apply_velocity(slot);
    o->vy = (int16_t)(o->vy + 0x20);
    /* enemies_l6_stage16.c:420,423: the test and the write are on the Y's low byte alone */
    if (o->vy < 0 || object_px_y_in_screen(o) < 0x94)
        return;
    object_set_px_y_in_screen(o, 0x94);
    o->hitbox_on = HIT_ON;
    o->facing_left ^= 1u;
    b->point ^= 2u;
    b->patience >>= 2;
    to_state(o, STATE_FLY);
}

/* ---- state 5: dead ---- */

/* @routine 16CA:235 and 16CA:260: of each pattern's 64 words, every fourth from the row the step's high bits name loses the bit its
   low bits name; the patterns walked are 0 up to PATTERNS_END (the reference hands them over in zero-page $26FF and $2700, which
   nothing else reads: grep of g.dissolve_first).
   @routine 16CB:61D JumpByPhaseKeepingPoint16CB61D */
static void dissolve(uint8_t step_now)
{
    unsigned row = step_now >> 4;
    uint16_t mask = (uint16_t)~(1u << (step_now & 0x0Fu));
    uint8_t pattern = 0;

    do {
        for (unsigned n = 0; n < STAGE14S_BOSS_PATTERN_WORDS; n++) {
            TileWord at;
            uint16_t word;

            if ((n & 3u) != row)
                continue;
            at = stage14s_boss_pattern_word(pattern, n);
            word = (uint16_t)(tile_word(at.tile, at.word) & mask);
            tile_words_put(at.tile, at.word, &word, 1);
        }
        pattern++;
    } while (pattern < PATTERNS_END);
}

static void dead(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sBoss *b = own(slot);
    int to;

    g.keeps_last_point = 1;
    switch (o->substate) {
    case 0:                             /* @routine 16CB:63C: frame 5, a wait of $80 */
        b->wait = 0x80;
        o->frame = 5;
        o->substate++;
        break;
    case 1:                             /* @routine 16CB:64A: script $96 in slot 5 and kind $2B in a free slot from $30 */
        if (--b->wait != 0)
            break;
        script_slot_start(5, SCRIPT_KIND, 0x96);
        to = object_find_free(0x30, 0x40);
        if (to < 0) {
            b->wait = 0;                /* the next try after 256 frames */
            break;
        }
        object_start_at_place(KIND_LAST, slot, (unsigned)to);
        b->wait = 0xC0;
        o->substate++;
        break;
    case 2:                             /* @routine 16CB:66F: script $97 */
        if (--b->wait != 0)
            break;
        script_slot_start(5, SCRIPT_KIND, 0x97);
        b->wait = 0xC0;
        o->substate++;
        break;
    case 3:                             /* @routine 16CB:686: it dissolves patterns 0 to 9 every other frame; then emptied, the pickup */
        if ((b->frames & 0x01u) == 0) { /* @routine 16CB:6A4 */
            dissolve(b->dissolve);
            b->dissolve = (uint8_t)((b->dissolve + DISSOLVE_STEP) % DISSOLVE_WRAP);     /* dissolve_b.c:97 wraps the phase at 64 */
        }
        if (--b->wait != 0)
            break;
        object_clear(slot);
        o->kind = KIND_PICKUP;
        o->state = 0;
        break;
    default:
        /* the substate table at $B634 holds 4 words, substates 0 to 3; the next word is $80A9, which is not code */
        fprintf(stderr, "rondo: stage14s_boss.c dead: substate %u is past the 4 substates of the table\n", (unsigned)o->substate);
        exit(1);
    }
}

/*
 * @routine 16CB:14B CountHitsThenState16CB
 * WHAT IT DOES: Counts its frames, shoots in flight, smokes and recoils when struck, goes to its death when dead; then its state (the
 * table at $B169).
 * WAITS: no.
 */
void stage14s_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14sBoss *b = own(slot);

    b->frames++;
    shoot(slot);
    struck(slot);
    check_dead(slot);
    switch (o->state) {
    case STATE_START:                   /* @routine 16CB:20E: its record, its flip $80, rising, patience $E0 */
        (void)object_load_record(slot);
        o->sprite_flip = 0x80;
        o->vy = -0x0180;
        b->patience = 0xE0;
        break;
    case STATE_ENTER: enter(slot); break;
    case STATE_FLY: fight(slot); break;
    case STATE_CALL: call(slot); break;
    case STATE_RECOIL: recoil(slot); break;
    case STATE_DEAD: dead(slot); break;
    default:
        /* the state table at $B169 holds 6 words, states 0 to 5; the next words are $A8BD, $C927, which are not code */
        fprintf(stderr, "rondo: stage14s_boss.c kind $21: state %u is past the 6 states of the table\n", (unsigned)o->state);
        exit(1);
    }
}
