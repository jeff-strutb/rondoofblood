/*
 * unit_proof_native.c: the native side of ProofStageResident (unit_proof.c): four bytes of the disc itself, read from
 * track 02 at the sector and offset a routine's @routine tag gives. No header of the record or of native/rondo/src.
 */
#include <stdint.h>
#include <stdio.h>

#include "harness.h"

static const struct { unsigned sector, offset; } probe[] = {
    { 0x07DA, 0x235 }, { 0x07DA, 0x3DD }, { 0x07DD, 0x25F }, { 0x07DD, 0x2AB }, { 0x01B9, 0x000 },
    { 0x01BD, 0x238 }
};

void native_probe_bytes(const uint32_t *in, uint32_t *out)
{
    char path[512];
    uint8_t b[4] = { 0, 0, 0, 0 };
    FILE *f;

    snprintf(path, sizeof path, "%s/track02.bin", machine_disc_dir());
    f = fopen(path, "rb");
    if (f) {
        if (fseek(f, (long)probe[in[0]].sector * 2048L + (long)probe[in[0]].offset, SEEK_SET) == 0 &&
            fread(b, 1, 4, f) != 4)
            b[0] = b[1] = b[2] = b[3] = 0xEE;
        fclose(f);
    }
    out[0] = (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

/* ProofServiceSound's native side: the game's own sound request, whose stub the harness logs (services_stubs.c). */
void sound_play(uint8_t command);

void native_service_sound(const uint32_t *in, uint32_t *out)
{
    (void)out;
    sound_play((uint8_t)(in[0] + in[1]));
}
