/*
 * player_camera_internal.h: what the camera's files share (player_camera.c, player_camera_move.c).
 */
#ifndef RONDO_PLAYER_CAMERA_INTERNAL_H
#define RONDO_PLAYER_CAMERA_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "player/player_camera.h"
#include "player/maria.h"
#include "player/player_internal.h"
#include "player/player_terrain.h"

enum {
    SCREEN_MIDDLE = 0x80,           /* where on the screen the player stops and the scroll takes over */
    PLAYER_MAX_X = 0xF0,            /* the right edge he stops at */
    PLAYER_MIN_X = 0x10             /* the left edge */
};

/* Which way his speed, or at no speed what pushes him, asks him to go along X. */
typedef enum XWay { X_NOWHERE, X_LEFT, X_RIGHT } XWay;

/* g.player_push: the bits the camera reads. */
enum {
    PUSH_LEFT = 0x04,               /* forces a wall check on the left */
    PUSH_RIGHT = 0x02,              /* forces a wall check on the right */
    PUSH_ADDS_X = 0x10,             /* the push along X is added to his speed */
    PUSH_ADDS_Y = 0x20,             /* the push along Y is added to his speed (and his Y fraction is the anchor's) */
    PUSH_LIFTS_SCROLL = 0x08        /* the push lifts the scroll: he moves down the screen by it, no camera mode runs */
};

XWay player_x_way(void);

/* @routine 0047:5F4 MovePlayerYIfMoving */
void player_move_y_if_moving(void);
/* @routine 0048:249 PlayerXOnScreen */
void player_x_on_screen(void);
/* @routine 0048:017 MovePlayerRight and 0048:15A MovePlayerLeft, 0048:298 MovePlayerDown, 0048:370 MovePlayerUp */
void player_move_right(void);
void player_move_left(void);
void player_move_down(void);
void player_move_up(void);
/* @routine 0048:003 MovePlayerRightOrWall and 0048:146 MovePlayerLeftOrWall: moves him unless there is a wall. */
void player_move_right_or_wall(void);
void player_move_left_or_wall(void);
/* @routine 0047:7BB PlayerWallRight and 0048:0F5 PlayerWallLeft: true when a wall stops him on that side. */
bool player_wall_right(void);
bool player_wall_left(void);
/* @routine 0048:0AF PlayerAtRightEdge and 0048:206 PlayerAtLeftEdge */
void player_at_right_edge(void);
void player_at_left_edge(void);
/* @routine 0047:6EF PlayerNextX: where his speed would put him along X, 8.8 (screen and fraction). */
uint16_t player_next_x(void);

/* ---- the probes of the character who plays: the camera moves Maria by her own wall, floor and column reads ---- */
enum { CHARACTER_MARIA = 1 };

static inline PlayerWallProbe camera_wall(uint8_t side)
{
    return g.character == CHARACTER_MARIA ? maria_wall(side) : player_wall(side);
}

static inline bool camera_floor(void)
{
    return g.character == CHARACTER_MARIA ? maria_floor() : player_floor();
}

static inline void camera_read_columns(void)
{
    if (g.character == CHARACTER_MARIA)
        maria_read_columns();
    else
        player_read_columns();
}

#endif
