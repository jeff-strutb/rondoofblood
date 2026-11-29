/*
 * psgref: the decompilation's own sound driver (src/rondo/audio/sound_driver.c and sound_calls.c), run on
 * the host with the driver's bytes from the disc, to record what it does to the PSG frame by frame.
 *
 * It is the reference the native SPC700 driver is checked against: not a runner the port depends on.
 *
 *   psgref TRACK02.BIN SCRIPT > trace.txt
 *
 * TRACK02.BIN is the data track's user data (build/rondo/disc/track02.bin, from tools/rondo/disc.py). The
 * driver block is sectors $4D-$56 at $8000-$CFFF, as the kernel loads it (banks $75-$77, mapped by the
 * driver's callers). SCRIPT has one command per line:
 *     cmd C        SoundCommand(C) before the next frame (hex)
 *     pause 0|1    bit 0 of zPaused ($203B)
 *     run N        N frames: each frame SoundFrameTick, then one trace line
 * Each trace line is "F n main mv" then, for PSG channels 0-5, "ctl bal freq noise wave": ctl the control
 * register, bal the balance, freq the 12-bit frequency, noise the noise register, wave the index of the
 * waveform last loaded (from $BD11, 32 bytes each; -1 none, ? not one of them), and "Rn" when the channel's
 * waveform was reset (the DDA bit set then cleared) n times this frame.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "machine.h"
#include "ram.h"
#include "syscard.h"
#include "routines.h"

Cpu cpu;
static uint8_t mem[0x10000];
static uint8_t mpr[8];

typedef struct {
    uint8_t ctl, bal, freq_lo, freq_hi, noise, wave_data[32];
    int wave_writes, resets, wave;
} Chan;
static Chan ch[6];
static uint8_t sel, mainvol;

uint8_t rd8(uint16_t a) { return mem[a]; }

void wr8(uint16_t a, uint8_t v)
{
    if (a >= 0x0800 && a <= 0x0809) {
        Chan *c = &ch[sel < 6 ? sel : 0];

        switch (a) {
        case PsgSelect: sel = v & 7; break;
        case PsgMainVolume: mainvol = v; break;
        case PsgFreqLo: if (sel < 6) c->freq_lo = v; break;
        case PsgFreqHi: if (sel < 6) c->freq_hi = v & 0x0F; break;
        case PsgControl:
            if (sel < 6) {
                if ((c->ctl & 0x40) && !(v & 0x40)) { c->resets++; c->wave_writes = 0; }
                c->ctl = v;
            }
            break;
        case PsgBalance: if (sel < 6) c->bal = v; break;
        case PsgWaveData:
            if (sel < 6) {
                c->wave_data[c->wave_writes & 31] = v & 0x1F;
                c->wave_writes++;
                if (c->wave_writes == 32) {
                    c->wave = -2;
                    for (int w = 0; w < 152; w++)
                        if (!memcmp(&mem[0xBD11 + 32 * w], c->wave_data, 32)) { c->wave = w; break; }
                }
            }
            break;
        case PsgNoise: if (sel < 6) c->noise = v; break;
        default: break;
        }
        return;
    }
    mem[a] = v;
}

uint8_t tma(uint8_t bit) { for (int i = 0; i < 8; i++) if (bit & (1 << i)) return mpr[i]; return 0; }
void tam(uint8_t bits, uint8_t bank) { for (int i = 0; i < 8; i++) if (bits & (1 << i)) mpr[i] = bank; }
void call_return_point(void) {}

/* No ADPCM here: the unit is idle and never plays (voices are not the SPC driver's). */
AdStat vec_ad_stat(void) { AdStat s; memset(&s, 0, sizeof s); return s; }
uint8_t vec_ad_stop(void) { return 0; }
KernelPlay KernelAdpcmPlay(void) { KernelPlay p; memset(&p, 0, sizeof p); return p; }
void ad_stat_exit_shim(AdStat s) { (void)s; }
void ad_stop_exit_shim(uint8_t c) { (void)c; }
void kernel_play_exit_shim(KernelPlay p) { (void)p; }

static void trace(unsigned long frame)
{
    printf("F %lu main %02X", frame, mainvol);
    for (int i = 0; i < 6; i++) {
        Chan *c = &ch[i];
        printf(" | %02X %02X %03X %02X %d", c->ctl, c->bal, (c->freq_hi << 8) | c->freq_lo, c->noise, c->wave);
        if (c->resets)
            printf(" R%d", c->resets);
        c->resets = 0;
    }
    printf("\n");
}

int main(int argc, char **argv)
{
    FILE *f;
    char line[256];
    unsigned long frame = 0;

    if (argc != 3) {
        fprintf(stderr, "usage: psgref TRACK02.BIN SCRIPT\n");
        return 2;
    }
    f = fopen(argv[1], "rb");
    if (!f || fseek(f, 0x4D * 2048L, SEEK_SET) || fread(&mem[0x8000], 1, 0x5000, f) != 0x5000) {
        fprintf(stderr, "psgref: cannot read the driver block from %s\n", argv[1]);
        return 1;
    }
    fclose(f);
    for (int i = 0; i < 6; i++) ch[i].wave = -1;
    cpu.s = 0xFF;
    SoundInit(0, 0);
    f = fopen(argv[2], "r");
    if (!f) {
        perror(argv[2]);
        return 1;
    }
    while (fgets(line, sizeof line, f)) {
        char word[32];
        unsigned v;

        if (sscanf(line, "%31s %x", word, &v) < 1 || word[0] == '#')
            continue;
        if (!strcmp(word, "cmd")) {
            SoundCommand((uint8_t)v, 0, 0);
        } else if (!strcmp(word, "pause")) {
            mem[zPaused] = (uint8_t)((mem[zPaused] & ~1) | (v & 1));
        } else if (!strcmp(word, "run")) {
            sscanf(line, "%31s %u", word, &v);
            for (unsigned n = 0; n < v; n++) {
                SoundFrameTick(0, 0);
                trace(frame++);
            }
        }
    }
    fclose(f);
    return 0;
}
