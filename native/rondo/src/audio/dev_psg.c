/*
 * dev_psg.c: the PSG record (dev_psg.h). Not part of the game: every call returns at once unless RONDO_DEV_PSG names a file.
 * The snapshot's form is paltrace's (tools/rondo/paltrace, psg_snapshot): "PSGT", the tick, the commands taken (count, bytes),
 * the ADPCM voices played (count; each start and length in bytes of ADPCM memory, low first, and the rate),
 * then per voice the level heard, the balance, the period (low byte first), the noise (bit 7 on, the rate; voices 4 and 5 only)
 * and the waveform's 32 steps; then the main balance and the LFO's frequency and control.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/dev_psg.h"
#include "system/dev_stage.h"

#define VOICES 6
#define NOISE_VOICES_FIRST 4

typedef struct Voice {
    uint8_t level, balance, noise;
    uint16_t period;
    uint8_t wave[32];
} Voice;

static Voice voices[VOICES];
static uint8_t main_balance, lfo_freq, lfo_control;
static uint8_t commands[64];
static unsigned command_count;
typedef struct Play { uint16_t start, length; uint8_t rate; } Play;   /* written low byte first, as the file holds them (little-endian host) */

static Play plays[16];
static unsigned play_count;
static uint32_t ticks;

static FILE *file(void)
{
    static int opened;
    static FILE *f;

    if (!opened) {
        const char *path = getenv("RONDO_DEV_PSG");

        opened = 1;
        if (path && *path && !(f = fopen(path, "wb")))
            fprintf(stderr, "rondo: RONDO_DEV_PSG %s cannot be written\n", path);
    }
    return f;
}

void dev_psg_level(unsigned voice, uint8_t level)
{
    if (voice < VOICES)
        voices[voice].level = level & 0x1Fu;
}

void dev_psg_balance(unsigned voice, uint8_t balance)
{
    if (voice < VOICES)
        voices[voice].balance = balance;
}

void dev_psg_period(unsigned voice, uint16_t period)
{
    if (voice < VOICES)
        voices[voice].period = period & 0x0FFFu;
}

void dev_psg_noise(unsigned voice, bool on, uint8_t rate)
{
    if (voice >= NOISE_VOICES_FIRST && voice < VOICES)
        voices[voice].noise = (uint8_t)((on ? 0x80u : 0) | (rate & 0x1Fu));
}

void dev_psg_wave(unsigned voice, const uint8_t steps[32])
{
    if (voice < VOICES)
        for (unsigned k = 0; k < 32; k++)
            voices[voice].wave[k] = steps[k] & 0x1Fu;
}

void dev_psg_main(uint8_t balance)
{
    main_balance = balance;
}

void dev_psg_lfo(uint8_t freq, uint8_t control)
{
    lfo_freq = freq;
    lfo_control = control;
}

void dev_psg_command(uint8_t command)
{
    if (command_count < sizeof commands)
        commands[command_count++] = command;
}

void dev_psg_voice(uint16_t start, uint16_t length, uint8_t rate)
{
    if (play_count < 16) {
        plays[play_count++] = (Play){ start, length, rate };
    }
}

/*
 * The replay (RONDO_DEV_PSG_REPLAY=FILE, a record paltrace wrote of the original): from the tick the game gives the driver its
 * first command, the driver takes the original's commands instead, on the original's ticks counted from its first command's, and
 * none of the game's; so the two records can be compared tick for tick with no difference of the games' timing in them.
 */
typedef struct ReplayCommand { uint32_t tick; uint8_t command; } ReplayCommand;

static ReplayCommand *replay;
static unsigned replay_count, replay_next;
static int replay_state;                /* 0 not read yet, 1 none, 2 waiting for the game's first command, 3 replaying */
static uint32_t replay_base;            /* the port's tick of the original's first command tick */

