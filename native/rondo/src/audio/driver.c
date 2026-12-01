/*
 * driver.c: the sound driver's frame and its commands (audio thread).
 *
 * music_tick is npce_music's tick, run once for each of the original's frames. It takes the game's messages in the
 * order they were sent, then runs a frame of the driver: the pause followed, a voice waiting played, the music's fade a
 * step on, and every playing channel's frame (channel.c). Nothing here waits, locks, allocates or reads a file; the
 * tables and songs it reads were loaded before the first tick and never change (data/audio_tables.h).
 *
 * The original took a command while the frame's interrupt could come in the middle of it, and so dropped one that came
 * in during a frame and held a frame off while a command went in. Here a command is a message taken whole between
 * frames, so none is dropped and no frame is held off.
 */
#include <string.h>

#include "audio/driver.h"

#define MUSIC_FIRST 0x55
#define MUSIC_LAST 0x61
#define COMMAND_EXCLUSIVE 0x60          /* music that nothing starts over while it plays */
#define COMMAND_VOICES 0x62
#define COMMAND_PAIRED 0x3D             /* the effects from here play on both effect channels */
#define COMMAND_STOP 0xFF
#define COMMAND_FADE 0xFE
#define COMMAND_ALT_BALANCE 0xFD
#define COMMAND_FIRST_BALANCE 0xFC
#define COMMAND_PAUSE_EFFECT 0x53       /* the sound played as the game pauses */
#define MUSIC_CHANNELS 0x3F             /* the six PSG channels' bits */
#define EFFECT_CHANNEL_BITS 0xC0
#define FADE_STEP_FRAMES 0x10
#define FADE_END 0x14

static Driver driver;

static unsigned channel_bit(unsigned channel)
{
    return 1u << channel;
}

/*
 * @routine 004E:614 SoundSilenceAll
 * WHAT IT DOES: Turns every PSG voice off, and the main volume down.
 */
static void silence_all(void)
{
    for (int voice = PSG_CHANNELS - 1; voice >= 0; voice--)
        psg_set_level((unsigned)voice, 0);
    psg_main_volume(false);
}

/*
 * @routine 0053:233 SoundInit
 * WHAT IT DOES: Starts the driver: every channel cleared, the PSG silent, no fade, nothing playing, the LFO off.
 */
static void init(Driver *d)
{
    for (unsigned channel = 0; channel < DRIVER_CHANNELS; channel++) {
        d->ch[channel].command = 0;
        d->ch[channel].priority = 0;
    }
    d->second_balance = false;
    silence_all();
    d->fading = 0;
    d->channels_on = 0;
    psg_lfo_off();
}

/*
 * @routine 0053:25A SoundDriverStopAll
 * WHAT IT DOES: Stops everything: no command or priority on any channel, no fade, nothing playing, the PSG silent, the
 * LFO off. (The original also wrote the noise register, with PSG voice 0 selected, which has none: a write the chip
 * ignored, so none is made here.)
 */
static void stop_all(Driver *d)
{
    for (unsigned channel = 0; channel < DRIVER_CHANNELS; channel++) {
        d->ch[channel].command = 0;
        d->ch[channel].priority = 0;
    }
    d->fading = 0;
    d->channels_on = 0;
    silence_all();
    psg_lfo_off();
}

/*
 * @routine 0053:274 SoundStartFade
 * WHAT IT DOES: Starts the music fading out, unless it already is.
 */
static void start_fade(Driver *d)
{
    if (d->fading != 0)
        return;
    d->fading = 1;
    d->fade_step = FADE_STEP_FRAMES;
}

/*
 * @routine 0053:3B6 SoundStartMusic
 * WHAT IT DOES: Starts a piece of music, commands $55 to $61, on the six PSG channels: each takes the command and its
 * sequence from the piece's list and starts from nothing; no fade, the main volume full.
 */
static void start_music(Driver *d, uint8_t command)
{
    d->channels_on |= MUSIC_CHANNELS;
    for (unsigned channel = 0; channel < PSG_CHANNELS; channel++) {
        d->ch[channel].command = command;
        d->ch[channel].sequence = music_sequence((unsigned)(command - MUSIC_FIRST), channel);
        channel_start(&d->ch[channel]);
    }
    d->fading = 0;
    psg_main_volume(true);
}

/* An effect's sequence started on a channel: its place from the list `at` names, then started from nothing. */
static void start_effect_channel(Driver *d, unsigned channel, SongPos list_entry)
{
    d->ch[channel].sequence = song_word(list_entry);
    channel_start(&d->ch[channel]);
}

