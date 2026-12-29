/*
 * stage2s_boss.c: stage 2's secret route's boss, kind $24 (the record's BossFrameRoutinesC, sector 05CB, and the routines its state
 * tables name), written from the overlay's bytes on the disc ($B13F to $B8E8). It comes on with its two followers (kind $26), walks,
 * turns, jumps, sweeps (sending kind $25) and throws (kind $28 into slot $13); dead, it sinks throwing pieces (kind $9E), dissolves
 * and becomes the stage's pickup (kind $22).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage2s_tables.h"
#include "math/math.h"
#include "object/stage2s.h"
#include "system/channels.h"
#include "system/fault.h"
#include "video/video.h"
#include "world/world.h"

#define FOLLOWER_A 0x11u
#define FOLLOWER_B 0x12u
#define KIND_FOLLOWER 0x26
#define KIND_BOUNCER 0x25
#define KIND_RUNNER 0x28
#define RUNNER_SLOT 0x13u
#define KIND_PIECE 0x9E
#define KIND_PICKUP 0x22
#define STATE_WALK 3
#define STATE_DEAD 5
#define BAND_LEFT 0x38                  /* the middle of the screen, where it fights */
#define BAND_RIGHT 0xC8
#define DEAD_FLAG 0x80u                 /* hit_status bit 7 */
#define LIST_CHANNEL 5
#define LIST_KIND LIST_KIND_ONCE
#define FRAME_LIST_BASE 0x81
#define HIT_ON 2
#define DISSOLVE_STEP 0x13u             /* the dissolve's phase moves on by this, round 64 phases */
#define DISSOLVE_PHASES 0x40u

#include "object/stage2s_boss_own.h"   /* its own state's view: Stage2sBoss */

static Stage2sBoss *own(unsigned slot)
{
    return OBJECT_OWN(Stage2sBoss, &g.objects[slot]);
}

