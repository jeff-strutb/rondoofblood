/*
 * object_sprites.h: the sprite list of the frame's objects (src/rondo/system/layer_draw.c).
 */
#ifndef RONDO_OBJECT_SPRITES_H
#define RONDO_OBJECT_SPRITES_H

/*
 * @routine 00D1:000 WriteObjectSprites
 * @routine 00D1:066 EmitObjectSprites
 * Builds the sprite list for the frame: every object in the section's list that has a frame and shows this frame, a part
 * at a time, until the room for sprites runs out. The kernel's frame calls it last, after the mode's work. The tables it
 * reads (the sprite sets, the frames' parts, the mirror and edge values, the order lists) are in the bank the scene's
 * or stage's reads fill for it.
 */
void object_sprites_write(void);

#endif
