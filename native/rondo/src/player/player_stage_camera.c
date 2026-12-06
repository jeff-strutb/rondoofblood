/*
 * player_stage_camera.c: the stage's camera step: the layers' scroll moved by the steps the player's move left (player_camera.c),
 * each layer entry at its own fraction of entry 0's (the parallax), by the section's camera mode of the stage overlay.
 *
 * Only the modes the first stage uses are here, with the pieces they share: mode $0F (the first stage's), and $0D and $11,
 * which differ from it in a few lines. The other modes of the overlay (the rest of its table) are not converted:
 * stage_camera_mode_other, wanted in player_camera.h, stands for them.
 */
#include <stdbool.h>
#include <stdint.h>

#include "player/player_camera_internal.h"
#include "system/layers.h"

enum {
    MODE_NONE_FROM = 0x80,              /* a mode with bit 7 set does nothing */
    MODE_LEVEL_Y = 0x0D,                /* entry 0 moves along X, the scroll Y from the level's word */
    MODE_PARALLAX_FIXED = 0x0F,         /* as $0D, with fixed parallax steps: the first stage's */
    MODE_PARALLAX = 0x11,               /* entry 0 moves along X, the parallax steps follow it */
    FIRST_PARALLAX = 1,                 /* the parallax entries */
    LAST_PARALLAX = 6,
    FIXED_STEP_ENTRY = 2,               /* entry 2's step along X: its fraction */
    FIXED_STEP_FRACTION = 0x40,
    FIXED_STEPS_FIRST = 3               /* entries 3 to 6: their steps along X: the whole part */
};

/* Entries 3 to 6 of mode $0F: their steps' whole parts (8.8: 1, 4, 8 and 10 pixels a frame). */
static const int16_t fixed_steps[] = { 0x0100, 0x0400, 0x0800, 0x0A00 };

/* The modes after which the camera step moves the player against the scroll along Y: 4, 5, 7, 9, $0D, $13, $15, $16, $1C. */
static const uint8_t player_moves_with_y[] = { 0x04, 0x05, 0x07, 0x09, 0x0D, 0x13, 0x15, 0x16, 0x1C };

/* An entry's step along X as one word. */
static uint16_t step_x(unsigned entry)
{
    return (uint16_t)g.step_x[entry];
}

static void set_step_x(unsigned entry, uint16_t step)
{
    g.step_x[entry] = (int16_t)step;
}

/*
 * @routine 0255:132 ScrollStepXHalf
 * @routine 0255:131 ScrollStepXHalfOf0 (the same with entry 0 the one halved)
 * @routine 0255:12F ScrollStepXHalfOf0To1 (and entry 1 the one set)
 * WHAT IT DOES: Sets entry `to`'s step along X to half entry `from`'s, its sign kept.
 * WAITS: no.
 */
static void scroll_step_x_half(unsigned from, unsigned to)
{
    uint16_t step = step_x(from);

    set_step_x(to, (uint16_t)((step >> 1) | (step & 0x8000)));
}

/* Entry `to`'s step along X: entry `from`'s plus `add`. */
static void parallax_step_plus(unsigned from, unsigned to, uint8_t add)
{
    set_step_x(to, (uint16_t)(step_x(from) + add));
}

/*
 * @routine 0255:685 CameraParallaxAdvance
 * WHAT IT DOES: Moves the parallax entries 1 to 6 along X by their steps.
 * WAITS: no.
 */
static void camera_parallax_advance(void)
{
    unsigned entry;

    for (entry = FIRST_PARALLAX; entry <= LAST_PARALLAX; entry++)
        scroll_x_advance(entry);
}

/*
 * @routine 0255:644 CameraParallaxSteps
 * WHAT IT DOES: Sets the parallax steps from entry 0's: entries 1, 2 and 3 each half the one before, entries 4, 5 and 6
 * entries 1, 2 and 3 plus $40, $20 and $10 in the low byte; then moves them all.
 * WAITS: no.
 */
