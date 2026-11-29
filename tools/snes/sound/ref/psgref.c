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
 *
 * With PSGREF_NOTES set, each channel's entry adds "nN fF": the note and fine part its period was last set from
 * (SoundSetFrequency's SoundPeriods index and zSoundFine). With PSGREF_RAM set, before each trace line a line
 * "M n DP ALT RAM": the driver's direct page $2050-$205D, zSoundAltBalance, and its work RAM $22D0-$25FF, in hex.
 *
 * With PSGREF_FLAGS set, after each command a line "X command C V" (the flags SoundCommand returns, as
 * sound_command_exit_shim gives them) and after each frame "S n on c6 c7 p6 p7 in" (zSoundChannelsOn,
 * the effect channels' commands and priorities, SoundCommandIn). PSGREF_VOICES names a voices file
 * (voices.py) and PSGREF_CONTEXT its context: the ADPCM unit then plays a voice for its clip's frames.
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
    int note, fine;             /* the note and fine part SoundSetFrequency last set the period from; -1 none */
} Chan;
static Chan ch[6];
static uint8_t sel, mainvol;
static int last_period_read = -1;  /* the last SoundPeriods index read: SoundSetFrequency's note times two */

uint8_t rd8(uint16_t a)
{
    if (a >= SoundPeriods && a < SoundPeriods + 0x102)
        last_period_read = a - SoundPeriods;
    return mem[a];
}

void wr8(uint16_t a, uint8_t v)
{
    if (a >= 0x0800 && a <= 0x0809) {
        Chan *c = &ch[sel < 6 ? sel : 0];

        switch (a) {
        case PsgSelect: sel = v & 7; break;
        case PsgMainVolume: mainvol = v; break;
        case PsgFreqLo:
            /* SoundSetFrequency's write: its last SoundPeriods read was the note's low byte (index note * 2) */
            if (sel < 6) {
                c->freq_lo = v;
                c->note = last_period_read >> 1;
                c->fine = mem[zSoundFine];
            }
            break;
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

/*
 * The ADPCM unit: idle, or with PSGREF_VOICES, playing a voice for its clip's frames (the play always
 * starts; the interrupt enables' bit 6 clear, as between transfers: SOUND.md, "C and V").
 */
static uint8_t *vox;
static long vox_size;
static int vox_ctx = -1;
static unsigned adpcm_left;

static unsigned clip_frames(uint8_t cmd)
{
    if (!vox || vox_ctx < 0 || cmd < 0x62 || cmd > 0xE9)
        return 0;
    long e = 272 + vox_ctx * 408 + (cmd - 0x62) * 3;
    unsigned clip = vox[e] | vox[e + 1] << 8;
    if (clip == 0xFFFF)
        return 0;
    long d = (vox[5] | vox[6] << 8 | vox[7] << 16) + 11L * clip;
    return vox[d + 9] | vox[d + 10] << 8;
}

AdStat vec_ad_stat(void) { AdStat s; memset(&s, 0, sizeof s); s.playing = adpcm_left ? 0x08 : 0; return s; }
uint8_t vec_ad_stop(void) { adpcm_left = 0; return 0; }
KernelPlay KernelAdpcmPlay(void)
{
    KernelPlay p;
    memset(&p, 0, sizeof p);
    p.how = KERNEL_PLAY_STARTED;
    adpcm_left = clip_frames(mem[SoundCommandIn]);
    return p;
}
void ad_stat_exit_shim(AdStat s) { (void)s; }
void ad_stop_exit_shim(uint8_t c) { (void)c; }
void kernel_play_exit_shim(KernelPlay p) { (void)p; }

static int notes;

static void trace(unsigned long frame)
{
    printf("F %lu main %02X", frame, mainvol);
    for (int i = 0; i < 6; i++) {
        Chan *c = &ch[i];
        printf(" | %02X %02X %03X %02X %d", c->ctl, c->bal, (c->freq_hi << 8) | c->freq_lo, c->noise, c->wave);
        if (notes)
            printf(" n%d f%d", c->note, c->fine);
        if (c->resets)
            printf(" R%d", c->resets);
        c->resets = 0;
    }
    printf("\n");
}

/* The driver's own state after a frame: its direct page ($2050-$205D, $2071) and its work RAM ($22D0-$25FF). */
static void ram(unsigned long frame)
{
    printf("M %lu ", frame);
    for (unsigned a = 0x2050; a <= 0x205D; a++)
        printf("%02X", mem[a]);
    printf(" %02X ", mem[zSoundAltBalance]);
    for (unsigned a = 0x22D0; a <= 0x25FF; a++)
        printf("%02X", mem[a]);
    printf("\n");
}

static void state(unsigned long frame)
{
    printf("S %lu %02X %02X %02X %02X %02X %02X\n", frame, mem[zSoundChannelsOn], mem[SoundChannelCommand + 6],
           mem[SoundChannelCommand + 7], mem[SoundChannelPriority + 6], mem[SoundChannelPriority + 7], mem[SoundCommandIn]);
}

int main(int argc, char **argv)
{
    FILE *f;
    int flags = getenv("PSGREF_FLAGS") != NULL;
    int rams = getenv("PSGREF_RAM") != NULL;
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
    for (int i = 0; i < 6; i++) {
        ch[i].wave = -1;
        ch[i].note = ch[i].fine = -1;
    }
    notes = getenv("PSGREF_NOTES") != NULL;
    if (getenv("PSGREF_VOICES")) {
        FILE *v = fopen(getenv("PSGREF_VOICES"), "rb");
        if (v) {
            fseek(v, 0, SEEK_END);
            vox_size = ftell(v);
            fseek(v, 0, SEEK_SET);
            vox = malloc((size_t)vox_size);
            if (fread(vox, 1, (size_t)vox_size, v) != (size_t)vox_size)
                return 1;
            fclose(v);
        }
        vox_ctx = getenv("PSGREF_CONTEXT") ? atoi(getenv("PSGREF_CONTEXT")) : 0;
    }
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
            CommandCall call;

            cpu.p = 0;
            call = SoundCommand((uint8_t)v, 0, 0);
            sound_command_exit_shim((uint8_t)v, call);
            if (flags)
                printf("X %02X %d %d\n", v, (cpu.p & P_C) != 0, (cpu.p & P_V) != 0);
        } else if (!strcmp(word, "pause")) {
            mem[zPaused] = (uint8_t)((mem[zPaused] & ~1) | (v & 1));
        } else if (!strcmp(word, "run")) {
            sscanf(line, "%31s %u", word, &v);
            for (unsigned n = 0; n < v; n++) {
                SoundFrameTick(0, 0);
                if (adpcm_left)
                    adpcm_left--;
                if (flags)
                    state(frame);
                if (rams)
                    ram(frame);
                trace(frame++);
            }
        }
    }
    fclose(f);
    return 0;
}
