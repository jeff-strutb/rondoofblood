/*
 * player_centre.c: the walk that brings the player to the middle of the screen at the start of a stage (the stage holds it
 * on while bit 7 of g.stage_flags is set).
 */
#include <stdint.h>

#include "player/player_camera_internal.h"

enum {
    CENTRE_X = 0x80,
    CENTRE_STEP = 4,                    /* pixels a frame, the player one way and the layers' scroll the other */
    CENTRE_PAD_FRAMES = 0x80,           /* the frames his pad is held forced */
    CENTRE_HELD = 0x80,                 /* g.stage_flags: the walk is on */
    NEAR_WIDTH_BEFORE = 4,              /* how near the middle counts as there: X + 2 in this many pixels from $80, before the step */
    NEAR_WIDTH_AFTER = 8,               /* and after it (the reference masks X + 2 with $FC and $F8 and compares the byte with $80) */
    NEAR_ROUND = 2
};

/* Whether his X pixel is at the middle, X + 2 lying from $80 up to `width` pixels on. The reference (system/stage_play.c
   StagePlayerToCentreAt) adds 2 to OBJ_X_LO in a byte, masks it and compares with $80; the byte sums 0 and 1 of X $FE and $FF
   are not in the range $80 to $87, so the add done without the wrap gives the same on every X. */
static bool near_middle(const Object *o, unsigned width)
{
    unsigned x = (unsigned)object_px_x_in_screen(o) + NEAR_ROUND;

    return x >= CENTRE_X && x < CENTRE_X + width;
}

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
        if (!near_middle(o, NEAR_WIDTH_BEFORE)) {
            if (object_px_x_in_screen(o) < CENTRE_X) {                    /* left of the middle: he goes right, the scroll back */
                g.step_x[0] = (int16_t)(-CENTRE_STEP * 0x100);
                object_add_px_x_in_screen(o, (int)CENTRE_STEP);
            } else {
                g.step_x[0] = (int16_t)(CENTRE_STEP * 0x100);
                object_add_px_x_in_screen(o, -(int)CENTRE_STEP);
            }
            stage_camera_step();
            if (!near_middle(o, NEAR_WIDTH_AFTER))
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
