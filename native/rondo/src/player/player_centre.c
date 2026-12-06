/*
 * player_centre.c: the walk that brings the player to the middle of the screen at the start of a stage (the stage holds it
 * on while bit 7 of g.stage_flags is set).
 */
#include <stdint.h>

#include "player/player_camera_internal.h"
#include "player/player_place.h"

enum {
    CENTRE_X = 0x80,
    CENTRE_STEP = 4,                    /* pixels a frame, the player one way and the layers' scroll the other */
    CENTRE_PAD_FRAMES = 0x80,           /* the frames his pad is held forced */
    CENTRE_HELD = 0x80,                 /* g.stage_flags: the walk is on */
    NEAR_MASK_BEFORE = 0xFC,            /* how near the middle counts as there: before the step, and after it */
    NEAR_MASK_AFTER = 0xF8,
    NEAR_ROUND = 2
};

/*
 * @routine 024D:72C StagePlayerToCentre
 * @routine 026D:6F6 StagePlayerToCentre026D
 * WHAT IT DOES: The walk that brings the player to the screen's middle while bit 7 of g.stage_flags is set: his pad is
 * held forced for $80 frames and his objects run each frame. Standing (state 0 or 1, step 0) he is shown in his start pose
 * and moved 4 pixels a frame towards X $80 while the layers scroll 4 the other way and the camera steps. The walk ends
 * when his X plus 2, masked with $FC before the step and $F8 after it, is $80: the bit, the forced frames and the start
 * pose are cleared.
 * WAITS: no.
 */
WaitRun stage_player_to_centre(void)
{
    Object *o = richter();

    if (o->substate == 0 && o->state < STATE_CROUCH) {
        PAD_FORCE_FRAMES(o) = CENTRE_PAD_FRAMES;
        PAD_FORCED(o) = 0;
        g.start_pose = 1;
        player_objects();
        if (((uint8_t)(object_px_x_in_screen(o) + NEAR_ROUND) & NEAR_MASK_BEFORE) != CENTRE_X) {
            if (!(object_px_x_in_screen(o) & 0x80)) {                    /* left of the middle: he goes right, the scroll back */
                g.step_x[0] = (int16_t)(-CENTRE_STEP * 0x100);
                player_place_x_add(o, (int)CENTRE_STEP);
            } else {
                g.step_x[0] = (int16_t)(CENTRE_STEP * 0x100);
                player_place_x_add(o, -(int)CENTRE_STEP);
            }
            stage_camera_step();
            if (((uint8_t)(object_px_x_in_screen(o) + NEAR_ROUND) & NEAR_MASK_AFTER) != CENTRE_X)
                return WAIT_DONE;
        }
        g.stage_flags &= (uint8_t)~CENTRE_HELD;
        PAD_FORCE_FRAMES(o) = 0;
        g.start_pose = 0;
        return WAIT_DONE;
    }
    PAD_FORCE_FRAMES(o) = CENTRE_PAD_FRAMES;
    PAD_FORCED(o) = 0;
    player_objects();
    return WAIT_DONE;
}
