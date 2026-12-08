/*
 * stage9_bell.c: stage 9's bell (kind $22, in slot $11; the objects' overlay at sector 0EB9), which the player rides along the
 * planks: it drops in after a raft ride, rolls with his push, steps along the path's planks as the scroll passes them, pushes the
 * scroll down their slopes, throws barrels and scatters pieces, bounces and lands with debris. Written from the reference C
 * (src/rondo: calls_b46.c, calls_b38.c, calls_b35.c, calls_b37.c, calls_b9.c, calls_b6.c, leaf_b3.c, leaf_b4.c).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage9_tables.h"
#include "data/system_tables.h"
#include "math/math.h"
#include "object/item_views.h"
#include "object/stage9.h"
#include "object/terrain_grid.h"
#include "player/player.h"
#include <stdio.h>
#include <stdlib.h>

/* A state, substate or kind the routine has no case for stops the run with a message (it is not handled silently). */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u is past the last handled one (%u)\n", routine, what, value, limit);
    exit(1);
}


#define BELL_SECTION 4u                 /* the section whose lists it expands as it loads (as in stage 4's number) */
#define RIDER_FACING 0x01u              /* raft_rider bit 0: his facing; bit 1: he rode the raft */
#define RIDER_RODE 0x02u
#define BELL_DROP_VY 0x0300             /* its and his Y speed as it drops in */
#define PUSH_LINE 0x9Au                 /* the planks' line: it lands at Y low $9A */
#define DEBRIS_SOUND 0x23
#define DEBRIS_BELOW 0x08u              /* the debris starts 8 below it */
#define OFF_SCREEN_LOW 0x40u            /* below the first screen from Y low $40 it rests */
#define RIDE_FRAME 0x04
#define BOUNCE_VY ((int16_t)0xFD00)
#define LINE_BASE 0x9Au                 /* the line it lands on, from its X screen */
#define ROLL_FAST 0x0400                /* its X speeds */
#define ROLL_SLOW 0x00E0
#define ROLL_BACK_FROM 0x70u            /* from X low $70 it pushes the scroll back */
#define PUSH_HELD 0x01u                 /* player_push bit 0 */
#define PUSH_DOWN_SLOPE 0x04u           /* bit 2: he is on a slope already */
#define PUSH_RIDING 0x10u               /* bit 4 */
#define LOOP_STAYS_PUT 0x01u
#define FALL_OFF_VY 0x0380              /* past the path's end it falls */
#define PLANK_FIRST_FROM 0x70u          /* the first plank is reached at X low $70 */
#define END_SCROLL_UNDER 0x10u          /* the bell's end: the scroll's X low under $10, and ... */
#define SUB_MODE_END 0x04
#define BARRELS_FROM_SCREEN 0x05        /* screens 1 to 3 throw one barrel into slot $13; from screen 5 they roll */
#define BARREL_KIND 0x2F
#define BARREL_ROLL_KIND 0xAA
#define BARREL_SECOND_SLOT 0x39u
#define BARREL_SECOND_SCREEN 0x0C
#define BARREL_TOP_SLOT 0x1Fu
#define BARREL_NONE_FROM 0x11u          /* from path $11 no barrels roll */
#define BARREL_NONE_A 0x12u
#define SCATTER_KIND 0xA9
#define SCATTER_ATTR 0x10
#define LOOP_SCREEN 0x0D                /* at screen $0D the path loops back to screen 3, twice */
#define LOOP_BACK_SCREEN 0x03
#define LOOP_STREAM 0xBB9Eu             /* the object stream's place for screen 3 */
#define LOOPS_DONE 0x02
#define LOOP_TILE_A 0x23                /* then the stage's VRAM buffer bytes $BD and $BE */
#define LOOP_TILE_B 0x24

enum BellState { BELL_LOAD, BELL_DROP, BELL_RUN };

/* A push of `push` taken with the scroll (fraction and low byte) reaches the scroll's last screen. */
static bool push_reaches(int16_t push, uint32_t scroll, uint8_t screen, uint16_t limit)
{
    uint32_t sum = (uint32_t)(uint16_t)push + (uint16_t)scroll;      /* the scroll's low byte and fraction are its low 16 bits */

    return (uint8_t)(screen + (sum > 0xFFFFu ? 1u : 0u)) == (uint8_t)(limit >> 8);
}

