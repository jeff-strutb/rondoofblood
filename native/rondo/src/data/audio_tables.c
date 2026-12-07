/*
 * audio_tables.c: the readers of the sound driver's tables and songs (audio_tables.h), over the tables as the game holds them
 * (audio_data.h, written by tools/tablegen). An index outside what a table holds is a driver's misuse: the run ends with a
 * message.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/audio_data.h"
#include "data/audio_tables.h"
#include "data/data_internal.h"

static void outside(const char *what, unsigned index)
{
    fprintf(stderr, "rondo: the sound driver read %s %u, outside its table\n", what, index);
    exit(1);
}

const SongCommand *song_command(SongPos at)
{
    if (at >= audio_data.song_command_count)
        outside("song command", at);
    return &audio_data.song_commands[at];
}

uint16_t period_word(unsigned note)
{
    if (note >= AUDIO_PERIODS)
        outside("period", note);
    return audio_data.periods[note];
}

uint16_t modulation_word(unsigned step)
{
    if (step >= AUDIO_MODULATION_WORDS)
        outside("modulation word", step);
    return audio_data.modulation[step];
}

uint8_t vibrato_offset_scale(unsigned entry)
{
    return audio_data.offset_scales[data_index(entry, AUDIO_OFFSET_SCALES, __func__)];
}

uint8_t pan_balance(bool second, unsigned pan)
{
    unsigned index = (second ? BALANCES_PER_SET : 0u) + pan;

    if (index >= AUDIO_BALANCE_BYTES)
        outside("balance", index);
    return audio_data.balances[index];
}

AttackPreset attack_preset(unsigned preset)
{
    if (preset >= AUDIO_ATTACK_PRESETS)
        outside("attack preset", preset);
    return audio_data.attack_presets[preset];
}

uint8_t decay_rate_preset(unsigned index)
{
    if (index >= AUDIO_DECAY_RATES)
        outside("decay rate", index);
    return audio_data.decay_rates[index];
}

void wave_steps(uint8_t wave, uint8_t steps[32])
{
    if (wave >= AUDIO_WAVES)
        outside("waveform", wave);
    memcpy(steps, audio_data.waves[wave], 32);
}

EffectEntry effect_entry(unsigned command)
{
    if (command >= AUDIO_EFFECTS)
        outside("effect", command);
    return audio_data.effects[command];
}

SongPos music_sequence(unsigned music, unsigned channel)
{
    if (music >= AUDIO_MUSICS || channel >= AUDIO_MUSIC_CHANNELS)
        outside("music", music);
    return audio_data.music[music][channel];
}

VoiceEntry voice_entry(bool second, unsigned index)
{
    if (index >= (second ? AUDIO_VOICES_SECOND : AUDIO_VOICES_FIRST))
        outside(second ? "second voice" : "first voice", index);
    return second ? audio_data.voices_second[index] : audio_data.voices_first[index];
}
