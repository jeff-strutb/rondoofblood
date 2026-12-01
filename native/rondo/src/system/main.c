/*
 * main.c: Rondo of Blood on NativePCE. Stage 0: an empty game. update runs 60 times a second (a video frame of the
 * original); draw sets a blank picture at the console's size (256 x 240, the pixel the console's lowest clock gives,
 * api.md 3.1). The game's own work comes in with the stages after this one.
 */
#include "npce/npce.h"

static void update(const npce_input *input)
{
    (void)input;
}

static void draw(float between)
{
    npce_screen s = {0};
    (void)between;
    s.width = 256;
    s.height = 240;
    s.pixel_width = NPCE_PIXEL_256;
    s.blank = 1;
    npce_screen_set(&s);
}

int main(int argc, char **argv)
{
    static npce_game game;
    game.title = "Rondo of Blood";
    game.id = "rondo";
    game.update_hz = 60;
    game.update = update;
    game.draw = draw;
    return npce_run(&game, argc, argv);
}
