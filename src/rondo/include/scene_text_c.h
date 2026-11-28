/* The routines of menu/scene_text_c.c. */
#ifndef RONDO_SCENE_TEXT_C_H
#define RONDO_SCENE_TEXT_C_H

#include <stdbool.h>
#include <stdint.h>
#include "routines.h"

/* Y and V as a step leaves them; a part not set is what the step was entered with. */
typedef struct { uint8_t y; bool y_set; bool v; bool v_set; } SceneTextExit;

void SceneTextObjectAt(uint16_t at, uint8_t slot);
void Scene58TextObject(uint8_t slot);
void abi_Scene58TextObject(void);
SceneTextExit SceneTextStartAt(uint16_t at, uint8_t *slot);
SceneTextExit Scene58TextStart(uint8_t *slot);
void abi_Scene58TextStart(void);
void SceneTextSkipSpaceAt(uint16_t at, uint8_t slot);
void Scene58TextSkipSpace(uint8_t slot);
void abi_Scene58TextSkipSpace(void);
SceneTextExit SceneTextPatternsAt(uint16_t at, uint8_t slot);
SceneTextExit Scene58TextPatterns(uint8_t slot);
void abi_Scene58TextPatterns(void);
SceneTextExit SceneTextWriteAt(uint16_t at, uint8_t *slot);
SceneTextExit Scene58TextWrite(uint8_t *slot);
void abi_Scene58TextWrite(void);
SceneTextExit SceneTextNextGlyphAt(uint16_t at, uint8_t *slot);
SceneTextExit Scene58TextNextGlyph(uint8_t *slot);
void abi_Scene58TextNextGlyph(void);
void SceneTextLineDoneAt(uint16_t at, uint8_t slot);
void Scene58TextLineDone(uint8_t slot);
void abi_Scene58TextLineDone(void);
void SceneTextReturnAt(uint16_t at);
void Scene58TextReturn(void);
void abi_Scene58TextReturn(void);
SceneTextExit SceneTextBlankGlyphAt(uint16_t at, uint8_t *slot);
SceneTextExit Scene58TextBlankGlyph(uint8_t *slot);
void abi_Scene58TextBlankGlyph(void);
SceneTextExit SceneTextDrawGlyphAt(uint16_t at, uint8_t *slot);
SceneTextExit Scene58TextDrawGlyph(uint8_t *slot);
void abi_Scene58TextDrawGlyph(void);
uint8_t SceneTextShiftGlyphAt(uint16_t at, uint8_t x);
uint8_t Scene58TextShiftGlyph(uint8_t x);
void abi_Scene58TextShiftGlyph(void);
SceneTextExit SceneTextGlyphVramAddressAt(uint16_t at, uint8_t slot);
SceneTextExit Scene58TextGlyphVramAddress(uint8_t slot);
void abi_Scene58TextGlyphVramAddress(void);
AxisMove SceneTextRiseAt(uint16_t at, uint8_t slot);
AxisMove Scene58TextRise(uint8_t slot);
void abi_Scene58TextRise(void);
SceneTextExit SceneTextShowAt(uint16_t at, uint8_t slot);
SceneTextExit Scene58TextShow(uint8_t slot);
void abi_Scene58TextShow(void);
void SceneTextEndAt(uint16_t at, uint8_t slot);
void Scene58TextEnd(uint8_t slot);
void abi_Scene58TextEnd(void);
void SceneEffectsVecStep(void);
void abi_SceneEffectsVecStep(void);
SceneTextExit Scene5AQuakeScroll(uint8_t slot);
void abi_Scene5AQuakeScroll(void);
SceneTextExit Scene5AJitterScroll(void);
void abi_Scene5AJitterScroll(void);
void Scene5ATextObject(uint8_t slot);
void abi_Scene5ATextObject(void);
SceneTextExit Scene5ATextStart(uint8_t *slot);
void abi_Scene5ATextStart(void);
void Scene5ATextSkipSpace(uint8_t slot);
void abi_Scene5ATextSkipSpace(void);
SceneTextExit Scene5ATextPatterns(uint8_t slot);
void abi_Scene5ATextPatterns(void);
SceneTextExit Scene5ATextWrite(uint8_t *slot);
void abi_Scene5ATextWrite(void);
SceneTextExit Scene5ATextNextGlyph(uint8_t *slot);
void abi_Scene5ATextNextGlyph(void);
void Scene5ATextLineDone(uint8_t slot);
void abi_Scene5ATextLineDone(void);
void Scene5ATextReturn(void);
void abi_Scene5ATextReturn(void);
SceneTextExit Scene5ATextBlankGlyph(uint8_t *slot);
void abi_Scene5ATextBlankGlyph(void);
SceneTextExit Scene5ATextDrawGlyph(uint8_t *slot);
void abi_Scene5ATextDrawGlyph(void);
uint8_t Scene5ATextShiftGlyph(uint8_t x);
void abi_Scene5ATextShiftGlyph(void);
SceneTextExit Scene5ATextGlyphVramAddress(uint8_t slot);
void abi_Scene5ATextGlyphVramAddress(void);
AxisMove Scene5ATextRise(uint8_t slot);
void abi_Scene5ATextRise(void);
SceneTextExit Scene5ATextShow(uint8_t slot);
void abi_Scene5ATextShow(void);
void Scene5ATextEnd(uint8_t slot);
void abi_Scene5ATextEnd(void);

#endif
