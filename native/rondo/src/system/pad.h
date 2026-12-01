/*
 * pad.h: the pads as the original's kernel kept them (ex_joysns, System Card guide 4.5). The bytes are the card's: bit 0
 * button I, 1 II, 2 select, 3 run, 4 up, 5 right, 6 down, 7 left.
 */
#ifndef RONDO_PAD_H
#define RONDO_PAD_H

#include <stdbool.h>
#include <stdint.h>

#include "npce/npce.h"

#define PAD_I 0x01
#define PAD_II 0x02
#define PAD_SELECT 0x04
#define PAD_RUN 0x08
#define PAD_UP 0x10
#define PAD_RIGHT 0x20
#define PAD_DOWN 0x40
#define PAD_LEFT 0x80
#define PADS 5

/* ex_joysns at the vertical blank: the pads from the input given to update, and what each newly pressed. */
void pad_read(const npce_input *input);
uint8_t pad_held(unsigned pad);         /* the buttons down now (the card's BiosJoy bytes) */
uint8_t pad_pressed(unsigned pad);      /* the buttons newly down since the last frame (BiosJoyTrigger for the first pad) */
/* The card's soft reset: select newly pressed while run is held, on the first pad. */
bool pad_soft_reset(void);
/* Replaces the pad's read of this frame (held and newly pressed): the demo's record plays the pad back through it. */
void pad_override(unsigned pad, uint8_t held, uint8_t pressed);

#endif
