/*
 * unit_system_native.c: the native side of unit_system.c's units. Only the native headers are included here.
 */
#include <stdint.h>

#include "system/channels.h"
#include "system/layers.h"
#include "system/mode.h"
#include "system/state.h"

void native_set_mode(const uint32_t *in, uint32_t *out)
{
    (void)out;
    mode_set((uint8_t)in[0]);
}

void native_next_mode(const uint32_t *in, uint32_t *out)
{
    (void)in;
    out[0] = mode_next();
}

void native_next_sub_mode(const uint32_t *in, uint32_t *out)
{
    (void)in;
    out[0] = sub_mode_next();
}

void native_reset_score(const uint32_t *in, uint32_t *out)
{
    (void)in;
    (void)out;
    score_reset();
}

void native_clear_list_channels(const uint32_t *in, uint32_t *out)
{
    (void)in;
    (void)out;
    list_channels_clear();
}

void native_clear_script_slot(const uint32_t *in, uint32_t *out)
{
    (void)out;
    script_slot_clear((uint8_t)in[0]);
}

/* in: the list, the channel */
void native_list_kind1(const uint32_t *in, uint32_t *out) { (void)out; list_channel_start((uint8_t)in[1], 1, (uint8_t)in[0]); }
void native_list_kind2(const uint32_t *in, uint32_t *out) { (void)out; list_channel_start((uint8_t)in[1], 2, (uint8_t)in[0]); }
void native_list_kind3(const uint32_t *in, uint32_t *out) { (void)out; list_channel_start((uint8_t)in[1], 3, (uint8_t)in[0]); }
void native_list0_kind1(const uint32_t *in, uint32_t *out) { (void)out; list_channel_start(0, 1, (uint8_t)in[0]); }
void native_list0_kind2(const uint32_t *in, uint32_t *out) { (void)out; list_channel_start(0, 2, (uint8_t)in[0]); }

/* in: the script, the slot */
void native_script_kind1(const uint32_t *in, uint32_t *out) { (void)out; script_slot_start((uint8_t)in[1], 1, (uint8_t)in[0]); }
void native_script_kind2(const uint32_t *in, uint32_t *out) { (void)out; script_slot_start((uint8_t)in[1], 2, (uint8_t)in[0]); }
void native_script_kind3(const uint32_t *in, uint32_t *out) { (void)out; script_slot_start((uint8_t)in[1], 3, (uint8_t)in[0]); }
void native_script_kind4(const uint32_t *in, uint32_t *out) { (void)out; script_slot_start((uint8_t)in[1], 4, (uint8_t)in[0]); }
void native_script_kind6(const uint32_t *in, uint32_t *out) { (void)out; script_slot_start((uint8_t)in[1], 6, (uint8_t)in[0]); }
void native_script_kind7(const uint32_t *in, uint32_t *out) { (void)out; script_slot_start((uint8_t)in[1], 7, (uint8_t)in[0]); }
void native_script0_kind1(const uint32_t *in, uint32_t *out) { (void)out; script_slot_start(0, 1, (uint8_t)in[0]); }
void native_script0_kind2(const uint32_t *in, uint32_t *out) { (void)out; script_slot_start(0, 2, (uint8_t)in[0]); }
void native_script0_kind3(const uint32_t *in, uint32_t *out) { (void)out; script_slot_start(0, 3, (uint8_t)in[0]); }

/* in: the kind, the script, the slot */
void native_script_set(const uint32_t *in, uint32_t *out)
{
    (void)out;
    script_slot_set((uint8_t)in[2], (uint8_t)in[0], (uint8_t)in[1]);
}

/* in: the script, the slot, the junk, busy */
void native_script_sole(const uint32_t *in, uint32_t *out)
{
    out[0] = script_slot_start_sole((uint8_t)in[1], (uint8_t)in[0]);
}

void native_scroll_speeds_clear(const uint32_t *in, uint32_t *out)
{
    (void)in;
    (void)out;
    scroll_speeds_clear();
}

void native_scroll_speeds_from_bands(const uint32_t *in, uint32_t *out)
{
    (void)in;
    (void)out;
    scroll_speeds_from_bands();
}

void native_scroll_y_from_level_word(const uint32_t *in, uint32_t *out)
{
    (void)in;
    (void)out;
    scroll_y_from_level_word();
}