/* The push that takes the scroll back to its screen's start: 0 less its low byte and fraction. */
static int16_t push_to_limit(uint32_t scroll)
{
    return (int16_t)(0u - (uint16_t)scroll);
}

static void zero_pushes(void)
{
    g.push_x = 0;
    g.push_y = 0;
}

/*
 * @routine 0EBB:574 BellEndAfter0EBB
 * WHAT IT DOES: Whether the screen is at the bell's end (the scroll's X low under $10, and sub-mode 4, the player at Y low 1 or below
 * the first screen), unless it or the object two slots after it is busy (its substate).
 */
static bool bell_end_after(unsigned slot)
{
    const Object *player = &g.objects[PLAYER_SLOT];

    if ((g.objects[slot].substate | g.objects[slot + 2u].substate) != 0)
        return false;
    if (scroll_px_in_screen(g.scroll_x[0]) >= END_SCROLL_UNDER)
        return false;
    if (g.game_sub_mode == SUB_MODE_END)
        return true;
    if (object_px_y_in_screen(player) == 1)
        return true;
    return object_y_screen(player) != 0;
}

/*
 * @routine 0EBB:490 DebrisBelow0EBB
 * WHAT IT DOES: It stops at Y low $9A; sound $23 and a burst of debris 8 below it; its Y speed, substate and bounce 0.
 */
static void debris_below(unsigned slot)
{
    Object *o = &g.objects[slot];

    /* B: the bell fell or bobbed to here, so its Y screen and fraction are run-time state the original's Y low write leaves. */
    object_set_px_y_in_screen(o, PUSH_LINE);
    object_set_px_y_in_screen(o, PUSH_LINE + DEBRIS_BELOW);
    sound_play(DEBRIS_SOUND);
    start_debris_burst(slot, 0);
    object_set_px_y_in_screen(o, PUSH_LINE);
    o->vy = 0;
    o->substate = 0;
    stage9_bell()->bounce = 0;
}

/* Into `to` when it is empty, a barrel (kind $2F) at the bell's place. */
static void throw_into_empty_slot(unsigned slot, unsigned to)
{
    if (g.objects[to].kind != 0)
        return;
    object_clear(to);
    object_start_at_place(BARREL_KIND, slot, to);
}

/*
 * @routine 0EBC:30A ThrowBarrels0EBC
 * WHAT IT DOES: On the first screen, short of the path's last planks: on scroll screens 1 to 3, a barrel into slot $13; from screen 5,
 * after two loops at screen $0C a second barrel into slot $39 (start argument 1), and short of plank $11, with slots $13 to $1F all
 * empty, a bell hung from its rope (kind $AA, at its rope's place $80) in slot $13, its hold counted down.
 */
static void throw_barrels(unsigned slot)
{
    const Object *o = &g.objects[slot];
    Stage9Bell *bell = stage9_bell();
    uint8_t screen = g.x_hi_screen[0];

    if (object_px_x_in_screen(o) >= 0x80u)
        return;
    if (object_x_screen(o) != 0)
        return;
    if (bell->path == STAGE9_BELL_PATH_END || bell->path == BARREL_NONE_A)
        return;
    if (screen < BARRELS_FROM_SCREEN) {
        if (screen == 0 || screen == 0x04)
            return;
        throw_into_empty_slot(slot, STAGE9_BARREL_SLOT);
        return;
    }
    if (bell->loops >= LOOPS_DONE && screen == BARREL_SECOND_SCREEN) {
        throw_into_empty_slot(slot, BARREL_SECOND_SLOT);
        g.objects[BARREL_SECOND_SLOT].start_arg = 0x01;
    }
    if (bell->path >= BARREL_NONE_FROM)
        return;
    for (unsigned to = BARREL_TOP_SLOT; to >= STAGE9_BARREL_SLOT; to--) {
        if (g.objects[to].kind != 0)
            return;
    }
    if (bell->barrel_hold != 0)
        bell->barrel_hold--;
    object_clear(STAGE9_BARREL_SLOT);
    object_start_at_place(BARREL_ROLL_KIND, slot, STAGE9_BARREL_SLOT);
    OBJECT_OWN(Stage9HangingBell, &g.objects[STAGE9_BARREL_SLOT])->rope_offset = STAGE9_HANGING_START;
}

