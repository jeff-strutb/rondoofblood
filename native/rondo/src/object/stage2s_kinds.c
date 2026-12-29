/*
 * stage2s_kinds.c: stage 2's secret route's smaller kinds (the record's enemies_l8_st16.c and calls_b14.c, sector 05CC): kind $20 a
 * still picture, kind $21 the watcher that opens the second screen, kind $26 the followers of slot $10 that take hold of the player,
 * kind $28 the runner that sends kind $29, and kind $29 the flung pieces. Written from the overlay's bytes on the disc.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage2s_tables.h"
#include "math/math.h"
#include "object/stage2s.h"
#include "player/player.h"
#include "system/fault.h"
#include "system/progress.h"
#include "system/tile_script.h"
#include "world/world.h"

/*
 * @routine 05CC:4D8 LoadFrameByArg05CC
 * @routine 18DD:271 StartFrameByArgSet6_18DD
 * @routine 12DF:087 StartFrameByArgSet6_12DF
 * WHAT IT DOES: Kind $20. In state 0 loads its record, takes its start argument as its frame, in sprite set 6.
 */
void stage2s_kind_20(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0)
        return;
    (void)object_load_record(slot);
    o->frame = o->start_arg;
    o->sprite_set = 6;
}

#define OPEN_SCREEN 2
#define KIND_CLEARED 0xA0
#define BAND_CLEARED 2
#define CLEAR_FIRST 0x10u
#define CLEAR_END 0x54u
#define KEEP_CD_PLAYING 0x10u           /* stage_flags bit 4 */
#define LEADER 0x10u                    /* the boss's slot */
#define KIND_BOSS 0x24
#define BOSS_COMES 2                    /* its state as it comes on, and the step of it that follows its flight past the castle (stage2s_boss.c) */
#define BOSS_FLOWN_BY 3

/*
 * @routine 05CC:498 LoadRecordThenClearEnemiesAtScreen2
 * WHAT IT DOES: Kind $21. In state 0 loads its record. Then, once the scroll's level screen is 2: the scroll starts at screen 2,
 * every kind $A0 of scroll band 2 in slots $10 to $53 is cleared, the CD is kept playing, the music fades, tile script 0 of group
 * 0 is drawn and it clears itself.
 */
