/*
 * unit_menu_native.c: the native side of unit_menu.c's units. Only the native headers are included here.
 *
 * The native scene objects call the video (vram_read, vram_write) and the glyph objects; the units never run those paths,
 * so the harness links stand-ins that end the case with the name of the reach (a case that reaches one is a finding).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "menu/menu_internal.h"
#include "system/state.h"

static void reached(const char *what)
{
    fprintf(stderr, "unit_menu: the native side reached %s\n", what);
    exit(2);
}

uint16_t vram_read(uint16_t address) { (void)address; reached("vram_read"); return 0; }
void vram_write(uint16_t address, const uint16_t *words, uint32_t count) { (void)address; (void)words; (void)count; reached("vram_write"); }
void vram_fill(uint16_t address, uint16_t word, uint32_t count) { (void)address; (void)word; (void)count; reached("vram_fill"); }
void glyph_object_step(unsigned object) { (void)object; reached("glyph_object_step"); }

void native_clear_object(const uint32_t *in, uint32_t *out)
{
    (void)out;
    object_clear(in[0]);
}

void native_apply_velocity(const uint32_t *in, uint32_t *out)
{
    (void)out;
    object_apply_velocity(in[0]);
}

/* in: the slot, the step, the timer, the two halves of the list */
void native_step_frames(const uint32_t *in, uint32_t *out)
{
    /* the record's list is in RAM, zero past the six staged bytes (a step of 4 reads byte 8): the same here */
    uint8_t list[16] = {
        (uint8_t)(in[3] >> 16), (uint8_t)(in[3] >> 8), (uint8_t)in[3],
        (uint8_t)(in[4] >> 16), (uint8_t)(in[4] >> 8), (uint8_t)in[4]
    };

    g.objects[in[0]].frame = 0xEE;
    out[0] = object_step_frames(in[0], list);
}

/* One frame of the scene's objects: only the staged slot has a kind. */
void native_scene_object(const uint32_t *in, uint32_t *out)
{
    (void)in;
    (void)out;
    scene_objects_step();
}