/*
 * @routine 0EBB:433 RideBell0EBB
 * @routine 0EBB:4D3 BounceUp0EBB
 * WHAT IT DOES: On its plank (substate 0), short of the scroll's last screen down and the path's end: told to bounce it jumps up
 * (substate 1, Y speed -3); else it bobs on its wave. In the air: frame 4, its Y speed and gravity; falling, it lands with debris on
 * the line its X screen gives ($9A plus the screen; any screen from 2 lands it at once); and it carries the
 * player along Y.
 */
static void ride_bell(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Bell *bell = stage9_bell();

    if (o->substate == 0) {
        if (g.y_hi_screen[0] == scroll_limit_screen(g.scroll_y_max))
            return;
        if (bell->path == STAGE9_BELL_PATH_END)
            return;
        if (bell->bounce != 0) {
            o->substate = 0x01;
            o->vy = BOUNCE_VY;
            return;
        }
        stage9_nudge_by_wave(slot, &bell->wave);
        return;
    }
    o->frame = RIDE_FRAME;
    object_apply_velocity_y(slot);
    object_apply_gravity(slot);
    if (o->vy >= 0) {
        /* The line is $9A plus its X screen. The original adds the screen to $9A (A keeps the screen) and adds the screen's half and the
           carry into the screen's high byte: that byte is 0 for the screens 0 and 1 and not 0 from screen 2 on (a carry needs screen $66
           or more, whose half is not 0 either), so from screen 2 on it lands at once. */
        uint8_t screen = object_x_screen(o);

        if (screen >= 2 || object_px_y_in_screen(o) >= LINE_BASE + screen) {
            debris_below(slot);
            return;
        }
    }
    stage9_carry_player_y(slot, bell->ridden);
}

/* @routine 0EBB:533 PushBySpeed0EBB: the player's push its X speed; it stays put in the scroll. */
static void push_by_speed(Object *o)
{
    g.push_x = o->vx;
    o->loop_flags |= LOOP_STAYS_PUT;
}

/*
 * @routine 0EBB:4FB RollTowardEnd0EBB
 * @routine 0EBB:4EE StopPush0EBB
 * @routine 0EBB:4E3 UnpushThenMoveX0EBB
 * @routine 0EBB:540 PushBackAtEnd0EBB
 * WHAT IT DOES: On the scroll's last screen it and the push stop. At the bell's end it rolls at 4 with no push. From X low $70 it
 * pushes the scroll back at 4, never past its last screen's start. Else at $E0: with the player walking it moves on in the scroll,
 * standing it rolls and pushes the scroll by its speed.
 */
static void roll_toward_end(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.x_hi_screen[0] == scroll_limit_screen(g.scroll_x_max)) {
        g.player_push &= (uint8_t)~PUSH_RIDING;
        o->vx = 0;
        g.push_x = 0;
        return;
    }
    o->vx = ROLL_FAST;
    if (bell_end_after(slot)) {
        zero_pushes();
        object_apply_velocity_x(slot);
        return;
    }
    if (object_px_x_in_screen(o) >= ROLL_BACK_FROM) {
        g.player_push &= (uint8_t)~PUSH_RIDING;
        push_by_speed(o);
        if (push_reaches(g.push_x, g.scroll_x[0], g.x_hi_screen[0], g.scroll_x_max))
            g.push_x = push_to_limit(g.scroll_x[0]);
        return;
    }
    o->vx = ROLL_SLOW;
    if (g.objects[PLAYER_SLOT].vx != 0) {
        o->loop_flags &= (uint8_t)~LOOP_STAYS_PUT;           /* @routine 0EBC:195 RollOnBeyond0EBB */
        object_apply_velocity_x(slot);
        return;
    }
    g.player_push |= PUSH_RIDING;
    object_apply_velocity_x(slot);
    push_by_speed(o);
}

/*
 * @routine 0EBB:728 SpawnScattered0EBB
 * WHAT IT DOES: A kind $A9 in a free slot from $20 at its place: its row random (0 to 7), attribute $10, up to 15 right at random.
 */
static void spawn_scattered(unsigned slot)
{
    int to = object_find_free(0x20, 0x40);
    Object *t;

    if (to < 0)
        return;
    object_start_at_place(SCATTER_KIND, slot, (unsigned)to);
    t = &g.objects[to];
    THROWN_ROW(t) = (uint8_t)(next_random(&g.random) & 0x07u);
    t->sprite_attr = SCATTER_ATTR;
    /* B: the piece's place was copied from the bell (object_start_at_place), so its X screen and fraction are the bell's. */
    object_set_px_x_in_screen(t, (uint8_t)(object_px_x_in_screen(t) + (next_random(&g.random) & 0x0Fu)));
}

