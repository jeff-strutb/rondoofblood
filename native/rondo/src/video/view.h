/*
 * view.h: how much more than the original's screen the picture shows. The original's 256 dots stay the middle of a wide picture, dot
 * for dot, and the picture goes on past them by the same number of dots on each side, the margin: as far as the window is wide, out to
 * 32 to 9. What is seen is in play: the rules that ask whether something is on the screen ask it of the picture. A margin of 0 is the
 * original's own picture, and its rules.
 */
#ifndef RONDO_VIEW_H
#define RONDO_VIEW_H

#include <stdbool.h>

#define VIEW_SCREEN_WIDTH 256
#define VIEW_REACH 64                   /* the original brings its objects in and lets them go so many dots outside its screen */
#define VIEW_UNSEEN 21                  /* a picture wider than that needs them this far outside itself: at 16 to 9 it is still the original's 64 */
#define VIEW_MARGIN_MAX 214             /* 32 to 9 */

#define VIEW_WINDOW_WIDE 16            /* the shape the game's window opens at, and the one shown where there is no window */
#define VIEW_WINDOW_HIGH 9

/* The most the picture may show past the original's screen on each side: VIEW_MARGIN_MAX in a joined stage (world/), and 0 in all else, which
   is the original's own picture. */
int view_margin(void);
void view_margin_set(int dots);
/* How many of them a window of that shape shows: none at 4 to 3 or narrower, all at 32 to 9 or wider. */
int view_margin_shown(int window_width, int window_height);
/* The dots the window shows past the original's screen on each side as this frame is played; 0 where the picture is the original's own.
   The rules that ask whether something is on the screen ask by this: what is seen is in play. */
int view_shown(void);
void view_shown_set(int dots);
bool view_shows_x(int x);
/* Whether `x` is more than `most` dots outside the picture: where a thing thrown is let go in a joined stage. */
bool view_past_x(int x, int most);
/* How far outside the original's screen objects come in and are let go. */
int view_reach(void);

#endif
