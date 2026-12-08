/*
 * stage9_message.c: stage 9's message banner (kind $4A), whose code lies in the stage's bank 12 (sector 0ECC; the objects' overlay's
 * stub at $AC3D maps it at $C000 and calls $D406, on to $D987). It types its text a glyph every eighth frame, as stage 5's banner does
 * with the same clearing and glyph code (object/banner.h). Written from the reference C (src/rondo: calls_b43.c, calls_b45.c,
 * stage_loose_s_c.c, stage_loose_t_c.c, calls_b49.c).
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage9_tables.h"
#include "object/banner.h"
#include "object/stage9.h"
#include "system/channels.h"

typedef OBJECT_OWN_VIEW {
    uint8_t glyphs;                     /* place 0 (work_d): glyphs written, the next one's place */
    uint16_t text;                      /* places 1 and 2 (work_e low, work_f high): its text's number (the original's place in it moved with `glyphs`) */
    uint8_t end_wait;                   /* place 3 (work_g): frames it waits after its last glyph */
} Stage9Message;
OBJECT_OWN_FITS(Stage9Message);

#define MESSAGE_SPRITES 0x05
#define MESSAGE_FRAME 0x19
#define MESSAGE_LOOP_FLAGS 0x03         /* staying put in the scroll, not cleared far off */
#define MESSAGE_PACE 0x04               /* it runs on the frames its hurt timer counts */
#define MESSAGE_SCRIPT 0x8D
#define MESSAGE_SCRIPT_SLOT 4u
#define MESSAGE_X 0xD0
#define MESSAGE_Y 0x16
#define MESSAGE_END_WAIT 0x40
#define GLYPH_SOUND 0x3B
#define FULL_WIDTH_SPACE 0x8140u

/*
 * @routine 0EBA:43D CallD406InBank12_0EBA
 * @routine 0ECB:406 OnToD987_0ECB
 * @routine 0ECC:187 ShowMessage0ECC
 * WHAT IT DOES: Kind $4A. State 0: sprite set 5, frame $19, its loop flags 3 and pace 4, on; script $8D in slot 4; the banner's area
 * cleared; at X low $D0, Y low $16; its text by its start argument. 1: every eighth frame its text's next Shift-JIS pair, with sound
 * $3B but for the full-width space, written as a glyph; at the text's zero, a wait of $40. 2: the wait, then it goes.
 * WAITS: no.
 */
void stage9_kind_4a(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Message *m = OBJECT_OWN(Stage9Message, o);
    uint16_t code;

    if (o->state == 0) {
        o->sprite_set = MESSAGE_SPRITES;
        o->frame = MESSAGE_FRAME;
        o->loop_flags = MESSAGE_LOOP_FLAGS;
        o->pace = MESSAGE_PACE;
        o->state++;
        script_slot_start(MESSAGE_SCRIPT_SLOT, 1, MESSAGE_SCRIPT);
        banner_clear_area();
        /* B: the stream gave the banner's screens (kept); only the places within them are set. */
        object_set_px_x_in_screen(o, MESSAGE_X);
        object_set_px_y_in_screen(o, MESSAGE_Y);
        m->text = stage9_message_text(o->start_arg);
        return;
    }
    if (o->state == 1) {
        if ((g.wave_counter & 0x07u) != 0)
            return;
        code = stage9_message_code(m->text, m->glyphs);
        if ((code >> 8) == 0) {
            m->end_wait = MESSAGE_END_WAIT;
            o->state++;
            return;
        }
        if (code != FULL_WIDTH_SPACE)
            sound_play(GLYPH_SOUND);
        banner_write_glyph(code, stage9_message_glyph_place(m->glyphs));
        m->glyphs++;
        return;
    }
    if (--m->end_wait == 0) {
        banner_end();
        object_clear(slot);
    }
}
