/*
 * player_dispatch.c: the stage flow's calls of the player program, by the character who plays. The record's stage code calls the player
 * program through the vectors at $A000 and on, which hold Richter's program or Maria's, whichever the character's scene loaded; here the
 * choice is g.character (0 Richter, 1 Maria), made once, at the same calls the record makes through the vectors. The stage code
 * (stage_flow.c, stage_play.c, stage_frame.c, stage_start.c, and n-sound's stage_substeps.c) calls these.
 */
#include <stdbool.h>
#include <stdint.h>

#include "system/stage.h"
#include "system/state.h"

#define MARIA 1

/* Richter's entries (player/player.h) and Maria's (player/maria.h, n-front). */
WaitRun player_frame(void);
WaitRun player_objects(void);
WaitRun player_move(void);
void player_start(void);
void player_leap_clearing_others(void);
void player_death_objects(void);
void player_animation_sound(void);
void player_clear_others_keep_whip(void);
void player_animation_set(uint8_t animation);
bool player_animation_tick(void);
void player_object_apply_velocity(void);

WaitRun maria_frame(void);
WaitRun maria_run_objects(void);
WaitRun maria_apply_move_and_push(void);
void maria_start(void);
void maria_death_leap(void);
void maria_death_objects(void);
void maria_animation_sound(void);
void maria_clear_objects_but(void);
void maria_set_animation(uint8_t animation);
bool maria_animation_tick(void);
void maria_object_apply_velocity(void);

static bool is_maria(void)
{
    return g.character == MARIA;
}

/* $A000 the player's frame. */
WaitRun stage_player_frame(void)
{
    return is_maria() ? maria_frame() : player_frame();
}

/* $A009 the player's objects (slots 1 to 15). */
WaitRun stage_player_objects(void)
{
    return is_maria() ? maria_run_objects() : player_objects();
}

/* $A027 the player's move and push. */
WaitRun stage_player_move(void)
{
    return is_maria() ? maria_apply_move_and_push() : player_move();
}

/* $A003 the player's start. */
void stage_player_start_character(void)
{
    if (is_maria())
        maria_start();
    else
        player_start();
}

/* $A00C the death's leap, clearing the other objects. */
void stage_player_death_leap(void)
{
    if (is_maria())
        maria_death_leap();
    else
        player_leap_clearing_others();
}

/* $A00F the death's objects. */
void stage_player_death_objects(void)
{
    if (is_maria())
        maria_death_objects();
    else
        player_death_objects();
}

/* $A012 the sound that goes with the frame on show. */
void stage_player_animation_sound(void)
{
    if (is_maria())
        maria_animation_sound();
    else
        player_animation_sound();
}

/* $A015 every object but the player cleared (Richter's whip kept). */
void stage_player_clear_others(void)
{
    if (is_maria())
        maria_clear_objects_but();
    else
        player_clear_others_keep_whip();
}

/* $A018 the animation set. */
void stage_player_animation_set(uint8_t animation)
{
    if (is_maria())
        maria_set_animation(animation);
    else
        player_animation_set(animation);
}

/* $A01B the animation stepped a frame; true when it has ended. */
bool stage_player_animation_tick(void)
{
    return is_maria() ? maria_animation_tick() : player_animation_tick();
}

/* $A01E the player's velocity applied. */
void stage_player_apply_velocity(void)
{
    if (is_maria())
        maria_object_apply_velocity();
    else
        player_object_apply_velocity();
}