/*
 * @routine 0EBB:6F7 PathSetUp0EBB
 * WHAT IT DOES: Twice, at scroll screen $0D the path loops back: the scroll to screen 3 along X and Y, the object stream to screen
 * 3's place. After that, the stage's VRAM buffer bytes $BD and $BE are $23 and $24.
 */
static void path_set_up(void)
{
    Stage9Bell *bell = stage9_bell();

    if (bell->loops >= LOOPS_DONE) {
        g.screen_map[0x0B][0x0D] = LOOP_TILE_A;       /* the original's buffer bytes $BD and $BE */
        g.screen_map[0x0B][0x0E] = LOOP_TILE_B;
        terrain_screen_set(0x0B, 0x0D, LOOP_TILE_A);
        terrain_screen_set(0x0B, 0x0E, LOOP_TILE_B);
        return;
    }
    if (g.x_hi_screen[0] != LOOP_SCREEN)
        return;
    /* the picture's ring stays as it is under the jump; the stage's terrain is the stage's own, read by the camera's new level position */
    g.x_hi_screen[0] = LOOP_BACK_SCREEN;
    g.y_hi_screen[0] = LOOP_BACK_SCREEN;
    g.level_stream = LOOP_STREAM;
    bell->loops++;
}

/* Pieces while it is on its plank, and the path's loop (spawn_and_set_up). */
static void scatter_and_loop(unsigned slot)
{
    if (g.objects[slot].substate == 0)
        spawn_scattered(slot);
    path_set_up();
}

/* The first plank: reached at X low $70. Returns whether that decided the frame (path 0 or the path's end). */
static bool first_or_last_plank(const Object *o, Stage9Bell *bell)
{
    if (bell->path == 0) {
        if (object_px_x_in_screen(o) >= PLANK_FIRST_FROM)
            bell->path++;
        return true;
    }
    return bell->path == STAGE9_BELL_PATH_END;
}

/*
 * @routine 0EBB:643 NextPlankOnScreen0EBB
 * WHAT IT DOES: The next plank once its own place in the level (its X less $70 plus the scroll) passes its plank's end.
 */
static void next_plank_on_screen(unsigned slot)
{
    const Object *o = &g.objects[slot];
    Stage9Bell *bell = stage9_bell();
    uint16_t place, end;

    if (first_or_last_plank(o, bell))
        return;
    scatter_and_loop(slot);
    /* its X low less $70 stays a byte, as the original's subtraction does (it wraps for an X low under $70) */
    place = scroll_level_x(0) + (uint8_t)(object_px_x_in_screen(o) - PLANK_FIRST_FROM);
    end = stage9_bell_path_end(bell->path);
    /* the original compares the screens for equality, then the low bytes with >=: with equal screens that is place >= end */
    if ((end >> 8) == (place >> 8) && place >= end)
        bell->path++;
}

/*
 * @routine 0EBB:68F NextPlankByScroll0EBB
 * WHAT IT DOES: At the bell's end, by its own place (@routine 0EBB:643); else the next plank once the scroll passes its plank's end.
 */
static void next_plank_by_scroll(unsigned slot)
{
    const Object *o = &g.objects[slot];
    Stage9Bell *bell = stage9_bell();
    uint16_t end;

    if (bell_end_after(slot)) {
        next_plank_on_screen(slot);
        return;
    }
    if (first_or_last_plank(o, bell))
        return;
    scatter_and_loop(slot);
    end = stage9_bell_path_end(bell->path);
    /* the original compares the screen for equality, then the scroll's low byte with >=: with equal screens that is level >= end */
    if ((end >> 8) == g.x_hi_screen[0] && scroll_level_x(0) >= end)
        bell->path++;
}

/*
 * @routine 0EBB:5C0 FollowSlope0EBB
 * @routine 0EBB:598 SlopeStep0EBB
 * WHAT IT DOES: Unless the player is on a slope already: short of the scroll's last screen down and the path's end, at the bell's end
 * it moves down its plank's slope itself with no push; else it pushes the scroll down the slope, never past its last screen's start.
 * Past them it falls at 3.5.
 */
