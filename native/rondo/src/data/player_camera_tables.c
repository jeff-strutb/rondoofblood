/*
 * player_camera_tables.c: the kernel's camera tables, read from the resident kernel by their places in it. This is the one
 * file that knows where they lie (player_camera_tables.h).
 */
#include "data/player_camera_tables.h"
#include "data/system_tables.h"

enum {
    MODE_TABLE = 0x6689,                /* CameraModeHandlers: 30 words */
    MODES = 30,
    FOLLOW_HANDLER = 0x678E,            /* CameraModeFollow */
    VERTICAL_HANDLER = 0x6A0F,          /* CameraModeVertical */
    LEFT_WALL_HANDLER = 0x6722,         /* CameraModeLeftWall */
    CARRIED_HANDLER = 0x66C5,           /* CameraModeCarried */
    MODE_MASK = 0x7F,
    WALL_PUSH_TABLE = 0x693E,           /* WallLeftPush */
    WALL_PUSH_BYTES = 8
};

/*
 * CameraModeDispatch read this table: the camera mode doubled indexed it, and the word it held was the handler.
 */
CameraKind camera_mode_kind(unsigned mode)
{
    uint8_t words[2 * MODES];
    unsigned index = mode & MODE_MASK;
    unsigned handler;

    if (index >= MODES || kernel_bytes(MODE_TABLE, words, sizeof words) != sizeof words)
        return CAMERA_KIND_UNKNOWN;
    handler = (unsigned)(words[2 * index] | words[2 * index + 1] << 8);
    switch (handler) {
    case FOLLOW_HANDLER:
        return CAMERA_KIND_FOLLOW;
    case VERTICAL_HANDLER:
        return CAMERA_KIND_VERTICAL;
    case LEFT_WALL_HANDLER:
        return CAMERA_KIND_LEFT_WALL;
    case CARRIED_HANDLER:
        return CAMERA_KIND_CARRIED;
    default:
        return CAMERA_KIND_UNKNOWN;
    }
}

/* PlayerWallLeft and CameraModeLeftWall indexed it by the wall's depth. */
uint8_t wall_left_push(unsigned depth)
{
    uint8_t bytes[WALL_PUSH_BYTES];

    if (depth >= WALL_PUSH_BYTES || kernel_bytes(WALL_PUSH_TABLE, bytes, sizeof bytes) != sizeof bytes)
        return 0;
    return bytes[depth];
}
