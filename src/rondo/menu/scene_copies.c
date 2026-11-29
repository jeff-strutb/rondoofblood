/*
 * The scene overlays' copies of the script commands and object helpers that no call names in their own files: the
 * script command that starts a list, the routine that empties every object and the one that places one.
 */
#include "machine.h"
#include "access.h"
#include "ram.h"
#include "routines.h"
#include "front_end.h"
#include "scene_engine.h"
#include "scene_engine_b.h"
#include "scene_copies.h"

extern const SceneOverlay SCENE_0E, SCENE_0C, SCENE_02;   /* menu/scene_0e.c, scene_0c.c, scene_02.c */
extern const SceneLayoutB SCENE_58_LAYOUT;                /* menu/scene_58.c */

/*
 * @routine 1E61:0CB Scene0ECommandStartList
 * @run 6B:80CB
 * WHAT IT DOES: Starts on list channel 0 the list the script names and steps past the command.
 * HOW: SceneCommandStartList.
 * WAITS: no.
 * Entry: from the script step, Y 3. Exit: as the advance.
 */
Exit Scene0ECommandStartList(void)
{
    return SceneCommandStartList(&SCENE_0E);
}

void abi_Scene0ECommandStartList(void)
{
    exit_shim(Scene0ECommandStartList());
}

/*
 * @routine 1E61:15E Scene0EClearObjects
 * @run 6B:815E
 * WHAT IT DOES: Empties every object slot.
 * HOW: SceneClearObjects.
 * WAITS: no.
 * Entry: nothing. Exit: X $58, Z and C set, N clear.
 */
void Scene0EClearObjects(void)
{
    SceneClearObjects(&SCENE_0E);
}

void abi_Scene0EClearObjects(void)
{
    Scene0EClearObjects();
    cpu.x = 0x58;
    abi_nz(0);
    abi_flag(P_C, true);
}

/*
 * @routine 1E61:168 Scene0EPlaceObject
 * @run 6B:8168
 * WHAT IT DOES: Empties an object and gives it the place four script bytes name.
 * HOW: ScenePlaceObject.
 * WAITS: no.
 * Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
 */
Exit Scene0EPlaceObject(uint8_t object, uint8_t y)
{
    return ScenePlaceObject(&SCENE_0E, object, y);
}

void abi_Scene0EPlaceObject(void)
{
    exit_shim(Scene0EPlaceObject(cpu.x, cpu.y));
}

/*
 * @routine 20BC:0CF Scene0CCommandStartList
 * @run 6B:80CF
 * WHAT IT DOES: Starts on list channel 0 the list the script names and steps past the command.
 * HOW: SceneCommandStartList.
 * WAITS: no.
 * Entry: from the script step, Y 3. Exit: as the advance.
 */
Exit Scene0CCommandStartList(void)
{
    return SceneCommandStartList(&SCENE_0C);
}

void abi_Scene0CCommandStartList(void)
{
    exit_shim(Scene0CCommandStartList());
}

/*
 * @routine 20BC:162 Scene0CClearObjects
 * @run 6B:8162
 * WHAT IT DOES: Empties every object slot.
 * HOW: SceneClearObjects.
 * WAITS: no.
 * Entry: nothing. Exit: X $58, Z and C set, N clear.
 */
void Scene0CClearObjects(void)
{
    SceneClearObjects(&SCENE_0C);
}

void abi_Scene0CClearObjects(void)
{
    Scene0CClearObjects();
    cpu.x = 0x58;
    abi_nz(0);
    abi_flag(P_C, true);
}

/*
 * @routine 20BC:16C Scene0CPlaceObject
 * @run 6B:816C
 * WHAT IT DOES: Empties an object and gives it the place four script bytes name.
 * HOW: ScenePlaceObject.
 * WAITS: no.
 * Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
 */
Exit Scene0CPlaceObject(uint8_t object, uint8_t y)
{
    return ScenePlaceObject(&SCENE_0C, object, y);
}

void abi_Scene0CPlaceObject(void)
{
    exit_shim(Scene0CPlaceObject(cpu.x, cpu.y));
}

