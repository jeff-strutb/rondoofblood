/*
 * sound_native.c: the native sound driver (native/rondo/src/audio: music_tick) for the stage 4 voice-event check, with a
 * stub of the engine that logs what the driver asks of it. Native headers only.
 *
 * The stub keeps the effective state the driver's calls leave (each npce_psg_* call sets what it names; the chip's
 * registers are not modelled, the call is the event), logs the sample voice's plays and stops as ADPCM events, serves the
 * driver's messages from a queue the check fills, and answers npce_voice_read from the one flag both sides share. Only
 * the calls the driver makes are here; a call to another is an undefined symbol at the link, which says so.
 *
 * The messages are the game's: MSG_INIT, then MSG_ADPCM_MEMORY (a sample id: any non-zero), MSG_COMMAND with the command
 * and the stage and the character the game has now, MSG_PAUSE when the pause changes. music_tick runs once a tick.
 */
#include <string.h>

#include "audio/driver.h"
#include "data/audio_tables.h"

#include "sound.h"

#define QUEUE 64

FILE *sound_nat_log;
static AudioMessage queue[QUEUE];
static unsigned head, tail;
static SState state;
static unsigned event_count;
static AdEvent events[SOUND_EVENTS_MAX];
static uint8_t stage_now, character_now;
static int pause_sent;
static uint8_t mode[SOUND_VOICES];

static void send(AudioMessage m)
{
    queue[tail++ % QUEUE] = m;
}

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

/* ---- the engine's calls the driver makes ---- */

uint32_t npce_music_receive(void *buffer, uint32_t max)
{
    if (head == tail || max < sizeof(AudioMessage))
        return 0;
    memcpy(buffer, &queue[head++ % QUEUE], sizeof(AudioMessage));
    return sizeof(AudioMessage);
}

static void refresh(uint32_t v)
{
    SVoice *o = &state.v[v];

    o->on = mode[v] == NPCE_PSG_WAVE && o->level != 0;
}

void npce_psg_mode(uint32_t v, npce_psg_kind kind)
{
    if (sound_nat_log)
        fprintf(sound_nat_log, "@%u psg_mode %u %u\n", sound_tick, (unsigned)v, (unsigned)kind);
    if (v < SOUND_VOICES) {
        mode[v] = (uint8_t)kind;
        refresh(v);
    }
}

void npce_psg_volume(uint32_t v, uint8_t level, uint8_t left, uint8_t right)
{
    if (sound_nat_log)
        fprintf(sound_nat_log, "@%u psg_volume %u %u %u %u\n", sound_tick, (unsigned)v, level, left, right);
    if (v < SOUND_VOICES) {
        state.v[v].level = level;
        state.v[v].left = left;
        state.v[v].right = right;
        refresh(v);
    }
}

void npce_psg_period(uint32_t v, uint16_t period)
{
    if (sound_nat_log)
        fprintf(sound_nat_log, "@%u psg_period %u %u\n", sound_tick, (unsigned)v, period);
    if (v < SOUND_VOICES)
        state.v[v].period = period;
}

void npce_psg_wave(uint32_t v, const uint8_t steps[32])
{
    if (sound_nat_log) {
        fprintf(sound_nat_log, "@%u psg_wave %u ", sound_tick, (unsigned)v);
        for (unsigned i = 0; i < 32; i++)
            fprintf(sound_nat_log, "%02x", steps[i]);
        fprintf(sound_nat_log, "\n");
    }
    if (v < SOUND_VOICES)
        for (unsigned i = 0; i < 32; i++)
            state.v[v].wave[i] = steps[i] & 31;
}

void npce_psg_noise(uint32_t v, uint8_t on, uint8_t rate)
{
    if (sound_nat_log)
        fprintf(sound_nat_log, "@%u psg_noise %u %u %u\n", sound_tick, (unsigned)v, on, rate);
    if (v < SOUND_VOICES) {
        state.v[v].noise_on = on != 0;
        state.v[v].noise_rate = rate & 0x1F;
    }
}

void npce_psg_lfo(uint8_t depth, uint8_t rate, uint8_t hold)
{
    if (sound_nat_log)
        fprintf(sound_nat_log, "@%u psg_lfo %u %u %u\n", sound_tick, depth, rate, hold);
    state.lfo_on = depth != 0;
}

void npce_psg_balance(uint8_t left, uint8_t right)
{
    if (sound_nat_log)
        fprintf(sound_nat_log, "@%u psg_balance %u %u\n", sound_tick, left, right);
    state.main_left = left;
    state.main_right = right;
}

void npce_voice_play(uint32_t v, const npce_voice *voice)
{
    (void)v;
    log_event(AD_EVENT_PLAY, voice->start, voice->length, voice->adpcm_rate);
    sound_ad_playing_nat = 1;
}

void npce_voice_stop(uint32_t v)
{
    (void)v;
    log_event(AD_EVENT_STOP, 0, 0, 0);
    sound_ad_playing_nat = 0;
}

npce_voice_state npce_voice_read(uint32_t v)
{
    npce_voice_state s;

    (void)v;
    memset(&s, 0, sizeof s);
    s.playing = (uint8_t)sound_ad_answer(1);
    return s;
}

void npce_voice_volume(uint32_t v, uint8_t left, uint8_t right)
{
    (void)v;
    (void)left;
    (void)right;
}

void npce_voice_fade(uint32_t v, uint8_t to, uint32_t ms)
{
    (void)v;
    (void)to;
    (void)ms;
}

/* ---- the check's side ---- */

void nat_sound_load(void)
{
    audio_tables_load();
}

void nat_sound_begin(uint8_t stage, uint8_t character)
{
    AudioMessage m;

    head = tail = 0;
    memset(&state, 0, sizeof state);
    memset(mode, 0, sizeof mode);
    event_count = 0;
    pause_sent = 0;
    stage_now = stage;
    character_now = character;
    memset(&m, 0, sizeof m);
    m.kind = MSG_RESET;                         /* the whole driver cleared, as machine_reset clears the record's RAM */
    send(m);
    memset(&m, 0, sizeof m);
    m.kind = MSG_INIT;
    send(m);
    memset(&m, 0, sizeof m);
    m.kind = MSG_ADPCM_MEMORY;
    m.sample = 1;
    send(m);
}

void nat_sound_command(uint8_t command)
{
    AudioMessage m;

    memset(&m, 0, sizeof m);
    m.kind = MSG_COMMAND;
    m.command = command;
    m.stage = stage_now;
    m.character = character_now;
    send(m);
}

void nat_sound_tick(int paused, STick *out)
{
    memset(out, 0, sizeof *out);
    if ((paused != 0) != pause_sent) {
        AudioMessage m;

        memset(&m, 0, sizeof m);
        m.kind = MSG_PAUSE;
        m.on = paused ? 1 : 0;
        send(m);
        pause_sent = paused != 0;
    }
    music_tick();
    out->state = state;
    out->events = event_count;
    memcpy(out->event, events, sizeof events);
    event_count = 0;
}