/* An effect on one channel: 7 when it is free or plays this one, 6 when 6 does, else by priority. */
static void start_effect(Driver *d, uint8_t command)
{
    unsigned channel = EFFECT_CHANNEL_B;
    EffectEntry entry;

    if (d->ch[EFFECT_CHANNEL_B].command != 0 && command != d->ch[EFFECT_CHANNEL_B].command) {
        if (command == d->ch[EFFECT_CHANNEL_A].command ||
            d->ch[EFFECT_CHANNEL_A].priority < d->ch[EFFECT_CHANNEL_B].priority)
            channel = EFFECT_CHANNEL_A;
    }
    entry = effect_entry(command);
    if (entry.priority < d->ch[channel].priority)
        return;
    d->ch[channel].priority = entry.priority;
    d->channels_on |= channel_bit(channel);
    d->ch[channel].command = command;
    start_effect_channel(d, channel, entry.list);
    psg_main_volume(true);
}

/* An effect on both channels, from $3D: its priority weighed against the lighter channel's. */
static void start_effect_pair(Driver *d, uint8_t command)
{
    unsigned channel = d->ch[EFFECT_CHANNEL_A].priority >= d->ch[EFFECT_CHANNEL_B].priority ? EFFECT_CHANNEL_A
                                                                                             : EFFECT_CHANNEL_B;
    EffectEntry entry = effect_entry(command);

    if (entry.priority < d->ch[channel].priority)
        return;
    d->ch[EFFECT_CHANNEL_A].priority = entry.priority;
    d->ch[EFFECT_CHANNEL_B].priority = entry.priority;
    d->channels_on |= EFFECT_CHANNEL_BITS;
    d->ch[EFFECT_CHANNEL_A].command = command;
    d->ch[EFFECT_CHANNEL_B].command = command;
    start_effect_channel(d, EFFECT_CHANNEL_A, entry.list);
    start_effect_channel(d, EFFECT_CHANNEL_B, (SongPos)(entry.list + 2));
    psg_main_volume(true);
}

/* ---- the ADPCM unit's voice ---- */

static bool unit_playing(void)
{
    return npce_voice_read(ADPCM_VOICE).playing != 0;
}

/*
 * @routine 0046:4CE KernelAdpcmPlay
 * WHAT IT DOES: Plays ADPCM memory's bytes from a place at a rate, once. False when there is no sample to play (no
 * sound has been loaded).
 */
static bool unit_play(const Driver *d, const VoicePlay *play)
{
    npce_voice v = { 0 };
    uint32_t codes = ADPCM_MEMORY_BYTES * 2u;

    if (d->adpcm_memory.id == 0 || play->start >= codes)
        return false;
    v.sample = d->adpcm_memory;
    v.start = play->start;
    v.length = play->length > codes - play->start ? codes - play->start : play->length;
    v.adpcm_rate = (uint8_t)(play->rate & 15);
    v.end = NPCE_END_STOP;
    npce_voice_play(ADPCM_VOICE, &v);
    return true;
}

/*
 * @routine 0053:3F0 SoundStartVoice
 * WHAT IT DOES: Starts an ADPCM voice, commands $62 up (voice.c decides; this stops the unit and plays it, or leaves
 * it waiting while the unit is still busy or there is nothing to play).
 */
static void start_voice(Driver *d, const AudioMessage *m)
{
    VoicePlay play;

    if (voice_request(&d->voice, unit_playing(), m->command, m->stage, m->character, &play) == VOICE_DROPPED)
        return;
    npce_voice_stop(ADPCM_VOICE);
    if (unit_playing() || !unit_play(d, &play)) {
        d->voice.flags |= VOICE_WAITING;
        return;
    }
    d->voice.flags = 0;
}

/*
 * @routine 0053:284 SoundDriverCommand
 * WHAT IT DOES: Takes a command: $FF stops everything, $FE fades the music, $FD and $FC choose the balance tables, $55
 * to $61 start music and $62 up a voice; below $55 an effect starts, on channel 6 or 7 or, from $3D, on both, if its
 * priority is at least what plays there. Nothing starts while music $60 plays.
 */
static void take_command(Driver *d, const AudioMessage *m)
{
    uint8_t command = m->command;

    switch (command) {
    case COMMAND_STOP:
        stop_all(d);
        return;
    case COMMAND_FADE:
        start_fade(d);
        return;
    case COMMAND_ALT_BALANCE:
        d->second_balance = true;
        return;
    case COMMAND_FIRST_BALANCE:
        d->second_balance = false;
        return;
    case MUSIC_LAST:
        d->last_command = command;
        start_music(d, command);
        return;
    default:
        break;
    }
    if (d->last_command == COMMAND_EXCLUSIVE && (d->channels_on & 1))
        return;
    d->last_command = command;
    if (command >= COMMAND_VOICES)
        start_voice(d, m);
    else if (command >= MUSIC_FIRST)
        start_music(d, command);
    else if (command >= COMMAND_PAIRED)
        start_effect_pair(d, command);
    else
        start_effect(d, command);
}

