/*
 * player_camera_tables.h: the two tables of the resident kernel that the player's camera code reads.
 *
 * Both lie in the kernel's code, not in the player's overlay. They are generated at build time as typed arrays
 * (player_camera_data.h, written by tools/tablegen/gen_player_camera.c) that player_camera_tables.c indexes.
 */
#ifndef RONDO_PLAYER_CAMERA_TABLES_H
#define RONDO_PLAYER_CAMERA_TABLES_H

#include <stdint.h>

/* How a section's camera mode moves the player. */
typedef enum CameraKind {
    CAMERA_KIND_FOLLOW,             /* the usual mode: player and scroll move together (CameraModeFollow) */
    CAMERA_KIND_VERTICAL,           /* the section scrolls up and down (CameraModeVertical) */
    CAMERA_KIND_LEFT_WALL,          /* the scroll does not go back left (CameraModeLeftWall) */
    CAMERA_KIND_CARRIED,            /* the scroll follows what carries the player (CameraModeCarried) */
    CAMERA_KIND_UNKNOWN             /* the mode is not in the table (modes 30 and over) */
} CameraKind;

/* CameraModeHandlers: 30 words by camera mode, each naming one of the four handlers. The mode's bit 7 is not used (the
   original doubled the mode in a byte, so bit 7 fell off). Modes 1 and 24 are vertical, 4 is left wall, 23 is carried,
   and all the others, stage 1's $0F among them, follow. */
CameraKind camera_mode_kind(unsigned mode);

/* WallLeftPush: 8 bytes by how deep a wall on the left goes (0 to 7): how far it pushes the player to the right. The
   bytes read 7, 6, 5, 4, 3, 2, 1, 0 (the size is the distance to the next routine; a deeper wall is not known to happen). */
uint8_t wall_left_push(unsigned depth);

#endif