static void camera_parallax_steps(void)
{
    scroll_step_x_half(0, 1);
    parallax_step_plus(1, 4, 0x40);
    scroll_step_x_half(1, 2);
    parallax_step_plus(2, 5, 0x20);
    scroll_step_x_half(2, 3);
    parallax_step_plus(3, 6, 0x10);
    camera_parallax_advance();
}

/*
 * @routine 0255:3EB CameraMode0D
 * WHAT IT DOES: Camera mode $0D: entry 0 moves along X, its scroll Y comes from the level word, and the fixed Y offset is
 * cleared.
 * WAITS: no.
 */
static void camera_mode_level_y(void)
{
    scroll_x_advance(0);
    scroll_y_from_level_word();
    g.scroll_y_offset = 0;
}

/*
 * @routine 0255:3C5 CameraMode0F
 * WHAT IT DOES: Camera mode $0F, the first stage's: as mode $0D, then entry 2's X step low byte $40 and the high bytes of
 * entries 3 to 6 1, 4, 8 and $0A, and the parallax entries moved.
 * WAITS: no.
 */
static void camera_mode_parallax_fixed(void)
{
    unsigned i;

    camera_mode_level_y();
    /* The original wrote one byte of each step, the other kept. Kept live (unproven that it is 0): the entries start at 0 (stage start and
       reset clear g.step_x) but mode $11 of the same stage writes all six parallax steps whole (camera_parallax_steps), so the other part
       is whatever the mode before left. Written as the whole step: entry 2's whole part kept with the fraction $40, entries 3 to 6's
       fraction kept with their whole parts. */
    g.step_x[FIXED_STEP_ENTRY] = (int16_t)((g.step_x[FIXED_STEP_ENTRY] & ~0xFF) | FIXED_STEP_FRACTION);
    for (i = 0; i < sizeof fixed_steps / sizeof fixed_steps[0]; i++)
        g.step_x[FIXED_STEPS_FIRST + i] = (int16_t)((g.step_x[FIXED_STEPS_FIRST + i] & 0xFF) | fixed_steps[i]);
    camera_parallax_advance();
}

/*
 * @routine 0255:38D CameraMode11
 * WHAT IT DOES: Camera mode $11: entry 0 moves along X, then the parallax steps.
 * WAITS: no.
 */
static void camera_mode_parallax(void)
{
    scroll_x_advance(0);
    camera_parallax_steps();
}

/*
 * @routine 0255:0DB StageCameraModeDispatch
 * WHAT IT DOES: Runs the section's camera mode of the stage overlay; a mode of $80 or more does nothing.
 * WAITS: no.
 */
static void stage_camera_mode(void)
{
    unsigned mode = g.camera_mode;

    if (mode >= MODE_NONE_FROM)
        return;
    switch (mode) {
    case MODE_LEVEL_Y:
        camera_mode_level_y();
        break;
    case MODE_PARALLAX_FIXED:
        camera_mode_parallax_fixed();
        break;
    case MODE_PARALLAX:
        camera_mode_parallax();
        break;
    default:
        stage_camera_mode_other(mode);
        break;
    }
}

/*
 * @routine 024D:0BF StageCameraStep
 * @routine 026D:0A8 StageCameraStep026D
 * @routine 12CD:0BF StageCameraStep12CD
 * @routine 10BD:0BF MapThenFadeB10BD
 * @routine 0255:08D CameraStep
 * WHAT IT DOES: The camera's frame: the layers' speeds cleared, the section's camera mode run, the speeds taken from the
 * bands, and in the camera modes 4, 5, 7, 9, $0D, $13, $15, $16 and $1C the player moved against the scroll along Y (his
 * Y goes up by the speed of entry 0's scroll less its band's, negated).
 * WAITS: no.
 */
WaitRun stage_camera_step(void)
{
    Object *o = richter();
    unsigned i;

    scroll_speeds_clear();
    stage_camera_mode();
    scroll_speeds_from_bands();
    for (i = 0; i < sizeof player_moves_with_y; i++) {
        if (g.camera_mode == player_moves_with_y[i]) {
            int8_t against = (int8_t)(uint8_t)(0u - g.speed_y[0]);
            object_set_px_y(o, (uint16_t)(object_px_y(o) + against));
            break;
        }
    }
    return WAIT_DONE;
}