void stage2s_kind_21(unsigned slot)
{
    if (g.objects[slot].state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (world_joined()) {               /* the whole courtyard is his to fight in: its gates shut him in, and the far castle stays at its own pace */
        const Object *boss = &g.objects[LEADER];
        bool comes = boss->kind == KIND_BOSS && boss->state <= BOSS_COMES;

        if (comes && (boss->state < BOSS_COMES || boss->substate < BOSS_FLOWN_BY))
            return;                     /* the music plays until the dragon has flown by and turns on him */
        if (comes) {
            g.stage_flags |= KEEP_CD_PLAYING;
            sound_fade_music();
        }
        object_clear(slot);
        return;
    }
    if (g.x_hi_screen[0] != OPEN_SCREEN)
        return;
    g.scroll_x_min_screen = OPEN_SCREEN;
    for (unsigned other = CLEAR_FIRST; other < CLEAR_END; other++) {
        const Object *p = &g.objects[other];

        if (p->kind == KIND_CLEARED && (p->scroll_band & 0x0Fu) == BAND_CLEARED)
            object_clear(other);
    }
    g.stage_flags |= KEEP_CD_PLAYING;
    sound_fade_music();
    draw_tile_script(&g.objects[slot], 0, 0);
    object_clear(slot);
}

/* ---- kind $26: a follower of slot $10 ---- */

#define FOLLOWER_FIRST 0x11u
#define FOLLOWER_START_VY 0x1A00        /* 26 pixels a frame, whole */
#define SUB_MODE_STILL 4                /* the sub-mode it does nothing in */
#define LEADER_HOLDS 4                  /* the leader's state while it holds */
#define TAKE_HOLD_HITBOX 2
#define EDGE_LOW 0x10                   /* off the sides: below this, or from EDGE_HIGH on */
#define EDGE_HIGH 0xF0
#define THROW_VY (-0x0100)              /* the player's Y speed as it is thrown, 8.8 */
#define THROW_PAD_FRAMES 2

#include "object/stage2s_kinds_own.h"   /* its own state's views: Stage2sFollower, Stage2sRunner */

/* @routine 05CC:362 CarryIfOffSides05CC: whether it is off the first screen, or within 16 pixels of its sides. */
static bool off_sides(const Object *o)
{
    uint16_t x = object_px_x(o);

    return x < EDGE_LOW || x >= EDGE_HIGH;       /* a pixel from the second screen on is far past EDGE_HIGH */
}

static int8_t worn(int8_t aim)
{
    if (aim == 0)
        return 0;
    return (int8_t)(uint8_t)((uint8_t)aim + stage2s_aim_step(aim < 0));
}

/*
 * @routine 05CC:282 LoadRecordThenFollowOrHomeIn, @routine 05CC:294 FollowThenHomeIn
 * WHAT IT DOES: Kind $26. In state 0 loads its record with a Y speed of $1A. Then, unless the sub-mode is 4, it takes slot $10's
 * place and moves on from it by an X speed its place and the leader's facing pick. Before it has aimed: while the leader holds
 * (state 4, step 2 or 3) it can be hit, and a hit of 1 to 4 takes its aim at the player. Aimed: if it is on the screen away from the
 * sides and the leader no longer holds, it lets go; else the player is put at its place and moved by the aim, the aim wears towards
 * 0, and the player is thrown: the leader's X speed, a Y speed of -1 and two frames of a forced empty pad.
 */
void stage2s_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage2sFollower *f = OBJECT_OWN(Stage2sFollower, o);
    const Object *leader = &g.objects[LEADER];
    Object *player = the_player();

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->vy = FOLLOWER_START_VY;      /* whole: the slot was emptied, the fraction is 0 (the original wrote the high byte alone) */
        return;
    }
    if (g.game_sub_mode == SUB_MODE_STILL)
        return;
    object_copy_place(LEADER, slot);
    o->vx = stage2s_follow_vx(slot - FOLLOWER_FIRST, leader->facing_left);   /* whole: nothing but this line writes its X speed, the fraction stays 0 */
    object_apply_velocity(slot);
    if (f->aimed == 0) {
        if (leader->state != LEADER_HOLDS || (leader->substate != 2 && leader->substate != 3))
            return;
        o->hitbox_on = TAKE_HOLD_HITBOX;
        if (o->hit_taken == 0 || o->hit_taken >= 5)
            return;
        f->aim_x = (int8_t)(uint8_t)(object_px_x_in_screen(player) - object_px_x_in_screen(o));
        f->aim_y = (int8_t)(uint8_t)(object_px_y_in_screen(player) - object_px_y_in_screen(o));
        f->aimed = 1;
        return;
    }
    if (!off_sides(o) && leader->state != LEADER_HOLDS) {
        o->hitbox_on = 0;
        f->aimed = 0;
        return;
    }
    object_copy_place(slot, PLAYER_SLOT);
    object_set_vx_whole(player, f->aim_x);      /* live: the player's fractions stay, they move him this frame */
    object_set_vy_whole(player, f->aim_y);
    object_apply_velocity(PLAYER_SLOT);
    f->aim_x = worn(f->aim_x);
    f->aim_y = worn(f->aim_y);
    player->vx = leader->vx;
    player->vy = THROW_VY;
    player_force_pad(THROW_PAD_FRAMES, 0);
}

/* ---- kind $25: the bouncer ---- */

#define BOUNCER_LAUNCH_VY 0x0800
#define BOUNCER_AFTER_VY 0x0600
#define BOUNCER_FLOOR 0xC4              /* it bounces from here, put back to BOUNCER_BOUNCE_AT */
#define BOUNCER_BOUNCE_AT 0xC2
#define BOUNCER_FALL_GAIN 0x0012        /* its Y speed's gain a frame as it falls */

/* @routine 05CC:103 LoadRecordLaunchByFacing: its record; a launch move by its facing at a Y speed of 8, then the X speed after it
   and a Y speed of 6. */
static void bouncer_launch(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    /* whole speeds: state 0 of an emptied slot, the fractions are 0 (the Y speed's low byte is still 0 when the second Y speed is set) */
    o->vx = stage2s_bouncer_launch_vx(o->facing_left);
    o->vy = BOUNCER_LAUNCH_VY;
    object_apply_velocity(slot);
    o->vx = stage2s_bouncer_vx_after(o->facing_left);
    o->vy = BOUNCER_AFTER_VY;
}

