/*
 * player_camera_data.h: the player's two camera tables as the game holds them: the schema of gen/player_camera_data.c, which
 * tools/tablegen/gen_player_camera.c writes from the resident kernel. data/player_camera_tables.c reads them for the rest of the
 * game (player_camera_tables.h says what each is).
 *
 * The kinds are by the camera mode with its bit 7 dropped, 0 to 29: the thirty words of the original's table; a mode of 30 to 127
 * is not in the table and the reader gives CAMERA_KIND_UNKNOWN, as the original's did. The pushes are by the wall's depth, 0 to 7:
 * the eight bytes of the original's table; a deeper depth gives 0, as the original's reader did.
 */
#ifndef RONDO_PLAYER_CAMERA_DATA_H
#define RONDO_PLAYER_CAMERA_DATA_H

#include <stdint.h>

#include "data/player_camera_tables.h"

#define PLAYER_CAMERA_MODES 30
#define PLAYER_CAMERA_PUSHES 8

typedef struct PlayerCameraData {
    CameraKind mode_kinds[PLAYER_CAMERA_MODES];                     /* by camera mode & $7F */
    uint8_t wall_pushes[PLAYER_CAMERA_PUSHES];                      /* by the wall's depth */
} PlayerCameraData;

extern const PlayerCameraData player_camera_data;

#endif
