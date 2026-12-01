/*
 * sound_record.c: the record's sound driver (src/rondo/audio/sound_driver.c) run on the machine, for the stage 4
 * voice-event check (sound_check.c). Record headers only.
 *
 * The driver is entered where the game enters it past the bank-mapping wrappers (SoundCommand, SoundFrameTick): SoundInit,
 * SoundDriverCommand (all commands, $FF and $FE and $FD and $FC included: it routes them itself) and SoundDriverTick,
 * through their abi_ wrappers. The sound banks are mapped as map_sound_banks maps them (MPR4 to MPR6 = 75, 76, 77, that
 * is zRamBaseBank $68 + $0D) and hold the disc's sectors 4D to 58, which are the driver's code's tables and the songs.
 *
 * Its PSG register writes are read from the machine's log every tick and kept as the chip's registers; the effective
 * voice state (sound.h) is made from them. Its three ADPCM card calls (ad_stat, ad_stop, ad_play) and the version check
 * before the play (ex_getver, answered 3.00: the retail game's card) are answered here, from the one flag both sides
 * keep each its own (sound_ad_playing, sound_ad_playing_nat), and logged as ADPCM events. They answer only while the check is active: any other run of the
 * harness still reaches outside on them.
 */
#include <string.h>

#include "machine.h"
#include "ram.h"
#include "syscard.h"

#include "harness.h"
#include "sound.h"

void abi_SoundInit(void);
void abi_SoundDriverCommand(void);
void abi_SoundDriverTick(void);

int sound_ad_playing;
int sound_active;
int sound_ad_force;

int sound_ad_playing_nat;

int sound_ad_answer(int native)
{
    return sound_ad_force == 1 ? 0 : sound_ad_force == 2 ? 1 : (native ? sound_ad_playing_nat : sound_ad_playing) != 0;
}
unsigned sound_tick;
FILE *sound_rec_log;

static jmp_buf jump;
static char error_text[300];
static int failed;

static AdEvent events[SOUND_EVENTS_MAX];
static unsigned event_count;

/* ---- the PSG's registers, as the chip keeps them ---- */

typedef struct Reg {
    uint8_t control, balance, noise;
    uint16_t period;
    uint8_t wave_index;
    uint8_t wave[32];
} Reg;

static Reg reg[8];
static uint8_t selected, main_balance, lfo_control;

static void psg_reset(void)
{
    memset(reg, 0, sizeof reg);
    selected = main_balance = lfo_control = 0;
}

static void psg_write(uint8_t port, uint8_t value)
{
    Reg *r = &reg[selected & 7];

    switch (port) {
    case 0: selected = value & 7; break;
    case 1: main_balance = value; break;
    case 2: r->period = (uint16_t)((r->period & 0xF00) | value); break;
    case 3: r->period = (uint16_t)((r->period & 0x0FF) | ((value & 0x0F) << 8)); break;
    case 4:
        r->control = value;
        if ((value & 0xC0) == 0x40)             /* DDA with the voice off: the wave's write pointer resets */
            r->wave_index = 0;
        break;
    case 5: r->balance = value; break;
    case 6:
        if (!(r->control & 0x80))               /* a write while the voice plays is OPEN (hardware rules P-3): left out */
            r->wave[r->wave_index++ & 31] = value & 31;
        break;
    case 7:
        if ((selected & 7) >= 4 && (selected & 7) < SOUND_VOICES)   /* the chip's last two voices only */
            r->noise = value;
        break;
    case 9: lfo_control = value; break;
    default: break;                             /* the LFO's frequency */
    }
}

static void psg_state(SState *s)
{
    memset(s, 0, sizeof *s);
    for (unsigned v = 0; v < SOUND_VOICES; v++) {
        const Reg *r = &reg[v];
        SVoice *o = &s->v[v];

        o->level = r->control & 0x1F;
        o->on = (r->control & 0x80) != 0 && o->level != 0;
        o->left = r->balance >> 4;
        o->right = r->balance & 15;
        o->period = r->period;
        o->noise_on = v >= 4 && (r->noise & 0x80) != 0;
        o->noise_rate = v >= 4 ? r->noise & 0x1F : 0;
        memcpy(o->wave, r->wave, 32);
    }
    s->main_left = main_balance >> 4;
    s->main_right = main_balance & 15;
    s->lfo_on = lfo_control != 0;
}

static void decode_new_writes(void)
{
    const PsgWrite *log = machine_psg_log();

    for (unsigned i = 0; i < machine_psg_count(); i++) {
        if (sound_rec_log)
            fprintf(sound_rec_log, "%u %u 0x%02X\n", sound_tick, log[i].reg, log[i].value);
        psg_write(log[i].reg, log[i].value);
    }
    machine_psg_clear();
}

/* ---- the card's ADPCM calls, answered for this check ---- */

#define NOT_ACTIVE(name) \
    harness_reach(name " (declared in syscard.h): a call into the System Card or hardware routine the harness does not run")