/* @routine 05CC:134 StepListBounceOffFloorAtRandom: its list plays and it moves; at Y $C4 it is put back to $C2 with a random speed
   on each axis, its list restarted, and goes on. */
static void bouncer_bounce(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage2s_bouncer_list());
    object_apply_velocity(slot);
    if (object_px_y_in_screen(o) < BOUNCER_FLOOR)
        return;
    object_set_px_y_in_screen(o, BOUNCER_BOUNCE_AT);
    o->vx = stage2s_bouncer_vx(next_random(&g.random) & 0x0Fu);
    o->vy = stage2s_bouncer_vy(next_random(&g.random) & 0x07u);
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state++;
}

/* @routine 05CC:1B9 StepListFallThenLandOrClear: its list plays and it moves; off the first screen across it is cleared; else its Y
   speed gains $12 and at Y $C4 it stops there, no longer hit-tested, its list restarted, and goes on. */
static void bouncer_fall(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage2s_bouncer_fall_list());
    object_apply_velocity(slot);
    if (object_x_screen(o) != 0) {
        object_clear(slot);
        return;
    }
    o->vy = (int16_t)(uint16_t)((uint16_t)o->vy + BOUNCER_FALL_GAIN);
    if (object_px_y_in_screen(o) < BOUNCER_FLOOR)
        return;
    object_set_px_y_in_screen(o, BOUNCER_FLOOR);
    o->hitbox_on = 0;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state++;
}

/*
 * @routine 05CC:0E9 JumpByStateTable05CC0E9, @routine 05CC:204 StepListThenClearWhenEnded
 * WHAT IT DOES: Kind $25, by its state: the launch, the bounce, the fall, then its last list, cleared at the list's end. The state
 * is 0 to 3: it starts 0, the record's load makes it 1, and only the bounce (1 to 2) and the fall (2 to 3) count it on.
 */
void stage2s_kind_25(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: bouncer_launch(slot); break;
    case 1: bouncer_bounce(slot); break;
    case 2: bouncer_fall(slot); break;
    case 3:
        if (object_play_list(slot, stage2s_bouncer_end_list()) == FRAME_LIST_ENDED)
            object_clear(slot);
        break;
    default:
        fault("stage2s_kind_25", "state", g.objects[slot].state, 4);
        break;
    }
}

/* ---- kind $27: the thing that turns into its start argument's kind once struck five times ---- */

#define STRUCK_SPRITE_SET 7
#define STRUCK_FIRST_FRAME 0x12
#define STRUCK_HALF_HEIGHT 0x14
#define STRUCK_HITS 5
#define STRUCK_INVULN 0x10
#define KIND_BURST 0x9C
#define BURST_VY (-0x0600)              /* 8.8 */

/*
 * @routine 05CB:0E3 LoadRecordThenRecordEventAtFifth
 * WHAT IT DOES: Kind $27. In state 0 loads its record, in sprite set 7 at frame $12 with a half height of $14. Then it plays its
 * list; once a hit of 5 or more lands it records its event, takes the kind its start argument names, is not hit-tested for 16
 * frames, goes back to state 0, and starts a kind $9C at its place in a free slot from $50, moved once up at a Y speed of -6 (whose
 * high byte is then cleared).
 */
void stage2s_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *burst;
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_set = STRUCK_SPRITE_SET;
        o->frame = STRUCK_FIRST_FRAME;
        o->hitbox_half_h = STRUCK_HALF_HEIGHT;
        return;
    }
    (void)object_play_list(slot, stage2s_struck_list());
    if (o->hit_taken < STRUCK_HITS)
        return;
    (void)record_object_event(slot);
    o->kind = o->start_arg;
    o->invuln_timer = STRUCK_INVULN;
    o->state = 0;
    to = object_find_free_released();
    if (to < 0)
        return;
    object_start_at_place(KIND_BURST, slot, (unsigned)to);
    burst = &g.objects[to];
    burst->vy = BURST_VY;               /* whole: object_find_free emptied the slot, the fraction is 0 (the original wrote the high byte alone) */
    object_apply_velocity_y((unsigned)to);
    burst->vy = 0;
}

/* ---- kind $28: the runner ---- */

#define LAUNCH_VY 0x0800
#define AFTER_VY 0x0400
#define LANDS_AT 0xC8
#define STANDS_AT 0xC7
#define SPAWN_SOUND 0x19
#define KIND_FLUNG 0x29