static void follow_slope(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Bell *bell = stage9_bell();

    if ((g.player_push & PUSH_DOWN_SLOPE) != 0)
        return;
    if (g.y_hi_screen[0] != scroll_limit_screen(g.scroll_y_max) && bell->path != STAGE9_BELL_PATH_END) {
        if (bell_end_after(slot)) {
            o->y = (o->y + stage9_bell_slope(bell->path)) & OBJ_POS_MASK;
            zero_pushes();
            return;
        }
        g.push_y = (int16_t)stage9_bell_slope(bell->path);
        if (push_reaches(g.push_y, g.scroll_y[0], g.y_hi_screen[0], g.scroll_y_max))
            g.push_y = push_to_limit(g.scroll_y[0]);
        return;
    }
    o->vy = FALL_OFF_VY;
    object_apply_velocity_y(slot);
}

/*
 * @routine 0EBB:3A2 LoadWithStage4Setup0EBB
 * WHAT IT DOES: The stage's lists of section 4 expanded; its record; unless the player rode the raft it goes. He faces as he did on
 * it, and it and he drop in at 3.
 */
static void bell_load(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *player = &g.objects[PLAYER_SLOT];

    terrain_record_load(BELL_SECTION);
    (void)object_load_record(slot);
    if ((g.raft_rider & RIDER_RODE) == 0) {
        object_clear(slot);
        return;
    }
    player->facing_left = (uint8_t)(g.raft_rider & RIDER_FACING);
    o->vy = BELL_DROP_VY;                           /* state 0 of a bell the stream made: Y speed 0, fraction 0 */
    object_set_vy_whole(player, BELL_DROP_VY / 256); /* kept, live: the player's Y fraction is his own run-time state */
}

/*
 * @routine 0EBB:3CD FallToPushLine0EBB
 * WHAT IT DOES: It falls ($48 a frame up to 7); at the planks' line it lands with debris and starts to run; whether the player
 * stands on it.
 */
static void bell_drop(unsigned slot)
{
    Object *o = &g.objects[slot];

    stage9_fall_up_to_speed_7(slot);
    object_apply_velocity_y(slot);
    if (object_px_y_in_screen(o) >= PUSH_LINE) {
        debris_below(slot);
        o->state++;
    }
    (void)stage9_push_on_when_hit(slot);
}

/*
 * @routine 0EBB:3FC RunBell0EBB
 * WHAT IT DOES: Below the first screen from Y low $40 it rests. Else: barrels, its rolling list, whether the player rides it, its
 * ride, it moves in the scroll, its roll, its planks and its slope.
 */
static void bell_run(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Bell *bell = stage9_bell();
    bool pushed;

    if (object_y_screen(o) != 0 && object_px_y_in_screen(o) >= OFF_SCREEN_LOW)
        return;
    throw_barrels(slot);
    (void)object_play_list(slot, stage9_bell_list());
    pushed = stage9_push_on_when_hit(slot);
    bell->ridden = pushed;
    ride_bell(slot);
    o->loop_flags &= (uint8_t)~LOOP_STAYS_PUT;
    roll_toward_end(slot);
    next_plank_by_scroll(slot);
    follow_slope(slot);
}

/*
 * @routine 0EBB:38A JumpByStateTable0EBB38A (the table at $B39C: states 0 to 2)
 * WHAT IT DOES: Kind $22, the bell: its state's handler.
 * WAITS: no.
 */
void stage9_kind_22(unsigned slot)
{
    switch (g.objects[slot].state) {
    case BELL_LOAD: bell_load(slot); break;
    case BELL_DROP: bell_drop(slot); break;
    case BELL_RUN: bell_run(slot); break;
    default: stop_unhandled("stage9_kind_22", "state", g.objects[slot].state, BELL_RUN); break;
    }
}

/* ---- the hanging bell (kinds $2A and $AA) ---- */

