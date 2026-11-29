/* The routines of object/stage05_objects_a.c. */
#ifndef RONDO_STAGE05_OBJECTS_A_H
#define RONDO_STAGE05_OBJECTS_A_H

#include <stdbool.h>
#include <stdint.h>

void BreakPieceByCount093A(uint8_t slot, uint8_t y);
void abi_BreakPieceByCount093A(void);
void PictureByArgument093A(uint8_t slot);
void abi_PictureByArgument093A(void);
void StartScriptAndVanish093A(uint8_t slot);
void abi_StartScriptAndVanish093A(void);
void ContactPicture093A(uint8_t slot);
void abi_ContactPicture093A(void);
void BreakableWall093A(uint8_t slot);
void abi_BreakableWall093A(void);
void DrawWallWhole093A(uint8_t slot);
void abi_DrawWallWhole093A(void);
void DrawWallScript093A(uint8_t slot, uint8_t item);
void abi_DrawWallScript093A(void);
void BreakableWallBroken093A(uint8_t slot, uint8_t state);
void abi_BreakableWallBroken093A(void);
void BannerSpelledOut093A(uint8_t slot, uint8_t y);
void abi_BannerSpelledOut093A(void);
void ClearBannerArea093A(uint8_t slot);
void abi_ClearBannerArea093A(void);
void WriteBannerGlyph093A(uint8_t slot);
void abi_WriteBannerGlyph093A(void);
void ExitWhenDoorHit093A(uint8_t slot);
void abi_ExitWhenDoorHit093A(void);
void CrumblingColumn093A(uint8_t slot, uint8_t y);
void abi_CrumblingColumn093A(void);
void DrawColumnWhole093A(uint8_t slot);
void abi_DrawColumnWhole093A(void);
void CrumbleColumnByTile093A(uint8_t slot, uint8_t state, uint8_t y);
void abi_CrumbleColumnByTile093A(void);
void FallingStone093A(uint8_t slot);
void abi_FallingStone093A(void);
void FallStone093A(uint8_t slot);
void abi_FallStone093A(void);
void WavingBackdrop093A(uint8_t slot);
void abi_WavingBackdrop093A(void);
void CopyWaveColumns093A(uint8_t column);
void abi_CopyWaveColumns093A(void);
void ByState093AB3D7(uint8_t slot);
void abi_ByState093AB3D7(void);
void ThrowWhenStruck093A(uint8_t slot);
void abi_ThrowWhenStruck093A(void);
void CarryChild093A(uint8_t slot);
void abi_CarryChild093A(void);
uint8_t FallCarryingThenBurst093A(uint8_t slot);
void abi_FallCarryingThenBurst093A(void);
void PlatformOnWater093A(uint8_t slot);
void abi_PlatformOnWater093A(void);
void LoomingPicture093A(uint8_t slot);
void abi_LoomingPicture093A(void);
uint8_t SparkOfRow093E(uint8_t slot, uint8_t row);
void abi_SparkOfRow093E(void);
void FloatToLine0940(uint8_t slot, uint8_t line);
void abi_FloatToLine0940(void);

#endif