/* @routine 05CC:391 LoadRecordLaunchSideways: its record; a launch move by its facing at a Y speed of 8, then the X speed after it
   (the low byte 0) and a Y speed of 4. */
static void runner_launch(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    /* whole speeds: state 0 of an emptied slot, the fractions are 0; the second X speed's low byte is cleared, so it is whole too */
    o->vx = stage2s_launch_vx(o->facing_left);
    o->vy = LAUNCH_VY;
    object_apply_velocity(slot);
    o->vx = stage2s_launch_vx_after(o->facing_left);
    o->vy = AFTER_VY;
}

/* @routine 05CC:3BA StepListFallThenTurnToPlayer: its list plays and it moves; at Y $C8 it faces the player's side, takes the speed
   of that side (the table's one byte as both halves), stands at Y $C7 at frame 0 and goes on. */
static void runner_fall(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t side;

    (void)object_play_list(slot, stage2s_fall_list());
    object_apply_velocity(slot);
    if (object_px_y_in_screen(o) < LANDS_AT)
        return;
    side = object_left_of_player(slot);
    o->facing_left = side;
    o->vx = stage2s_turn_speed(side);
    object_set_px_y_in_screen(o, STANDS_AT);
    o->frame = 0;
    o->state++;
}

/* @routine 05CC:419 SoundAndSpawnEveryFourthFrame: every fourth frame sound $19 and a kind $29 at its place in a free slot from
   $30. */
static void runner_send(unsigned slot)
{
    int to;

    if ((OBJECT_OWN(Stage2sRunner, &g.objects[slot])->frames & 0x03u) != 0)
        return;
    sound_play(SPAWN_SOUND);
    to = object_find_free_loose();
    if (to < 0)
        return;
    object_start_at_place(KIND_FLUNG, slot, (unsigned)to);
}

/* @routine 05CC:3FA StepListSpawnAndMoveXOrClear: its list plays, it sends, it moves along X; off the first screen it is cleared. */
static void runner_run(unsigned slot)
{
    (void)object_play_list(slot, stage2s_run_list());
    runner_send(slot);
    object_apply_velocity_x(slot);
    if (object_x_screen(&g.objects[slot]) != 0)
        object_clear(slot);
}

/*
 * @routine 05CC:376 CountFramesThenRunByState
 * WHAT IT DOES: Kind $28. Counts its frames, then its state's code: the launch, the fall, the run. The state is 0 to 2: it starts 0,
 * the record's load makes it 1 and the fall (1 to 2) is the only other count.
 */
void stage2s_kind_28(unsigned slot)
{
    OBJECT_OWN(Stage2sRunner, &g.objects[slot])->frames++;
    switch (g.objects[slot].state) {
    case 0: runner_launch(slot); break;
    case 1: runner_fall(slot); break;
    case 2: runner_run(slot); break;
    default:
        fault("stage2s_kind_28", "state", g.objects[slot].state, 3);
        break;
    }
}

/* ---- kind $29: a flung piece ---- */

#define FLUNG_FIRST_FRAME 0x23
#define RECORD_LEAVES_Y 11u             /* the slot the record load leaves in Y, whose Y the original writes */
#define FLUNG_WRITTEN_Y 0xBE

/*
 * @routine 05CC:430 LoadRecordRandomFlingOrFall, @routine 05CC:489 ClearIfAboveOrFall
 * WHAT IT DOES: Kind $29. In state 0 loads its record, takes frame $23 or $24 at random and one of eight speeds at random. The
 * original wrote $BE to the Y of the slot its Y register held after the record load, which leaves it 11: slot 11's Y is written.
 * Later: off the first screen down it is cleared, else it falls (no limit) and moves.
 */
void stage2s_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        Stage2sSpeed speed;

        (void)object_load_record(slot);
        o->frame = (uint8_t)(FLUNG_FIRST_FRAME + (next_random(&g.random) & 0x01u));
        object_set_px_y_in_screen(&g.objects[RECORD_LEAVES_Y], FLUNG_WRITTEN_Y);
        speed = stage2s_fling(next_random(&g.random) & 0x07u);
        o->vx = speed.vx;
        o->vy = speed.vy;
        return;
    }
    if (object_y_screen(o) != 0) {
        object_clear(slot);
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}
