/*
 * mode_state.c: the small routines that change the game mode and the score (src/rondo/system/game_mode.c). They touch
 * only the game's state, so the unit harness links this file alone.
 */
#include "system/mode.h"
#include "system/state.h"

#define STOCK_AT_START 3

/*
 * @routine 0045:4BA SetGameMode
 * WHAT IT DOES: Sets the game mode, with its done flag and its sub-mode cleared.
 */
void mode_set(uint8_t mode)
{
    g.game_mode = mode;
    g.mode_done = 0;
    g.game_sub_mode = 0;
    g.sub_step = 0;
}

/*
 * @routine 0045:4B7 NextGameMode
 * WHAT IT DOES: Goes on to the next game mode.
 */
uint8_t mode_next(void)
{
    uint8_t mode = (uint8_t)(g.game_mode + 1);

    mode_set(mode);
    return mode;
}

/*
 * @routine 0045:4C1 NextSubMode
 * WHAT IT DOES: Goes on to the next sub-mode, its step cleared.
 */
uint8_t sub_mode_next(void)
{
    g.game_sub_mode++;
    g.sub_step = 0;
    return g.game_sub_mode;
}

/*
 * @routine 0045:4C9 ResetScoreCounters
 * WHAT IT DOES: Starts a run's score and stock: the score and the score to add zero, the stock three.
 */
void score_reset(void)
{
    g.score_add[0] = 0;
    g.score_add[1] = 0;
    g.score[0] = 0;
    g.score[1] = 0;
    g.score[2] = 0;
    g.stock = STOCK_AT_START;
    g.stage_field_93 = 0;
}
