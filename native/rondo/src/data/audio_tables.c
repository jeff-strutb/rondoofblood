/*
 * audio_tables.c: the readers of the sound driver's tables and songs (audio_tables.h), over the tables as the game holds them
 * (audio_data.h, written by tools/tablegen). An index outside what a table holds is a driver's misuse: a fault (system/fault.h),
 * and the reader reads the table's first entry.
 */
#include <string.h>

#include "data/audio_data.h"
#include "data/audio_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

const SongCommand *song_command(SongPos at)
{
    at = (SongPos)fault_index("song_command", "song command", at, audio_data.song_command_count);
    return &audio_data.song_commands[at];
}

uint16_t period_word(unsigned note)
{
    note = fault_index("period_word", "period", note, AUDIO_PERIODS);
    return audio_data.periods[note];
}

uint16_t modulation_word(unsigned step)
{
    step = fault_index("modulation_word", "modulation word", step, AUDIO_MODULATION_WORDS);
    return audio_data.modulation[step];
}

uint8_t vibrato_offset_scale(unsigned entry)
{
    return audio_data.offset_scales[data_index(entry, AUDIO_OFFSET_SCALES, __func__)];
}

uint8_t pan_balance(bool second, unsigned pan)
{
    unsigned index = (second ? BALANCES_PER_SET : 0u) + pan;

    index = fault_index("pan_balance", "balance", index, AUDIO_BALANCE_BYTES);
    return audio_data.balances[index];
}

AttackPreset attack_preset(unsigned preset)
{
    preset = fault_index("attack_preset", "attack preset", preset, AUDIO_ATTACK_PRESETS);
    return audio_data.attack_presets[preset];
}

uint8_t decay_rate_preset(unsigned index)
{
    index = fault_index("decay_rate_preset", "decay rate", index, AUDIO_DECAY_RATES);
    return audio_data.decay_rates[index];
}

void wave_steps(uint8_t wave, uint8_t steps[32])
{
    wave = (uint8_t)fault_index("wave_steps", "waveform", wave, AUDIO_WAVES);
    memcpy(steps, audio_data.waves[wave], 32);
}

EffectEntry effect_entry(unsigned command)
{
    command = fault_index("effect_entry", "effect", command, AUDIO_EFFECTS);
    return audio_data.effects[command];
}

SongPos music_sequence(unsigned music, unsigned channel)
{
    music = fault_index("music_sequence", "music", music, AUDIO_MUSICS);
    channel = fault_index("music_sequence", "channel", channel, AUDIO_MUSIC_CHANNELS);
    return audio_data.music[music][channel];
}

VoiceEntry voice_entry(bool second, unsigned index)
{
    index = fault_index("voice_entry", second ? "second voice" : "first voice", index, second ? AUDIO_VOICES_SECOND : AUDIO_VOICES_FIRST);
    return second ? audio_data.voices_second[index] : audio_data.voices_first[index];
}