static void restart_list(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* @routine 05CB:58D (the walk's sound): sound $29 every 32 frames. */
static void walk_sound(unsigned slot)
{
    if ((own(slot)->frames & 0x1Fu) == 0)
        sound_play(0x29);
}

/* @routine 05CB:3CA: whether it is off the first screen across or outside X $38 to $C7. */
static bool off_band(const Object *o)
{
    uint16_t x = object_px_x(o);

    return x < BAND_LEFT || x >= BAND_RIGHT;   /* a pixel from the second screen on is far past $C8 */
}

/* ---- state 0 and 1: the start ---- */

/* @routine 05CB:1ED: its record; slots $11 and $12 emptied and each given a follower at its place; a wait of $40. */
static void start(unsigned slot)
{
    (void)object_load_record(slot);
    object_clear(FOLLOWER_A);
    object_start_at_place(KIND_FOLLOWER, slot, FOLLOWER_A);
    object_clear(FOLLOWER_B);
    object_start_at_place(KIND_FOLLOWER, slot, FOLLOWER_B);
    own(slot)->count = 0x40;
}

/* @routine 05CB:209: the wait, then the next state. */
static void count_wait(unsigned slot)
{
    if (!world_room_is_his())
        return;
    if (--own(slot)->count == 0)
        g.objects[slot].state++;
}

/* ---- state 2: it comes on ---- */

/* @routine 05CB:212 JumpByPhaseTable05CB212: its sub-state picks the step. The sub-state is 0 to 6: it is 0 on entering the state
   and each step counts it on by one, the last (6) going on to state 3 with sub-state 0. */
static void enter(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage2sBoss *b = own(slot);

    switch (o->substate) {
    case 0:                             /* @routine 05CB:232: off to the left, slowly to the right */
        object_set_px_x(o, (uint16_t)-0x10);    /* 16 pixels left of the first screen; the fraction stays */
        object_set_px_y(o, 0x30);
        o->vx = 0x00C0;
        o->substate++;
        break;
    case 1:                             /* @routine 05CB:250: walks on to X $0120, then a leap's speed */
        (void)object_play_list(slot, stage2s_boss_list(BOSS_LIST_ENTER));
        object_apply_velocity_x(slot);
        if (object_x_screen(o) != 1 || object_px_x_in_screen(o) < 0x20)
            break;
        o->frame = 0;
        o->vx = (int16_t)0xFC00;
        o->vy = 0x0500;
        restart_list(o);
        o->substate++;
        break;
    case 2:                             /* @routine 05CB:296: waits for the scroll's level screen 2 */
        if (g.x_hi_screen[0] != 2 || world_fight_waits(o))
            break;
        b->count = 0x60;
        o->substate++;
        break;
    case 3:                             /* @routine 05CB:2A6: then $60 frames; sound $84, put at X $0110, Y $10 */
        if (--b->count != 0)
            break;
        sound_play(0x84);
        object_set_px_x(o, 0x0110);     /* the whole pixel */
        object_set_px_y(o, 0x10);
        o->substate++;
        break;
    case 4:                             /* @routine 05CB:2C6: swoops (X speed up $10, Y speed down $20 a frame) until above the screen */
        (void)object_play_list(slot, stage2s_boss_list(BOSS_LIST_SWOOP));
        object_apply_velocity(slot);
        o->vx = (int16_t)(uint16_t)((uint16_t)o->vx + 0x0010u);
        o->vy = (int16_t)(uint16_t)((uint16_t)o->vy - 0x0020u);
        if (object_y_screen(o) == 0 || object_px_y_in_screen(o) >= 0xC0)
            break;
        b->count = 0x40;
        o->substate++;
        break;
    case 5:                             /* @routine 05CB:316: $40 frames; hittable, put at X $F0, falls in to the left */
        if (--b->count != 0)
            break;
        o->hitbox_on = HIT_ON;
        object_set_px_x(o, 0x00F0);     /* the whole pixel */
        o->vx = (int16_t)0xFF20;
        o->vy = 0x0200;
        restart_list(o);
        if (world_joined())             /* till here he was in the far sky; the original's screen no longer moves in the fight, this one does */
            o->scroll_band &= (uint8_t)~OBJ_SCROLL_BAND_MASK;
        o->substate++;
        break;
    case 6:                             /* @routine 05CB:344: falls to Y $40; the stage's music again and the boss gauge on */
        walk_sound(slot);
        (void)object_play_list(slot, stage2s_boss_list(BOSS_LIST_WALK));
        object_apply_velocity(slot);
        if (object_y_screen(o) != 0 || object_px_y_in_screen(o) < 0x40)
            break;
        g.stage_flags &= (uint8_t)~0x18u;
        music_track_again();
        g.stage_flags |= 0x04u;
        o->state++;
        o->substate = 0;
        break;
    default:
        fault("stage2s boss enter", "substate", o->substate, 7);
        break;
    }
}

/* ---- state 3: the walk ---- */

/* @routine 05CB:3DE: the facing it wants: towards the screen's middle on the first screen, else towards the player. */
static uint8_t wanted_facing(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (object_x_screen(o) != 0)
        return object_left_of_player(slot);
    return (uint8_t)(((object_px_x_in_screen(o) >> 7) & 1u) ^ 1u);
}

/*
 * @routine 05CB:465: at its walk list's end: 0 walk on, 1 stop now, 2 count down. Begun off the band and off it now, it answers
 * 0 ($B472) without a test of its own, so the caller reads the band test's last result instead: walk on only for X within the
 * screen exactly $C8 on the first screen. Any other place is no 0 and no 1, and counts down.
 */
static unsigned walk_end(unsigned slot)
{
    const Object *o = &g.objects[slot];
    bool off = off_band(o);

    if (own(slot)->turned_off_band == 0)
        return off ? 1u : 2u;
    if (!off)
        return 2u;
    return object_px_x(o) == 0xC8 ? 0u : 2u;
}

/* @routine 05CB:3F3 and 05CB:47F: its turn list; at its end frame 5, facing the other way, and on. */
static void turn(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage2s_boss_list(BOSS_LIST_TURN)) != FRAME_LIST_ENDED)
        return;
    o->frame = 5;
    o->facing_left ^= 1u;
    o->substate++;
}

/*
 * @routine 05CB:382 CheckThenJump05CB382
 * The sub-state is 0 to 4: 0 on entering the state, counted on by one or two (0 to 2, 2 to 4), and the last (4) goes to state 4.
 */
