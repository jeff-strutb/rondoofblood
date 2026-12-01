/*
 * video_tables.c: the screen timing tables of the resident kernel. VceControlTable, VdcHsrTable and VdcHdrTable are the
 * original's names (config/rondo/symbols.csv); a table's place is written here and nowhere else.
 */
#include "data/data_internal.h"
#include "data/video_tables.h"

#define VCE_CONTROL_TABLE 0x43CEu       /* a byte a mode */
#define VDC_HSR_TABLE 0x43D0u           /* a word a mode, then the next table */
#define VDC_HDR_TABLE 0x43D4u

uint8_t screen_encoder_control(unsigned mode)
{
    return kernel8(VCE_CONTROL_TABLE + (mode % SCREEN_MODES));
}

uint16_t screen_hsr(unsigned mode)
{
    return kernel16(VDC_HSR_TABLE + 2u * (mode % SCREEN_MODES));
}

uint16_t screen_hdr(unsigned mode)
{
    return kernel16(VDC_HDR_TABLE + 2u * (mode % SCREEN_MODES));
}

uint8_t band_effect_byte(unsigned address)
{
    return kernel8(address);
}
