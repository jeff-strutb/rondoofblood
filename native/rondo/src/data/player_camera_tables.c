/*
 * player_camera_tables.c: the kernel's camera tables (player_camera_tables.h), over the tables as the game holds them
 * (player_camera_data.h, written by tools/tablegen/gen_player_camera.c from the resident kernel). This file knows no address.
 */
#include "data/player_camera_data.h"
#include "data/player_camera_tables.h"

#define MODE_MASK 0x7F

/* CameraModeDispatch read the table by the camera mode doubled in a byte, so bit 7 fell off; a mode the table does not reach is unknown. */
CameraKind camera_mode_kind(unsigned mode)
{
    unsigned index = mode & MODE_MASK;

    if (index >= PLAYER_CAMERA_MODES)
        return CAMERA_KIND_UNKNOWN;
    return player_camera_data.mode_kinds[index];
}

/* PlayerWallLeft and CameraModeLeftWall indexed it by the wall's depth; a depth past the eight bytes pushes 0. */
uint8_t wall_left_push(unsigned depth)
{
    if (depth >= PLAYER_CAMERA_PUSHES)
        return 0;
    return player_camera_data.wall_pushes[depth];
}