/*
 * @routine 224B:0C1 Scene02CommandStartList
 * @run 6B:80C1
 * WHAT IT DOES: Starts on list channel 0 the list the script names and steps past the command.
 * HOW: SceneCommandStartList.
 * WAITS: no.
 * Entry: from the script step, Y 3. Exit: as the advance.
 */
Exit Scene02CommandStartList(void)
{
    return SceneCommandStartList(&SCENE_02);
}

void abi_Scene02CommandStartList(void)
{
    exit_shim(Scene02CommandStartList());
}

/*
 * @routine 224B:154 Scene02ClearObjects
 * @run 6B:8154
 * WHAT IT DOES: Empties every object slot.
 * HOW: SceneClearObjects.
 * WAITS: no.
 * Entry: nothing. Exit: X $58, Z and C set, N clear.
 */
void Scene02ClearObjects(void)
{
    SceneClearObjects(&SCENE_02);
}

void abi_Scene02ClearObjects(void)
{
    Scene02ClearObjects();
    cpu.x = 0x58;
    abi_nz(0);
    abi_flag(P_C, true);
}

/*
 * @routine 224B:15E Scene02PlaceObject
 * @run 6B:815E
 * WHAT IT DOES: Empties an object and gives it the place four script bytes name.
 * HOW: ScenePlaceObject.
 * WAITS: no.
 * Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
 */
Exit Scene02PlaceObject(uint8_t object, uint8_t y)
{
    return ScenePlaceObject(&SCENE_02, object, y);
}

void abi_Scene02PlaceObject(void)
{
    exit_shim(Scene02PlaceObject(cpu.x, cpu.y));
}

/*
 * @routine 267B:18E Scene58ClearObjects
 * @run 6B:818E
 * WHAT IT DOES: Empties every object slot.
 * HOW: SceneBClearObjects.
 * WAITS: no.
 * Entry: nothing. Exit: X $58, Z and C set, N clear.
 */
void Scene58ClearObjects(void)
{
    SceneBClearObjects(&SCENE_58_LAYOUT);
}

void abi_Scene58ClearObjects(void)
{
    Scene58ClearObjects();
    cpu.x = 0x58;
    abi_nz(0);
    abi_flag(P_C, true);
}

/*
 * @routine 267B:198 Scene58PlaceObject
 * @run 6B:8198
 * WHAT IT DOES: Empties an object and gives it the place four script bytes name.
 * HOW: SceneBPlaceObject.
 * WAITS: no.
 * Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
 */
Exit Scene58PlaceObject(uint8_t object, uint8_t y)
{
    return SceneBPlaceObject(&SCENE_58_LAYOUT, object, y);
}

void abi_Scene58PlaceObject(void)
{
    exit_shim(Scene58PlaceObject(cpu.x, cpu.y));
}

/*
 * @routine 2703:2A4 Scene5ALoadPatterns
 * @run 6B:82A4
 * WHAT IT DOES: Scene58LoadPatterns' code in this overlay: loads five sets of patterns into VRAM $7000 and empties
 * the object.
 * HOW: SceneBLoadPatterns.
 * WAITS: no.
 * Entry: X the object, Y as the caller set it. Exit: as ClearObject.
 */
ObjExit Scene5ALoadPatterns(uint8_t object, uint8_t y)
{
    return SceneBLoadPatterns(0x82A4, y, object);
}

void abi_Scene5ALoadPatterns(void)
{
    scene_obj_shim(Scene5ALoadPatterns(cpu.x, cpu.y));
}

/*
 * @routine 2703:53A Scene5ASparkleFall
 * @run 6B:853A
 * WHAT IT DOES: Scene58SparkleFall's code in this overlay: the object falls faster by $40/256 and goes once below
 * the screen.
 * HOW: SceneBSparkleFall.
 * WAITS: no.
 * Entry: X the object. Exit: as SceneBSparkleFall.
 */
ObjExit Scene5ASparkleFall(uint8_t object)
{
    return SceneBSparkleFall(0x853A, object);
}

void abi_Scene5ASparkleFall(void)
{
    scene_obj_shim(Scene5ASparkleFall(cpu.x));
}
