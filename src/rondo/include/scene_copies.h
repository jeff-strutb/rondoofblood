/* The routines of menu/scene_copies.c. */
#ifndef RONDO_SCENE_COPIES_H
#define RONDO_SCENE_COPIES_H

#include <stdint.h>
#include "front_end.h"

Exit Scene0ECommandStartList(void);
void abi_Scene0ECommandStartList(void);
void Scene0EClearObjects(void);
void abi_Scene0EClearObjects(void);
Exit Scene0EPlaceObject(uint8_t object, uint8_t y);
void abi_Scene0EPlaceObject(void);
Exit Scene0CCommandStartList(void);
void abi_Scene0CCommandStartList(void);
void Scene0CClearObjects(void);
void abi_Scene0CClearObjects(void);
Exit Scene0CPlaceObject(uint8_t object, uint8_t y);
void abi_Scene0CPlaceObject(void);
Exit Scene02CommandStartList(void);
void abi_Scene02CommandStartList(void);
void Scene02ClearObjects(void);
void abi_Scene02ClearObjects(void);
Exit Scene02PlaceObject(uint8_t object, uint8_t y);
void abi_Scene02PlaceObject(void);
void Scene58ClearObjects(void);
void abi_Scene58ClearObjects(void);
Exit Scene58PlaceObject(uint8_t object, uint8_t y);
void abi_Scene58PlaceObject(void);
ObjExit Scene5ALoadPatterns(uint8_t object, uint8_t y);
void abi_Scene5ALoadPatterns(void);
ObjExit Scene5ASparkleFall(uint8_t object);
void abi_Scene5ASparkleFall(void);

#endif
