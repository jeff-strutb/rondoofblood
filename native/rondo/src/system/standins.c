/*
 * standins.c: stand-ins for routines another area owns and has not converted yet (PLAN, "Cross-area calls"). Each is
 * weak, so the owner's definition replaces it when it is linked, and prints its name once to stderr. The declarations
 * are in the header of the area that is to define them.
 */
#include <stdio.h>

#include <stdbool.h>
#include "system/overlay.h"
#include "system/wait.h"

#define WEAK __attribute__((weak))

static void said(const char *name, const char *owner)
{
    fprintf(stderr, "rondo: %s is not converted yet (%s): a stand-in answers\n", name, owner);
}

WEAK const Overlay *scene_overlay_entries(uint8_t scene)
{
    static unsigned seen;

    if (!seen++)
        said("scene_overlay_entries", "menu/, n-front");
    (void)scene;
    return 0;
}

WEAK WaitRun scene_overlay_call(uint8_t scene, unsigned offset)
{
    static unsigned seen;

    if (!seen++)
        said("scene_overlay_call", "menu/, n-front");
    (void)scene;
    (void)offset;
    return WAIT_DONE;
}

#include "system/stage.h"

static void pending(const char *name, const char *owner)
{
    static unsigned total;

    if (total++ < 16)
        said(name, owner);
}

WEAK WaitRun player_frame(void) { static unsigned once; if (!once++) pending("player_frame", "the player, n-front"); return WAIT_DONE; }
WEAK WaitRun player_objects(void) { static unsigned once; if (!once++) pending("player_objects", "the player, n-front"); return WAIT_DONE; }
WEAK WaitRun objects_run(void) { static unsigned once; if (!once++) pending("objects_run", "the object system, n-data"); return WAIT_DONE; }
WEAK WaitRun stage_tick(void) { static unsigned once; if (!once++) pending("stage_tick", "core (stage_tick.c)"); return WAIT_DONE; }
WEAK WaitRun player_camera_frame(void) { static unsigned once; if (!once++) pending("player_camera_frame", "core (camera)"); return WAIT_DONE; }


WEAK void object_clear_enemies(void) { static unsigned once; if (!once++) pending("object_clear_enemies", "the object system, n-object"); }
WEAK void object_stream_full_walk(void) { static unsigned once; if (!once++) pending("object_stream_full_walk", "the object system, n-object"); }
WEAK void player_stage_start(void) { static unsigned once; if (!once++) pending("player_stage_start", "the player, n-front"); }

WEAK WaitRun stage_camera_step(void) { static unsigned once; if (!once++) pending("stage_camera_step", "core (camera)"); return WAIT_DONE; }
WEAK WaitRun stage_player_to_centre(void) { static unsigned once; if (!once++) pending("stage_player_to_centre", "core (camera)"); return WAIT_DONE; }
WEAK WaitRun objects_hit_tests(void) { static unsigned once; if (!once++) pending("objects_hit_tests", "the object system, n-object"); return WAIT_DONE; }
WEAK WaitRun player_move(void) { static unsigned once; if (!once++) pending("player_move", "the player, n-front"); return WAIT_DONE; }

WEAK void stage_demo_pad_step(void) { static unsigned once; if (!once++) pending("stage_demo_pad_step", "the demo pad, n-sound"); }

WEAK void objects_stage_bind(unsigned stage, bool secret) { static unsigned once; (void)stage; (void)secret; if (!once++) pending("objects_stage_bind", "the object core, n-object"); }

WEAK void object_clear(unsigned slot) { static unsigned once; (void)slot; if (!once++) pending("object_clear", "the object core, n-object"); }

WEAK WaitRun stage_sequence_step(void) { static unsigned once; if (!once++) pending("stage_sequence_step", "the stage tick, n-sound"); return WAIT_DONE; }
WEAK void object_stream_scroll_step(void) { static unsigned once; if (!once++) pending("object_stream_scroll_step", "the object core, n-object"); }

WEAK void player_start(void) { static unsigned once; if (!once++) pending("player_start", "the player, n-front"); }

WEAK void player_leap_clearing_others(void) { static unsigned once; if (!once++) pending("player_leap_clearing_others", "the player, n-front"); }
WEAK void player_death_objects(void) { static unsigned once; if (!once++) pending("player_death_objects", "the player, n-front"); }
WEAK void player_animation_sound(void) { static unsigned once; if (!once++) pending("player_animation_sound", "the player, n-front"); }
WEAK void player_clear_others_keep_whip(void) { static unsigned once; if (!once++) pending("player_clear_others_keep_whip", "the player, n-front"); }
WEAK void player_animation_set(uint8_t animation) { static unsigned once; (void)animation; if (!once++) pending("player_animation_set", "the player, n-front"); }
WEAK bool player_animation_tick(void) { static unsigned once; if (!once++) pending("player_animation_tick", "the player, n-front"); return true; }
WEAK void player_object_apply_velocity(void) { static unsigned once; if (!once++) pending("player_object_apply_velocity", "the player, n-front"); }

WEAK void object_stream_section(unsigned section) { static unsigned once; (void)section; if (!once++) pending("object_stream_section", "the object core, n-object"); }

WEAK WaitRun stage_cleared_walk(void) { static unsigned once; if (!once++) pending("stage_cleared_walk", "n-sound, system/stage_substeps.c"); return WAIT_DONE; }
WEAK WaitRun stage_cleared_door(void) { static unsigned once; if (!once++) pending("stage_cleared_door", "n-sound, system/stage_substeps.c"); return WAIT_DONE; }

/* Maria's entries (player/maria.h, n-front's claude/vigorous-franklin-ce1ada) until her code is merged. */
WEAK WaitRun maria_frame(void) { static unsigned once; if (!once++) pending("maria_frame", "Maria, n-front"); return WAIT_DONE; }
WEAK WaitRun maria_run_objects(void) { static unsigned once; if (!once++) pending("maria_run_objects", "Maria, n-front"); return WAIT_DONE; }
WEAK WaitRun maria_apply_move_and_push(void) { static unsigned once; if (!once++) pending("maria_apply_move_and_push", "Maria, n-front"); return WAIT_DONE; }
WEAK void maria_start(void) { static unsigned once; if (!once++) pending("maria_start", "Maria, n-front"); }
WEAK void maria_death_leap(void) { static unsigned once; if (!once++) pending("maria_death_leap", "Maria, n-front"); }
WEAK void maria_death_objects(void) { static unsigned once; if (!once++) pending("maria_death_objects", "Maria, n-front"); }
WEAK void maria_animation_sound(void) { static unsigned once; if (!once++) pending("maria_animation_sound", "Maria, n-front"); }
WEAK void maria_clear_objects_but(void) { static unsigned once; if (!once++) pending("maria_clear_objects_but", "Maria, n-front"); }
WEAK void maria_set_animation(uint8_t animation) { static unsigned once; (void)animation; if (!once++) pending("maria_set_animation", "Maria, n-front"); }
WEAK bool maria_animation_tick(void) { static unsigned once; if (!once++) pending("maria_animation_tick", "Maria, n-front"); return true; }
WEAK void maria_object_apply_velocity(void) { static unsigned once; if (!once++) pending("maria_object_apply_velocity", "Maria, n-front"); }