static void walk(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage2sBoss *b = own(slot);

    walk_sound(slot);
    switch (o->substate) {
    case 0:                             /* @routine 05CB:3A1: 2 to 5 steps; turns unless it already faces where it wants */
        restart_list(o);
        o->substate++;
        b->count = (uint8_t)((next_random(&g.random) & 0x03u) + 2u);
        b->turned_off_band = off_band(o) ? 1u : 0u;
        if (wanted_facing(slot) == o->facing_left)
            o->substate++;
        break;
    case 1:
        turn(slot);
        break;
    case 2: {                           /* @routine 05CB:41C: walks; at each list's end stops or counts a step */
        unsigned end;

        o->vx = stage2s_boss_walk_speed(o->facing_left);
        object_apply_velocity_x(slot);
        if (object_play_list(slot, stage2s_boss_list(BOSS_LIST_WALK)) != FRAME_LIST_ENDED)
            break;
        end = walk_end(slot);
        if (end == 0)
            break;
        if (end != 1 && --b->count != 0)
            break;
        b->count = 1;
        o->substate++;
        if (object_left_of_player(slot) == o->facing_left)
            o->substate++;
        break;
    }
    case 3:
        turn(slot);
        break;
    case 4:                             /* @routine 05CB:49D: its walk list to the count's end, then the attack */
        if (object_play_list(slot, stage2s_boss_list(BOSS_LIST_WALK)) != FRAME_LIST_ENDED)
            break;
        if (--b->count != 0)
            break;
        o->state = 4;
        o->substate = 0;
        break;
    default:
        fault("stage2s boss walk", "substate", o->substate, 5);
        break;
    }
}

/* ---- state 4: the attacks ---- */

/* @routine 05CB:5C4: back to the walk (a random number is drawn and not used). */
static void back_to_walk(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)next_random(&g.random);
    o->substate = 0;
    restart_list(o);
    o->state = 3;
}

/* @routine 05CB:4B8 JumpByPhaseTable05CB4B8: its sub-state picks the step. The sub-state is 0 to 5: 0 on entering the state, then the
   attack the pick table gives (1, 4 or 5; 1 counts on to 2 and 3) and every attack ends back in state 3 with sub-state 0. */
static void attack(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage2sBoss *b = own(slot);
    FrameStep step;
    int to;

    switch (o->substate) {
    case 0:                             /* @routine 05CB:4D6: the next attack its count picks */
        restart_list(o);
        o->substate = stage2s_boss_attack_pick(b->attacks);
        b->attacks++;
        break;
    case 1:                             /* @routine 05CB:4F4: crouches; sound $85 and a jump */
        if (object_play_list(slot, stage2s_boss_list(BOSS_LIST_CROUCH)) != FRAME_LIST_ENDED)
            break;
        sound_play(0x85);
        o->vx = stage2s_boss_jump_vx(o->facing_left);
        o->vy = 0x0600;
        o->substate++;
        break;
    case 2:                             /* @routine 05CB:536: the jump (no touch hit), rising $30 a frame; touch hit 2 once falling above Y $78 */
        o->touch_hit = 0;
        (void)object_play_list(slot, stage2s_boss_list(o->vy < 0 ? BOSS_LIST_DROP : BOSS_LIST_RISE));
        object_apply_velocity(slot);
        o->vy = (int16_t)(uint16_t)((uint16_t)o->vy - 0x0030u);
        if (o->vy >= 0 || object_px_y_in_screen(o) >= 0x78)
            break;
        o->touch_hit = 2;
        o->substate++;
        break;
    case 3:                             /* @routine 05CB:59A: drifts, its speed halved every 8 frames until it is 0 or -1 */
        (void)object_play_list(slot, stage2s_boss_list(BOSS_LIST_DROP));
        object_apply_velocity(slot);
        if ((b->frames & 0x07u) != 0)
            break;
        object_halve_velocity(o);
        if (o->vy == 0 || o->vy == -1)
            back_to_walk(slot);
        break;
    case 4:                             /* @routine 05CB:5EE: the sweep: sound $2A at step 10, then a bouncer every 4 frames */
        step = object_play_list(slot, stage2s_boss_list(BOSS_LIST_SWEEP));
        if (step == FRAME_LIST_ENDED) {
            back_to_walk(slot);
            break;
        }
        if (step == FRAME_CHANGED && o->anim_step == 0x0A)
            sound_play(0x2A);
        if (o->anim_step < 0x0A || (b->frames & 0x03u) != 0)
            break;
        to = object_find_free_loose_wide();
        if (to < 0)
            break;
        object_start_at_place(KIND_BOUNCER, slot, (unsigned)to);
        g.objects[to].facing_left = o->facing_left;
        break;
    case 5:                             /* @routine 05CB:648: the throw: at frame $14 sound $86 and a runner into slot $13 */
        step = object_play_list(slot, stage2s_boss_list(BOSS_LIST_THROW));
        if (step == FRAME_LIST_ENDED) {
            back_to_walk(slot);
            break;
        }
        if (step != FRAME_CHANGED || o->frame != 0x14)
            break;
        sound_play(0x86);
        object_start_at_place(KIND_RUNNER, slot, RUNNER_SLOT);
        g.objects[RUNNER_SLOT].facing_left = o->facing_left;
        break;
    default:
        fault("stage2s boss attack", "substate", o->substate, 6);
        break;
    }
}