/*
 * @routine 0053:4D4 SoundCheckPause
 * WHAT IT DOES: Follows the game's pause: on pausing, the PSG silenced, ADPCM stopped and effect $53 played; on going
 * on, the two effect channels let go and PSG channels 4 and 5 given their music's waveforms back, the main volume
 * full.
 */
static void check_pause(Driver *d)
{
    if (d->pause_asked == d->paused)
        return;
    d->paused = d->pause_asked;
    if (d->paused) {
        AudioMessage effect = { 0 };

        silence_all();
        npce_voice_stop(ADPCM_VOICE);
        effect.kind = MSG_COMMAND;
        effect.command = COMMAND_PAUSE_EFFECT;
        take_command(d, &effect);
        return;
    }
    for (unsigned channel = EFFECT_SHARED_FIRST; channel < PSG_CHANNELS; channel++) {
        d->ch[channel + 2].command = 0;
        d->channels_on = (uint8_t)(d->channels_on & ~channel_bit(channel + 2));
        d->ch[channel + 2].priority = 0;
        channel_load_wave(d, channel, d->ch[channel].wave);
    }
    psg_main_volume(true);
}

/* The music's fade a step on; at its end the six PSG channels silenced and let go. */
static void fade_step(Driver *d)
{
    if (d->fading == 0)
        return;
    if (--d->fade_step != 0)
        return;
    d->fade_step = FADE_STEP_FRAMES;
    if (++d->fading != FADE_END)
        return;
    d->fading = 0;
    for (int channel = PSG_CHANNELS - 1; channel >= 0; channel--)
        channel_silence(d, (unsigned)channel);
    d->channels_on = (uint8_t)(d->channels_on & ~MUSIC_CHANNELS);
}

/* Each playing channel's frame, from the first given. With nothing playing, the main volume is off. */
static void run_channels(Driver *d, unsigned first)
{
    for (unsigned channel = first; channel < DRIVER_CHANNELS; channel++)
        if (d->channels_on & channel_bit(channel))
            channel_tick(d, channel);
    if (d->channels_on == 0)
        psg_main_volume(false);
}

/* The sample voice's volume and play, from the game's messages that reach it. */
static void take_voice_message(Driver *d, const AudioMessage *m)
{
    switch (m->kind) {
    case MSG_ADPCM_MEMORY:
        d->adpcm_memory.id = m->sample;
        break;
    case MSG_VOICE_PLAY: {
        npce_voice v = { 0 };

        v.sample.id = m->sample;
        v.adpcm_rate = (uint8_t)(m->rate & 15);
        v.end = NPCE_END_STOP;
        npce_voice_play(ADPCM_VOICE, &v);
        break;
    }
    case MSG_VOICE_STOP:
        npce_voice_stop(ADPCM_VOICE);
        break;
    case MSG_VOICE_FADE:
        npce_voice_fade(ADPCM_VOICE, m->volume, m->ms);
        break;
    case MSG_VOICE_RESTORE:
        npce_voice_volume(ADPCM_VOICE, 255, 255);
        break;
    default:
        break;
    }
}

/*
 * @routine 0053:521 SoundDriverTick
 * WHAT IT DOES: One frame of the driver: the pause followed; while paused, ADPCM stopped and only the two effect
 * channels run; otherwise a voice waiting played once the unit is free, the music's fade a step on, and every playing
 * channel's frame. With nothing playing, the main volume off.
 */
void music_tick(void)
{
    Driver *d = &driver;
    AudioMessage m;

    while (npce_music_receive(&m, sizeof m) != 0) {
        switch (m.kind) {
        case MSG_RESET: {
            npce_sample memory = d->adpcm_memory;

            memset(d, 0, sizeof *d);
            d->adpcm_memory = memory;
            break;
        }
        case MSG_INIT:
            init(d);
            break;
        case MSG_COMMAND:
            take_command(d, &m);
            break;
        case MSG_PAUSE:
            d->pause_asked = m.on != 0;
            break;
        default:
            take_voice_message(d, &m);
            break;
        }
    }
    check_pause(d);
    if (d->paused) {
        if (unit_playing())
            npce_voice_stop(ADPCM_VOICE);
        run_channels(d, EFFECT_CHANNEL_A);
        return;
    }
    if ((d->voice.flags & VOICE_WAITING) && !unit_playing()) {
        VoicePlay play = voice_retry(&d->voice);

        npce_voice_stop(ADPCM_VOICE);
        if (!unit_playing() && unit_play(d, &play))
            d->voice.flags = 0;
    }
    fade_step(d);
    run_channels(d, 0);
}
