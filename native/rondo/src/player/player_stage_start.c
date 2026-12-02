/*
 * player_stage_start.c: the first routine of each stage program's start. The original had 23 copies, one in each stage
 * overlay, that differ only in the address of the demo record they leave for the demo reader; here they are one function and
 * a table of the 23 addresses (data/player_hurt_tables.h).
 *
 * While the game runs (g.game_running not zero) the start clears the random bytes, the wave counter, the frame tick and the
 * two bytes of the demo's pad, and points the demo reader at the stage's own record. Nothing happens while it does not run.
 */
#include <stdint.h>

#include "data/player_hurt_tables.h"
#include "hud/hud.h"
#include "player/player.h"
#include "player/player_hurt.h"
#include "system/state.h"

/*
 * @routine 024D:0CB ResetStageVariables024D
 * @routine 050D:0CB ResetStageVariables050D
 * @routine 05BD:0CB ResetStageVariables05BD
 * @routine 071D:0CB ResetStageVariables071D
 * @routine 07CD:0CB ResetStageVariables07CD
 * @routine 087D:0CB ResetStageVariables087D
 * @routine 092D:0CB ResetStageVariables092D
 * @routine 09DD:0CB ResetStageVariables09DD
 * @routine 0A8D:0CB ResetStageVariables0A8D
 * @routine 0B3D:0CB ResetStageVariables0B3D
 * @routine 0BED:0CB ResetStageVariables0BED
 * @routine 0C9D:0CB ResetStageVariables0C9D
 * @routine 0D4D:0CB ResetStageVariables0D4D
 * @routine 0DFD:0CB ResetStageVariables0DFD
 * @routine 0EAD:0CB ResetStageVariables0EAD
 * @routine 0F5D:0CB ResetStageVariables0F5D
 * @routine 100D:0CB ResetStageVariables100D
 * @routine 10BD:0CB ResetStageVariables10BD
 * @routine 116D:0CB ResetStageVariables116D
 * @routine 12CD:0CB ResetStageVariables12CD
 * @routine 160D:0CB ResetStageVariables160D
 * @routine 16BD:0CB ResetStageVariables16BD
 * @routine 18CD:0CB ResetStageVariables18CD
 * WHAT IT DOES: While the game runs, clears the four random bytes, the wave counter, the frame tick and the demo's two pad
 * bytes (the pad it gave the frame before, and the frames left of the record's current pad), and points the demo reader at
 * the record of stage program `program`.
 * WAITS: no.
 */
void player_stage_start_reset(unsigned program)
{
    unsigned i;

    if (g.game_running == 0)
        return;
    for (i = 0; i < sizeof g.random; i++)
        g.random[i] = 0;
    g.wave_counter = 0;
    g.frame_tick = 0;
    g.demo_pad_last = 0;
    g.demo_pad_frames = 0;
    demo_pad_start(player_stage_demo_record(program));
}

/*
 * @routine 024D:0CB PlayerStageStart
 * WHAT IT DOES: The stage's own start of the player's variables, as the stage flow calls it: the reset of the stage program the stage
 * in play has (the overlay the stage's second scene read). A stage with no program of its own (a screens' scene) does nothing.
 * WAITS: no.
 */
void player_stage_start(void)
{
    int program = player_stage_program(g.stage & 0x3F, (g.stage & 0x80) != 0);

    if (program >= 0)
        player_stage_start_reset((unsigned)program);
}