/* ---- state 5: dead ---- */

#define SINK_FLOOR 0xB8

/* @routine 05CB:706 SinkToB8_05CB: every fourth frame its Y speed gains $0E and it moves down, stopping at Y $B8. */
static void sink(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((own(slot)->frames & 0x03u) != 0)
        return;
    o->vy = (int16_t)(uint16_t)((uint16_t)o->vy + 0x000Eu);
    object_apply_velocity_y(slot);
    if (object_px_y_in_screen(o) < SINK_FLOOR)
        return;
    o->vy = 0;
    object_set_px_y_in_screen(o, SINK_FLOOR);
}

/* @routine 05CB:77F AttrByWork05CB: at three counts of its wait its sprite attribute changes. */
static void attr_by_count(unsigned slot)
{
    for (unsigned step = 0; step < STAGE2S_BOSS_ATTR_STEPS; step++) {
        if (own(slot)->count == stage2s_boss_attr_count(step)) {
            g.objects[slot].sprite_attr = stage2s_boss_attr(step);
            return;
        }
    }
}

/* @routine 05CB:79B ThrowOnCounts05CB: at eight frame counts (of 64) a piece at its place with that count's speeds, sound $18,
   moved once. */
static void throw_on_counts(unsigned slot)
{
    uint8_t now = own(slot)->frames & 0x3Fu;

    for (unsigned n = 0; n < STAGE2S_BOSS_THROWS; n++) {
        Object *piece;
        int to;

        if (now != stage2s_boss_throw_count(n))
            continue;
        to = object_find_free_loose_wide();
        if (to < 0)
            return;
        object_start_at_place(KIND_PIECE, slot, (unsigned)to);
        sound_play(0x18);
        piece = &g.objects[to];
        piece->vx = stage2s_boss_throw_vx(n);   /* whole: object_find_free emptied the slot, the fractions are 0 */
        piece->vy = stage2s_boss_throw_vy(n);
        object_apply_velocity((unsigned)to);
        return;
    }
}

/* @routine 05CC:01E EachOfPatterns05CC_01E (and 05CB:82D, 05CB:89F): of each of its 27 patterns' 64 words, every fourth from the row
   the step's high bits name loses the bit its low bits name.
   @routine 05CC:058 ErodePattern05CC058 (the routine at $B858 that EachOfPatterns05CC_01E runs for X 0 to 26: pattern X's address from the table at $B869)
   @routine 05CC:09F ErodeVramWords05CC09F (its 64 words, every fourth from the row) */
static void dissolve(uint8_t step)
{
    unsigned row = step >> 4;
    uint16_t mask = (uint16_t)~(1u << (step & 0x0Fu));

    for (unsigned pattern = 0; pattern < STAGE2S_BOSS_PATTERNS; pattern++) {
        for (unsigned n = 0; n < STAGE2S_BOSS_PATTERN_WORDS; n++) {
            TileWord at;
            uint16_t word;

            if ((n & 3u) != row)
                continue;
            at = stage2s_boss_pattern_word(pattern, n);
            word = (uint16_t)(tile_word(at.tile, at.word) & mask);
            tile_words_put(at.tile, at.word, &word, 1);
        }
    }
}

