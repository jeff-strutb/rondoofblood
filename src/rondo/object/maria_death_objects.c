/*
 * Her death's objects frame and her overlay's vectors to the run of her objects (bank $6E and $6D).
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

void abi_MariaRunObjects(void);                                     /* object/maria_objects_run.c */
ColumnsEnd PlayerAndCameraFrame(void);                              /* object/camera.c */

/*
 * @routine 01E1:39F MariaDeathObjects
 * @run 6E:C39F
 * WHAT IT DOES: The frame of her death's objects: her death's frame, the player's and the camera's frame, then the
 * run of her objects.
 * HOW: MariaDeathFrame, PlayerAndCameraFrame (through the kernel's vector at $40D8), MariaRunObjects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (the stage programs, through PlayerProgramDeathObjects, write A, X, Y
 * and the flags first).
 */
void MariaDeathObjects(void)
{
    JSR_AT(0xC3A2, MariaDeathFrame());
    JSR_AT(0xC3A5, (void)PlayerAndCameraFrame());
    JSR_AT(0xC3A8, MariaRunObjects());
}

void abi_MariaDeathObjects(void)
{
    MariaDeathObjects();
}

/*
 * @routine 01DD:009 MariaVecRunObjects
 * @run 6D:A009
 * WHAT IT DOES: Her overlay's vector to the run of her objects.
 * HOW: One jump.
 * WAITS: no.
 * Entry, exit: as MariaRunObjects.
 */
void abi_MariaVecRunObjects(void)
{
    abi_MariaRunObjects();
}

/*
 * @routine 01DD:00F MariaVecDeathObjects
 * @run 6D:A00F
 * WHAT IT DOES: Her overlay's vector to her death's objects frame.
 * HOW: One jump.
 * WAITS: no.
 * Entry, exit: as MariaDeathObjects.
 */
void abi_MariaVecDeathObjects(void)
{
    MariaDeathObjects();
}