static void log_event(uint8_t kind, uint32_t start, uint32_t length, uint8_t rate)
{
    if (event_count < SOUND_EVENTS_MAX) {
        events[event_count].kind = kind;
        events[event_count].start = start;
        events[event_count].length = length;
        events[event_count].rate = rate;
        event_count++;
    }
}

CardVersion vec_ex_getver(void)
{
    CardVersion v = { 3, 0 };

    if (!sound_active)
        NOT_ACTIVE("vec_ex_getver");
    return v;
}

AdStat vec_ad_stat(void)
{
    AdStat s = { 0, 0 };

    if (!sound_active)
        NOT_ACTIVE("vec_ad_stat");
    s.playing = (uint8_t)sound_ad_answer(0);
    return s;
}

uint8_t vec_ad_stop(void)
{
    if (!sound_active)
        NOT_ACTIVE("vec_ad_stop");
    log_event(AD_EVENT_STOP, 0, 0, 0);
    sound_ad_playing = 0;
    return 0;
}

AdPlay vec_ad_play(void)
{
    AdPlay p;
    uint32_t start, length;

    if (!sound_active)
        NOT_ACTIVE("vec_ad_play");
    memset(&p, 0, sizeof p);
    start = (uint32_t)rd8(zBiosBl) | ((uint32_t)rd8(zBiosBh) << 8);     /* BX: where in ADPCM memory, bytes */
    length = (uint32_t)rd8(zBiosAl) | ((uint32_t)rd8(zBiosAh) << 8);    /* AX: how many bytes */
    log_event(AD_EVENT_PLAY, start * 2u, length * 2u, rd8(zBiosDh));    /* two codes a byte, as the native side counts */
    sound_ad_playing = 1;
    p.how = AD_PLAY_STARTED;
    return p;
}

/* The card's exits for those calls: the registers and flags they leave, as syscard/src/adpcm.c writes them (the record's
   wrappers call them). ad_play's exit sets only what its CardExit says; the one this answers is empty, so it leaves
   the registers alone: the driver's PSG writes and ADPCM events do not depend on them. */
void ad_stat_exit_shim(AdStat stat)
{
    cpu.x = stat.busy;
    cpu.a = stat.playing;
    abi_nz(stat.playing);
}

void ad_stop_exit_shim(uint8_t control)
{
    cpu.a = 0x60;
    abi_flag(P_N, (control & 0x80) != 0);
    abi_flag(P_V, (control & 0x40) != 0);
    abi_flag(P_Z, (control & ~0x60) == 0);
}

void ad_play_exit_shim(AdPlay play)
{
    (void)play;
}

/* ---- the entry points ---- */

int rec_sound_failed(void)
{
    return failed;
}

const char *rec_sound_error(void)
{
    return error_text;
}

static int guarded_begin(void)
{
    if (setjmp(jump)) {
        harness_jump = NULL;
        snprintf(error_text, sizeof error_text, "%s", harness_reach_text);
        failed = 1;
        return -1;
    }
    harness_jump = &jump;
    memset(&cpu, 0, sizeof cpu);
    cpu.s = 0xFF;
    abi_SoundInit();
    harness_jump = NULL;
    return 0;
}

int rec_sound_begin(uint8_t stage, uint8_t character)
{
    failed = 0;
    error_text[0] = '\0';
    machine_clear_resident();
    if (machine_resident("kernel,4D+12@75:8000") != 0) {
        snprintf(error_text, sizeof error_text, "residency: %s", machine_error());
        failed = 1;
        return -1;
    }
    machine_reset();
    machine_map(4, 0x75);
    machine_map(5, 0x76);
    machine_map(6, 0x77);
    wr8(zRamBaseBank, 0x68);
    wr8(zStage, stage);
    wr8(zCharacter, character);
    psg_reset();
    event_count = 0;
    sound_ad_playing = 0;
    sound_ad_playing_nat = 0;
    sound_active = 1;
    harness_routine = "SoundInit (0053:233)";
    if (guarded_begin() != 0)
        return -1;
    decode_new_writes();
    event_count = 0;
    return 0;
}

void rec_sound_command(uint8_t command)
{
    if (failed)
        return;
    if (setjmp(jump)) {
        harness_jump = NULL;
        snprintf(error_text, sizeof error_text, "%s", harness_reach_text);
        failed = 1;
        return;
    }
    harness_jump = &jump;
    harness_routine = "SoundDriverCommand (0053:284)";
    cpu.a = command;
    abi_SoundDriverCommand();
    harness_jump = NULL;
}

void rec_sound_tick(int paused, STick *out)
{
    memset(out, 0, sizeof *out);
    if (!failed) {
        if (setjmp(jump)) {
            harness_jump = NULL;
            snprintf(error_text, sizeof error_text, "%s", harness_reach_text);
            failed = 1;
        } else {
            harness_jump = &jump;
            harness_routine = "SoundDriverTick (0053:521)";
            wr8(zPaused, paused ? 1 : 0);
            cpu.a = 0x77;
            abi_SoundDriverTick();
            harness_jump = NULL;
        }
    }
    decode_new_writes();
    psg_state(&out->state);
    out->events = event_count;
    memcpy(out->event, events, sizeof events);
    event_count = 0;
}