#define HANG_START_X 0xFFF0u            /* it starts 16 left of the screen */
#define HANG_CHAIN_SLOT 0x14u           /* with the chain (kind $35) under it */
#define HANG_CHAIN_KIND 0x35
#define HANG_DROP_FROM_X 0x68u          /* short of the bell's end, on the first screen from X low $68 it drops at 4 */
#define HANG_DROP_VY 0x0400             /* its Y speed as it drops from X low $68 */
#define HANG_LINE 0x9Au                 /* the rope's line, short of the bell's end */
#define HANG_ROPE_BACK 0x70u            /* the rope's start: the rolling bell's X less $70 */
#define HANG_TOP 0xC0                   /* its rope place risen to */
#define HEIGHT_BELOW_TOP 0x100u         /* the rope's height is its place along the rope less 256 */
#define HEIGHT_HALF_BELOW 0x80u         /* halved, its place along the rope halved less 128 */
#define HANG_SWING_DEPTH 0x0C00u        /* its swing: 12 times the sine of its angle about $C0 */
#define HANG_SWING_STEP 2u
#define HANG_DOWN_TO 0xFCu
#define HANG_DOWN_STEP 4u
#define HANG_DOWN_PLAYER_X 4
#define HANG_DOWN_PLAYER_Y 2
#define STEEP_SLOPE_FROM 0x0400u        /* a steep slope is a word from $0400 ... */
#define STEEP_SLOPE_TO 0x0500u          /* ... to $04FF */
#define PUSH_KEEP_RIDING 0xF9u

enum HangState { HANG_START, HANG_RISE, HANG_SWING, HANG_DOWN };

static Stage9HangingBell *hanging_of(unsigned slot)
{
    return OBJECT_OWN(Stage9HangingBell, &g.objects[slot]);
}

/*
 * @routine 0EBB:56A BellEndBelow0EBB
 * WHAT IT DOES: As @routine 0EBB:574, with the object two slots before it.
 */
static bool bell_end_below(unsigned slot)
{
    const Object *player = &g.objects[PLAYER_SLOT];

    if ((g.objects[slot].substate | g.objects[slot - 2u].substate) != 0)
        return false;
    if (scroll_px_in_screen(g.scroll_x[0]) >= END_SCROLL_UNDER)
        return false;
    if (g.game_sub_mode == SUB_MODE_END)
        return true;
    if (object_px_y_in_screen(player) == 1)
        return true;
    return object_y_screen(player) != 0;
}

/*
 * @routine 0EBB:788 PlankHeight0EBB
 * @routine 0EBC:011 HalveAbove0EBB
 * @routine 0EBB:783 AboveAll0EBB
 * WHAT IT DOES: The height of the rope at `offset` along it from the rolling bell, over the bell's plank. On scroll screen 3 short of
 * X low $80 it is the offset less 256. Else: from the offset (less 256, halved unless the next plank is steep), down the
 * slope by half the way left to the plank's end, or up it where the next plank is steep; at or past the end, no slope.
 */
static uint16_t plank_height(uint8_t offset)
{
    const Object *bell = &g.objects[STAGE9_BELL_SLOT];
    unsigned entry = (uint8_t)(stage9_bell()->path - 1u);
    uint16_t level = scroll_level_x(0);
    uint16_t at = (uint16_t)(level + offset - 0x100u + (uint16_t)(object_px_x(bell) - HANG_ROPE_BACK));
    uint16_t end, height, half, slope;
    bool steep;

    if (g.x_hi_screen[0] == 0x03 && scroll_px_in_screen(g.scroll_x[0]) < 0x80)
        return (uint16_t)(offset - HEIGHT_BELOW_TOP);
    slope = stage9_bell_slope(stage9_bell()->path);
    steep = slope >= STEEP_SLOPE_FROM && slope < STEEP_SLOPE_TO;
    height = steep ? (uint16_t)(offset - HEIGHT_BELOW_TOP) : (uint16_t)((offset >> 1) - HEIGHT_HALF_BELOW);
    end = stage9_bell_path_end(entry);
    if (at >= end)
        return height;
    half = (uint16_t)((uint16_t)(end - at) >> 1);
    return steep ? (uint16_t)(height + half) : (uint16_t)(height - half);
}

/*
 * @routine 0EBC:3E2 HangByRope0EBC
 * WHAT IT DOES: Short of the bell's end, on the first screen from X low $68, it drops at 4. Else it hangs at its place on the rope:
 * across, the rolling bell's X plus its signed offset; down, the rope's height plus the rolling bell's Y (at the bell's end) or the
 * rolling bell's Y screen and the line $9A (short of it).
 */
