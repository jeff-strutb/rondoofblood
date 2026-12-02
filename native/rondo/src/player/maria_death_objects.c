/*
 * maria_death_objects.c: the frame of Maria's death's objects, which the stage's programs run while she dies.
 */
#include "player/maria_hurt.h"
#include "player/player_camera.h"

/*
 * @routine 01E1:39F MariaDeathObjects
 * @routine 01DD:00F MariaVecDeathObjects (her overlay's vector to it: one jump)
 * WHAT IT DOES: The frame of her death's objects: her death's frame, the player's and the camera's frame, then the run of her
 * objects.
 * WAITS: no (the camera's frame it runs never waits; its WaitRun result is dropped).
 */
void maria_death_objects(void)
{
    maria_death_frame();
    (void)player_camera_frame();
    (void)maria_run_objects();
}