/* The sub-state is 0 to 6: set 0 on entering state 5, counted on by one, the last (6) stays. */
static void dead(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage2sBoss *b = own(slot);

    switch (o->substate) {
    case 0:                             /* @routine 05CB:6A0 ClearPairAndStop05CB: the followers gone, no longer hit-tested */
        object_clear(FOLLOWER_A);
        object_clear(FOLLOWER_B);
        o->hitbox_on = 0;
        o->vy = 0;
        restart_list(o);
        b->count = 0x40;
        o->substate++;
        break;
    case 1:
        o->substate++;
        break;
    case 2:                             /* @routine 05CB:6D0 StopAndFlag05CB: scroll entry 7's low byte 1 */
        /* scroll entry 7 is a flag here: stage 2 secret's one section loads it as 0 (its entry's screen 0) and nothing else writes it,
           so pixel 1 is its whole value */
        g.scroll_x[7] = (uint32_t)0x0001 << 8;
        o->vy = 0;
        restart_list(o);
        o->substate++;
        break;
    case 3:                             /* @routine 05CB:6F2 */
        sound_play(0x87);
        o->substate++;
        break;
    case 4:                             /* @routine 05CB:734 ListThenWait05CB: sinks through its list; a wait of $F0 */
        sink(slot);
        if (object_play_list(slot, stage2s_boss_list(BOSS_LIST_SINK)) != FRAME_LIST_ENDED)
            break;
        b->count = 0xF0;
        o->substate++;
        break;
    case 5:                             /* @routine 05CB:756 SinkThrowThenFall05CB */
        sink(slot);
        attr_by_count(slot);
        throw_on_counts(slot);
        if (b->count != 0)
            b->count--;
        if (object_px_y_in_screen(o) < SINK_FLOOR)
            break;
        o->vy = 0x0040;
        b->quiet = 1;
        o->substate++;
        break;
    case 6:                             /* @routine 05CB:7EF FallDissolvingThenBecome22_05CB */
        object_apply_velocity_y(slot);
        if ((b->frames & 0x03u) == 0) {
            b->dissolve = (uint8_t)((b->dissolve + DISSOLVE_STEP) % DISSOLVE_PHASES);
            dissolve(b->dissolve);
        }
        if (object_y_screen(o) != 1 || object_px_y_in_screen(o) < 0x10)
            break;
        object_clear(slot);
        o->kind = KIND_PICKUP;
        break;
    default:
        fault("stage2s boss dead", "substate", o->substate, 7);
        break;
    }
}

/* In a joined map the player can run from the fight. The original's screen stood still for it, and he never had to look for the boss: here it
   goes with the picture where it would be left behind out of the middle of it. */
static void keep_up(Object *o)
{
    int x = object_px_x_signed(o), went = g.speed_x[0];

    if (!world_joined() || o->state < STATE_WALK || o->state >= STATE_DEAD)
        return;
    if ((went > 0 && x < BAND_LEFT) || (went < 0 && x >= BAND_RIGHT))
        object_set_px_x(o, (uint16_t)(x + went));
}

/*
 * @routine 05CB:13F BossFrameRoutinesC
 * @routine 05CB:1A9 FlagThenHitsCompare
 * @routine 05CB:1B8 EnterState5WhenFlagged
 * @routine 05CB:1CF JumpByStateTable05CB1CF
 * WHAT IT DOES: Kind $24. Counts its frames; once dead (and not yet in state 5) goes to state 5; runs its state; then, until it has
 * sunk, a frame that names a list starts it on list channel 5. (The record's FlagThenHitsCompare, 05CB:1A9, reads and decides nothing.)
 * The state is 0 to 5: the record's load makes it 1, then the wait, the entry and the walk count it on to 4 (the attacks go back to
 * 3) and a hit sets 5.
 */
void stage2s_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t list;

    own(slot)->frames++;
    keep_up(o);
    if ((o->hit_status & DEAD_FLAG) != 0 && o->state < STATE_DEAD) {
        o->state = STATE_DEAD;
        o->substate = 0;
    }
    switch (o->state) {
    case 0: start(slot); break;
    case 1: count_wait(slot); break;
    case 2: enter(slot); break;
    case 3: walk(slot); break;
    case 4: attack(slot); break;
    case STATE_DEAD: dead(slot); break;
    default:
        fault("stage2s_kind_24", "state", o->state, 6);
        break;
    }
    if (own(slot)->quiet != 0 || o->frame == 0)
        return;
    list = stage2s_boss_frame_list((uint8_t)(o->frame - 1u));
    if (list != 0)
        list_channel_start(LIST_CHANNEL, LIST_KIND, (uint8_t)(list + FRAME_LIST_BASE));
}