static void hang_by_rope(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *bell = &g.objects[STAGE9_BELL_SLOT];
    uint8_t offset = hanging_of(slot)->rope_offset;
    uint16_t height = plank_height(offset);
    uint16_t base;

    if (!bell_end_below(slot)) {
        if (object_x_screen(o) == 0 && object_px_x_in_screen(o) >= HANG_DROP_FROM_X) {
            object_set_vy_whole(o, HANG_DROP_VY / 256);
            object_apply_velocity_y(slot);
            return;
        }
        base = (uint16_t)(object_y_screen(bell) * 256u + HANG_LINE);
    } else {
        base = object_px_y(bell);
    }
    object_set_px_y(o, (uint16_t)(height + base));
    object_set_px_x(o, (uint16_t)(object_px_x(bell) + (uint16_t)(int16_t)(int8_t)offset));
}

/* Its rolling list and its place on the rope. */
static void hang_step(unsigned slot)
{
    (void)object_play_list(slot, stage9_bell_list());
    hang_by_rope(slot);
}

/*
 * @routine 0EBC:4D1 DropOrNudge0EBC
 * WHAT IT DOES: On the rope: told to bounce, its drop 0 and it jumps up (substate 1, Y speed -3); else it bobs on its wave. In the
 * air: frame 4; its Y speed added into its drop, its drop into its place (the carry into the Y low the original's: the drop's
 * fraction plus the Y fraction twice, the second add's carry), gravity; falling with bit 7 of the pixel low byte of its drop clear, it lands with debris.
 */
static void drop_or_nudge(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9HangingBell *h = hanging_of(slot);
    uint32_t sum;
    uint8_t first, fraction;
    bool carry;
    uint16_t drop;
    uint8_t drop_low;

    if (o->substate == 0) {
        if (h->bounce != 0) {
            h->drop = 0;
            o->substate = 0x01;
            o->vy = BOUNCE_VY;
            return;
        }
        stage9_nudge_by_wave(slot, &h->wave);
        return;
    }
    o->frame = RIDE_FRAME;
    sum = (uint32_t)h->drop + (uint32_t)(int32_t)o->vy;       /* the drop is one 24-bit 16.8 value: the speed sign extended added whole */
    h->drop = sum;                                          /* (the field wraps at 24 bits, as the three bytes did) */
    drop = (uint16_t)(h->drop >> 8);                        /* the whole pixels of it */
    fraction = (uint8_t)o->y;
    first = (uint8_t)((uint8_t)h->drop + fraction);          /* the original adds the two fractions, then the Y fraction again, for its carry */
    carry = (unsigned)first + fraction > 0xFFu;
    object_set_px_y(o, (uint16_t)(object_px_y(o) + drop + (carry ? 1u : 0u)));
    object_apply_gravity(slot);
    if (o->vy < 0)
        return;
    drop_low = (uint8_t)drop;                   /* the original tests the sign of the middle byte of its drop (the pixel low byte) */
    if ((int8_t)drop_low < 0)
        return;
    {
        uint8_t height = object_px_y_in_screen(o);              /* DebrisBelow0EBB from its read of the Y low on */
        /* B: the bell's Y screen and fraction are its run-time state (it fell under gravity to here); only the low byte moves. */

        object_set_px_y_in_screen(o, (uint8_t)(height + DEBRIS_BELOW));
        sound_play(DEBRIS_SOUND);
        start_debris_burst(slot, 0);
        object_set_px_y_in_screen(o, height);
        o->vy = 0;
        o->substate = 0;
        h->bounce = 0;
    }
}

/*
 * @routine 0EBC:58A PushOffWhenHit0EBC
 * WHAT IT DOES: As @routine 0EBC:0DE, without its push's bit 4: unless held, the player standing on it loses push bits 1 and 2.
 */
static bool push_off_when_hit(unsigned slot)
{
    if ((g.player_push & PUSH_HELD) != 0)
        return false;
    if (!object_contact_with_player(slot, 0x20, 0x16)) {
        g.player_push = 0;
        return false;
    }
    g.player_push &= PUSH_KEEP_RIDING;
    return true;
}

static void note_stood_on(unsigned slot)
{
    Stage9HangingBell *h = hanging_of(slot);
    bool pushed = push_off_when_hit(slot);

    h->ridden = pushed;
}

/*
 * @routine 0EBC:3BB StartBellAbove0EBC
 * WHAT IT DOES: Its record (sprite set 6) and its rolling list; it starts 16 left of the screen, the chain (kind $35) under it in slot
 * $14; and it hangs.
 */
