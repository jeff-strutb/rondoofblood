/*
 * view.c: the picture's margins (view.h).
 */
#include <stdint.h>

#include "video/view.h"

static int margin;
static int shown_now;

int view_margin(void)
{
    return margin;
}

void view_margin_set(int dots)
{
    margin = dots < 0 ? 0 : dots > VIEW_MARGIN_MAX ? VIEW_MARGIN_MAX : dots;
}

int view_shown(void)
{
    return shown_now > margin ? margin : shown_now;
}

void view_shown_set(int dots)
{
    shown_now = dots < 0 ? 0 : dots;
}

bool view_shows_x(int x)
{
    return x >= -view_shown() && x < VIEW_SCREEN_WIDTH + view_shown();
}

bool view_past_x(int x, int most)
{
    return x < -(view_shown() + most) || x >= VIEW_SCREEN_WIDTH + view_shown() + most;
}

int view_reach(void)
{
    int past = view_shown() + VIEW_UNSEEN;

    return past > VIEW_REACH ? past : VIEW_REACH;
}

/* The original's 256 dots are 4 to 3: a window half as wide again shows half as many more. */
int view_margin_shown(int window_width, int window_height)
{
    int shown;

    if (window_width <= 0 || window_height <= 0)
        return 0;
    shown = (int)(((int64_t)window_width * 3 * VIEW_SCREEN_WIDTH + 4 * window_height) / (8 * (int64_t)window_height)) - VIEW_SCREEN_WIDTH / 2;
    return shown < 0 ? 0 : shown > margin ? margin : shown;
}
