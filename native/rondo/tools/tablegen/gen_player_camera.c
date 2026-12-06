/*
 * gen_player_camera.c: the player's two camera tables (src/data/player_camera_data.h), read with the extraction readers
 * (read/data/player_camera_tables.c) from the resident kernel.
 *
 * Context: none of the banks. The old readers read the kernel's own bytes (kernel_bytes), which no stage's load changes, so load()
 * loads nothing and the unit's text cannot differ by character or by fill.
 *
 * Domains: the kinds are by the camera mode & $7F below 30 and the pushes by the depth below 8, the lengths the old readers
 * checked before they read (a mode of 30 or more is CAMERA_KIND_UNKNOWN and a depth of 8 or more pushes 0 in the game's reader, with
 * no table element behind either).
 */
#include "data/player_camera_tables.h"
#include "tablegen.h"

#define MODES 30u
#define PUSHES 8u

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

static const char *kind_name(CameraKind k)
{
    switch (k) {
    case CAMERA_KIND_FOLLOW:
        return "CAMERA_KIND_FOLLOW";
    case CAMERA_KIND_VERTICAL:
        return "CAMERA_KIND_VERTICAL";
    case CAMERA_KIND_LEFT_WALL:
        return "CAMERA_KIND_LEFT_WALL";
    case CAMERA_KIND_CARRIED:
        return "CAMERA_KIND_CARRIED";
    case CAMERA_KIND_UNKNOWN:
        break;
    }
    tg_fail("a camera mode below %u is of no known kind", MODES);
    return "";
}

static uint8_t push(unsigned i)
{
    return wall_left_push(i);
}

static void emit(void)
{
    tg_print("\nconst PlayerCameraData player_camera_data = {\n    .mode_kinds = {");
    for (unsigned m = 0; m < MODES; m++)
        tg_print("\n        %s,", kind_name(camera_mode_kind(m)));
    tg_print("\n    },\n");
    tg_u8_array("wall_pushes", PUSHES, push);
    tg_print("};\n\n");
    tg_print("_Static_assert(sizeof player_camera_data.mode_kinds / sizeof player_camera_data.mode_kinds[0] == %u, \"mode_kinds\");\n", MODES);
    tg_print("_Static_assert(sizeof player_camera_data.wall_pushes / sizeof player_camera_data.wall_pushes[0] == %u, \"wall_pushes\");\n", PUSHES);
}

TG_UNIT(tg_player_camera, "player_camera_data", "data/player_camera_data.h", load, emit, false);