static void hang_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    o->sprite_set = 6;
    (void)object_play_list(slot, stage9_bell_list());
    object_set_px_x(o, HANG_START_X);
    object_clear(HANG_CHAIN_SLOT);
    object_start_at_place(HANG_CHAIN_KIND, slot, HANG_CHAIN_SLOT);
    hang_by_rope(slot);
}

/*
 * @routine 0EBC:441 BellRiseTo0EBC
 * WHAT IT DOES: It hangs, drops or bobs, scatters pieces on the rope; its rope place goes up to $C0 a pixel every other frame.
 */
static void hang_rise(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9HangingBell *h = hanging_of(slot);

    hang_step(slot);
    drop_or_nudge(slot);
    if (o->substate == 0)
        spawn_scattered(slot);
    if (h->rope_offset != HANG_TOP) {
        if ((g.wave_counter & 0x01u) == 0)
            h->rope_offset++;
        return;
    }
    o->state++;
}

/*
 * @routine 0EBC:46D SwingingBell0EBC
 * WHAT IT DOES: It hangs, drops or bobs, scatters pieces on the rope, notes whether the player stands on it; when the rolling bell
 * reaches the path's end, the state on. Else its rope place swings about $C0 by 12 times the sine of its angle, carrying him
 * across as it moves, its angle 2 on.
 */
static void hang_swing(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *player = &g.objects[PLAYER_SLOT];
    Stage9HangingBell *h = hanging_of(slot);
    uint8_t before;

    hang_step(slot);
    drop_or_nudge(slot);
    if (o->substate == 0)
        spawn_scattered(slot);
    note_stood_on(slot);
    if (stage9_bell()->path == STAGE9_BELL_PATH_END) {
        o->state++;
        return;
    }
    before = h->rope_offset;
    h->rope_offset = (uint8_t)((uint8_t)step_whole(scale_by_sine(h->swing, HANG_SWING_DEPTH)) + HANG_TOP);
    if (h->ridden)     /* B: the player's X screen and fraction are his own run-time state */
        object_add_px_x_in_screen(player, h->rope_offset - before);
    h->swing = (uint8_t)(h->swing + HANG_SWING_STEP);
}

/*
 * @routine 0EBC:541 BellDownTo0EBC
 * WHAT IT DOES: It hangs, bobs, scatters pieces, notes whether the player stands on it; its rope place goes on to $FC by 4, taking
 * him 4 across and 2 down as it goes.
 */
static void hang_down(unsigned slot)
{
    Object *player = &g.objects[PLAYER_SLOT];
    Stage9HangingBell *h = hanging_of(slot);

    hang_step(slot);
    stage9_nudge_by_wave(slot, &h->wave);
    spawn_scattered(slot);
    note_stood_on(slot);
    if (h->rope_offset >= HANG_DOWN_TO)
        return;
    h->rope_offset = (uint8_t)(h->rope_offset + HANG_DOWN_STEP);
    if (!h->ridden)
        return;
    /* B: the player's place within his screen moves; his screens and fractions are his own run-time state. */
    object_add_px_x_in_screen(player, HANG_DOWN_PLAYER_X);
    object_add_px_y_in_screen(player, HANG_DOWN_PLAYER_Y);
}

/*
 * @routine 0EBC:382 ClearOffScreenElseState0EBC (the table at $BBB3: states 0 to 3)
 * WHAT IT DOES: Kinds $2A and $AA, the hanging bell. At Y screen 1, from Y low $E0, or past the first screen's right from X low $18
 * it goes; else its state's handler.
 * WAITS: no.
 */
void stage9_kind_2a(unsigned slot)
{
    Object *o = &g.objects[slot];
    int8_t high = (int8_t)object_x_screen(o);

    if (object_y_screen(o) == 0x01 || object_px_y_in_screen(o) >= 0xE0u
        || (high > 0 && object_px_x_in_screen(o) >= 0x18u)) {
        object_clear(slot);
        return;
    }
    switch (o->state) {
    case HANG_START: hang_start(slot); break;
    case HANG_RISE: hang_rise(slot); break;
    case HANG_SWING: hang_swing(slot); break;
    case HANG_DOWN: hang_down(slot); break;
    default: stop_unhandled("stage9_kind_2a", "state", o->state, HANG_DOWN); break;
    }
}