static void replay_read(void)
{
    const char *path = getenv("RONDO_DEV_PSG_REPLAY");
    FILE *f;
    char magic[4];
    uint32_t tick;
    uint8_t count, body[5 + 32];
    uint32_t first = 0;
    unsigned cap = 0;

    replay_state = 1;
    if (!path || !*path || !(f = fopen(path, "rb")))
        return;
    while (fread(magic, 1, 4, f) == 4 && memcmp(magic, "PSGT", 4) == 0 && fread(&tick, 4, 1, f) == 1 && fread(&count, 1, 1, f) == 1) {
        uint8_t tick_commands[256], tick_plays;

        if (fread(tick_commands, 1, count, f) != count || fread(&tick_plays, 1, 1, f) != 1 || fseek(f, 5L * tick_plays, SEEK_CUR) != 0)
            break;
        for (unsigned k = 0; k < count; k++) {
            if (replay_count == cap) {
                cap = cap ? cap * 2 : 256;
                replay = realloc(replay, cap * sizeof *replay);
                if (!replay)
                    exit(70);
            }
            if (replay_count == 0)
                first = tick;
            replay[replay_count].tick = tick - first;
            replay[replay_count].command = tick_commands[k];
            replay_count++;
        }
        for (unsigned k = 0; k < VOICES; k++)
            if (fread(body, 1, sizeof body, f) != sizeof body)
                break;
        if (fseek(f, 3, SEEK_CUR) != 0)
            break;
    }
    fclose(f);
    if (replay_count) {
        replay_state = 2;
        fprintf(stderr, "rondo: RONDO_DEV_PSG_REPLAY: %u commands of the original\n", replay_count);
    }
}

bool dev_psg_replay_owns(void)
{
    if (replay_state == 0)
        replay_read();
    if (replay_state == 2) {
        replay_state = 3;
        replay_base = ticks;
    }
    return replay_state == 3;
}

/* The stage and character the original's driver had for the record's commands: lockstep.py pokes them as its run begins (zStage $40
   plus RONDO_START_STAGE, zCharacter RONDO_START_CHARACTER), before its first command; the stage's load clears bit 6 (the restart
   asked for) before the stage plays, so its commands are given the stage without it. */
static uint8_t start_number(const char *name)
{
    const char *text = getenv(name);

    return (uint8_t)(text && *text ? strtol(text, NULL, 0) : 0);
}

unsigned dev_psg_replay_due(uint8_t *out, unsigned max, StageId *stage, uint8_t *character)
{
    unsigned n = 0;

    if (replay_state != 3)
        return 0;
    *stage = dev_stage_from_number(start_number("RONDO_START_STAGE") & 0xBFu);      /* the environment gives the original's number */
    *character = (uint8_t)(start_number("RONDO_START_CHARACTER") & 1u);
    while (replay_next < replay_count && replay_base + replay[replay_next].tick <= ticks && n < max)
        out[n++] = replay[replay_next++].command;
    return n;
}

void dev_psg_tick(void)
{
    FILE *f = file();
    uint8_t count = (uint8_t)command_count;

    if (!f)
        return;
    fwrite("PSGT", 1, 4, f);
    fwrite(&ticks, 4, 1, f);
    fwrite(&count, 1, 1, f);
    fwrite(commands, 1, count, f);
    count = (uint8_t)play_count;
    fwrite(&count, 1, 1, f);
    for (unsigned k = 0; k < count; k++) {
        fwrite(&plays[k].start, 2, 1, f);
        fwrite(&plays[k].length, 2, 1, f);
        fwrite(&plays[k].rate, 1, 1, f);
    }
    for (unsigned k = 0; k < VOICES; k++) {
        const Voice *v = &voices[k];

        fwrite(&v->level, 1, 1, f);
        fwrite(&v->balance, 1, 1, f);
        fwrite(&v->period, 2, 1, f);                    /* low byte first (little-endian host) */
        fwrite(&v->noise, 1, 1, f);
        fwrite(v->wave, 1, 32, f);
    }
    fputc(main_balance, f);
    fputc(lfo_freq, f);
    fputc(lfo_control, f);
    fflush(f);
    ticks++;
    command_count = 0;
    play_count = 0;
}
